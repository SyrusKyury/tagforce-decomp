#include <stddef.h>
#include <string.h>

#include "../status/recompute/duel_recompute.h"
#include "duel_board_internal.h"

/* Lifts a printed value before the statuses are added, so that status_effective cannot clamp a
 * partial sum that a continuous effect would bring back above zero. */
#define LIFT 100000000

ZoneId board_side_zone(uint8_t side, ZoneKind kind) {
    return (ZoneId){side, (uint8_t)kind};
}

int board_current_ref(const DuelBoard *board, InstanceId card, CardRef *out) {
    if (card.value == 0u || card.value > board->ids.count) {
        return 0;
    }
    out->instance = card;
    out->incarnation = board->ids.incarnation[card.value - 1u];
    return 1;
}

int board_facts(const DuelSessionState *s, InstanceId card, CardFacts *out) {
    DefinitionId definition = {0u};
    memset(out, 0, sizeof *out);
    return ids_definition_of(&s->board.ids, card, &definition) == IDS_OK &&
           s->catalog.facts(s->catalog.data, definition, out) == 0;
}

int board_is_at(const DuelBoard *board, InstanceId card, ZoneId zone) {
    ZoneId at = {0u, 0u};
    return zones_locate(&board->zones, card, &at) == ZONES_OK && at.player == zone.player &&
           at.kind == zone.kind;
}

int board_in_hand(const DuelBoard *board, uint8_t side, InstanceId card) {
    return board_is_at(board, card, board_zone(board, board_active_seat(board, side), ZONE_HAND));
}

int board_on_field(const DuelBoard *board, InstanceId card, ZoneId *at) {
    return zones_locate(&board->zones, card, at) == ZONES_OK &&
           zones_is_slot_zone((ZoneKind)at->kind);
}

uint32_t board_free_slots(const DuelBoard *board, uint8_t side, ZoneKind kind) {
    return zones_capacity(kind) - zones_count(&board->zones, board_side_zone(side, kind));
}

uint32_t board_free_slot(const DuelBoard *board, ZoneId zone) {
    uint32_t slots = zones_capacity((ZoneKind)zone.kind);
    uint32_t slot = 0u;
    InstanceId occupant = {0u};
    while (slot < slots && zones_at(&board->zones, zone, slot, &occupant) == ZONES_OK) {
        slot++;
    }
    return slot;
}

int board_can_see(const DuelBoard *board, uint8_t seat, InstanceId card) {
    ZoneId at = {0u, 0u};
    if (board == NULL || zones_locate(&board->zones, card, &at) != ZONES_OK) {
        return 0;
    }
    switch (at.kind) {
    case ZONE_DECK:
        return 0;
    case ZONE_HAND:
    case ZONE_EXTRA:
        return at.player == seat;
    default:
        return !board->face_down[card.value - 1u] ||
               (seat < board->layout.player_count &&
                at.player == board_zone(board, seat, ZONE_GRAVEYARD).player);
    }
}

/* A card whose activation is still on the chain has no continuous effect yet. */
static int is_being_activated(const DuelBoard *board, const CardFacts *facts, InstanceId card) {
    const BoardChain *fx = &board->fx;
    for (uint32_t i = 0u; i < fx->chain.count; i++) {
        if (fx->link[i].card.instance.value == card.value &&
            facts->effect[fx->link[i].effect].placement != EFFECT_IS_SPENT) {
            return 1;
        }
    }
    return 0;
}

int board_next_active(const DuelSessionState *s, BoardFieldCursor *cursor, CardFacts *facts) {
    static const ZoneKind KINDS[3] = {ZONE_MONSTER, ZONE_SPELL_TRAP, ZONE_FIELD};
    while (cursor->next < BOARD_SIDES * 3u * ORD_SLOTS) {
        uint32_t n = cursor->next++;
        cursor->side = (uint8_t)(n / (3u * ORD_SLOTS));
        ZoneKind kind = KINDS[n / ORD_SLOTS % 3u];
        if (n % ORD_SLOTS >= zones_capacity(kind) ||
            zones_at(&s->board.zones, board_side_zone(cursor->side, kind), n % ORD_SLOTS,
                     &cursor->card) != ZONES_OK ||
            s->board.face_down[cursor->card.value - 1u] || !board_facts(s, cursor->card, facts)) {
            continue;
        }
        if (facts->is_monster || !is_being_activated(&s->board, facts, cursor->card)) {
            return 1;
        }
    }
    return 0;
}

