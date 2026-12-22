#include "duel_board.h"

#include <stddef.h>
#include <string.h>

#include "../rules/battle/duel_battle.h"
#include "../state/stale/duel_stale.h"
#include "../status/recompute/duel_recompute.h"
#include "../summon/denied/duel_denied.h"
#include "duel_board_internal.h"

/* The two phase enumerations describe the same phases; the summon rules count from 1 so that 0 is
 * never a phase. */
_Static_assert((int)PHASE_DRAW + 1 == (int)ORD_PHASE_DRAW &&
                   (int)PHASE_STANDBY + 1 == (int)ORD_PHASE_STANDBY &&
                   (int)PHASE_MAIN1 + 1 == (int)ORD_PHASE_MAIN1 &&
                   (int)PHASE_BATTLE + 1 == (int)ORD_PHASE_BATTLE &&
                   (int)PHASE_MAIN2 + 1 == (int)ORD_PHASE_MAIN2 &&
                   (int)PHASE_END + 1 == (int)ORD_PHASE_END,
               "turn phases and summon phases must stay in step");

/* An action whose legality has been established, with the references it needs. */
typedef struct CheckedAction {
    uint16_t kind;
    uint8_t side;
    InstanceId card; /* summoned card or attacker */
    uint32_t level;
    uint32_t tribute_count;
    InstanceId tribute[ORD_SLOTS];
    InstanceId target; /* zero = direct attack */
    uint32_t target_slot;
} CheckedAction;

typedef struct ActionStep {
    DuelSessionState *session;
    const CheckedAction *action;
} ActionStep;

typedef struct BattleValues {
    const DuelSessionState *session;
    const Battle *battle;
} BattleValues;

uint8_t board_active_seat(const DuelBoard *board, uint8_t side) {
    /* duel_tag_slot: [starting side][side][turn & 3], with the first turn as 0. */
    static const uint8_t SEAT[2][2][4] = {{{0u, 0u, 2u, 2u}, {3u, 1u, 1u, 3u}},
                                          {{2u, 0u, 0u, 2u}, {1u, 1u, 3u, 3u}}};
    if (board == NULL || side >= BOARD_SIDES) {
        return TEAMS_NONE;
    }
    if (board->layout.player_count != 4u) {
        return side;
    }
    return SEAT[board->first_side & 1u][side][(board->turn.turn - 1u) & 3u];
}

ZoneId board_zone(const DuelBoard *board, uint8_t seat, ZoneKind kind) {
    ZoneId zone = {TEAMS_NONE, (uint8_t)kind};
    TeamId side = {0u};
    if (board == NULL || teams_team_of(&board->layout, (PlayerId){seat}, &side) != TEAMS_OK) {
        return zone;
    }
    int belongs_to_seat = kind == ZONE_HAND || kind == ZONE_DECK || kind == ZONE_EXTRA;
    zone.player = belongs_to_seat ? seat : side.value;
    return zone;
}

/* The slot of `card` in the monster zone of `side`; ORD_SLOTS when it is not there. */
static uint32_t monster_slot(const DuelBoard *board, uint8_t side, InstanceId card) {
    for (uint32_t slot = 0u; slot < ORD_SLOTS; slot++) {
        InstanceId at = {0u};
        if (zones_at(&board->zones, board_side_zone(side, ZONE_MONSTER), slot, &at) == ZONES_OK &&
            at.value == card.value) {
            return slot;
        }
    }
    return ORD_SLOTS;
}

static int fire_time(DuelBoard *board, TimeEventKind kind) {
    TimeEvent event = {kind, board->turn.turn, board->turn.player, board->turn.phase};
    TimeResult result;
    return time_fire(&board->schedule, &board->statuses, &event, &result) == TIME_OK;
}

/* In a Tag duel the other partner takes over at the start of every turn of a side after its first.
 */
