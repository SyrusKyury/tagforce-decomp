#include "lua_effects.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../core/rules/windows/duel_windows.h"
#include "../malicious/lua_malicious.h"
#include "../vm-native/duel_lua.h"
#include "lauxlib.h"
#include "lua.h"
#include "lua_effects_prelude.h"

#define ERROR_MAX 200u
#define KEY_STATE "tf1.effects.state"
#define KEY_DESCRIBE "tf1.effects.describe"
#define KEY_INVOKE "tf1.effects.invoke"
#define ENTRY_NAME "__tf1_entry"

/* The files behind one card: which file holds the functions of which effect. */
typedef struct CardScripts {
    LCardFile effect[CARD_EFFECTS_MAX];
    LCardFile aura[CARD_AURAS_MAX];
} CardScripts;

/* The call that is running in one sandbox. */
typedef struct Vm {
    LuaSandbox *sandbox;
    const LCardNames *names;
    const LCardFile *file;
    const char *mode; /* NULL while a file is described */
    const DuelSessionState *session;
    const EffectCall *call;
    EffectProposal *proposal;
} Vm;

struct LuaCards {
    LCardNames names;
    Vm effects; /* describe, condition, resolve */
    Vm auras;
    uint32_t card_count;
    CardScripts *scripts;
    char last_error[ERROR_MAX];
};

/* ---- the numbers of the C side ------------------------------------------------------------------ */

typedef struct Name {
    const char *name;
    lua_Integer value;
} Name;

static void push_names(lua_State *L, const char *key, const Name *list) {
    lua_newtable(L);
    for (; list->name != NULL; list++) {
        lua_pushinteger(L, list->value);
        lua_setfield(L, -2, list->name);
    }
    lua_setfield(L, -2, key);
}

static const Name KINDS[] = {{"monster", EFFECT_KIND_MONSTER}, {"spell", EFFECT_KIND_SPELL}, {"trap", EFFECT_KIND_TRAP}, {NULL, 0}};
static const Name RACES[] = {
    {"dragon", 1}, {"zombie", 2}, {"fiend", 3}, {"pyro", 4}, {"sea-serpent", 5}, {"rock", 6}, {"machine", 7}, {"fish", 8},
    {"dinosaur", 9}, {"insect", 10}, {"beast", 11}, {"beast-warrior", 12}, {"plant", 13}, {"aqua", 14}, {"warrior", 15},
    {"winged-beast", 16}, {"fairy", 17}, {"spellcaster", 18}, {"thunder", 19}, {"reptile", 20}, {"divine-beast", 21}, {NULL, 0}};
static const Name ATTRIBUTES[] = {{"light", 1}, {"dark", 2}, {"water", 3}, {"fire", 4}, {"earth", 5}, {"wind", 6}, {"divine", 7}, {NULL, 0}};
static const Name FACES[] = {{"up", 1}, {"down", 2}, {NULL, 0}};
static const Name POSITIONS[] = {{"attack", 1}, {"defense", 2}, {NULL, 0}};
static const Name SIDES[] = {{"self", EFFECT_SELF}, {"opponent", EFFECT_OPPONENT}, {"any", EFFECT_BOTH}, {NULL, 0}};
static const Name PLACES[] = {{"field", EFFECT_FROM_FIELD}, {"hand", EFFECT_FROM_HAND}, {"graveyard", EFFECT_FROM_GRAVEYARD}, {NULL, 0}};
static const Name SCOPES[] = {{"self", EFFECT_SCOPE_SELF}, {"other", EFFECT_SCOPE_OTHER}, {"any", EFFECT_SCOPE_ANY}, {NULL, 0}};
static const Name PHASES[] = {{"draw", PHASE_DRAW + 1}, {"standby", PHASE_STANDBY + 1}, {"main1", PHASE_MAIN1 + 1},
                              {"battle", PHASE_BATTLE + 1}, {"main2", PHASE_MAIN2 + 1}, {"end", PHASE_END + 1}, {NULL, 0}};
static const Name TURNS[] = {{"any", 0}, {"own", 1}, {"opponent", 2}, {NULL, 0}};
static const Name WHENS[] = {{"any", EFFECT_WHEN_ANY}, {"opponent_attacks", EFFECT_WHEN_OPPONENT_ATTACKS},
                             {"opponent_summons", EFFECT_WHEN_OPPONENT_SUMMONS},
                             {"opponent_activates", EFFECT_WHEN_OPPONENT_ACTIVATES}, {NULL, 0}};
static const Name CAUSES[] = {{"battle", CAUSE_BATTLE}, {"effect", CAUSE_EFFECT}, {"cost", CAUSE_COST}, {NULL, 0}};
static const Name TIMINGS[] = {{"ignition", EFFECT_IGNITION}, {"quick", EFFECT_QUICK}, {"trigger", EFFECT_TRIGGER},
                               {"activate", 0}, {NULL, 0}}; /* the card decides the timing of its activation */
static const Name SUMMONS[] = {{"fusion", EFFECT_OP_FUSION_SUMMON}, {"ritual", EFFECT_OP_RITUAL_SUMMON}, {NULL, 0}};
static const Name AURAS[] = {{"this", EFFECT_AURA_SELF}, {"equipped", EFFECT_AURA_EQUIPPED}, {"monsters", EFFECT_AURA_MONSTERS}, {NULL, 0}};
static const Name PILES[] = {{"hand", ZONE_HAND}, {"deck", ZONE_DECK}, {"graveyard", ZONE_GRAVEYARD}, {"banished", ZONE_BANISHED}, {NULL, 0}};
static const Name COUNT_ZONES[] = {{"hand", ZONE_HAND}, {"deck", ZONE_DECK}, {"graveyard", ZONE_GRAVEYARD}, {"banished", ZONE_BANISHED},
                                   {"monster", ZONE_MONSTER}, {"spelltrap", ZONE_SPELL_TRAP}, {"field", ZONE_FIELD}, {NULL, 0}};
static const Name MATERIAL_ZONES[] = {{"hand", MAT_LOC_HAND}, {"monster", MAT_LOC_MONSTER}, {"graveyard", MAT_LOC_GRAVEYARD}, {NULL, 0}};
static const Name CONSUMES[] = {{"send_to_graveyard", PROC_TO_GRAVEYARD}, {"banish", PROC_BANISH},
                                {"shuffle_into_deck", PROC_RETURN_TO_DECK}, {NULL, 0}};
