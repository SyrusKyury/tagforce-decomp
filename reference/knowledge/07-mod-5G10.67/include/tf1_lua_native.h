#ifndef TF1_LUA_NATIVE_H
#define TF1_LUA_NATIVE_H
#include <stdint.h>
#include "tf1_effect.h"
#include "tf1_spells.h" /* reuse audited native cost semantics, not a second payment engine */
#define TF1_LUA_NATIVE_MAX_OPERATIONS 8u
#define TF1_LUA_NATIVE_GAIN_LP 1u
#define TF1_LUA_NATIVE_DRAW 2u
#define TF1_LUA_NATIVE_DESTROY_TARGET 3u
#define TF1_LUA_NATIVE_RETURN_TO_HAND_TARGET 4u
/* Selection category never inferred from a slot or a Lua overload. */
typedef enum Tf1LuaSelectKind {
    TF1_LUA_SELECT_COST=1, TF1_LUA_SELECT_TARGET=2, TF1_LUA_SELECT_CARD=3
} Tf1LuaSelectKind;

/* Group-1 native event families, selected by exact EVENT.* code.
 * NONE preserves legacy Group-3 behavior. Battle admission remains
 * experimental until demonstrated in PPSSPP. */
#define TF1_LUA_ON_NONE 0u
#define TF1_LUA_ON_MONSTER_SUMMONED 1u
#define TF1_LUA_ON_STANDBY_PHASE 2u
/* Bitwise OR of native event families; one program and one G1 registration. */
#define TF1_LUA_ON_SUMMON_AND_STANDBY 3u
#define TF1_LUA_ON_END_PHASE 4u
#define TF1_LUA_ON_BATTLE 8u
#define TF1_LUA_ON_MAX 15u
/* Native Normal event observation scope. Zero in historical C fixtures = self. */
#define TF1_LUA_OBSERVE_SELF 1u
#define TF1_LUA_OBSERVE_OTHER 2u
#define TF1_LUA_OBSERVE_ANY 3u

/* Native Group-1 producer event codes. Exposed to authors as EVENT.*.
 * This is NOT the method (Fusion/Ritual) of a Special Summon. */
#define TF1_NATIVE_EVENT_STANDBY_PHASE 2u
#define TF1_NATIVE_EVENT_END_PHASE 5u
#define TF1_NATIVE_EVENT_NORMAL_SUMMON 6u
#define TF1_NATIVE_EVENT_FLIP_SUMMON 7u
#define TF1_NATIVE_EVENT_SPECIAL_SUMMON 8u
/* Present in original EU producer -> 0x49E40; routing to custom G1
 * is experimental until PPSSPP confirms real candidate admission. */
#define TF1_NATIVE_EVENT_ATTACK_DECLARED 0x12u
#define TF1_NATIVE_EVENT_DAMAGE_STEP_STARTED 0x14u
#define TF1_NATIVE_EVENT_BATTLE_DESTROYED 0x16u
/* One bit per exact native producer code; numeric EVENT.* on-lists use these
 * directly, rather than subscribing to an entire summon event family. */
