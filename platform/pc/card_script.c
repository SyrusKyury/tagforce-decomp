/* Card scripts written by hand (include/host_script.h). The language is the one of the card editor's page: the same prelude
   (duel/lua/effects/lua_effects_prelude.h) in the same sandbox, here with the game's duel behind it.

   Lua is compiled into this file, everything static: the game has its own malloc, snprintf, strtod and file functions, which a separate
   Lua would find instead of the system's, and several of its modules share names. */
#include <ctype.h>
#include <limits.h>
#include <locale.h>
#include <math.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#define rand system_rand            /* the game has its own, with another type */
#define srand system_srand
#include <stdlib.h>
#undef rand
#undef srand
#include <string.h>
#include <time.h>

void *__libc_malloc(size_t);
void __libc_free(void *);

/* ---- what Lua takes from the system, without the names the game has too */
static void *unit_realloc(void *p, size_t n)
{
    size_t *block = p != NULL ? (size_t *)p - 2 : NULL, *next;

    if (n == 0) {
        __libc_free(block);
        return NULL;
    }
    next = __libc_malloc(n + 2 * sizeof *next);
    if (next == NULL)
        return NULL;
    next[0] = n;
    if (block != NULL) {
        memcpy(next + 2, p, block[0] < n ? block[0] : n);
        __libc_free(block);
    }
    return next + 2;
}
static void *unit_calloc(size_t n, size_t size)
{
    void *p = unit_realloc(NULL, n * size);

    return p != NULL ? memset(p, 0, n * size) : NULL;
}
static void unit_free(void *p) { if (p != NULL) unit_realloc(p, 0); }
static int unit_snprintf(char *out, size_t size, const char *format, ...)
{
    va_list ap;
    int n;

    va_start(ap, format);
    n = vsnprintf(out, size, format, ap);
    va_end(ap);
    return n;
}
#undef snprintf
#undef strtod
#undef getc
#undef feof
#undef ferror
#undef abort
/* the game's memcmp is a strncmp: it stops at a 0 (src/BOOT/libc_string.c) */
static int unit_memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *x = a, *y = b;

    for (; n != 0; n--, x++, y++)
        if (*x != *y)
            return *x - *y;
    return 0;
}

#define malloc(n) unit_realloc(NULL, n)
#define calloc unit_calloc
#define realloc unit_realloc
#define free unit_free
#define snprintf unit_snprintf
#undef memcmp
#define memcmp unit_memcmp
#define strtod(s, end) ((double)strtold(s, end))
#define fopen(name, mode) ((FILE *)0)          /* scripts never read files */
#define freopen(name, mode, f) ((FILE *)0)
#define fclose(f) ((void)(f), 0)
#define fread(to, size, n, f) ((void)(f), (size_t)0)
#define getc(f) ((void)(f), EOF)
#define feof(f) ((void)(f), 1)
#define ferror(f) ((void)(f), 1)
#define abort() __builtin_trap()
#define lua_writestring(s, l) ((void)(s), (void)(l))
#define lua_writeline() ((void)0)
#define lua_writestringerror(s, p) ((void)(s), (void)(p))
#define lua_getlocaledecpoint() '.'
#define luai_makeseed(L) 1u
#define strcoll strcmp                         /* the same order everywhere */

#define LUA_CORE
#define LUA_LIB
#define lvm_c
#include "luaconf.h"
#undef LUAI_FUNC
#undef LUAI_DDEC
#undef LUAI_DDEF
#undef LUA_API
#undef LUALIB_API
#undef LUAMOD_API
#define LUAI_FUNC static
#define LUAI_DDEC(def)
#define LUAI_DDEF static
#define LUA_API static
#define LUALIB_API static
#define LUAMOD_API static
#include "lzio.c"
#include "lctype.c"
#include "lopcodes.c"
#include "lmem.c"
#include "lundump.c"
#include "ldump.c"
#include "lstate.c"
#include "lgc.c"
#include "llex.c"
#include "lcode.c"
#include "lparser.c"
#include "ldebug.c"
#include "lfunc.c"
#include "lobject.c"
#include "ltm.c"
#include "lstring.c"
#include "ltable.c"
#include "ldo.c"
#include "lvm.c"
#include "lapi.c"
#include "lauxlib.c"
#include "lbaselib.c"
#include "lmathlib.c"
#include "lstrlib.c"
#include "ltablib.c"
#include "lutf8lib.c"

#include "duel_lua.c"
#include "../malicious/lua_malicious.c"
#include "../effects/lua_effects_prelude.h"

/* the names Lua has and the game's headers too */
#undef cast
#undef check
#undef next
#undef field

#include "card_db.h"
#include "host_cards.h"
#include "host_script.h"

#define INSTRUCTIONS 200000u
#define MEMORY (8u * 1024u * 1024u)
#define NAME_BYTES 64
#define TEXT_AT (8 + NAME_BYTES)   /* platform/web/ui/lib/game_cards.js, scriptBlock */
#define PROGRAM_BYTES (HOST_PROGRAM_HEAD + HOST_PROGRAM_STEPS * HOST_PROGRAM_STEP + 2 * HOST_CLAUSES * HOST_CLAUSE)
#define SMALL 200

enum { EVENT_SUMMONED = 1, EVENT_FLIPPED, EVENT_DESTROYED, EVENT_DISCARDED, EVENT_SENT, EVENT_ATTACK, EVENT_PHASE };
enum { CAUSE_NORMAL = 1, CAUSE_FLIP = 2, CAUSE_SPECIAL = 4, CAUSE_BATTLE = 8, CAUSE_EFFECT = 16, CAUSE_COST = 32 };
enum { TIMING_ACTIVATE, TIMING_IGNITION, TIMING_QUICK, TIMING_TRIGGER };
enum { PLACE_FIELD = 1, PLACE_HAND, PLACE_GRAVEYARD };
enum { SCOPE_SELF = 1, SCOPE_OTHER, SCOPE_ANY };
enum { AURA_THIS = 1, AURA_EQUIPPED, AURA_MONSTERS };
#define POOL(zones, side) ((zones) | (side) << 8)
#define POOL_WINDOW 0x1000
#define NO_CARD 0xFFFFFFFFu        /* a card that is not there: none fits */

