/* TF1Effects 5F.1 - safe worker-only Lua bridge resident in TF1Effects.prx.
 * No native pointers are exported to Lua; no calls from MIPS duel callbacks.
 * Lua is initialized and used only by the existing plugin worker thread.
 */
#include "tf1_lua_engine.h"
#include "tf1_lua_native.h"
#ifdef TF1_LUA_NATIVE_V2
#ifdef TF1_NATIVE_NORMAL_OTHER
#include "tf1_normal_observe.h"
#endif
#ifdef TF1_DYNAMIC_CARDS
#include "tf1_dynamic_cards.h"
#ifdef TF1_VANILLA_HERO_BATCH
#include "tf1_card_manifest.h"
#endif
#endif
#ifndef TF1_HOST_TEST
#include <pspiofilemgr.h>
#else
#include <dirent.h>
#endif
#endif
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#ifdef TF1_LUA_RUNTIME_CTX
#ifdef TF1_HOST_TEST
#include <unistd.h>
#include <pthread.h>
#else
#include <pspthreadman.h>
#endif
#endif
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include "tf1_lua_collections.h"

#ifndef TF1_HOST_TEST
#include <pspkernel.h>
#include <pspiofilemgr.h>
#define TF1_LUA_LOG(...) sceKernelPrintf(__VA_ARGS__)
#else
#define TF1_LUA_LOG(...) fprintf(stderr, __VA_ARGS__)
#endif

#define TF1_LUA_INSTRUCTION_BUDGET 200000u
#define TF1_LUA_HOOK_STEP 1000u

typedef struct Tf1LuaAllocator {
    size_t allocated;
    size_t limit;
} Tf1LuaAllocator;
typedef struct Tf1LuaCard {
    uint16_t id;
    int registry_ref;
    int callback_disabled;
    uint8_t bundle_count;
    uint8_t disabled_effects;
    uint8_t effect_by_event[TF1_LUA_EVENT_CAPACITY]; /* 1-based bundle file index, zero if absent */
} Tf1LuaCard;

static Tf1LuaAllocator s_allocator;
#ifdef TF1_HOST_TEST
static int s_test_allocations_before_failure=-1;
void tf1_lua_test_allocation_failure(int after) {s_test_allocations_before_failure=after;}
#endif
static lua_State *s_vm;
/* Shared helper functions are referenced by each private card environment. */
static int s_collections_ref = 0;
static Tf1LuaCard s_cards[TF1_LUA_MAX_CARDS];
static unsigned s_count;
static unsigned s_generation;
static int s_duel_result_delivered;

typedef struct Tf1DuelResult {
    uint32_t outcome;
    uint32_t reason;
    unsigned turn_player;
} Tf1DuelResult;
static uint32_t s_current_duel;
static unsigned s_instruction_count;
#ifdef TF1_LUA_NATIVE_V2
static Tf1LuaNativeProgram s_native_programs[TF1_LUA_MAX_CARDS];
static unsigned s_native_count;
static Tf1LuaOriginalScanError s_original_scan_errors[TF1_LUA_MAX_CARDS];
static unsigned s_original_scan_error_count;
unsigned tf1_lua_original_scan_error_count(void) { return s_original_scan_error_count; }
const Tf1LuaOriginalScanError *tf1_lua_original_scan_error_at(unsigned index) {
    return index < s_original_scan_error_count && index < TF1_LUA_MAX_CARDS
        ? &s_original_scan_errors[index] : NULL;
}
static void record_original_scan_error(uint16_t id, int status) {
    if (s_original_scan_error_count < TF1_LUA_MAX_CARDS) {
        Tf1LuaOriginalScanError *entry = &s_original_scan_errors[s_original_scan_error_count];
        entry->card_id=id; entry->status=status;
    }
    ++s_original_scan_error_count;
}
#ifdef TF1_LUA_RUNTIME_CTX
/* Single in-flight call: game thread posts a snapshot, worker returns a plan.
 * 0 idle, 1 pending, 2 processing, 3 answered; no shared Lua pointers. */
static unsigned s_runtime_state;
static unsigned s_runtime_abandoned;
#ifdef TF1_HOST_TEST
static pthread_mutex_t s_runtime_lock = PTHREAD_MUTEX_INITIALIZER;
static int runtime_lock(void) { return pthread_mutex_lock(&s_runtime_lock)==0; }
static void runtime_unlock(void) { (void)pthread_mutex_unlock(&s_runtime_lock); }
#else
static SceUID s_runtime_sema=-1;
static int runtime_lock(void) { return s_runtime_sema>=0 && sceKernelWaitSema(s_runtime_sema,1,NULL)>=0; }
static void runtime_unlock(void) { (void)sceKernelSignalSema(s_runtime_sema,1); }
#endif
static Tf1LuaRuntimeSnapshot s_runtime_snapshot;
static Tf1LuaRuntimeReply s_runtime_reply;
static Tf1LuaRuntimeReply *s_runtime_building; /* worker-local active invocation */
static const Tf1LuaRuntimeSnapshot *s_runtime_read_snapshot; /* worker-local phase, even without field queries */
#endif
typedef struct Tf1OriginalNativeGroup { uint16_t id; uint8_t group; } Tf1OriginalNativeGroup;
static const Tf1OriginalNativeGroup s_original_groups[] = {
#include "tf1_lua_original_groups.inc"
};
int tf1_lua_native_original_group(uint16_t id, unsigned *group) {
    unsigned lo=0, hi=sizeof(s_original_groups)/sizeof(s_original_groups[0]);
    while (lo < hi) {
        unsigned mid=lo+(hi-lo)/2;
        if (s_original_groups[mid].id < id) lo=mid+1;
        else hi=mid;
    }
    if (lo >= sizeof(s_original_groups)/sizeof(s_original_groups[0]) || s_original_groups[lo].id != id) return 0;
    if (group) *group=s_original_groups[lo].group;
    return 1;
}
/* 5G.9: a new TOML card has no vanilla group to look up. Admit only
 * activation kinds whose entry context is known. Unknown/special trigger
 * timing must be mapped explicitly in a future milestone, never guessed. */
static int tf1_lua_effect_group(uint16_t id, unsigned *group) {
#ifdef TF1_VANILLA_HERO_BATCH
    if (tf1_manifest_is_vanilla_effect(id)) {
        /* Effect-only vanilla manifests compile as ordinary G3 authoring
         * plans; the native broker publishes one *G1* callback row per ID.
         * No vanilla metadata or original callback is overwritten. */
        *group=TF1_EFFECT_GROUP_FACEUP_MANUAL;return 1;
    }
#endif
#ifdef TF1_DYNAMIC_CARDS
    const Tf1NewCard *card=tf1_dynamic_find(id);
    if (card) {
        switch(card->properties.kind) {
        case 13: case 14: /* Spell / Trap: primary activation */
            *group=0; return 1;
        case 1: case 3: case 5: /* Effect / Fusion Effect / Ritual Effect: manual */
            *group=3; return 1;
        default:
            return 0;
        }
    }
#endif
    return tf1_lua_native_original_group(id,group);
}
unsigned tf1_lua_native_program_count(void) { return s_native_count; }
const Tf1LuaNativeProgram *tf1_lua_native_program_at(unsigned index) {
    return index<s_native_count ? &s_native_programs[index] : NULL;
}
const Tf1LuaNativeProgram *tf1_lua_native_program_find(uint16_t id) {
    unsigned i;
    for (i=0; i<s_native_count; ++i) if (s_native_programs[i].card_id==id) return &s_native_programs[i];
    return NULL;
}
#endif


#ifdef TF1_LUA_MINIMAL_TEST
/* 5G.2: A read-only native plan. Loaded and validated on the worker BEFORE
 * any duel module hooks are installed. The callback never executes Lua. */
static volatile int s_minimal_ready;
static unsigned s_minimal_lp_amount;

/* Author-friendly constructors. The returned values are DATA, not callbacks. */
#ifdef TF1_LUA_NATIVE_V2
/* Reject unknown recipients and extra arguments at authoring time, before registration. */
static const char *lua_author_player(lua_State *L, const char *operation) {
    const char *player = "self";
    if (lua_gettop(L) > 2) luaL_error(L, "%s accepts at most two arguments", operation);
    if (lua_gettop(L) == 2) {
        if (lua_type(L, 2) != LUA_TSTRING) luaL_error(L, "%s player must be 'self' or 'opponent'", operation);
        player = lua_tostring(L, 2);
        if (strcmp(player, "self") != 0 && strcmp(player, "opponent") != 0)
            luaL_error(L, "%s player must be 'self' or 'opponent'", operation);
    }
    return player;
}
#endif
static int lua_author_effect(lua_State *L) {
    if (!lua_istable(L, 1)) return luaL_error(L, "effect requires a table");
    lua_settop(L, 1);
    return 1;
}
static int lua_author_gain_lp(lua_State *L) {
    lua_Integer amount;
#ifdef TF1_LUA_NATIVE_V2
    const char *player = lua_author_player(L, "gain_lp");
#else
    /* Never accept player overrides silently when the generic bridge is disabled. */
    if (lua_gettop(L) != 1) return luaL_error(L, "gain_lp legacy mode accepts one argument");
#endif
    if (!lua_isinteger(L, 1)) return luaL_error(L, "gain_lp requires an integer");
    amount = lua_tointeger(L, 1);
    if (amount < 1 || amount > 16000) return luaL_error(L, "gain_lp out of supported range");
    lua_newtable(L);
    lua_pushstring(L, "gain_lp"); lua_setfield(L, -2, "op");
    lua_pushinteger(L, amount); lua_setfield(L, -2, "amount");
#ifdef TF1_LUA_NATIVE_V2
    lua_pushstring(L, player); lua_setfield(L, -2, "player");
#endif
    return 1;
}

#ifdef TF1_LUA_NATIVE_V2
#ifdef TF1_LUA_COST_V1
/* Cost constructors produce *data*, not immediate actions. Native slot2/slot3
 * remain the only place where costs are checked and paid. */
static int lua_author_native_cost(lua_State *L, const char *name, unsigned limit) {
    lua_Integer amount;
    if (lua_gettop(L) != 1 || !lua_isinteger(L,1))
        return luaL_error(L,"%s requires exactly one integer amount",name);
    amount = lua_tointeger(L,1);
    if (amount < 1 || amount > (lua_Integer)limit)
        return luaL_error(L,"%s amount outside supported range",name);
    lua_newtable(L);
    lua_pushstring(L,name); lua_setfield(L,-2,"op");
    lua_pushinteger(L,amount); lua_setfield(L,-2,"amount");
    return 1;
}
static int lua_author_pay_lp(lua_State *L) {
    return lua_author_native_cost(L,"pay_lp",16000u);
}
static int lua_author_discard(lua_State *L) {
    return lua_author_native_cost(L,"discard",5u);
}
static int lua_author_release(lua_State *L) {
    return lua_author_native_cost(L,"release",5u);
}
#endif
static int lua_author_draw(lua_State *L) {
    lua_Integer count;
    const char *player = lua_author_player(L, "draw");
    if (!lua_isinteger(L,1)) return luaL_error(L,"draw requires integer count");
    count=lua_tointeger(L,1);
    if (count<1 || count>5) return luaL_error(L,"draw count out of supported range");
    lua_newtable(L);
    lua_pushstring(L,"draw"); lua_setfield(L,-2,"op");
    lua_pushinteger(L,count); lua_setfield(L,-2,"amount");
    lua_pushstring(L,player); lua_setfield(L,-2,"player");
    return 1;
}
#endif
static int only_keys4(lua_State *L, int table, const char *first, const char *second, const char *third, const char *fourth) {
    int ok = 1;
    lua_pushnil(L);
    while (lua_next(L, table) != 0) {
        size_t key_length=0;
        const char *key = lua_type(L, -2) == LUA_TSTRING ? lua_tolstring(L, -2, &key_length) : NULL;
        if (!key || strlen(key)!=key_length || (strcmp(key, first) != 0 && (!second || strcmp(key, second) != 0)
                     && (!third || strcmp(key, third) != 0) && (!fourth || strcmp(key, fourth) != 0)))
            ok = 0;
        lua_pop(L, 1);
    }
    return ok;
}
static int only_keys3(lua_State *L,int table,const char *first,const char *second,const char *third) {
    return only_keys4(L,table,first,second,third,NULL);
}
static int only_keys(lua_State *L, int table, const char *first, const char *second) {
    return only_keys3(L, table, first, second, NULL);
}

#if defined(TF1_LUA_NATIVE_V2) && defined(TF1_LUA_COST_V1)
#ifndef TF1_FUSION_TRIGGER_PROBE
static int only_keys5(lua_State *L,int table,const char *a,const char *b,const char *c,const char *d,const char *e) {
    int ok=1;
    lua_pushnil(L);
    while(lua_next(L,table)!=0) {
        size_t key_length=0;
        const char *k=lua_type(L,-2)==LUA_TSTRING ? lua_tolstring(L,-2,&key_length):NULL;
        if (!k || strlen(k)!=key_length || (strcmp(k,a) && strcmp(k,b) && strcmp(k,c) && strcmp(k,d) && strcmp(k,e))) ok=0;
        lua_pop(L,1);
    }
    return ok;
}
#endif
#endif
#if defined(TF1_FUSION_TRIGGER_PROBE) && defined(TF1_LUA_COST_V1)
/* Strict whitelist. The observation scope is opt-in and only changes Normal. */
#ifdef TF1_NATIVE_NORMAL_OTHER
static int only_keys7(lua_State *L,int table,const char *a,const char *b,const char *c,const char *d,const char *e,const char *f,const char *g) {
    lua_pushnil(L);
    while(lua_next(L,table)!=0) {
        size_t key_length=0;
        const char *k=lua_type(L,-2)==LUA_TSTRING ? lua_tolstring(L,-2,&key_length):NULL;
        int ok=k && strlen(k)==key_length && (!strcmp(k,a)||!strcmp(k,b)||!strcmp(k,c)||!strcmp(k,d)||!strcmp(k,e)||!strcmp(k,f)||!strcmp(k,g));
        lua_pop(L,1);
        if(!ok) {lua_pop(L,1);return 0;}
    }
    return 1;
}
#else
/* Six specific keys; unknown keys always fail closed. */
static int only_keys6(lua_State *L,int table,const char *a,const char *b,const char *c,const char *d,const char *e,const char *f) {
    lua_pushnil(L);
    while(lua_next(L,table)!=0) {
        size_t key_length=0;
        const char *k=lua_type(L,-2)==LUA_TSTRING ? lua_tolstring(L,-2,&key_length):NULL;
        int ok=k && strlen(k)==key_length && (!strcmp(k,a)||!strcmp(k,b)||!strcmp(k,c)||!strcmp(k,d)||!strcmp(k,e)||!strcmp(k,f));
        lua_pop(L,1);
        if (!ok) {lua_pop(L,1);return 0;}
    }
    return 1;
}
#endif /* TF1_NATIVE_NORMAL_OTHER */
#endif
/* For this one-card smoke test, reject unsupported semantics rather than
 * quietly discarding part of a real card program. */
#ifndef TF1_LUA_NATIVE_V2
static int compile_dian_keto(lua_State *L, unsigned *amount) {
    int root = lua_gettop(L);
    int sequence, operation;
    int ok = only_keys(L, root, "card_id", "resolve");
    lua_getfield(L, root, "resolve");
    if (!lua_istable(L, -1) || lua_rawlen(L, -1) != 1u) {
        lua_pop(L, 1); return 0;
    }
    sequence = lua_gettop(L);
    lua_pushnil(L);
    while (lua_next(L, sequence) != 0) {
        if (!lua_isinteger(L, -2) || lua_tointeger(L, -2) != 1) ok = 0;
        lua_pop(L, 1);
    }
    lua_rawgeti(L, sequence, 1);
    if (!lua_istable(L, -1)) { lua_pop(L, 2); return 0; }
    operation = lua_gettop(L);
    if (!only_keys(L, operation, "op", "amount")) ok = 0;
    lua_getfield(L, operation, "op");
    if (lua_type(L, -1) != LUA_TSTRING || strcmp(lua_tostring(L, -1), "gain_lp") != 0) ok = 0;
    lua_pop(L, 1);
    lua_getfield(L, operation, "amount");
    if (!lua_isinteger(L, -1) || (lua_tointeger(L, -1) < 1 || lua_tointeger(L, -1) > 16000)) ok = 0;
    else *amount = (unsigned)lua_tointeger(L, -1);
    lua_pop(L, 3); /* amount, operation, resolve sequence */
    return ok;
}
#endif
#ifdef TF1_LUA_NATIVE_V2
#ifdef TF1_LUA_COST_V1
/* Strict single-cost descriptor. The existing array format is preserved;
 * more than one cost requires a future native state machine, not sequential
 * slot3 calls that might double-charge or bypass native selection.
 */
static int compile_native_cost(lua_State *L, int root, Tf1SpellCost *cost) {
    int array, spec, ok=1;
    unsigned kind=TF1_SPELL_COST_NONE;
    lua_getfield(L,root,"cost");
    if (lua_isnil(L,-1)) { lua_pop(L,1); return 1; }
    if (!lua_istable(L,-1) || lua_rawlen(L,-1)!=1u) { lua_pop(L,1); return 0; }
    array=lua_gettop(L);
    lua_pushnil(L);
    while(lua_next(L,array)!=0) {
        if (!lua_isinteger(L,-2) || lua_tointeger(L,-2)!=1) ok=0;
        lua_pop(L,1);
    }
    if (!ok) { lua_pop(L,1); return 0; }
    lua_rawgeti(L,array,1);
    if (!lua_istable(L,-1) || !only_keys(L,lua_gettop(L),"op","amount")) {
        lua_pop(L,2); return 0;
    }
    spec=lua_gettop(L);
    lua_getfield(L,spec,"op");
    if (lua_type(L,-1)==LUA_TSTRING) {
        const char *name=lua_tostring(L,-1);
        if (!strcmp(name,"pay_lp")) kind=TF1_SPELL_COST_LIFEPOINTS;
        else if (!strcmp(name,"discard")) kind=TF1_SPELL_COST_DISCARD;
        else if (!strcmp(name,"release")) kind=TF1_SPELL_COST_RELEASE;
    }
    if (kind==TF1_SPELL_COST_NONE) ok=0;
    lua_pop(L,1);
    lua_getfield(L,spec,"amount");
    if (!lua_isinteger(L,-1) || lua_tointeger(L,-1)<1 ||
        lua_tointeger(L,-1)>(kind==TF1_SPELL_COST_LIFEPOINTS ? 16000 : 5)) ok=0;
    if (ok) { cost->kind=(Tf1SpellCostKind)kind; cost->amount=(unsigned)lua_tointeger(L,-1); }
    lua_pop(L,3); /* amount, cost specification, array */
    return ok;
}
#endif
/* Author-facing subset: optional one native scalar cost; no card targets yet. Unsupported fields fail closed.
   Each operation is scalar and complete; no worker calls occur at resolution. */
