#include "duel_local.h"

#include <string.h>

#include "../../ai/legal/ai_legal.h"
#include "../../core/execution/turn/duel_turn.h"

#define FNV_BASIS 2166136261u
#define FNV_PRIME 16777619u
#define SYNTHETIC_MONSTERS 10u
#define SYNTHETIC_DEFINITIONS (SYNTHETIC_MONSTERS + 6u)
#define SYNTHETIC_LEVEL 4u
#define SYNTHETIC_CATALOG_ID 0x4C4F43414C303032u /* "LOCAL002" */

int32_t local_card_atk(uint32_t definition) {
    return 400 + 200 * (int32_t)definition;
}

int32_t local_card_def(uint32_t definition) {
    return 2600 - 200 * (int32_t)definition;
}

uint32_t local_deck_card(uint32_t n) {
    return n % SYNTHETIC_DEFINITIONS + 1u;
}

/* The effects of definitions 1, 2 and 11 to 16, all of kinds the board already knows. */
static void synthetic_effect(uint32_t definition, EffectPlan *e) {
    static const EffectPlan PLANS[SYNTHETIC_DEFINITIONS - SYNTHETIC_MONSTERS] = {
        {.timing = EFFECT_NORMAL_SPELL, /* 500 life points: destroy a monster of the opponent */
         .lp_cost = 500u,
         .target = {.pool = EFFECT_POOL_OPPONENT_MONSTER, .count = 1u},
         .target_policy = TARGET_POLICY_ALL,
         .op_count = 1u,
         .op = {{EFFECT_OP_DESTROY, EFFECT_SELF, EFFECT_ON_TARGETS, 0}}},
        {.timing = EFFECT_TRAP, /* destroy the attacking monster */
         .when = EFFECT_WHEN_OPPONENT_ATTACKS,
         .target = {.pool = EFFECT_POOL_WINDOW_MONSTER, .count = 1u},
         .target_policy = TARGET_POLICY_ALL,
         .op_count = 1u,
         .op = {{EFFECT_OP_DESTROY, EFFECT_SELF, EFFECT_ON_TARGETS, 0}}},
        {.timing = EFFECT_COUNTER_TRAP, /* 1000 life points: negate an activation */
         .when = EFFECT_WHEN_OPPONENT_ACTIVATES,
         .lp_cost = 1000u,
         .op_count = 1u,
         .op = {{EFFECT_OP_NEGATE, EFFECT_SELF, 0u, 0}}},
        {.timing = EFFECT_NORMAL_SPELL, /* summon a monster from the own graveyard */
         .target = {.pool = EFFECT_POOL_OWN_GRAVE, .count = 1u, .filter = {.summonable = 1u}},
         .target_policy = TARGET_POLICY_ALL,
         .op_count = 1u,
         .op = {{EFFECT_OP_SPECIAL_SUMMON, EFFECT_SELF, EFFECT_ON_TARGETS, 0}}},
        {.timing = EFFECT_NORMAL_SPELL, /* discard a card: draw 2 */
         .discard_cost = 1u,
         .op_count = 1u,
         .op = {{EFFECT_OP_DRAW, EFFECT_SELF, 0u, 2}}},
        {.timing = EFFECT_QUICK_SPELL, /* an own monster gains 600 until the end of the turn */
         .target = {.pool = EFFECT_POOL_OWN_MONSTER, .count = 1u},
         .target_policy = TARGET_POLICY_ALL,
         .op_count = 1u,
         .op = {{EFFECT_OP_CHANGE_ATK, EFFECT_SELF, EFFECT_ON_TARGETS, 600}}}};
    if (definition > SYNTHETIC_MONSTERS) {
        *e = PLANS[definition - SYNTHETIC_MONSTERS - 1u];
    } else if (definition == 1u) { /* destroyed by battle: its owner may draw a card */
        e->timing = EFFECT_TRIGGER;
        e->on = (EffectTrigger){.event = EV_DESTROYED, .cause_all = CAUSE_BATTLE};
        e->op_count = 1u;
        e->op[0] = (EffectOp){EFFECT_OP_DRAW, EFFECT_SELF, 0u, 1};
    } else if (definition == 2u) { /* whenever another card is destroyed: 100 damage */
        e->timing = EFFECT_TRIGGER;
        e->on =
            (EffectTrigger){.event = EV_DESTROYED, .scope = EFFECT_SCOPE_OTHER, .mandatory = 1u};
        e->op_count = 1u;
        e->op[0] = (EffectOp){EFFECT_OP_DAMAGE, EFFECT_OPPONENT, 0u, 100};
    }
}

