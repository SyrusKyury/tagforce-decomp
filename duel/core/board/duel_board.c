#include "duel_board.h"

#include <stddef.h>
#include <string.h>

#include "../rules/battle/duel_battle.h"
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

typedef struct ActionStep {
    DuelSessionState *session;
    const Action *action;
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

static int enter_phase(DuelSessionState *s, StepContext *ctx) {
    DuelBoard *board = &s->board;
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
    if (turn->phase == PHASE_DRAW &&
        (!announce_partner(board, ctx) || !board_draw(board, ctx, turn->player))) {
        return 0;
    }
    return board->finish != BOARD_RUNNING ||
           board_raise(s, EV_PHASE_STARTED, CAUSE_RULE, (InstanceId){0u}, turn->player);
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
        if (!enter_phase(s, ctx)) {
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

static int check_attack(const DuelSessionState *s, const Action *action) {
    const DuelBoard *board = &s->board;
    uint8_t side = board->turn.player;
    uint8_t defender = (uint8_t)(1u - side);
    InstanceId card = {action->param[0]};
    InstanceId target = {action->param[1]};
    if (board->turn.phase != PHASE_BATTLE || board->turn.turn < 2u || card.value == 0u ||
        monster_slot(board, side, card) == ORD_SLOTS) {
        return 0;
    }
    uint32_t i = card.value - 1u;
    uint32_t passives = board_passives(s, card);
    uint32_t allowed = (passives & EFFECT_PASSIVE_TWO_ATTACKS) != 0u ? 2u : 1u;
    if (board->in_defense[i] || (passives & EFFECT_PASSIVE_CANNOT_ATTACK) != 0u ||
        (board->attacked_turn[i] == board->turn.turn && board->attacks[i] >= allowed)) {
        return 0;
    }
    if (target.value == 0u) {
        return zones_count(&board->zones, board_side_zone(defender, ZONE_MONSTER)) == 0u ||
               (passives & EFFECT_PASSIVE_DIRECT_ATTACK) != 0u;
    }
    return monster_slot(board, defender, target) != ORD_SLOTS;
}

/* Pure: whether the rules allow the action now. */
static int check_action(const DuelSessionState *s, const Action *action) {
    const DuelBoard *board = &s->board;
    uint8_t side = board->turn.player;
    InstanceId card = {action->param[0]};
    int plain = action->param[1] == 0u;
    int main = board->turn.phase == PHASE_MAIN1 || board->turn.phase == PHASE_MAIN2;
    if (board->fx.question != BOARD_ASK_ACTION) {
        return board_answer_legal(s, action);
    }
    switch (action->kind) {
    case BOARD_ACTION_SUMMON:
    case BOARD_ACTION_SET_MONSTER:
        return board_can_summon(s, side, card, action->param[1]);
    case BOARD_ACTION_ATTACK:
        return check_attack(s, action);
    case BOARD_ACTION_SET:
        return plain && main && board_can_set(s, side, card);
    case BOARD_ACTION_ACTIVATE:
        return board_can_activate(s, side, card, action->param[1]);
    case BOARD_ACTION_POSITION:
        return plain && board_can_change_position(s, side, card);
    case BOARD_ACTION_SPECIAL:
        return plain && board_can_special(s, side, card);
    case BOARD_ACTION_NEXT_PHASE:
    case BOARD_ACTION_END_TURN:
        return card.value == 0u && plain;
    default:
        return 0;
    }
}

int board_action_legal(const DuelSessionState *s, const Action *action) {
    return s != NULL && action != NULL && s->catalog.facts != NULL && !s->faulted &&
           s->board.finish == BOARD_RUNNING && s->core.pending.active && check_action(s, action);
}

/* How many values of the second parameter are worth asking about. */
static uint32_t second_parameters(const DuelSessionState *s, uint16_t kind) {
    switch (kind) {
    case BOARD_ACTION_SUMMON:
    case BOARD_ACTION_SET_MONSTER:
        return 1u << ORD_SLOTS;
    case BOARD_ACTION_ATTACK:
        return s->board.ids.count + 1u;
    case BOARD_ACTION_ACTIVATE:
        return CARD_EFFECTS_MAX;
    default:
        return 1u;
    }
}

/* The action that puts the triggers on the chain as they came. */
static Action arrival_order(const DuelSessionState *s) {
    InstanceId trigger[ORDER_SEG_MAX];
    Action action = {BOARD_ACTION_ORDER, {0u, 0u}};
    uint32_t n = board_order_triggers(s, trigger);
    for (uint32_t i = 0u; i < n; i++) {
        action.param[0] |= i << (4u * i);
    }
    return action;
}

static void list_action(const DuelSessionState *s, Action action, Action *out, uint32_t capacity,
                        uint32_t *count) {
    if (!board_action_legal(s, &action)) {
        return;
    }
    if (*count < capacity) {
        out[*count] = action;
    }
    (*count)++;
}

void board_list_actions(const DuelSessionState *s, Action *out, uint32_t capacity,
                        uint32_t *count) {
    if (count == NULL) {
        return;
    }
    *count = 0u;
    if (s == NULL || (out == NULL && capacity > 0u) || !s->core.pending.active) {
        return;
    }
    if (s->board.fx.question == BOARD_ASK_ORDER) {
        list_action(s, arrival_order(s), out, capacity, count);
        return;
    }
    for (uint16_t kind = BOARD_ACTION_SUMMON; kind <= BOARD_ACTION_SPECIAL; kind++) {
        for (uint32_t card = 0u; card <= s->board.ids.count; card++) {
            for (uint32_t p = 0u; p < second_parameters(s, kind); p++) {
                list_action(s, (Action){kind, {card, p}}, out, capacity, count);
            }
        }
    }
}

/* BattleReadFn: the ATK of the attacker, and the ATK or DEF of the target by its position. */
static int read_battle_values(void *user, int32_t *attacker_atk, int32_t *target_value) {
    const BattleValues *values = (const BattleValues *)user;
    const Battle *battle = values->battle;
    int32_t atk = 0;
    int32_t def = 0;
    if (!board_stats(values->session, battle->attacker.instance, attacker_atk, &def)) {
        return 1;
    }
    *target_value = 0;
    if (battle->mode == TARGET_DIRECT) {
        return 0;
    }
    if (!board_stats(values->session, battle->target.target[0].held.instance, &atk, &def)) {
        return 1;
    }
    *target_value = battle->mode == TARGET_DEFENSE ? def : atk;
    return 0;
}

/* Declares the attack and opens the window for responses. */
static int apply_attack(DuelSessionState *s, StepContext *ctx, const Action *action) {
    DuelBoard *board = &s->board;
    BoardChain *fx = &board->fx;
    uint8_t side = board->turn.player;
    InstanceId card = {action->param[0]};
    InstanceId target = {action->param[1]};
    uint32_t i = card.value - 1u;
    memset(&fx->attack_target, 0, sizeof fx->attack_target);
    fx->attack_slot = 0u;
    if (board->attacked_turn[i] != board->turn.turn) {
        board->attacks[i] = 0u;
    }
    board->attacked_turn[i] = board->turn.turn;
    board->attacks[i]++;
    if (target.value != 0u) {
        fx->attack_slot = monster_slot(board, (uint8_t)(1u - side), target);
        if (fx->attack_slot == ORD_SLOTS || !board_current_ref(board, target, &fx->attack_target)) {
            return 0;
        }
    }
    return board_emit(ctx, JOURNAL_KIND_ATTACK, side, card.value, target.value) &&
           board_open_window(board, BOARD_WINDOW_ATTACK, side, card) &&
           board_raise(s, EV_ATTACK_DECLARED, CAUSE_BATTLE, card, side);
}

/* What continuous effects change in the result of the damage calculation. */
static void apply_battle_rules(const DuelSessionState *s, const Battle *battle,
                               DamageOutcome *outcome) {
    uint32_t attacker = board_passives(s, battle->attacker.instance);
    uint32_t target = 0u;
    if (battle->mode != TARGET_DIRECT) {
        target = board_passives(s, battle->target.target[0].held.instance);
    }
    if (battle->mode == TARGET_DEFENSE && (attacker & EFFECT_PASSIVE_PIERCING) != 0u &&
        battle->dmg.frozen_atk > battle->dmg.frozen_value) {
        outcome->damage = (uint32_t)(battle->dmg.frozen_atk - battle->dmg.frozen_value);
        outcome->damaged_player = battle->defender_player;
    }
    if ((attacker & EFFECT_PASSIVE_NO_BATTLE_DESTRUCTION) != 0u) {
        outcome->attacker_destroyed = 0u;
    }
    if ((target & EFFECT_PASSIVE_NO_BATTLE_DESTRUCTION) != 0u) {
        outcome->target_destroyed = 0u;
    }
    uint32_t loser = outcome->damaged_player == battle->attacker_player ? attacker : target;
    if ((loser & EFFECT_PASSIVE_NO_BATTLE_DAMAGE) != 0u) {
        outcome->damage = 0u;
    }
}

/* Damage first, then the destroyed monsters; nobody leaves when the damage ended the duel. */
static int apply_outcome(DuelSessionState *s, StepContext *ctx, const Battle *battle) {
    DamageOutcome outcome;
    if (battle_result(battle, &outcome) != BATTLE_OK) {
        return 0;
    }
    apply_battle_rules(s, battle, &outcome);
    if (!board_lose_life_points(&s->board, ctx, outcome.damaged_player, outcome.damage)) {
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

/* The attack did not take place: it does not count for its monster. */
static int take_attack_back(DuelBoard *board, InstanceId attacker) {
    board->attacks[attacker.value - 1u]--;
    return 1;
}

int board_resolve_attack(DuelSessionState *s, StepContext *ctx) {
    DuelBoard *board = &s->board;
    const BoardChain *fx = &board->fx;
    CardRef attacker = fx->window_card;
    CardRef target = fx->attack_target;
    uint8_t defender = (uint8_t)(1u - fx->window_side);
    TargetMode mode = TARGET_DIRECT;
    if (target.instance.value != 0u) {
        mode = board->in_defense[target.instance.value - 1u] ? TARGET_DEFENSE : TARGET_ATTACK;
    } else if (ids_ref_check(&board->ids, attacker) == IDS_OK &&
               zones_count(&board->zones, board_side_zone(defender, ZONE_MONSTER)) != 0u &&
               (board_passives(s, attacker.instance) & EFFECT_PASSIVE_DIRECT_ATTACK) == 0u) {
        return take_attack_back(board, attacker.instance); /* a monster appeared in the way */
    }
    Battle battle;
    if (battle_declare(&battle, attacker, fx->window_side, defender, mode, target,
                       board_side_zone(defender, ZONE_MONSTER), fx->attack_slot) != BATTLE_OK) {
        return 0;
    }
    switch (battle_begin_damage(&battle, &board->ids, &board->zones)) {
    case BATTLE_OK:
        break;
    case BATTLE_CANCELLED:
        return 1; /* the attacker left */
    case BATTLE_TARGET_GONE:
        return take_attack_back(board, attacker.instance);
    default:
        return 0;
    }
    if (board->in_defense[attacker.instance.value - 1u]) {
        return 1; /* turned to defense position by a response: the attack ends */
    }
    if (mode != TARGET_DIRECT && board->face_down[target.instance.value - 1u] &&
        !board_turn_up(s, ctx, target.instance, CAUSE_BATTLE)) {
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

static int leave_phase(DuelBoard *board, uint8_t next) {
    board->turn.phase = next;
    board->phase_entered = 0u;
    return 1;
}

static int apply_action(DuelSessionState *s, StepContext *ctx, const Action *action) {
    DuelBoard *board = &s->board;
    uint8_t side = board->turn.player;
    InstanceId card = {action->param[0]};
    CardFacts facts;
    if (board->fx.question != BOARD_ASK_ACTION) {
        return board_apply_answer(s, ctx, action);
    }
    switch (action->kind) {
    case BOARD_ACTION_SUMMON:
    case BOARD_ACTION_SET_MONSTER:
        return board_ordinary_summon(s, ctx, side, card, action->param[1],
                                     action->kind == BOARD_ACTION_SET_MONSTER);
    case BOARD_ACTION_ATTACK:
        return apply_attack(s, ctx, action);
    case BOARD_ACTION_SET:
        return board_set_card(s, ctx, side, card);
    case BOARD_ACTION_ACTIVATE:
        return board_begin_activation(s, side, card, (uint8_t)action->param[1]);
    case BOARD_ACTION_POSITION:
        return board_change_position(s, ctx, side, card);
    case BOARD_ACTION_SPECIAL:
        return board_facts(s, card, &facts) &&
               board_begin_summon(board,
                                  facts.recipe.kind == CARD_RECIPE_SPECIAL ? BOARD_SUMMON_SPECIAL
                                                                           : BOARD_SUMMON_CONTACT,
                                  side, card);
    case BOARD_ACTION_NEXT_PHASE:
        return leave_phase(board, (uint8_t)(board->turn.phase + 1u));
    case BOARD_ACTION_END_TURN:
        return leave_phase(board, PHASE_END);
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
    if (!check_action(s, action)) {
        return BOARD_ILLEGAL;
    }
    if (s->core.journal.committed + BOARD_EVENT_ROOM > JOURNAL_CAPACITY) {
        return BOARD_LIMIT;
    }
    if (duel_submit(&s->core, who, action, NULL) != SUBMIT_OK) {
        return BOARD_LIMIT;
    }
    ActionStep step = {s, action};
    if (duel_step_run(&s->rng, &s->core.journal, action_step, &step, 0u) != STEP_DONE) {
        s->faulted =
            1u; /* the decision is already final, so there is no earlier state to offer again */
        return BOARD_FAULT;
    }
    return BOARD_OK;
}

/* Fusion monsters belong in the extra deck and nothing else does. */
static BoardStatus create_deck(DuelSessionState *s, uint8_t seat, const BoardDeck *deck,
                               ZoneKind kind) {
    DuelBoard *board = &s->board;
    ZoneId zone = board_zone(board, seat, kind);
    for (uint32_t i = 0u; i < deck->count; i++) {
        CardRef card;
        CardFacts facts;
        if (ids_instance_create(&board->ids, (DefinitionId){deck->definitions[i]}, &card) !=
            IDS_OK) {
            return BOARD_LIMIT;
        }
        if (!board_facts(s, card.instance, &facts) || !board_card_valid(&facts) ||
            (facts.recipe.kind == CARD_RECIPE_FUSION) != (kind == ZONE_EXTRA)) {
            return BOARD_UNKNOWN_CARD;
        }
        board->owner_seat[card.instance.value - 1u] = seat;
        if (zones_place(&board->zones, card.instance, zone, i) != ZONES_OK) {
            return BOARD_LIMIT;
        }
    }
    return BOARD_OK;
}

typedef struct OpeningStep {
    DuelBoard *board;
    uint32_t hand;
} OpeningStep;

static StepResult opening_step(StepContext *ctx) {
    const OpeningStep *opening = (const OpeningStep *)ctx->user;
    DuelBoard *board = opening->board;
    for (uint8_t seat = 0u; seat < board->layout.player_count; seat++) {
        if (!board_shuffle(board, ctx, seat)) {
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
            deck->count < setup->opening_hand || setup->extra[seat].count > ZONES_PILE_CAPACITY ||
            (setup->extra[seat].count > 0u && setup->extra[seat].definitions == NULL)) {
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
        BoardStatus made = create_deck(s, seat, &setup->deck[seat], ZONE_DECK);
        if (made == BOARD_OK) {
            made = create_deck(s, seat, &setup->extra[seat], ZONE_EXTRA);
        }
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

/* What is stored about one card fits the place it is in. */
static int card_state_holds(const DuelBoard *board, uint32_t id) {
    uint32_t i = id - 1u;
    uint32_t turn = board->turn.turn;
    int monster = on_field(board, id, ZONE_MONSTER);
    int spell = on_field(board, id, ZONE_SPELL_TRAP);
    uint32_t host = board->equipped_to[i];
    return board->owner_seat[i] < board->layout.player_count && board->attacked_turn[i] <= turn &&
           board->attacks[i] <= 2u && board->set_turn[i] <= turn &&
           board->position_turn[i] <= turn && board->used_turn[i] <= turn &&
           (!board->in_defense[i] || monster) && (!board->face_down[i] || monster || spell) &&
           (!(monster && board->face_down[i]) || board->in_defense[i]) &&
           (host == 0u ||
            (host <= board->ids.count && spell && on_field(board, host, ZONE_MONSTER)));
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
    case BOARD_ASK_ORDER:
        return !fx->act.active && fx->waiting_count > 0u && fx->chain.state == CHAIN_IDLE;
    case BOARD_ASK_TARGET:
    case BOARD_ASK_TRIBUTE:
    case BOARD_ASK_DISCARD:
        return fx->act.active != 0u && fx->asked_side == fx->act.side;
    case BOARD_ASK_PICK:
        return fx->chain.state == CHAIN_RESOLVING &&
               fx->asked_side == fx->chain.link[fx->chain.count - 1u].controller.value;
    case BOARD_ASK_MATERIAL:
        return fx->summon.kind != BOARD_SUMMON_NONE && fx->asked_side == fx->summon.side;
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
        if (exists && !card_state_holds(board, id)) {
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