static int compile_native(lua_State *L, uint16_t card_id, Tf1LuaNativeProgram *program) {
    unsigned group, i;
    int root=lua_gettop(L), seq;
#ifdef TF1_FUSION_TRIGGER_PROBE
    uint8_t on_kind=TF1_LUA_ON_NONE;
    uint64_t event_mask=0u, extended_event_mask=0u;
#ifdef TF1_NATIVE_NORMAL_OTHER
    uint8_t observe_normal=TF1_LUA_OBSERVE_SELF;
    uint8_t observe_flip=TF1_LUA_OBSERVE_SELF;
    uint8_t observe_special=TF1_LUA_OBSERVE_SELF;
#endif
#endif
#ifdef TF1_LUA_COST_V1
    int dynamic_cost=0;
    int dynamic_condition=0;
    int dynamic_target=0;
    unsigned off_field_zone=0u,off_field_kind=0u;
#endif
    if (!tf1_lua_effect_group(card_id,&group)) return 0;
#ifdef TF1_LUA_COST_V1
#ifdef TF1_FUSION_TRIGGER_PROBE
#ifdef TF1_NATIVE_NORMAL_OTHER
    if (!only_keys7(L,root,"card_id","resolve","cost","condition","target","on","observe")) {
#else
    if (!only_keys6(L,root,"card_id","resolve","cost","condition","target","on")) {
#endif
#else
    if (!only_keys5(L,root,"card_id","resolve","cost","condition","target")) {
#endif
        TF1_LUA_LOG("[TF1M] 5G5.2 card=%u rejected root keys (cost enabled)\n",(unsigned)card_id);
        return 0;
    }
#else
    if (!only_keys(L,root,"card_id","resolve")) {
        TF1_LUA_LOG("[TF1M] 5G5.2 card=%u rejected root keys (cost disabled)\n",(unsigned)card_id);
        return 0;
    }
#endif
#ifdef TF1_FUSION_TRIGGER_PROBE
    lua_getfield(L,root,"on");
    if (!lua_isnil(L,-1)) {
#ifdef TF1_DYNAMIC_CARDS
        const Tf1NewCard *card=tf1_dynamic_find(card_id);
        /* 5G10.59: OR of exact EVENT.* codes. Never promote a single numeric
         * summon event to the entire summon family. Legacy strings (including
         * {"monster_summoned","standby_phase"}) remain unchanged. */
        if (lua_type(L,-1)==LUA_TSTRING) {
            const char *name=lua_tostring(L,-1);
            if (!strcmp(name,"monster_summoned")) on_kind=TF1_LUA_ON_MONSTER_SUMMONED;
            else if (!strcmp(name,"standby_phase")) on_kind=TF1_LUA_ON_STANDBY_PHASE;
            else if (!strcmp(name,"end_phase")) on_kind=TF1_LUA_ON_END_PHASE;

            else {lua_pop(L,1);return 0;}
        } else if (lua_istable(L,-1)) {
            size_t len=lua_rawlen(L,-1);
            size_t j;unsigned entries=0u;int mode=0;
            if(len<1u || len>=TF1_LUA_EVENT_CAPACITY){lua_pop(L,1);return 0;}
            for(j=1u;j<=len;++j) {
                unsigned family=0u;
                uint64_t bit=0u;
                uint64_t *mask=&event_mask;
                lua_rawgeti(L,-1,(lua_Integer)j);
                if (lua_type(L,-1)==LUA_TSTRING) {
                    const char *name=lua_tostring(L,-1);
                    if(!strcmp(name,"monster_summoned")) family=TF1_LUA_ON_MONSTER_SUMMONED;
                    else if(!strcmp(name,"standby_phase")) family=TF1_LUA_ON_STANDBY_PHASE;
                    if(mode==2 || len!=2u) family=0u;
                    mode=1;
                } else if(lua_isinteger(L,-1)) {
                    lua_Integer value=lua_tointeger(L,-1);
                    if (mode!=1 && value>0 && value<TF1_LUA_EVENT_CAPACITY) {
                        unsigned code=(unsigned)value;
                        /* Only registered events can be authored, including numeric input. */
                        bit=tf1_lua_native_event_bit(code);
                        mask=code<64u ? &event_mask : &extended_event_mask;
                    }
                    mode=2;
                }
                lua_pop(L,1);
                if(mode==1) {
                    if(!family || (on_kind&family)) {lua_pop(L,1);return 0;}
                    on_kind=(uint8_t)(on_kind|family);
                } else {
                    if(!bit || (*mask&bit)){lua_pop(L,1);return 0;}
                    *mask|=bit;
                }
            }
            /* lua_rawlen cannot detect hash entries, holes or extra indices:
             * count ALL keys, requiring exactly [1..len] and nothing else. */
            lua_pushnil(L);
            while(lua_next(L,-2)!=0){++entries;lua_pop(L,1);}
            if(entries!=len || (mode==1 && on_kind!=TF1_LUA_ON_SUMMON_AND_STANDBY)){
                lua_pop(L,1);return 0;
            }
            if(mode==2) {
                if(event_mask&TF1_LUA_EVENT_MASK_SUMMON)
                    on_kind=(uint8_t)(on_kind|TF1_LUA_ON_MONSTER_SUMMONED);
                if(event_mask&TF1_LUA_EVENT_MASK_STANDBY)
                    on_kind=(uint8_t)(on_kind|TF1_LUA_ON_STANDBY_PHASE);
                if(event_mask&TF1_LUA_EVENT_MASK_END)
                    on_kind=(uint8_t)(on_kind|TF1_LUA_ON_END_PHASE);
                if(event_mask&TF1_LUA_EVENT_MASK_BATTLE)
                    on_kind=(uint8_t)(on_kind|TF1_LUA_ON_BATTLE);
                if(extended_event_mask || (event_mask&(tf1_lua_native_event_bit(TF1_NATIVE_EVENT_FIELD_DEPARTURE) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_DESTRUCTION_REQUESTED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_SENT_TO_GRAVEYARD) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_DRAW) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_POSITION_CHANGED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_MONSTER_TURNED_DOWN) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_MONSTER_SET) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_BATTLE_REVEAL_REQUESTED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_SPELL_TRAP_REQUEST_ADMITTED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_FORCED_ACTIVATION_REQUESTED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_DIAMOND_DUDE_PROXY_REQUESTED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_DRAW_PHASE_STARTED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_STANDBY_PHASE_STARTED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_BATTLE_PHASE_SKIPPED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_END_PHASE_STARTED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_MAIN_PHASE_1_STARTED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_MAIN_PHASE_2_STARTED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_BATTLE_PHASE_STARTED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_TURN_CHANGED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_HAND_SHUFFLED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_DECK_REORDERED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_ADDED_TO_DECK) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_ADDED_TO_FUSION_DECK) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_ATTACK_NEGATED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_BUFFERED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_RETURNED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_CONTROL_CHANGED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_DECK_MILLED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_MONSTER_REVEALED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_BATTLE_DAMAGE) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_EFFECT_DAMAGE) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_LP_GAINED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_MAIN_PHASE_END_FINAL) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_DRAW_PHASE) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_MAIN_PHASE_END_EARLY) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_BATTLE_PHASE_END) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_SPELL_TRAP_SET) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_ADDED_TO_HAND) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_HAND_DISCARD) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_CARD_BANISHED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_RELATION_ESTABLISHED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_BATTLE_STEP) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_DAMAGE_CALCULATION) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_BATTLE_DAMAGE_PENDING) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_SPELL_TRAP_EFFECT_ACTIVATED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_SPELL_TRAP_ACTIVATED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_CHAIN_LINK_ACCEPTED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_CHAIN_LINK_NEGATED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_CHAIN_LINK_RESOLUTION_ENDED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_HAND_EFFECT_REQUEST_ADMITTED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_DECK_SHUFFLED) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_NORMAL_SUMMON_ATTEMPT) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_FLIP_SUMMON_ATTEMPT) |
                               tf1_lua_native_event_bit(TF1_NATIVE_EVENT_SPECIAL_SUMMON_ATTEMPT))))
                    on_kind=(uint8_t)(on_kind|TF1_LUA_ON_FIELD_DEPARTURE);
            }
        } else {lua_pop(L,1);return 0;}
        /* Legacy authors subscribe by family, new authors by exact code. */
        if(!event_mask && !extended_event_mask) {
            if(on_kind&TF1_LUA_ON_MONSTER_SUMMONED) event_mask|=TF1_LUA_EVENT_MASK_SUMMON;
            if(on_kind&TF1_LUA_ON_STANDBY_PHASE) event_mask|=TF1_LUA_EVENT_MASK_STANDBY;
            if(on_kind&TF1_LUA_ON_END_PHASE) event_mask|=TF1_LUA_EVENT_MASK_END;
        }
        if (( !card
#ifdef TF1_VANILLA_HERO_BATCH
            && !tf1_manifest_is_vanilla_effect(card_id)
#endif
            ) ||
#if defined(TF1_VANILLA_HERO_BATCH)
            !(tf1_manifest_is_vanilla_effect(card_id) ||
              (card && (card->properties.kind==3u || card->properties.kind==1u))) ||
#elif defined(TF1_NATIVE_TRIGGER_SUBSCRIPTIONS)
            !(card->properties.kind==3u || card->properties.kind==1u) ||
#elif defined(TF1_NATIVE_MULTI_TRIGGER_PROBE)
            !(card->properties.kind==3u || (card->properties.kind==1u &&
              card_id==(uint16_t)TF1_MULTI_PROBE_CARD_ID)) ||
#else
            card->properties.kind!=3u ||
#endif
            group!=TF1_EFFECT_GROUP_FACEUP_MANUAL) {
            lua_pop(L,1);return 0;
        }
        if (on_kind&TF1_LUA_ON_FIELD_DEPARTURE) {
#if !defined(TF1_NATIVE_NORMAL_OTHER) || !defined(TF1_NATIVE_BATTLE_SUBSCRIPTIONS)
            lua_pop(L,1);return 0;
#endif
        }
        if (on_kind&TF1_LUA_ON_BATTLE) {
#ifndef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
            lua_pop(L,1);return 0;
#endif
        }
        if (on_kind&TF1_LUA_ON_STANDBY_PHASE) {
#ifndef TF1_NATIVE_STANDBY_TRIGGER
            lua_pop(L,1);return 0;
#endif
        }
        if (on_kind&TF1_LUA_ON_END_PHASE) {
#ifndef TF1_NATIVE_END_PHASE_TRIGGER
            lua_pop(L,1);return 0;
#endif
        }
        if (on_kind&(TF1_LUA_ON_STANDBY_PHASE|TF1_LUA_ON_END_PHASE|TF1_LUA_ON_BATTLE|TF1_LUA_ON_FIELD_DEPARTURE)) {
            /* Phase producer scans live field records. Never rewire a Fusion
             * card through this ordinary self-trigger adapter. */
            if (!((card && card->properties.kind==1u)
#ifdef TF1_VANILLA_HERO_BATCH
                || tf1_manifest_is_vanilla_effect(card_id)
#endif
                )) {lua_pop(L,1);return 0;}
        }
#else
        lua_pop(L,1);return 0;
#endif
    }
    lua_pop(L,1);
#ifdef TF1_NATIVE_NORMAL_OTHER
    lua_getfield(L,root,"observe");
    if (lua_type(L,-1)==LUA_TSTRING) {
        /* Historical observe="other" is NORMAL-only: preserve 5G10.65
         * Clayman self-Flip and Burstinatrix self-Special semantics. */
        const char *mode=lua_tostring(L,-1);
        if(!(event_mask&TF1_LUA_EVENT_MASK_NORMAL)){lua_pop(L,1);return 0;}
        if (!strcmp(mode,"self")) observe_normal=TF1_LUA_OBSERVE_SELF;
        else if (!strcmp(mode,"other")) observe_normal=TF1_LUA_OBSERVE_OTHER;
        else if (!strcmp(mode,"any")) observe_normal=TF1_LUA_OBSERVE_ANY;
        else {lua_pop(L,1);return 0;}
    } else if(lua_istable(L,-1)) {
        /* New per-event form: observe={normal="other",flip="any",
         * special="other"}. Explicit values never bleed to other events. */
        unsigned entries=0u;
        lua_pushnil(L);
        while(lua_next(L,-2)!=0) {
            const char *key=lua_type(L,-2)==LUA_TSTRING?lua_tostring(L,-2):NULL;
            const char *mode=lua_type(L,-1)==LUA_TSTRING?lua_tostring(L,-1):NULL;
            uint8_t scope=0u,*dest=NULL;
            uint64_t bit=0u;
            if(mode && !strcmp(mode,"self"))scope=TF1_LUA_OBSERVE_SELF;
            else if(mode && !strcmp(mode,"other"))scope=TF1_LUA_OBSERVE_OTHER;
            else if(mode && !strcmp(mode,"any"))scope=TF1_LUA_OBSERVE_ANY;
            if(key && !strcmp(key,"normal")) {dest=&observe_normal;bit=TF1_LUA_EVENT_MASK_NORMAL;}
            else if(key && !strcmp(key,"flip")) {dest=&observe_flip;bit=TF1_LUA_EVENT_MASK_FLIP;}
            else if(key && !strcmp(key,"special")) {dest=&observe_special;bit=TF1_LUA_EVENT_MASK_SPECIAL;}
            if(!scope || !dest || !(event_mask&bit)){lua_pop(L,3);return 0;}
            *dest=scope;
            ++entries;
            lua_pop(L,1);
        }
        if(!entries || entries>3u){lua_pop(L,1);return 0;}
    } else if(!lua_isnil(L,-1)) {lua_pop(L,1);return 0;}
    lua_pop(L,1);
#endif
    if (on_kind) {
        /* Group 1 only has slot0/slot2. No cost, targets, or static programs
         * until their native callback topology has been separately proven. */
        lua_getfield(L,root,"cost");
        if (!lua_isnil(L,-1)) {lua_pop(L,1);return 0;}
        lua_pop(L,1);
        lua_getfield(L,root,"target");
        if (!lua_isnil(L,-1)) {lua_pop(L,1);return 0;}
        lua_pop(L,1);
        lua_getfield(L,root,"resolve");
        if (!lua_isfunction(L,-1)) {lua_pop(L,1);return 0;}
        lua_pop(L,1);
    }
#endif
#ifdef TF1_LUA_COST_V1
    /* A cost callback is compiled as a worker callback, never paid here.
     * Unlike the static descriptor it is evaluated with a live slot2 ctx. */
    lua_getfield(L,root,"cost");
    {
        int is_callback=lua_isfunction(L,-1);
        lua_pop(L,1);
        if (is_callback) {
#ifndef TF1_LUA_RUNTIME_CTX
            return 0;
#else
            dynamic_cost=1;
#endif
        }
    }
#endif
#ifdef TF1_LUA_COST_V1
    lua_getfield(L,root,"condition");
    if (!lua_isnil(L,-1)) {
#ifndef TF1_LUA_RUNTIME_CTX
        lua_pop(L,1); return 0;
#else
        if (!lua_isfunction(L,-1)) {lua_pop(L,1);return 0;}
        dynamic_condition=1;
#endif
    }
    lua_pop(L,1);
#endif
#ifdef TF1_LUA_NATIVE_SELECTION
    lua_getfield(L,root,"target");
    if (!lua_isnil(L,-1)) {
        if (lua_isfunction(L,-1)) dynamic_target=1;
        else if (lua_istable(L,-1)) {
#if defined(TF1_LUA_NATIVE_V2) && defined(TF1_LUA_RUNTIME_CTX) && defined(TF1_LUA_COST_V1)
            int specification=lua_gettop(L);
            const char *zone,*player;
            size_t zone_length=0,player_length=0;
            if ((group!=0u && group!=3u) ||
                !only_keys4(L,specification,"zone","player","count","kind")) {lua_pop(L,1);return 0;}
            lua_getfield(L,specification,"zone");
            zone=lua_type(L,-1)==LUA_TSTRING?lua_tolstring(L,-1,&zone_length):NULL;
            if(zone && strlen(zone)!=zone_length)zone=NULL;
            if(zone && !strcmp(zone,"hand"))off_field_zone=TF1_ZONE_HAND;
            else if(zone && !strcmp(zone,"graveyard"))off_field_zone=TF1_ZONE_GRAVEYARD;
            else if(zone && !strcmp(zone,"deck"))off_field_zone=TF1_ZONE_DECK;
            else if(zone && !strcmp(zone,"banished"))off_field_zone=TF1_ZONE_BANISHED;
            lua_pop(L,1);
            lua_getfield(L,specification,"player");
            player=lua_type(L,-1)==LUA_TSTRING?lua_tolstring(L,-1,&player_length):NULL;
            if(!off_field_zone || !player || player_length!=4u || memcmp(player,"self",4u)){lua_pop(L,2);return 0;}
            lua_pop(L,1);
            lua_getfield(L,specification,"count");
            if(!lua_isinteger(L,-1) || lua_tointeger(L,-1)!=1){lua_pop(L,2);return 0;}
            lua_pop(L,1);
            lua_getfield(L,specification,"kind");
            if(!lua_isnil(L,-1)) {
                size_t length=0;
                const char *kind=lua_type(L,-1)==LUA_TSTRING?lua_tolstring(L,-1,&length):NULL;
                if(kind && length==7u && !memcmp(kind,"monster",7u))off_field_kind=1u;
                else if(kind && length==5u && !memcmp(kind,"spell",5u))off_field_kind=2u;
                else if(kind && length==4u && !memcmp(kind,"trap",4u))off_field_kind=3u;
                else if(kind && length==14u && !memcmp(kind,"nonfield_spell",14u))off_field_kind=4u;
                else if(kind && length==11u && !memcmp(kind,"field_spell",11u))off_field_kind=5u;
                else {lua_pop(L,2);return 0;}
            }
            lua_pop(L,1);
            if(off_field_zone==TF1_ZONE_BANISHED && off_field_kind){lua_pop(L,1);return 0;}
            /* Costs can create their own CardRefs. Keep this first topology
             * strictly separate instead of erasing cost operands in A45F8. */
            lua_getfield(L,root,"cost");
            if(!lua_isnil(L,-1)){lua_pop(L,2);return 0;}
            lua_pop(L,1);
#else
            lua_pop(L,1);return 0;
#endif
        } else {lua_pop(L,1);return 0;}
    }
    lua_pop(L,1);
#else
    lua_getfield(L,root,"target");
    if (!lua_isnil(L,-1)) {lua_pop(L,1);return 0;}
    lua_pop(L,1);
#endif
    lua_getfield(L,root,"resolve");
    if(lua_istable(L,-1)) {
        int specification=lua_gettop(L);
        lua_getfield(L,specification,"native");
        if(!lua_isnil(L,-1)) {
            static const char *const forbidden[]={"cost","condition","on","observe"};
            size_t length=0;unsigned field;
            const char *name=lua_type(L,-1)==LUA_TSTRING?lua_tolstring(L,-1,&length):NULL;
            unsigned procedure=0u;
            int valid;
            if(name && length==20u && !memcmp(name,"shuffle_all_banished",20u))
                procedure=TF1_LUA_PROCEDURE_SHUFFLE_ALL_BANISHED;
#if defined(TF1_LUA_NATIVE_SELECTION) && defined(TF1_LUA_NATIVE_V2) && defined(TF1_LUA_RUNTIME_CTX) && defined(TF1_LUA_COST_V1)
            else if(name && length==26u && !memcmp(name,"set_deck_spell_and_shuffle",26u))
                procedure=TF1_LUA_PROCEDURE_SET_DECK_SPELL_AND_SHUFFLE;
            else if(name && length==31u && !memcmp(name,"special_summon_deck_and_shuffle",31u))
                procedure=TF1_LUA_PROCEDURE_SPECIAL_SUMMON_DECK_AND_SHUFFLE;
            else if(name && length==40u && !memcmp(name,"special_summon_deck_facedown_and_shuffle",40u))
                procedure=TF1_LUA_PROCEDURE_SPECIAL_SUMMON_DECK_FACEDOWN_AND_SHUFFLE;
#endif
            valid=procedure!=0u;
            lua_pop(L,1);
            if(!valid || (group!=0u && group!=3u) || !only_keys(L,specification,"native",NULL)) {lua_pop(L,1);return 0;}
            for(field=0;field<sizeof(forbidden)/sizeof(*forbidden);++field) {
                lua_getfield(L,root,forbidden[field]);valid=lua_isnil(L,-1);lua_pop(L,1);
                if(!valid){lua_pop(L,1);return 0;}
            }
            if(procedure==TF1_LUA_PROCEDURE_SHUFFLE_ALL_BANISHED) {
                lua_getfield(L,root,"target");valid=lua_isnil(L,-1);lua_pop(L,1);
                if(!valid){lua_pop(L,1);return 0;}
            } else {
#ifdef TF1_LUA_COST_V1
                if(off_field_zone!=TF1_ZONE_DECK || dynamic_target ||
                   off_field_kind!=(procedure==TF1_LUA_PROCEDURE_SET_DECK_SPELL_AND_SHUFFLE?4u:1u)) {
                    lua_pop(L,1);return 0;
                }
#else
                lua_pop(L,1);return 0;
#endif
            }
            lua_pop(L,1);memset(program,0,sizeof(*program));
            program->card_id=card_id;program->group=(uint8_t)group;
            program->native_procedure=(uint8_t)procedure;
#ifdef TF1_LUA_COST_V1
            program->off_field_zone=(uint8_t)off_field_zone;
            program->off_field_kind=(uint8_t)off_field_kind;
#endif
            return 1;
        }
        lua_pop(L,1);
    }
#ifdef TF1_LUA_COST_V1
    if (dynamic_condition && !lua_isfunction(L,-1)) {lua_pop(L,1);return 0;}
#endif
#ifndef TF1_LUA_RUNTIME_CTX
    if (lua_isfunction(L,-1)) {
        TF1_LUA_LOG("[TF1M] 5G5.2 card=%u resolve=function requires LUA_RUNTIME_CTX=1\n",(unsigned)card_id);
        lua_pop(L,1);
        return 0;
    }
#endif
#ifdef TF1_LUA_RUNTIME_CTX
    if (lua_isfunction(L,-1)) {
        lua_pop(L,1);
        memset(program,0,sizeof(*program));
        program->card_id=card_id;
        program->group=(uint8_t)group;
        program->runtime_mode=1;
#ifdef TF1_FUSION_TRIGGER_PROBE
        program->on_kind=on_kind;
        program->event_mask=event_mask;
        program->extended_event_mask=extended_event_mask;
#ifdef TF1_NATIVE_NORMAL_OTHER
        program->observe_normal=observe_normal;
        program->observe_flip=observe_flip;
        program->observe_special=observe_special;
#endif
#endif
#ifdef TF1_LUA_COST_V1
        program->dynamic_cost=(uint8_t)dynamic_cost;
        program->dynamic_condition=(uint8_t)dynamic_condition;
        program->dynamic_target=(uint8_t)dynamic_target;
        program->off_field_zone=(uint8_t)off_field_zone;
        program->off_field_kind=(uint8_t)off_field_kind;
        if (!dynamic_cost && !compile_native_cost(L,root,&program->cost)) return 0;
#endif
        return 1;
    }
#endif
#ifdef TF1_LUA_COST_V1
    if(off_field_zone){lua_pop(L,1);return 0;} /* requires a runtime resolve callback */
    if (dynamic_target) {lua_pop(L,1);return 0;}
#endif
    if (!lua_istable(L,-1) || lua_rawlen(L,-1)<1 ||
        lua_rawlen(L,-1)>TF1_LUA_NATIVE_MAX_OPERATIONS) { lua_pop(L,1); return 0; }
    seq=lua_gettop(L);
    /* Reject sparse arrays and extra non-numeric fields. */
    lua_pushnil(L);
    while(lua_next(L,seq)!=0) {
        if (!lua_isinteger(L,-2) || lua_tointeger(L,-2)<1 ||
            (unsigned)lua_tointeger(L,-2)>lua_rawlen(L,seq)) {
            lua_pop(L,2); lua_pop(L,1); return 0;
        }
        lua_pop(L,1);
    }
    memset(program,0,sizeof(*program));
    program->card_id=card_id; program->group=(uint8_t)group;
    program->count=(uint8_t)lua_rawlen(L,seq);
#ifdef TF1_LUA_COST_V1
    program->dynamic_cost=(uint8_t)dynamic_cost;
    program->dynamic_condition=(uint8_t)dynamic_condition;
    if (!dynamic_cost && !compile_native_cost(L,root,&program->cost)) { lua_pop(L,1); return 0; }
#endif
    for (i=0;i<program->count;++i) {
        const char *op;
        lua_rawgeti(L,seq,(lua_Integer)i+1);
        if (!lua_istable(L,-1) || !only_keys3(L,lua_gettop(L),"op","amount","player")) {
            lua_pop(L,2); return 0;
        }
        lua_getfield(L,-1,"op");
        op=lua_type(L,-1)==LUA_TSTRING ? lua_tostring(L,-1):NULL;
        if (op && strcmp(op,"gain_lp")==0) program->operations[i].op=TF1_LUA_NATIVE_GAIN_LP;
        else if(op && strcmp(op,"draw")==0) program->operations[i].op=TF1_LUA_NATIVE_DRAW;
        else { lua_pop(L,3); return 0; }
        lua_pop(L,1);
        lua_getfield(L,-1,"amount");
        if (!lua_isinteger(L,-1) || lua_tointeger(L,-1)<1 ||
            lua_tointeger(L,-1)>(program->operations[i].op==TF1_LUA_NATIVE_DRAW ? 5 : 16000)) {
            lua_pop(L,3); return 0;
        }
        program->operations[i].argument=(uint16_t)lua_tointeger(L,-1);
        lua_pop(L,1); /* amount */
        lua_getfield(L,-1,"player");
        if (lua_type(L,-1)!=LUA_TSTRING) { lua_pop(L,3); return 0; }
        {
            const char *player=lua_tostring(L,-1);
            if (strcmp(player,"self")==0) program->operations[i].player=TF1_LUA_PLAYER_SELF;
            else if (strcmp(player,"opponent")==0) program->operations[i].player=TF1_LUA_PLAYER_OPPONENT;
            else { lua_pop(L,3); return 0; }
        }
        lua_pop(L,2); /* player, operation */
    }
    lua_pop(L,1);
    return 1;
}
#endif
#endif

static void *bounded_alloc(void *userdata, void *ptr, size_t old_size, size_t new_size) {
    Tf1LuaAllocator *a = (Tf1LuaAllocator *)userdata;
    void *result;
    if (!ptr) old_size = 0; /* Lua specifies a type tag in osize on fresh alloc */
    if (!new_size) {
        if (ptr) { free(ptr); a->allocated -= old_size; }
        return NULL;
    }
#ifdef TF1_HOST_TEST
    if(new_size>old_size && s_test_allocations_before_failure>=0) {
        if(!s_test_allocations_before_failure)return NULL;
        --s_test_allocations_before_failure;
    }
#endif
    if (a->allocated > a->limit ||
        (new_size > old_size && new_size - old_size > a->limit - a->allocated))
        return NULL;
    result = realloc(ptr, new_size);
    if (!result) return NULL;
    if (new_size >= old_size) a->allocated += new_size - old_size;
    else a->allocated -= old_size - new_size;
    return result;
}

static void instruction_hook(lua_State *L, lua_Debug *ar) {
    (void)ar;
    s_instruction_count += TF1_LUA_HOOK_STEP;
    if (s_instruction_count >= TF1_LUA_INSTRUCTION_BUDGET)
        luaL_error(L, "TF1 Lua execution budget exceeded");
}

