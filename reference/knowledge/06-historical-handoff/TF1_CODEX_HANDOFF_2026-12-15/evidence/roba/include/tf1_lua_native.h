#ifndef TF1_LUA_NATIVE_H
#define TF1_LUA_NATIVE_H
#include <stdint.h>
#include "tf1_effect.h"
#include "tf1_spells.h" /* reuse audited native cost semantics, not a second payment engine */
#define TF1_LUA_NATIVE_MAX_OPERATIONS 8u
#define TF1_LUA_PROCEDURE_SHUFFLE_ALL_BANISHED 1u
#define TF1_LUA_PROCEDURE_SET_DECK_SPELL_AND_SHUFFLE 2u
#define TF1_LUA_PROCEDURE_SPECIAL_SUMMON_DECK_AND_SHUFFLE 3u
#define TF1_LUA_PROCEDURE_SPECIAL_SUMMON_DECK_FACEDOWN_AND_SHUFFLE 4u
#define TF1_LUA_NATIVE_GAIN_LP 1u
#define TF1_LUA_NATIVE_DRAW 2u
#define TF1_LUA_NATIVE_DESTROY_TARGET 3u
#define TF1_LUA_NATIVE_RETURN_TO_HAND_TARGET 4u
#define TF1_LUA_NATIVE_BANISH_TARGET 5u
#define TF1_LUA_NATIVE_SEND_TO_GRAVEYARD_TARGET 6u
#define TF1_LUA_NATIVE_RETURN_TO_DECK_TOP_TARGET 7u
#define TF1_LUA_NATIVE_RETURN_TO_DECK_BOTTOM_TARGET 8u
#define TF1_LUA_NATIVE_DEAL_DAMAGE 9u
#define TF1_LUA_NATIVE_SET_FACEDOWN_TARGET 10u
#define TF1_LUA_NATIVE_REVEAL_TARGET 11u
#define TF1_LUA_NATIVE_CHANGE_TO_ATTACK_TARGET 12u
#define TF1_LUA_NATIVE_CHANGE_TO_DEFENSE_TARGET 13u
#define TF1_LUA_NATIVE_CHANGE_COUNTERS_TARGET 14u
#define TF1_LUA_NATIVE_DISCARD_RANDOM_HAND 15u
#define TF1_LUA_NATIVE_EXCHANGE_DECKS_GRAVEYARDS 16u
#define TF1_LUA_NATIVE_MILL_TOP_DECK 17u
#define TF1_LUA_NATIVE_SHUFFLE_DECK 18u
#define TF1_LUA_NATIVE_SELECTED_TO_HAND 19u
#define TF1_LUA_NATIVE_DISCARD_SELECTED_HAND 20u
#define TF1_LUA_NATIVE_BANISH_SELECTED_GRAVEYARD 21u
#define TF1_LUA_NATIVE_SHUFFLE_SELECTED_INTO_DECK 22u
#define TF1_LUA_NATIVE_BANISH_SELECTED_HAND_FACEDOWN 23u
/* Resolution release of one selected physical monster; not an activation cost. */
#define TF1_LUA_NATIVE_RELEASE_TARGET 24u
#define TF1_LUA_NATIVE_BANISH_SELECTED_DECK_FACEDOWN 25u
#define TF1_LUA_NATIVE_SET_SELECTED_DECK_SPELL 26u
#define TF1_LUA_NATIVE_SET_SELECTED_SPELL_TRAP 27u
#define TF1_LUA_NATIVE_REVEAL_SELECTED_OFF_FIELD 28u
#define TF1_LUA_NATIVE_RETURN_ALL_SPELLS_TRAPS 29u
#define TF1_LUA_NATIVE_DESTROY_ALL_SPELLS_TRAPS 30u
#define TF1_LUA_NATIVE_SPECIAL_SUMMON_SELECTED_FACEDOWN 31u
#define TF1_LUA_NATIVE_SPECIAL_SUMMON_SELECTED 32u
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
#define TF1_LUA_ON_FIELD_DEPARTURE 16u
#define TF1_LUA_ON_MAX 31u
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
#define TF1_NATIVE_EVENT_BATTLE_STEP 0x13u
#define TF1_NATIVE_EVENT_DAMAGE_STEP_STARTED 0x14u
#define TF1_NATIVE_EVENT_DAMAGE_CALCULATION 0x0Du
#define TF1_NATIVE_EVENT_BATTLE_DAMAGE_PENDING 0x0Eu
#define TF1_NATIVE_EVENT_BATTLE_DAMAGE 0x0Fu
#define TF1_NATIVE_EVENT_EFFECT_DAMAGE 0x10u
#define TF1_NATIVE_EVENT_LP_GAINED 0x11u
#define TF1_NATIVE_EVENT_MAIN_PHASE_END_FINAL 0x04u
#define TF1_NATIVE_EVENT_DRAW_PHASE 0x01u
#define TF1_NATIVE_EVENT_MAIN_PHASE_END_EARLY 0x03u
#define TF1_NATIVE_EVENT_BATTLE_PHASE_END 0x17u
#define TF1_NATIVE_EVENT_RELATION_ESTABLISHED 0x18u
#define TF1_NATIVE_EVENT_BATTLE_DESTROYED 0x16u
#define TF1_NATIVE_EVENT_FIELD_DEPARTURE 0x1Bu
#define TF1_NATIVE_EVENT_SPELL_TRAP_SET 0x0Au
#define TF1_NATIVE_EVENT_POSITION_CHANGED 0x0Bu
#define TF1_NATIVE_EVENT_MONSTER_TURNED_DOWN 0x09u
#define TF1_NATIVE_EVENT_MONSTER_SET 0x28u
#define TF1_NATIVE_EVENT_BATTLE_REVEAL_REQUESTED 0x15u
#define TF1_NATIVE_EVENT_FORCED_ACTIVATION_REQUESTED 0x22u
/* Plugin code for the successful unpaired field-confirmation matcher. */
#define TF1_NATIVE_EVENT_SPELL_TRAP_REQUEST_ADMITTED 0x2Bu
#define TF1_NATIVE_EVENT_HAND_EFFECT_REQUEST_ADMITTED 0x2Cu
#define TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_RETURNED 0x2Du
#define TF1_NATIVE_EVENT_DRAW_PHASE_STARTED 0x38u
#define TF1_NATIVE_EVENT_STANDBY_PHASE_STARTED 0x39u
#define TF1_NATIVE_EVENT_SPELL_TRAP_EFFECT_ACTIVATED 0x3Eu
#define TF1_NATIVE_EVENT_SPELL_TRAP_ACTIVATED 0x3Du
#define TF1_NATIVE_EVENT_DESTRUCTION_REQUESTED 0x3Cu
#define TF1_NATIVE_EVENT_ATTACK_NEGATED 0x3Bu
#define TF1_NATIVE_EVENT_BATTLE_PHASE_SKIPPED 0x3Au
#define TF1_NATIVE_EVENT_END_PHASE_STARTED 0x37u
#define TF1_NATIVE_EVENT_MAIN_PHASE_1_STARTED 0x35u
#define TF1_NATIVE_EVENT_MAIN_PHASE_2_STARTED 0x36u
#define TF1_NATIVE_EVENT_BATTLE_PHASE_STARTED 0x34u
#define TF1_NATIVE_EVENT_TURN_CHANGED 0x33u
#define TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED 0x3Fu
#define TF1_NATIVE_EVENT_CONTROL_EXCHANGED 0x40u
#define TF1_NATIVE_EVENT_DECK_GRAVEYARD_EXCHANGED 0x41u
#define TF1_NATIVE_EVENT_LP_PAID 0x42u
#define TF1_NATIVE_EVENT_LP_DEDUCTED 0x43u
#define TF1_NATIVE_EVENT_CARD_REVEAL_REQUESTED 0x44u
#define TF1_NATIVE_EVENT_ATTACK_TARGETED 0x45u
#define TF1_NATIVE_EVENT_DIRECT_ATTACK_DECLARED 0x46u
#define TF1_NATIVE_EVENT_ATTACK_REDECLARED 0x47u
#define TF1_NATIVE_EVENT_DRAW_PHASE_SKIPPED 0x48u
#define TF1_NATIVE_EVENT_STANDBY_PHASE_SKIPPED 0x49u
#define TF1_NATIVE_EVENT_MAIN_PHASE_1_SKIPPED 0x4Au
#define TF1_NATIVE_EVENT_END_PHASE_SKIPPED 0x4Bu
#define TF1_NATIVE_EVENT_TURN_SKIP_APPLIED 0x4Cu
#define TF1_NATIVE_EVENT_TURN_SKIP_CLEARED 0x4Du
#define TF1_NATIVE_EVENT_STANDBY_PHASE_ENDED 0x4Eu
#define TF1_NATIVE_EVENT_DRAW_PHASE_ENDED 0x4Fu
#define TF1_NATIVE_EVENT_END_PHASE_ENDED 0x50u
#define TF1_NATIVE_EVENT_MAIN_SEQUENCE_ENDED 0x51u
#define TF1_NATIVE_EVENT_ATK_PENALTY_APPLIED 0x58u
#define TF1_NATIVE_EVENT_TRIBUTE_COMMITTED 0x69u
#define TF1_NATIVE_EVENT_COPIED_SPELL_RESOLUTION_ENDED 0x6Au
#define TF1_NATIVE_EVENT_BATTLE_CLEANUP_COMPLETED 0x6Cu
#define TF1_NATIVE_EVENT_OFF_FIELD_EFFECT_REQUEST_ADMITTED 0x6Du
#define TF1_NATIVE_EVENT_BATTLE_DAMAGE_CANCELLED 0x6Eu
#define TF1_NATIVE_EVENT_LP_ASSIGNED 0x6Fu
#define TF1_NATIVE_EVENT_FIELD_MONSTERS_SHUFFLED 0x70u
#define TF1_NATIVE_EVENT_SOURCE_ZONE_REORDERED 0x71u
#define TF1_NATIVE_EVENT_DECKS_REVERSED 0x72u
#define TF1_NATIVE_EVENT_COINS_TOSSED 0x73u
#define TF1_NATIVE_EVENT_DIE_ROLLED 0x74u
#define TF1_NATIVE_EVENT_HAND_CARD_REVEAL_REQUESTED 0x75u
#define TF1_NATIVE_EVENT_FIELD_CARD_ID_CHANGED 0x76u
#define TF1_NATIVE_EVENT_OFF_FIELD_CARD_ID_CHANGED 0x77u
#define TF1_NATIVE_EVENT_BATTLE_BUFFER_CARD_ID_CHANGED 0x78u
#define TF1_NATIVE_EVENT_CARD_DESCRIPTOR_ID_CLEARED 0x79u
#define TF1_NATIVE_EVENT_BATTLE_STATE_FLAG_CHANGED 0x7Au
#define TF1_NATIVE_EVENT_FIELD_ENVIRONMENT_CHANGED 0x7Bu
#define TF1_NATIVE_EVENT_FUSION_MATERIALS_RECORDED 0x6Bu
#define TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED 0x68u
#define TF1_NATIVE_EVENT_RELATION_REMOVED 0x67u
#define TF1_NATIVE_EVENT_SPELL_TRAP_FACE_CHANGED 0x66u
#define TF1_NATIVE_EVENT_COUNTERS_CLEARED_ON_SET 0x65u
#define TF1_NATIVE_EVENT_COUNTERS_CHANGED 0x64u
#define TF1_NATIVE_EVENT_DRAW_REDIRECTED_TO_FUSION_DECK 0x63u
#define TF1_NATIVE_EVENT_DRAW_BATCH_COMPLETED 0x62u
#define TF1_NATIVE_EVENT_DRAW_REQUEST_ADMITTED 0x61u
#define TF1_NATIVE_EVENT_DRAW_SHORTFALL 0x60u
#define TF1_NATIVE_EVENT_FIELD_DEPARTURE_COMMITTED 0x5Fu
#define TF1_NATIVE_EVENT_BANISHED_DEPARTURE 0x5Eu
#define TF1_NATIVE_EVENT_FUSION_DECK_DEPARTURE 0x5Du
#define TF1_NATIVE_EVENT_HAND_DEPARTURE 0x5Cu
#define TF1_NATIVE_EVENT_DECK_DEPARTURE 0x5Bu
#define TF1_NATIVE_EVENT_GRAVEYARD_DEPARTURE 0x5Au
#define TF1_NATIVE_EVENT_TOKEN_REMOVED 0x59u
#define TF1_NATIVE_EVENT_TOKEN_PLACED 0x57u
#define TF1_NATIVE_EVENT_BATTLE_ATK_PENALTY_APPLIED 0x56u
#define TF1_NATIVE_EVENT_EXARION_UNIVERSE_PENALTY_APPLIED 0x55u
#define TF1_NATIVE_EVENT_AMAZONESS_BLOWPIPER_PENALTY_APPLIED 0x54u
#define TF1_NATIVE_EVENT_ROCKET_WARRIOR_PENALTY_APPLIED 0x53u
static inline int tf1_lua_native_is_atk_penalty_event(unsigned code) {
    return code==TF1_NATIVE_EVENT_ROCKET_WARRIOR_PENALTY_APPLIED ||
           code==TF1_NATIVE_EVENT_AMAZONESS_BLOWPIPER_PENALTY_APPLIED ||
           code==TF1_NATIVE_EVENT_EXARION_UNIVERSE_PENALTY_APPLIED ||
           code==TF1_NATIVE_EVENT_BATTLE_ATK_PENALTY_APPLIED;
}
#define TF1_NATIVE_EVENT_BATTLE_PROTECTION_APPLIED 0x52u
#define TF1_NATIVE_EVENT_HAND_SHUFFLED 0x32u
#define TF1_NATIVE_EVENT_DECK_REORDERED 0x31u
#define TF1_NATIVE_EVENT_ADDED_TO_DECK 0x2Fu
#define TF1_NATIVE_EVENT_ADDED_TO_FUSION_DECK 0x30u
#define TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_BUFFERED 0x2Eu
#define TF1_NATIVE_EVENT_DIAMOND_DUDE_PROXY_REQUESTED 0x23u
#define TF1_NATIVE_EVENT_CONTROL_CHANGED 0x29u
#define TF1_NATIVE_EVENT_DECK_MILLED 0x2Au
#define TF1_NATIVE_EVENT_MONSTER_REVEALED 0x0Cu
#define TF1_NATIVE_EVENT_DRAW 0x19u
#define TF1_NATIVE_EVENT_ADDED_TO_HAND 0x1Au
#define TF1_NATIVE_EVENT_HAND_DISCARD 0x1Du
#define TF1_NATIVE_EVENT_CARD_BANISHED 0x1Eu
#define TF1_NATIVE_EVENT_NORMAL_SUMMON_ATTEMPT 0x1Fu
#define TF1_NATIVE_EVENT_FLIP_SUMMON_ATTEMPT 0x20u
#define TF1_NATIVE_EVENT_SPECIAL_SUMMON_ATTEMPT 0x21u
/* Plugin-assigned G1 code for a native selector commit. */
#define TF1_NATIVE_EVENT_CHAIN_LINK_ACCEPTED 0x25u
#define TF1_NATIVE_EVENT_CHAIN_LINK_NEGATED 0x26u
#define TF1_NATIVE_EVENT_CHAIN_LINK_RESOLUTION_ENDED 0x27u
#define TF1_NATIVE_EVENT_DECK_SHUFFLED 0x24u
#define TF1_NATIVE_EVENT_SENT_TO_GRAVEYARD 0x1Cu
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
static inline int tf1_lua_native_is_phase_transition_event(unsigned code) {
    return code==TF1_NATIVE_EVENT_BATTLE_PHASE_SKIPPED || code==TF1_NATIVE_EVENT_DRAW_PHASE_STARTED || code==TF1_NATIVE_EVENT_STANDBY_PHASE_STARTED ||
           code==TF1_NATIVE_EVENT_END_PHASE_STARTED || code==TF1_NATIVE_EVENT_MAIN_PHASE_1_STARTED || code==TF1_NATIVE_EVENT_MAIN_PHASE_2_STARTED ||
           code==TF1_NATIVE_EVENT_BATTLE_PHASE_STARTED;
}
static inline int tf1_lua_native_is_hidden_zone_change(unsigned code) {
    return code==TF1_NATIVE_EVENT_DRAW_BATCH_COMPLETED || code==TF1_NATIVE_EVENT_FUSION_DECK_DEPARTURE || code==TF1_NATIVE_EVENT_HAND_DEPARTURE || code==TF1_NATIVE_EVENT_DECK_DEPARTURE || code==TF1_NATIVE_EVENT_HAND_SHUFFLED || code==TF1_NATIVE_EVENT_DECK_REORDERED || code==TF1_NATIVE_EVENT_ADDED_TO_DECK || code==TF1_NATIVE_EVENT_ADDED_TO_FUSION_DECK;
}
static inline int tf1_lua_native_is_summon_attempt(unsigned code) {
    return code>=TF1_NATIVE_EVENT_NORMAL_SUMMON_ATTEMPT && code<=TF1_NATIVE_EVENT_SPECIAL_SUMMON_ATTEMPT;
}
static inline int tf1_lua_native_is_spell_trap_activation(unsigned code) {
    return code==TF1_NATIVE_EVENT_SPELL_TRAP_ACTIVATED || code==TF1_NATIVE_EVENT_SPELL_TRAP_EFFECT_ACTIVATED;
}
static inline int tf1_lua_native_is_chain_link_event(unsigned code) {
    return tf1_lua_native_is_spell_trap_activation(code) || code==TF1_NATIVE_EVENT_CHAIN_LINK_ACCEPTED || code==TF1_NATIVE_EVENT_CHAIN_LINK_NEGATED ||
           code==TF1_NATIVE_EVENT_CHAIN_LINK_RESOLUTION_ENDED;
}
/* The original EffectContext stores the G1 wire code in bits 6–11.
 * Keep context decoding separate from Lua subscription indexing.
 */
