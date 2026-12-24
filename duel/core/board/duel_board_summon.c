#include <stddef.h>
#include <string.h>

#include "../summon/fusion/duel_fusion.h"
#include "../summon/special/duel_special.h"
#include "duel_board_internal.h"

#define SEARCH_BUDGET 20000u /* nodes of one material search; far above what 24 cards need */

/* ---- monsters that arrive ---------------------------------------------------------------- */

typedef struct Arrival {
    uint32_t route; /* WINDOW_ORDINARY / SPECIAL / CONTACT / FUSION */
    uint32_t paid;
    uint32_t link; /* the chain link that summons, 0 for a direct summon */
    uint32_t cause;
} Arrival;

/* The monster is on the field: the history, the event and the window for responses. */
static int announce(DuelSessionState *s, StepContext *ctx, uint8_t side, CardRef monster,
                    const Arrival *how) {
    SummonAttempt attempt;
    DuelBoard *board = &s->board;
    uint32_t reason = how->link != 0u ? CAUSE_EFFECT : CAUSE_RULE;
    return attempt_init(&attempt, how->route) == ATT_OK &&
           attempt_pay(&attempt, how->paid) == ATT_OK && attempt_complete(&attempt) == ATT_OK &&
           history_record(&board->summons, ctx->journal, &attempt, monster.instance.value,
                          monster.incarnation.value, side,
                          how->link != 0u ? ORIGIN_BY_EFFECT : ORIGIN_DIRECT,
                          how->link) == HISTORY_OK &&
           board_raise(s, EV_SUMMONED, reason | how->cause, monster.instance, side) &&
           (board->fx.window != BOARD_WINDOW_NONE ||
            board_open_window(board, BOARD_WINDOW_SUMMON, side, monster.instance));
}

static int arrive(DuelSessionState *s, StepContext *ctx, uint8_t side, InstanceId card,
                  const Arrival *how) {
    CardRef fresh;
    return board_put_on_field(&s->board, card, board_side_zone(side, ZONE_MONSTER), &fresh) &&
           announce(s, ctx, side, fresh, how);
}

/* ---- ordinary summon, set, flip summon ----------------------------------------------------- */

static uint32_t count_bits(uint32_t mask) {
    uint32_t n = 0u;
    for (; mask != 0u; mask &= mask - 1u) {
        n++;
    }
    return n;
}

int board_can_summon(const DuelSessionState *s, uint8_t side, InstanceId card, uint32_t slots) {
    const DuelBoard *board = &s->board;
    CardFacts facts;
    OrdinaryDecision verdict;
    if (slots >= 1u << ORD_SLOTS || !board_in_hand(board, side, card) ||
        !board_facts(s, card, &facts) || !facts.is_monster || facts.special_only || facts.no_ordinary ||
        board->summons.count >= HISTORY_MAX) {
        return 0;
    }
    for (uint32_t slot = 0u; slot < ORD_SLOTS; slot++) {
        InstanceId tribute = {0u};
        if ((slots >> slot & 1u) != 0u &&
            zones_at(&board->zones, board_side_zone(side, ZONE_MONSTER), slot, &tribute) !=
                ZONES_OK) {
            return 0;
        }
        if (tribute.value != 0u &&
            (board_passives(s, tribute) &
             (EFFECT_PASSIVE_NOT_TRIBUTED_FOR_SUMMON | EFFECT_PASSIVE_NOT_TRIBUTED)) != 0u) {
            return 0;
        }
    }
    return ordinary_check(&board->ordinary, side, facts.level, count_bits(slots),
                          board_free_slots(board, side, ZONE_MONSTER), &verdict) == ORD_ALLOWED;
}