/* Scalar-only API. No native addresses, no heap/object pointer handles. */
static int lua_tf1_duel_active(lua_State *L) {
    lua_pushboolean(L, s_current_duel != 0);
    return 1;
}
static int lua_tf1_duel_generation(lua_State *L) {
    lua_pushinteger(L, (lua_Integer)s_generation);
    return 1;
}
static int lua_tf1_log(lua_State *L) {
    const char *msg = luaL_checkstring(L, 1);
    char clipped[128];
    unsigned i;
    for (i = 0; i < sizeof(clipped) - 1 && msg[i]; ++i) {
        char c = msg[i];
        clipped[i] = (c >= 32 && c < 127) ? c : '_';
    }
    clipped[i] = 0;
    TF1_LUA_LOG("[TF1M] 5F1 lua: %s\n", clipped);
    return 0;
}

static void copy_global(lua_State *L, const char *name) {
    lua_getglobal(L, name);
    lua_setfield(L, -2, name);
}

/* Collection functions are compiled once with the VM's private base/stdlibs.
 * Only their function objects (not their module table or master _ENV) are
 * exposed to cards. Each card receives distinct tf1/global alias tables.
 * This avoids multiplying Lua bytecode/closure allocations across 24 cards. */
static int install_collection_helpers(lua_State *L) {
    int env = lua_gettop(L);
    int helpers, tf1, rc;
    if (s_collections_ref == 0) {
        rc = luaL_loadbufferx(L, tf1_lua_collections_source,
                             sizeof(tf1_lua_collections_source) - 1u,
                             "@tf1/collections.lua", "t");
        if (rc != LUA_OK) goto error;
        rc = lua_pcall(L, 0, 1, 0);
        if (rc != LUA_OK) goto error;
        if (!lua_istable(L, -1)) {
            lua_pop(L, 1);
            return 0;
        }
        s_collections_ref = luaL_ref(L, LUA_REGISTRYINDEX);
    }
    lua_rawgeti(L, LUA_REGISTRYINDEX, s_collections_ref);
    helpers = lua_gettop(L);
    lua_getfield(L, env, "tf1");
    tf1 = lua_gettop(L);
    lua_pushnil(L);
    while (lua_next(L, helpers) != 0) {
        /* Publish canonical tf1.name and short name in this card only. */
        lua_pushvalue(L, -2);
        lua_pushvalue(L, -2);
        lua_settable(L, tf1);
        lua_pushvalue(L, -2);
        lua_pushvalue(L, -2);
        lua_settable(L, env);
        lua_pop(L, 1);
    }
    lua_pop(L, 2); /* tf1, helpers */
    return 1;
error:
    TF1_LUA_LOG("[TF1M] 5G6 helpers init failed: %s\n",
                lua_tostring(L, -1) ? lua_tostring(L, -1) : "unknown");
    lua_pop(L, 1);
    return 0;
}

#if defined(TF1_FUSION_TRIGGER_PROBE) && defined(TF1_LUA_MINIMAL_TEST)
/* 5G10.9: event-contract helpers are pure worker-side functions. The native
 * Group-1 callback has NOT been classified as a general summon-method event.
 * Code 8 supports the GENERIC "special" classification, never "fusion" or
 * "ritual" without separately validated native provenance.
 * Unknown methods fail closed rather than assuming a card type implies method.
 * This helper is intentionally not an event generator or a native hook. */
static int lua_summon_type(lua_State *L) {
    const char *kind;
    int result=0;
    if (lua_gettop(L)!=2 || !lua_istable(L,1) || lua_type(L,2)!=LUA_TSTRING)
        return luaL_error(L,"summon_type(event, method) expected");
    kind=lua_tostring(L,2);
    if (strcmp(kind,"normal") && strcmp(kind,"flip") && strcmp(kind,"special") &&
        strcmp(kind,"fusion") && strcmp(kind,"ritual") && strcmp(kind,"revival") && strcmp(kind,"deck") &&
        strcmp(kind,"banished_return"))
        return luaL_error(L,"unsupported summon type");
    lua_getfield(L,1,"type");
    if (lua_type(L,-1)==LUA_TSTRING &&
        strcmp(lua_tostring(L,-1),"monster_summoned")==0) {
        lua_pop(L,1);
        lua_getfield(L,1,"native_code");
        if(lua_isinteger(L,-1)) {
            lua_Integer code=lua_tointeger(L,-1);
            if ((strcmp(kind,"normal")==0 && code==TF1_NATIVE_EVENT_NORMAL_SUMMON) ||
                (strcmp(kind,"flip")==0 && code==TF1_NATIVE_EVENT_FLIP_SUMMON) ||
                (strcmp(kind,"special")==0 && code==TF1_NATIVE_EVENT_SPECIAL_SUMMON)) result=1;
        }
        lua_pop(L,1);
        lua_getfield(L,1,"summon_method");
        if(lua_type(L,-1)==LUA_TSTRING && strcmp(kind,lua_tostring(L,-1))==0) result=1;
        lua_pop(L,1);
        lua_getfield(L,1,"summon");
        if (lua_istable(L,-1)) {
            /* Compatibility with scripts supplying a nested summon descriptor. */
            lua_getfield(L,-1,"method");
            if (lua_type(L,-1)==LUA_TSTRING &&
                strcmp(kind,lua_tostring(L,-1))==0) result=1;
            lua_pop(L,1);
            if (!result) {
                lua_getfield(L,-1,"kind");
                if (lua_type(L,-1)==LUA_TSTRING &&
                    strcmp(kind,lua_tostring(L,-1))==0) result=1;
                lua_pop(L,1);
            }
        }
    }
    lua_pop(L,1);
    lua_pushboolean(L,result);
    return 1;
}
#endif /* TF1_FUSION_TRIGGER_PROBE */

#if defined(TF1_LUA_RUNTIME_CTX) && defined(TF1_LUA_NATIVE_V2)
/* Opaque per-callback physical identity. Serial stays private to Lua.
 * References compare by (duel generation, controller, card ID, serial),
 * not printed card ID alone. The original self-only path is preserved. */
typedef struct Tf1LuaSourceRef {
    uint16_t card_id,controller,serial;
    uint16_t reserved;
    uint32_t generation;
} Tf1LuaSourceRef;
static int runtime_source_eq(lua_State *L) {
    const Tf1LuaSourceRef *a=(const Tf1LuaSourceRef*)luaL_checkudata(L,1,"tf1.source_ref");
    const Tf1LuaSourceRef *b=(const Tf1LuaSourceRef*)luaL_checkudata(L,2,"tf1.source_ref");
    lua_pushboolean(L,a->card_id==b->card_id && a->controller==b->controller &&
        a->serial==b->serial && a->generation==b->generation);
    return 1;
}
static int runtime_source_index(lua_State *L) {
    const Tf1LuaSourceRef *r=(const Tf1LuaSourceRef *)luaL_checkudata(L,1,"tf1.source_ref");
    const char *key=luaL_checkstring(L,2);
    if (!strcmp(key,"id")) lua_pushinteger(L,(lua_Integer)r->card_id);
    else if (!strcmp(key,"controller")) lua_pushinteger(L,(lua_Integer)r->controller);
    else lua_pushnil(L);
    return 1;
}
static int runtime_source_readonly(lua_State *L) {
    (void)L;
    return luaL_error(L,"card references are read-only");
}
static void runtime_push_source_ref(lua_State *L,const Tf1LuaRuntimeSnapshot *snapshot) {
    Tf1LuaSourceRef *r=(Tf1LuaSourceRef *)lua_newuserdatauv(L,sizeof(*r),0);
    r->card_id=snapshot->card_id;
    r->controller=snapshot->controller;
    r->serial=snapshot->source_serial;
    r->reserved=0u;
    r->generation=snapshot->generation;
    if (luaL_newmetatable(L,"tf1.source_ref")) {
        lua_pushcfunction(L,runtime_source_index);lua_setfield(L,-2,"__index");
        lua_pushcfunction(L,runtime_source_readonly);lua_setfield(L,-2,"__newindex");
        lua_pushcfunction(L,runtime_source_eq);lua_setfield(L,-2,"__eq");
        lua_pushstring(L,"tf1.card");lua_setfield(L,-2,"__metatable");
    }
    lua_setmetatable(L,-2);
}
#ifdef TF1_NATIVE_NORMAL_OTHER
static void runtime_push_event_ref(lua_State *L,const Tf1LuaRuntimeSnapshot *snapshot,
                                   unsigned id,unsigned player,unsigned serial) {
    Tf1LuaSourceRef *r=(Tf1LuaSourceRef*)lua_newuserdatauv(L,sizeof(*r),0);
    r->card_id=id;
    r->controller=player;
    r->serial=serial;
    r->generation=snapshot->generation;
    r->reserved=0u;
    lua_getfield(L,LUA_REGISTRYINDEX,"tf1.source_ref");
    lua_setmetatable(L,-2);
}
#endif
#endif

/* A mistyped EVENT.NAME must fail to load. Otherwise Lua evaluates the
 * nonexistent key to nil, indistinguishable from a legacy omitted `on`. */
/* An empty EVENT proxy plus __index makes *all* symbols immutable.
 * A metatable on a table with stored keys would NOT protect existing keys:
 * Lua bypasses __newindex when writing a key that is already present. */