/* CardFactsFn of the synthetic catalog. */
static int synthetic_facts(const void *catalog, DefinitionId definition, CardFacts *out) {
    (void)catalog;
    memset(out, 0, sizeof *out);
    if (definition.value == 0u || definition.value > SYNTHETIC_DEFINITIONS) {
        return 1;
    }
    synthetic_effect(definition.value, &out->effect[0]);
    out->effect_count = out->effect[0].timing != EFFECT_NONE ? 1u : 0u;
    if (definition.value > SYNTHETIC_MONSTERS) {
        return 0;
    }
    out->is_monster = 1u;
    out->level = SYNTHETIC_LEVEL;
    out->atk = local_card_atk(definition.value);
    out->def = local_card_def(definition.value);
    return 0;
}

const CardCatalog LOCAL_CATALOG = {synthetic_facts, NULL, SYNTHETIC_CATALOG_ID, {NULL, NULL, NULL}};

static void mix(uint32_t *hash, uint32_t value) {
    for (uint32_t byte = 0u; byte < 4u; byte++) {
        *hash ^= (value >> (8u * byte)) & 0xFFu;
        *hash *= FNV_PRIME;
    }
}

static void digest_list(uint32_t *hash, const LegalList *list) {
    mix(hash, list->count);
    for (uint32_t i = 0u; i < list->count; i++) {
        mix(hash, list->action[i].kind);
        mix(hash, list->action[i].token);
        mix(hash, list->action[i].amount);
    }
}

/* Adds the action when the board accepts it. Returns 0 when the list is full: a legal action is
 * never dropped in silence. */
static int offer(const DuelSessionState *s, DecisionRequest *request, uint16_t kind, uint32_t card,
                 uint32_t amount) {
    Action action = {kind, {card, amount}};
    if (!board_action_legal(s, &action)) {
        return 1;
    }
    if (request->count >= LEGAL_MAX_CHOICES) {
        return 0;
    }
    request->choice[request->count++] = (Choice){kind, card, amount};
    return 1;
}

static int offer_summons(const DuelSessionState *s, ZoneId hand, DecisionRequest *request) {
    for (uint32_t i = 0u; i < zones_count(&s->board.zones, hand); i++) {
        InstanceId card = {0u};
        if (zones_at(&s->board.zones, hand, i, &card) != ZONES_OK ||
            !offer(s, request, BOARD_ACTION_SUMMON, card.value, 0u) ||
            !offer(s, request, BOARD_ACTION_SET_MONSTER, card.value, 0u)) {
            return 0;
        }
    }
    return 1;
}

static int offer_attacks(const DuelSessionState *s, uint8_t side, DecisionRequest *request) {
    ZoneId own = {side, (uint8_t)ZONE_MONSTER};
    ZoneId other = {(uint8_t)(1u - side), (uint8_t)ZONE_MONSTER};
    for (uint32_t slot = 0u; slot < zones_capacity(ZONE_MONSTER); slot++) {
        InstanceId attacker = {0u};
        if (zones_at(&s->board.zones, own, slot, &attacker) != ZONES_OK) {
            continue;
        }
        if (!offer(s, request, BOARD_ACTION_ATTACK, attacker.value, 0u)) {
            return 0;
        }
        for (uint32_t t = 0u; t < zones_capacity(ZONE_MONSTER); t++) {
            InstanceId target = {0u};
            if (zones_at(&s->board.zones, other, t, &target) == ZONES_OK &&
                !offer(s, request, BOARD_ACTION_ATTACK, attacker.value, target.value)) {
                return 0;
            }
        }
    }
    return 1;
}

/* Every card about which `kind` is legal now, with every effect of the card for an activation. The
 * board decides. */
static int offer_cards(const DuelSessionState *s, uint16_t kind, DecisionRequest *request) {
    for (uint32_t card = 1u; card <= s->board.ids.count; card++) {
        uint32_t amounts = kind == BOARD_ACTION_ACTIVATE ? CARD_EFFECTS_MAX : 1u;
        for (uint32_t amount = 0u; amount < amounts; amount++) {
            if (!offer(s, request, kind, card, amount)) {
                return 0;
            }
        }
    }
    return 1;
}

