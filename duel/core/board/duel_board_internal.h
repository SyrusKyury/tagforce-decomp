/* What the files of this directory share. Not an interface: include duel_board.h instead.
 *
 * duel_board.c          setup, turn, actions, attacks, submission, invariants
 * duel_board_query.c    what holds now: places, facts, continuous effects, filters
 * duel_board_moves.c    every change to life points and to the place of a card, and its events
 * duel_board_summon.c   ordinary, set, flip and direct summons, materials
 * duel_board_chain.c    activations, costs, targets, responses, triggers
 * duel_board_resolve.c  the operations of a resolving link
 *
 * Functions with a StepContext run inside a step: they return 0 on failure and the caller rolls
 * the whole step back. The others only read.
 */
#ifndef DUEL_BOARD_INTERNAL_H
#define DUEL_BOARD_INTERNAL_H

#include "../execution/fault/duel_fault.h"
#include "../rules/windows/duel_windows.h"
#include "../summon/denied/duel_denied.h"
#include "duel_board.h"

/* duel_board_query.c */

/* Walks the face-up cards of the field whose continuous effects hold. Start with zeros. */
typedef struct BoardFieldCursor {
    uint32_t next;
    uint8_t side;
    InstanceId card;
} BoardFieldCursor;

ZoneId board_side_zone(uint8_t side, ZoneKind kind);
int board_current_ref(const DuelBoard *board, InstanceId card, CardRef *out);
int board_facts(const DuelSessionState *s, InstanceId card, CardFacts *out);
int board_is_at(const DuelBoard *board, InstanceId card, ZoneId zone);
int board_in_hand(const DuelBoard *board, uint8_t side, InstanceId card);
/* 1 and the zone when the card is in a monster, Spell and Trap, or field zone. */
int board_on_field(const DuelBoard *board, InstanceId card, ZoneId *at);
uint32_t board_free_slots(const DuelBoard *board, uint8_t side, ZoneKind kind);
/* First free slot of a slot zone, or its capacity when it is full. */
uint32_t board_free_slot(const DuelBoard *board, ZoneId zone);
int board_next_active(const DuelSessionState *s, BoardFieldCursor *cursor, CardFacts *facts);
/* Whether the effects of the card with these facts leave the monster `card` alone. */
int board_is_immune(const DuelSessionState *s, InstanceId card, const CardFacts *source);

/* duel_board_moves.c */
int board_emit(StepContext *ctx, JournalKind kind, uint8_t actor, uint32_t v0, uint32_t v1);
int board_finish(DuelBoard *board, StepContext *ctx, uint8_t winner, BoardFinish reason);
/* The turn limit: the side with more life points wins. The two totals must differ. */
int board_finish_by_life_points(DuelBoard *board, StepContext *ctx);
int board_lose_life_points(DuelBoard *board, StepContext *ctx, uint8_t side, uint32_t amount);
int board_gain_life_points(DuelBoard *board, StepContext *ctx, uint8_t side, uint32_t amount);
/* The active seat of `side` draws the top card. An empty deck loses the duel. */
int board_draw(DuelBoard *board, StepContext *ctx, uint8_t side);
/* Fisher-Yates over the deck of a seat, one recorded draw per swap. */
int board_shuffle(DuelBoard *board, StepContext *ctx, uint8_t seat);
/* Sends a card to the `dest` zone of its owner as a new incarnation, after replacements, and tells
 * the triggers. Equip cards of a monster that leaves are destroyed. `causes` is a CAUSE_* set. */
int board_move_card(DuelSessionState *s, StepContext *ctx, InstanceId card, ZoneKind dest,
                    uint32_t causes, int destroyed);
/* Puts a card on a free slot of the field as a new incarnation, face up in attack position. */
int board_put_on_field(DuelBoard *board, InstanceId card, ZoneId zone, CardRef *out);
/* Turns a face-down monster up. */
int board_turn_up(DuelSessionState *s, StepContext *ctx, InstanceId card, uint32_t causes);
/* Puts the triggers that wait for this event in the queue of the next window. `card` is 0 for an
 * event about no card; `side` is the side of the card or the turn player. */
int board_raise(DuelSessionState *s, EventKind kind, uint32_t causes, InstanceId card,
                uint8_t side);

