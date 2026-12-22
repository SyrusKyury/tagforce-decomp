#ifndef TF1_API_H
#define TF1_API_H

#include <stdint.h>

#include "tf1_effect.h"

typedef struct Tf1Target {
    uint8_t player;
    uint8_t position;
} Tf1Target;


typedef enum Tf1OffFieldZone {
    TF1_ZONE_HAND = 0x0B,
    TF1_ZONE_FUSION_DECK = 0x0C,
    TF1_ZONE_DECK = 0x0D,
    TF1_ZONE_GRAVEYARD = 0x0E,
    TF1_ZONE_BANISHED = 0x0F
} Tf1OffFieldZone;

typedef enum Tf1SpecialSummonAuthorization {
    TF1_SPECIAL_SUMMON_STANDARD_EFFECT = 0,
    TF1_SPECIAL_SUMMON_IGNORE_SUMMONING_CONDITIONS = 1
} Tf1SpecialSummonAuthorization;

typedef int (*Tf1CardPredicate)(uint16_t card_id);

typedef struct Tf1OffFieldCard {
    uint16_t card_id;
    uint8_t player;
    uint8_t zone;
    uint16_t index;
    uint16_t reserved;
    uint32_t identity;
} Tf1OffFieldCard;

typedef enum Tf1Status {
    TF1_STATUS_OK = 0,
    TF1_STATUS_INVALID_ARGUMENT = -1,
    TF1_STATUS_ENGINE_UNAVAILABLE = -2,
    TF1_STATUS_TARGET_UNAVAILABLE = -3
} Tf1Status;

enum {
    TF1_PLAYER_FIRST = 0,
    TF1_PLAYER_SECOND = 1,
    TF1_INVALID_PLAYER = -1
};

/** True only for the two native player identifiers. */
int condition_is_valid_player(int player);
/** Returns the other player, or TF1_INVALID_PLAYER. */
int get_opponent(int player);
/** Returns the player (0 or 1) that controls the effect source. */
int get_effect_controller(const Tf1EffectContext *context);
/** Returns the opponent of the effect controller. */
int get_effect_opponent(const Tf1EffectContext *context);
/** Returns the ID of the card that owns this effect. */
uint16_t get_effect_card_id(const Tf1EffectContext *context);
/** Returns the native event code carried by this invocation. */
int get_effect_event_code(const Tf1EffectContext *context);
/** Returns the source card's runtime identity serial. */
int get_source_runtime_serial(const Tf1EffectContext *context);
/** Returns how many persistent CardRef operands the context contains. */
unsigned get_selected_card_count(const Tf1EffectContext *context);
/** Returns a player's current Life Points, or -1 if unavailable. */
int get_lifepoints(int player);
/** Returns the activating player's current Life Points. */
int get_effect_controller_lifepoints(const Tf1EffectContext *context);
/** Returns the card ID in a monster-zone position, or 0 if unavailable. */
uint16_t get_field_card_id(int player, int position);
/* Includes Spell/Trap/Field positions5..10; old Monster-only getter unchanged. */
uint16_t get_field_card_id_in_any_zone(int player,int position);
typedef enum Tf1FaceState {
    TF1_FACE_STATE_UNKNOWN = -1,
    TF1_FACE_STATE_DOWN = 0,
    TF1_FACE_STATE_UP = 1
} Tf1FaceState;
/* Live instance state for all 11 field positions; empty/invalid => UNKNOWN. */
Tf1FaceState get_field_face_state(int player, int position);

/** Base CARD_Prop queries routed through libduel_eng's imported getters. */
int get_card_base_type(uint16_t card_id);
int get_card_base_attribute(uint16_t card_id);
int get_card_base_level(uint16_t card_id);
int get_card_icon(uint16_t card_id);
int get_card_kind(uint16_t card_id);
/** Returns base ATK, or -1 for the native unknown/? sentinel. */
int get_card_base_atk(uint16_t card_id);
/** Returns base DEF, or -1 for the native unknown/? sentinel. */
int get_card_base_def(uint16_t card_id);
int condition_card_is_monster(uint16_t card_id);