static inline unsigned tf1_lua_native_source_code(unsigned source_event) {
    return (source_event >> 6) & 63u;
}
static inline uint64_t tf1_lua_native_event_bit(unsigned code) {
    switch (code) {
        case TF1_NATIVE_EVENT_STANDBY_PHASE: return TF1_LUA_EVENT_MASK_STANDBY;
        case TF1_NATIVE_EVENT_END_PHASE: return TF1_LUA_EVENT_MASK_END;
        case TF1_NATIVE_EVENT_NORMAL_SUMMON: return TF1_LUA_EVENT_MASK_NORMAL;
        case TF1_NATIVE_EVENT_FLIP_SUMMON: return TF1_LUA_EVENT_MASK_FLIP;
        case TF1_NATIVE_EVENT_SPECIAL_SUMMON: return TF1_LUA_EVENT_MASK_SPECIAL;
        case TF1_NATIVE_EVENT_BATTLE_STEP: return UINT32_C(1) << TF1_NATIVE_EVENT_BATTLE_STEP;
        case TF1_NATIVE_EVENT_ATTACK_DECLARED: return TF1_LUA_EVENT_MASK_ATTACK;
        case TF1_NATIVE_EVENT_DAMAGE_STEP_STARTED: return TF1_LUA_EVENT_MASK_DAMAGE_STEP;
        case TF1_NATIVE_EVENT_RELATION_ESTABLISHED: return UINT32_C(1) << TF1_NATIVE_EVENT_RELATION_ESTABLISHED;
        case TF1_NATIVE_EVENT_MAIN_PHASE_END_FINAL: return UINT64_C(1) << TF1_NATIVE_EVENT_MAIN_PHASE_END_FINAL;
        case TF1_NATIVE_EVENT_DRAW_PHASE: return UINT64_C(1) << TF1_NATIVE_EVENT_DRAW_PHASE;
        case TF1_NATIVE_EVENT_MAIN_PHASE_END_EARLY: return UINT64_C(1) << TF1_NATIVE_EVENT_MAIN_PHASE_END_EARLY;
        case TF1_NATIVE_EVENT_BATTLE_PHASE_END: return UINT32_C(1) << TF1_NATIVE_EVENT_BATTLE_PHASE_END;
        case TF1_NATIVE_EVENT_LP_GAINED: return UINT32_C(1) << TF1_NATIVE_EVENT_LP_GAINED;
        case TF1_NATIVE_EVENT_EFFECT_DAMAGE: return UINT32_C(1) << TF1_NATIVE_EVENT_EFFECT_DAMAGE;
        case TF1_NATIVE_EVENT_DAMAGE_CALCULATION: return UINT32_C(1) << TF1_NATIVE_EVENT_DAMAGE_CALCULATION;
        case TF1_NATIVE_EVENT_BATTLE_DAMAGE_PENDING: return UINT32_C(1) << TF1_NATIVE_EVENT_BATTLE_DAMAGE_PENDING;
        case TF1_NATIVE_EVENT_BATTLE_DAMAGE: return UINT32_C(1) << TF1_NATIVE_EVENT_BATTLE_DAMAGE;
        case TF1_NATIVE_EVENT_BATTLE_DESTROYED: return TF1_LUA_EVENT_MASK_BATTLE_DESTROYED;
        case TF1_NATIVE_EVENT_FIELD_DEPARTURE: return UINT32_C(1) << TF1_NATIVE_EVENT_FIELD_DEPARTURE;
        case TF1_NATIVE_EVENT_MONSTER_TURNED_DOWN: return UINT64_C(1) << TF1_NATIVE_EVENT_MONSTER_TURNED_DOWN;
        case TF1_NATIVE_EVENT_BATTLE_REVEAL_REQUESTED: return UINT64_C(1) << TF1_NATIVE_EVENT_BATTLE_REVEAL_REQUESTED;
        case TF1_NATIVE_EVENT_HAND_EFFECT_REQUEST_ADMITTED: return UINT64_C(1) << TF1_NATIVE_EVENT_HAND_EFFECT_REQUEST_ADMITTED;
        case TF1_NATIVE_EVENT_SPELL_TRAP_REQUEST_ADMITTED: return UINT64_C(1) << TF1_NATIVE_EVENT_SPELL_TRAP_REQUEST_ADMITTED;
        case TF1_NATIVE_EVENT_FORCED_ACTIVATION_REQUESTED: return UINT64_C(1) << TF1_NATIVE_EVENT_FORCED_ACTIVATION_REQUESTED;
        case TF1_NATIVE_EVENT_DIAMOND_DUDE_PROXY_REQUESTED: return UINT64_C(1) << TF1_NATIVE_EVENT_DIAMOND_DUDE_PROXY_REQUESTED;
        case TF1_NATIVE_EVENT_DRAW_PHASE_STARTED:
        case TF1_NATIVE_EVENT_STANDBY_PHASE_STARTED:
        case TF1_NATIVE_EVENT_BATTLE_PHASE_SKIPPED:
        case TF1_NATIVE_EVENT_END_PHASE_STARTED:
        case TF1_NATIVE_EVENT_MAIN_PHASE_1_STARTED:
        case TF1_NATIVE_EVENT_MAIN_PHASE_2_STARTED:
        case TF1_NATIVE_EVENT_BATTLE_PHASE_STARTED:
        case TF1_NATIVE_EVENT_TURN_CHANGED:
        case TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED:
        case TF1_NATIVE_EVENT_HAND_SHUFFLED:
        case TF1_NATIVE_EVENT_DECK_REORDERED:
        case TF1_NATIVE_EVENT_ADDED_TO_DECK:
        case TF1_NATIVE_EVENT_ADDED_TO_FUSION_DECK: return UINT64_C(1) << code;
        case TF1_NATIVE_EVENT_DESTRUCTION_REQUESTED:
        case TF1_NATIVE_EVENT_ATTACK_NEGATED: return UINT64_C(1) << code;
        case TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_BUFFERED: return UINT64_C(1) << TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_BUFFERED;
        case TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_RETURNED: return UINT64_C(1) << TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_RETURNED;
        case TF1_NATIVE_EVENT_CONTROL_CHANGED: return UINT64_C(1) << TF1_NATIVE_EVENT_CONTROL_CHANGED;
        case TF1_NATIVE_EVENT_DECK_MILLED: return UINT64_C(1) << TF1_NATIVE_EVENT_DECK_MILLED;
        case TF1_NATIVE_EVENT_MONSTER_SET: return UINT64_C(1) << TF1_NATIVE_EVENT_MONSTER_SET;
        case TF1_NATIVE_EVENT_MONSTER_REVEALED: return UINT32_C(1) << TF1_NATIVE_EVENT_MONSTER_REVEALED;
        case TF1_NATIVE_EVENT_SPELL_TRAP_SET: return UINT32_C(1) << TF1_NATIVE_EVENT_SPELL_TRAP_SET;
        case TF1_NATIVE_EVENT_POSITION_CHANGED: return UINT32_C(1) << TF1_NATIVE_EVENT_POSITION_CHANGED;
        case TF1_NATIVE_EVENT_NORMAL_SUMMON_ATTEMPT:
        case TF1_NATIVE_EVENT_FLIP_SUMMON_ATTEMPT:
        case TF1_NATIVE_EVENT_SPECIAL_SUMMON_ATTEMPT: return UINT64_C(1) << code;
        case TF1_NATIVE_EVENT_CHAIN_LINK_RESOLUTION_ENDED: return UINT64_C(1) << TF1_NATIVE_EVENT_CHAIN_LINK_RESOLUTION_ENDED;
        case TF1_NATIVE_EVENT_CHAIN_LINK_NEGATED: return UINT64_C(1) << TF1_NATIVE_EVENT_CHAIN_LINK_NEGATED;
        case TF1_NATIVE_EVENT_SPELL_TRAP_EFFECT_ACTIVATED:
        case TF1_NATIVE_EVENT_SPELL_TRAP_ACTIVATED: return UINT64_C(1) << code;
        case TF1_NATIVE_EVENT_CHAIN_LINK_ACCEPTED: return UINT64_C(1) << TF1_NATIVE_EVENT_CHAIN_LINK_ACCEPTED;
        case TF1_NATIVE_EVENT_DECK_SHUFFLED: return UINT64_C(1) << TF1_NATIVE_EVENT_DECK_SHUFFLED;
        case TF1_NATIVE_EVENT_CARD_BANISHED: return UINT32_C(1) << TF1_NATIVE_EVENT_CARD_BANISHED;
        case TF1_NATIVE_EVENT_HAND_DISCARD: return UINT32_C(1) << TF1_NATIVE_EVENT_HAND_DISCARD;
        case TF1_NATIVE_EVENT_ADDED_TO_HAND: return UINT32_C(1) << TF1_NATIVE_EVENT_ADDED_TO_HAND;
        case TF1_NATIVE_EVENT_DRAW: return UINT32_C(1) << TF1_NATIVE_EVENT_DRAW;
        case TF1_NATIVE_EVENT_SENT_TO_GRAVEYARD: return UINT32_C(1) << TF1_NATIVE_EVENT_SENT_TO_GRAVEYARD;
        case TF1_NATIVE_EVENT_CONTROL_EXCHANGED:
        case TF1_NATIVE_EVENT_DECK_GRAVEYARD_EXCHANGED:
        case TF1_NATIVE_EVENT_LP_PAID:
        case TF1_NATIVE_EVENT_LP_DEDUCTED:
        case TF1_NATIVE_EVENT_BATTLE_DAMAGE_CANCELLED:
        case TF1_NATIVE_EVENT_LP_ASSIGNED:
        case TF1_NATIVE_EVENT_FIELD_MONSTERS_SHUFFLED:
        case TF1_NATIVE_EVENT_SOURCE_ZONE_REORDERED:
        case TF1_NATIVE_EVENT_DECKS_REVERSED:
        case TF1_NATIVE_EVENT_COINS_TOSSED:
        case TF1_NATIVE_EVENT_DIE_ROLLED:
        case TF1_NATIVE_EVENT_HAND_CARD_REVEAL_REQUESTED:
        case TF1_NATIVE_EVENT_FIELD_CARD_ID_CHANGED:
        case TF1_NATIVE_EVENT_OFF_FIELD_CARD_ID_CHANGED:
        case TF1_NATIVE_EVENT_BATTLE_BUFFER_CARD_ID_CHANGED:
        case TF1_NATIVE_EVENT_CARD_DESCRIPTOR_ID_CLEARED:
        case TF1_NATIVE_EVENT_BATTLE_STATE_FLAG_CHANGED:
        case TF1_NATIVE_EVENT_FIELD_ENVIRONMENT_CHANGED:
        case TF1_NATIVE_EVENT_CARD_REVEAL_REQUESTED:
        case TF1_NATIVE_EVENT_ATTACK_TARGETED:
        case TF1_NATIVE_EVENT_DIRECT_ATTACK_DECLARED:
        case TF1_NATIVE_EVENT_ATTACK_REDECLARED:
        case TF1_NATIVE_EVENT_DRAW_PHASE_SKIPPED:
        case TF1_NATIVE_EVENT_STANDBY_PHASE_SKIPPED:
        case TF1_NATIVE_EVENT_MAIN_PHASE_1_SKIPPED:
        case TF1_NATIVE_EVENT_END_PHASE_SKIPPED:
        case TF1_NATIVE_EVENT_TURN_SKIP_APPLIED:
        case TF1_NATIVE_EVENT_TURN_SKIP_CLEARED:
        case TF1_NATIVE_EVENT_STANDBY_PHASE_ENDED:
        case TF1_NATIVE_EVENT_DRAW_PHASE_ENDED:
        case TF1_NATIVE_EVENT_END_PHASE_ENDED:
        case TF1_NATIVE_EVENT_MAIN_SEQUENCE_ENDED:
        case TF1_NATIVE_EVENT_ATK_PENALTY_APPLIED:
        case TF1_NATIVE_EVENT_OFF_FIELD_EFFECT_REQUEST_ADMITTED:
        case TF1_NATIVE_EVENT_BATTLE_CLEANUP_COMPLETED:
        case TF1_NATIVE_EVENT_FUSION_MATERIALS_RECORDED:
        case TF1_NATIVE_EVENT_COPIED_SPELL_RESOLUTION_ENDED:
        case TF1_NATIVE_EVENT_TRIBUTE_COMMITTED:
        case TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED:
        case TF1_NATIVE_EVENT_RELATION_REMOVED:
        case TF1_NATIVE_EVENT_SPELL_TRAP_FACE_CHANGED:
        case TF1_NATIVE_EVENT_COUNTERS_CLEARED_ON_SET:
        case TF1_NATIVE_EVENT_COUNTERS_CHANGED:
        case TF1_NATIVE_EVENT_DRAW_REDIRECTED_TO_FUSION_DECK:
        case TF1_NATIVE_EVENT_DRAW_BATCH_COMPLETED:
        case TF1_NATIVE_EVENT_DRAW_REQUEST_ADMITTED:
        case TF1_NATIVE_EVENT_DRAW_SHORTFALL:
        case TF1_NATIVE_EVENT_FIELD_DEPARTURE_COMMITTED:
        case TF1_NATIVE_EVENT_BANISHED_DEPARTURE:
        case TF1_NATIVE_EVENT_FUSION_DECK_DEPARTURE:
        case TF1_NATIVE_EVENT_HAND_DEPARTURE:
        case TF1_NATIVE_EVENT_DECK_DEPARTURE:
        case TF1_NATIVE_EVENT_GRAVEYARD_DEPARTURE:
        case TF1_NATIVE_EVENT_TOKEN_REMOVED:
        case TF1_NATIVE_EVENT_TOKEN_PLACED:
        case TF1_NATIVE_EVENT_BATTLE_ATK_PENALTY_APPLIED:
        case TF1_NATIVE_EVENT_EXARION_UNIVERSE_PENALTY_APPLIED:
        case TF1_NATIVE_EVENT_AMAZONESS_BLOWPIPER_PENALTY_APPLIED:
        case TF1_NATIVE_EVENT_ROCKET_WARRIOR_PENALTY_APPLIED:
        case TF1_NATIVE_EVENT_BATTLE_PROTECTION_APPLIED: return UINT64_C(1) << (code-64u);
        default: return 0u;
    }
}
/* Logical subscription IDs are independent of the G1 transport code. */
#define TF1_LUA_EVENT_CAPACITY 128u
static inline uint64_t tf1_lua_logical_event_bit(unsigned code) {
    return code>0u && code<TF1_LUA_EVENT_CAPACITY
        ? UINT64_C(1) << (code & 63u) : 0u;
}
/* Relative to the controller of the resolving card effect; never a fixed player index. */
#define TF1_LUA_PLAYER_SELF 0u
#define TF1_LUA_PLAYER_OPPONENT 1u
typedef struct Tf1LuaNativeOperation {
    uint16_t op;
    uint16_t argument;
    uint16_t player;
    int16_t value; /* signed native counter delta; zero for operations without a value */
} Tf1LuaNativeOperation;
typedef struct Tf1LuaNativeProgram {
    uint16_t card_id;
    uint8_t group;
    uint8_t count;
    uint8_t runtime_mode; /* 0 compiled plan; 1 worker Lua callback (opt-in) */
    uint8_t on_kind; /* legacy family summary for Group-1 wiring */
    uint64_t event_mask; /* logical IDs 1–63 */
    uint64_t extended_event_mask; /* logical IDs 64–127 */
    uint8_t observe_normal; /* 0/SELF legacy; OTHER and ANY require native observer */
    uint8_t observe_flip; /* 5G10.67: independently scoped Flip observer */
    uint8_t observe_special; /* 5G10.67: separately scoped Special observer */
    Tf1SpellCost cost; /* static precompiled cost, if any */
    uint8_t dynamic_cost; /* cost(ctx) runs on worker at native slot2 */
    uint8_t dynamic_condition; /* condition(ctx) evaluated by the same slot2 query */
    uint8_t dynamic_target; /* target(ctx) declares a target, 1 field card in v1 */
    Tf1LuaNativeOperation operations[TF1_LUA_NATIVE_MAX_OPERATIONS];
    uint8_t off_field_zone; /* 0 legacy; static own Hand/GY/Deck/Banished, exactly one native CardRef */
    uint8_t off_field_kind; /* appended: 0 any (legacy), 1 native monster, 2 Spell, 3 Trap, 4 nonfield Spell, 5 Field Spell */
    uint8_t native_procedure; /* standalone native/typed phased procedure; 0 legacy */
} Tf1LuaNativeProgram;
static inline unsigned tf1_lua_native_offfield_zone(const Tf1LuaNativeProgram *p) {
    return p && p->off_field_kind<=5u &&
        ((!p->native_procedure && p->runtime_mode) ||
         (!p->runtime_mode && p->off_field_zone==TF1_ZONE_DECK &&
          ((p->native_procedure==TF1_LUA_PROCEDURE_SET_DECK_SPELL_AND_SHUFFLE && p->off_field_kind==4u) ||
           ((p->native_procedure==TF1_LUA_PROCEDURE_SPECIAL_SUMMON_DECK_AND_SHUFFLE ||
             p->native_procedure==TF1_LUA_PROCEDURE_SPECIAL_SUMMON_DECK_FACEDOWN_AND_SHUFFLE) && p->off_field_kind==1u)))) && !p->on_kind && !p->dynamic_target &&
        !p->dynamic_cost && p->cost.kind==TF1_SPELL_COST_NONE &&
        (p->group==0u || p->group==3u) &&
        (p->off_field_zone==TF1_ZONE_HAND || p->off_field_zone==TF1_ZONE_GRAVEYARD ||
         p->off_field_zone==TF1_ZONE_DECK ||
         (p->off_field_zone==TF1_ZONE_BANISHED && !p->off_field_kind))
        ? p->off_field_zone : 0u;
}
static inline int tf1_lua_native_has_exact_event(const Tf1LuaNativeProgram *p, unsigned code) {
    uint64_t bit=tf1_lua_logical_event_bit(code);
    return p && bit && ((code<64u ? p->event_mask : p->extended_event_mask)&bit)!=0u;
}
/* Every source of producer subscriptions and native feasibility MUST use the
 * same exact-event predicate. Legacy C-only fixtures set on_kind but not mask. */