static int lua_event_symbol_lookup(lua_State *L) {
    const char *key=lua_tostring(L,2);
    if(key && strcmp(key,"STANDBY_PHASE")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_STANDBY_PHASE);
    else if(key && strcmp(key,"END_PHASE")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_END_PHASE);
    else if(key && strcmp(key,"NORMAL_SUMMON")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_NORMAL_SUMMON);
    else if(key && strcmp(key,"FLIP_SUMMON")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_FLIP_SUMMON);
    else if(key && strcmp(key,"SPECIAL_SUMMON")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_SPECIAL_SUMMON);
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
    else if(key && strcmp(key,"ATTACK_DECLARED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_ATTACK_DECLARED);
    else if(key && strcmp(key,"DAMAGE_STEP_STARTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DAMAGE_STEP_STARTED);
    else if(key && strcmp(key,"NORMAL_SUMMON_ATTEMPT")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_NORMAL_SUMMON_ATTEMPT);
    else if(key && strcmp(key,"FLIP_SUMMON_ATTEMPT")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_FLIP_SUMMON_ATTEMPT);
    else if(key && strcmp(key,"SPECIAL_SUMMON_ATTEMPT")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_SPECIAL_SUMMON_ATTEMPT);
    else if(key && strcmp(key,"CHAIN_LINK_RESOLUTION_ENDED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_CHAIN_LINK_RESOLUTION_ENDED);
    else if(key && strcmp(key,"CHAIN_LINK_NEGATED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_CHAIN_LINK_NEGATED);
    else if(key && strcmp(key,"SPELL_TRAP_EFFECT_ACTIVATED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_SPELL_TRAP_EFFECT_ACTIVATED);
    else if(key && strcmp(key,"SPELL_TRAP_ACTIVATED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_SPELL_TRAP_ACTIVATED);
    else if(key && strcmp(key,"CHAIN_LINK_ACCEPTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_CHAIN_LINK_ACCEPTED);
    else if(key && strcmp(key,"HAND_EFFECT_REQUEST_ADMITTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_HAND_EFFECT_REQUEST_ADMITTED);
    else if(key && strcmp(key,"DRAW_PHASE_STARTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DRAW_PHASE_STARTED);
    else if(key && strcmp(key,"STANDBY_PHASE_STARTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_STANDBY_PHASE_STARTED);
    else if(key && strcmp(key,"END_PHASE_STARTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_END_PHASE_STARTED);
    else if(key && strcmp(key,"MAIN_PHASE_1_STARTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_MAIN_PHASE_1_STARTED);
    else if(key && strcmp(key,"MAIN_PHASE_2_STARTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_MAIN_PHASE_2_STARTED);
    else if(key && strcmp(key,"BATTLE_PHASE_SKIPPED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_BATTLE_PHASE_SKIPPED);
    else if(key && strcmp(key,"BATTLE_PHASE_STARTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_BATTLE_PHASE_STARTED);
    else if(key && strcmp(key,"TURN_CHANGED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_TURN_CHANGED);
    else if(key && strcmp(key,"HAND_VISIBILITY_CHANGED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED);
    else if(key && strcmp(key,"HAND_SHUFFLED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_HAND_SHUFFLED);
    else if(key && strcmp(key,"DECK_REORDERED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DECK_REORDERED);
    else if(key && strcmp(key,"ADDED_TO_DECK")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_ADDED_TO_DECK);
    else if(key && strcmp(key,"ADDED_TO_FUSION_DECK")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_ADDED_TO_FUSION_DECK);
    else if(key && strcmp(key,"DECK_SHUFFLED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DECK_SHUFFLED);
    else if(key && strcmp(key,"BATTLE_DAMAGE_PENDING")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_BATTLE_DAMAGE_PENDING);
    else if(key && strcmp(key,"DAMAGE_CALCULATION")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DAMAGE_CALCULATION);
    else if(key && strcmp(key,"BATTLE_STEP")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_BATTLE_STEP);
    else if(key && strcmp(key,"OFF_FIELD_EFFECT_REQUEST_ADMITTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_OFF_FIELD_EFFECT_REQUEST_ADMITTED);
    else if(key && strcmp(key,"BATTLE_CLEANUP_COMPLETED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_BATTLE_CLEANUP_COMPLETED);
    else if(key && strcmp(key,"FUSION_MATERIALS_RECORDED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_FUSION_MATERIALS_RECORDED);
    else if(key && strcmp(key,"COPIED_SPELL_RESOLUTION_ENDED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_COPIED_SPELL_RESOLUTION_ENDED);
    else if(key && strcmp(key,"TRIBUTE_COMMITTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_TRIBUTE_COMMITTED);
    else if(key && strcmp(key,"TRIBUTE_REQUEST_ADMITTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED);
    else if(key && strcmp(key,"RELATION_REMOVED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_RELATION_REMOVED);
    else if(key && strcmp(key,"RELATION_ESTABLISHED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_RELATION_ESTABLISHED);
    else if(key && strcmp(key,"CARD_BANISHED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_CARD_BANISHED);
    else if(key && strcmp(key,"HAND_DISCARD")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_HAND_DISCARD);
    else if(key && strcmp(key,"ADDED_TO_HAND")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_ADDED_TO_HAND);
    else if(key && strcmp(key,"SPELL_TRAP_SET")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_SPELL_TRAP_SET);
    else if(key && strcmp(key,"MAIN_PHASE_END_FINAL")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_MAIN_PHASE_END_FINAL);
    else if(key && strcmp(key,"DRAW_PHASE")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DRAW_PHASE);
    else if(key && strcmp(key,"MAIN_PHASE_END_EARLY")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_MAIN_PHASE_END_EARLY);
    else if(key && strcmp(key,"BATTLE_PHASE_END")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_BATTLE_PHASE_END);
    else if(key && strcmp(key,"LP_GAINED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_LP_GAINED);
    else if(key && strcmp(key,"ATK_PENALTY_APPLIED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_ATK_PENALTY_APPLIED);
    else if(key && strcmp(key,"SPELL_TRAP_FACE_CHANGED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_SPELL_TRAP_FACE_CHANGED);
    else if(key && strcmp(key,"COUNTERS_CLEARED_ON_SET")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_COUNTERS_CLEARED_ON_SET);
    else if(key && strcmp(key,"COUNTERS_CHANGED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_COUNTERS_CHANGED);
    else if(key && strcmp(key,"DRAW_REDIRECTED_TO_FUSION_DECK")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DRAW_REDIRECTED_TO_FUSION_DECK);
    else if(key && strcmp(key,"DRAW_BATCH_COMPLETED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DRAW_BATCH_COMPLETED);
    else if(key && strcmp(key,"DRAW_REQUEST_ADMITTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DRAW_REQUEST_ADMITTED);
    else if(key && strcmp(key,"DRAW_SHORTFALL")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DRAW_SHORTFALL);
    else if(key && strcmp(key,"FIELD_DEPARTURE_COMMITTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_FIELD_DEPARTURE_COMMITTED);
    else if(key && strcmp(key,"BANISHED_DEPARTURE")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_BANISHED_DEPARTURE);
    else if(key && strcmp(key,"FUSION_DECK_DEPARTURE")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_FUSION_DECK_DEPARTURE);
    else if(key && strcmp(key,"HAND_DEPARTURE")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_HAND_DEPARTURE);
    else if(key && strcmp(key,"DECK_DEPARTURE")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DECK_DEPARTURE);
    else if(key && strcmp(key,"GRAVEYARD_DEPARTURE")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_GRAVEYARD_DEPARTURE);
    else if(key && strcmp(key,"TOKEN_REMOVED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_TOKEN_REMOVED);
    else if(key && strcmp(key,"TOKEN_PLACED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_TOKEN_PLACED);
    else if(key && strcmp(key,"BATTLE_ATK_PENALTY_APPLIED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_BATTLE_ATK_PENALTY_APPLIED);
    else if(key && strcmp(key,"EXARION_UNIVERSE_PENALTY_APPLIED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_EXARION_UNIVERSE_PENALTY_APPLIED);
    else if(key && strcmp(key,"AMAZONESS_BLOWPIPER_PENALTY_APPLIED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_AMAZONESS_BLOWPIPER_PENALTY_APPLIED);
    else if(key && strcmp(key,"ROCKET_WARRIOR_PENALTY_APPLIED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_ROCKET_WARRIOR_PENALTY_APPLIED);
    else if(key && strcmp(key,"BATTLE_PROTECTION_APPLIED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_BATTLE_PROTECTION_APPLIED);
    else if(key && strcmp(key,"MAIN_SEQUENCE_ENDED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_MAIN_SEQUENCE_ENDED);
    else if(key && strcmp(key,"END_PHASE_ENDED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_END_PHASE_ENDED);
    else if(key && strcmp(key,"DRAW_PHASE_ENDED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DRAW_PHASE_ENDED);
    else if(key && strcmp(key,"STANDBY_PHASE_ENDED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_STANDBY_PHASE_ENDED);
    else if(key && strcmp(key,"TURN_SKIP_CLEARED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_TURN_SKIP_CLEARED);
    else if(key && strcmp(key,"TURN_SKIP_APPLIED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_TURN_SKIP_APPLIED);
    else if(key && strcmp(key,"END_PHASE_SKIPPED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_END_PHASE_SKIPPED);
    else if(key && strcmp(key,"MAIN_PHASE_1_SKIPPED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_MAIN_PHASE_1_SKIPPED);
    else if(key && strcmp(key,"STANDBY_PHASE_SKIPPED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_STANDBY_PHASE_SKIPPED);
    else if(key && strcmp(key,"DRAW_PHASE_SKIPPED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DRAW_PHASE_SKIPPED);
    else if(key && strcmp(key,"ATTACK_REDECLARED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_ATTACK_REDECLARED);
    else if(key && strcmp(key,"DIRECT_ATTACK_DECLARED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DIRECT_ATTACK_DECLARED);
    else if(key && strcmp(key,"ATTACK_TARGETED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_ATTACK_TARGETED);
    else if(key && strcmp(key,"CARD_REVEAL_REQUESTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_CARD_REVEAL_REQUESTED);
    else if(key && strcmp(key,"COINS_TOSSED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_COINS_TOSSED);
    else if(key && strcmp(key,"DIE_ROLLED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DIE_ROLLED);
    else if(key && strcmp(key,"FIELD_ENVIRONMENT_CHANGED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_FIELD_ENVIRONMENT_CHANGED);
    else if(key && strcmp(key,"BATTLE_STATE_FLAG_CHANGED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_BATTLE_STATE_FLAG_CHANGED);
    else if(key && strcmp(key,"CARD_DESCRIPTOR_ID_CLEARED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_CARD_DESCRIPTOR_ID_CLEARED);
    else if(key && strcmp(key,"BATTLE_BUFFER_CARD_ID_CHANGED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_BATTLE_BUFFER_CARD_ID_CHANGED);
    else if(key && strcmp(key,"OFF_FIELD_CARD_ID_CHANGED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_OFF_FIELD_CARD_ID_CHANGED);
    else if(key && strcmp(key,"FIELD_CARD_ID_CHANGED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_FIELD_CARD_ID_CHANGED);
    else if(key && strcmp(key,"HAND_CARD_REVEAL_REQUESTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_HAND_CARD_REVEAL_REQUESTED);
    else if(key && strcmp(key,"DECKS_REVERSED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DECKS_REVERSED);
    else if(key && strcmp(key,"SOURCE_ZONE_REORDERED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_SOURCE_ZONE_REORDERED);
    else if(key && strcmp(key,"FIELD_MONSTERS_SHUFFLED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_FIELD_MONSTERS_SHUFFLED);
    else if(key && strcmp(key,"LP_ASSIGNED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_LP_ASSIGNED);
    else if(key && strcmp(key,"BATTLE_DAMAGE_CANCELLED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_BATTLE_DAMAGE_CANCELLED);
    else if(key && strcmp(key,"LP_DEDUCTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_LP_DEDUCTED);
    else if(key && strcmp(key,"LP_PAID")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_LP_PAID);
    else if(key && strcmp(key,"EFFECT_DAMAGE")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_EFFECT_DAMAGE);
    else if(key && strcmp(key,"BATTLE_DAMAGE")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_BATTLE_DAMAGE);
    else if(key && strcmp(key,"MONSTER_TURNED_DOWN")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_MONSTER_TURNED_DOWN);
    else if(key && strcmp(key,"MONSTER_SET")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_MONSTER_SET);
    else if(key && strcmp(key,"BATTLE_REVEAL_REQUESTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_BATTLE_REVEAL_REQUESTED);
    else if(key && strcmp(key,"SPELL_TRAP_REQUEST_ADMITTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_SPELL_TRAP_REQUEST_ADMITTED);
    else if(key && strcmp(key,"FORCED_ACTIVATION_REQUESTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_FORCED_ACTIVATION_REQUESTED);
    else if(key && strcmp(key,"DIAMOND_DUDE_PROXY_REQUESTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DIAMOND_DUDE_PROXY_REQUESTED);
    else if(key && strcmp(key,"ATTACK_NEGATED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_ATTACK_NEGATED);
    else if(key && strcmp(key,"BATTLE_PARTICIPANT_BUFFERED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_BUFFERED);
    else if(key && strcmp(key,"BATTLE_PARTICIPANT_RETURNED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_RETURNED);
    else if(key && strcmp(key,"DECK_GRAVEYARD_EXCHANGED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DECK_GRAVEYARD_EXCHANGED);
    else if(key && strcmp(key,"CONTROL_EXCHANGED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_CONTROL_EXCHANGED);
    else if(key && strcmp(key,"CONTROL_CHANGED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_CONTROL_CHANGED);
    else if(key && strcmp(key,"DECK_MILLED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DECK_MILLED);
    else if(key && strcmp(key,"MONSTER_REVEALED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_MONSTER_REVEALED);
    else if(key && strcmp(key,"POSITION_CHANGED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_POSITION_CHANGED);
    else if(key && strcmp(key,"DRAW")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DRAW);
    else if(key && strcmp(key,"SENT_TO_GRAVEYARD")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_SENT_TO_GRAVEYARD);
    else if(key && strcmp(key,"DESTRUCTION_REQUESTED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_DESTRUCTION_REQUESTED);
    else if(key && strcmp(key,"FIELD_DEPARTURE")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_FIELD_DEPARTURE);
    else if(key && strcmp(key,"BATTLE_DESTROYED")==0)
        lua_pushinteger(L,(lua_Integer)TF1_NATIVE_EVENT_BATTLE_DESTROYED);
#endif
    else return luaL_error(L,"unknown EVENT.%s",key?key:"<non-string>");
    return 1;
}
static int lua_event_symbol_readonly(lua_State *L) {
    (void)L;
    return luaL_error(L,"EVENT constants are read-only");
}

/* Per-script environment. No io/os/debug/package/require/load/dofile.
 * Tables for math/string/table/utf8 are not shared between cards. */
static int make_environment(lua_State *L, uint16_t card_id) {
    static const char *const builtins[] = {
        "assert", "error", "ipairs", "pairs", "next", "type", "tostring",
        "tonumber", "select", "pcall", "xpcall", NULL
    };
    static const char *const libs[] = {"math", "string", "table", "utf8", NULL};
    unsigned i;
    lua_newtable(L); /* environment */
    for (i = 0; builtins[i]; ++i) copy_global(L, builtins[i]);
    for (i = 0; libs[i]; ++i) {
        /* Copy functions into an independent library table. */
        lua_getglobal(L, libs[i]);
        lua_newtable(L);
        lua_pushnil(L);
        while (lua_next(L, -3) != 0) {
            lua_pushvalue(L, -2);
            lua_insert(L, -2);
            lua_settable(L, -4);
        }
        lua_remove(L, -2);
        lua_setfield(L, -2, libs[i]);
    }
    lua_newtable(L); /* tf1 */
    lua_pushinteger(L, (lua_Integer)card_id);
    lua_setfield(L, -2, "card_id");
    lua_pushcfunction(L, lua_tf1_log);
    lua_setfield(L, -2, "log");
    lua_pushinteger(L, (lua_Integer)TF1_LUA_BRIDGE_VERSION);
    lua_setfield(L, -2, "bridge_version");
    lua_pushcfunction(L, lua_tf1_duel_active);
    lua_setfield(L, -2, "duel_active");
    lua_pushcfunction(L, lua_tf1_duel_generation);
    lua_setfield(L, -2, "duel_generation");
    lua_setfield(L, -2, "tf1");
    /* Per-card read-only EVENT proxy. Author scripts cannot silently mutate
     * EVENT.NORMAL_SUMMON (or any other exposed native event name). */
    lua_newtable(L); /* empty EVENT proxy */
    lua_newtable(L); /* protected metatable */
    lua_pushcfunction(L,lua_event_symbol_lookup);
    lua_setfield(L,-2,"__index");
    lua_pushcfunction(L,lua_event_symbol_readonly);
    lua_setfield(L,-2,"__newindex");
    lua_pushstring(L,"tf1.EVENT");lua_setfield(L,-2,"__metatable");
    lua_setmetatable(L,-2);
    lua_setfield(L,-2,"EVENT");
#ifdef TF1_LUA_MINIMAL_TEST
    lua_pushcfunction(L, lua_author_effect);
    lua_setfield(L, -2, "effect");
#ifdef TF1_FUSION_TRIGGER_PROBE
    lua_pushcfunction(L,lua_summon_type);
    lua_setfield(L,-2,"summon_type");
#endif
    lua_pushcfunction(L, lua_author_gain_lp);
    lua_setfield(L, -2, "gain_lp");
#ifdef TF1_LUA_NATIVE_V2
    lua_pushcfunction(L, lua_author_draw);
    lua_setfield(L,-2,"draw");
#ifdef TF1_LUA_COST_V1
    lua_pushcfunction(L,lua_author_pay_lp);
    lua_setfield(L,-2,"pay_lp");
    lua_pushcfunction(L,lua_author_discard);
    lua_setfield(L,-2,"discard");
    lua_pushcfunction(L,lua_author_release);
    lua_setfield(L,-2,"release");
#endif
#endif
#endif
    return install_collection_helpers(L);
}

static int valid_effect_table(lua_State *L, uint16_t card_id) {
    int ok = 1;
    if (!lua_istable(L, -1)) return 0;
    lua_getfield(L, -1, "card_id");
#ifdef TF1_VANILLA_HERO_BATCH
    if (lua_isnil(L,-1) && tf1_manifest_find(card_id)) {
        lua_pop(L,1);
        lua_pushinteger(L,(lua_Integer)card_id);
        lua_setfield(L,-2,"card_id"); /* internal compatibility; not authored */
        lua_pushinteger(L,(lua_Integer)card_id);
    }
#endif
    if (!lua_isinteger(L, -1) || lua_tointeger(L, -1) != (lua_Integer)card_id)
        ok = 0;
    lua_pop(L, 1);
    {
        const char *fields[] = {"on_fusion_summoned", "on_duel_start", "on_duel_end", "on_duel_result"};
        unsigned i;
        for (i = 0; i < sizeof(fields)/sizeof(fields[0]); ++i) {
            lua_getfield(L, -1, fields[i]);
            if (!lua_isnil(L, -1) && !lua_isfunction(L, -1)) ok = 0;
            lua_pop(L, 1);
        }
    }
    return ok;
}

int tf1_lua_start(void) {
    if (s_vm) return 1;
    memset(&s_allocator, 0, sizeof(s_allocator));
    s_allocator.limit = TF1_LUA_MEMORY_BUDGET;
    s_vm = lua_newstate(bounded_alloc, &s_allocator);
    if (!s_vm) return -1;
    s_collections_ref = 0;
#ifdef TF1_LUA_RUNTIME_CTX
#ifndef TF1_HOST_TEST
    s_runtime_sema=sceKernelCreateSema("TF1LuaCtx",0,1,1,NULL);
    if (s_runtime_sema<0) { lua_close(s_vm);s_vm=NULL;return -2; }
#endif
#endif
    /* Lua standard libraries are opened once into the private master VM.
       Script environments receive only selected functions, never globals. */
    luaL_requiref(s_vm, "_G", luaopen_base, 1); lua_pop(s_vm, 1);
    luaL_requiref(s_vm, LUA_MATHLIBNAME, luaopen_math, 1); lua_pop(s_vm, 1);
    luaL_requiref(s_vm, LUA_STRLIBNAME, luaopen_string, 1); lua_pop(s_vm, 1);
    luaL_requiref(s_vm, LUA_TABLIBNAME, luaopen_table, 1); lua_pop(s_vm, 1);
    luaL_requiref(s_vm, LUA_UTF8LIBNAME, luaopen_utf8, 1); lua_pop(s_vm, 1);
    TF1_LUA_LOG("[TF1M] 5F1 vm ready lua=%s heap=%u bridge=%u\n", LUA_VERSION, (unsigned)TF1_LUA_MEMORY_BUDGET, TF1_LUA_BRIDGE_VERSION);
#ifdef TF1_LUA_NATIVE_V2
#ifdef TF1_LUA_RUNTIME_CTX
    TF1_LUA_LOG("[TF1M] 5G5.2 compile flags: runtime=1\n");
#else
    TF1_LUA_LOG("[TF1M] 5G5.2 compile flags: runtime=0\n");
#endif
#ifdef TF1_LUA_COST_V1
    TF1_LUA_LOG("[TF1M] 5G5.2 compile flags: lp_cost=1\n");
#else
    TF1_LUA_LOG("[TF1M] 5G5.2 compile flags: lp_cost=0\n");
#endif
#ifdef TF1_LUA_FIELD_QUERY
    TF1_LUA_LOG("[TF1M] 5G6.1 compile flags: field_query=1\n");
#else
    TF1_LUA_LOG("[TF1M] 5G6.1 compile flags: field_query=0\n");
#endif
#endif
    return 0;
}

#ifndef TF1_HOST_TEST
static int read_script(const char *path, char *out, size_t cap, size_t *size) {
    SceUID f = sceIoOpen(path, PSP_O_RDONLY, 0);
    int got = 0;
    int n;
    if (f < 0) return 0;
    while (got < (int)cap) {
        n = sceIoRead(f, out + got, (int)cap - got);
        if (n < 0) { sceIoClose(f); return -1; }
        if (!n) break;
        got += n;
    }
    n = sceIoRead(f, out + got, 1);
    sceIoClose(f);
    if (n != 0 || !got) return -2;
    *size = (size_t)got;
    return 1;
}
#else
static int read_script(const char *path, char *out, size_t cap, size_t *size) {
    FILE *f = fopen(path, "rb");
    size_t got;
    int ch;
    if (!f) return 0;
    got = fread(out, 1, cap, f);
    ch = fgetc(f);
    if (ferror(f)) { fclose(f); return -1; }
    fclose(f);
    if (!got || ch != EOF) return -2;
    *size = got;
    return 1;
}
#endif

#ifdef TF1_LUA_NATIVE_V2
#include "tf1_lua_effect_bundle.inc"
#endif

static int load_card_core(uint16_t card_id, const char *path) {
    /* Static buffer: bounded PSP stack, worker thread only. */
    static char source[TF1_LUA_MAX_SCRIPT_BYTES + 1u];
    size_t size = 0;
    int status;
    unsigned i;
#ifdef TF1_LUA_MINIMAL_TEST
#ifndef TF1_LUA_NATIVE_V2
    unsigned minimal_amount = 0u;
#endif
#endif
    if (!s_vm || !path) return -1;
    for (i = 0; i < s_count; ++i) if (s_cards[i].id == card_id) return -2;
    if (s_count >= TF1_LUA_MAX_CARDS) return -3;
#ifdef TF1_LUA_NATIVE_V2
    status=load_effect_bundle(card_id,path);
    if(status!=0)return status;
#endif
    status = read_script(path, source, TF1_LUA_MAX_SCRIPT_BYTES, &size);
    if (status <= 0) {
        if (status < 0) TF1_LUA_LOG("[TF1M] 5F1 card=%u invalid script read=%d\n", card_id, status);
        return status;
    }
    source[size] = 0;
    status = luaL_loadbufferx(s_vm, source, size, path, "t");
    if (status != LUA_OK) goto error;
    if (!make_environment(s_vm, card_id)) {
        lua_pop(s_vm, 2); /* script chunk, invalid environment */
        return -8;
    }
    if (!lua_setupvalue(s_vm, -2, 1)) {
        lua_pop(s_vm, 1); return -4;
    }
    s_instruction_count = 0;
    lua_sethook(s_vm, instruction_hook, LUA_MASKCOUNT, TF1_LUA_HOOK_STEP);
    status = lua_pcall(s_vm, 0, 1, 0);
    lua_sethook(s_vm, NULL, 0, 0);
    if (status != LUA_OK) goto error;
    if (!valid_effect_table(s_vm, card_id)) {
        lua_pop(s_vm, 1);
        TF1_LUA_LOG("[TF1M] 5F1 card=%u invalid effect manifest\n", card_id);
        return -5;
    }
#ifdef TF1_LUA_MINIMAL_TEST
#ifndef TF1_LUA_NATIVE_V2
    if (card_id == 4348u && !compile_dian_keto(s_vm, &minimal_amount)) {
        lua_pop(s_vm, 1);
        TF1_LUA_LOG("[TF1M] 5G2 card=4348 unsupported or invalid native plan; vanilla retained\n");
        return -7;
    }
#else
    {
        Tf1LuaNativeProgram plan;
        unsigned group;
        if (tf1_lua_effect_group(card_id,&group)) {
            if (card_id==4348u) {
                const char *resolve_type;
                const char *cost_type;
                lua_getfield(s_vm,-1,"resolve");
                resolve_type=lua_isfunction(s_vm,-1) ? "function" : (lua_istable(s_vm,-1) ? "table" : (lua_isnil(s_vm,-1) ? "nil" : "other"));
                lua_pop(s_vm,1);
                lua_getfield(s_vm,-1,"cost");
                cost_type=lua_isfunction(s_vm,-1) ? "function" : (lua_istable(s_vm,-1) ? "table" : (lua_isnil(s_vm,-1) ? "nil" : "other"));
                lua_pop(s_vm,1);
                TF1_LUA_LOG("[TF1M] 5G5.2 input 4348 resolve=%s cost=%s\n",resolve_type,cost_type);
            }
            if (!compile_native(s_vm,card_id,&plan) || s_native_count>=TF1_LUA_MAX_CARDS) {
                lua_pop(s_vm,1);
                TF1_LUA_LOG("[TF1M] 5G3 card=%u unsupported program; vanilla retained\n",(unsigned)card_id);
                return -7;
            }
            s_native_programs[s_native_count++]=plan;
#ifdef TF1_FUSION_TRIGGER_PROBE
            if (plan.on_kind==TF1_LUA_ON_SUMMON_AND_STANDBY)
                TF1_LUA_LOG("[TF1TRIG] card=%u on=summon+standby GROUP1_ONLY\n",(unsigned)card_id);
            else if (plan.on_kind==TF1_LUA_ON_STANDBY_PHASE)
                TF1_LUA_LOG("[TF1TRIG] card=%u on=standby GROUP1_ONLY\n",(unsigned)card_id);
            else if (plan.on_kind&TF1_LUA_ON_MONSTER_SUMMONED)
                TF1_LUA_LOG("[TF1TRIG] card=%u on=monster_summoned GROUP1_ONLY\n",(unsigned)card_id);
#endif
#ifdef TF1_LUA_NATIVE_SELECTION
            if (plan.dynamic_target) TF1_LUA_LOG("[TF1M] 5G8.1 native target READY card=%u group=%u\n",
                (unsigned)plan.card_id,(unsigned)plan.group);
#endif
#ifdef TF1_LUA_RUNTIME_CTX
            if (plan.dynamic_cost) TF1_LUA_LOG("[TF1M] 5G7.1 dynamic cost READY card=%u group=%u\n",(unsigned)plan.card_id,(unsigned)plan.group);
#endif
#ifdef TF1_LUA_RUNTIME_CTX
            if (plan.runtime_mode) TF1_LUA_LOG("[TF1M] 5G5 runtime READY card=%u group=%u cost_kind=%u cost_amount=%u\n",
                (unsigned)plan.card_id,(unsigned)plan.group,
                (unsigned)plan.cost.kind, plan.cost.amount);
#endif
            if(plan.native_procedure) {
                TF1_LUA_LOG("[TF1M] native procedure READY card=%u id=%u\n",
                    (unsigned)plan.card_id,(unsigned)plan.native_procedure);
            } else {
#ifdef TF1_LUA_COST_V1
#ifdef TF1_LUA_RUNTIME_CTX
            if (!plan.runtime_mode)
#endif
            TF1_LUA_LOG("[TF1M] 5G4 plan READY card=%u group=%u ops=%u cost_kind=%u cost_amount=%u\n",
                (unsigned)plan.card_id,(unsigned)plan.group,(unsigned)plan.count,
                (unsigned)plan.cost.kind, plan.cost.amount);
#else
#ifdef TF1_LUA_RUNTIME_CTX
            if (!plan.runtime_mode)
#endif
            TF1_LUA_LOG("[TF1M] 5G3 plan READY card=%u group=%u ops=%u\n",
                (unsigned)plan.card_id,(unsigned)plan.group,(unsigned)plan.count);
#endif
            }
        } else {
            /* A script with a gameplay callback must not load successfully
             * without a native entry (e.g. a Normal Monster or an ambiguous
             * original main group). Observer-only scripts remain allowed. */
            int gameplay=0;
            const char *fields[]={"resolve","cost","condition","target"};
            unsigned k;
            for (k=0;k<sizeof(fields)/sizeof(fields[0]);++k) {
                lua_getfield(s_vm,-1,fields[k]);
                gameplay|=!lua_isnil(s_vm,-1);
                lua_pop(s_vm,1);
            }
            if (gameplay) {
                lua_pop(s_vm,1);
                TF1_LUA_LOG("[TF1M] 5G9 card=%u no supported native group; effect rejected\n",(unsigned)card_id);
                return -7;
            }
        }
    }
#endif
#endif
    s_cards[s_count].id = card_id;
    s_cards[s_count].registry_ref = luaL_ref(s_vm, LUA_REGISTRYINDEX);
    s_cards[s_count].callback_disabled = 0;
    ++s_count;
#ifdef TF1_LUA_MINIMAL_TEST
#ifndef TF1_LUA_NATIVE_V2
    if (card_id == 4348u) {
        s_minimal_lp_amount = minimal_amount;
        __sync_synchronize();
        s_minimal_ready = 1;
        TF1_LUA_LOG("[TF1M] 5G2 plan READY card=4348 op=gain_lp amount=%u (worker compiled)\n", minimal_amount);
    }
#endif
#endif
    TF1_LUA_LOG("[TF1M] 5F1 card=%u lua loaded size=%u\n", card_id, (unsigned)size);
    return 1;
error:
    {
        const char *message = lua_tostring(s_vm, -1);
        TF1_LUA_LOG("[TF1M] 5F1 card=%u lua error status=%d message=%s\n",
                    card_id, status, message ? message : "(non-string Lua error)");
    }
    lua_pop(s_vm, 1);
    return -6;
}

/* Protect environment/registry construction too, not only author chunks. */
static int load_card_protected(lua_State *L) {
    uint16_t id=(uint16_t)lua_tointeger(L,1);
    const char *path=(const char*)lua_touserdata(L,2);
    int result=load_card_core(id,path);
    lua_pushinteger(L,result);return 1;
}
int tf1_lua_load_card(uint16_t card_id,const char *path) {
    unsigned prior_count=s_count;
#ifdef TF1_LUA_NATIVE_V2
    unsigned prior_native=s_native_count;
#endif
    int base,status,result;
    if(!s_vm || !path)return -1;
    base=lua_gettop(s_vm);
    lua_pushcfunction(s_vm,load_card_protected);
    lua_pushinteger(s_vm,card_id);lua_pushlightuserdata(s_vm,(void*)path);
    status=lua_pcall(s_vm,2,1,0);lua_sethook(s_vm,NULL,0,0);
    result=status==LUA_OK ? (int)lua_tointeger(s_vm,-1) : -6;
    lua_settop(s_vm,base);
    if(result<0) {
        /* Unpublished slots can have been partly assigned before luaL_ref OOM. */
        s_count=prior_count;
        memset(s_cards+prior_count,0,(TF1_LUA_MAX_CARDS-prior_count)*sizeof(s_cards[0]));
#ifdef TF1_LUA_NATIVE_V2
        s_native_count=prior_native;
        memset(s_native_programs+prior_native,0,
               (TF1_LUA_MAX_CARDS-prior_native)*sizeof(s_native_programs[0]));
#endif
    }
    if(status!=LUA_OK)TF1_LUA_LOG("[TF1LUA] card=%u load allocation failure=%d\n",(unsigned)card_id,status);
    return result;
}

/* Only the worker thread invokes Lua. This bridge receives scalar data only.
 * Returning true from on_fusion_summoned only expresses a request; it does
 * NOT choose targets or modify the game in milestone 5F.1. */
static int call_card_core(Tf1LuaCard *card, const char *name, int fusion, unsigned controller,
                          const Tf1DuelResult *result, unsigned file) {
    int status, outcome=0;
    if (card->callback_disabled) return 0;
    lua_rawgeti(s_vm, LUA_REGISTRYINDEX, card->registry_ref);
    if (file) {
        lua_getfield(s_vm, -1, "__tf1_effects");
        lua_rawgeti(s_vm, -1, file);
        lua_remove(s_vm, -2);
        lua_remove(s_vm, -2);
    }
    lua_getfield(s_vm, -1, name);
    if (lua_isnil(s_vm, -1)) { lua_pop(s_vm, 2); return 0; }
    lua_newtable(s_vm);
    lua_pushinteger(s_vm, (lua_Integer)s_generation);
    lua_setfield(s_vm, -2, "generation");
    lua_pushinteger(s_vm, (lua_Integer)card->id);
    lua_setfield(s_vm, -2, "card_id");
    lua_pushstring(s_vm, fusion ? "fusion_summoned" : name);
    lua_setfield(s_vm, -2, "kind");
    if (fusion) {
        lua_pushinteger(s_vm, (lua_Integer)controller);
        lua_setfield(s_vm, -2, "controller");
    }
    if (result) {
        lua_pushinteger(s_vm, (lua_Integer)result->outcome);
        lua_setfield(s_vm, -2, "outcome");
        lua_pushinteger(s_vm, (lua_Integer)result->reason);
        lua_setfield(s_vm, -2, "reason");
        lua_pushinteger(s_vm, result->turn_player);
        lua_setfield(s_vm, -2, "turn_player");
        if (result->outcome != 3u) {
            lua_pushinteger(s_vm, result->turn_player ^ (result->outcome == 2u));
            lua_setfield(s_vm, -2, "winner");
        }
    }
    s_instruction_count = 0;
    lua_sethook(s_vm, instruction_hook, LUA_MASKCOUNT, TF1_LUA_HOOK_STEP);
    status = lua_pcall(s_vm, 1, fusion ? 1 : 0, 0);
    lua_sethook(s_vm, NULL, 0, 0);
    if (status != LUA_OK) {
        const char *message = lua_tostring(s_vm, -1);
        TF1_LUA_LOG("[TF1M] 5F1 card=%u %s callback error=%d message=%s\n",
                    card->id, name, status, message ? message : "(non-string Lua error)");
        lua_pop(s_vm, 1);
        outcome = -4;
    } else if (fusion) {
        if (!lua_isboolean(s_vm, -1)) {
            TF1_LUA_LOG("[TF1M] 5F1 card=%u %s invalid return (boolean required)\n", card->id, name);
            outcome = -5;
        } else outcome = lua_toboolean(s_vm, -1) ? 1 : 0;
        lua_pop(s_vm, 1);
    } else if (file) {
        TF1_LUA_LOG("[TF1LUA] file=%u %s OK gen=%u\n", file, name, s_generation);
    } else {
        TF1_LUA_LOG("[TF1M] 5F1 card=%u %s OK gen=%u\n", card->id, name, s_generation);
    }
    lua_pop(s_vm, 1); /* registry card table */
    return outcome;
}


static int call_card_protected(lua_State *L) {
    Tf1LuaCard *card=(Tf1LuaCard*)lua_touserdata(L,1);
    const char *name=(const char*)lua_touserdata(L,2);
    int result=call_card_core(card,name,(int)lua_tointeger(L,3),(unsigned)lua_tointeger(L,4),
                              (const Tf1DuelResult *)lua_touserdata(L,5),
                              (unsigned)lua_tointeger(L,6));
    lua_pushinteger(L,result);return 1;
}
static int call_card(Tf1LuaCard *card,const char *name,int fusion,unsigned controller,
                     const Tf1DuelResult *result_snapshot, unsigned file) {
    int base=lua_gettop(s_vm),status,result;
    lua_pushcfunction(s_vm,call_card_protected);
    lua_pushlightuserdata(s_vm,card);lua_pushlightuserdata(s_vm,(void*)name);
    lua_pushinteger(s_vm,fusion);lua_pushinteger(s_vm,controller);
    lua_pushlightuserdata(s_vm,(void *)result_snapshot);
    lua_pushinteger(s_vm,file);
    status=lua_pcall(s_vm,6,1,0);
    result=status==LUA_OK ? (int)lua_tointeger(s_vm,-1) : -4;
    lua_sethook(s_vm,NULL,0,0);lua_settop(s_vm,base);
    if (result < 0) {
        if (file) card->disabled_effects |= 1u << (file - 1u);
        else card->callback_disabled = 1;
    }
    if (status != LUA_OK)
        TF1_LUA_LOG("[TF1LUA] card=%u observer allocation failure=%d\n",(unsigned)card->id,status);
    return result;
}

#ifdef TF1_LUA_RUNTIME_CTX
/* ctx:gain_lp(amount [, recipient]) / ctx:draw(count [, recipient]).
 * These functions record commands ONLY; game mutations happen on callback
 * thread using the preexisting tf1_api wrappers after the reply is validated. */
static int runtime_record(lua_State *L, unsigned op, const char *name) {
    lua_Integer amount;
    unsigned player = TF1_LUA_PLAYER_SELF;
    Tf1LuaNativeOperation *dest;
    int top=lua_gettop(L);
    if (!s_runtime_building || top<2 || top>3 || !lua_istable(L,1) || !lua_isinteger(L,2))
        return luaL_error(L,"%s expects ctx:method(integer [, 'self'|'opponent'])",name);
    amount=lua_tointeger(L,2);
    if (amount<1 || amount>(op==TF1_LUA_NATIVE_DRAW ? 5 :
                          (op==TF1_LUA_NATIVE_DEAL_DAMAGE || op==TF1_LUA_NATIVE_MILL_TOP_DECK) ? 65535 : 16000))
        return luaL_error(L,"%s amount out of supported range",name);
    if (top==3) {
        const char *arg;
        if (lua_type(L,3)!=LUA_TSTRING) return luaL_error(L,"%s invalid player",name);
        arg=lua_tostring(L,3);
        if (strcmp(arg,"opponent")==0) player=TF1_LUA_PLAYER_OPPONENT;
        else if (strcmp(arg,"self")!=0) return luaL_error(L,"%s invalid player",name);
    }
    if (s_runtime_building->count>=TF1_LUA_NATIVE_MAX_OPERATIONS)
        return luaL_error(L,"5G5 runtime action budget exceeded");
    dest=&s_runtime_building->operations[s_runtime_building->count++];
    dest->op=(uint16_t)op;
    dest->argument=(uint16_t)amount;
    dest->player=(uint16_t)player;
    return 0;
}
#ifdef TF1_LUA_COST_V1
/* A single native cost per activation. Never executes native code on worker. */
static int runtime_cost_record(lua_State *L, Tf1SpellCostKind kind, const char *name, unsigned max) {
    lua_Integer amount;
    if (!s_runtime_building || lua_gettop(L)!=2 || !lua_istable(L,1) || !lua_isinteger(L,2))
        return luaL_error(L,"%s expects ctx:method(integer)",name);
    amount=lua_tointeger(L,2);
    if (amount<1 || amount>(lua_Integer)max || s_runtime_building->cost_count)
        return luaL_error(L,"invalid or repeated native cost: %s",name);
    s_runtime_building->cost.kind=kind;
    s_runtime_building->cost.amount=(unsigned)amount;
    s_runtime_building->cost_count=1u;
    return 0;
}
static int runtime_pay_lp(lua_State *L) {return runtime_cost_record(L,TF1_SPELL_COST_LIFEPOINTS,"pay_lp",16000u);}
static int runtime_discard(lua_State *L) {return runtime_cost_record(L,TF1_SPELL_COST_DISCARD,"discard",5u);}
static int runtime_release(lua_State *L) {return runtime_cost_record(L,TF1_SPELL_COST_RELEASE,"release",5u);}
#endif
static int runtime_gain_lp(lua_State *L) { return runtime_record(L,TF1_LUA_NATIVE_GAIN_LP,"gain_lp"); }
/* These are native resolution operations, not costs or worker-side RNG. */
static int runtime_discard_random_hand(lua_State *L) {
    uint16_t player=TF1_LUA_PLAYER_SELF;
    if(lua_gettop(L)<1 || lua_gettop(L)>2 || !lua_istable(L,1))
        return luaL_error(L,"ctx:discard_random_hand_card(['self'|'opponent']) required");
    if(lua_gettop(L)==2) {
        const char *name=lua_type(L,2)==LUA_TSTRING ? lua_tostring(L,2) : NULL;
        if(!name || (strcmp(name,"self") && strcmp(name,"opponent")))
            return luaL_error(L,"discard_random_hand_card player must be self or opponent");
        if(!strcmp(name,"opponent"))player=TF1_LUA_PLAYER_OPPONENT;
    }
    if(!s_runtime_building || s_runtime_building->count>=TF1_LUA_NATIVE_MAX_OPERATIONS)
        return luaL_error(L,"native command limit exceeded");
    {Tf1LuaNativeOperation *op=&s_runtime_building->operations[s_runtime_building->count++];
     op->op=TF1_LUA_NATIVE_DISCARD_RANDOM_HAND;op->argument=0;op->player=player;}
    return 0;
}
static int runtime_mass_spell_trap_action(lua_State *L,unsigned operation) {
    const Tf1LuaRuntimeSnapshot *snapshot=s_runtime_read_snapshot;
    Tf1LuaNativeOperation *op;
    if(!snapshot || snapshot->phase!=TF1_LUA_RUNTIME_RESOLVE || !s_runtime_building ||
       lua_gettop(L)!=1 || !lua_istable(L,1))
        return luaL_error(L,"mass Spell/Trap operation requires ctx:method() during resolve");
    if(s_runtime_building->count>=TF1_LUA_NATIVE_MAX_OPERATIONS)
        return luaL_error(L,"native command limit exceeded");
    op=&s_runtime_building->operations[s_runtime_building->count++];
    memset(op,0,sizeof(*op));op->op=(uint16_t)operation;
    return 0;
}
static int runtime_return_all_spells_traps(lua_State *L) {
    return runtime_mass_spell_trap_action(L,TF1_LUA_NATIVE_RETURN_ALL_SPELLS_TRAPS);
}
static int runtime_destroy_all_spells_traps(lua_State *L) {
    return runtime_mass_spell_trap_action(L,TF1_LUA_NATIVE_DESTROY_ALL_SPELLS_TRAPS);
}
static int runtime_exchange_decks_graveyards(lua_State *L) {
    if(lua_gettop(L)!=1 || !lua_istable(L,1))
        return luaL_error(L,"ctx:exchange_decks_and_graveyards() required");
    if(!s_runtime_building || s_runtime_building->count>=TF1_LUA_NATIVE_MAX_OPERATIONS)
        return luaL_error(L,"native command limit exceeded");
    {Tf1LuaNativeOperation *op=&s_runtime_building->operations[s_runtime_building->count++];
     op->op=TF1_LUA_NATIVE_EXCHANGE_DECKS_GRAVEYARDS;op->argument=0;op->player=TF1_LUA_PLAYER_SELF;}
    return 0;
}
static int runtime_draw(lua_State *L) { return runtime_record(L,TF1_LUA_NATIVE_DRAW,"draw"); }
static int runtime_deal_damage(lua_State *L) { return runtime_record(L,TF1_LUA_NATIVE_DEAL_DAMAGE,"deal_damage"); }
static int runtime_mill_top_deck(lua_State *L) { return runtime_record(L,TF1_LUA_NATIVE_MILL_TOP_DECK,"mill_top_deck"); }
static int runtime_shuffle_deck(lua_State *L) {
    unsigned player=TF1_LUA_PLAYER_SELF;
    int top=lua_gettop(L);
    if(!s_runtime_building || top<1 || top>2 || !lua_istable(L,1))
        return luaL_error(L,"shuffle_deck expects ctx:shuffle_deck(['self'|'opponent'])");
    if(top==2) {
        const char *side;
        if(lua_type(L,2)!=LUA_TSTRING)return luaL_error(L,"shuffle_deck invalid player");
        side=lua_tostring(L,2);
        if(!strcmp(side,"opponent"))player=TF1_LUA_PLAYER_OPPONENT;
        else if(strcmp(side,"self"))return luaL_error(L,"shuffle_deck invalid player");
    }
    if(s_runtime_building->count>=TF1_LUA_NATIVE_MAX_OPERATIONS)
        return luaL_error(L,"action budget exceeded");
    {Tf1LuaNativeOperation *op=&s_runtime_building->operations[s_runtime_building->count++];
     op->op=TF1_LUA_NATIVE_SHUFFLE_DECK;op->argument=0;op->player=(uint16_t)player;op->value=0;}
    return 0;
}

#ifdef TF1_LUA_FIELD_QUERY
/* Runs only on the worker. No game-memory reads and no effect pointers. */
static int runtime_monsters(lua_State *L) {
    const Tf1LuaRuntimeSnapshot *snapshot=s_runtime_read_snapshot;
    const char *side="self";
    unsigned i, n=0;
    int top=lua_gettop(L);
    if (!snapshot || top<1 || top>2 || !lua_istable(L,1))
        return luaL_error(L,"ctx:monsters(['self'|'opponent'|'both']) required");
    if (top==2) {
        if (lua_type(L,2)!=LUA_TSTRING)
            return luaL_error(L,"monsters side must be self, opponent or both");
        side=lua_tostring(L,2);
    }
    if (strcmp(side,"self") && strcmp(side,"opponent") && strcmp(side,"both"))
        return luaL_error(L,"monsters side must be self, opponent or both");
    lua_newtable(L);
    for (i=0;i<snapshot->monster_count && i<TF1_LUA_MONSTER_SNAPSHOT_MAX;++i) {
        const Tf1LuaMonsterSnapshot *m=&snapshot->monsters[i];
        int owner=(m->player==snapshot->controller);
        if ((!strcmp(side,"self") && !owner) || (!strcmp(side,"opponent") && owner)) continue;
        lua_newtable(L);
        lua_pushinteger(L,(lua_Integer)m->player); lua_setfield(L,-2,"player");
        lua_pushinteger(L,(lua_Integer)m->position); lua_setfield(L,-2,"position");
        lua_pushboolean(L,m->face_up); lua_setfield(L,-2,"face_up");
        lua_pushstring(L,owner ? "self" : "opponent"); lua_setfield(L,-2,"side");
        if (m->face_up) {
            lua_pushinteger(L,(lua_Integer)m->id); lua_setfield(L,-2,"id");
            if (m->base_atk>=0) {lua_pushinteger(L,(lua_Integer)m->base_atk);lua_setfield(L,-2,"base_atk");}
            if (m->base_def>=0) {lua_pushinteger(L,(lua_Integer)m->base_def);lua_setfield(L,-2,"base_def");}
            if (m->available) {
                lua_pushinteger(L,(lua_Integer)m->atk); lua_setfield(L,-2,"atk");
                lua_pushinteger(L,(lua_Integer)m->def); lua_setfield(L,-2,"def");
                lua_pushinteger(L,(lua_Integer)m->level); lua_setfield(L,-2,"level");
                lua_pushinteger(L,(lua_Integer)m->type); lua_setfield(L,-2,"type");
                lua_pushinteger(L,(lua_Integer)m->attribute); lua_setfield(L,-2,"attribute");
            }
        }
        lua_rawseti(L,-2,(lua_Integer)++n);
    }
    return 1;
}
#endif
#ifdef TF1_LUA_NATIVE_SELECTION
/* Selection is a typed, deferred request. A Lua callback never invokes the PSP UI.
 * Only TARGET has a native slot1/slot4 backend in 5G8.1. No fake result for
 * COST/CARD; reject explicitly until their native phase/resume path exists. */
static int runtime_select_request(lua_State *L, Tf1LuaSelectKind kind) {
    lua_Integer n;
    unsigned i, j;
    const Tf1LuaRuntimeSnapshot *snap=s_runtime_read_snapshot;
    Tf1LuaRuntimeReply *out=s_runtime_building;
    if (!snap || !out || lua_gettop(L)!=3 || !lua_istable(L,1) || !lua_istable(L,2) ||
        !lua_isinteger(L,3)) return luaL_error(L,"select expects ctx:method(cards, count)");
    n=lua_tointeger(L,3);
    if (kind!=TF1_LUA_SELECT_TARGET || snap->phase!=TF1_LUA_RUNTIME_TARGET)
        return luaL_error(L,"this selection kind has no native backend in this release");
    if (out->select_kind || n!=1 || lua_rawlen(L,2)>10)
        return luaL_error(L,"exactly one target selection with cardinality 1 is supported");
    /* An empty candidate list is a valid unavailable result, NOT a Lua
     * exception. The native slot1 scan rejects it and can cache it safely. */
    out->select_kind=(uint8_t)kind; out->select_count=1;
    for (i=0;i<lua_rawlen(L,2);++i) {
        lua_Integer p, pos;
        const Tf1LuaMonsterSnapshot *m=NULL;
        lua_rawgeti(L,2,(lua_Integer)i+1);
        if (!lua_istable(L,-1)) return luaL_error(L,"selected candidates must be monster snapshots");
        lua_getfield(L,-1,"player");
        if (!lua_isinteger(L,-1)) return luaL_error(L,"candidate missing player");
        p=lua_tointeger(L,-1);lua_pop(L,1);
        lua_getfield(L,-1,"position");
        if (!lua_isinteger(L,-1)) return luaL_error(L,"candidate missing position");
        pos=lua_tointeger(L,-1);lua_pop(L,2);
        if (p<0 || p>1 || pos<0 || pos>4) return luaL_error(L,"candidate coordinate out of range");
        for(j=0;j<snap->monster_count;++j)
            if (snap->monsters[j].player==p && snap->monsters[j].position==pos) {m=&snap->monsters[j];break;}
        if (!m || !m->serial) return luaL_error(L,"candidate does not exist in live snapshot");
        for (j=0;j<out->candidate_count;++j)
            if (out->candidates[j].player==p && out->candidates[j].position==pos)
                return luaL_error(L,"duplicate candidate");
        out->candidates[i].serial=m->serial;
        out->candidates[i].player=(uint8_t)p;
        out->candidates[i].position=(uint8_t)pos;
        ++out->candidate_count;
    }
    return 0; /* native selector runs later in slot4 */
}
static int runtime_select_cost(lua_State *L) { return runtime_select_request(L,TF1_LUA_SELECT_COST); }
static int runtime_select_target(lua_State *L) { return runtime_select_request(L,TF1_LUA_SELECT_TARGET); }
static int runtime_select_card(lua_State *L) { return runtime_select_request(L,TF1_LUA_SELECT_CARD); }
/* Only authenticated slot4 CardRefs can be acted on. The worker returns a
 * bounded instruction; the game thread performs the actual native operation.
 * Both methods use the same validation (and never accept arbitrary coords). */
/* Worker-invocation tokens: Lua table identity, never native pointers exposed to Lua.
 * Binding to the freshly built target objects prevents mutable/stale ctx tables
 * from authenticating a different call's selected operand by index alone. */
static const void *s_runtime_target_tokens[5];
static int runtime_selected_field_action(lua_State *L, unsigned op_id, const char *name) {
    lua_Integer index;
    lua_Integer value=0;
    int has_delta=op_id==TF1_LUA_NATIVE_CHANGE_COUNTERS_TARGET;
    if (!s_runtime_read_snapshot || !s_runtime_building ||
        s_runtime_read_snapshot->phase!=TF1_LUA_RUNTIME_RESOLVE ||
        lua_gettop(L)!=(has_delta ? 3 : 2) || !lua_istable(L,1) || !lua_istable(L,2))
        return luaL_error(L,"%s expects ctx:method(target)",name);
    if(has_delta) {
        if(!lua_isinteger(L,3))return luaL_error(L,"change_counters requires an integer delta");
        value=lua_tointeger(L,3);
        if(!value || value < -32768 || value > 32767)
            return luaL_error(L,"change_counters delta out of supported range");
    }
    lua_getfield(L,1,"targets");
    lua_getfield(L,2,"index");
    if (!lua_isinteger(L,-1)) return luaL_error(L,"target has no native index");
    index=lua_tointeger(L,-1);lua_pop(L,1);
    if (index<1 || index>5 || index>(lua_Integer)s_runtime_read_snapshot->selected_count ||
        !(s_runtime_read_snapshot->selected_valid & (1u<<(index-1))))
        return luaL_error(L,"target is not a live native selection");
    if(lua_topointer(L,2)!=s_runtime_target_tokens[index-1])
        return luaL_error(L,"target is not authenticated for this invocation");
    lua_rawgeti(L,-1,index);
    if (!lua_rawequal(L,-1,2)) return luaL_error(L,"forged or detached target");
    lua_pop(L,2);
    if (s_runtime_building->count>=TF1_LUA_NATIVE_MAX_OPERATIONS)
        return luaL_error(L,"action budget exceeded");
    {Tf1LuaNativeOperation *op=&s_runtime_building->operations[s_runtime_building->count++];
     op->op=(uint16_t)op_id; op->argument=(uint16_t)(index-1); op->player=0;
     op->value=(int16_t)value;}
    return 0;
}
static int runtime_destroy(lua_State *L) {
    return runtime_selected_field_action(L,TF1_LUA_NATIVE_DESTROY_TARGET,"destroy");
}
static int runtime_return_to_hand(lua_State *L) {
    return runtime_selected_field_action(L,TF1_LUA_NATIVE_RETURN_TO_HAND_TARGET,"return_to_hand");
}
static int runtime_banish(lua_State *L) {
    return runtime_selected_field_action(L,TF1_LUA_NATIVE_BANISH_TARGET,"banish");
}
static int runtime_send_to_graveyard(lua_State *L) {
    return runtime_selected_field_action(L,TF1_LUA_NATIVE_SEND_TO_GRAVEYARD_TARGET,"send_to_graveyard");
}
static int runtime_return_to_deck_top(lua_State *L) {
    return runtime_selected_field_action(L,TF1_LUA_NATIVE_RETURN_TO_DECK_TOP_TARGET,"return_to_deck_top");
}
static int runtime_return_to_deck_bottom(lua_State *L) {
    return runtime_selected_field_action(L,TF1_LUA_NATIVE_RETURN_TO_DECK_BOTTOM_TARGET,"return_to_deck_bottom");
}
/* COST retains runtime_release(integer); RESOLVE uses authenticated target. */
static int runtime_release_target(lua_State *L) {
    return runtime_selected_field_action(L,TF1_LUA_NATIVE_RELEASE_TARGET,"release");
}
static int runtime_set_facedown(lua_State *L) {
    return runtime_selected_field_action(L,TF1_LUA_NATIVE_SET_FACEDOWN_TARGET,"set_facedown");
}
static int runtime_reveal(lua_State *L) {
    return runtime_selected_field_action(L,TF1_LUA_NATIVE_REVEAL_TARGET,"reveal");
}
static int runtime_change_to_attack(lua_State *L) {
    return runtime_selected_field_action(L,TF1_LUA_NATIVE_CHANGE_TO_ATTACK_TARGET,"change_to_attack");
}
static int runtime_change_to_defense(lua_State *L) {
    return runtime_selected_field_action(L,TF1_LUA_NATIVE_CHANGE_TO_DEFENSE_TARGET,"change_to_defense");
}
static int runtime_change_counters(lua_State *L) {
    return runtime_selected_field_action(L,TF1_LUA_NATIVE_CHANGE_COUNTERS_TARGET,"change_counters");
}
#ifdef TF1_LUA_NATIVE_V2
static int runtime_selected_offfield_action(lua_State *L,unsigned operation,unsigned zone) {
    const Tf1LuaRuntimeSnapshot *snapshot=s_runtime_read_snapshot;
    const Tf1LuaNativeProgram *plan=snapshot?tf1_lua_native_program_find(snapshot->card_id):NULL;
    Tf1LuaNativeOperation *out;
    if(!snapshot || !s_runtime_building || snapshot->phase!=TF1_LUA_RUNTIME_RESOLVE ||
       lua_gettop(L)!=1 || !lua_istable(L,1) ||
       tf1_lua_native_offfield_zone(plan)!=zone || snapshot->selected_count!=1u ||
       snapshot->selected_valid!=0u)
        return luaL_error(L,"operation requires one native own-zone selection");
    if(s_runtime_building->count>=TF1_LUA_NATIVE_MAX_OPERATIONS)
        return luaL_error(L,"action budget exceeded");
    out=&s_runtime_building->operations[s_runtime_building->count++];
    memset(out,0,sizeof(*out));out->op=(uint16_t)operation;
    return 0;
}
static int runtime_selected_to_hand(lua_State *L) {
    const Tf1LuaRuntimeSnapshot *snapshot=s_runtime_read_snapshot;
    const Tf1LuaNativeProgram *plan=snapshot?tf1_lua_native_program_find(snapshot->card_id):NULL;
    unsigned zone=tf1_lua_native_offfield_zone(plan);
    if(zone!=TF1_ZONE_GRAVEYARD && zone!=TF1_ZONE_DECK && zone!=TF1_ZONE_BANISHED)
        return luaL_error(L,"selected_to_hand requires Graveyard, Deck or Banished selection");
    return runtime_selected_offfield_action(L,TF1_LUA_NATIVE_SELECTED_TO_HAND,zone);
}
static int runtime_shuffle_selected_into_deck(lua_State *L) {
    const Tf1LuaRuntimeSnapshot *snapshot=s_runtime_read_snapshot;
    const Tf1LuaNativeProgram *plan=snapshot?tf1_lua_native_program_find(snapshot->card_id):NULL;
    unsigned zone=tf1_lua_native_offfield_zone(plan);
    if(zone!=TF1_ZONE_HAND && zone!=TF1_ZONE_GRAVEYARD && zone!=TF1_ZONE_BANISHED)
        return luaL_error(L,"shuffle_selected_into_deck requires Hand, Graveyard or Banished selection");
    return runtime_selected_offfield_action(L,TF1_LUA_NATIVE_SHUFFLE_SELECTED_INTO_DECK,zone);
}
static int runtime_banish_selected_graveyard(lua_State *L) {
    return runtime_selected_offfield_action(L,TF1_LUA_NATIVE_BANISH_SELECTED_GRAVEYARD,TF1_ZONE_GRAVEYARD);
}
static int runtime_banish_selected_hand_facedown(lua_State *L) {
    return runtime_selected_offfield_action(L,TF1_LUA_NATIVE_BANISH_SELECTED_HAND_FACEDOWN,TF1_ZONE_HAND);
}
static int runtime_banish_selected_deck_facedown(lua_State *L) {
    return runtime_selected_offfield_action(L,TF1_LUA_NATIVE_BANISH_SELECTED_DECK_FACEDOWN,TF1_ZONE_DECK);
}
static int runtime_selected_set_action(lua_State *L,unsigned operation,unsigned zone) {
    unsigned i;
    /* Native Set is queued: do not depend on immediate physical relocation. */
    if(s_runtime_building)for(i=0;i<s_runtime_building->count;++i)
        if(s_runtime_building->operations[i].op==TF1_LUA_NATIVE_SET_SELECTED_DECK_SPELL ||
           s_runtime_building->operations[i].op==TF1_LUA_NATIVE_SET_SELECTED_SPELL_TRAP)
            return luaL_error(L,"only one selected Set per resolve");
    return runtime_selected_offfield_action(L,operation,zone);
}
static int runtime_set_selected_deck_spell(lua_State *L) {
    return runtime_selected_set_action(L,TF1_LUA_NATIVE_SET_SELECTED_DECK_SPELL,TF1_ZONE_DECK);
}
static int runtime_set_selected_spell_trap(lua_State *L) {
    const Tf1LuaRuntimeSnapshot *snapshot=s_runtime_read_snapshot;
    const Tf1LuaNativeProgram *plan=snapshot?tf1_lua_native_program_find(snapshot->card_id):NULL;
    unsigned zone=tf1_lua_native_offfield_zone(plan);
    if(zone!=TF1_ZONE_HAND && zone!=TF1_ZONE_GRAVEYARD)
        return luaL_error(L,"set_selected_spell_trap requires own Hand or Graveyard selection");
    return runtime_selected_set_action(L,TF1_LUA_NATIVE_SET_SELECTED_SPELL_TRAP,zone);
}
static int runtime_selected_special_summon_action(lua_State *L,unsigned operation) {
    const Tf1LuaRuntimeSnapshot *snapshot=s_runtime_read_snapshot;
    const Tf1LuaNativeProgram *plan=snapshot?tf1_lua_native_program_find(snapshot->card_id):NULL;
    unsigned zone=tf1_lua_native_offfield_zone(plan),i;
    if(!zone)return luaL_error(L,"Special Summon requires one native own-zone selection");
    if(s_runtime_building)for(i=0;i<s_runtime_building->count;++i)
        if(s_runtime_building->operations[i].op==TF1_LUA_NATIVE_SPECIAL_SUMMON_SELECTED_FACEDOWN ||
           s_runtime_building->operations[i].op==TF1_LUA_NATIVE_SPECIAL_SUMMON_SELECTED)
            return luaL_error(L,"only one selected Special Summon per resolve");
    return runtime_selected_offfield_action(L,operation,zone);
}
static int runtime_special_summon_selected_facedown(lua_State *L) {
    return runtime_selected_special_summon_action(L,TF1_LUA_NATIVE_SPECIAL_SUMMON_SELECTED_FACEDOWN);
}
static int runtime_special_summon_selected(lua_State *L) {
    return runtime_selected_special_summon_action(L,TF1_LUA_NATIVE_SPECIAL_SUMMON_SELECTED);
}
static int runtime_reveal_selected(lua_State *L) {
    const Tf1LuaRuntimeSnapshot *snapshot=s_runtime_read_snapshot;
    const Tf1LuaNativeProgram *plan=snapshot?tf1_lua_native_program_find(snapshot->card_id):NULL;
    unsigned zone=tf1_lua_native_offfield_zone(plan);
    if(!zone)return luaL_error(L,"reveal_selected requires one native own-zone selection");
    return runtime_selected_offfield_action(L,TF1_LUA_NATIVE_REVEAL_SELECTED_OFF_FIELD,zone);
}
static int runtime_discard_selected_hand(lua_State *L) {
    return runtime_selected_offfield_action(L,TF1_LUA_NATIVE_DISCARD_SELECTED_HAND,TF1_ZONE_HAND);
}
#endif
static void runtime_targets(lua_State *L, const Tf1LuaRuntimeSnapshot *snapshot) {
    unsigned i;
    lua_newtable(L);
    for(i=0;i<snapshot->selected_count && i<5;++i) {
        if (!(snapshot->selected_valid & (1u<<i))) continue;
        lua_newtable(L);
        s_runtime_target_tokens[i]=lua_topointer(L,-1);
        lua_pushinteger(L,(lua_Integer)i+1);lua_setfield(L,-2,"index");
        lua_pushinteger(L,(lua_Integer)snapshot->selected_player[i]);lua_setfield(L,-2,"player");
        lua_pushinteger(L,(lua_Integer)snapshot->selected_position[i]);lua_setfield(L,-2,"position");
        lua_rawseti(L,-2,(lua_Integer)i+1);
    }
}
#endif
static void runtime_player_table(lua_State *L, unsigned player, int lp) {
    lua_newtable(L);
    lua_pushinteger(L,(lua_Integer)player); lua_setfield(L,-2,"index");
    lua_pushinteger(L,(lua_Integer)lp); lua_setfield(L,-2,"lp");
}
static int runtime_evaluate(const Tf1LuaRuntimeSnapshot *,Tf1LuaRuntimeReply *);
static int runtime_evaluate_core(const Tf1LuaRuntimeSnapshot *req, Tf1LuaRuntimeReply *out) {
    unsigned i;
    const unsigned code=(req->logical_event ? req->logical_event : tf1_lua_native_source_code(req->source_event));
    const int generic_penalty=tf1_lua_native_is_atk_penalty_event(code) &&
        !tf1_lua_native_has_exact_event(tf1_lua_native_program_find(req->card_id),code);
    const unsigned lua_code=generic_penalty ? TF1_NATIVE_EVENT_ATK_PENALTY_APPLIED : code;
    int nargs=1;
    unsigned effect_bit=0;
    int status;
    Tf1LuaCard *card=NULL;
#ifdef TF1_LUA_NATIVE_SELECTION
    memset(s_runtime_target_tokens,0,sizeof(s_runtime_target_tokens));
#endif
    if (code>=TF1_LUA_EVENT_CAPACITY) return -2;
    if (!s_vm || !s_current_duel || req->generation!=s_generation) return -1;
    for (i=0;i<s_count;++i)
        if (s_cards[i].id==req->card_id) { card=&s_cards[i]; break; }
    if (!card || card->callback_disabled) return -2;
    memset(out,0,sizeof(*out));
    lua_rawgeti(s_vm,LUA_REGISTRYINDEX,card->registry_ref); /* manifest */
    if(card->bundle_count) {
        unsigned effect=card->effect_by_event[code];
        if(!effect) {lua_pop(s_vm,1);return -2;}
        effect_bit=1u<<(effect-1u);
        if(card->disabled_effects&effect_bit) {lua_pop(s_vm,1);return -2;}
        lua_getfield(s_vm,-1,"__tf1_effects");
        lua_rawgeti(s_vm,-1,(lua_Integer)effect);
        if(!lua_istable(s_vm,-1)) {lua_pop(s_vm,3);return -2;}
        lua_remove(s_vm,-2);lua_remove(s_vm,-2); /* keep only selected file */
    }
    if (req->phase!=TF1_LUA_RUNTIME_RESOLVE && req->phase!=TF1_LUA_RUNTIME_COST && req->phase!=TF1_LUA_RUNTIME_CHECK && req->phase!=TF1_LUA_RUNTIME_TARGET) {
        lua_pop(s_vm,1); return -3;
    }
    lua_getfield(s_vm,-1,req->phase==TF1_LUA_RUNTIME_COST ? "cost" : (req->phase==TF1_LUA_RUNTIME_CHECK ? "condition" : (req->phase==TF1_LUA_RUNTIME_TARGET ? "target" : "resolve")));
    if (!lua_isfunction(s_vm,-1)) {
        if(card->bundle_count && req->phase==TF1_LUA_RUNTIME_CHECK && lua_isnil(s_vm,-1)) {
            lua_pop(s_vm,2);out->condition_ok=1;return 1;
        }
        lua_pop(s_vm,2); return -3;
    }
    lua_newtable(s_vm); /* per-call snapshot ctx */
    runtime_player_table(s_vm,req->controller,req->player_lp);
    lua_setfield(s_vm,-2,"player");
    runtime_player_table(s_vm,req->opponent,req->opponent_lp);
    lua_setfield(s_vm,-2,"opponent");
    lua_newtable(s_vm);
    lua_pushinteger(s_vm,(lua_Integer)req->card_id); lua_setfield(s_vm,-2,"id");
    lua_setfield(s_vm,-2,"card");
    /* ctx.card remains the legacy metadata table. ctx.self is a distinct
     * opaque source reference, not another name for ctx.card. */
    runtime_push_source_ref(s_vm,req);
    lua_setfield(s_vm,-2,"self");
    lua_pushinteger(s_vm,(lua_Integer)req->generation); lua_setfield(s_vm,-2,"generation");
    lua_pushinteger(s_vm,(lua_Integer)lua_code);lua_setfield(s_vm,-2,"event_code");
    if (req->phase==TF1_LUA_RUNTIME_RESOLVE) {
#ifdef TF1_LUA_NATIVE_SELECTION
        runtime_targets(s_vm,req);lua_setfield(s_vm,-2,"targets");
        lua_pushcfunction(s_vm,runtime_destroy);lua_setfield(s_vm,-2,"destroy");
        lua_pushcfunction(s_vm,runtime_return_to_hand);lua_setfield(s_vm,-2,"return_to_hand");
        lua_pushcfunction(s_vm,runtime_banish);lua_setfield(s_vm,-2,"banish");
        lua_pushcfunction(s_vm,runtime_send_to_graveyard);lua_setfield(s_vm,-2,"send_to_graveyard");
        lua_pushcfunction(s_vm,runtime_return_to_deck_top);lua_setfield(s_vm,-2,"return_to_deck_top");
        lua_pushcfunction(s_vm,runtime_return_to_deck_bottom);lua_setfield(s_vm,-2,"return_to_deck_bottom");
        lua_pushcfunction(s_vm,runtime_release_target);lua_setfield(s_vm,-2,"release");
        lua_pushcfunction(s_vm,runtime_set_facedown);lua_setfield(s_vm,-2,"set_facedown");
        lua_pushcfunction(s_vm,runtime_reveal);lua_setfield(s_vm,-2,"reveal");
        lua_pushcfunction(s_vm,runtime_change_to_attack);lua_setfield(s_vm,-2,"change_to_attack");
        lua_pushcfunction(s_vm,runtime_change_to_defense);lua_setfield(s_vm,-2,"change_to_defense");
        lua_pushcfunction(s_vm,runtime_change_counters);lua_setfield(s_vm,-2,"change_counters");
#ifdef TF1_LUA_NATIVE_V2
        lua_pushcfunction(s_vm,runtime_selected_to_hand);lua_setfield(s_vm,-2,"selected_to_hand");
        lua_pushcfunction(s_vm,runtime_discard_selected_hand);lua_setfield(s_vm,-2,"discard_selected_hand");
        lua_pushcfunction(s_vm,runtime_banish_selected_graveyard);lua_setfield(s_vm,-2,"banish_selected_graveyard");
        lua_pushcfunction(s_vm,runtime_shuffle_selected_into_deck);lua_setfield(s_vm,-2,"shuffle_selected_into_deck");
        lua_pushcfunction(s_vm,runtime_banish_selected_hand_facedown);lua_setfield(s_vm,-2,"banish_selected_hand_facedown");
        lua_pushcfunction(s_vm,runtime_banish_selected_deck_facedown);lua_setfield(s_vm,-2,"banish_selected_deck_facedown");
        lua_pushcfunction(s_vm,runtime_set_selected_deck_spell);lua_setfield(s_vm,-2,"set_selected_deck_spell");
        lua_pushcfunction(s_vm,runtime_set_selected_spell_trap);lua_setfield(s_vm,-2,"set_selected_spell_trap");
        lua_pushcfunction(s_vm,runtime_reveal_selected);lua_setfield(s_vm,-2,"reveal_selected");
        lua_pushcfunction(s_vm,runtime_special_summon_selected_facedown);lua_setfield(s_vm,-2,"special_summon_selected_facedown");
        lua_pushcfunction(s_vm,runtime_special_summon_selected);lua_setfield(s_vm,-2,"special_summon_selected");
#endif
#endif
        lua_pushcfunction(s_vm,runtime_gain_lp); lua_setfield(s_vm,-2,"gain_lp");
        lua_pushcfunction(s_vm,runtime_draw); lua_setfield(s_vm,-2,"draw");
        lua_pushcfunction(s_vm,runtime_discard_random_hand);lua_setfield(s_vm,-2,"discard_random_hand_card");
        lua_pushcfunction(s_vm,runtime_exchange_decks_graveyards);lua_setfield(s_vm,-2,"exchange_decks_and_graveyards");
        lua_pushcfunction(s_vm,runtime_return_all_spells_traps);lua_setfield(s_vm,-2,"return_all_spells_traps_to_hand");
        lua_pushcfunction(s_vm,runtime_destroy_all_spells_traps);lua_setfield(s_vm,-2,"destroy_all_spells_traps");
        lua_pushcfunction(s_vm,runtime_deal_damage); lua_setfield(s_vm,-2,"deal_damage");
        lua_pushcfunction(s_vm,runtime_mill_top_deck); lua_setfield(s_vm,-2,"mill_top_deck");
        lua_pushcfunction(s_vm,runtime_shuffle_deck); lua_setfield(s_vm,-2,"shuffle_deck");
    }
#ifdef TF1_LUA_COST_V1
    else {
        lua_pushcfunction(s_vm,runtime_pay_lp); lua_setfield(s_vm,-2,"pay_lp");
        lua_pushcfunction(s_vm,runtime_discard); lua_setfield(s_vm,-2,"discard");
        lua_pushcfunction(s_vm,runtime_release); lua_setfield(s_vm,-2,"release");
    }
#endif
#ifdef TF1_LUA_NATIVE_SELECTION
    lua_pushcfunction(s_vm,runtime_select_cost);lua_setfield(s_vm,-2,"select_cost");
    lua_pushcfunction(s_vm,runtime_select_target);lua_setfield(s_vm,-2,"select_target");
    lua_pushcfunction(s_vm,runtime_select_card);lua_setfield(s_vm,-2,"select_card");
#endif
#ifdef TF1_LUA_FIELD_QUERY
    lua_pushcfunction(s_vm,runtime_monsters); lua_setfield(s_vm,-2,"monsters");
#endif
    s_runtime_read_snapshot=req;
#ifdef TF1_FUSION_TRIGGER_PROBE
    if (req->phase==TF1_LUA_RUNTIME_CHECK) {
        const Tf1LuaNativeProgram *plan=tf1_lua_native_program_find(req->card_id);
        if (plan && plan->on_kind!=TF1_LUA_ON_NONE &&
            plan->on_kind<=TF1_LUA_ON_MAX) {
            /* An immutable event description derived solely from checked
             * native data. Method is NOT exposed: the observed game flag has
             * not been proven to distinguish Fusion from other summons. */
            lua_newtable(s_vm);
            lua_pushstring(s_vm,(code==TF1_NATIVE_EVENT_STANDBY_PHASE) ?
                "standby_phase" : (code==TF1_NATIVE_EVENT_END_PHASE) ?
                "end_phase" : (code==TF1_NATIVE_EVENT_ATTACK_DECLARED) ?
                "attack_declared" : (code==TF1_NATIVE_EVENT_ATTACK_REDECLARED) ? "attack_redeclared" : (code==TF1_NATIVE_EVENT_DIRECT_ATTACK_DECLARED) ? "direct_attack_declared" : (code==TF1_NATIVE_EVENT_ATTACK_TARGETED) ? "attack_targeted" : (code==TF1_NATIVE_EVENT_DAMAGE_STEP_STARTED) ?
                "damage_step_started" : (code==TF1_NATIVE_EVENT_BATTLE_DESTROYED) ?
                "battle_destroyed" : (code==TF1_NATIVE_EVENT_FIELD_DEPARTURE) ?
                "field_departure" : (code==TF1_NATIVE_EVENT_DESTRUCTION_REQUESTED) ?
                "destruction_requested" : (code==TF1_NATIVE_EVENT_SENT_TO_GRAVEYARD) ?
                "sent_to_graveyard" : (code==TF1_NATIVE_EVENT_DRAW) ?
                "draw" : (code==TF1_NATIVE_EVENT_POSITION_CHANGED) ?
                "position_changed" : (code==TF1_NATIVE_EVENT_MONSTER_REVEALED) ?
                "monster_revealed" : (code==TF1_NATIVE_EVENT_DECK_MILLED) ?
                "deck_milled" : (code==TF1_NATIVE_EVENT_ATTACK_NEGATED) ?
                "attack_negated" : (code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_BUFFERED) ?
                "battle_participant_buffered" : (code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_RETURNED) ?
                "battle_participant_returned" : (code==TF1_NATIVE_EVENT_CONTROL_CHANGED) ?
                "control_changed" : (code==TF1_NATIVE_EVENT_CONTROL_EXCHANGED) ? "control_exchanged" : (code==TF1_NATIVE_EVENT_DIAMOND_DUDE_PROXY_REQUESTED) ?
                "diamond_dude_proxy_requested" : (code==TF1_NATIVE_EVENT_SPELL_TRAP_REQUEST_ADMITTED) ?
                "spell_trap_request_admitted" : (code==TF1_NATIVE_EVENT_FORCED_ACTIVATION_REQUESTED) ?
                "forced_activation_requested" : (code==TF1_NATIVE_EVENT_BATTLE_REVEAL_REQUESTED) ?
                "battle_reveal_requested" : (code==TF1_NATIVE_EVENT_MONSTER_SET) ?
                "monster_set" : (code==TF1_NATIVE_EVENT_MONSTER_TURNED_DOWN) ?
                "monster_turned_down" : (code==TF1_NATIVE_EVENT_BATTLE_DAMAGE) ?
                "battle_damage" : (code==TF1_NATIVE_EVENT_EFFECT_DAMAGE) ?
                "effect_damage" : (code==TF1_NATIVE_EVENT_CARD_REVEAL_REQUESTED) ? "card_reveal_requested" : (code==TF1_NATIVE_EVENT_FIELD_ENVIRONMENT_CHANGED) ? "field_environment_changed" : (code==TF1_NATIVE_EVENT_BATTLE_STATE_FLAG_CHANGED) ? "battle_state_flag_changed" : (code==TF1_NATIVE_EVENT_CARD_DESCRIPTOR_ID_CLEARED) ? "card_descriptor_id_cleared" : (code==TF1_NATIVE_EVENT_BATTLE_BUFFER_CARD_ID_CHANGED) ? "battle_buffer_card_id_changed" : (code==TF1_NATIVE_EVENT_OFF_FIELD_CARD_ID_CHANGED) ? "off_field_card_id_changed" : (code==TF1_NATIVE_EVENT_FIELD_CARD_ID_CHANGED) ? "field_card_id_changed" : (code==TF1_NATIVE_EVENT_HAND_CARD_REVEAL_REQUESTED) ? "hand_card_reveal_requested" : (code==TF1_NATIVE_EVENT_COINS_TOSSED) ? "coins_tossed" : (code==TF1_NATIVE_EVENT_DIE_ROLLED) ? "die_rolled" : (code==TF1_NATIVE_EVENT_DECKS_REVERSED) ? "decks_reversed" : (code==TF1_NATIVE_EVENT_SOURCE_ZONE_REORDERED) ? "source_zone_reordered" : (code==TF1_NATIVE_EVENT_FIELD_MONSTERS_SHUFFLED) ? "field_monsters_shuffled" : (code==TF1_NATIVE_EVENT_LP_ASSIGNED) ? "lp_assigned" : (code==TF1_NATIVE_EVENT_BATTLE_DAMAGE_CANCELLED) ? "battle_damage_cancelled" : (code==TF1_NATIVE_EVENT_LP_DEDUCTED) ? "lp_deducted" : (code==TF1_NATIVE_EVENT_LP_PAID) ? "lp_paid" : (code==TF1_NATIVE_EVENT_LP_GAINED) ?
                "lp_gained" : (code==TF1_NATIVE_EVENT_BATTLE_PHASE_END) ?
                "battle_phase_end" : (code==TF1_NATIVE_EVENT_MAIN_PHASE_END_EARLY) ?
                "main_phase_end_early" : (code==TF1_NATIVE_EVENT_DRAW_PHASE) ?
                "draw_phase" : (code==TF1_NATIVE_EVENT_MAIN_PHASE_END_FINAL) ?
                "main_phase_end_final" : (code==TF1_NATIVE_EVENT_SPELL_TRAP_SET) ?
                "spell_trap_set" : (code==TF1_NATIVE_EVENT_ADDED_TO_HAND) ?
                "added_to_hand" : (code==TF1_NATIVE_EVENT_HAND_DISCARD) ?
                "hand_discard" : (code==TF1_NATIVE_EVENT_CARD_BANISHED) ?
                "card_banished" : (code==TF1_NATIVE_EVENT_RELATION_REMOVED) ? "relation_removed" : (code==TF1_NATIVE_EVENT_RELATION_ESTABLISHED) ?
                "relation_established" : (code==TF1_NATIVE_EVENT_BATTLE_STEP) ?
                "battle_step" : (code==TF1_NATIVE_EVENT_DAMAGE_CALCULATION) ?
                "damage_calculation" : (code==TF1_NATIVE_EVENT_BATTLE_DAMAGE_PENDING) ?
                "battle_damage_pending" : (code==TF1_NATIVE_EVENT_HAND_EFFECT_REQUEST_ADMITTED) ?
                "hand_effect_request_admitted" : (code==TF1_NATIVE_EVENT_ADDED_TO_DECK) ?
                "added_to_deck" : (code==TF1_NATIVE_EVENT_ADDED_TO_FUSION_DECK) ?
                "added_to_fusion_deck" : (code==TF1_NATIVE_EVENT_DECK_REORDERED) ?
                "deck_reordered" : (code==TF1_NATIVE_EVENT_DECK_GRAVEYARD_EXCHANGED) ? "deck_graveyard_exchanged" : (code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED) ?
                "hand_visibility_changed" : (code==TF1_NATIVE_EVENT_HAND_SHUFFLED) ?
                "hand_shuffled" : (code==TF1_NATIVE_EVENT_TURN_CHANGED) ?
                "turn_changed" : (code==TF1_NATIVE_EVENT_BATTLE_PHASE_STARTED) ?
                "battle_phase_started" : (code==TF1_NATIVE_EVENT_BATTLE_PHASE_SKIPPED) ?
                "battle_phase_skipped" : (code==TF1_NATIVE_EVENT_END_PHASE_STARTED) ?
                "end_phase_started" : (code==TF1_NATIVE_EVENT_OFF_FIELD_EFFECT_REQUEST_ADMITTED) ?
                "off_field_effect_request_admitted" : (code==TF1_NATIVE_EVENT_BATTLE_CLEANUP_COMPLETED) ? "battle_cleanup_completed" :
                (code==TF1_NATIVE_EVENT_FUSION_MATERIALS_RECORDED) ? "fusion_materials_recorded" : (code==TF1_NATIVE_EVENT_COPIED_SPELL_RESOLUTION_ENDED) ? "copied_spell_resolution_ended" : (code==TF1_NATIVE_EVENT_TRIBUTE_COMMITTED) ? "tribute_committed" : (code==TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED) ? "tribute_request_admitted" : (code==TF1_NATIVE_EVENT_SPELL_TRAP_FACE_CHANGED) ? "spell_trap_face_changed" : (code==TF1_NATIVE_EVENT_COUNTERS_CLEARED_ON_SET) ? "counters_cleared_on_set" : (code==TF1_NATIVE_EVENT_COUNTERS_CHANGED) ? "counters_changed" : (code==TF1_NATIVE_EVENT_DRAW_REDIRECTED_TO_FUSION_DECK) ? "draw_redirected_to_fusion_deck" : (code==TF1_NATIVE_EVENT_DRAW_BATCH_COMPLETED) ? "draw_batch_completed" : (code==TF1_NATIVE_EVENT_DRAW_REQUEST_ADMITTED) ? "draw_request_admitted" : (code==TF1_NATIVE_EVENT_DRAW_SHORTFALL) ? "draw_shortfall" : (code==TF1_NATIVE_EVENT_FIELD_DEPARTURE_COMMITTED) ? "field_departure_committed" : (code==TF1_NATIVE_EVENT_BANISHED_DEPARTURE) ? "banished_departure" : (code==TF1_NATIVE_EVENT_FUSION_DECK_DEPARTURE) ? "fusion_deck_departure" : (code==TF1_NATIVE_EVENT_HAND_DEPARTURE) ? "hand_departure" : (code==TF1_NATIVE_EVENT_DECK_DEPARTURE) ? "deck_departure" : (code==TF1_NATIVE_EVENT_GRAVEYARD_DEPARTURE) ? "graveyard_departure" : (code==TF1_NATIVE_EVENT_TOKEN_REMOVED) ? "token_removed" : (code==TF1_NATIVE_EVENT_TOKEN_PLACED) ? "token_placed" : generic_penalty ? "atk_penalty_applied" : (code==TF1_NATIVE_EVENT_BATTLE_ATK_PENALTY_APPLIED) ? "battle_atk_penalty_applied" : (code==TF1_NATIVE_EVENT_EXARION_UNIVERSE_PENALTY_APPLIED) ? "exarion_universe_penalty_applied" : (code==TF1_NATIVE_EVENT_AMAZONESS_BLOWPIPER_PENALTY_APPLIED) ? "amazoness_blowpiper_penalty_applied" : (code==TF1_NATIVE_EVENT_ROCKET_WARRIOR_PENALTY_APPLIED) ? "rocket_warrior_penalty_applied" : (code==TF1_NATIVE_EVENT_BATTLE_PROTECTION_APPLIED) ? "battle_protection_applied" : (code==TF1_NATIVE_EVENT_MAIN_SEQUENCE_ENDED) ? "main_sequence_ended" : (code==TF1_NATIVE_EVENT_END_PHASE_ENDED) ? "end_phase_ended" : (code==TF1_NATIVE_EVENT_TURN_SKIP_CLEARED) ? "turn_skip_cleared" : (code==TF1_NATIVE_EVENT_TURN_SKIP_APPLIED) ? "turn_skip_applied" : (code==TF1_NATIVE_EVENT_END_PHASE_SKIPPED) ? "end_phase_skipped" : (code==TF1_NATIVE_EVENT_STANDBY_PHASE_STARTED) ?
                "standby_phase_started" : (code==TF1_NATIVE_EVENT_STANDBY_PHASE_ENDED) ? "standby_phase_ended" : (code==TF1_NATIVE_EVENT_STANDBY_PHASE_SKIPPED) ? "standby_phase_skipped" : (code==TF1_NATIVE_EVENT_DRAW_PHASE_STARTED) ?
                "draw_phase_started" : (code==TF1_NATIVE_EVENT_DRAW_PHASE_ENDED) ? "draw_phase_ended" : (code==TF1_NATIVE_EVENT_DRAW_PHASE_SKIPPED) ? "draw_phase_skipped" : (code==TF1_NATIVE_EVENT_MAIN_PHASE_2_STARTED) ?
                "main_phase_2_started" : (code==TF1_NATIVE_EVENT_MAIN_PHASE_1_STARTED) ?
                "main_phase_1_started" : (code==TF1_NATIVE_EVENT_MAIN_PHASE_1_SKIPPED) ? "main_phase_1_skipped" : (code==TF1_NATIVE_EVENT_DECK_SHUFFLED) ?
                "deck_shuffled" : (code==TF1_NATIVE_EVENT_CHAIN_LINK_ACCEPTED) ?
                "chain_link_accepted" : (code==TF1_NATIVE_EVENT_SPELL_TRAP_ACTIVATED) ?
                "spell_trap_activated" : (code==TF1_NATIVE_EVENT_SPELL_TRAP_EFFECT_ACTIVATED) ?
                "spell_trap_effect_activated" : (code==TF1_NATIVE_EVENT_CHAIN_LINK_NEGATED) ?
                "chain_link_negated" : (code==TF1_NATIVE_EVENT_CHAIN_LINK_RESOLUTION_ENDED) ?
                "chain_link_resolution_ended" : tf1_lua_native_is_summon_attempt(code) ?
                "summon_attempt" : "monster_summoned");lua_setfield(s_vm,-2,"type");
            lua_pushinteger(s_vm,(lua_Integer)req->card_id);lua_setfield(s_vm,-2,"card_id");
            lua_pushinteger(s_vm,(lua_Integer)lua_code);lua_setfield(s_vm,-2,"native_code");
            if(code==TF1_NATIVE_EVENT_SPECIAL_SUMMON && req->event_summon_by_valkyrion) {
                lua_pushliteral(s_vm,"valkyrion");
                lua_setfield(s_vm,-2,"summon_method");
            } else if(code==TF1_NATIVE_EVENT_SPECIAL_SUMMON && req->event_summon_by_ritual) {
                lua_pushliteral(s_vm,"ritual");
                lua_setfield(s_vm,-2,"summon_method");
            } else if(code==TF1_NATIVE_EVENT_SPECIAL_SUMMON && req->event_summon_by_fusion) {
                lua_pushliteral(s_vm,"fusion");
                lua_setfield(s_vm,-2,"summon_method");
            } else if(code==TF1_NATIVE_EVENT_SPECIAL_SUMMON && req->event_summon_by_revival) {
                lua_pushliteral(s_vm,"revival");
                lua_setfield(s_vm,-2,"summon_method");
            } else if(code==TF1_NATIVE_EVENT_SPECIAL_SUMMON && req->event_summon_from_deck) {
                lua_pushliteral(s_vm,"deck");
                lua_setfield(s_vm,-2,"summon_method");
            } else if(code==TF1_NATIVE_EVENT_SPECIAL_SUMMON && req->event_summon_from_banished) {
                lua_pushliteral(s_vm,"banished_return");
                lua_setfield(s_vm,-2,"summon_method");
            }
            if(code==TF1_NATIVE_EVENT_NORMAL_SUMMON && req->event_tribute_count) {
                lua_pushinteger(s_vm,req->event_tribute_count-1u);
                lua_setfield(s_vm,-2,"tribute_count");
            }
            if(code==TF1_NATIVE_EVENT_BATTLE_CLEANUP_COMPLETED) {
                unsigned next=req->event_next_battle_stage;
                lua_pushstring(s_vm,next==1u ? "attack_selection" :
                                    next==2u ? "additional_attack" : "phase_end");
                lua_setfield(s_vm,-2,"continuation");
            }
            if(code==TF1_NATIVE_EVENT_FUSION_MATERIALS_RECORDED) {
                lua_pushinteger(s_vm,req->event_fusion_material_count);
                lua_setfield(s_vm,-2,"material_count");
            }
            if(code==TF1_NATIVE_EVENT_COPIED_SPELL_RESOLUTION_ENDED) {
                lua_pushinteger(s_vm,req->event_copied_spell_id);
                lua_setfield(s_vm,-2,"copied_spell_id");
            }
            if(code==TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED || code==TF1_NATIVE_EVENT_TRIBUTE_COMMITTED) {
                if(req->event_tribute_for_valkyrion) {
                    lua_pushliteral(s_vm,"valkyrion");
                    lua_setfield(s_vm,-2,"tribute_origin");
                } else if(req->event_tribute_for_ritual) {
                    lua_pushliteral(s_vm,"ritual");
                    lua_setfield(s_vm,-2,"tribute_origin");
                } else if(req->event_tribute_for_normal_summon) {
                    lua_pushliteral(s_vm,"normal_summon");
                    lua_setfield(s_vm,-2,"tribute_origin");
                }
                if(req->event_tribute_from_hand) {
                    lua_pushinteger(s_vm,TF1_ZONE_HAND);
                    lua_setfield(s_vm,-2,"source_zone");
                    lua_pushinteger(s_vm,req->event_destination_zone);
                    lua_setfield(s_vm,-2,"requested_destination_zone");
                } else {
                    lua_pushliteral(s_vm,"monster");
                    lua_setfield(s_vm,-2,"source_field_zone");
                }
            }
            if(code==TF1_NATIVE_EVENT_COUNTERS_CLEARED_ON_SET) {
                lua_pushinteger(s_vm,req->event_counters_cleared);
                lua_setfield(s_vm,-2,"cleared_count");
                lua_pushinteger(s_vm,req->event_field_position);
                lua_setfield(s_vm,-2,"position");
            }
            if(code==TF1_NATIVE_EVENT_SPELL_TRAP_FACE_CHANGED) {
                lua_pushinteger(s_vm,req->event_field_position);
                lua_setfield(s_vm,-2,"position");
                lua_pushboolean(s_vm,req->event_face_up);
                lua_setfield(s_vm,-2,"face_up");
            }
            if(code==TF1_NATIVE_EVENT_COUNTERS_CHANGED) {
                if(req->event_counter_delta) {
                    lua_pushinteger(s_vm,req->event_counter_delta);
                    lua_setfield(s_vm,-2,"counter_delta");
                }
                lua_pushboolean(s_vm,req->event_counter_increased);
                lua_setfield(s_vm,-2,"counter_increased");
                lua_pushinteger(s_vm,req->event_counter_channel);
                lua_setfield(s_vm,-2,"counter_channel");
            }
            if(code==TF1_NATIVE_EVENT_DRAW_REDIRECTED_TO_FUSION_DECK) {
                lua_pushinteger(s_vm,req->event_destination_player);
                lua_setfield(s_vm,-2,"destination_player");
            }
            if(code==TF1_NATIVE_EVENT_DRAW_REQUEST_ADMITTED) {
                lua_pushinteger(s_vm,req->event_draw_count);
                lua_setfield(s_vm,-2,"draw_count");
            }
            if(code==TF1_NATIVE_EVENT_DRAW_SHORTFALL) {
                lua_pushinteger(s_vm,req->event_missing_count);
                lua_setfield(s_vm,-2,"missing_count");
            }
            if(code==TF1_NATIVE_EVENT_DECK_GRAVEYARD_EXCHANGED) {
                lua_pushinteger(s_vm,req->event_deck_count);
                lua_setfield(s_vm,-2,"deck_count");
                lua_pushinteger(s_vm,req->event_graveyard_count);
                lua_setfield(s_vm,-2,"graveyard_count");
            }
            if(code==TF1_NATIVE_EVENT_FIELD_DEPARTURE_COMMITTED || req->event_hand_from_field) {
                lua_pushstring(s_vm,req->event_source_spell_trap_zone ? "spell_trap" : "monster");
                lua_setfield(s_vm,-2,"source_field_zone");
            }
            if(req->event_hand_from_battle_buffer) {
                lua_pushboolean(s_vm,1);
                lua_setfield(s_vm,-2,"from_battle_buffer");
            }
            if(req->event_hand_from_field || req->event_hand_source_zone || req->event_hand_from_battle_buffer) {
                lua_pushinteger(s_vm,req->event_hand_source_player);
                lua_setfield(s_vm,-2,"source_player");
            }
            unsigned source_zone=req->event_hand_source_zone;
            switch(code) {
                case TF1_NATIVE_EVENT_HAND_DEPARTURE: source_zone=TF1_ZONE_HAND; break;
                case TF1_NATIVE_EVENT_DECK_DEPARTURE: source_zone=TF1_ZONE_DECK; break;
                case TF1_NATIVE_EVENT_FUSION_DECK_DEPARTURE: source_zone=TF1_ZONE_FUSION_DECK; break;
                case TF1_NATIVE_EVENT_GRAVEYARD_DEPARTURE: source_zone=TF1_ZONE_GRAVEYARD; break;
                case TF1_NATIVE_EVENT_BANISHED_DEPARTURE: source_zone=TF1_ZONE_BANISHED; break;
            }
            if(source_zone) {
                lua_pushinteger(s_vm,(lua_Integer)source_zone);
                lua_setfield(s_vm,-2,"source_zone");
            }
            if ((code==TF1_NATIVE_EVENT_FIELD_DEPARTURE ||
                 code==TF1_NATIVE_EVENT_DESTRUCTION_REQUESTED) &&
                (req->event_subject_kind==2u || req->event_subject_kind==3u)) {
                lua_pushboolean(s_vm,req->event_destruction_marked);
                lua_setfield(s_vm,-2,"destruction_marked");
                if(req->event_destination_zone) {
                    lua_pushinteger(s_vm,req->event_destination_zone);
                    lua_setfield(s_vm,-2,"destination_zone");
                }
            }
            /* Tagged requests carry the actual summoned instance.
             * Legacy requests continue exposing the owner as event.card. */
#ifdef TF1_NATIVE_NORMAL_OTHER
            if (code==TF1_NATIVE_EVENT_DRAW ||
                code==TF1_NATIVE_EVENT_POSITION_CHANGED ||
                code==TF1_NATIVE_EVENT_MONSTER_TURNED_DOWN ||
                code==TF1_NATIVE_EVENT_MONSTER_SET ||
                code==TF1_NATIVE_EVENT_BATTLE_REVEAL_REQUESTED ||
                code==TF1_NATIVE_EVENT_SPELL_TRAP_REQUEST_ADMITTED ||
                code==TF1_NATIVE_EVENT_FORCED_ACTIVATION_REQUESTED ||
                code==TF1_NATIVE_EVENT_DIAMOND_DUDE_PROXY_REQUESTED ||
                code==TF1_NATIVE_EVENT_GRAVEYARD_DEPARTURE || code==TF1_NATIVE_EVENT_TOKEN_REMOVED || code==TF1_NATIVE_EVENT_TOKEN_PLACED || tf1_lua_native_is_atk_penalty_event(code) || code==TF1_NATIVE_EVENT_ATTACK_REDECLARED || code==TF1_NATIVE_EVENT_DIRECT_ATTACK_DECLARED || code==TF1_NATIVE_EVENT_ATTACK_TARGETED || code==TF1_NATIVE_EVENT_ATTACK_NEGATED ||
                code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_BUFFERED ||
                code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_RETURNED ||
                code==TF1_NATIVE_EVENT_BATTLE_PROTECTION_APPLIED || code==TF1_NATIVE_EVENT_MAIN_SEQUENCE_ENDED || code==TF1_NATIVE_EVENT_END_PHASE_ENDED || code==TF1_NATIVE_EVENT_DRAW_PHASE_ENDED || code==TF1_NATIVE_EVENT_STANDBY_PHASE_ENDED || code==TF1_NATIVE_EVENT_TURN_SKIP_CLEARED || code==TF1_NATIVE_EVENT_TURN_SKIP_APPLIED || code==TF1_NATIVE_EVENT_END_PHASE_SKIPPED || code==TF1_NATIVE_EVENT_MAIN_PHASE_1_SKIPPED || code==TF1_NATIVE_EVENT_STANDBY_PHASE_SKIPPED || code==TF1_NATIVE_EVENT_DRAW_PHASE_SKIPPED || code==TF1_NATIVE_EVENT_DECK_GRAVEYARD_EXCHANGED ||
                code==TF1_NATIVE_EVENT_CONTROL_CHANGED || code==TF1_NATIVE_EVENT_CONTROL_EXCHANGED ||
                code==TF1_NATIVE_EVENT_DECK_MILLED ||
                code==TF1_NATIVE_EVENT_MONSTER_REVEALED ||
                code==TF1_NATIVE_EVENT_MAIN_PHASE_END_FINAL ||
                code==TF1_NATIVE_EVENT_DRAW_PHASE ||
                code==TF1_NATIVE_EVENT_MAIN_PHASE_END_EARLY ||
                code==TF1_NATIVE_EVENT_BATTLE_PHASE_END ||
                code==TF1_NATIVE_EVENT_SPELL_TRAP_SET ||
                code==TF1_NATIVE_EVENT_ADDED_TO_HAND ||
                code==TF1_NATIVE_EVENT_HAND_DISCARD ||
                tf1_lua_native_is_chain_link_event(code) ||
                code==TF1_NATIVE_EVENT_HAND_EFFECT_REQUEST_ADMITTED ||
                tf1_lua_native_is_phase_transition_event(code) ||
                code==TF1_NATIVE_EVENT_TURN_CHANGED ||
                code==TF1_NATIVE_EVENT_FIELD_DEPARTURE_COMMITTED ||
                code==TF1_NATIVE_EVENT_BANISHED_DEPARTURE ||
                code==TF1_NATIVE_EVENT_OFF_FIELD_EFFECT_REQUEST_ADMITTED ||
                code==TF1_NATIVE_EVENT_BATTLE_CLEANUP_COMPLETED ||
                code==TF1_NATIVE_EVENT_FUSION_MATERIALS_RECORDED ||
                code==TF1_NATIVE_EVENT_COPIED_SPELL_RESOLUTION_ENDED ||
                code==TF1_NATIVE_EVENT_TRIBUTE_COMMITTED ||
                code==TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED ||
                code==TF1_NATIVE_EVENT_SPELL_TRAP_FACE_CHANGED ||
                code==TF1_NATIVE_EVENT_COUNTERS_CLEARED_ON_SET ||
                code==TF1_NATIVE_EVENT_COUNTERS_CHANGED ||
                code==TF1_NATIVE_EVENT_DRAW_REDIRECTED_TO_FUSION_DECK ||
                code==TF1_NATIVE_EVENT_DRAW_REQUEST_ADMITTED ||
                code==TF1_NATIVE_EVENT_DRAW_SHORTFALL ||
                code==TF1_NATIVE_EVENT_FIELD_DEPARTURE ||
                tf1_lua_native_is_hidden_zone_change(code) ||
                code==TF1_NATIVE_EVENT_DECK_SHUFFLED ||
                tf1_lua_native_is_summon_attempt(code) ||
                code==TF1_NATIVE_EVENT_CARD_BANISHED) {
                lua_pushinteger(s_vm,(lua_Integer)req->event_subject_player);
                lua_setfield(s_vm,-2,"player");
            }
            if (code==TF1_NATIVE_EVENT_COINS_TOSSED || code==TF1_NATIVE_EVENT_DIE_ROLLED) {
                lua_pushinteger(s_vm,req->event_subject_player);
                lua_setfield(s_vm,-2,"player");
                if(code==TF1_NATIVE_EVENT_COINS_TOSSED) {
                    lua_pushinteger(s_vm,req->event_coin_requested);
                    lua_setfield(s_vm,-2,"requested_result");
                    unsigned count=req->event_coin_count;
                    lua_createtable(s_vm,(int)count,0);
                    for(unsigned i=0;i<count;++i) {
                        lua_pushinteger(s_vm,(req->event_coin_bits>>(count-1u-i))&1u);
                        lua_rawseti(s_vm,-2,i+1u);
                    }
                    lua_setfield(s_vm,-2,"results");
                } else {
                    lua_pushinteger(s_vm,req->event_die_value);
                    lua_setfield(s_vm,-2,"result");
                }
            }
            if (code==TF1_NATIVE_EVENT_BATTLE_BUFFER_CARD_ID_CHANGED) {
                lua_pushinteger(s_vm,req->event_subject_player);
                lua_setfield(s_vm,-2,"request_player");
                lua_pushstring(s_vm,req->event_rewrite_defender_buffer ? "defender" : "attacker");
                lua_setfield(s_vm,-2,"buffer");
            }
            if (code==TF1_NATIVE_EVENT_FIELD_ENVIRONMENT_CHANGED) {
                lua_pushinteger(s_vm,req->event_subject_card_id);
                lua_setfield(s_vm,-2,"environment_id");
            }
            if (code==TF1_NATIVE_EVENT_BATTLE_STATE_FLAG_CHANGED) {
                lua_pushinteger(s_vm,req->event_zone_index);
                lua_setfield(s_vm,-2,"flag_bit");
                lua_pushboolean(s_vm,req->event_battle_flag_enabled);
                lua_setfield(s_vm,-2,"enabled");
            }
            if (code==TF1_NATIVE_EVENT_CARD_DESCRIPTOR_ID_CLEARED) {
                unsigned location=req->event_zone_index;
                lua_pushinteger(s_vm,req->event_subject_player);
                lua_setfield(s_vm,-2,"request_player");
                if(location<TF1_ZONE_HAND) {
                    lua_pushinteger(s_vm,location);
                    lua_setfield(s_vm,-2,"position");
                } else if(location<=TF1_ZONE_BANISHED) {
                    lua_pushinteger(s_vm,location);
                    lua_setfield(s_vm,-2,"source_zone");
                } else {
                    lua_pushstring(s_vm,location==TF1_OBSERVE_DESCRIPTOR_ATTACKER_BUFFER ?
                                   "attacker" : "defender");
                    lua_setfield(s_vm,-2,"buffer");
                }
            }
            if (code==TF1_NATIVE_EVENT_FIELD_CARD_ID_CHANGED) {
                lua_pushinteger(s_vm,req->event_subject_player);
                lua_setfield(s_vm,-2,"player");
                lua_pushinteger(s_vm,req->event_zone_index);
                lua_setfield(s_vm,-2,"position");
            }
            if (code==TF1_NATIVE_EVENT_HAND_CARD_REVEAL_REQUESTED || code==TF1_NATIVE_EVENT_OFF_FIELD_CARD_ID_CHANGED) {
                lua_pushinteger(s_vm,req->event_subject_player);
                lua_setfield(s_vm,-2,"player");
                lua_pushinteger(s_vm,req->event_hand_source_zone);
                lua_setfield(s_vm,-2,"source_zone");
            }
            if (code==TF1_NATIVE_EVENT_DECKS_REVERSED) {
                lua_pushboolean(s_vm,req->event_deck_reverse_flag);
                lua_setfield(s_vm,-2,"reverse_flag");
                lua_createtable(s_vm,2,0);
                for(unsigned side=0;side<2u;++side) {
                    lua_pushinteger(s_vm,req->event_reverse_deck_counts[side]);
                    lua_rawseti(s_vm,-2,side+1u);
                }
                lua_setfield(s_vm,-2,"deck_counts");
            }
            if (code==TF1_NATIVE_EVENT_SOURCE_ZONE_REORDERED) {
                lua_pushinteger(s_vm,(lua_Integer)req->event_subject_player);
                lua_setfield(s_vm,-2,"player");
                lua_pushinteger(s_vm,(lua_Integer)req->event_hand_source_zone);
                lua_setfield(s_vm,-2,"source_zone");
                lua_pushinteger(s_vm,(lua_Integer)req->event_previous_index);
                lua_setfield(s_vm,-2,"previous_index");
                lua_pushinteger(s_vm,(lua_Integer)req->event_zone_index);
                lua_setfield(s_vm,-2,"index");
            }
            if (code==TF1_NATIVE_EVENT_FIELD_MONSTERS_SHUFFLED) {
                lua_pushinteger(s_vm,(lua_Integer)req->event_subject_player);
                lua_setfield(s_vm,-2,"player");
                lua_pushinteger(s_vm,(lua_Integer)req->event_field_slot_mask);
                lua_setfield(s_vm,-2,"slot_mask");
            }
            if (code==TF1_NATIVE_EVENT_LP_ASSIGNED) {
                lua_pushinteger(s_vm,(lua_Integer)req->event_subject_player);
                lua_setfield(s_vm,-2,"player");
                lua_pushinteger(s_vm,(lua_Integer)req->event_previous_lp);
                lua_setfield(s_vm,-2,"previous_lp");
                lua_pushinteger(s_vm,(lua_Integer)req->event_assigned_lp);
                lua_setfield(s_vm,-2,"lp");
            }
            if (code==TF1_NATIVE_EVENT_BATTLE_DAMAGE_CANCELLED || code==TF1_NATIVE_EVENT_BATTLE_DAMAGE ||
                code==TF1_NATIVE_EVENT_BATTLE_DAMAGE_PENDING ||
                code==TF1_NATIVE_EVENT_LP_DEDUCTED || code==TF1_NATIVE_EVENT_LP_PAID || code==TF1_NATIVE_EVENT_EFFECT_DAMAGE ||
                code==TF1_NATIVE_EVENT_LP_GAINED) {
                lua_pushinteger(s_vm,(lua_Integer)req->event_subject_player);
                lua_setfield(s_vm,-2,"player");
                lua_pushinteger(s_vm,(lua_Integer)req->event_damage_amount);
                lua_setfield(s_vm,-2,"amount");
            }
            if (code==TF1_NATIVE_EVENT_POSITION_CHANGED && req->event_subject_kind==2u) {
                lua_pushstring(s_vm,req->event_position_defense ? "attack" : "defense");
                lua_setfield(s_vm,-2,"previous_position");
                lua_pushstring(s_vm,req->event_position_defense ? "defense" : "attack");
                lua_setfield(s_vm,-2,"position");
            }
            if (code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_RETURNED) {
                lua_pushinteger(s_vm,(lua_Integer)req->event_previous_player);
                lua_setfield(s_vm,-2,"previous_player");
            }
            if (tf1_lua_native_is_atk_penalty_event(code)) {
                unsigned record_key=5067u;
                int delta=-500;
                if(code==TF1_NATIVE_EVENT_BATTLE_ATK_PENALTY_APPLIED) {record_key=5245u;delta=-200;}
                if(code==TF1_NATIVE_EVENT_EXARION_UNIVERSE_PENALTY_APPLIED) {record_key=5452u;delta=-400;}
                if(code==TF1_NATIVE_EVENT_AMAZONESS_BLOWPIPER_PENALTY_APPLIED) record_key=5646u;
                lua_pushinteger(s_vm,record_key);
                lua_setfield(s_vm,-2,"record_key");
                lua_pushinteger(s_vm,delta);
                lua_setfield(s_vm,-2,"atk_delta");
            }
            if (code==TF1_NATIVE_EVENT_MAIN_SEQUENCE_ENDED) {
                lua_pushinteger(s_vm,(lua_Integer)req->event_main_phase);
                lua_setfield(s_vm,-2,"main_phase");
            }
            if (code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED) {
                lua_pushinteger(s_vm,(lua_Integer)req->event_subject_player);
                lua_setfield(s_vm,-2,"player");
                lua_pushboolean(s_vm,req->event_face_up);
                lua_setfield(s_vm,-2,"visible");
            }
            if (code==TF1_NATIVE_EVENT_CONTROL_CHANGED || code==TF1_NATIVE_EVENT_CONTROL_EXCHANGED) {
                lua_pushinteger(s_vm,(lua_Integer)(req->event_subject_player^1u));
                lua_setfield(s_vm,-2,"previous_player");
            }
            if (code==TF1_NATIVE_EVENT_HAND_DISCARD) {
                lua_pushboolean(s_vm,req->event_banishment_scheduled);
                lua_setfield(s_vm,-2,"banishment_scheduled");
            }
            if (code==TF1_NATIVE_EVENT_FIELD_DEPARTURE_COMMITTED ||
                code==TF1_NATIVE_EVENT_BANISHED_DEPARTURE || code==TF1_NATIVE_EVENT_CARD_BANISHED ||
                code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_BUFFERED) {
                lua_pushboolean(s_vm,req->event_face_up);
                lua_setfield(s_vm,-2,"face_up");
            }
            if (req->event_subject_kind==2u) {
                runtime_push_event_ref(s_vm,req,req->event_subject_card_id,req->event_subject_player,req->event_subject_serial);
                lua_setfield(s_vm,-2,"card");
                if((code==TF1_NATIVE_EVENT_CHAIN_LINK_ACCEPTED ||
                    tf1_lua_native_is_spell_trap_activation(code)) &&
                   req->event_chain_card_category) {
                    lua_pushstring(s_vm,req->event_chain_card_category==TF1_LUA_CHAIN_CARD_SPELL ? "spell" : "trap");
                    lua_setfield(s_vm,-2,"card_category");
                }
                if(code==TF1_NATIVE_EVENT_RELATION_REMOVED) {
                    lua_pushinteger(s_vm,req->event_relation_source_player);
                    lua_setfield(s_vm,-2,"source_player");
                    lua_pushinteger(s_vm,req->event_relation_source_position);
                    lua_setfield(s_vm,-2,"source_position");
                    lua_createtable(s_vm,2,0);
                    unsigned index=1u;
                    for(unsigned bit=0;bit<2u;++bit) {
                        if(req->event_removed_relation_classes&(1u<<bit)) {
                            lua_pushinteger(s_vm,10u+bit);
                            lua_rawseti(s_vm,-2,index++);
                        }
                    }
                    lua_setfield(s_vm,-2,"relation_classes");
                }
                if(code==TF1_NATIVE_EVENT_RELATION_ESTABLISHED) {
                    lua_pushinteger(s_vm,req->event_relation_class);
                    lua_setfield(s_vm,-2,"relation_class");
                    runtime_push_event_ref(s_vm,req,req->event_relation_source_id,
                                          req->event_relation_source_player,req->event_relation_source_serial);
                    lua_setfield(s_vm,-2,"source");
                }
            } else if(code!=TF1_NATIVE_EVENT_CARD_REVEAL_REQUESTED && req->event_subject_kind!=3u && (req->event_subject_kind==1u || req->source_serial!=0u)) {
                lua_getfield(s_vm,-2,"self");
                lua_setfield(s_vm,-2,"card");
            }
#else
            if (req->source_serial!=0u) {
                lua_getfield(s_vm,-2,"self"); /* ctx, event -> ctx.self */
                lua_setfield(s_vm,-2,"card");
            }
#endif
            /* event.summon deliberately ABSENT: no verified summon method. */
            nargs=2;
        }
    }
#endif
    s_runtime_building=out;
    s_instruction_count=0;
    lua_sethook(s_vm,instruction_hook,LUA_MASKCOUNT,TF1_LUA_HOOK_STEP);
    status=lua_pcall(s_vm,nargs,req->phase==TF1_LUA_RUNTIME_CHECK ? 1 : 0,0);
#ifdef TF1_LUA_NATIVE_SELECTION
    memset(s_runtime_target_tokens,0,sizeof(s_runtime_target_tokens));
#endif
    lua_sethook(s_vm,NULL,0,0);
    s_runtime_building=NULL;
    s_runtime_read_snapshot=NULL;
    if (status==LUA_OK && req->phase==TF1_LUA_RUNTIME_CHECK) {
        if (!lua_isboolean(s_vm,-1)) {lua_pop(s_vm,1);status=-89;}
        else {
            out->condition_ok=(uint8_t)lua_toboolean(s_vm,-1);
            lua_pop(s_vm,1);
        }
    }
    if (status==LUA_OK && req->phase==TF1_LUA_RUNTIME_TARGET) {
        /* A valid empty target set is a successful *read-only* query that
         * returns zero candidates. The native candidate scan will reject
         * activation, but slot1 can memoize that result until the live
         * snapshot changes instead of re-running Lua for every field slot.
         * Missing select_target() or malformed requests remain errors. */
        if (out->select_kind!=TF1_LUA_SELECT_TARGET || out->select_count!=1 ||
            out->candidate_count>10 || out->count || out->cost_count) status=-90;
    }
    if (status==LUA_OK && req->phase==TF1_LUA_RUNTIME_COST &&
        (out->cost_count!=1u || out->count!=0u)) {
        TF1_LUA_LOG("[TF1M] 5G7.1 card=%u dynamic cost must emit exactly one operation\n",req->card_id);
        status=-88; /* invalid number of cost commands */
    }
    if (status!=LUA_OK) {
        const char *error=status==-88 ? "invalid cost count" : (status==-89 ? "condition must return boolean" : (status==-90 ? "invalid target request" : lua_tostring(s_vm,-1)));
        TF1_LUA_LOG("[TF1M] 5G5 card=%u runtime failure=%d %s\n",
            req->card_id,status,error ? error : "(unknown)");
        if (lua_type(s_vm,-1)==LUA_TSTRING) lua_pop(s_vm,1); /* Lua error, not synthetic count error */
        memset(out,0,sizeof(*out));
        /* A conditional cost may legitimately emit nothing when unavailable.
         * Reject this slot2 query, but allow a later fresh query. Actual Lua
         * exceptions still disable the broken callback for the duel. */
        if (status!=-88 && status!=-90) {
            if(card->bundle_count)card->disabled_effects|=effect_bit;
            else card->callback_disabled=1;
        }
    }
    lua_pop(s_vm,1); /* manifest */
    if (status==LUA_OK && req->phase==TF1_LUA_RUNTIME_CHECK && out->condition_ok) {
        const Tf1LuaNativeProgram *plan=tf1_lua_native_program_find(req->card_id);
        if (plan && plan->dynamic_cost) {
            Tf1LuaRuntimeSnapshot cost_req=*req; /* same exact immutable snapshot */
            int rc;
            cost_req.phase=TF1_LUA_RUNTIME_COST;
            rc=runtime_evaluate(&cost_req,out);
            if (rc!=1) return rc;
            out->condition_ok=1;
        }
    }
    return status==LUA_OK ? 1 : -4;
}
static int runtime_evaluate_protected(lua_State *L) {
    const Tf1LuaRuntimeSnapshot *req=(const Tf1LuaRuntimeSnapshot*)lua_touserdata(L,1);
    Tf1LuaRuntimeReply *out=(Tf1LuaRuntimeReply*)lua_touserdata(L,2);
    int result=runtime_evaluate_core(req,out);
    lua_pushinteger(L,result);return 1;
}
static int runtime_evaluate(const Tf1LuaRuntimeSnapshot *req,Tf1LuaRuntimeReply *out) {
    int base,status,result;
    unsigned i;
    if(!s_vm || !req || !out)return -1;
    base=lua_gettop(s_vm);memset(out,0,sizeof(*out));
    lua_pushcfunction(s_vm,runtime_evaluate_protected);
    lua_pushlightuserdata(s_vm,(void*)req);lua_pushlightuserdata(s_vm,out);
    status=lua_pcall(s_vm,2,1,0);
    result=status==LUA_OK ? (int)lua_tointeger(s_vm,-1) : -4;
    lua_sethook(s_vm,NULL,0,0);lua_settop(s_vm,base);
    if(status!=LUA_OK) {
        s_runtime_building=NULL;
        s_runtime_read_snapshot=NULL;
#ifdef TF1_LUA_NATIVE_SELECTION
        memset(s_runtime_target_tokens,0,sizeof(s_runtime_target_tokens));
#endif
        memset(out,0,sizeof(*out));
        for(i=0;i<s_count;++i)if(s_cards[i].id==req->card_id) {
            if(s_cards[i].bundle_count) {
                unsigned code=(req->logical_event ? req->logical_event : tf1_lua_native_source_code(req->source_event));
                unsigned effect=code<TF1_LUA_EVENT_CAPACITY ? s_cards[i].effect_by_event[code] : 0u;
                if(effect)s_cards[i].disabled_effects|=1u<<(effect-1u);
            }
            else s_cards[i].callback_disabled=1;
            break;
        }
        TF1_LUA_LOG("[TF1LUA] card=%u runtime allocation failure=%d\n",(unsigned)req->card_id,status);
    }
    return result;
}
/* Native callback side: bounded wait, no Lua calls, no shared live pointers.
 * The mailbox is serialized with PSP kernel semaphore (host: pthread mutex),
 * not MIPS ll/sc atomics, which are not portable across Allegrex toolchains. */
int tf1_lua_runtime_request(const Tf1LuaRuntimeSnapshot *request, Tf1LuaRuntimeReply *reply) {
    unsigned tick;
    if (!request || !reply) return -1;
    if (!runtime_lock()) return -1;
    if (!s_current_duel || request->generation!=s_generation || s_runtime_state!=0) {
        runtime_unlock();return -2;
    }
    s_runtime_abandoned=0;
    s_runtime_snapshot=*request;
    s_runtime_state=1;
    runtime_unlock();
    for (tick=0;tick<250u;++tick) {
        if (!runtime_lock()) return -1;
        if (s_runtime_state==3) {
            *reply=s_runtime_reply;
            s_runtime_state=0;
            runtime_unlock();
            return 1;
        }
        runtime_unlock();
#ifdef TF1_HOST_TEST
        usleep(1000);
#else
        sceKernelDelayThread(1000);
#endif
    }
    if (!runtime_lock()) return -1;
    s_runtime_abandoned=1;
    /* A request not yet claimed can be cancelled immediately. Requests
     * already in progress are discarded by the worker on completion. */
    if (s_runtime_state==1 || s_runtime_state==3) s_runtime_state=0;
    runtime_unlock();
    return -3;
}
void tf1_lua_runtime_worker_tick(void) {
    Tf1LuaRuntimeSnapshot req;
    Tf1LuaRuntimeReply response;
    int result;
    if (!runtime_lock()) return;
    if (s_runtime_state!=1) { runtime_unlock();return; }
    req=s_runtime_snapshot;
    s_runtime_state=2;
    runtime_unlock();
    result=runtime_evaluate(&req,&response);
    if (result<0) memset(&response,0,sizeof(response));
    if (!runtime_lock()) return;
    s_runtime_reply=response;
    if (s_runtime_abandoned) s_runtime_state=0;
    else s_runtime_state=3;
    runtime_unlock();
}
#endif

static void dispatch_worker_event(const char *name, const Tf1DuelResult *result) {
    unsigned i;
    if (!s_vm) return;
    for (i = 0; i < s_count; ++i) {
        Tf1LuaCard *card = &s_cards[i];
        if (!card->bundle_count) {
            (void)call_card(card, name, 0, 0u, result, 0u);
            continue;
        }
        for (unsigned file = 1; file <= card->bundle_count; ++file) {
            if (!(card->disabled_effects & (1u << (file - 1u))))
                (void)call_card(card, name, 0, 0u, result, file);
        }
    }
}

int tf1_lua_observe_fusion(uint16_t card_id, unsigned controller) {
    unsigned i;
    if (!s_vm || !s_current_duel || controller > 1u) return -1;
    for (i = 0; i < s_count; ++i)
        if (s_cards[i].id == card_id)
            return call_card(&s_cards[i], "on_fusion_summoned", 1, controller, NULL, 0u);
    return -2;
}

void tf1_lua_duel_begin(uint32_t text_addr) {
    if (!s_vm) return;
    ++s_generation;
    s_duel_result_delivered = 0;
    {unsigned i;for(i=0;i<s_count;++i){s_cards[i].disabled_effects=0;s_cards[i].callback_disabled=0;}}
    s_current_duel = text_addr;
    TF1_LUA_LOG("[TF1M] 5F1 duel begin gen=%u text=%08X scripts=%u\n",
                s_generation, (unsigned)s_current_duel, s_count);
#if defined(TF1_LUA_NATIVE_V2) && defined(TF1_LUA_RUNTIME_CTX)
    tf1_lua_native_clear_pending_cost();
#endif
    dispatch_worker_event("on_duel_start", NULL);
}
/* Read the terminal publication from the EU duel module on the Lua worker.
 * The native frame writes outcome before reason. Compare both with their
 * sources, and recheck the sampled fields before publishing to Lua. */
void tf1_lua_duel_result_tick(const volatile void *image, uint32_t image_size) {
    enum {
        TURN = 0x10C084, OUTCOME = 0x10C2A4, REASON = 0x10C2A8,
        PLAYER_REASON = 0x10E518, PLAYER_STRIDE = 0xFAC,
        OUTCOME_LATCH = 0x111C74, STAGE = 0x111C88
    };
    const volatile uint32_t *words = image;
    Tf1DuelResult result;
    unsigned reason_player;
    unsigned reason_offset;

    if (!s_vm || !s_current_duel || s_duel_result_delivered ||
        !image || image_size < STAGE + sizeof(*words) || words[STAGE / 4] != 3u)
        return;

    result.outcome = words[OUTCOME / 4];
    if (result.outcome < 1u || result.outcome > 3u ||
        result.outcome != words[OUTCOME_LATCH / 4])
        return;

    result.turn_player = words[TURN / 4] & 1u;
    reason_player = result.turn_player ^ (result.outcome == 2u);
    reason_offset = PLAYER_REASON + reason_player * PLAYER_STRIDE;
    result.reason = words[REASON / 4];
    if (result.reason != words[reason_offset / 4] ||
        words[STAGE / 4] != 3u || words[OUTCOME / 4] != result.outcome ||
        words[OUTCOME_LATCH / 4] != result.outcome ||
        (words[TURN / 4] & 1u) != result.turn_player ||
        words[REASON / 4] != result.reason)
        return;

    s_duel_result_delivered = 1;
    dispatch_worker_event("on_duel_result", &result);
}

void tf1_lua_duel_end(void) {
    if (!s_vm || !s_current_duel) return;
    TF1_LUA_LOG("[TF1M] 5F1 duel end gen=%u text=%08X\n", s_generation, (unsigned)s_current_duel);
    s_current_duel = 0; /* on_duel_end observes inactive state */
#if defined(TF1_LUA_NATIVE_V2) && defined(TF1_LUA_RUNTIME_CTX)
    tf1_lua_native_clear_pending_cost();
#endif
    dispatch_worker_event("on_duel_end", NULL);
}

void tf1_lua_stop(void) {
#ifdef TF1_LUA_MINIMAL_TEST
    s_minimal_ready = 0;
    s_minimal_lp_amount = 0;
#endif
#ifdef TF1_LUA_NATIVE_V2
    s_native_count=0;
    memset(s_native_programs,0,sizeof(s_native_programs));
#ifdef TF1_LUA_RUNTIME_CTX
    tf1_lua_native_clear_pending_cost();
#endif
#ifdef TF1_LUA_RUNTIME_CTX
    if (runtime_lock()) {
        s_runtime_abandoned=1;
        s_runtime_state=0;
        runtime_unlock();
    }
    s_runtime_building=NULL;
    s_runtime_read_snapshot=NULL;
#endif
#endif
    if (s_vm) lua_close(s_vm);
    s_vm = NULL;
    s_collections_ref = 0;
#ifdef TF1_LUA_RUNTIME_CTX
#ifndef TF1_HOST_TEST
    if (s_runtime_sema>=0) { sceKernelDeleteSema(s_runtime_sema);s_runtime_sema=-1; }
#endif
#endif
    memset(s_cards, 0, sizeof(s_cards));
    memset(&s_allocator, 0, sizeof(s_allocator));
    s_count = 0;
    s_generation = 0;
    s_current_duel = 0;
}
unsigned tf1_lua_loaded_count(void) { return s_count; }
unsigned tf1_lua_duel_generation(void) { return s_generation; }

#ifdef TF1_LUA_MINIMAL_TEST
int tf1_lua_minimal_ready(void) { return s_minimal_ready == 1 && s_minimal_lp_amount >= 1u && s_minimal_lp_amount <= 16000u; }
unsigned tf1_lua_minimal_lp_amount(void) { return s_minimal_ready == 1 ? s_minimal_lp_amount : 0u; }
#endif

#ifdef TF1_LUA_NATIVE_V2
/* Enumerates existing original card scripts only; never needs card.toml.
   All numeric filenames are bounds checked; unknown/multi-group IDs ignored. */
static int scan_card_name(const char *name, uint16_t *id) {
    unsigned long v=0;
    const unsigned char *p=(const unsigned char *)name;
    if (!*p) return 0;
    for (;*p;++p) {
        if (*p<'0' || *p>'9') return 0;
        v=v*10ul+(*p-'0');
        if (v>65535ul) return 0;
    }
    if (v==0) return 0;
    *id=(uint16_t)v;
    return 1;
}
int tf1_lua_native_scan_originals(const char *cards_path) {
    int loaded=0;
    if (!s_vm || !cards_path) return -1;
    s_original_scan_error_count=0;
    TF1_LUA_LOG("[TF1M] 5G3.2 player recipient enabled (self/opponent)\n");
#ifndef TF1_HOST_TEST
    {
        SceUID directory=sceIoDopen(cards_path);
        SceIoDirent dir;
        if (directory<0) return 0;
        memset(&dir,0,sizeof(dir));
        while (sceIoDread(directory,&dir)>0) {
            uint16_t id;
            unsigned group;
            char path[192];
            int r;
            if (scan_card_name(dir.d_name,&id) && tf1_lua_native_original_group(id,&group)
#ifdef TF1_DYNAMIC_CARDS
                && !tf1_dynamic_find(id)
#endif
            ) {
                snprintf(path,sizeof(path),"%s/%u/effect.lua",cards_path,(unsigned)id);
                r=tf1_lua_load_card(id,path);
                if (r==1) ++loaded;
                if (r<0) {
                    record_original_scan_error(id,r);
                    TF1_LUA_LOG("[TF1M] 5G3 card=%u load failed=%d (vanilla)\n",(unsigned)id,r);
                }
            }
            memset(&dir,0,sizeof(dir));
        }
        sceIoDclose(directory);
    }
#else
    {
        DIR *directory=opendir(cards_path);
        struct dirent *entry;
        if (!directory) return 0;
        while ((entry=readdir(directory))!=NULL) {
            uint16_t id;
            unsigned group;
            char path[512];
            int r;
            if (!scan_card_name(entry->d_name,&id) || !tf1_lua_native_original_group(id,&group)) continue;
#ifdef TF1_DYNAMIC_CARDS
            if (tf1_dynamic_find(id)) continue;
#endif
            if (snprintf(path,sizeof(path),"%s/%u/effect.lua",cards_path,(unsigned)id)>=(int)sizeof(path)) continue;
            r=tf1_lua_load_card(id,path);
            if (r==1) ++loaded;
            else if (r<0) record_original_scan_error(id,r);
        }
        closedir(directory);
    }
#endif
    return loaded;
}
#endif

#ifdef TF1_VANILLA_HERO_BATCH
int tf1_lua_native_scan_vanilla_manifests(const char *root) {
    unsigned i;int loaded=0;
    if(!root || !s_vm || tf1_manifest_errors())return -1;
    for(i=0;i<tf1_manifest_count();++i) {
        const Tf1Manifest *entry=tf1_manifest_at(i);
        char path[240];int status;
        if(!entry || !entry->vanilla_effect)continue;
        if(tf1_manifest_path(path,sizeof(path),root,entry->id,"effect.lua")<0)continue;
        status=tf1_lua_load_card(entry->id,path);
        if(status==1)++loaded;
        else {record_original_scan_error(entry->id,status);TF1_LUA_LOG("[TF1HERO] id=%u effect load=%d\n",(unsigned)entry->id,status);}
    }
    return loaded;
}
#endif