int board_ordinary_summon(DuelSessionState *s, StepContext *ctx, uint8_t side, InstanceId card,
                          uint32_t slots, int face_down) {
    DuelBoard *board = &s->board;
    ZoneId field = board_side_zone(side, ZONE_MONSTER);
    CardFacts facts;
    OrdinaryDecision verdict;
    if (!board_facts(s, card, &facts) ||
        ordinary_commit(&board->ordinary, side, facts.level, count_bits(slots),
                        board_free_slots(board, side, ZONE_MONSTER), &verdict) != ORD_ALLOWED) {
        return 0;
    }
    for (uint32_t slot = 0u; slot < ORD_SLOTS; slot++) {
        InstanceId tribute = {0u};
        if ((slots >> slot & 1u) != 0u &&
            (zones_at(&board->zones, field, slot, &tribute) != ZONES_OK ||
             !board_move_card(s, ctx, tribute, ZONE_GRAVEYARD, CAUSE_RULE, 0))) {
            return 0;
        }
    }
    if (!face_down) {
        Arrival how = {verdict.window, count_bits(slots), 0u, CAUSE_NORMAL_SUMMON};
        return arrive(s, ctx, side, card, &how);
    }
    uint32_t slot = board_free_slot(board, field);
    CardRef fresh;
    if (!board_put_on_field(board, card, field, &fresh)) {
        return 0;
    }
    board->face_down[card.value - 1u] = 1u;
    board->in_defense[card.value - 1u] = 1u;
    return board_emit(ctx, JOURNAL_KIND_SET, board_active_seat(board, side), card.value, slot);
}

int board_can_change_position(const DuelSessionState *s, uint8_t side, InstanceId card) {
    const DuelBoard *board = &s->board;
    uint8_t phase = board->turn.phase;
    if ((phase != PHASE_MAIN1 && phase != PHASE_MAIN2) || card.value == 0u ||
        !board_is_at(board, card, board_side_zone(side, ZONE_MONSTER))) {
        return 0;
    }
    uint32_t i = card.value - 1u;
    return board->position_turn[i] != board->turn.turn &&
           board->attacked_turn[i] != board->turn.turn &&
           (!board->face_down[i] || board->summons.count < HISTORY_MAX) &&
           (board_passives(s, card) & EFFECT_PASSIVE_CANNOT_CHANGE_POSITION) == 0u;
}

int board_change_position(DuelSessionState *s, StepContext *ctx, uint8_t side, InstanceId card) {
    DuelBoard *board = &s->board;
    uint32_t i = card.value - 1u;
    int flip = board->face_down[i] != 0u;
    board->position_turn[i] = board->turn.turn;
    board->in_defense[i] = board->in_defense[i] == 0u;
    if (!board_emit(ctx, JOURNAL_KIND_POSITION, side, card.value, board->in_defense[i] ? 2u : 1u)) {
        return 0;
    }
    if (!flip) {
        return 1;
    }
    Arrival how = {WINDOW_ORDINARY, 0u, 0u, CAUSE_FLIP_SUMMON};
    CardRef held;
    return board_turn_up(s, ctx, card, CAUSE_RULE | CAUSE_FLIP_SUMMON) &&
           board_current_ref(board, card, &held) && announce(s, ctx, side, held, &how);
}

/* ---- special summon by an effect ----------------------------------------------------------- */

int board_may_be_special_summoned(const DuelSessionState *s, InstanceId card) {
    CardFacts facts;
    return board_facts(s, card, &facts) && facts.is_monster && !facts.exclusive &&
           (!facts.special_only || history_revival_allowed(&s->board.summons, card.value));
}

int board_special_summon(DuelSessionState *s, StepContext *ctx, uint8_t side, InstanceId card,
                         uint32_t link) {
    Arrival how = {WINDOW_SPECIAL, 0u, link, CAUSE_SPECIAL_SUMMON};
    if (board_free_slots(&s->board, side, ZONE_MONSTER) == 0u ||
        s->board.summons.count >= HISTORY_MAX || !board_may_be_special_summoned(s, card)) {
        return 1; /* no room any more, or not allowed: the card stays where it is */
    }
    return arrive(s, ctx, side, card, &how);
}

/* ---- materials ----------------------------------------------------------------------------- */

/* What the summon looks for, in the terms of summon/solver. */
typedef struct Search {
    Procedure procedure;
    SlotConstraint constraint[PROC_MAX_SLOTS];
    MaterialCandidate candidate[SOLVER_MAX_CANDIDATES];
    uint32_t candidates;
    GroupRule rule;
    uint32_t rules;
} Search;