static const Name WAY_WHENS[] = {{"no_own_monsters", CARD_WAY_NO_OWN_MONSTER},
                                 {"only_opponent_monsters", CARD_WAY_ONLY_THEIR_MONSTERS},
                                 {"toon_world", CARD_WAY_TOON_WORLD}, {NULL, 0}};
static const Name PASSIVES[] = {
    {"cannot_attack", EFFECT_PASSIVE_CANNOT_ATTACK}, {"cannot_change_position", EFFECT_PASSIVE_CANNOT_CHANGE_POSITION},
    {"not_targeted", EFFECT_PASSIVE_NOT_TARGETED}, {"not_destroyed_by_battle", EFFECT_PASSIVE_NO_BATTLE_DESTRUCTION},
    {"not_destroyed_by_effects", EFFECT_PASSIVE_NO_EFFECT_DESTRUCTION}, {"unaffected_by_spells", EFFECT_PASSIVE_UNAFFECTED_BY_SPELLS},
    {"unaffected_by_traps", EFFECT_PASSIVE_UNAFFECTED_BY_TRAPS}, {"direct_attack", EFFECT_PASSIVE_DIRECT_ATTACK},
    {"two_attacks", EFFECT_PASSIVE_TWO_ATTACKS}, {"piercing", EFFECT_PASSIVE_PIERCING},
    {"no_battle_damage", EFFECT_PASSIVE_NO_BATTLE_DAMAGE}, {"not_tributed_for_summon", EFFECT_PASSIVE_NOT_TRIBUTED_FOR_SUMMON},
    {"not_tributed", EFFECT_PASSIVE_NOT_TRIBUTED}, {"not_banished", EFFECT_PASSIVE_NOT_BANISHED},
    {"cannot_change_control", EFFECT_PASSIVE_CANNOT_CHANGE_CONTROL},
    {"not_destroyed_by_battle_once", EFFECT_PASSIVE_NO_BATTLE_DESTRUCTION_ONCE},
    {"not_destroyed_by_effects_once", EFFECT_PASSIVE_NO_EFFECT_DESTRUCTION_ONCE},
    {"not_destroyed_once", EFFECT_PASSIVE_NO_DESTRUCTION_ONCE}, {"counter_instead", EFFECT_PASSIVE_COUNTER_INSTEAD},
    {"not_attacked", EFFECT_PASSIVE_NOT_ATTACKED}, {"attacked_first", EFFECT_PASSIVE_ATTACKED_FIRST},
    {"two_tributes", EFFECT_PASSIVE_TWO_TRIBUTES}, {"attacks_all", EFFECT_PASSIVE_ATTACKS_ALL},
    {"attacks_in_defense", EFFECT_PASSIVE_ATTACKS_IN_DEFENSE}, {"must_attack", EFFECT_PASSIVE_MUST_ATTACK},
    {"unaffected_by_monsters", EFFECT_PASSIVE_UNAFFECTED_BY_MONSTERS}, {"unaffected_by_opponent", EFFECT_PASSIVE_UNAFFECTED_BY_OPPONENT},
    {"banished_when_leaves", EFFECT_PASSIVE_BANISHED_WHEN_LEAVES}, {"negates_destroyed", EFFECT_PASSIVE_NEGATES_DESTROYED},
    {"summon_unanswered", EFFECT_PASSIVE_SUMMON_UNANSWERED},
    {NULL, 0}};
static const Name OPS[] = {
    {"gain_lp", EFFECT_OP_GAIN_LP}, {"damage", EFFECT_OP_DAMAGE}, {"draw", EFFECT_OP_DRAW}, {"destroy", EFFECT_OP_DESTROY},
    {"banish", EFFECT_OP_BANISH}, {"send", EFFECT_OP_SEND}, {"discard", EFFECT_OP_DISCARD}, {"to_hand", EFFECT_OP_RETURN_TO_HAND},
    {"to_deck", EFFECT_OP_RETURN_TO_DECK}, {"special_summon", EFFECT_OP_SPECIAL_SUMMON}, {"atk", EFFECT_OP_CHANGE_ATK},
    {"def", EFFECT_OP_CHANGE_DEF}, {"change_position", EFFECT_OP_CHANGE_POSITION}, {"negate", EFFECT_OP_NEGATE},
    {"destroy_monsters", EFFECT_OP_DESTROY_MONSTERS}, {"destroy_spells", EFFECT_OP_DESTROY_SPELLS}, {NULL, 0}};

/* An event name of the scripts: the kind the board raises and the cause that tells it apart. */
static const struct {
    const char *name;
    EventKind kind;
    uint32_t cause;
} EVENTS[] = {{"summon", EV_SUMMONED, 0u},
              {"normal_summon", EV_SUMMONED, CAUSE_NORMAL_SUMMON},
              {"flip_summon", EV_SUMMONED, CAUSE_FLIP_SUMMON},
              {"special_summon", EV_SUMMONED, CAUSE_SPECIAL_SUMMON},
              {"flipped", EV_FLIPPED, 0u},
              {"destroyed", EV_DESTROYED, 0u},
              {"discarded", EV_DISCARDED, 0u},
              {"sent_to_graveyard", EV_SENT_TO_GRAVEYARD, 0u},
              {"attack_declared", EV_ATTACK_DECLARED, 0u},
              {"phase_start", EV_PHASE_STARTED, 0u}};

/* The pool of every zone a selection can name, by controller. 0 = not possible. */
static const struct {
    const char *zone;
    EffectPool self;
    EffectPool opponent;
    EffectPool any;
} POOLS[] = {{"monster", EFFECT_POOL_OWN_MONSTER, EFFECT_POOL_OPPONENT_MONSTER, EFFECT_POOL_ANY_MONSTER},
             {"spelltrap", EFFECT_POOL_OWN_SPELL_TRAP, EFFECT_POOL_OPPONENT_SPELL_TRAP, EFFECT_POOL_ANY_SPELL_TRAP},
             {"graveyard", EFFECT_POOL_OWN_GRAVE, EFFECT_POOL_OPPONENT_GRAVE, EFFECT_POOL_ANY_GRAVE},
             {"banished", EFFECT_POOL_OWN_BANISHED, EFFECT_POOL_NONE, EFFECT_POOL_NONE},
             {"hand", EFFECT_POOL_OWN_HAND, EFFECT_POOL_NONE, EFFECT_POOL_NONE},
             {"deck", EFFECT_POOL_OWN_DECK, EFFECT_POOL_NONE, EFFECT_POOL_NONE}};