/* duel_board_chain.c */
int board_condition_holds(const DuelSessionState *s, const CardFacts *facts, InstanceId card,
                          uint8_t effect, uint8_t side, InstanceId event_card, uint8_t event_side);
int board_can_set(const DuelSessionState *s, uint8_t side, InstanceId card);
int board_set_card(DuelSessionState *s, StepContext *ctx, uint8_t side, InstanceId card);
int board_can_activate(const DuelSessionState *s, uint8_t side, InstanceId card, uint32_t effect);
int board_begin_activation(DuelSessionState *s, uint8_t side, InstanceId card, uint8_t effect);
/* Whether `card` may be a card of `choice` for `side` now, asked by `source`. */
int board_is_candidate(const DuelSessionState *s, uint8_t side, InstanceId source,
                       const EffectChoice *choice, InstanceId card);
void board_declare(const DuelBoard *board, InstanceId card, DeclaredTarget *out);
/* Whether `action` answers the open question; for every question except BOARD_ASK_ACTION. */
int board_answer_legal(const DuelSessionState *s, const Action *action);
int board_apply_answer(DuelSessionState *s, StepContext *ctx, const Action *action);
/* Opens a window for responses about `card` of `side`: the turn player is asked first. */
int board_open_window(DuelBoard *board, BoardWindow window, uint8_t side, InstanceId card);
/* 1 while an activation, a trigger, a chain or a window has to be handled before the phase. */
int board_chain_busy(const DuelBoard *board);
int board_chain_step(DuelSessionState *s, StepContext *ctx, RuleOutput *out);
/* Issues a decision for the seat that plays for `side`. */
int board_ask(DuelSessionState *s, RuleOutput *out, BoardQuestion question, uint8_t side);
/* Settles one missing choice: takes the card when there is no alternative, otherwise asks. Returns
 * 0 on failure; `*none` is 1 when there are fewer than `missing` cards to choose from. */
int board_select(DuelSessionState *s, RuleOutput *out, BoardQuestion question, uint8_t side,
                 uint32_t missing, int *none);
int board_chain_invariant_holds(const DuelBoard *board);

/* duel_board_resolve.c */
/* One step of a resolving chain: a choice, or the whole newest link. */
int board_resolve_step(DuelSessionState *s, StepContext *ctx, RuleOutput *out);
/* Whether the operations of a plan have something to act on. */
int board_ops_possible(const DuelSessionState *s, uint8_t side, InstanceId card,
                       const EffectPlan *plan);

/* duel_board_summon.c */
int board_can_summon(const DuelSessionState *s, uint8_t side, InstanceId card, uint32_t slots);
/* BOARD_ACTION_SUMMON or BOARD_ACTION_SET_MONSTER, tributing the monsters on `slots`. */
int board_ordinary_summon(DuelSessionState *s, StepContext *ctx, uint8_t side, InstanceId card,
                          uint32_t slots, int face_down);
int board_can_change_position(const DuelSessionState *s, uint8_t side, InstanceId card);
int board_change_position(DuelSessionState *s, StepContext *ctx, uint8_t side, InstanceId card);
/* A monster that an effect puts on the field of `side` in attack position. Without room it stays
 * where it is. */
int board_special_summon(DuelSessionState *s, StepContext *ctx, uint8_t side, InstanceId card,
                         uint32_t link);
/* Whether a monster may be special summoned by an effect that ignores no condition. */
int board_may_be_special_summoned(const DuelSessionState *s, InstanceId card);
/* Whether the materials for this summon can be paid and the monster will have room. */
int board_summon_possible(const DuelSessionState *s, BoardSummonKind kind, uint8_t side,
                          InstanceId monster);
int board_can_special(const DuelSessionState *s, uint8_t side, InstanceId card);
int board_begin_summon(DuelBoard *board, BoardSummonKind kind, uint8_t side, InstanceId monster);
int board_can_use_material(const DuelSessionState *s, InstanceId card);
/* One step of the open summon: the next material, or the summon itself. `link` is the chain link
 * that makes it, 0 for a direct summon. */
int board_summon_step(DuelSessionState *s, StepContext *ctx, RuleOutput *out, uint32_t link);

/* duel_board.c */
/* The attack goes on after its window closed. */
int board_resolve_attack(DuelSessionState *s, StepContext *ctx);

#endif