static uint8_t usual_place(BoardSummonKind kind) {
    switch (kind) {
    case BOARD_SUMMON_FUSION:
        return MAT_LOC_HAND | MAT_LOC_MONSTER;
    case BOARD_SUMMON_CONTACT:
        return MAT_LOC_MONSTER;
    default:
        return MAT_LOC_HAND | MAT_LOC_MONSTER | MAT_LOC_GRAVEYARD;
    }
}

static int fill_procedure(const DuelSessionState *s, BoardSummonKind kind, InstanceId monster,
                          Search *out) {
    CardFacts facts;
    if (!board_facts(s, monster, &facts)) {
        return 0;
    }
    const CardRecipe *recipe = &facts.recipe;
    int fits = kind == BOARD_SUMMON_SPECIAL
                   ? recipe->kind == CARD_RECIPE_SPECIAL
                   : recipe->kind == CARD_RECIPE_FUSION &&
                         (kind == BOARD_SUMMON_FUSION || recipe->contact != 0u);
    if (!fits) {
        return 0;
    }
    out->procedure.key = monster.value;
    out->procedure.method = (uint8_t)(kind == BOARD_SUMMON_FUSION    ? PROC_FUSION
                                      : kind == BOARD_SUMMON_CONTACT ? PROC_CONTACT
                                                                     : PROC_SPECIAL);
    out->procedure.origin = (uint8_t)(kind == BOARD_SUMMON_FUSION ? PROC_BY_EFFECT : PROC_DIRECT);
    out->procedure.slot_count = recipe->slot_count;
    for (uint32_t i = 0u; i < recipe->slot_count; i++) {
        const CardMaterial *m = &recipe->slot[i];
        MaterialSlot slot = {m->count, m->definition == 0u, m->definition,
                             (uint8_t)PROC_TO_GRAVEYARD};
        out->procedure.slot[i] = slot;
        out->constraint[i] = m->constraint;
        out->constraint[i].own_only = 1u;
        uint8_t places = m->constraint.location_mask;
        if (places == 0u || kind != BOARD_SUMMON_SPECIAL) {
            places = usual_place(kind);
        }
        out->constraint[i].location_mask = places;
    }
    return 1;
}

/* The card as a material; 0 when it lies nowhere a material of `side` can come from, or when it
 * stands on the field with one of the rules `refused`. */
static int as_candidate(const DuelSessionState *s, uint8_t side, InstanceId card, uint32_t refused,
                        MaterialCandidate *out) {
    const DuelBoard *board = &s->board;
    CardFacts facts;
    ZoneId at = {0u, 0u};
    DefinitionId definition = {0u};
    if (!board_in_hand(board, side, card) &&
        !board_is_at(board, card, board_side_zone(side, ZONE_MONSTER)) &&
        !board_is_at(board, card, board_side_zone(side, ZONE_GRAVEYARD))) {
        return 0;
    }
    if (zones_locate(&board->zones, card, &at) != ZONES_OK || !board_facts(s, card, &facts) ||
        !facts.is_monster || ids_definition_of(&board->ids, card, &definition) != IDS_OK ||
        (refused != 0u && (board_passives(s, card) & refused) != 0u)) {
        return 0;
    }
    *out = (MaterialCandidate){card.value, definition.value,     at.kind,        side,
                               facts.race, (uint8_t)facts.level, facts.attribute,
                               facts.archetypes};
    return 1;
}

static int accepted_somewhere(const Search *search, const MaterialCandidate *c, uint8_t side) {
    for (uint32_t i = 0u; i < search->procedure.slot_count; i++) {
        if (material_accepts(&search->procedure.slot[i], &search->constraint[i], c, side) ==
            MAT_OK) {
            return 1;
        }
    }
    return 0;
}

static int already_listed(const Search *search, uint32_t instance) {
    for (uint32_t i = 0u; i < search->candidates; i++) {
        if (search->candidate[i].instance == instance) {
            return 1;
        }
    }
    return 0;
}

