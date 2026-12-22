/* TF1Effects 5F.1 - safe worker-only Lua bridge resident in TF1Effects.prx.
 * No native pointers are exported to Lua; no calls from MIPS duel callbacks.
 * Lua is initialized and used only by the existing plugin worker thread.
 */
#include "tf1_lua_engine.h"
#ifdef TF1_LUA_NATIVE_V2
#include "tf1_lua_native.h"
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
} Tf1LuaCard;

static Tf1LuaAllocator s_allocator;
static lua_State *s_vm;
/* Shared helper functions are referenced by each private card environment. */
static int s_collections_ref = 0;
static Tf1LuaCard s_cards[TF1_LUA_MAX_CARDS];
static unsigned s_count;
static unsigned s_generation;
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
static int only_keys3(lua_State *L, int table, const char *first, const char *second, const char *third) {
    int ok = 1;
    lua_pushnil(L);
    while (lua_next(L, table) != 0) {
        const char *key = lua_type(L, -2) == LUA_TSTRING ? lua_tostring(L, -2) : NULL;
        if (!key || (strcmp(key, first) != 0 && (!second || strcmp(key, second) != 0)
                     && (!third || strcmp(key, third) != 0)))
            ok = 0;
        lua_pop(L, 1);
    }
    return ok;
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
        const char *k=lua_type(L,-2)==LUA_TSTRING ? lua_tostring(L,-2):NULL;
        if (!k || (strcmp(k,a) && strcmp(k,b) && strcmp(k,c) && strcmp(k,d) && strcmp(k,e))) ok=0;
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
        const char *k=lua_type(L,-2)==LUA_TSTRING ? lua_tostring(L,-2):NULL;
        int ok=k && (!strcmp(k,a)||!strcmp(k,b)||!strcmp(k,c)||!strcmp(k,d)||!strcmp(k,e)||!strcmp(k,f)||!strcmp(k,g));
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
        const char *k=lua_type(L,-2)==LUA_TSTRING ? lua_tostring(L,-2):NULL;
        int ok=k && (!strcmp(k,a)||!strcmp(k,b)||!strcmp(k,c)||!strcmp(k,d)||!strcmp(k,e)||!strcmp(k,f));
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
    uint32_t event_mask=0u;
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
            if(len<1u || len>8u){lua_pop(L,1);return 0;}
            for(j=1u;j<=len;++j) {
                unsigned family=0u;
                uint32_t bit=0u;
                lua_rawgeti(L,-1,(lua_Integer)j);
                if (lua_type(L,-1)==LUA_TSTRING) {
                    const char *name=lua_tostring(L,-1);
                    if(!strcmp(name,"monster_summoned")) family=TF1_LUA_ON_MONSTER_SUMMONED;
                    else if(!strcmp(name,"standby_phase")) family=TF1_LUA_ON_STANDBY_PHASE;
                    if(mode==2 || len!=2u) family=0u;
                    mode=1;
                } else if(lua_isinteger(L,-1)) {
                    lua_Integer value=lua_tointeger(L,-1);
                    if (mode!=1 && value>=0 && value<=63)
                        bit=tf1_lua_native_event_bit((unsigned)value);
                    mode=2;
                }
                lua_pop(L,1);
                if(mode==1) {
                    if(!family || (on_kind&family)) {lua_pop(L,1);return 0;}
                    on_kind=(uint8_t)(on_kind|family);
                } else {
                    if(!bit || (event_mask&bit)){lua_pop(L,1);return 0;}
                    event_mask|=bit;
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
            }
        } else {lua_pop(L,1);return 0;}
        /* Legacy authors subscribe by family, new authors by exact code. */
        if(!event_mask) {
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
        if (on_kind&(TF1_LUA_ON_STANDBY_PHASE|TF1_LUA_ON_END_PHASE|TF1_LUA_ON_BATTLE)) {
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
            uint32_t bit=0u;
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
        if (!lua_isfunction(L,-1)) {lua_pop(L,1);return 0;}
        dynamic_target=1;
    }
    lua_pop(L,1);
#else
    lua_getfield(L,root,"target");
    if (!lua_isnil(L,-1)) {lua_pop(L,1);return 0;}
    lua_pop(L,1);
#endif
    lua_getfield(L,root,"resolve");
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
        if (!dynamic_cost && !compile_native_cost(L,root,&program->cost)) return 0;
#endif
        return 1;
    }
#endif
#ifdef TF1_LUA_COST_V1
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
        strcmp(kind,"fusion") && strcmp(kind,"ritual"))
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
        lua_getfield(L,1,"summon");
        if (lua_istable(L,-1)) {
            /* Future native adapters may supply independently verified
             * method and kind. No currently installed Group-1 adapter does. */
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
static void runtime_push_other_ref(lua_State *L,const Tf1LuaRuntimeSnapshot *snapshot) {
    Tf1LuaSourceRef *r=(Tf1LuaSourceRef*)lua_newuserdatauv(L,sizeof(*r),0);
    r->card_id=snapshot->event_subject_card_id;
    r->controller=snapshot->event_subject_player;
    r->serial=snapshot->event_subject_serial;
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
        const char *fields[] = {"on_fusion_summoned", "on_duel_start", "on_duel_end"};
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

int tf1_lua_load_card(uint16_t card_id, const char *path) {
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

/* Only the worker thread invokes Lua. This bridge receives scalar data only.
 * Returning true from on_fusion_summoned only expresses a request; it does
 * NOT choose targets or modify the game in milestone 5F.1. */
static int call_card(Tf1LuaCard *card, const char *name, int fusion, unsigned controller) {
    int status, outcome=0;
    if (card->callback_disabled) return 0;
    lua_rawgeti(s_vm, LUA_REGISTRYINDEX, card->registry_ref);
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
    s_instruction_count = 0;
    lua_sethook(s_vm, instruction_hook, LUA_MASKCOUNT, TF1_LUA_HOOK_STEP);
    status = lua_pcall(s_vm, 1, fusion ? 1 : 0, 0);
    lua_sethook(s_vm, NULL, 0, 0);
    if (status != LUA_OK) {
        const char *message = lua_tostring(s_vm, -1);
        TF1_LUA_LOG("[TF1M] 5F1 card=%u %s callback error=%d message=%s\n",
                    card->id, name, status, message ? message : "(non-string Lua error)");
        lua_pop(s_vm, 1);
        card->callback_disabled = 1;
        outcome = -4;
    } else if (fusion) {
        if (!lua_isboolean(s_vm, -1)) {
            TF1_LUA_LOG("[TF1M] 5F1 card=%u %s invalid return (boolean required)\n", card->id, name);
            card->callback_disabled = 1;
            outcome = -5;
        } else outcome = lua_toboolean(s_vm, -1) ? 1 : 0;
        lua_pop(s_vm, 1);
    } else {
        TF1_LUA_LOG("[TF1M] 5F1 card=%u %s OK gen=%u\n", card->id, name, s_generation);
    }
    lua_pop(s_vm, 1); /* registry card table */
    return outcome;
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
    if (amount<1 || amount>(op==TF1_LUA_NATIVE_DRAW ? 5 : 16000))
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
static int runtime_draw(lua_State *L) { return runtime_record(L,TF1_LUA_NATIVE_DRAW,"draw"); }

#ifdef TF1_LUA_FIELD_QUERY
/* Runs only on the worker. No game-memory reads and no effect pointers. */
static const Tf1LuaRuntimeSnapshot *s_runtime_read_snapshot;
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
static int runtime_selected_field_action(lua_State *L, unsigned op_id, const char *name) {
    lua_Integer index;
    if (!s_runtime_read_snapshot || !s_runtime_building ||
        s_runtime_read_snapshot->phase!=TF1_LUA_RUNTIME_RESOLVE ||
        lua_gettop(L)!=2 || !lua_istable(L,1) || !lua_istable(L,2))
        return luaL_error(L,"%s expects ctx:method(target)",name);
    lua_getfield(L,1,"targets");
    lua_getfield(L,2,"index");
    if (!lua_isinteger(L,-1)) return luaL_error(L,"target has no native index");
    index=lua_tointeger(L,-1);lua_pop(L,1);
    if (index<1 || index>5 || index>(lua_Integer)s_runtime_read_snapshot->selected_count ||
        !(s_runtime_read_snapshot->selected_valid & (1u<<(index-1))))
        return luaL_error(L,"target is not a live native selection");
    lua_rawgeti(L,-1,index);
    if (!lua_rawequal(L,-1,2)) return luaL_error(L,"forged or detached target");
    lua_pop(L,2);
    if (s_runtime_building->count>=TF1_LUA_NATIVE_MAX_OPERATIONS)
        return luaL_error(L,"action budget exceeded");
    {Tf1LuaNativeOperation *op=&s_runtime_building->operations[s_runtime_building->count++];
     op->op=(uint16_t)op_id; op->argument=(uint16_t)(index-1); op->player=0;}
    return 0;
}
static int runtime_destroy(lua_State *L) {
    return runtime_selected_field_action(L,TF1_LUA_NATIVE_DESTROY_TARGET,"destroy");
}
static int runtime_return_to_hand(lua_State *L) {
    return runtime_selected_field_action(L,TF1_LUA_NATIVE_RETURN_TO_HAND_TARGET,"return_to_hand");
}
static void runtime_targets(lua_State *L, const Tf1LuaRuntimeSnapshot *snapshot) {
    unsigned i;
    lua_newtable(L);
    for(i=0;i<snapshot->selected_count && i<5;++i) {
        if (!(snapshot->selected_valid & (1u<<i))) continue;
        lua_newtable(L);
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
static int runtime_evaluate(const Tf1LuaRuntimeSnapshot *req, Tf1LuaRuntimeReply *out) {
    unsigned i;
    int nargs=1;
    int status;
    Tf1LuaCard *card=NULL;
    if (!s_vm || !s_current_duel || req->generation!=s_generation) return -1;
    for (i=0;i<s_count;++i)
        if (s_cards[i].id==req->card_id) { card=&s_cards[i]; break; }
    if (!card || card->callback_disabled) return -2;
    memset(out,0,sizeof(*out));
    lua_rawgeti(s_vm,LUA_REGISTRYINDEX,card->registry_ref); /* manifest */
    if (req->phase!=TF1_LUA_RUNTIME_RESOLVE && req->phase!=TF1_LUA_RUNTIME_COST && req->phase!=TF1_LUA_RUNTIME_CHECK && req->phase!=TF1_LUA_RUNTIME_TARGET) {
        lua_pop(s_vm,1); return -3;
    }
    lua_getfield(s_vm,-1,req->phase==TF1_LUA_RUNTIME_COST ? "cost" : (req->phase==TF1_LUA_RUNTIME_CHECK ? "condition" : (req->phase==TF1_LUA_RUNTIME_TARGET ? "target" : "resolve")));
    if (!lua_isfunction(s_vm,-1)) { lua_pop(s_vm,2); return -3; }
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
    lua_pushinteger(s_vm,(lua_Integer)((req->source_event>>6)&63u));lua_setfield(s_vm,-2,"event_code");
    if (req->phase==TF1_LUA_RUNTIME_RESOLVE) {
#ifdef TF1_LUA_NATIVE_SELECTION
        runtime_targets(s_vm,req);lua_setfield(s_vm,-2,"targets");
        lua_pushcfunction(s_vm,runtime_destroy);lua_setfield(s_vm,-2,"destroy");
        lua_pushcfunction(s_vm,runtime_return_to_hand);lua_setfield(s_vm,-2,"return_to_hand");
#endif
        lua_pushcfunction(s_vm,runtime_gain_lp); lua_setfield(s_vm,-2,"gain_lp");
        lua_pushcfunction(s_vm,runtime_draw); lua_setfield(s_vm,-2,"draw");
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
    s_runtime_read_snapshot=req;
#endif
#ifdef TF1_FUSION_TRIGGER_PROBE
    if (req->phase==TF1_LUA_RUNTIME_CHECK) {
        const Tf1LuaNativeProgram *plan=tf1_lua_native_program_find(req->card_id);
        if (plan && plan->on_kind!=TF1_LUA_ON_NONE &&
            plan->on_kind<=TF1_LUA_ON_MAX) {
            /* An immutable event description derived solely from checked
             * native data. Method is NOT exposed: the observed game flag has
             * not been proven to distinguish Fusion from other summons. */
            lua_newtable(s_vm);
            lua_pushstring(s_vm,(((req->source_event>>6)&63u)==TF1_NATIVE_EVENT_STANDBY_PHASE) ?
                "standby_phase" : (((req->source_event>>6)&63u)==TF1_NATIVE_EVENT_END_PHASE) ?
                "end_phase" : (((req->source_event>>6)&63u)==TF1_NATIVE_EVENT_ATTACK_DECLARED) ?
                "attack_declared" : (((req->source_event>>6)&63u)==TF1_NATIVE_EVENT_DAMAGE_STEP_STARTED) ?
                "damage_step_started" : (((req->source_event>>6)&63u)==TF1_NATIVE_EVENT_BATTLE_DESTROYED) ?
                "battle_destroyed" : "monster_summoned");lua_setfield(s_vm,-2,"type");
            lua_pushinteger(s_vm,(lua_Integer)req->card_id);lua_setfield(s_vm,-2,"card_id");
            lua_pushinteger(s_vm,(lua_Integer)((req->source_event>>6)&63u));lua_setfield(s_vm,-2,"native_code");
            /* Normal tagged requests carry the actual summoned instance.
             * Legacy requests continue exposing the owner as event.card. */
#ifdef TF1_NATIVE_NORMAL_OTHER
            if (req->event_subject_kind==2u) {
                runtime_push_other_ref(s_vm,req);
                lua_setfield(s_vm,-2,"card");
            } else if(req->event_subject_kind==1u || req->source_serial!=0u) {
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
    lua_sethook(s_vm,NULL,0,0);
    s_runtime_building=NULL;
#ifdef TF1_LUA_FIELD_QUERY
    s_runtime_read_snapshot=NULL;
#endif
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
        if (status!=-88 && status!=-90) card->callback_disabled=1;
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

static void dispatch_worker_event(const char *name) {
    unsigned i;
    if (!s_vm) return;
    for (i = 0; i < s_count; ++i)
        (void)call_card(&s_cards[i], name, 0, 0u);
}

int tf1_lua_observe_fusion(uint16_t card_id, unsigned controller) {
    unsigned i;
    if (!s_vm || !s_current_duel || controller > 1u) return -1;
    for (i = 0; i < s_count; ++i)
        if (s_cards[i].id == card_id)
            return call_card(&s_cards[i], "on_fusion_summoned", 1, controller);
    return -2;
}

void tf1_lua_duel_begin(uint32_t text_addr) {
    if (!s_vm) return;
    ++s_generation;
    s_current_duel = text_addr;
    TF1_LUA_LOG("[TF1M] 5F1 duel begin gen=%u text=%08X scripts=%u\n",
                s_generation, (unsigned)s_current_duel, s_count);
#if defined(TF1_LUA_NATIVE_V2) && defined(TF1_LUA_RUNTIME_CTX)
    tf1_lua_native_clear_pending_cost();
#endif
    dispatch_worker_event("on_duel_start");
}
void tf1_lua_duel_end(void) {
    if (!s_vm || !s_current_duel) return;
    TF1_LUA_LOG("[TF1M] 5F1 duel end gen=%u text=%08X\n", s_generation, (unsigned)s_current_duel);
    s_current_duel = 0; /* on_duel_end observes inactive state */
#if defined(TF1_LUA_NATIVE_V2) && defined(TF1_LUA_RUNTIME_CTX)
    tf1_lua_native_clear_pending_cost();
#endif
    dispatch_worker_event("on_duel_end");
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