#define TF1_LUA_EVENT_MASK_STANDBY (1u << TF1_NATIVE_EVENT_STANDBY_PHASE)
#define TF1_LUA_EVENT_MASK_END (1u << TF1_NATIVE_EVENT_END_PHASE)
#define TF1_LUA_EVENT_MASK_NORMAL (1u << TF1_NATIVE_EVENT_NORMAL_SUMMON)
#define TF1_LUA_EVENT_MASK_FLIP (1u << TF1_NATIVE_EVENT_FLIP_SUMMON)
#define TF1_LUA_EVENT_MASK_SPECIAL (1u << TF1_NATIVE_EVENT_SPECIAL_SUMMON)
#define TF1_LUA_EVENT_MASK_ATTACK (UINT32_C(1) << TF1_NATIVE_EVENT_ATTACK_DECLARED)
#define TF1_LUA_EVENT_MASK_DAMAGE_STEP (UINT32_C(1) << TF1_NATIVE_EVENT_DAMAGE_STEP_STARTED)
#define TF1_LUA_EVENT_MASK_BATTLE_DESTROYED (UINT32_C(1) << TF1_NATIVE_EVENT_BATTLE_DESTROYED)
#define TF1_LUA_EVENT_MASK_BATTLE (TF1_LUA_EVENT_MASK_ATTACK | TF1_LUA_EVENT_MASK_DAMAGE_STEP | TF1_LUA_EVENT_MASK_BATTLE_DESTROYED)
#define TF1_LUA_EVENT_MASK_SUMMON (TF1_LUA_EVENT_MASK_NORMAL | TF1_LUA_EVENT_MASK_FLIP | TF1_LUA_EVENT_MASK_SPECIAL)
#define TF1_LUA_EVENT_MASK_ALL (TF1_LUA_EVENT_MASK_SUMMON | TF1_LUA_EVENT_MASK_STANDBY)
#define TF1_LUA_EVENT_MASK_ALL_WITH_END (TF1_LUA_EVENT_MASK_ALL | TF1_LUA_EVENT_MASK_END)
static inline uint32_t tf1_lua_native_event_bit(unsigned code) {
    switch (code) {
        case TF1_NATIVE_EVENT_STANDBY_PHASE: return TF1_LUA_EVENT_MASK_STANDBY;
        case TF1_NATIVE_EVENT_END_PHASE: return TF1_LUA_EVENT_MASK_END;
        case TF1_NATIVE_EVENT_NORMAL_SUMMON: return TF1_LUA_EVENT_MASK_NORMAL;
        case TF1_NATIVE_EVENT_FLIP_SUMMON: return TF1_LUA_EVENT_MASK_FLIP;
        case TF1_NATIVE_EVENT_SPECIAL_SUMMON: return TF1_LUA_EVENT_MASK_SPECIAL;
        case TF1_NATIVE_EVENT_ATTACK_DECLARED: return TF1_LUA_EVENT_MASK_ATTACK;
        case TF1_NATIVE_EVENT_DAMAGE_STEP_STARTED: return TF1_LUA_EVENT_MASK_DAMAGE_STEP;
        case TF1_NATIVE_EVENT_BATTLE_DESTROYED: return TF1_LUA_EVENT_MASK_BATTLE_DESTROYED;
        default: return 0u;
    }
}
/* Relative to the controller of the resolving card effect; never a fixed player index. */
#define TF1_LUA_PLAYER_SELF 0u
#define TF1_LUA_PLAYER_OPPONENT 1u
typedef struct Tf1LuaNativeOperation {
    uint16_t op;
    uint16_t argument;
    uint16_t player;
} Tf1LuaNativeOperation;
typedef struct Tf1LuaNativeProgram {
    uint16_t card_id;
    uint8_t group;
    uint8_t count;
    uint8_t runtime_mode; /* 0 compiled plan; 1 worker Lua callback (opt-in) */
    uint8_t on_kind; /* legacy family summary for Group-1 wiring */
    uint32_t event_mask; /* explicit native event subscription; 0=legacy fallback for old host fixtures */
    uint8_t observe_normal; /* 0/SELF legacy; OTHER and ANY require native observer */
    uint8_t observe_flip; /* 5G10.67: independently scoped Flip observer */
    uint8_t observe_special; /* 5G10.67: separately scoped Special observer */
    Tf1SpellCost cost; /* static precompiled cost, if any */
    uint8_t dynamic_cost; /* cost(ctx) runs on worker at native slot2 */
    uint8_t dynamic_condition; /* condition(ctx) evaluated by the same slot2 query */
    uint8_t dynamic_target; /* target(ctx) declares a target, 1 field card in v1 */
    Tf1LuaNativeOperation operations[TF1_LUA_NATIVE_MAX_OPERATIONS];
} Tf1LuaNativeProgram;
/* Every source of producer subscriptions and native feasibility MUST use the
 * same exact-event predicate. Legacy C-only fixtures set on_kind but not mask. */
static inline int tf1_lua_native_subscribes(const Tf1LuaNativeProgram *p, unsigned code) {
    uint32_t bit=tf1_lua_native_event_bit(code);
    if (!p || !bit || !p->on_kind || p->on_kind>TF1_LUA_ON_MAX) return 0;
    if (p->event_mask) return (p->event_mask&bit)!=0u;
    if (code==TF1_NATIVE_EVENT_STANDBY_PHASE)
        return (p->on_kind&TF1_LUA_ON_STANDBY_PHASE)!=0u;
    if (code==TF1_NATIVE_EVENT_END_PHASE)
        return (p->on_kind&TF1_LUA_ON_END_PHASE)!=0u;
    if (tf1_lua_native_event_bit(code)&TF1_LUA_EVENT_MASK_BATTLE)
        return (p->on_kind&TF1_LUA_ON_BATTLE)!=0u;
    return (p->on_kind&TF1_LUA_ON_MONSTER_SUMMONED)!=0u;
}
/* 0: not mapped/ambiguous; 1: unambiguous original group; no assumptions about activations. */
int tf1_lua_native_original_group(uint16_t card_id, unsigned *group);
unsigned tf1_lua_native_program_count(void);
const Tf1LuaNativeProgram *tf1_lua_native_program_at(unsigned index);
const Tf1LuaNativeProgram *tf1_lua_native_program_find(uint16_t card_id);
#ifdef TF1_LUA_RUNTIME_CTX
/* 5G6.1 field observations only; never write these back as target operands.
 * Data for facedown cards is intentionally masked even on the controller side.
 * 0 in available is not a valid ATK/DEF, but rather "effective value unknown".
 */