typedef unsigned char u8;

static u8 programs[HOST_CARDS_MAX][HOST_EFFECTS][PROGRAM_BYTES];
static const u8 *blobs[HOST_CARDS_MAX][HOST_EFFECTS];              /* the script behind each */

/* Two sandboxes: a continuous effect can be asked for while the script of another one runs and reads the ATK of a card. */
typedef struct Vm {
    LuaSandbox *sandbox;
    const u8 *blob;
    const char *mode;              /* NULL while a script is described */
    const HostScriptCall *call;
    HostScriptOp *ops;
    int n_ops;
} Vm;
static Vm effects, auras;
static int opened;                 /* 1 ready, -1 there is no memory for it */

static unsigned int get16(const u8 *b) { return b[0] | (unsigned int)b[1] << 8; }
static unsigned int get32(const u8 *b) { return get16(b) | get16(b + 2) << 16; }
static void put16(u8 *b, unsigned int v) { b[0] = (u8)v; b[1] = (u8)(v >> 8); }

/* ---- the numbers of this side: the ones of the programs where there are some */
typedef struct Name { const char *name; int value; } Name;

static const Name KINDS[] = { { "monster", 15 }, { "spell", 16 }, { "trap", 32 }, { 0, 0 } };
static const Name RACES[] = { { "dragon", 1 }, { "zombie", 2 }, { "fiend", 3 }, { "pyro", 4 }, { "sea-serpent", 5 }, { "rock", 6 }, { "machine", 7 },
    { "fish", 8 }, { "dinosaur", 9 }, { "insect", 10 }, { "beast", 11 }, { "beast-warrior", 12 }, { "plant", 13 }, { "aqua", 14 }, { "warrior", 15 },
    { "winged-beast", 16 }, { "fairy", 17 }, { "spellcaster", 18 }, { "thunder", 19 }, { "reptile", 20 }, { "divine-beast", 21 }, { 0, 0 } };
static const Name ATTRIBUTES[] = { { "light", 1 }, { "dark", 2 }, { "water", 3 }, { "fire", 4 }, { "earth", 5 }, { "wind", 6 }, { "divine", 7 }, { 0, 0 } };
static const Name FACES[] = { { "up", 1 }, { "down", 2 }, { 0, 0 } };
static const Name POSITIONS[] = { { "attack", 4 }, { "defense", 8 }, { 0, 0 } };
static const Name SIDES[] = { { "self", HOST_SIDE_SELF }, { "opponent", HOST_SIDE_OPPONENT }, { "any", HOST_SIDE_BOTH }, { 0, 0 } };
static const Name PLACES[] = { { "field", PLACE_FIELD }, { "hand", PLACE_HAND }, { "graveyard", PLACE_GRAVEYARD }, { 0, 0 } };
static const Name SCOPES[] = { { "self", SCOPE_SELF }, { "other", SCOPE_OTHER }, { "any", SCOPE_ANY }, { 0, 0 } };
static const Name PHASES[] = { { "draw", 1 }, { "standby", 2 }, { "main1", 3 }, { "battle", 4 }, { "main2", 5 }, { "end", 6 }, { 0, 0 } };
static const Name TURNS[] = { { "any", 0 }, { "own", 1 }, { "opponent", 2 }, { 0, 0 } };
static const Name WHENS[] = { { "any", 0 }, { "opponent_attacks", HOST_WHEN_THEY_ATTACK }, { "opponent_summons", HOST_WHEN_THEY_SUMMON },
    { "opponent_activates", HOST_WHEN_THEY_ACTIVATE }, { 0, 0 } };
static const Name CAUSES[] = { { "battle", CAUSE_BATTLE }, { "effect", CAUSE_EFFECT }, { "cost", CAUSE_COST }, { 0, 0 } };
static const Name TIMINGS[] = { { "ignition", TIMING_IGNITION }, { "quick", TIMING_QUICK }, { "trigger", TIMING_TRIGGER }, { "activate", TIMING_ACTIVATE }, { 0, 0 } };
static const Name SUMMONS[] = { { "fusion", HOST_VERB_FUSION }, { "ritual", HOST_VERB_RITUAL }, { 0, 0 } };
static const Name AURAS[] = { { "this", AURA_THIS }, { "equipped", AURA_EQUIPPED }, { "monsters", AURA_MONSTERS }, { 0, 0 } };
static const Name PILES[] = { { "hand", HOST_ZONE_HAND }, { "deck", HOST_ZONE_DECK }, { "graveyard", HOST_ZONE_GRAVEYARD }, { "banished", HOST_ZONE_BANISHED }, { 0, 0 } };
static const Name COUNT_ZONES[] = { { "hand", HOST_ZONE_HAND }, { "deck", HOST_ZONE_DECK }, { "graveyard", HOST_ZONE_GRAVEYARD }, { "banished", HOST_ZONE_BANISHED },
    { "monster", HOST_ZONE_MONSTER }, { "spelltrap", HOST_ZONE_SPELL_TRAP }, { "field", 256 }, { 0, 0 } };