static int announce_partner(DuelBoard *board, StepContext *ctx) {
    if (board->layout.player_count != 4u || board->turn.turn <= BOARD_SIDES) {
        return 1;
    }
    uint8_t now = board_active_seat(board, board->turn.player);
    uint8_t before =
        (uint8_t)((now + BOARD_SIDES) % board->layout.player_count); /* seats 0,2 and 1,3 */
    return board_emit(ctx, JOURNAL_KIND_PARTNER, now, board->turn.turn, before);
}

static int enter_phase(DuelBoard *board, StepContext *ctx) {
    TurnState *turn = &board->turn;
    if (turn->phase == PHASE_DRAW) {
        ordinary_new_turn(&board->ordinary, turn->player);
    }
    board->ordinary.phase = (OrdPhase)(turn->phase + 1u);
    board->phase_entered = 1u;
    if (!board_emit(ctx, JOURNAL_KIND_PHASE, turn->player, turn->turn,
                    turn->phase | ((uint32_t)turn->player << 8)) ||
        !fire_time(board, TIME_PHASE_ENTER)) {
        return 0;
    }
    return turn->phase != PHASE_DRAW ||
           (announce_partner(board, ctx) && board_draw(board, ctx, turn->player));
}

static int close_turn(DuelBoard *board, StepContext *ctx) {
    TurnState *turn = &board->turn;
    if (!fire_time(board, TIME_TURN_CLOSE)) {
        return 0;
    }
    if (turn->turn >= turn->max_turns && board->lp[0] != board->lp[1]) {
        return board_finish_by_life_points(board, ctx);
    }
    turn->turn += 1u;
    turn->player = (uint8_t)(1u - turn->player);
    turn->phase = PHASE_DRAW;
    board->phase_entered = 0u;
    return 1;
}

static int phase_asks(uint8_t phase) {
    return phase == PHASE_MAIN1 || phase == PHASE_BATTLE || phase == PHASE_MAIN2;
}

/* One step: go on with an activation, trigger, chain or window; otherwise enter a phase, ask for an
 * action, or leave a phase that asks nothing. */
static int run_phase(DuelSessionState *s, StepContext *ctx, RuleOutput *out) {
    DuelBoard *board = &s->board;
    out->next = RULE_CONTINUE;
    if (board_chain_busy(board)) {
        if (!board_chain_step(s, ctx, out)) {
            return 0;
        }
    } else if (!board->phase_entered) {
        if (!enter_phase(board, ctx)) {
            return 0;
        }
    } else if (phase_asks(board->turn.phase)) {
        if (!board_ask(s, out, BOARD_ASK_ACTION, board->turn.player)) {
            return 0;
        }
    } else if (board->turn.phase == PHASE_END) {
        if (!close_turn(board, ctx)) {
            return 0;
        }
    } else {
        board->turn.phase = (uint8_t)(board->turn.phase + 1u);
        board->phase_entered = 0u;
    }
    if (board->finish != BOARD_RUNNING) {
        out->next = RULE_FINISHED;
    }
    return 1;
}

static StepResult phase_rule(StepContext *ctx, RuleOutput *out) {
    DuelSessionState *s = (DuelSessionState *)ctx->user;
    memcpy(&s->undo, &s->board, sizeof s->undo);
    if (run_phase(s, ctx, out)) {
        return STEP_DONE;
    }
    memcpy(&s->board, &s->undo, sizeof s->board);
    return STEP_FAULT;
}

BoardStatus board_advance(DuelSessionState *s) {
    if (s == NULL || s->catalog.facts == NULL) {
        return BOARD_INVALID_ARGUMENT;
    }
    if (s->faulted) {
        return BOARD_FAULT;
    }
    if (s->board.finish != BOARD_RUNNING) {
        return BOARD_FINISHED;
    }
    for (;;) {
        switch (duel_advance(&s->core, &s->rng, phase_rule, s, 64u, NULL)) {
        case ADVANCE_DECISION_PENDING:
            return BOARD_WAITING;
        case ADVANCE_FINISHED:
            return BOARD_FINISHED;
        case ADVANCE_YIELDED:
            break; /* every turn either asks a question or ends, and turns are bounded */
        default:
            return s->core.journal.committed + BOARD_EVENT_ROOM > JOURNAL_CAPACITY ? BOARD_LIMIT
                                                                                   : BOARD_FAULT;
        }
    }
}