/* The open decision as the AI layer wants it. Declining means "next phase" for an action and
 * "pass" for a response or a trigger. The order of triggers is not a choice about cards: see
 * answer_order. */
static int build_request(const DuelSessionState *s, DecisionRequest *request) {
    const PendingDecision *open = &s->core.pending;
    memset(request, 0, sizeof *request);
    request->id = open->id;
    request->actor = open->actor;
    request->revision = open->revision;
    uint8_t question = s->board.fx.question;
    if (question >= BOARD_ASK_TARGET) {
        return offer_cards(s, BOARD_ACTION_CHOOSE, request);
    }
    request->optional = true;
    if (question != BOARD_ASK_ACTION) {
        return offer_cards(s, BOARD_ACTION_ACTIVATE, request);
    }
    return offer_cards(s, BOARD_ACTION_SET, request) &&
           offer_cards(s, BOARD_ACTION_POSITION, request) &&
           offer_cards(s, BOARD_ACTION_SPECIAL, request) &&
           offer_cards(s, BOARD_ACTION_ACTIVATE, request) &&
           offer_summons(s, board_zone(&s->board, open->actor.value, ZONE_HAND), request) &&
           offer_attacks(s, s->board.turn.player, request);
}

/* ai/legal knows zones, not set cards: takes out the identity of the cards the seat may not see. */
static uint32_t hide_set_cards(const DuelBoard *board, uint8_t seat, LegalList *list) {
    uint32_t hidden = 0u;
    for (uint32_t i = 0u; i < list->count; i++) {
        uint32_t *visible = &list->action[i].visible_instance;
        if (*visible != 0u && !board_can_see(board, seat, (InstanceId){*visible})) {
            *visible = 0u;
            hidden++;
        }
    }
    return hidden;
}

/* Counts what must never happen: a choice about somebody else's hand, or roles that do not fit the
 * teams. */
static void check_choice(LocalDuel *duel, uint8_t chooser, const Choice *choice) {
    const DuelBoard *board = &duel->session.board;
    uint8_t opposing = (uint8_t)(1u - board->turn.player);
    int attack = choice->kind == BOARD_ACTION_ATTACK;
    DecisionRoles roles = {{chooser}, {chooser}, {chooser}, {TEAMS_NONE}, {TEAMS_NONE}};
    if (attack) {
        roles.affected_team.value = opposing;
        roles.affected_player.value =
            choice->amount != 0u ? board_active_seat(board, opposing) : TEAMS_NONE;
    } else {
        ZoneId at = {0u, 0u};
        InstanceId card = {choice->instance};
        duel->stats.foreign_hand_choices += zones_locate(&board->zones, card, &at) != ZONES_OK ||
                                            (at.kind == (uint8_t)ZONE_HAND && at.player != chooser);
    }
    if (teams_roles_validate(&board->layout, &roles) != TEAMS_OK) {
        duel->stats.role_errors++;
    }
}

/* The AI has no opinion about the order of simultaneous triggers: arrival order. The number of
 * triggers is found by asking the board, longest order first. */
static int answer_order(DuelSessionState *s) {
    const PendingDecision *open = &s->core.pending;
    SubmittedDecision who = {open->id, open->revision, open->actor};
    for (uint32_t count = ORDER_SEG_MAX; count >= 2u; count--) {
        Action order = {BOARD_ACTION_ORDER, {0u, 0u}};
        for (uint32_t i = 0u; i < count; i++) {
            order.param[0] |= i << (4u * i);
        }
        if (board_action_legal(s, &order)) {
            return board_submit(s, &who, &order) == BOARD_OK;
        }
    }
    return 0;
}