/* the ways to Summon a card are read by the page, not here: any number will do */
static const Name MATERIAL_ZONES[] = { { "hand", 1 }, { "monster", 2 }, { "graveyard", 4 }, { 0, 0 } };
static const Name CONSUMES[] = { { "send_to_graveyard", 1 }, { "banish", 2 }, { "shuffle_into_deck", 3 }, { 0, 0 } };
static const Name WAY_WHENS[] = { { "no_own_monsters", 1 }, { "only_opponent_monsters", 2 }, { "toon_world", 3 }, { 0, 0 } };
static const Name PASSIVES[] = { { "cannot_attack", 1 << HOST_RULE_CANNOT_ATTACK }, { "cannot_change_position", 1 << HOST_RULE_CANNOT_CHANGE_POSITION },
    { "not_tributed_for_summon", 1 << HOST_RULE_NOT_TRIBUTED_FOR_SUMMON }, { "not_targeted", 1 << HOST_RULE_NOT_TARGETED },
    { "not_destroyed_by_effects", 1 << HOST_RULE_NOT_DESTROYED_BY_EFFECTS }, { "not_banished", 1 << HOST_RULE_NOT_BANISHED },
    { "unaffected_by_spells", 1 << HOST_RULE_UNAFFECTED_BY_SPELLS }, { "unaffected_by_traps", 1 << HOST_RULE_UNAFFECTED_BY_TRAPS },
    { "cannot_change_control", 1 << HOST_RULE_CANNOT_CHANGE_CONTROL }, { "not_tributed", 1 << HOST_RULE_NOT_TRIBUTED },
    { "not_destroyed_by_battle", 1 << HOST_RULE_NOT_DESTROYED_BY_BATTLE }, { "two_attacks", 1 << HOST_RULE_TWO_ATTACKS },
    { "direct_attack", 1 << HOST_RULE_DIRECT_ATTACK }, { "piercing", 1 << HOST_RULE_PIERCING }, { "no_battle_damage", 1 << HOST_RULE_NO_BATTLE_DAMAGE },
    { "not_destroyed_by_battle_once", 1 << HOST_RULE_NOT_DESTROYED_BY_BATTLE_ONCE }, { "not_destroyed_by_effects_once", 1 << HOST_RULE_NOT_DESTROYED_BY_EFFECTS_ONCE },
    { "not_destroyed_once", 1 << HOST_RULE_NOT_DESTROYED_ONCE }, { "counter_instead", 1 << HOST_RULE_COUNTER_INSTEAD },
    { "not_attacked", 1 << HOST_RULE_NOT_ATTACKED }, { "attacked_first", 1 << HOST_RULE_ATTACKED_FIRST },
    { "two_tributes", 1 << HOST_RULE_TWO_TRIBUTES }, { "attacks_all", 1 << HOST_RULE_ATTACKS_ALL },
    { "attacks_in_defense", 1 << HOST_RULE_ATTACKS_IN_DEFENSE }, { "must_attack", 1 << HOST_RULE_MUST_ATTACK },
    { "unaffected_by_monsters", 1 << HOST_RULE_UNAFFECTED_BY_MONSTERS }, { "unaffected_by_opponent", 1 << HOST_RULE_UNAFFECTED_BY_OPPONENT },
    { "banished_when_leaves", 1 << HOST_RULE_BANISHED_WHEN_LEAVES }, { "negates_destroyed", 1 << HOST_RULE_NEGATES_DESTROYED }, { 0, 0 } };
static const Name OPS[] = { { "gain_lp", HOST_VERB_GAIN_LP }, { "damage", HOST_VERB_DAMAGE }, { "draw", HOST_VERB_DRAW }, { "destroy", HOST_VERB_DESTROY },
    { "banish", HOST_VERB_BANISH }, { "send", HOST_VERB_SEND }, { "discard", HOST_VERB_SEND }, { "to_hand", HOST_VERB_TO_HAND }, { "to_deck", HOST_VERB_TO_DECK },
    { "special_summon", HOST_VERB_SUMMON }, { "atk", HOST_VERB_ATK }, { "def", HOST_VERB_DEF }, { "change_position", HOST_VERB_POSITION },
    { "negate", HOST_VERB_NEGATE }, { "destroy_monsters", HOST_VERB_ALL_MONSTERS }, { "destroy_spells", HOST_VERB_ALL_SPELLS }, { 0, 0 } };
static const struct { const char *name; int kind, cause; } EVENTS[] = { { "summon", EVENT_SUMMONED, 0 }, { "normal_summon", EVENT_SUMMONED, CAUSE_NORMAL },
    { "flip_summon", EVENT_SUMMONED, CAUSE_FLIP }, { "special_summon", EVENT_SUMMONED, CAUSE_SPECIAL }, { "flipped", EVENT_FLIPPED, 0 },
    { "destroyed", EVENT_DESTROYED, 0 }, { "discarded", EVENT_DISCARDED, 0 }, { "sent_to_graveyard", EVENT_SENT, 0 },
    { "attack_declared", EVENT_ATTACK, 0 }, { "phase_start", EVENT_PHASE, 0 } };
static const struct { const char *zone; int bits, only_own; } POOLS[] = { { "monster", HOST_ZONE_MONSTER, 0 }, { "spelltrap", HOST_ZONE_SPELL_TRAP, 0 },
    { "graveyard", HOST_ZONE_GRAVEYARD, 0 }, { "banished", HOST_ZONE_BANISHED, 1 }, { "hand", HOST_ZONE_HAND, 1 }, { "deck", HOST_ZONE_DECK, 1 } };

static void push_number(lua_State *L, const char *key, int value)
{
    lua_pushinteger(L, value);
    lua_setfield(L, -2, key);
}

static void push_names(lua_State *L, const char *key, const Name *list)
{
    lua_newtable(L);
    for (; list->name != NULL; list++)
        push_number(L, list->name, list->value);
    lua_setfield(L, -2, key);
}