static void push_number(lua_State *L, const char *key, lua_Integer value) {
    lua_pushinteger(L, value);
    lua_setfield(L, -2, key);
}

static void push_events(lua_State *L) {
    lua_newtable(L); /* name -> {kind, cause} */
    lua_newtable(L); /* name -> name */
    for (size_t i = 0u; i < sizeof EVENTS / sizeof EVENTS[0]; i++) {
        lua_newtable(L);
        push_number(L, "kind", EVENTS[i].kind);
        push_number(L, "cause", EVENTS[i].cause);
        lua_setfield(L, -3, EVENTS[i].name);
        lua_pushstring(L, EVENTS[i].name);
        lua_setfield(L, -2, EVENTS[i].name);
    }
    lua_setfield(L, -3, "event_names");
    lua_setfield(L, -2, "event");
}

static void push_pools(lua_State *L) {
    lua_newtable(L);
    for (size_t i = 0u; i < sizeof POOLS / sizeof POOLS[0]; i++) {
        lua_newtable(L);
        push_number(L, "self", POOLS[i].self);
        if (POOLS[i].opponent != EFFECT_POOL_NONE) {
            push_number(L, "opponent", POOLS[i].opponent);
            push_number(L, "any", POOLS[i].any);
        }
        lua_setfield(L, -2, POOLS[i].zone);
    }
    lua_setfield(L, -2, "pool");
}

static void push_constants(lua_State *L) {
    lua_newtable(L);
    push_names(L, "kind", KINDS);
    push_names(L, "race", RACES);
    push_names(L, "attribute", ATTRIBUTES);
    push_names(L, "face", FACES);
    push_names(L, "position", POSITIONS);
    push_names(L, "side", SIDES);
    push_names(L, "place", PLACES);
    push_names(L, "scope", SCOPES);
    push_names(L, "phase", PHASES);
    push_names(L, "turn", TURNS);
    push_names(L, "when", WHENS);
    push_names(L, "cause", CAUSES);
    push_names(L, "timing", TIMINGS);
    push_names(L, "summon", SUMMONS);
    push_names(L, "aura", AURAS);
    push_names(L, "pile", PILES);
    push_names(L, "count_zone", COUNT_ZONES);
    push_names(L, "material_zone", MATERIAL_ZONES);
    push_names(L, "consume", CONSUMES);
    push_names(L, "way_when", WAY_WHENS);
    push_names(L, "passive", PASSIVES);
    push_names(L, "op", OPS);
    push_number(L, "event_phase", EV_PHASE_STARTED);
    push_number(L, "policy_all", TARGET_POLICY_ALL);
    push_number(L, "policy_survivors", TARGET_POLICY_SURVIVORS);
    push_number(L, "pool_window", EFFECT_POOL_WINDOW_MONSTER);
    push_events(L);
    push_pools(L);
}

/* ---- host functions of the prelude ------------------------------------------------------------------ */

static Vm *vm_of(lua_State *L) {
    lua_getfield(L, LUA_REGISTRYINDEX, KEY_STATE);
    Vm *vm = (Vm *)lua_touserdata(L, -1);
    lua_pop(L, 1);
    if (vm == NULL) {
        luaL_error(L, "no call is running");
    }
    return vm;
}

/* The running call; an error when a file asks for the duel while it is being described. */
static Vm *running(lua_State *L) {
    Vm *vm = vm_of(L);
    if (vm->session == NULL || vm->call == NULL) {
        luaL_error(L, "there is no duel while a card is loaded");
    }
    return vm;
}

static int h_archetype(lua_State *L) {
    const Vm *vm = vm_of(L);
    lua_pushinteger(L, vm->names->archetype(vm->names->user, luaL_checkstring(L, 1)));
    return 1;
}

static int h_definition(lua_State *L) {
    const Vm *vm = vm_of(L);
    lua_pushinteger(L, vm->names->definition(vm->names->user, luaL_checkstring(L, 1)));
    return 1;
}

static int h_compile(lua_State *L) {
    size_t length = 0u;
    const char *text = luaL_checklstring(L, 1, &length);
    const char *name = luaL_checkstring(L, 2);
    char chunk[LCARD_NAME_MAX + 2u];
    snprintf(chunk, sizeof chunk, "=%s", name);
    if (luaL_loadbufferx(L, text, length, chunk, "t") != LUA_OK) {
        return lua_error(L);
    }
    lua_pushvalue(L, 3);
    if (lua_setupvalue(L, -2, 1) == NULL) { /* a file that names nothing has no environment */
        lua_pop(L, 1);
    }
    return 1;
}

static const char *name_of(const Name *list, lua_Integer value) {
    for (; list->name != NULL; list++) {
        if (list->value == value) {
            return list->name;
        }
    }
    return "none";
}

static InstanceId check_instance(lua_State *L, const Vm *vm, int arg) {
    lua_Integer id = luaL_checkinteger(L, arg);
    luaL_argcheck(L, id >= 1 && id <= (lua_Integer)vm->session->board.ids.count, arg, "no such card");
    return (InstanceId){(uint32_t)id};
}

static int push_stat(lua_State *L, const Vm *vm, InstanceId card, int def) {
    int32_t atk = 0;
    int32_t defense = 0;
    if (vm->mode != NULL && strcmp(vm->mode, "aura") == 0) {
        return luaL_error(L, "a continuous effect reads base_atk and base_def, not atk and def");
    }
    if (!board_stats(vm->session, card, &atk, &defense)) {
        lua_pushnil(L); /* not a monster */
        return 1;
    }
    lua_pushinteger(L, def ? defense : atk);
    return 1;
}