static int check_summon(const DuelSessionState *s, const Action *action, CheckedAction *out) {
    const DuelBoard *board = &s->board;
    uint8_t seat = board_active_seat(board, out->side);
    ZoneId hand = board_zone(board, seat, ZONE_HAND);
    ZoneId at = {0u, 0u};
    CardFacts facts;
    OrdinaryDecision verdict;
    out->card.value = action->param[0];
    if (action->param[1] >= (1u << ORD_SLOTS) ||
        zones_locate(&board->zones, out->card, &at) != ZONES_OK || at.kind != hand.kind ||
        at.player != hand.player || !board_facts(s, out->card, &facts) || !facts.is_monster ||
        facts.special_only) {
        return 0;
    }
    for (uint32_t slot = 0u; slot < ORD_SLOTS; slot++) {
        if ((action->param[1] >> slot & 1u) == 0u) {
            continue;
        }
        if (zones_at(&board->zones, board_side_zone(out->side, ZONE_MONSTER), slot,
                     &out->tribute[out->tribute_count]) != ZONES_OK) {
            return 0;
        }
        out->tribute_count++;
    }
    out->level = facts.level;
    uint32_t free_slots =
        ORD_SLOTS - zones_count(&board->zones, board_side_zone(out->side, ZONE_MONSTER));
    return board->summons.count < HISTORY_MAX &&
           ordinary_check(&board->ordinary, out->side, out->level, out->tribute_count, free_slots,
                          &verdict) == ORD_ALLOWED;
}

static int check_attack(const DuelSessionState *s, const Action *action, CheckedAction *out) {
    const DuelBoard *board = &s->board;
    uint8_t defender = (uint8_t)(1u - out->side);
    out->card.value = action->param[0];
    out->target.value = action->param[1];
    if (board->turn.phase != PHASE_BATTLE || board->turn.turn < 2u || out->card.value == 0u ||
        monster_slot(board, out->side, out->card) == ORD_SLOTS ||
        board->attacked_turn[out->card.value - 1u] == board->turn.turn ||
        board->in_defense[out->card.value - 1u]) {
        return 0;
    }
    if (out->target.value == 0u) {
        return zones_count(&board->zones, board_side_zone(defender, ZONE_MONSTER)) == 0u;
    }
    out->target_slot = monster_slot(board, defender, out->target);
    return out->target_slot != ORD_SLOTS;
}

/* Pure: decides legality and collects what the application needs. */
static int check_action(const DuelSessionState *s, const Action *action, CheckedAction *out) {
    memset(out, 0, sizeof *out);
    out->kind = action->kind;
    out->side = s->board.turn.player;
    out->card.value = action->param[0];
    if (s->board.fx.question != BOARD_ASK_ACTION) {
        return board_answer_legal(s, action);
    }
    switch (action->kind) {
    case BOARD_ACTION_SUMMON:
    case BOARD_ACTION_SUMMON_DEFENSE:
        return check_summon(s, action, out);
    case BOARD_ACTION_ATTACK:
        return check_attack(s, action, out);
    case BOARD_ACTION_SET:
        return action->param[1] == 0u &&
               (s->board.turn.phase == PHASE_MAIN1 || s->board.turn.phase == PHASE_MAIN2) &&
               board_can_set(s, out->side, out->card);
    case BOARD_ACTION_ACTIVATE:
        return action->param[1] == 0u && board_can_activate(s, out->side, out->card);
    case BOARD_ACTION_NEXT_PHASE:
    case BOARD_ACTION_END_TURN:
        return action->param[0] == 0u && action->param[1] == 0u;
    default:
        return 0;
    }
}

