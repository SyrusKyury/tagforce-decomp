/* What the files of this directory share. Not an interface: include duel_board.h instead.
 *
 * duel_board.c        setup, turn, summons, attacks, submission, invariants
 * duel_board_moves.c  every change to life points and to the place of a card, and its events
 * duel_board_chain.c  activations, costs, targets, responses, resolution, triggers
 *
 * Functions with a StepContext run inside a step: they return 0 on failure and the caller rolls
 * the whole step back. The others only read.
 */
#ifndef DUEL_BOARD_INTERNAL_H
#define DUEL_BOARD_INTERNAL_H

#include "../execution/fault/duel_fault.h"
#include "../rules/windows/duel_windows.h"
#include "duel_board.h"

/* duel_board_moves.c */
ZoneId board_side_zone(uint8_t side, ZoneKind kind);
int board_current_ref(const DuelBoard *board, InstanceId card, CardRef *out);
int board_facts(const DuelSessionState *s, InstanceId card, CardFacts *out);
/* First free slot of a slot zone, or its capacity when it is full. */
uint32_t board_free_slot(const DuelBoard *board, ZoneId zone);
int board_emit(StepContext *ctx, JournalKind kind, uint8_t actor, uint32_t v0, uint32_t v1);
int board_finish(DuelBoard *board, StepContext *ctx, uint8_t winner, BoardFinish reason);
/* The turn limit: the side with more life points wins. The two totals must differ. */
int board_finish_by_life_points(DuelBoard *board, StepContext *ctx);
int board_lose_life_points(DuelBoard *board, StepContext *ctx, uint8_t side, uint32_t amount);
int board_gain_life_points(DuelBoard *board, StepContext *ctx, uint8_t side, uint32_t amount);
/* The active seat of `side` draws the top card. An empty deck loses the duel. */
int board_draw(DuelBoard *board, StepContext *ctx, uint8_t side);
/* Sends a card to the `dest` zone of its owner as a new incarnation, after replacements, and tells
 * the triggers. `causes` is a CAUSE_* set. */
int board_move_card(DuelSessionState *s, StepContext *ctx, InstanceId card, ZoneKind dest,
                    uint32_t causes, int destroyed);
/* Puts the triggers that wait for this event in the queue of the next window. */
int board_raise(DuelSessionState *s, EventKind kind, uint32_t causes, InstanceId card,
                uint8_t player);

/* duel_board_chain.c */
int board_can_set(const DuelSessionState *s, uint8_t side, InstanceId card);
int board_set_card(DuelSessionState *s, StepContext *ctx, uint8_t side, InstanceId card);
/* Whether `action` answers the open question; for every question except BOARD_ASK_ACTION. */
int board_answer_legal(const DuelSessionState *s, const Action *action);
int board_apply_answer(DuelSessionState *s, StepContext *ctx, const Action *action);
int board_can_activate(const DuelSessionState *s, uint8_t side, InstanceId card);
int board_begin_activation(DuelSessionState *s, uint8_t side, InstanceId card, int trigger);
/* Opens a window for responses about `card` of `side`: the turn player is asked first. */
int board_open_window(DuelBoard *board, BoardWindow window, uint8_t side, InstanceId card);
/* 1 while an activation, a trigger, a chain or a window has to be handled before the phase. */
int board_chain_busy(const DuelBoard *board);
int board_chain_step(DuelSessionState *s, StepContext *ctx, RuleOutput *out);
/* Issues a decision for the seat that plays for `side`. */
int board_ask(DuelSessionState *s, RuleOutput *out, BoardQuestion question, uint8_t side);
int board_chain_invariant_holds(const DuelBoard *board);

/* duel_board.c */
/* The attack goes on after its window closed. */
int board_resolve_attack(DuelSessionState *s, StepContext *ctx);
/* The facts of a card that need no board: effect plan and replacement. */
int board_card_valid(const CardFacts *facts);

#endif