static int push_place(lua_State *L, const DuelBoard *board, InstanceId card, const char *key) {
    ZoneId at = {0u, 0u};
    if (zones_locate(&board->zones, card, &at) != ZONES_OK) {
        lua_pushnil(L);
    } else if (strcmp(key, "zone") == 0) {
        lua_pushstring(L, name_of(COUNT_ZONES, at.kind));
    } else if (strcmp(key, "controller") == 0) {
        lua_pushinteger(L, at.player % BOARD_SIDES);
    } else if (strcmp(key, "face_up") == 0) {
        lua_pushboolean(L, !board->face_down[card.value - 1u]);
    } else {
        lua_pushstring(L, at.kind != (uint8_t)ZONE_MONSTER                ? "none"
                          : board->in_defense[card.value - 1u] ? "defense"
                                                               : "attack");
    }
    return 1;
}

/* card(instance, key): a property of a card the script was given. */
static int h_card(lua_State *L) {
    const Vm *vm = running(L);
    InstanceId card = check_instance(L, vm, 1);
    if (lua_type(L, 2) != LUA_TSTRING) {
        return luaL_error(L, "a card has named properties only");
    }
    const char *key = lua_tostring(L, 2);
    CardFacts facts;
    DefinitionId definition = {0u};
    if (ids_definition_of(&vm->session->board.ids, card, &definition) != IDS_OK ||
        vm->session->catalog.facts(vm->session->catalog.data, definition, &facts) != 0) {
        return luaL_error(L, "the card has no facts");
    }
    if (strcmp(key, "zone") == 0 || strcmp(key, "controller") == 0 || strcmp(key, "face_up") == 0 || strcmp(key, "position") == 0) {
        return push_place(L, &vm->session->board, card, key);
    }
    if (strcmp(key, "atk") == 0 || strcmp(key, "def") == 0) {
        return push_stat(L, vm, card, key[0] == 'd');
    }
    if (strcmp(key, "base_atk") == 0) {
        lua_pushinteger(L, facts.atk);
    } else if (strcmp(key, "base_def") == 0) {
        lua_pushinteger(L, facts.def);
    } else if (strcmp(key, "level") == 0) {
        lua_pushinteger(L, facts.level);
    } else if (strcmp(key, "race") == 0) {
        lua_pushstring(L, name_of(RACES, facts.race));
    } else if (strcmp(key, "attribute") == 0) {
        lua_pushstring(L, name_of(ATTRIBUTES, facts.attribute));
    } else if (strcmp(key, "is_monster") == 0) {
        lua_pushboolean(L, facts.is_monster);
    } else {
        return luaL_error(L, "a card has no property %s", key);
    }
    return 1;
}

static int h_call(lua_State *L) {
    const Vm *vm = running(L);
    const char *key = luaL_checkstring(L, 1);
    lua_Integer value = 0;
    if (strcmp(key, "side") == 0) {
        value = vm->call->side;
    } else if (strcmp(key, "card") == 0) {
        value = vm->call->card.value;
    } else if (strcmp(key, "event_card") == 0) {
        value = vm->call->event_card.value;
    } else if (strcmp(key, "event_side") == 0) {
        value = vm->call->event_side;
    } else if (strcmp(key, "turn") == 0) {
        value = vm->session->board.turn.turn;
    } else {
        value = vm->session->board.turn.player;
    }
    lua_pushinteger(L, value);
    return 1;
}

static int h_chosen(lua_State *L) {
    const Vm *vm = running(L);
    int targets = strcmp(luaL_checkstring(L, 1), "targets") == 0;
    uint32_t n = targets ? vm->call->target_count : vm->call->pick_count;
    const InstanceId *list = targets ? vm->call->target : vm->call->pick;
    lua_newtable(L);
    for (uint32_t i = 0u; i < n && i < EFFECT_MAX_TARGETS; i++) {
        lua_pushinteger(L, list[i].value);
        lua_rawseti(L, -2, (lua_Integer)i + 1);
    }
    return 1;
}

/* The zones of a side as the rules see them: in a Tag duel the hand and the deck of the partner who plays. */
static ZoneId zone_arg(lua_State *L, const DuelBoard *board) {
    lua_Integer side = luaL_checkinteger(L, 1);
    lua_Integer kind = luaL_checkinteger(L, 2);
    luaL_argcheck(L, side == 0 || side == 1, 1, "no such side");
    luaL_argcheck(L, kind >= 0 && kind < (lua_Integer)ZONE_KIND_COUNT, 2, "no such zone");
    return board_zone(board, board_active_seat(board, (uint8_t)side), (ZoneKind)kind);
}

static int h_hidden(lua_State *L) {
    const Vm *vm = running(L);
    ZoneId zone = zone_arg(L, &vm->session->board);
    lua_pushboolean(L, zone.kind == (uint8_t)ZONE_DECK ||
                           (zone.kind == (uint8_t)ZONE_HAND && zone.player % BOARD_SIDES != vm->call->side));
    return 1;
}

static int h_zone(lua_State *L) {
    const Vm *vm = running(L);
    ZoneId zone = zone_arg(L, &vm->session->board);
    lua_Integer n = 0;
    lua_newtable(L);
    for (uint32_t i = 0u; i < zones_capacity((ZoneKind)zone.kind); i++) {
        InstanceId card = {0u};
        if (zones_at(&vm->session->board.zones, zone, i, &card) == ZONES_OK) {
            lua_pushinteger(L, card.value);
            lua_rawseti(L, -2, ++n);
        }
    }
    return 1;
}

static int h_life_points(lua_State *L) {
    const Vm *vm = running(L);
    lua_Integer side = luaL_checkinteger(L, 1);
    luaL_argcheck(L, side == 0 || side == 1, 1, "no such side");
    lua_pushinteger(L, vm->session->board.lp[side]);
    return 1;
}

/* An integer field of the table at `index`, already checked by the prelude. */
static uint32_t field(lua_State *L, int index, const char *key) {
    lua_getfield(L, index, key);
    lua_Integer value = lua_tointeger(L, -1);
    lua_pop(L, 1);
    return value < 0 ? 0u : (uint32_t)value;
}

static int32_t signed_field(lua_State *L, int index, const char *key) {
    lua_getfield(L, index, key);
    lua_Integer value = lua_tointeger(L, -1);
    lua_pop(L, 1);
    return (int32_t)value;
}