int board_action_legal(const DuelSessionState *s, const Action *action) {
    CheckedAction checked;
    return s != NULL && action != NULL && s->catalog.facts != NULL && !s->faulted &&
           s->board.finish == BOARD_RUNNING && s->core.pending.active &&
           check_action(s, action, &checked);
}

static int apply_summon(DuelSessionState *s, StepContext *ctx, const CheckedAction *action) {
    DuelBoard *board = &s->board;
    SummonAttempt attempt;
    OrdinaryDecision verdict;
    CardRef summoned;
    uint32_t free_slots =
        ORD_SLOTS - zones_count(&board->zones, board_side_zone(action->side, ZONE_MONSTER));
    if (ordinary_commit(&board->ordinary, action->side, action->level, action->tribute_count,
                        free_slots, &verdict) != ORD_ALLOWED ||
        attempt_init(&attempt, verdict.window) != ATT_OK) {
        return 0;
    }
    for (uint32_t i = 0u; i < action->tribute_count; i++) {
        if (!board_move_card(s, ctx, action->tribute[i], ZONE_GRAVEYARD, CAUSE_RULE, 0)) {
            return 0;
        }
    }
    uint32_t slot = board_free_slot(board, board_side_zone(action->side, ZONE_MONSTER));
    if (action->kind == BOARD_ACTION_SUMMON_DEFENSE) {
        board->in_defense[action->card.value - 1u] = 1u;
        if (!board_emit(ctx, JOURNAL_KIND_POSITION, action->side, action->card.value, 2u)) {
            return 0;
        }
    }
    return attempt_pay(&attempt, action->tribute_count) == ATT_OK &&
           stale_leave_and_return(&board->ids, &board->zones, action->card,
                                  board_side_zone(action->side, ZONE_MONSTER), slot,
                                  &summoned) == STALE_OK &&
           attempt_complete(&attempt) == ATT_OK &&
           history_record(&board->summons, ctx->journal, &attempt, summoned.instance.value,
                          summoned.incarnation.value, action->side, ORIGIN_DIRECT,
                          0u) == HISTORY_OK &&
           board_raise(s, EV_SUMMONED, CAUSE_RULE, action->card, action->side) &&
           board_open_window(board, BOARD_WINDOW_SUMMON, action->side, action->card);
}

/* BattleReadFn: the effective ATK of the attacker, and the ATK or DEF of the target by its
 * position. */
static int read_battle_values(void *user, int32_t *attacker_atk, int32_t *target_value) {
    const BattleValues *values = (const BattleValues *)user;
    const DuelSessionState *s = values->session;
    CardFacts facts;
    Effective effective;
    if (!board_facts(s, values->battle->attacker.instance, &facts) ||
        status_effective(&s->board.statuses, values->battle->attacker, STATUS_ATK, facts.atk,
                         &effective) != RECOMPUTE_OK) {
        return 1;
    }
    *attacker_atk = effective.value;
    *target_value = 0;
    if (values->battle->mode == TARGET_DIRECT) {
        return 0;
    }
    CardRef target = values->battle->target.target[0].held;
    int defends = values->battle->mode == TARGET_DEFENSE;
    if (!board_facts(s, target.instance, &facts) ||
        status_effective(&s->board.statuses, target, defends ? STATUS_DEF : STATUS_ATK,
                         defends ? facts.def : facts.atk, &effective) != RECOMPUTE_OK) {
        return 1;
    }
    *target_value = effective.value;
    return 0;
}

/* Declares the attack and opens the window for responses. */
static int apply_attack(DuelBoard *board, StepContext *ctx, const CheckedAction *action) {
    BoardChain *fx = &board->fx;
    memset(&fx->attack_target, 0, sizeof fx->attack_target);
    fx->attack_slot = action->target_slot;
    board->attacked_turn[action->card.value - 1u] = board->turn.turn;
    return (action->target.value == 0u ||
            board_current_ref(board, action->target, &fx->attack_target)) &&
           board_emit(ctx, JOURNAL_KIND_ATTACK, action->side, action->card.value,
                      action->target.value) &&
           board_open_window(board, BOARD_WINDOW_ATTACK, action->side, action->card);
}