/**
 * Adds every card in one physical off-field collection that passes predicate
 * to TF1's native candidate list. Intended for a card-owned enumerator.
 */
unsigned candidates_add_from_zone(
    int source_player, Tf1OffFieldZone zone, Tf1CardPredicate predicate
);
/**
 * Same enumeration, additionally applying the semantic Special Summon
 * authorization profile. STANDARD_EFFECT keeps native card/zone legality;
 * IGNORE_SUMMONING_CONDITIONS keeps global capacity/permission gates but
 * deliberately bypasses ordinary card-specific summon authorization.
 */
unsigned candidates_add_special_summon_from_zone(
    int destination_player,
    int source_player,
    Tf1OffFieldZone zone,
    Tf1CardPredicate predicate,
    Tf1SpecialSummonAuthorization authorization
);
/** Global Monster-Zone capacity + player-wide Special Summon permission. */
int condition_can_special_summon_to_player(int player);

/** True when the controller can discard exactly count cards as a cost. */
int condition_can_discard(const Tf1EffectContext *context, unsigned count);
/**
 * Feasibility result for a discard cost, including TF1's activation-proxy
 * query. Use this from Tf1Effect.check_feasibility.
 */
int condition_discard_cost_is_feasible(
    const Tf1EffectContext *context,
    unsigned count
);
/** True when the controller can pay amount LP; TF1 requires LP > amount. */
int condition_can_pay_lifepoints(
    const Tf1EffectContext *context,
    unsigned amount
);
/** Feasibility wrapper for a fixed LP activation cost. */
int condition_lifepoint_cost_is_feasible(
    const Tf1EffectContext *context,
    unsigned amount
);
/** True when at least count controller monsters can be Released. */
int condition_can_release(
    const Tf1EffectContext *context,
    unsigned count
);
/** Feasibility wrapper for an exact-N Release activation cost. */
int condition_release_cost_is_feasible(
    const Tf1EffectContext *context,
    unsigned count
);
/** Uses the current card's registered off-field enumerator. */
int condition_has_off_field_candidates(
    const Tf1EffectContext *context,
    unsigned minimum_count
);
/** Native feasibility wrapper for this card's registered candidate enumerator. */
int condition_off_field_selection_is_feasible(
    Tf1EffectContext *context,
    int query_argument
);
/** True for an occupied Monster Zone passing TF1's common effect gates. */
int condition_is_targetable_monster(
    Tf1EffectContext *context,
    int player,
    int position
);
/** True when the field candidate is a monster this effect may destroy. */
int condition_is_destroyable_monster(
    Tf1EffectContext *context,
    int player,
    int position
);
/** True when player identifies the opponent of this effect's controller. */
int condition_is_opponent(
    const Tf1EffectContext *context,
    int player
);
/** True for an occupied opponent Monster Zone legal for destruction. */
int condition_is_opponent_destroyable_monster(
    Tf1EffectContext *context,
    int player,
    int position
);
/** Opponent-only composition of condition_is_targetable_monster. */
int condition_is_opponent_targetable_monster(
    Tf1EffectContext *context,
    int player,
    int position
);
/** Re-runs this effect's accept_candidate callback during resolution. */
int condition_target_still_accepted(
    Tf1EffectContext *context,
    Tf1Target target
);