static void read_filter(lua_State *L, int index, EffectFilter *f) {
    memset(f, 0, sizeof *f);
    f->kind = (uint8_t)field(L, index, "kind");
    f->race = (uint8_t)field(L, index, "race");
    f->attribute = (uint8_t)field(L, index, "attribute");
    f->level_min = (uint8_t)field(L, index, "level_min");
    f->level_max = (uint8_t)field(L, index, "level_max");
    f->face = (uint8_t)field(L, index, "face");
    f->position = (uint8_t)field(L, index, "position");
    f->other = (uint8_t)field(L, index, "other");
    f->summonable = (uint8_t)field(L, index, "summonable");
    f->has_atk_max = (uint8_t)field(L, index, "has_atk_max");
    f->atk_min = field(L, index, "atk_min");
    f->atk_max = field(L, index, "atk_max");
    f->archetypes = field(L, index, "archetypes");
    f->definition = field(L, index, "definition");
}

static int h_matches(lua_State *L) {
    const Vm *vm = running(L);
    InstanceId card = check_instance(L, vm, 1);
    EffectFilter f;
    luaL_checktype(L, 2, LUA_TTABLE);
    read_filter(L, 2, &f);
    lua_pushboolean(L, board_passes_filter(vm->session, vm->call->card, &f, card, lua_toboolean(L, 3)));
    return 1;
}

/* propose(kind, who, amount, ids): false when there is no room. */
static int h_propose(lua_State *L) {
    Vm *vm = running(L);
    EffectProposal *out = vm->proposal;
    luaL_checktype(L, 4, LUA_TTABLE);
    lua_Unsigned n = lua_rawlen(L, 4);
    if (out == NULL || out->count >= EFFECT_MAX_PROPOSED || n > sizeof out->op[0].card / sizeof out->op[0].card[0]) {
        lua_pushboolean(L, 0);
        return 1;
    }
    ProposedOp *p = &out->op[out->count++];
    memset(p, 0, sizeof *p);
    p->op.kind = (uint8_t)luaL_checkinteger(L, 1);
    p->op.who = (uint8_t)luaL_checkinteger(L, 2);
    p->op.amount = (int32_t)luaL_checkinteger(L, 3);
    for (lua_Unsigned i = 0u; i < n; i++) {
        lua_rawgeti(L, 4, (lua_Integer)i + 1);
        p->card[p->card_count++].value = (uint32_t)lua_tointeger(L, -1);
        lua_pop(L, 1);
    }
    lua_pushboolean(L, 1);
    return 1;
}

static const luaL_Reg HOST[] = {{"archetype", h_archetype}, {"definition", h_definition}, {"compile", h_compile},
                                {"card", h_card}, {"call", h_call}, {"chosen", h_chosen}, {"hidden", h_hidden},
                                {"zone", h_zone}, {"life_points", h_life_points}, {"matches", h_matches},
                                {"propose", h_propose}, {NULL, NULL}};

/* ---- running a file ------------------------------------------------------------------------------------ */

/* The one global of the sandbox: runs `describe` or `invoke` for the file of the running call. Scripts cannot see it. */
static int entry(lua_State *L) {
    const Vm *vm = vm_of(L);
    lua_settop(L, 0);
    lua_getfield(L, LUA_REGISTRYINDEX, vm->mode == NULL ? KEY_DESCRIBE : KEY_INVOKE);
    lua_pushlstring(L, vm->file->text, vm->file->length);
    lua_pushstring(L, vm->file->name);
    if (vm->mode == NULL) {
        lua_call(L, 2, 1);
        return 1;
    }
    lua_pushstring(L, vm->mode);
    lua_call(L, 3, 2);
    lua_newtable(L); /* the two results of an aura, the one of a condition */
    lua_insert(L, 1);
    lua_rawseti(L, 1, 2);
    lua_rawseti(L, 1, 1);
    return 1;
}

static int install(lua_State *L) {
    luaL_Buffer text;
    Vm *vm = (Vm *)lua_touserdata(L, 1);
    lua_pushlightuserdata(L, vm);
    lua_setfield(L, LUA_REGISTRYINDEX, KEY_STATE);
    luaL_buffinit(L, &text);
    for (size_t i = 0u; i < sizeof EFFECTS_PRELUDE / sizeof EFFECTS_PRELUDE[0]; i++) {
        luaL_addstring(&text, EFFECTS_PRELUDE[i]);
    }
    luaL_pushresult(&text);
    size_t length = 0u;
    const char *source = lua_tolstring(L, -1, &length);
    if (luaL_loadbufferx(L, source, length, "=effects-prelude", "t") != LUA_OK) {
        return lua_error(L);
    }
    push_constants(L);
    luaL_newlib(L, HOST);
    lua_call(L, 2, 2);
    lua_setfield(L, LUA_REGISTRYINDEX, KEY_INVOKE);
    lua_setfield(L, LUA_REGISTRYINDEX, KEY_DESCRIBE);
    lua_pushcfunction(L, entry);
    lua_setglobal(L, ENTRY_NAME);
    return 0;
}

static int vm_open(Vm *vm, const LCardNames *names) {
    vm->names = names;
    vm->sandbox = luasb_open(LCARD_MEMORY);
    if (vm->sandbox == NULL || malg_install(vm->sandbox) != MALG_OK) {
        return 0;
    }
    lua_State *L = luasb_host_state(vm->sandbox);
    lua_pushcfunction(L, install);
    lua_pushlightuserdata(L, vm);
    if (lua_pcall(L, 1, 0, 0) != LUA_OK) {
        lua_pop(L, 1);
        return 0;
    }
    return 1;
}

static LuaSbStatus run(Vm *vm, LuaSbInspect inspect, void *context, char *error, size_t error_size) {
    static const char CHUNK[] = "return " ENTRY_NAME "()";
    LuaSbStatus status = luasb_run_with(vm->sandbox, CHUNK, sizeof CHUNK - 1u, "=card", LCARD_INSTRUCTIONS, inspect, context,
                                        NULL, error, error_size);
    if (status == LUASB_OUT_OF_MEMORY && error_size > 0u) {
        snprintf(error, error_size, "%s: the script uses too much memory", vm->file->name);
    }
    vm->session = NULL;
    vm->call = NULL;
    vm->proposal = NULL;
    return status;
}