/* Damage first, then the destroyed monsters; nobody leaves when the damage ended the duel. */
static int apply_outcome(DuelSessionState *s, StepContext *ctx, const Battle *battle) {
    DamageOutcome outcome;
    if (battle_result(battle, &outcome) != BATTLE_OK ||
        !board_lose_life_points(&s->board, ctx, outcome.damaged_player, outcome.damage)) {
        return 0;
    }
    if (s->board.finish != BOARD_RUNNING) {
        return 1;
    }
    return (!outcome.attacker_destroyed ||
            board_move_card(s, ctx, battle->attacker.instance, ZONE_GRAVEYARD, CAUSE_BATTLE, 1)) &&
           (!outcome.target_destroyed ||
            board_move_card(s, ctx, battle->target.target[0].held.instance, ZONE_GRAVEYARD,
                            CAUSE_BATTLE, 1));
}

int board_resolve_attack(DuelSessionState *s, StepContext *ctx) {
    DuelBoard *board = &s->board;
    const BoardChain *fx = &board->fx;
    CardRef target = fx->attack_target;
    uint8_t defender = (uint8_t)(1u - fx->window_side);
    TargetMode mode = TARGET_DIRECT;
    if (target.instance.value != 0u) {
        mode = board->in_defense[target.instance.value - 1u] ? TARGET_DEFENSE : TARGET_ATTACK;
    } else if (zones_count(&board->zones, board_side_zone(defender, ZONE_MONSTER)) != 0u) {
        mode = TARGET_ATTACK; /* a monster appeared in front of a direct attack */
    }
    if (mode != TARGET_DIRECT && target.instance.value == 0u) {
        board->attacked_turn[fx->window_card.instance.value - 1u] = 0u;
        return 1;
    }
    Battle battle;
    if (battle_declare(&battle, fx->window_card, fx->window_side, defender, mode, target,
                       board_side_zone(defender, ZONE_MONSTER), fx->attack_slot) != BATTLE_OK) {
        return 0;
    }
    switch (battle_begin_damage(&battle, &board->ids, &board->zones)) {
    case BATTLE_OK:
        break;
    case BATTLE_CANCELLED:
        return 1; /* the attacker left */
    case BATTLE_TARGET_GONE:
        board->attacked_turn[fx->window_card.instance.value - 1u] = 0u; /* it may attack again */
        return 1;
    default:
        return 0;
    }
    BattleValues values = {s, &battle};
    while (battle.state == B_DAMAGE) {
        if (battle_confirm(&battle, &board->ids, &board->zones) != BATTLE_OK ||
            battle_step(&battle, read_battle_values, &values) != BATTLE_OK) {
            return 0;
        }
    }
    return apply_outcome(s, ctx, &battle);
}

static int apply_action(DuelSessionState *s, StepContext *ctx, const CheckedAction *action) {
    DuelBoard *board = &s->board;
    if (board->fx.question != BOARD_ASK_ACTION) {
        Action answer = {action->kind, {action->card.value, 0u}};
        return board_apply_answer(s, ctx, &answer);
    }
    switch (action->kind) {
    case BOARD_ACTION_SUMMON:
    case BOARD_ACTION_SUMMON_DEFENSE:
        return apply_summon(s, ctx, action);
    case BOARD_ACTION_ATTACK:
        return apply_attack(board, ctx, action);
    case BOARD_ACTION_SET:
        return board_set_card(s, ctx, action->side, action->card);
    case BOARD_ACTION_ACTIVATE:
        return board_begin_activation(s, action->side, action->card, 0);
    case BOARD_ACTION_NEXT_PHASE:
        board->turn.phase = (uint8_t)(board->turn.phase + 1u);
        board->phase_entered = 0u;
        return 1;
    case BOARD_ACTION_END_TURN:
        board->turn.phase = PHASE_END;
        board->phase_entered = 0u;
        return 1;
    default:
        return 0;
    }
}