static void push_constants(lua_State *L)
{
    size_t i;

    lua_newtable(L);
    push_names(L, "kind", KINDS); push_names(L, "race", RACES); push_names(L, "attribute", ATTRIBUTES); push_names(L, "face", FACES);
    push_names(L, "position", POSITIONS); push_names(L, "side", SIDES); push_names(L, "place", PLACES); push_names(L, "scope", SCOPES);
    push_names(L, "phase", PHASES); push_names(L, "turn", TURNS); push_names(L, "when", WHENS); push_names(L, "cause", CAUSES);
    push_names(L, "timing", TIMINGS); push_names(L, "summon", SUMMONS); push_names(L, "aura", AURAS); push_names(L, "pile", PILES);
    push_names(L, "count_zone", COUNT_ZONES); push_names(L, "material_zone", MATERIAL_ZONES); push_names(L, "consume", CONSUMES);
    push_names(L, "way_when", WAY_WHENS); push_names(L, "passive", PASSIVES); push_names(L, "op", OPS);
    push_number(L, "event_phase", EVENT_PHASE);
    push_number(L, "policy_all", 1);
    push_number(L, "policy_survivors", 2);
    push_number(L, "pool_window", POOL_WINDOW);
    lua_newtable(L);
    lua_newtable(L);
    for (i = 0; i < sizeof EVENTS / sizeof EVENTS[0]; i++) {
        lua_newtable(L);
        push_number(L, "kind", EVENTS[i].kind);
        push_number(L, "cause", EVENTS[i].cause);
        lua_setfield(L, -3, EVENTS[i].name);
        lua_pushstring(L, EVENTS[i].name);
        lua_setfield(L, -2, EVENTS[i].name);
    }
    lua_setfield(L, -3, "event_names");
    lua_setfield(L, -2, "event");
    lua_newtable(L);
    for (i = 0; i < sizeof POOLS / sizeof POOLS[0]; i++) {
        lua_newtable(L);
        push_number(L, "self", POOL(POOLS[i].bits, HOST_SIDE_SELF));
        if (!POOLS[i].only_own) {
            push_number(L, "opponent", POOL(POOLS[i].bits, HOST_SIDE_OPPONENT));
            push_number(L, "any", POOL(POOLS[i].bits, HOST_SIDE_BOTH));
        }
        lua_setfield(L, -2, POOLS[i].zone);
    }
    lua_setfield(L, -2, "pool");
}

/* ---- host functions of the prelude */
static Vm *vm_of(lua_State *L)
{
    Vm *vm;

    lua_getfield(L, LUA_REGISTRYINDEX, "tf1.vm");
    vm = lua_touserdata(L, -1);
    lua_pop(L, 1);
    return vm;
}

static const HostScriptCall *running(lua_State *L)
{
    Vm *vm = vm_of(L);

    if (vm->call == NULL)
        luaL_error(L, "there is no duel while a card is loaded");
    return vm->call;
}

/* The names a script uses come with it (game_cards.js): kind, number, text. 0: the page knew no such thing. */
static int known(const u8 *blob, int kind, const char *name)
{
    const u8 *at = blob + TEXT_AT + get32(blob + 4) + 1;
    unsigned int i, n = get16(blob + 2);

    for (i = 0; i < n; i++) {
        if (at[0] == kind && strcmp((const char *)at + 3, name) == 0)
            return (int)get16(at + 1);
        at += 3 + strlen((const char *)at + 3) + 1;
    }
    return 0;
}

static int h_archetype(lua_State *L)
{
    lua_pushinteger(L, known(vm_of(L)->blob, 1, luaL_checkstring(L, 1)));
    return 1;
}

static int h_definition(lua_State *L)
{
    lua_pushinteger(L, known(vm_of(L)->blob, 2, luaL_checkstring(L, 1)));
    return 1;
}

/* Several values of a filter: set(mask) and list({ numbers }) give what stands for them in a program, 0 when there is no room. */
static int h_set(lua_State *L)
{
    lua_pushinteger(L, host_set_add((unsigned int)luaL_checkinteger(L, 1)));
    return 1;
}

static int h_list(lua_State *L)
{
    unsigned short cards[HOST_LIST_CARDS];
    int i, n = 0;

    luaL_checktype(L, 1, LUA_TTABLE);
    for (i = 1; i <= HOST_LIST_CARDS && lua_rawgeti(L, 1, i) == LUA_TNUMBER; i++, lua_pop(L, 1))
        cards[n++] = (unsigned short)lua_tointeger(L, -1);
    lua_pushinteger(L, host_list_add(cards, n));
    return 1;
}

static int h_compile(lua_State *L)
{
    size_t length = 0;
    const char *text = luaL_checklstring(L, 1, &length);
    char chunk[NAME_BYTES + 2];

    unit_snprintf(chunk, sizeof chunk, "=%s", luaL_checkstring(L, 2));
    if (luaL_loadbufferx(L, text, length, chunk, "t") != LUA_OK)
        return lua_error(L);
    lua_pushvalue(L, 3);
    if (lua_setupvalue(L, -2, 1) == NULL)
        lua_pop(L, 1);
    return 1;
}

static const char *name_of(const Name *list, int value)
{
    for (; list->name != NULL; list++)
        if (list->value == value)
            return list->name;
    return "none";
}

static int h_card(lua_State *L)
{
    const HostScriptCall *call = running(L);
    const char *key = luaL_checkstring(L, 2);
    int now = strcmp(key, "atk") == 0 || strcmp(key, "def") == 0;
    HostPlace at;

    if (now && strcmp(vm_of(L)->mode, "aura") == 0)
        return luaL_error(L, "a continuous effect reads base_atk and base_def, not atk and def");
    if (!call->world->find((int)luaL_checkinteger(L, 1), &at, now))
        return luaL_error(L, "no such card");
    if (now) {
        if (!card_is_monster(at.id))
            lua_pushnil(L);
        else
            lua_pushinteger(L, key[0] == 'a' ? at.atk : at.def);
    } else if (strcmp(key, "base_atk") == 0) {
        lua_pushinteger(L, card_get_atk(at.id));
    } else if (strcmp(key, "base_def") == 0) {
        lua_pushinteger(L, card_get_def(at.id));
    } else if (strcmp(key, "level") == 0) {
        lua_pushinteger(L, card_get_level(at.id));
    } else if (strcmp(key, "race") == 0) {
        lua_pushstring(L, name_of(RACES, (int)card_get_type(at.id)));
    } else if (strcmp(key, "attribute") == 0) {
        lua_pushstring(L, name_of(ATTRIBUTES, card_get_kind(at.id)));
    } else if (strcmp(key, "is_monster") == 0) {
        lua_pushboolean(L, card_is_monster(at.id));
    } else if (strcmp(key, "controller") == 0) {
        lua_pushinteger(L, at.player);
    } else if (strcmp(key, "face_up") == 0) {
        lua_pushboolean(L, at.face_up);
    } else if (strcmp(key, "position") == 0) {
        lua_pushstring(L, at.zone > 4 ? "none" : at.defense ? "defense" : "attack");
    } else if (strcmp(key, "zone") == 0) {
        lua_pushstring(L, at.zone <= 4 ? "monster" : at.zone <= 9 ? "spelltrap" : at.zone == 10 ? "field" : at.zone == 0xB ? "hand" : at.zone == 0xD ? "deck" :
                          at.zone == 0xE ? "graveyard" : at.zone == 0xF ? "banished" : "none");
    } else {
        return luaL_error(L, "a card has no property %s", key);
    }
    return 1;
}