/* Lets the AI of the asked seat answer the open decision. Returns 0 on an engine error. */
static int answer(LocalDuel *duel, int first_only) {
    DuelSessionState *s = &duel->session;
    DecisionRequest request;
    LegalList list;
    Action action;
    uint32_t index = 0u;
    if (s->board.fx.question == BOARD_ASK_ORDER) {
        duel->stats.decisions++;
        return answer_order(s);
    }
    if (!build_request(s, &request) || legal_build(&s->core.pending, &request, &s->board.zones,
                                                   request.actor, &list) != LEGAL_OK) {
        return 0;
    }
    uint8_t chooser = request.actor.value;
    duel->stats.hidden_set_cards += hide_set_cards(&s->board, chooser, &list);
    for (uint32_t i = 0u; i < request.count; i++) {
        check_choice(duel, chooser, &request.choice[i]);
    }
    digest_list(&duel->stats.legal_digest, &list);
    AiStatus chosen = first_only ? ai_choose_first(&list, &index)
                                 : ai_choose_seeded(&list, &duel->ai_rng[chooser], &index);
    if (chosen != AI_OK || legal_to_action(&request, &list, index, &action) != LEGAL_OK) {
        return 0;
    }
    if (action.kind == LEGAL_KIND_DECLINE) {
        action.kind =
            s->board.fx.question == BOARD_ASK_ACTION ? BOARD_ACTION_NEXT_PHASE : BOARD_ACTION_PASS;
    }
    if (action.kind == BOARD_ACTION_ATTACK &&
        s->board.owner_seat[action.param[0] - 1u] != chooser) {
        duel->stats.partner_attacks++;
    }
    duel->stats.decisions++;
    SubmittedDecision who = {request.id, request.revision, request.actor};
    return board_submit(s, &who, &action) == BOARD_OK;
}

static int start(LocalDuel *duel, const LocalConfig *config) {
    uint32_t cards[LOCAL_DECK_SIZE];
    for (uint32_t i = 0u; i < LOCAL_DECK_SIZE; i++) {
        cards[i] = config->deck != NULL ? config->deck[i] : local_deck_card(i);
    }
    BoardSetup setup;
    memset(&setup, 0, sizeof setup);
    setup.seat_count = config->seat_count;
    setup.life_points = LOCAL_START_LP;
    setup.opening_hand = LOCAL_HAND_SIZE;
    setup.max_turns = config->max_turns;
    setup.seed = config->seed;
    memset(&duel->stats, 0, sizeof duel->stats);
    duel->stats.legal_digest = FNV_BASIS;
    for (uint32_t seat = 0u; seat < config->seat_count; seat++) {
        setup.deck[seat] = (BoardDeck){cards, LOCAL_DECK_SIZE};
        if (rng_init(&duel->ai_rng[seat], config->ai_seed[seat]) != RNG_OK) {
            return 0;
        }
    }
    return board_start(&duel->session, &setup, config->catalog != NULL ? config->catalog : &LOCAL_CATALOG) == BOARD_OK;
}

static uint32_t count_events(const Journal *journal, uint16_t kind) {
    uint32_t n = 0u;
    for (uint32_t i = 0u; i < journal->committed; i++) {
        n += journal->events[i].kind == kind ? 1u : 0u;
    }
    return n;
}

LocalStatus local_play(LocalDuel *duel, const LocalConfig *config, LocalResult *result) {
    if (duel == NULL || config == NULL || result == NULL ||
        (config->seat_count != 2u && config->seat_count != 4u) || config->max_turns == 0u ||
        config->max_turns > LOCAL_MAX_TURNS_LIMIT || (config->deck != NULL && config->catalog == NULL)) {
        return LOCAL_INVALID_ARGUMENT;
    }
    memset(result, 0, sizeof *result);
    if (!start(duel, config)) {
        return LOCAL_ENGINE_ERROR;
    }
    BoardStatus state = board_advance(&duel->session);
    while (state == BOARD_WAITING && answer(duel, config->first_ai_only != 0u)) {
        state = board_advance(&duel->session);
    }
    const DuelSessionState *s = &duel->session;
    *result = duel->stats;
    result->winner = s->board.winner;
    result->reason = s->board.finish;
    result->turns = s->board.turn.turn;
    result->events = journal_count(&s->core.journal);
    result->digest = turn_digest(&s->core.journal);
    result->rng_cursor = s->rng.cursor;
    result->rotations = count_events(&s->core.journal, JOURNAL_KIND_PARTNER);
    result->lp[0] = s->board.lp[0];
    result->lp[1] = s->board.lp[1];
    return state == BOARD_FINISHED ? LOCAL_OK : LOCAL_ENGINE_ERROR;
}