/* The chosen materials first, in their order, then `next` (may be 0), then every other card that
 * fits a slot. More than SOLVER_MAX_CANDIDATES fitting cards are cut: the search then looks at the
 * first of them only. */
static int list_candidates(const DuelSessionState *s, const BoardSummon *summon, InstanceId next,
                           Search *out) {
    MaterialCandidate c;
    CardFacts facts;
    if (!board_facts(s, summon->monster.instance, &facts)) {
        return 0;
    }
    uint32_t refused = summon->kind != BOARD_SUMMON_FUSION && facts.recipe.consume == PROC_BANISH
                           ? EFFECT_PASSIVE_NOT_BANISHED
                           : 0u;
    for (uint32_t i = 0u; i <= summon->count; i++) {
        InstanceId card = i < summon->count ? summon->material[i] : next;
        if (card.value == 0u) {
            continue;
        }
        if (!as_candidate(s, summon->side, card, refused, &c)) {
            return 0;
        }
        out->candidate[out->candidates++] = c;
    }
    for (uint32_t id = 1u; id <= s->board.ids.count && out->candidates < SOLVER_MAX_CANDIDATES;
         id++) {
        if (id != summon->monster.instance.value && !already_listed(out, id) &&
            as_candidate(s, summon->side, (InstanceId){id}, refused, &c) &&
            accepted_somewhere(out, &c, summon->side)) {
            out->candidate[out->candidates++] = c;
        }
    }
    return 1;
}

/* The board is as the recipe wants it. Nothing leaves the field before the last material is chosen. */
static int way_is_open(const DuelSessionState *s, uint8_t side, const CardRecipe *recipe) {
    const ZoneTable *zones = &s->board.zones;
    if (recipe->when == CARD_WAY_ALWAYS) {
        return 1;
    }
    if (recipe->when == CARD_WAY_TOON_WORLD) {
        return 0;
    }
    return zones_count(zones, board_side_zone(side, ZONE_MONSTER)) == 0u &&
           (recipe->when != CARD_WAY_ONLY_THEIR_MONSTERS ||
            zones_count(zones, board_side_zone((uint8_t)(1u - side), ZONE_MONSTER)) != 0u);
}

/* Whether the summon can be completed after the chosen materials and, when not 0, `next`. */
static int solvable(const DuelSessionState *s, const BoardSummon *summon, InstanceId next) {
    static const uint32_t IN_ORDER[SOLVER_MAX_POSITIONS] = {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u};
    Search search;
    SolveResult result;
    uint32_t prefix = summon->count + (next.value != 0u ? 1u : 0u);
    CardFacts facts;
    memset(&search, 0, sizeof search);
    if (summon->kind == BOARD_SUMMON_SPECIAL) {
        if (!board_facts(s, summon->monster.instance, &facts) ||
            !way_is_open(s, summon->side, &facts.recipe)) {
            return 0;
        }
        if (facts.recipe.slot_count == 0u) { /* only the condition */
            return prefix == 0u && board_free_slots(&s->board, summon->side, ZONE_MONSTER) != 0u;
        }
    }
    if (prefix > SOLVER_MAX_POSITIONS ||
        !fill_procedure(s, (BoardSummonKind)summon->kind, summon->monster.instance, &search) ||
        prefix > proc_material_total(&search.procedure) ||
        !list_candidates(s, summon, next, &search) || search.candidates == 0u) {
        return 0;
    }
    if (board_free_slots(&s->board, summon->side, ZONE_MONSTER) == 0u) {
        search.rule = (GroupRule){MAT_FROM_FIELD_AT_LEAST, 1u};
        search.rules = 1u;
    }
    return solver_solve(&search.procedure, search.constraint, &search.rule, search.rules,
                        search.candidate, search.candidates, summon->side, IN_ORDER, prefix,
                        SEARCH_BUDGET, &result) == SOLVER_OK &&
           result.outcome == SOLVE_SOLVED;
}

/* The tributes of a ritual summon: monsters of the hand or the field. They are chosen until their
 * levels reach the level of the ritual monster. */