static int h_call(lua_State *L)
{
    const HostScriptCall *call = running(L);
    const char *key = luaL_checkstring(L, 1);

    lua_pushinteger(L, strcmp(key, "side") == 0 ? (int)call->p : strcmp(key, "card") == 0 ? call->card : strcmp(key, "event_card") == 0 ? call->event :
                       strcmp(key, "event_side") == 0 ? (int)call->event_side : strcmp(key, "turn") == 0 ? call->world->turn : call->world->turn_player);
    return 1;
}

static void push_ids(lua_State *L, const unsigned short *uids, int n)
{
    int i;

    lua_newtable(L);
    for (i = 0; i < n; i++) {
        lua_pushinteger(L, uids[i]);
        lua_rawseti(L, -2, i + 1);
    }
}

static int h_chosen(lua_State *L)
{
    const HostScriptCall *call = running(L);

    if (strcmp(luaL_checkstring(L, 1), "targets") == 0)
        push_ids(L, call->targets, call->n_targets);
    else
        push_ids(L, call->picks, call->n_picks);
    return 1;
}

static int h_hidden(lua_State *L)
{
    const HostScriptCall *call = running(L);
    lua_Integer side = luaL_checkinteger(L, 1), zone = luaL_checkinteger(L, 2);

    lua_pushboolean(L, zone == HOST_ZONE_DECK || (zone == HOST_ZONE_HAND && side != (lua_Integer)call->p));
    return 1;
}

static int h_zone(lua_State *L)
{
    const HostScriptCall *call = running(L);
    unsigned short uids[256];

    push_ids(L, uids, call->world->zone((unsigned int)luaL_checkinteger(L, 1) & 1, (int)luaL_checkinteger(L, 2), uids, 256));
    return 1;
}

static int h_life_points(lua_State *L)
{
    lua_pushinteger(L, running(L)->world->lp[luaL_checkinteger(L, 1) & 1]);
    return 1;
}

static unsigned int number(lua_State *L, int index, const char *key)
{
    lua_Integer value;

    lua_getfield(L, index, key);
    value = lua_tointeger(L, -1);
    lua_pop(L, 1);
    return (unsigned int)value;
}

/* A filter of the prelude as one of the programs. */
static void read_filter(lua_State *L, int index, u8 *f)
{
    unsigned int card = number(L, index, "definition");

    memset(f, 0, HOST_FILTER_BYTES);
    f[0] = (u8)number(L, index, "kind");
    f[1] = (u8)number(L, index, "attribute");
    f[2] = (u8)number(L, index, "race");
    f[4] = (u8)number(L, index, "level_min");
    f[5] = (u8)number(L, index, "level_max");
    f[6] = (u8)number(L, index, "archetypes");
    f[7] = (u8)(number(L, index, "face") | number(L, index, "position") | number(L, index, "other") << 4);
    put16(f + 8, number(L, index, "atk_min") > 100000 ? 10000 : (number(L, index, "atk_min") + 9) / 10);
    put16(f + 10, number(L, index, "has_atk_max") && number(L, index, "atk_max") < 100000 ? number(L, index, "atk_max") / 10 : 0xFFFF);
    put16(f + 14, 0xFFFF);
    put16(f + 16, card == NO_CARD ? 0xFFFF : card);
}

static int h_matches(lua_State *L)
{
    const HostScriptCall *call = running(L);
    u8 f[HOST_FILTER_BYTES];

    luaL_checktype(L, 2, LUA_TTABLE);
    read_filter(L, 2, f);
    lua_pushboolean(L, call->world->fits(call->p, call->card, (int)luaL_checkinteger(L, 1), f, lua_toboolean(L, 3)));
    return 1;
}

static int h_propose(lua_State *L)
{
    Vm *vm = vm_of(L);
    HostScriptOp *op;
    lua_Unsigned n, i;

    running(L);
    luaL_checktype(L, 4, LUA_TTABLE);
    n = lua_rawlen(L, 4);
    if (vm->ops == NULL || vm->n_ops >= HOST_SCRIPT_OPS || n > sizeof op->uid / sizeof op->uid[0]) {
        lua_pushboolean(L, 0);
        return 1;
    }
    op = &vm->ops[vm->n_ops++];
    op->verb = (u8)luaL_checkinteger(L, 1);
    op->side = (u8)luaL_checkinteger(L, 2);
    op->n = (int)luaL_checkinteger(L, 3);
    op->cards = (int)n;
    for (i = 0; i < n; i++) {
        lua_rawgeti(L, 4, (lua_Integer)i + 1);
        op->uid[i] = (unsigned short)lua_tointeger(L, -1);
        lua_pop(L, 1);
    }
    lua_pushboolean(L, 1);
    return 1;
}

static const luaL_Reg HOST[] = { { "archetype", h_archetype }, { "definition", h_definition }, { "set", h_set }, { "list", h_list }, { "compile", h_compile }, { "card", h_card }, { "call", h_call },
    { "chosen", h_chosen }, { "hidden", h_hidden }, { "zone", h_zone }, { "life_points", h_life_points }, { "matches", h_matches }, { "propose", h_propose },
    { NULL, NULL } };

/* ---- running */
static int entry(lua_State *L)
{
    Vm *vm = vm_of(L);

    lua_settop(L, 0);
    lua_getfield(L, LUA_REGISTRYINDEX, vm->mode == NULL ? "tf1.describe" : "tf1.invoke");
    lua_pushlstring(L, (const char *)vm->blob + TEXT_AT, get32(vm->blob + 4));
    lua_pushstring(L, (const char *)vm->blob + 8);
    if (vm->mode == NULL) {
        lua_call(L, 2, 1);
        return 1;
    }
    lua_pushstring(L, vm->mode);
    lua_call(L, 3, 2);
    lua_newtable(L);
    lua_insert(L, 1);
    lua_rawseti(L, 1, 2);
    lua_rawseti(L, 1, 1);
    return 1;
}