LCardStatus lcard_open(uint32_t card_count, const LCardNames *names, LuaCards **out) {
    if (out != NULL) {
        *out = NULL;
    }
    if (card_count == 0u || names == NULL || names->definition == NULL || names->archetype == NULL || out == NULL) {
        return LCARD_INVALID_ARGUMENT;
    }
    LuaCards *cards = (LuaCards *)calloc(1u, sizeof *cards);
    if (cards == NULL) {
        return LCARD_NO_MEMORY;
    }
    cards->names = *names;
    cards->card_count = card_count;
    cards->scripts = (CardScripts *)calloc(card_count, sizeof *cards->scripts);
    if (cards->scripts == NULL || !vm_open(&cards->effects, &cards->names) || !vm_open(&cards->auras, &cards->names)) {
        lcard_close(cards);
        return LCARD_NO_MEMORY;
    }
    *out = cards;
    return LCARD_OK;
}

void lcard_close(LuaCards *cards) {
    if (cards == NULL) {
        return;
    }
    luasb_close(cards->effects.sandbox);
    luasb_close(cards->auras.sandbox);
    free(cards->scripts);
    free(cards);
}

/* ---- from a described file to the facts ------------------------------------------------------------------ */

/* The card that is being loaded. `problem` is set when a file is fine by itself but not for this card. */
typedef struct Loading {
    CardFacts facts;
    CardScripts scripts;
    LCardKind kind;
    LCardSubtype subtype;
    const LCardFile *file;
    int activation; /* a file described how the Spell or Trap card is activated */
    int game;       /* a file is an effect only the game runs */
    char problem[ERROR_MAX];
} Loading;

static int refuse(Loading *card, const char *why) {
    snprintf(card->problem, sizeof card->problem, "%s: %s", card->file->name, why);
    return 1;
}

static EffectTiming activation_timing(LCardKind kind, LCardSubtype subtype) {
    if (kind == LCARD_TRAP) {
        return subtype == LCARD_COUNTER ? EFFECT_COUNTER_TRAP : EFFECT_TRAP;
    }
    return subtype == LCARD_QUICK_PLAY ? EFFECT_QUICK_SPELL : EFFECT_NORMAL_SPELL;
}

static EffectPlacement placement_of(LCardSubtype subtype) {
    switch (subtype) {
    case LCARD_CONTINUOUS:
        return EFFECT_IS_CONTINUOUS;
    case LCARD_EQUIP:
        return EFFECT_IS_EQUIP;
    case LCARD_FIELD:
        return EFFECT_IS_FIELD;
    default:
        return EFFECT_IS_SPENT;
    }
}

static int has(lua_State *L, int index, const char *key) {
    int type = lua_getfield(L, index, key);
    lua_pop(L, 1);
    return type != LUA_TNIL;
}

static void read_choice(lua_State *L, int index, const char *key, EffectChoice *out, uint8_t *policy) {
    if (lua_getfield(L, index, key) == LUA_TTABLE) {
        int at = lua_gettop(L);
        out->pool = (uint8_t)field(L, at, "pool");
        out->count = (uint8_t)field(L, at, "count");
        if (policy != NULL) {
            *policy = (uint8_t)field(L, at, "policy");
        }
        lua_getfield(L, at, "filter");
        read_filter(L, lua_gettop(L), &out->filter);
        lua_pop(L, 1);
    }
    lua_pop(L, 1);
}

static void read_cost(lua_State *L, int index, EffectPlan *plan) {
    if (lua_getfield(L, index, "cost") == LUA_TTABLE) {
        int at = lua_gettop(L);
        plan->lp_cost = field(L, at, "lp");
        plan->discard_cost = (uint8_t)field(L, at, "discard");
        plan->tribute_cost = (uint8_t)field(L, at, "tribute");
        plan->self_cost = (uint8_t)field(L, at, "self_cost");
    }
    lua_pop(L, 1);
}

static void read_plan(lua_State *L, int index, EffectPlan *plan) {
    memset(plan, 0, sizeof *plan);
    plan->timing = (uint8_t)field(L, index, "timing");
    plan->when = (uint8_t)field(L, index, "when");
    plan->place = (uint8_t)field(L, index, "place");
    plan->once_per_turn = (uint8_t)field(L, index, "once");
    plan->on.event = (uint8_t)field(L, index, "event");
    plan->on.scope = (uint8_t)field(L, index, "scope");
    plan->on.mandatory = (uint8_t)field(L, index, "mandatory");
    plan->on.phase = (uint8_t)field(L, index, "phase");
    plan->on.turn = (uint8_t)field(L, index, "turn");
    plan->on.cause_all = field(L, index, "cause_all");
    if (has(L, index, "condition")) {
        plan->scripted |= EFFECT_SCRIPTED_CONDITION;
    }
    if (has(L, index, "resolve")) {
        plan->scripted |= EFFECT_SCRIPTED_RESOLVE;
    }
    read_cost(L, index, plan);
    read_choice(L, index, "target", &plan->target, &plan->target_policy);
    read_choice(L, index, "pick", &plan->pick, NULL);
    uint32_t summon = field(L, index, "summon");
    if (summon != 0u) {
        plan->pick.pool = summon == EFFECT_OP_FUSION_SUMMON ? EFFECT_POOL_FUSION : EFFECT_POOL_RITUAL;
        plan->pick.count = 1u;
        plan->op_count = 1u;
        plan->op[0] = (EffectOp){(uint8_t)summon, 0u, EFFECT_ON_PICKS, 0};
    }
}

/* The activation of a Spell or Trap card is always its first effect. */
static int take_effect(Loading *card, const EffectPlan *read) {
    CardFacts *facts = &card->facts;
    EffectPlan plan = *read;
    if (facts->effect_count >= CARD_EFFECTS_MAX) {
        return refuse(card, "a card has at most 4 effects");
    }
    uint32_t at = facts->effect_count;
    if (plan.timing == 0u) {
        if (card->kind == LCARD_MONSTER || card->activation) {
            return refuse(card, card->activation ? "a card is activated in one way only"
                                                 : "Effect.activate is for Spell and Trap cards");
        }
        plan.timing = (uint8_t)activation_timing(card->kind, card->subtype);
        plan.placement = (uint8_t)placement_of(card->subtype);
        card->activation = 1;
        memmove(&facts->effect[1], &facts->effect[0], at * sizeof facts->effect[0]);
        memmove(&card->scripts.effect[1], &card->scripts.effect[0], at * sizeof card->scripts.effect[0]);
        at = 0u;
    }
    facts->effect[at] = plan;
    card->scripts.effect[at] = *card->file;
    facts->effect_count++;
    return 0;
}