/** Opens TF1's discard-as-cost selector. Positive means stage complete. */
int cost_discard(Tf1EffectContext *context, unsigned count);
/** Pays a fixed Life Point cost through TF1's cost command path. */
int cost_pay_lifepoints(Tf1EffectContext *context, unsigned amount);
/** Selects and Releases exactly count controller monsters as a cost. */
int cost_release(Tf1EffectContext *context, unsigned count);
/** Selects and persists one field target accepted by accept_candidate. */
int select_target(
    Tf1EffectContext *current,
    Tf1EffectContext *previous
);
/** Runs the current card's registered multi-zone list selector. */
int select_off_field_cards(
    Tf1EffectContext *current,
    Tf1EffectContext *previous
);
/** Reads a persisted off-field physical identity; zero means unavailable. */
uint32_t get_selected_card_identity(
    Tf1EffectContext *context,
    unsigned index
);
/** Resolves a persisted off-field identity to its current owner/zone/index. */
Tf1Status get_selected_off_field_card(
    Tf1EffectContext *context,
    unsigned index,
    Tf1OffFieldCard *card
);
/** Same as above, but fails if the card has left expected_zone. */
Tf1Status get_selected_off_field_card_in_zone(
    Tf1EffectContext *context,
    unsigned index,
    Tf1OffFieldZone expected_zone,
    Tf1OffFieldCard *card
);
/** Recovers a previously persisted field target by operand index. */
Tf1Status get_selected_target(
    Tf1EffectContext *context,
    unsigned index,
    Tf1Target *target
);
/** Recovers a target and then re-runs accept_candidate on its live position. */
Tf1Status get_revalidated_target(
    Tf1EffectContext *context,
    unsigned index,
    Tf1Target *target
);
/** Draws count cards for an explicit player through the native engine. */
Tf1Status effect_draw_for_player(int player, unsigned count);
/** Draws count cards for the controller of the current effect. */
Tf1Status effect_draw(Tf1EffectContext *context, unsigned count);
/** Gives amount Life Points to an explicit player. */
Tf1Status effect_gain_lifepoints_for_player(int player, unsigned amount);
/** Gives amount Life Points to the controller of the current effect. */
Tf1Status effect_gain_lifepoints(
    Tf1EffectContext *context,
    unsigned amount
);
/** Destroys a legal field target using TF1's native movement semantics. */
Tf1Status effect_destroy(
    Tf1EffectContext *context,
    Tf1Target target
);
/** Banishes a field target. This is not destruction. */
Tf1Status effect_banish(Tf1EffectContext *context, Tf1Target target);
/** Returns a field target to its owner's Hand. */
Tf1Status effect_return_to_hand(
    Tf1EffectContext *context,
    Tf1Target target
);
/** Returns a field target to the default/top Deck path. */
Tf1Status effect_return_to_deck_top(
    Tf1EffectContext *context,
    Tf1Target target
);
/** Returns a field target to the bottom of the Deck. */
Tf1Status effect_return_to_deck_bottom(
    Tf1EffectContext *context,
    Tf1Target target
);
/** Sends a field target to the Graveyard without destruction semantics. */
Tf1Status effect_send_to_graveyard(
    Tf1EffectContext *context,
    Tf1Target target
);

/** Moves a selected Deck/GY/Banished card to its owner's Hand. */
Tf1Status effect_move_selected_to_hand(
    Tf1EffectContext *context,
    unsigned operand_index,
    Tf1OffFieldZone expected_source_zone
);
/**
 * Special Summons one selected off-field monster to the effect controller's
 * field using TF1's ordinary native position policy.
 */
Tf1Status effect_special_summon_selected(
    Tf1EffectContext *context,
    unsigned operand_index,
    Tf1OffFieldZone expected_source_zone,
    Tf1SpecialSummonAuthorization authorization
);

/* Recover the actual physical source in an off-field zone, without adding a
 * selected operand. Checks runtime serial, card ID, live zone and descriptor.
 * A moved/replaced source is rejected. Outputs unchanged on failure. */
Tf1Status get_effect_source_off_field(Tf1EffectContext *,Tf1OffFieldZone,Tf1OffFieldCard *);
Tf1Status effect_return_source_from_graveyard_to_hand(Tf1EffectContext *);
/* Ordinary native authorization, fixed face-down Defense position. Native
 * Apprentice Magician path219D8(player,descriptor,face0,defense1,flags0).
 * Not a Normal Set, not an ignore-conditions summon. */
Tf1Status effect_special_summon_selected_facedown(Tf1EffectContext *,unsigned,Tf1OffFieldZone);

typedef enum Tf1SelectionCardinality {TF1_SELECT_EXACT=0,TF1_SELECT_UP_TO=1} Tf1SelectionCardinality;
/* Current new backend supports count2 for EXACT/UP_TO. Other counts reject
 * explicitly; legacy select_off_field_cards retains single selection. */
int select_off_field_cards_with_cardinality(Tf1EffectContext *,Tf1EffectContext *,Tf1SelectionCardinality,unsigned count);
#endif