static int install(lua_State *L)
{
    Vm *vm = lua_touserdata(L, 1);
    luaL_Buffer text;
    size_t i;

    lua_pushlightuserdata(L, vm);
    lua_setfield(L, LUA_REGISTRYINDEX, "tf1.vm");
    luaL_buffinit(L, &text);
    for (i = 0; i < sizeof EFFECTS_PRELUDE / sizeof EFFECTS_PRELUDE[0]; i++)
        luaL_addstring(&text, EFFECTS_PRELUDE[i]);
    luaL_pushresult(&text);
    if (luaL_loadbufferx(L, lua_tostring(L, -1), lua_rawlen(L, -1), "=effects-prelude", "t") != LUA_OK)
        return lua_error(L);
    push_constants(L);
    luaL_newlib(L, HOST);
    lua_call(L, 2, 2);
    lua_setfield(L, LUA_REGISTRYINDEX, "tf1.invoke");
    lua_setfield(L, LUA_REGISTRYINDEX, "tf1.describe");
    lua_pushcfunction(L, entry);
    lua_setglobal(L, "__tf1_entry");
    return 0;
}

static int vm_open(Vm *vm)
{
    lua_State *L;

    vm->sandbox = luasb_open(MEMORY);
    if (vm->sandbox == NULL || malg_install(vm->sandbox) != MALG_OK)
        return 0;
    L = luasb_host_state(vm->sandbox);
    lua_pushcfunction(L, install);
    lua_pushlightuserdata(L, vm);
    if (lua_pcall(L, 1, 0, 0) != LUA_OK) {
        fprintf(stderr, "cards: scripts: %s\n", lua_tostring(L, -1));
        lua_pop(L, 1);
        return 0;
    }
    return 1;
}

static int run(Vm *vm, const u8 *blob, const char *mode, const HostScriptCall *call, LuaSbInspect inspect, void *context)
{
    static const char CHUNK[] = "return __tf1_entry()";
    static const u8 *said;         /* the script whose mistake was the last one in the console: once is enough */
    char error[SMALL];
    LuaSbStatus status;

    vm->blob = blob;
    vm->mode = mode;
    vm->call = call;
    status = luasb_run_with(vm->sandbox, CHUNK, sizeof CHUNK - 1, "=card", INSTRUCTIONS, inspect, context, NULL, error, sizeof error);
    vm->call = NULL;
    if (status != LUASB_OK && status != LUASB_BAD_RESULT && said != blob) {
        said = blob;
        fprintf(stderr, "cards: %s\n", status == LUASB_OUT_OF_MEMORY ? "a script uses too much memory" : error);
    }
    return status == LUASB_OK;
}

typedef struct Answer { int truth, number[2]; } Answer;

static int take_answer(lua_State *L, void *context)
{
    Answer *answer = context;
    int i;

    for (i = 0; i < 2; i++) {
        lua_rawgeti(L, -1, i + 1);
        answer->truth |= i == 0 && lua_type(L, -1) == LUA_TBOOLEAN && lua_toboolean(L, -1);
        answer->number[i] = (int)lua_tointeger(L, -1);
        lua_pop(L, 1);
    }
    return 0;
}

static const u8 *blob_of(const u8 *g)
{
    size_t at = (size_t)(g - programs[0][0]) / PROGRAM_BYTES;

    return at < HOST_CARDS_MAX * HOST_EFFECTS ? blobs[at / HOST_EFFECTS][at % HOST_EFFECTS] : NULL;
}

int host_script_condition(const unsigned char *g, const HostScriptCall *call)
{
    Answer answer = { 0, { 0, 0 } };

    return run(&effects, blob_of(g), "condition", call, take_answer, &answer) && answer.truth;
}

int host_script_resolve(const unsigned char *g, const HostScriptCall *call, HostScriptOp *ops)
{
    Answer answer = { 0, { 0, 0 } };
    int ok;

    effects.ops = ops;
    effects.n_ops = 0;
    ok = run(&effects, blob_of(g), "resolve", call, take_answer, &answer);
    effects.ops = NULL;
    return ok ? effects.n_ops : -1;
}

void host_script_aura(const unsigned char *g, const HostScriptCall *call, int *atk, int *def)
{
    Answer answer = { 0, { 0, 0 } };

    if (!run(&auras, blob_of(g), "aura", call, take_answer, &answer))
        answer.number[0] = answer.number[1] = 0;
    *atk = answer.number[0];
    *def = answer.number[1];
}

/* ---- from the description of an effect to a program */
typedef struct Loading { u8 *g; int more; int kind; const char *why; int both; } Loading;   /* more: a place is free for a second program */

static int has(lua_State *L, const char *key)
{
    int type = lua_getfield(L, 1, key);

    lua_pop(L, 1);
    return type != LUA_TNIL;
}

static u8 *add_step(u8 *g, int verb)
{
    u8 *s = g + HOST_PROGRAM_HEAD + g[2]++ * HOST_PROGRAM_STEP;

    s[0] = (u8)verb;
    put16(s + 16 + 10, 0xFFFF); put16(s + 16 + 14, 0xFFFF); put16(s + 36 + 10, 0xFFFF); put16(s + 36 + 14, 0xFFFF);
    return s;
}

static void read_choice(lua_State *L, const char *key, u8 *g)
{
    u8 *s = add_step(g, HOST_VERB_SCRIPT);
    int at;

    if (lua_getfield(L, 1, key) == LUA_TTABLE) {
        unsigned int pool = number(L, at = lua_gettop(L), "pool");

        lua_getfield(L, at, "filter");
        read_filter(L, lua_gettop(L), s + 16);
        s[61] = (u8)(number(L, lua_gettop(L), "summonable") != 0);
        lua_pop(L, 1);
        s[3] = (u8)number(L, at, "count");
        if (pool == POOL_WINDOW) {
            s[2] = HOST_PICK_CULPRIT;
        } else {
            s[1] = (u8)(pool >> 8);
            s[4] = (u8)pool;
        }
    }
    lua_pop(L, 1);
}