static int take_aura(lua_State *L, Loading *card) {
    CardFacts *facts = &card->facts;
    if (facts->aura_count >= CARD_AURAS_MAX) {
        return refuse(card, "a card has at most 2 continuous effects");
    }
    EffectAura *aura = &facts->aura[facts->aura_count];
    memset(aura, 0, sizeof *aura);
    aura->scope = (uint8_t)field(L, 1, "scope");
    aura->who = (uint8_t)field(L, 1, "who");
    aura->atk = signed_field(L, 1, "atk");
    aura->def = signed_field(L, 1, "def");
    aura->passives = field(L, 1, "passives");
    aura->scripted = has(L, 1, "atk_fn") || has(L, 1, "def_fn");
    lua_getfield(L, 1, "filter");
    read_filter(L, lua_gettop(L), &aura->filter);
    lua_pop(L, 1);
    card->scripts.aura[facts->aura_count++] = *card->file;
    return 0;
}

static int take_redirect(lua_State *L, Loading *card) {
    if (card->facts.redirect.active) {
        return refuse(card, "a card has at most one Effect.replacement");
    }
    card->facts.redirect = (CardRedirect){1u, (uint8_t)field(L, 1, "who"), (uint8_t)field(L, 1, "from"), (uint8_t)field(L, 1, "to")};
    return 0;
}

static void read_material(lua_State *L, int index, CardMaterial *m) {
    EffectFilter f;
    lua_getfield(L, index, "filter");
    read_filter(L, lua_gettop(L), &f);
    lua_pop(L, 1);
    memset(m, 0, sizeof *m);
    m->count = (uint8_t)field(L, index, "count");
    m->definition = f.definition;
    m->constraint.location_mask = (uint8_t)field(L, index, "zones");
    m->constraint.level_min = f.level_min;
    m->constraint.level_max = f.level_max;
    m->constraint.race = f.race;
    m->constraint.attribute = f.attribute;
    m->constraint.archetypes = f.archetypes;
    lua_getfield(L, index, "filter"); /* several types or attributes: one of them is enough */
    m->constraint.races = (uint32_t)field(L, lua_gettop(L), "races");
    m->constraint.attributes = (uint8_t)field(L, lua_gettop(L), "attributes");
    lua_pop(L, 1);
}

static int take_materials(lua_State *L, Loading *card, CardRecipeKind kind) {
    CardRecipe *recipe = &card->facts.recipe;
    int fusion = recipe->kind == CARD_RECIPE_FUSION; /* set by the abilities of the card */
    if ((kind == CARD_RECIPE_FUSION) != fusion || recipe->slot_count != 0u || recipe->when != CARD_WAY_ALWAYS) {
        return refuse(card, fusion == (kind == CARD_RECIPE_FUSION) ? "a card has one recipe" : "the recipe does not fit the kind of card");
    }
    recipe->kind = (uint8_t)kind;
    lua_getfield(L, 1, "materials");
    int list = lua_gettop(L);
    lua_Unsigned n = lua_rawlen(L, list);
    for (lua_Unsigned i = 0u; i < n && i < PROC_MAX_SLOTS; i++) {
        lua_rawgeti(L, list, (lua_Integer)i + 1);
        read_material(L, lua_gettop(L), &recipe->slot[recipe->slot_count++]);
        lua_pop(L, 1);
    }
    lua_pop(L, 1);
    if (kind == CARD_RECIPE_SPECIAL) {
        recipe->consume = (uint8_t)field(L, 1, "consume");
        recipe->when = (uint8_t)field(L, 1, "when");
    }
    return 0;
}

static int take_contact(lua_State *L, Loading *card) {
    CardRecipe *recipe = &card->facts.recipe;
    if (recipe->kind != CARD_RECIPE_FUSION || recipe->contact) {
        return refuse(card, "Summon.contact_fusion belongs to a fusion monster, once");
    }
    recipe->contact = 1u;
    recipe->consume = (uint8_t)field(L, 1, "consume");
    return 0;
}

/* LuaSbInspect: the described value is on top of the stack. */
static int take_file(lua_State *L, void *context) {
    Loading *card = (Loading *)context;
    char what[16] = "";
    EffectPlan plan;
    lua_insert(L, 1);
    lua_getfield(L, 1, "is");
    snprintf(what, sizeof what, "%s", lua_tostring(L, -1));
    lua_pop(L, 1);
    int refused;
    if (strcmp(what, "effect") == 0) {
        read_plan(L, 1, &plan);
        refused = take_effect(card, &plan);
    } else if (strcmp(what, "aura") == 0) {
        refused = take_aura(L, card);
    } else if (strcmp(what, "game") == 0) {
        card->game = 1;
        refused = 0;
    } else if (strcmp(what, "redirect") == 0) {
        refused = take_redirect(L, card);
    } else if (strcmp(what, "fusion") == 0) {
        refused = take_materials(L, card, CARD_RECIPE_FUSION);
    } else if (strcmp(what, "special") == 0) {
        refused = take_materials(L, card, CARD_RECIPE_SPECIAL);
    } else if (strcmp(what, "contact") == 0) {
        refused = take_contact(L, card);
    } else {
        refused = refuse(card, "the file must return a value built with Effect or Summon");
    }
    return refused;
}

/* A continuous, field or equip card whose activation needs no words gets the obvious one. */
static void add_silent_activation(Loading *card) {
    static const LCardFile NONE = {"(activation)", "", 0u};
    EffectPlan plan;
    if (card->kind == LCARD_MONSTER || card->activation || placement_of(card->subtype) == EFFECT_IS_SPENT) {
        return;
    }
    memset(&plan, 0, sizeof plan);
    if (card->subtype == LCARD_EQUIP) {
        plan.target.pool = EFFECT_POOL_ANY_MONSTER;
        plan.target.count = 1u;
        plan.target.filter.face = 1u;
        plan.target_policy = TARGET_POLICY_ALL;
    }
    card->file = &NONE;
    (void)take_effect(card, &plan);
}