static int side_matches(uint8_t who, int own) {
    return who == EFFECT_BOTH || (who == EFFECT_SELF) == own;
}

/* Whether aura `a` of the card at `cursor` reaches the monster `card` of `side`. */
static int aura_reaches(const DuelSessionState *s, const BoardFieldCursor *cursor,
                        const EffectAura *a, InstanceId card, uint8_t side) {
    switch (a->scope) {
    case EFFECT_AURA_SELF:
        return cursor->card.value == card.value;
    case EFFECT_AURA_EQUIPPED:
        return s->board.equipped_to[cursor->card.value - 1u] == card.value;
    case EFFECT_AURA_MONSTERS:
        return side_matches(a->who, side == cursor->side) && !s->board.face_down[card.value - 1u] &&
               board_passes_filter(s, cursor->card, &a->filter, card, 1);
    default:
        return 0;
    }
}

/* EFFECT_PASSIVE_UNAFFECTED_* that keeps an effect of this card away, or 0. */
static uint32_t immunity_against(const CardFacts *source) {
    if (source->is_monster || source->effect_count == 0u) {
        return 0u;
    }
    uint8_t timing = source->effect[0].timing;
    return timing == EFFECT_TRAP || timing == EFFECT_COUNTER_TRAP
               ? EFFECT_PASSIVE_UNAFFECTED_BY_TRAPS
               : EFFECT_PASSIVE_UNAFFECTED_BY_SPELLS;
}

int board_is_immune(const DuelSessionState *s, InstanceId card, const CardFacts *source) {
    return (board_passives(s, card) & immunity_against(source)) != 0u;
}

uint32_t board_passives(const DuelSessionState *s, InstanceId card) {
    ZoneId at = {0u, 0u};
    uint32_t passives = 0u;
    CardFacts facts;
    if (s == NULL || zones_locate(&s->board.zones, card, &at) != ZONES_OK ||
        at.kind != (uint8_t)ZONE_MONSTER || s->board.face_down[card.value - 1u]) {
        return 0u;
    }
    /* monsters first: they decide whether Spell and Trap cards reach this one at all */
    for (uint32_t pass = 0u; pass < 2u; pass++) {
        uint32_t immunity = passives;
        BoardFieldCursor cursor = {0u, 0u, {0u}};
        while (board_next_active(s, &cursor, &facts)) {
            if ((facts.is_monster != 0u) != (pass == 0u) ||
                (immunity & immunity_against(&facts)) != 0u) {
                continue;
            }
            for (uint32_t i = 0u; i < facts.aura_count; i++) {
                if (facts.aura[i].passives != 0u &&
                    aura_reaches(s, &cursor, &facts.aura[i], card, at.player)) {
                    passives |= facts.aura[i].passives;
                }
            }
        }
    }
    return passives;
}

static void add_aura(const DuelSessionState *s, const BoardFieldCursor *cursor, uint32_t index,
                     const EffectAura *aura, int64_t *atk, int64_t *def) {
    int32_t more_atk = aura->atk;
    int32_t more_def = aura->def;
    if (aura->scripted) {
        EffectCall call;
        memset(&call, 0, sizeof call);
        call.card = cursor->card;
        call.effect = (uint8_t)index;
        call.side = cursor->side;
        if (s->catalog.hooks.aura == NULL ||
            ids_definition_of(&s->board.ids, cursor->card, &call.definition) != IDS_OK ||
            s->catalog.hooks.aura(s->catalog.data, s, &call, &more_atk, &more_def) != 0) {
            return;
        }
    }
    *atk += more_atk;
    *def += more_def;
}