static StepResult action_step(StepContext *ctx) {
    ActionStep *step = (ActionStep *)ctx->user;
    DuelSessionState *s = step->session;
    memcpy(&s->undo, &s->board, sizeof s->undo);
    if (apply_action(s, ctx, step->action)) {
        return STEP_DONE;
    }
    memcpy(&s->board, &s->undo, sizeof s->board);
    return STEP_FAULT;
}

BoardStatus board_submit(DuelSessionState *s, const SubmittedDecision *who, const Action *action) {
    CheckedAction checked;
    if (s == NULL || who == NULL || action == NULL || s->catalog.facts == NULL) {
        return BOARD_INVALID_ARGUMENT;
    }
    if (s->faulted) {
        return BOARD_FAULT;
    }
    if (s->board.finish != BOARD_RUNNING) {
        return BOARD_FINISHED;
    }
    if (validate_submission(&s->core.pending, who) != VALIDATE_OK) {
        return BOARD_STALE;
    }
    if (!check_action(s, action, &checked)) {
        return BOARD_ILLEGAL;
    }
    if (s->core.journal.committed + BOARD_EVENT_ROOM > JOURNAL_CAPACITY) {
        return BOARD_LIMIT;
    }
    if (duel_submit(&s->core, who, action, NULL) != SUBMIT_OK) {
        return BOARD_LIMIT;
    }
    ActionStep step = {s, &checked};
    if (duel_step_run(&s->rng, &s->core.journal, action_step, &step, 0u) != STEP_DONE) {
        s->faulted =
            1u; /* the decision is already final, so there is no earlier state to offer again */
        return BOARD_FAULT;
    }
    return BOARD_OK;
}

static int is_pile(uint8_t kind) {
    return kind < (uint8_t)ZONE_KIND_COUNT && !zones_is_slot_zone((ZoneKind)kind);
}

int board_card_valid(const CardFacts *facts) {
    if (facts->redirects && (!facts->is_monster || facts->redirect_who > EFFECT_BOTH ||
                             facts->redirect_from == facts->redirect_to ||
                             !is_pile(facts->redirect_from) || !is_pile(facts->redirect_to))) {
        return 0;
    }
    return effect_plan_valid(&facts->effect, facts->is_monster);
}

static BoardStatus create_deck(DuelSessionState *s, uint8_t seat, const BoardDeck *deck) {
    DuelBoard *board = &s->board;
    ZoneId zone = board_zone(board, seat, ZONE_DECK);
    for (uint32_t i = 0u; i < deck->count; i++) {
        CardRef card;
        CardFacts facts;
        if (ids_instance_create(&board->ids, (DefinitionId){deck->definitions[i]}, &card) !=
            IDS_OK) {
            return BOARD_LIMIT;
        }
        if (!board_facts(s, card.instance, &facts) || !board_card_valid(&facts)) {
            return BOARD_UNKNOWN_CARD;
        }
        board->owner_seat[card.instance.value - 1u] = seat;
        if (zones_place(&board->zones, card.instance, zone, i) != ZONES_OK) {
            return BOARD_LIMIT;
        }
    }
    return BOARD_OK;
}

/* Fisher-Yates over the pile, one recorded draw per swap. */
static int shuffle_deck(DuelBoard *board, StepContext *ctx, uint8_t seat) {
    ZoneId deck = board_zone(board, seat, ZONE_DECK);
    for (uint32_t last = zones_count(&board->zones, deck); last > 1u; last--) {
        uint32_t pick = 0u;
        InstanceId card = {0u};
        if (step_draw(ctx, last, &pick) != STEP_DONE ||
            zones_at(&board->zones, deck, pick, &card) != ZONES_OK ||
            zones_move(&board->zones, card, deck, zones_count(&board->zones, deck) - 1u) !=
                ZONES_OK) {
            return 0;
        }
    }
    return 1;
}