static const char *read_cost(lua_State *L, u8 *g)
{
    unsigned int lp = 0, part[3] = { 0, 0, 0 };
    static const u8 kinds[3] = { HOST_COST_DISCARD, HOST_COST_TRIBUTE, HOST_COST_TRIBUTE_SELF };
    int i;

    if (lua_getfield(L, 1, "cost") == LUA_TTABLE) {
        lp = number(L, lua_gettop(L), "lp");
        part[0] = number(L, lua_gettop(L), "discard");
        part[1] = number(L, lua_gettop(L), "tribute");
        part[2] = number(L, lua_gettop(L), "self_cost");
    }
    lua_pop(L, 1);
    for (i = 0; i < 3; i++) {
        if (part[i] == 0)
            continue;
        if (g[3] != 0)
            return "the game takes life points and one other cost, not more";
        g[3] = kinds[i];
        put16(g + 4, part[i]);
    }
    if (part[2] != 0 && g[0] != HOST_WHEN_MANUAL)
        return "Cost.this_card works in the game only for an effect by hand";
    if (g[3] == 0 && lp != 0) {
        g[3] = HOST_COST_LIFE;
        put16(g + 4, lp > 0xFFFF ? 0xFFFF : lp);
    } else {
        put16(g + 62, lp > 0xFFFF ? 0xFFFF : lp);
    }
    return NULL;
}

static const char *read_trigger(lua_State *L, Loading *card)
{
    u8 *g = card->g;
    unsigned int cause = number(L, 1, "cause_all"), scope = number(L, 1, "scope"), phase = number(L, 1, "phase"), turn = number(L, 1, "turn");
    unsigned int summons = cause & (CAUSE_NORMAL | CAUSE_FLIP | CAUSE_SPECIAL);

    switch (number(L, 1, "event")) {
    case EVENT_SUMMONED:
        if (cause != summons)
            return "the game does not tell the cause of a Summon: leave out `by`";
        card->both = scope == SCOPE_ANY;
        if (card->both && !card->more)
            return "observe = \"any\" needs the place of two effects, and there is none left";
        g[0] = scope == SCOPE_OTHER ? HOST_WHEN_WATCH_SUMMON : HOST_WHEN_SUMMON;
        g[14] = (u8)summons;
        g[60] = HOST_SIDE_BOTH;
        return NULL;
    case EVENT_PHASE:
        if (phase != 2 && phase != 6)
            return "the game has effects at the start of the Standby and the End Phase only";
        g[0] = phase == 2 ? HOST_WHEN_STANDBY : HOST_WHEN_END_PHASE;
        g[60] = turn == 0 ? HOST_SIDE_BOTH : turn == 1 ? HOST_SIDE_SELF : HOST_SIDE_OPPONENT;
        return NULL;
    }
    if (scope != SCOPE_SELF)
        return "in the game only a Summon can be observed on other cards";
    switch (number(L, 1, "event")) {
    case EVENT_FLIPPED: g[0] = HOST_WHEN_FLIPPED; break;
    case EVENT_DESTROYED: g[0] = cause == CAUSE_BATTLE ? HOST_WHEN_DESTROYED_BATTLE : cause == CAUSE_EFFECT ? HOST_WHEN_DESTROYED_EFFECT : HOST_WHEN_DESTROYED; break;
    case EVENT_DISCARDED: g[0] = HOST_WHEN_DISCARDED; break;
    case EVENT_SENT: g[0] = HOST_WHEN_TO_GRAVEYARD; break;
    default: g[0] = HOST_WHEN_ATTACKS; break;
    }
    return cause != 0 && number(L, 1, "event") != EVENT_DESTROYED ? "in the game `by` is for \"destroyed\" only" : NULL;
}

static const char *read_effect(lua_State *L, Loading *card)
{
    u8 *g = card->g;
    unsigned int timing = number(L, 1, "timing"), place = number(L, 1, "place"), when = number(L, 1, "when"), summon = number(L, 1, "summon");
    const char *why = NULL;

    if (timing == TIMING_TRIGGER) {
        why = read_trigger(L, card);
        g[1] = number(L, 1, "mandatory") ? 0 : 1;
    } else if (timing == TIMING_ACTIVATE) {
        g[0] = when != 0 ? (u8)when : HOST_WHEN_ACTIVATED;
        if (when != 0 && card->kind != HOST_CARD_TRAP)
            why = "in the game only a Trap can wait for something";
    } else {
        if (place == PLACE_HAND && card->kind >= HOST_CARD_SPELL)
            return "in the game only a monster has an effect in the hand";
        if (place == PLACE_GRAVEYARD && timing == TIMING_QUICK)
            return "in the game an effect in the Graveyard is for your own Main Phase";
        g[0] = HOST_WHEN_MANUAL;
        g[1] = (timing == TIMING_QUICK ? 2 : 0) | (place == PLACE_HAND ? HOST_PROGRAM_HAND : place == PLACE_GRAVEYARD ? HOST_PROGRAM_GRAVE : 0);
        g[15] = (u8)when;
        if (number(L, 1, "once") == 0)
            g[1] |= HOST_PROGRAM_NO_LIMIT;
    }
    if (why == NULL)
        why = read_cost(L, g);
    if (why != NULL)
        return why;
    if (has(L, "condition"))
        g[1] |= HOST_PROGRAM_CONDITION;
    if (summon != 0) {
        add_step(g, (int)summon);
        return NULL;
    }
    if (!has(L, "resolve"))
        return "nothing happens";
    read_choice(L, "target", g);
    read_choice(L, "pick", g);
    return NULL;
}