static const char *what_is_wrong(const Loading *card) {
    const CardFacts *facts = &card->facts;
    if (card->kind != LCARD_MONSTER && !card->activation && !card->game) {
        return "a Spell or Trap card needs a file with Effect.activate";
    }
    if (facts->recipe.kind == CARD_RECIPE_FUSION && facts->recipe.slot_count == 0u) {
        return "a fusion monster needs a file with Summon.fusion";
    }
    for (uint32_t i = 0u; i < facts->effect_count; i++) {
        if (!effect_plan_valid(&facts->effect[i])) {
            return "the parts of the effect do not fit together (timing, targets, cost, resolve)";
        }
    }
    return board_card_valid(facts) ? NULL : "the effects do not fit the kind of card";
}

static void put_error(char *error, size_t size, const char *text) {
    if (error != NULL && size > 0u) {
        snprintf(error, size, "%s", text);
    }
}

LCardStatus lcard_load(LuaCards *cards, uint32_t definition, LCardKind kind, LCardSubtype subtype, const LCardFile *files,
                       uint32_t file_count, CardFacts *facts, char *error, size_t error_size) {
    put_error(error, error_size, "");
    if (cards == NULL || definition == 0u || definition > cards->card_count || kind < LCARD_MONSTER || kind > LCARD_TRAP ||
        subtype > LCARD_COUNTER || facts == NULL || file_count > LCARD_FILES_MAX || (files == NULL && file_count > 0u)) {
        put_error(error, error_size, "bad argument, or too many files");
        return LCARD_INVALID_ARGUMENT;
    }
    Loading card;
    char lua_error[ERROR_MAX] = "";
    memset(&card, 0, sizeof card);
    card.facts = *facts;
    card.kind = kind;
    card.subtype = subtype;
    for (uint32_t i = 0u; i < file_count; i++) {
        card.file = &files[i];
        if (files[i].name == NULL || files[i].text == NULL || strlen(files[i].name) >= LCARD_NAME_MAX || files[i].length > LCARD_FILE_MAX) {
            put_error(error, error_size, "a file is missing, too large, or its name is too long");
            return LCARD_REJECTED;
        }
        cards->effects.file = &files[i];
        cards->effects.mode = NULL;
        LuaSbStatus status = run(&cards->effects, take_file, &card, lua_error, sizeof lua_error);
        if (status != LUASB_OK) {
            put_error(error, error_size, status == LUASB_BAD_RESULT ? card.problem : lua_error);
            return LCARD_REJECTED;
        }
    }
    add_silent_activation(&card);
    const char *wrong = what_is_wrong(&card);
    if (wrong != NULL) {
        put_error(error, error_size, wrong);
        return LCARD_REJECTED;
    }
    *facts = card.facts;
    cards->scripts[definition - 1u] = card.scripts;
    return LCARD_OK;
}

/* ---- hooks ---------------------------------------------------------------------------------------------- */

typedef struct Answer {
    int truth;
    int32_t number[2];
} Answer;

static int take_answer(lua_State *L, void *context) {
    Answer *answer = (Answer *)context;
    for (int i = 0; i < 2; i++) {
        lua_rawgeti(L, -1, (lua_Integer)i + 1);
        answer->truth |= i == 0 && lua_type(L, -1) == LUA_TBOOLEAN && lua_toboolean(L, -1);
        answer->number[i] = (int32_t)lua_tointeger(L, -1);
        lua_pop(L, 1);
    }
    return 0;
}

static int invoke(LuaCards *cards, Vm *vm, const char *mode, const LCardFile *file, const DuelSessionState *s,
                  const EffectCall *call, EffectProposal *proposal, Answer *answer) {
    memset(answer, 0, sizeof *answer);
    if (file->text == NULL) {
        snprintf(cards->last_error, sizeof cards->last_error, "the card has no script for this effect");
        return 0;
    }
    vm->file = file;
    vm->mode = mode;
    vm->session = s;
    vm->call = call;
    vm->proposal = proposal;
    return run(vm, take_answer, answer, cards->last_error, sizeof cards->last_error) == LUASB_OK;
}

static const CardScripts *scripts_of(const LuaCards *cards, const EffectCall *call) {
    if (cards == NULL || call == NULL || call->definition.value == 0u || call->definition.value > cards->card_count) {
        return NULL;
    }
    return &cards->scripts[call->definition.value - 1u];
}

int lcard_condition(LuaCards *cards, const DuelSessionState *s, const EffectCall *call) {
    const CardScripts *scripts = scripts_of(cards, call);
    Answer answer;
    return scripts != NULL && s != NULL && call->effect < CARD_EFFECTS_MAX &&
           invoke(cards, &cards->effects, "condition", &scripts->effect[call->effect], s, call, NULL, &answer) && answer.truth;
}

int lcard_resolve(LuaCards *cards, const DuelSessionState *s, const EffectCall *call, EffectProposal *out) {
    const CardScripts *scripts = scripts_of(cards, call);
    Answer answer;
    if (scripts == NULL || s == NULL || out == NULL || call->effect >= CARD_EFFECTS_MAX) {
        return 1;
    }
    memset(out, 0, sizeof *out);
    return invoke(cards, &cards->effects, "resolve", &scripts->effect[call->effect], s, call, out, &answer) ? 0 : 1;
}

int lcard_aura(LuaCards *cards, const DuelSessionState *s, const EffectCall *call, int32_t *atk, int32_t *def) {
    const CardScripts *scripts = scripts_of(cards, call);
    Answer answer;
    if (scripts == NULL || s == NULL || atk == NULL || def == NULL || call->effect >= CARD_AURAS_MAX ||
        !invoke(cards, &cards->auras, "aura", &scripts->aura[call->effect], s, call, NULL, &answer)) {
        return 1;
    }
    *atk = answer.number[0];
    *def = answer.number[1];
    return 0;
}

const char *lcard_last_error(const LuaCards *cards) {
    return cards == NULL ? "" : cards->last_error;
}