typedef struct Tributes {
    uint32_t chosen; /* sum of levels */
    uint32_t rest;   /* sum of the levels that are left, without `next` */
    int from_field;  /* one of the chosen stands on the field */
    int field_left;  /* one of the rest does */
} Tributes;

static int is_chosen(const BoardSummon *summon, uint32_t instance) {
    for (uint32_t i = 0u; i < summon->count; i++) {
        if (summon->material[i].value == instance) {
            return 1;
        }
    }
    return 0;
}

static Tributes count_tributes(const DuelSessionState *s, const BoardSummon *summon,
                               InstanceId next) {
    Tributes t = {0u, 0u, 0, 0};
    for (uint32_t id = 1u; id <= s->board.ids.count; id++) {
        MaterialCandidate c;
        if (id == summon->monster.instance.value ||
            !as_candidate(s, summon->side, (InstanceId){id}, EFFECT_PASSIVE_NOT_TRIBUTED, &c) ||
            c.location == (uint8_t)ZONE_GRAVEYARD) {
            continue;
        }
        int field = c.location == (uint8_t)ZONE_MONSTER;
        if (id == next.value || is_chosen(summon, id)) {
            t.chosen += c.level;
            t.from_field |= field;
        } else {
            t.rest += c.level;
            t.field_left |= field;
        }
    }
    return t;
}

static int ritual_possible(const DuelSessionState *s, const BoardSummon *summon, InstanceId next) {
    CardFacts facts;
    MaterialCandidate c;
    if (!board_facts(s, summon->monster.instance, &facts) ||
        facts.recipe.kind != CARD_RECIPE_RITUAL || summon->count >= SOLVER_MAX_POSITIONS ||
        (next.value != 0u &&
         (next.value == summon->monster.instance.value ||
          !as_candidate(s, summon->side, next, EFFECT_PASSIVE_NOT_TRIBUTED, &c) ||
          c.location == (uint8_t)ZONE_GRAVEYARD ||
          is_chosen(summon, next.value)))) {
        return 0;
    }
    Tributes t = count_tributes(s, summon, next);
    int room = board_free_slots(&s->board, summon->side, ZONE_MONSTER) > 0u || t.from_field;
    if (t.chosen >= facts.level) {
        return room;
    }
    return t.chosen + t.rest >= facts.level && (room || t.field_left);
}

static int possible_with(const DuelSessionState *s, const BoardSummon *summon, InstanceId next) {
    return summon->kind == BOARD_SUMMON_RITUAL ? ritual_possible(s, summon, next)
                                               : solvable(s, summon, next);
}

int board_summon_possible(const DuelSessionState *s, BoardSummonKind kind, uint8_t side,
                          InstanceId monster) {
    BoardSummon summon;
    memset(&summon, 0, sizeof summon);
    summon.kind = (uint8_t)kind;
    summon.side = side;
    return s->board.summons.count < HISTORY_MAX &&
           board_current_ref(&s->board, monster, &summon.monster) &&
           possible_with(s, &summon, (InstanceId){0u});
}

int board_can_use_material(const DuelSessionState *s, InstanceId card) {
    const BoardSummon *summon = &s->board.fx.summon;
    return card.value != 0u && card.value <= s->board.ids.count &&
           summon->kind != BOARD_SUMMON_NONE && !is_chosen(summon, card.value) &&
           card.value != summon->monster.instance.value && possible_with(s, summon, card);
}

/* ---- the direct procedures ----------------------------------------------------------------- */

static BoardSummonKind direct_kind(const DuelSessionState *s, uint8_t side, InstanceId card) {
    const DuelBoard *board = &s->board;
    CardFacts facts;
    if (!board_facts(s, card, &facts)) {
        return BOARD_SUMMON_NONE;
    }
    if (facts.recipe.kind == CARD_RECIPE_SPECIAL && board_in_hand(board, side, card)) {
        return BOARD_SUMMON_SPECIAL;
    }
    ZoneId extra = board_zone(board, board_active_seat(board, side), ZONE_EXTRA);
    return facts.recipe.contact && board_is_at(board, card, extra) ? BOARD_SUMMON_CONTACT
                                                                   : BOARD_SUMMON_NONE;
}