static const char *read_aura(lua_State *L, Loading *card)
{
    u8 *g = card->g;
    unsigned int scope = number(L, 1, "scope"), rules = number(L, 1, "passives");
    int scripted = has(L, "atk_fn") || has(L, "def_fn"), k;
    static const char *const keys[2] = { "atk", "def" };

    g[0] = scope == AURA_EQUIPPED ? HOST_WHEN_EQUIPPED : HOST_WHEN_ALWAYS;
    for (k = 0; k < 3; k++) {
        int n = k < 2 ? (int)number(L, 1, keys[k]) : 0;
        u8 *s;

        if (k < 2 ? n == 0 && !scripted : rules == 0)
            continue;
        s = add_step(g, k == 0 ? HOST_VERB_ATK : k == 1 ? HOST_VERB_DEF : HOST_VERB_RULE);
        s[2] = scope == AURA_THIS ? HOST_PICK_SELF : scope == AURA_EQUIPPED ? HOST_PICK_EQUIPPED : HOST_PICK_ALL;
        s[1] = (u8)number(L, 1, "who");
        s[4] = HOST_ZONE_MONSTER;
        put16(s + 8, (unsigned int)(n < -10000 ? -10000 : n > 10000 ? 10000 : n));
        s[61] = (u8)(k < 2 && scripted);
        put16(s + 12, k == 2 ? rules : 0);
        put16(s + 14, k == 2 ? rules >> 16 : 0);
        if (scope == AURA_MONSTERS) {
            lua_getfield(L, 1, "filter");
            read_filter(L, lua_gettop(L), s + 16);
            lua_pop(L, 1);
        }
    }
    return NULL;
}

/* A question of a script, in the game's letters. */
#define QUESTION 122
static void write_text(u8 *at, const char *text, unsigned short *out)
{
    int n = 0;

    if (*text == 0 || out == NULL)
        return;
    while (*text != 0 && n < QUESTION - 2) {
        unsigned int c = (u8)*text++;
        int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;

        c &= more != 0 ? 0x3Fu >> more : 0x7F;
        for (; more > 0 && ((u8)*text & 0xC0) == 0x80; more--)
            c = c << 6 | ((u8)*text++ & 0x3F);
        if (c > 0xFFFF) {
            out[n++] = (unsigned short)(0xD7C0 + (c >> 10));
            c = 0xDC00 | (c & 0x3FF);
        }
        out[n++] = (unsigned short)(c < 32 ? 32 : c);
    }
    out[n] = 0;
    put16(at, host_text_offset(out));
    put16(at + 2, host_text_offset(out) >> 16);
}

/* Effect.game: the prelude has made the program (duel/lua/effects/lua_game_effect.inc). */
static const char *read_game(lua_State *L, Loading *card)
{
    static unsigned short *texts[HOST_CARDS_MAX * HOST_EFFECTS];
    size_t at = (size_t)(card->g - programs[0][0]) / PROGRAM_BYTES, length = 0;
    const char *bytes;
    int i;

    lua_getfield(L, 1, "bytes");
    bytes = lua_tolstring(L, -1, &length);
    if (bytes == NULL || length > PROGRAM_BYTES)
        return "it has no actions";
    memcpy(card->g, bytes, length);
    if (!host_program_good(card->g, (int)length, card->kind >= HOST_CARD_SPELL))
        return "the game cannot do this: the moment, the action, its cards or the cost do not go together on this card";
    if (texts[at] == NULL)
        texts[at] = __libc_malloc((1 + HOST_PROGRAM_STEPS + HOST_CLAUSES) * QUESTION * sizeof *texts[at]);
    lua_getfield(L, 1, "texts");
    for (i = 0; i <= card->g[2] + card->g[91]; i++) {       /* that of the effect, of its actions, and of the ways to pay */
        lua_rawgeti(L, -1, i + 1);
        write_text(card->g + (i == 0 ? 56 : i <= card->g[2] ? HOST_PROGRAM_HEAD + (i - 1) * HOST_PROGRAM_STEP + 56 :
                              HOST_PROGRAM_HEAD + card->g[2] * HOST_PROGRAM_STEP + (card->g[90] + i - card->g[2] - 1) * HOST_CLAUSE + 12), lua_tostring(L, -1), texts[at] != NULL ? texts[at] + i * QUESTION : NULL);
        lua_pop(L, 1);
    }
    return NULL;
}

static int take_description(lua_State *L, void *context)
{
    Loading *card = context;
    const char *is;

    lua_getfield(L, 1, "is");
    is = lua_tostring(L, -1);
    if (strcmp(is, "effect") == 0)
        card->why = read_effect(L, card);
    else if (strcmp(is, "aura") == 0)
        card->why = read_aura(L, card);
    else if (strcmp(is, "game") == 0)
        card->why = read_game(L, card);
    else if (strcmp(is, "redirect") == 0)
        card->why = "Effect.replacement does not work in the game";
    else
        card->why = "this file is not an effect";
    return 0;
}

const unsigned char *host_script_program(int slot, int i)
{
    return blobs[slot][i] != NULL ? programs[slot][i] : NULL;
}

void host_script_forget(void)
{
    memset(blobs, 0, sizeof blobs);
}

const unsigned char *host_script_load(int slot, int i, const unsigned char *blob, int extra)
{
    Loading card = { programs[slot][i], extra >= 0, blob[1], NULL, 0 };

    if (opened == 0)
        opened = vm_open(&effects) && vm_open(&auras) ? 1 : -1;
    if (opened < 0)
        return NULL;
    memset(card.g, 0, PROGRAM_BYTES);
    put16(card.g + 16 + 10, 0xFFFF); put16(card.g + 16 + 14, 0xFFFF); put16(card.g + 36 + 10, 0xFFFF); put16(card.g + 36 + 14, 0xFFFF);
    if (!run(&effects, blob, NULL, NULL, take_description, &card))
        return NULL;
    if (card.why != NULL || card.g[2] == 0) {
        fprintf(stderr, "cards: %s: %s\n", (const char *)blob + 8, card.why != NULL ? card.why : "it does nothing");
        return NULL;
    }
    blobs[slot][i] = blob;
    if (card.both) {               /* the card itself and the others are two moments for the game */
        memcpy(programs[slot][extra], card.g, PROGRAM_BYTES);
        programs[slot][extra][0] = HOST_WHEN_WATCH_SUMMON;
        blobs[slot][extra] = blob;
    }
    return card.g;
}