#ifdef TF1_LUA_FIELD_QUERY
#define TF1_LUA_MONSTER_SNAPSHOT_MAX 10u
typedef struct Tf1LuaMonsterSnapshot {
    uint16_t id;
    uint16_t serial; /* private physical identity; never exposed in Lua */
    uint8_t player;
    uint8_t position; /* native 0..4 */
    uint8_t face_up;
    uint8_t available;
    int32_t atk, def, level, type, attribute;
    int32_t base_atk, base_def; /* negative native sentinel => nil */
} Tf1LuaMonsterSnapshot;
#endif
/* Immutable scalars captured on the game's callback thread. No raw pointers. */
enum { TF1_LUA_RUNTIME_RESOLVE=0, TF1_LUA_RUNTIME_COST=1, TF1_LUA_RUNTIME_CHECK=2, TF1_LUA_RUNTIME_TARGET=3 };
typedef struct Tf1LuaRuntimeSnapshot {
    uint16_t card_id;
    uint16_t controller;
    uint16_t opponent;
    uint16_t phase; /* TF1_LUA_RUNTIME_{RESOLVE,COST} */
    uint16_t source_event; /* native packed event: only code is exposed */
    uint16_t source_serial; /* native effect-source serial, valid range 0..511 */
    uint8_t event_subject_kind; /* 0 unknown, 1 effect source, 2 summoned other */
    uint8_t event_subject_player;
    uint16_t event_subject_card_id;
    uint16_t event_subject_serial; /* physical 9-bit serial, private to worker */
    int32_t player_lp;
    int32_t opponent_lp;
    uint32_t generation;
    uint8_t selected_count; /* native operand refs; read-only for Lua */
    uint8_t selected_valid; /* bitfield: indexed field references still legal */
    uint8_t selected_player[5], selected_position[5];
#ifdef TF1_LUA_FIELD_QUERY
    uint8_t monster_count;
    Tf1LuaMonsterSnapshot monsters[TF1_LUA_MONSTER_SNAPSHOT_MAX];
#endif
} Tf1LuaRuntimeSnapshot;
typedef struct Tf1LuaRuntimeReply {
    uint8_t count;
    uint8_t cost_count;
    uint8_t condition_ok; /* valid only for CHECK replies; false means activation denied */
    uint8_t select_kind; /* explicit intent; never substitute cost/card for target */
    uint8_t select_count;
    uint8_t candidate_count;
    struct { uint16_t serial; uint8_t player, position; } candidates[10];
    Tf1SpellCost cost;
    Tf1LuaNativeOperation operations[TF1_LUA_NATIVE_MAX_OPERATIONS];
} Tf1LuaRuntimeReply;
#ifdef TF1_LUA_FIELD_QUERY
/* Game-thread only: collects serial-checked physical field occupants and masks
 * hidden metadata before publishing an immutable worker snapshot. */
int tf1_lua_collect_monster_snapshot(Tf1EffectContext *ctx, Tf1LuaRuntimeSnapshot *snapshot);
#endif
/* Called ONLY by the native duel callback; waits for worker with a bounded timeout. */
int tf1_lua_runtime_request(const Tf1LuaRuntimeSnapshot *snapshot, Tf1LuaRuntimeReply *reply);
/* Called ONLY on the preexisting plugin worker thread. */
void tf1_lua_runtime_worker_tick(void);
/* Called by the worker on duel transitions: clears abandoned dynamic cost. */
void tf1_lua_native_clear_pending_cost(void);
#endif
/* Uses native SDK; with runtime bridge, requests scalar commands from worker. */
int tf1_lua_native_resolve(Tf1EffectContext *ctx, Tf1EffectContext *previous);
#ifdef TF1_LUA_NATIVE_SELECTION
/* Native candidate acceptance (slot1) and field selection (slot4). */
int tf1_lua_native_accept_target(Tf1EffectContext *,int,int);
int tf1_lua_native_select_target(Tf1EffectContext *,Tf1EffectContext *);
#ifdef TF1_LUA_R5_LUA_BRIDGE
/* Generic field-target Lua query + R5 native slot4 + Lua slot0. */
int tf1_lua_r5_lua_accept(Tf1EffectContext *,int,int);
int tf1_lua_r5_lua_select(Tf1EffectContext *,Tf1EffectContext *);
#ifdef TF1_HOST_TEST
extern unsigned tf1_lua_r5_cache_misses, tf1_lua_r5_cache_hits;
#endif
#endif
#ifdef TF1_LUA_LEGACY_SELECTOR_PROBE
/* Dian Keto only: no Lua request and no added activation gate. */
int tf1_lua_legacy_probe_accept(Tf1EffectContext *,int,int);
int tf1_lua_legacy_probe_select(Tf1EffectContext *,Tf1EffectContext *);
int tf1_lua_legacy_probe_resolve(Tf1EffectContext *,Tf1EffectContext *);
#endif
#endif
#ifdef TF1_LUA_COST_V1
/* Native slot2/slot3 callbacks; no Lua work occurs during a duel. */
int tf1_lua_native_check_cost(Tf1EffectContext *ctx, int query_argument);
int tf1_lua_native_prepare_cost(Tf1EffectContext *ctx, Tf1EffectContext *previous);
#endif
#ifdef TF1_FUSION_TRIGGER_PROBE
/* Group-1 feasibility predicate (no cost or target); worker Lua if conditional. */
int tf1_lua_native_check_trigger(Tf1EffectContext *ctx);
#endif
/* Worker-only discovery: skips scripts without a known unique original group. */
int tf1_lua_native_scan_originals(const char *cards_path);
#ifdef TF1_VANILLA_HERO_BATCH
int tf1_lua_native_scan_vanilla_manifests(const char *root);
#endif
#endif