typedef struct OpeningStep {
    DuelBoard *board;
    uint32_t hand;
} OpeningStep;

static StepResult opening_step(StepContext *ctx) {
    const OpeningStep *opening = (const OpeningStep *)ctx->user;
    DuelBoard *board = opening->board;
    for (uint8_t seat = 0u; seat < board->layout.player_count; seat++) {
        if (!shuffle_deck(board, ctx, seat)) {
            return STEP_FAULT;
        }
        ZoneId deck = board_zone(board, seat, ZONE_DECK);
        ZoneId hand = board_zone(board, seat, ZONE_HAND);
        for (uint32_t i = 0u; i < opening->hand; i++) {
            uint32_t left = zones_count(&board->zones, deck);
            InstanceId card = {0u};
            if (left == 0u || zones_at(&board->zones, deck, left - 1u, &card) != ZONES_OK ||
                zones_move(&board->zones, card, hand, i) != ZONES_OK ||
                !board_emit(ctx, JOURNAL_KIND_DRAW, seat, card.value, left - 1u)) {
                return STEP_FAULT;
            }
        }
    }
    return STEP_DONE;
}

BoardStatus board_start(DuelSessionState *s, const BoardSetup *setup, const CardCatalog *catalog) {
    if (s == NULL || setup == NULL || catalog == NULL || catalog->facts == NULL ||
        (setup->seat_count != 2u && setup->seat_count != 4u) || setup->first_side >= BOARD_SIDES ||
        setup->life_points < 1 || setup->life_points > BOARD_LP_MAX || setup->max_turns == 0u) {
        return BOARD_INVALID_ARGUMENT;
    }
    for (uint8_t seat = 0u; seat < setup->seat_count; seat++) {
        const BoardDeck *deck = &setup->deck[seat];
        if (deck->definitions == NULL || deck->count == 0u || deck->count > ZONES_PILE_CAPACITY ||
            deck->count < setup->opening_hand) {
            return BOARD_INVALID_ARGUMENT;
        }
    }
    memset(s, 0, sizeof *s);
    core_init(&s->core);
    s->catalog = *catalog;
    DuelBoard *board = &s->board;
    ids_registry_init(&board->ids);
    if (rng_init(&s->rng, setup->seed) != RNG_OK ||
        teams_layout_init(&board->layout, setup->seat_count) != TEAMS_OK ||
        zones_init(&board->zones, setup->seat_count) != ZONES_OK) {
        return BOARD_FAULT;
    }
    idseq_init(&board->decisions);
    history_init(&board->summons);
    status_init(&board->statuses);
    sched_init(&board->schedule);
    book_init(&board->effects);
    chain_init(&board->fx.chain);
    turn_state_init(&board->turn, setup->max_turns);
    ordinary_new_turn(&board->ordinary, setup->first_side);
    board->first_side = setup->first_side;
    board->turn.player = setup->first_side;
    board->winner = BOARD_NOBODY;
    board->lp[0] = setup->life_points;
    board->lp[1] = setup->life_points;
    for (uint8_t seat = 0u; seat < setup->seat_count; seat++) {
        BoardStatus made = create_deck(s, seat, &setup->deck[seat]);
        if (made != BOARD_OK) {
            return made;
        }
    }
    OpeningStep opening = {board, setup->opening_hand};
    return duel_step_run(&s->rng, &s->core.journal, opening_step, &opening, 0u) == STEP_DONE
               ? BOARD_OK
               : BOARD_FAULT;
}

static int on_field(const DuelBoard *board, uint32_t id, ZoneKind kind) {
    ZoneId at = {0u, 0u};
    return zones_locate(&board->zones, (InstanceId){id}, &at) == ZONES_OK &&
           at.kind == (uint8_t)kind;
}

/* Field zones and graveyards belong to the two sides: the same zones of seats 2 and 3 stay empty.
 */
