#ifndef TF1_CHAIN_H
#define TF1_CHAIN_H
#include "tf1_api.h"
/* Native context classification, not registration or admission. These names
 * distinguish queued events, phase windows and synthetic execution paths. */
typedef enum Tf1EffectEvent {
    TF1_EVENT_MANUAL_OR_UNSPECIFIED = 0x00,
    TF1_EVENT_DRAW_PHASE = 0x01,
    TF1_EVENT_STANDBY_PHASE = 0x02,
    TF1_EVENT_MAIN_PHASE_END_EARLY = 0x03,
    TF1_EVENT_MAIN_PHASE_END_FINAL = 0x04,
    TF1_EVENT_END_PHASE = 0x05,
    TF1_EVENT_NORMAL_SUMMON_SUCCESS = 0x06,
    TF1_EVENT_FLIP_SUMMON_SUCCESS = 0x07,
    TF1_EVENT_SPECIAL_SUMMON_SUCCESS = 0x08,
    TF1_EVENT_MONSTER_SET_OR_TURNED_DOWN = 0x09,
    TF1_EVENT_SPELL_TRAP_SET = 0x0A,
    TF1_EVENT_BATTLE_POSITION_CHANGED = 0x0B,
    TF1_EVENT_MONSTER_REVEALED = 0x0C,
    TF1_EVENT_DAMAGE_CALCULATION = 0x0D,
    TF1_EVENT_BATTLE_DAMAGE_PENDING = 0x0E,
    TF1_EVENT_BATTLE_DAMAGE_APPLIED = 0x0F,
    TF1_EVENT_EFFECT_DAMAGE_APPLIED = 0x10,
    TF1_EVENT_LIFEPOINTS_GAINED = 0x11,
    TF1_EVENT_ATTACK_DECLARED = 0x12,
    TF1_EVENT_BATTLE_STEP = 0x13,
    TF1_EVENT_DAMAGE_STEP_STARTED = 0x14,
    TF1_EVENT_BATTLE_REVEAL_PROCESSING = 0x15,
    TF1_EVENT_BATTLE_DESTROYED_AND_SENT = 0x16,
    TF1_EVENT_BATTLE_PHASE_ENDING = 0x17,
    TF1_EVENT_RELATION_ESTABLISHED = 0x18,
    TF1_EVENT_CARD_DRAWN = 0x19,
    TF1_EVENT_CARD_ADDED_TO_HAND = 0x1A,
    TF1_EVENT_CARD_LEFT_FIELD = 0x1B,
    TF1_EVENT_DECK_TO_GRAVEYARD = 0x1C,
    TF1_EVENT_DISCARDED = 0x1D,
    TF1_EVENT_SENT_TO_GRAVEYARD = 0x1E,
    TF1_EVENT_NORMAL_SUMMON_ATTEMPT = 0x1F,
    TF1_EVENT_FLIP_SUMMON_ATTEMPT = 0x20,
    TF1_EVENT_SPECIAL_SUMMON_ATTEMPT = 0x21,
    TF1_EVENT_FORCED_ACTIVATION = 0x22,
    TF1_EVENT_DIAMOND_DUDE_PROXY = 0x23,
    TF1_EVENT_DECK_REEVALUATION = 0x24
} Tf1EffectEvent;
int condition_effect_event(const Tf1EffectContext *context, Tf1EffectEvent event);
int condition_effect_is_negated(const Tf1EffectContext *context);
int condition_effect_is_terminal(const Tf1EffectContext *context);
typedef enum Tf1ResponseSource {
    TF1_RESPONSE_SOURCE_SPELL = 1,
    TF1_RESPONSE_SOURCE_TRAP = 2,
    TF1_RESPONSE_SOURCE_SPELL_OR_TRAP = 3
} Tf1ResponseSource;
/* Borrowed native context, valid only during the current feasibility call.
 * Other query encodings, empty/corrupt chain or non-member pointers => NULL. */
const Tf1EffectContext *tf1_get_response_context(int query_argument);
/* Active native records only, excluding pending events. Count returns -1
 * when unavailable/corrupt and 0 for an empty active array. Index is storage
 * order, not a promised resolution order. Borrowed records must not be saved
 * across callbacks or native commands that can change the chain. */
int get_active_chain_count(void);
const Tf1EffectContext *get_active_chain_context(unsigned index);
/* Common leading checks of native counter family, with a semantic source
 * class filter. Does not implement cost, speed/timing, subtype or per-card
 * rules; these must still be enforced by admission and authored conditions. */
int condition_native_counter_response(const Tf1EffectContext *context,
    int query_argument, Tf1ResponseSource source);
/* Call from resolve and propagate this native lifecycle result unchanged.
 * Invalid/missing/terminal previous context or unavailable engine => completed
 * no-op. Does not establish a legal counter/chain activation window. */
int tf1_resolve_negate_and_destroy_previous(Tf1EffectContext *context,
    Tf1EffectContext *previous);
#endif