static int32_t clamp_stat(int64_t value) {
    return value < 0 ? 0 : value > EFFECT_MAX_AMOUNT ? EFFECT_MAX_AMOUNT : (int32_t)value;
}

int board_stats(const DuelSessionState *s, InstanceId card, int32_t *atk, int32_t *def) {
    CardFacts facts;
    CardRef held;
    Effective with_statuses;
    ZoneId at = {0u, 0u};
    if (s == NULL || atk == NULL || def == NULL || !board_current_ref(&s->board, card, &held) ||
        !board_facts(s, card, &facts) || !facts.is_monster) {
        return 0;
    }
    *atk = facts.atk;
    *def = facts.def;
    if (zones_locate(&s->board.zones, card, &at) != ZONES_OK || at.kind != (uint8_t)ZONE_MONSTER) {
        return 1;
    }
    int64_t sum_atk = -(int64_t)LIFT;
    int64_t sum_def = -(int64_t)LIFT;
    if (status_effective(&s->board.statuses, held, STATUS_ATK, facts.atk + LIFT, &with_statuses) !=
        RECOMPUTE_OK) {
        return 0;
    }
    sum_atk += with_statuses.value;
    if (status_effective(&s->board.statuses, held, STATUS_DEF, facts.def + LIFT, &with_statuses) !=
        RECOMPUTE_OK) {
        return 0;
    }
    sum_def += with_statuses.value;
    uint32_t passives = board_passives(s, card);
    BoardFieldCursor cursor = {0u, 0u, {0u}};
    while (board_next_active(s, &cursor, &facts)) {
        if ((passives & immunity_against(&facts)) != 0u) {
            continue;
        }
        for (uint32_t i = 0u; i < facts.aura_count; i++) {
            if (aura_reaches(s, &cursor, &facts.aura[i], card, at.player)) {
                add_aura(s, &cursor, i, &facts.aura[i], &sum_atk, &sum_def);
            }
        }
    }
    *atk = clamp_stat(sum_atk);
    *def = clamp_stat(sum_def);
    return 1;
}

static int kind_matches(const CardFacts *facts, uint8_t kind) {
    if (kind == EFFECT_KIND_ANY) {
        return 1;
    }
    if (facts->is_monster || kind == EFFECT_KIND_MONSTER) {
        return facts->is_monster && kind == EFFECT_KIND_MONSTER;
    }
    uint8_t timing = facts->effect_count > 0u ? facts->effect[0].timing : (uint8_t)EFFECT_NONE;
    int trap = timing == EFFECT_TRAP || timing == EFFECT_COUNTER_TRAP;
    return trap == (kind == EFFECT_KIND_TRAP);
}

/* The filter looks at something a face-down card does not show. */
static int filter_needs_identity(const EffectFilter *f) {
    return f->race != 0u || f->attribute != 0u || f->level_min != 0u || f->level_max != 0u ||
           f->has_atk_max || f->atk_min != 0u || f->archetypes != 0u || f->definition != 0u;
}

int board_passes_filter(const DuelSessionState *s, InstanceId source, const EffectFilter *f,
                        InstanceId card, int printed) {
    const DuelBoard *board = &s->board;
    CardFacts facts;
    DefinitionId definition = {0u};
    if (!board_facts(s, card, &facts) ||
        ids_definition_of(&board->ids, card, &definition) != IDS_OK ||
        !kind_matches(&facts, f->kind)) {
        return 0;
    }
    int down = board->face_down[card.value - 1u] != 0u;
    int defends = board->in_defense[card.value - 1u] != 0u;
    if ((f->other && card.value == source.value) || (f->face != 0u && (f->face == 2u) != down) ||
        (f->position != 0u && (f->position == 2u) != defends) ||
        (down && filter_needs_identity(f)) || (f->race != 0u && f->race != facts.race) ||
        (f->attribute != 0u && f->attribute != facts.attribute) || facts.level < f->level_min ||
        (f->level_max != 0u && facts.level > f->level_max) ||
        (f->archetypes != 0u && (f->archetypes & facts.archetypes) == 0u) ||
        (f->definition != 0u && f->definition != definition.value)) {
        return 0;
    }
    if (f->summonable && !board_may_be_special_summoned(s, card)) {
        return 0;
    }
    if (f->atk_min == 0u && !f->has_atk_max) {
        return 1;
    }
    int32_t atk = facts.atk;
    int32_t def = 0;
    if (!facts.is_monster || (!printed && !board_stats(s, card, &atk, &def))) {
        return 0;
    }
    return (uint32_t)atk >= f->atk_min && (!f->has_atk_max || (uint32_t)atk <= f->atk_max);
}