int board_can_special(const DuelSessionState *s, uint8_t side, InstanceId card) {
    if (card.value == 0u || card.value > s->board.ids.count) {
        return 0;
    }
    BoardSummonKind kind = direct_kind(s, side, card);
    Search search;
    SpecialDecision verdict;
    memset(&search, 0, sizeof search);
    if (kind == BOARD_SUMMON_NONE || !fill_procedure(s, kind, card, &search) ||
        !board_summon_possible(s, kind, side, card)) {
        return 0;
    }
    uint32_t total = proc_material_total(&search.procedure);
    uint32_t free = board_free_slots(&s->board, side, ZONE_MONSTER);
    int from_field = kind == BOARD_SUMMON_CONTACT || free == 0u;
    SpecialInput in = {s->board.turn.player,    s->board.ordinary.phase, side, total,
                       from_field ? total : 0u, free == 0u ? 1u : free};
    /* the solver has shown that a material makes room when there is none */
    return special_check(&search.procedure, &in, &verdict) == SPECIAL_ALLOWED;
}

int board_begin_summon(DuelBoard *board, BoardSummonKind kind, uint8_t side, InstanceId monster) {
    BoardSummon *summon = &board->fx.summon;
    memset(summon, 0, sizeof *summon);
    summon->kind = (uint8_t)kind;
    summon->side = side;
    return board_current_ref(board, monster, &summon->monster);
}

static int materials_complete(const DuelSessionState *s, const BoardSummon *summon,
                              const CardFacts *facts) {
    if (summon->kind == BOARD_SUMMON_RITUAL) {
        return count_tributes(s, summon, (InstanceId){0u}).chosen >= facts->level;
    }
    uint32_t total = 0u;
    for (uint32_t i = 0u; i < facts->recipe.slot_count; i++) {
        total += facts->recipe.slot[i].count;
    }
    return summon->count >= total;
}

static int use_material(DuelSessionState *s, StepContext *ctx, InstanceId card, uint8_t consume) {
    ZoneKind dest = consume == PROC_BANISH           ? ZONE_BANISHED
                    : consume == PROC_RETURN_TO_DECK ? ZONE_DECK
                                                     : ZONE_GRAVEYARD;
    if (!board_move_card(s, ctx, card, dest, CAUSE_RULE, 0)) {
        return 0;
    }
    ZoneId at = {0u, 0u};
    return zones_locate(&s->board.zones, card, &at) == ZONES_OK &&
           (at.kind != (uint8_t)ZONE_DECK || board_shuffle(&s->board, ctx, at.player));
}

static int complete_summon(DuelSessionState *s, StepContext *ctx, uint32_t link,
                           const CardFacts *facts) {
    BoardSummon summon = s->board.fx.summon;
    static const uint32_t ROUTE[] = {0u, WINDOW_FUSION, WINDOW_SPECIAL, WINDOW_SPECIAL,
                                     WINDOW_CONTACT};
    Arrival how = {ROUTE[summon.kind], summon.count, link, CAUSE_SPECIAL_SUMMON};
    int direct = summon.kind == BOARD_SUMMON_SPECIAL || summon.kind == BOARD_SUMMON_CONTACT;
    memset(&s->board.fx.summon, 0, sizeof s->board.fx.summon);
    for (uint32_t i = 0u; i < summon.count; i++) {
        if (!use_material(s, ctx, summon.material[i],
                          direct ? facts->recipe.consume : (uint8_t)PROC_TO_GRAVEYARD)) {
            return 0;
        }
    }
    return arrive(s, ctx, summon.side, summon.monster.instance, &how);
}

int board_summon_step(DuelSessionState *s, StepContext *ctx, RuleOutput *out, uint32_t link) {
    const BoardSummon *summon = &s->board.fx.summon;
    CardFacts facts;
    int none = 0;
    if (!board_facts(s, summon->monster.instance, &facts)) {
        return 0;
    }
    if (materials_complete(s, summon, &facts)) {
        return complete_summon(s, ctx, link, &facts);
    }
    return board_select(s, out, BOARD_ASK_MATERIAL, summon->side, 1u, &none) && !none;
}