static int shared_zones_hold(const DuelBoard *board) {
    for (uint8_t seat = BOARD_SIDES; seat < board->layout.player_count; seat++) {
        for (uint8_t kind = 0u; kind < (uint8_t)ZONE_KIND_COUNT; kind++) {
            ZoneId zone = {seat, kind};
            if (board_zone(board, seat, (ZoneKind)kind).player != seat &&
                zones_count(&board->zones, zone) != 0u) {
                return 0;
            }
        }
    }
    return 1;
}

/* The open question fits the state it is asked in. */
static int question_holds(const DuelBoard *board) {
    const BoardChain *fx = &board->fx;
    switch (fx->question) {
    case BOARD_ASK_ACTION:
        return board->phase_entered && phase_asks(board->turn.phase) && !board_chain_busy(board) &&
               fx->asked_side == board->turn.player;
    case BOARD_ASK_RESPONSE:
        return !fx->act.active && fx->queue_count == 0u && fx->asked_side == fx->priority &&
               (fx->chain.state == CHAIN_BUILDING || fx->window != BOARD_WINDOW_NONE);
    case BOARD_ASK_TRIGGER:
        return !fx->act.active && fx->queue_count > 0u;
    case BOARD_ASK_TARGET:
    case BOARD_ASK_DISCARD:
        return fx->act.active != 0u && fx->asked_side == fx->act.side;
    case BOARD_ASK_ORDER:
        return !fx->act.active && fx->waiting_count > 0u && fx->chain.state == CHAIN_IDLE;
    default:
        return 0;
    }
}

int board_invariant_holds(const DuelSessionState *s) {
    if (s == NULL) {
        return 0;
    }
    const DuelBoard *board = &s->board;
    if ((board->layout.player_count != 2u && board->layout.player_count != 4u) ||
        board->zones.player_count != board->layout.player_count ||
        board->first_side >= BOARD_SIDES || board->turn.player >= BOARD_SIDES ||
        board->turn.phase >= PHASE_COUNT || board->turn.turn == 0u ||
        (board->turn.turn > board->turn.max_turns && board->finish == BOARD_RUNNING &&
         board->lp[0] != board->lp[1]) ||
        board->finish > BOARD_TURN_LIMIT || board->winner > BOARD_NOBODY ||
        !zones_invariant_holds(&board->zones) || !shared_zones_hold(board)) {
        return 0;
    }
    int new_turn = board->turn.phase == PHASE_DRAW &&
                   !board->phase_entered; /* the summon state follows on phase entry */
    if (board->turn.player != ((board->first_side + board->turn.turn - 1u) & 1u) ||
        (!new_turn && board->ordinary.turn_player != board->turn.player)) {
        return 0;
    }
    for (uint32_t side = 0u; side < BOARD_SIDES; side++) {
        int lost = board->lp[side] == 0;
        if (board->lp[side] < 0 || board->lp[side] > BOARD_LP_MAX ||
            (lost && board->finish != BOARD_WON_BY_LIFE_POINTS)) {
            return 0;
        }
    }
    for (uint32_t id = 1u; id <= IDS_MAX_INSTANCES; id++) {
        int exists = id <= board->ids.count;
        if (board->zones.placed[id] && !exists) {
            return 0;
        }
        if (exists && (board->owner_seat[id - 1u] >= board->layout.player_count ||
                       board->attacked_turn[id - 1u] > board->turn.turn ||
                       (board->in_defense[id - 1u] && !on_field(board, id, ZONE_MONSTER)) ||
                       (board->face_down[id - 1u] && !on_field(board, id, ZONE_SPELL_TRAP)) ||
                       board->set_turn[id - 1u] > board->turn.turn ||
                       board->used_turn[id - 1u] > board->turn.turn)) {
            return 0;
        }
    }
    if (!board_chain_invariant_holds(board)) {
        return 0;
    }
    return !s->core.pending.active ||
           (board->finish == BOARD_RUNNING && question_holds(board) &&
            s->core.pending.actor.value == board_active_seat(board, board->fx.asked_side) &&
            s->core.pending.id.value == board->decisions.last);
}