static int recipe_valid(const CardFacts *facts) {
    const CardRecipe *r = &facts->recipe;
    if (r->when != CARD_WAY_ALWAYS &&
        (r->kind != CARD_RECIPE_SPECIAL || r->when > CARD_WAY_ONLY_THEIR_MONSTERS)) {
        return 0;
    }
    if (r->kind == CARD_RECIPE_NONE) {
        return r->slot_count == 0u && r->contact == 0u;
    }
    if (!facts->is_monster || r->kind > CARD_RECIPE_SPECIAL || r->contact > 1u ||
        (r->contact && r->kind != CARD_RECIPE_FUSION) || r->slot_count > PROC_MAX_SLOTS) {
        return 0;
    }
    if (r->kind == CARD_RECIPE_RITUAL) {
        return r->slot_count == 0u;
    }
    uint32_t total = 0u;
    for (uint32_t i = 0u; i < r->slot_count; i++) {
        const SlotConstraint *k = &r->slot[i].constraint;
        if (r->slot[i].count == 0u || (k->level_max != 0u && k->level_max < k->level_min)) {
            return 0;
        }
        total += r->slot[i].count;
    }
    int direct = r->contact || r->kind == CARD_RECIPE_SPECIAL;
    return (total >= 1u || r->when != CARD_WAY_ALWAYS) && total <= SOLVER_MAX_POSITIONS &&
           (!direct || (r->consume >= PROC_TO_GRAVEYARD && r->consume <= PROC_RETURN_TO_DECK));
}

static int is_pile(uint8_t kind) {
    return kind < (uint8_t)ZONE_KIND_COUNT && !zones_is_slot_zone((ZoneKind)kind);
}

int board_card_valid(const CardFacts *facts) {
    if (facts->effect_count > CARD_EFFECTS_MAX || facts->aura_count > CARD_AURAS_MAX ||
        !recipe_valid(facts) || (facts->is_monster && (facts->level < 1u || facts->level > 12u))) {
        return 0;
    }
    int stays = 0;
    for (uint32_t i = 0u; i < facts->effect_count; i++) {
        const EffectPlan *plan = &facts->effect[i];
        int activation = !facts->is_monster && i == 0u;
        if (!effect_plan_valid(plan) || effect_is_spell_trap(plan->timing) != activation ||
            (!facts->is_monster && plan->timing == EFFECT_QUICK)) {
            return 0;
        }
        stays |= plan->placement != EFFECT_IS_SPENT;
    }
    int equip = facts->effect_count > 0u && facts->effect[0].placement == EFFECT_IS_EQUIP;
    for (uint32_t i = 0u; i < facts->aura_count; i++) {
        uint8_t scope = facts->aura[i].scope;
        if (!effect_aura_valid(&facts->aura[i]) || (scope == EFFECT_AURA_EQUIPPED && !equip) ||
            (scope == EFFECT_AURA_SELF && !facts->is_monster)) {
            return 0;
        }
    }
    const CardRedirect *r = &facts->redirect;
    if (r->active &&
        (r->who > EFFECT_BOTH || r->from == r->to || !is_pile(r->from) || !is_pile(r->to))) {
        return 0;
    }
    /* a card that is spent has no time for a second or a continuous effect */
    return facts->is_monster || stays ||
           (facts->effect_count <= 1u && facts->aura_count == 0u && !r->active);
}