static inline int tf1_lua_native_subscribes(const Tf1LuaNativeProgram *p, unsigned code) {
    uint64_t bit=tf1_lua_native_event_bit(code);
    if (!p || !p->on_kind || p->on_kind>TF1_LUA_ON_MAX) return 0;
    if (p->event_mask || p->extended_event_mask)
        return tf1_lua_native_has_exact_event(p,code) ||
               (tf1_lua_native_is_atk_penalty_event(code) &&
                tf1_lua_native_has_exact_event(p,TF1_NATIVE_EVENT_ATK_PENALTY_APPLIED));
    if (!bit || code>=64u) return 0;
    if (code==TF1_NATIVE_EVENT_STANDBY_PHASE)
        return (p->on_kind&TF1_LUA_ON_STANDBY_PHASE)!=0u;
    if (code==TF1_NATIVE_EVENT_END_PHASE)
        return (p->on_kind&TF1_LUA_ON_END_PHASE)!=0u;
    if (tf1_lua_native_event_bit(code)&TF1_LUA_EVENT_MASK_BATTLE)
        return (p->on_kind&TF1_LUA_ON_BATTLE)!=0u;
    if (code==TF1_NATIVE_EVENT_COUNTERS_CLEARED_ON_SET || code==TF1_NATIVE_EVENT_COUNTERS_CHANGED || code==TF1_NATIVE_EVENT_DRAW_REDIRECTED_TO_FUSION_DECK || code==TF1_NATIVE_EVENT_DRAW_REQUEST_ADMITTED || code==TF1_NATIVE_EVENT_DRAW_SHORTFALL || code==TF1_NATIVE_EVENT_FIELD_DEPARTURE_COMMITTED || code==TF1_NATIVE_EVENT_BANISHED_DEPARTURE || code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED || tf1_lua_native_is_phase_transition_event(code) || code==TF1_NATIVE_EVENT_TURN_CHANGED || tf1_lua_native_is_hidden_zone_change(code) || tf1_lua_native_is_summon_attempt(code) || tf1_lua_native_is_chain_link_event(code) || code==TF1_NATIVE_EVENT_DIAMOND_DUDE_PROXY_REQUESTED || code==TF1_NATIVE_EVENT_HAND_EFFECT_REQUEST_ADMITTED || code==TF1_NATIVE_EVENT_DECK_SHUFFLED || code==TF1_NATIVE_EVENT_BATTLE_DAMAGE_PENDING || code==TF1_NATIVE_EVENT_DAMAGE_CALCULATION || code==TF1_NATIVE_EVENT_BATTLE_STEP || code==TF1_NATIVE_EVENT_RELATION_ESTABLISHED || code==TF1_NATIVE_EVENT_CARD_BANISHED || code==TF1_NATIVE_EVENT_HAND_DISCARD || code==TF1_NATIVE_EVENT_ADDED_TO_HAND || code==TF1_NATIVE_EVENT_SPELL_TRAP_SET || code==TF1_NATIVE_EVENT_MAIN_PHASE_END_FINAL || code==TF1_NATIVE_EVENT_DRAW_PHASE || code==TF1_NATIVE_EVENT_MAIN_PHASE_END_EARLY || code==TF1_NATIVE_EVENT_BATTLE_PHASE_END || code==TF1_NATIVE_EVENT_LP_GAINED || code==TF1_NATIVE_EVENT_EFFECT_DAMAGE || code==TF1_NATIVE_EVENT_BATTLE_DAMAGE || code==TF1_NATIVE_EVENT_MONSTER_TURNED_DOWN || code==TF1_NATIVE_EVENT_BATTLE_REVEAL_REQUESTED || code==TF1_NATIVE_EVENT_FORCED_ACTIVATION_REQUESTED || code==TF1_NATIVE_EVENT_SPELL_TRAP_REQUEST_ADMITTED || code==TF1_NATIVE_EVENT_CONTROL_CHANGED || code==TF1_NATIVE_EVENT_ATTACK_NEGATED || code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_BUFFERED || code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_RETURNED || code==TF1_NATIVE_EVENT_MONSTER_SET || code==TF1_NATIVE_EVENT_MONSTER_REVEALED || code==TF1_NATIVE_EVENT_POSITION_CHANGED || code==TF1_NATIVE_EVENT_DRAW || code==TF1_NATIVE_EVENT_DESTRUCTION_REQUESTED || code==TF1_NATIVE_EVENT_FIELD_DEPARTURE || code==TF1_NATIVE_EVENT_DECK_MILLED || code==TF1_NATIVE_EVENT_SENT_TO_GRAVEYARD) return 0;
    return (p->on_kind&TF1_LUA_ON_MONSTER_SUMMONED)!=0u;
}
/* 0: not mapped/ambiguous; 1: unambiguous original group; no assumptions about activations. */
int tf1_lua_native_original_group(uint16_t card_id, unsigned *group);
unsigned tf1_lua_native_program_count(void);
const Tf1LuaNativeProgram *tf1_lua_native_program_at(unsigned index);
const Tf1LuaNativeProgram *tf1_lua_native_program_find(uint16_t card_id);
#if defined(TF1_LUA_NATIVE_SELECTION) && defined(TF1_LUA_RUNTIME_CTX)
/* Separate native multi-zone topology; never field slot1 or worker candidates. */
int tf1_lua_native_offfield_check(Tf1EffectContext *,int);
int tf1_lua_native_offfield_select(Tf1EffectContext *,Tf1EffectContext *);
#endif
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
enum { TF1_LUA_CHAIN_CARD_SPELL=1, TF1_LUA_CHAIN_CARD_TRAP=2 };
typedef struct Tf1LuaRuntimeSnapshot {
    uint16_t card_id;
    uint16_t controller;
    uint16_t opponent;
    uint16_t phase; /* TF1_LUA_RUNTIME_{RESOLVE,COST} */
    uint16_t source_event; /* native packed event: only code is exposed */
    uint16_t logical_event; /* zero uses the native wire code */
    uint16_t source_serial; /* native effect-source serial, valid range 0..511 */
    uint8_t event_subject_kind; /* 0 unknown, 1 effect source, 2 physical subject, 3 player only */
    uint8_t event_subject_player;
    uint8_t event_rewrite_defender_buffer;
    uint8_t event_battle_flag_enabled;
    uint8_t event_previous_player;
    uint8_t event_position_defense;
    uint8_t event_destination_player;
    uint8_t event_destruction_marked;
    uint8_t event_destination_zone;
    uint8_t event_banishment_scheduled;
    uint8_t event_face_up;
    uint8_t event_main_phase;
    uint8_t event_chain_card_category;
    uint8_t event_hand_source_player;
    uint8_t event_hand_source_zone;
    uint8_t event_hand_from_field;
    uint8_t event_hand_from_battle_buffer;
    uint8_t event_source_spell_trap_zone;
    uint8_t event_tribute_from_hand;
    uint8_t event_tribute_for_normal_summon;
    uint8_t event_tribute_for_ritual;
    uint8_t event_tribute_for_valkyrion;
    uint8_t event_summon_by_valkyrion;
    uint8_t event_summon_by_ritual;
    uint8_t event_summon_by_fusion;
    uint8_t event_summon_by_revival;
    uint8_t event_summon_from_deck;
    uint8_t event_summon_from_banished;
    uint16_t event_copied_spell_id;
    uint8_t event_tribute_count; /* count + 1, zero means unavailable */
    uint8_t event_next_battle_stage;
    uint8_t event_fusion_material_count;
    uint8_t event_deck_count;
    uint8_t event_graveyard_count;
    uint8_t event_reverse_deck_counts[2];
    uint8_t event_deck_reverse_flag;
    uint16_t event_coin_bits;
    uint8_t event_coin_count,event_coin_requested,event_die_value;
    uint16_t event_damage_amount;
    int32_t event_previous_lp;
    uint16_t event_assigned_lp;
    uint8_t event_field_slot_mask;
    uint8_t event_previous_index,event_zone_index;
    uint16_t event_missing_count;
    int16_t event_counter_delta;
    uint16_t event_counter_channel;
    uint16_t event_counters_cleared;
    uint8_t event_field_position;
    uint8_t event_counter_increased;
    uint16_t event_draw_count;
    uint16_t event_subject_card_id;
    uint16_t event_relation_source_id;
    uint16_t event_relation_source_serial;
    uint8_t event_relation_source_player;
    uint8_t event_relation_source_position;
    uint8_t event_relation_class;
    uint8_t event_removed_relation_classes;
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
