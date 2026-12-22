#ifndef TF1_DECK_TOOLS_H
#define TF1_DECK_TOOLS_H
#include "tf1_api.h"
/* Native mill helper including native destination replacements. Count1..65535;
 * fewer remaining cards are handled natively; OK means dispatched. */
Tf1Status effect_mill_top_deck(Tf1EffectContext *,int player,unsigned count);
/* Read-only bounded native zone count; -1 unavailable/corrupt/unsupported. */
int get_off_field_zone_count(int player,Tf1OffFieldZone zone);
/* Enumerate only the first count cards, before filtering (not count matches). */
unsigned candidates_add_top_deck(int player,unsigned count,Tf1CardPredicate);
/* Standalone resolve callback helper, propagate return unchanged. Native
 * reorder UI for top1..32; requires matching card-owned prefix enumeration.
 * No stored borrowed pointers; scope restores native selector call sites. */
int tf1_resolve_reorder_top_deck(Tf1EffectContext *,unsigned count);
Tf1Status effect_discard_selected_hand(Tf1EffectContext *,unsigned operand);
Tf1Status effect_shuffle_selected_hand_into_deck(Tf1EffectContext *,unsigned operand);
Tf1Status effect_banish_selected_graveyard(Tf1EffectContext *,unsigned operand);
/* Native GY identity move, then shuffle owner Deck; replacement outcomes
 * are not certified by OK. Fusion monsters retain native Fusion Deck routing. */
Tf1Status effect_shuffle_selected_graveyard_into_deck(Tf1EffectContext *,unsigned operand);
/* Exact top-Deck activation cost; rejects insufficient Deck, unlike effect mill.
 * Call once in prepare_cost. Returns1 when queued,0 when infeasible. */
int condition_can_mill_top_deck_cost(Tf1EffectContext *,unsigned count);
int cost_mill_top_deck(Tf1EffectContext *,unsigned count);
/* Explicit banish-top payment; old BEFF4 behavior is retained under this name. */
int cost_banish_top_deck(Tf1EffectContext *,unsigned count);
/* Selected Deck physical identity -> face-down banished. No Capsule delayed
 * return is installed. OK means command dispatched; native replacements apply. */
Tf1Status effect_banish_selected_deck_facedown(Tf1EffectContext *,unsigned operand);
/* Fusion Deck -> GY, physical selected copy. Does not mark a proper Summon. */
Tf1Status effect_send_selected_fusion_deck_to_graveyard(Tf1EffectContext *,unsigned operand);
/* Own selected Deck monster -> opponent field, face-up Defense. Standard
 * effect authorization is checked for the actual destination player. */
Tf1Status effect_special_summon_selected_deck_to_opponent(Tf1EffectContext *,unsigned operand);
/* Level Conversion Lab policy6361, exact Level1..12 on selected Hand monster
 * until native class1 cleanup. Bound to serial, not card name or Hand index. */
Tf1Status effect_set_selected_hand_level_until_end_turn(Tf1EffectContext *,unsigned operand,unsigned level);
/* Selected Hand -> face-down banished; native command33 source11 flag0x80. */
Tf1Status effect_banish_selected_hand_facedown(Tf1EffectContext *,unsigned operand);
/* Source physical GY copy -> own field face-down Defense, standard revival
 * gate. No selection or proper-Summon history bypass. */
Tf1Status effect_revive_source_facedown(Tf1EffectContext *);
/* Metamorphosis-style Special Summon, NOT a proper Fusion Summon; ignores
 * card summoning conditions but retains player/capacity gates. */
Tf1Status effect_special_summon_selected_fusion_deck(Tf1EffectContext *,unsigned operand);
/* Own selected non-Field Spell from Deck -> first free S/T zone face-down.
 * Caller shuffles after yielding. Does not inherit Ancient Gear Drill's lock. */
Tf1Status effect_set_selected_deck_spell(Tf1EffectContext *,unsigned operand);
int condition_has_free_spell_trap_zone(int player);
/* Native name equivalence (FC148), first matching own Deck copy -> Hand.
 * Caller shuffles after yielding; no selection/borrowed pointer retained. */
Tf1Status effect_add_named_deck_card_to_hand(Tf1EffectContext *,uint16_t name);
int condition_card_is_spell(uint16_t card_id);
int condition_card_is_nonfield_spell(uint16_t card_id);
/* Native equivalent-name count; -1 invalid/unavailable. No enumeration/UI. */
int get_named_card_count_in_zone(int player,Tf1OffFieldZone,uint16_t name);
Tf1Status effect_special_summon_source_hand_facedown(Tf1EffectContext *);
#endif
