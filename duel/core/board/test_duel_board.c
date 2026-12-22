#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../execution/serialize/duel_serialize.h"
#include "duel_board.h"
#include "duel_board_cp.h"
#include "test_board_effects.h"

#define CHECK(cond)                                                                                \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);                                  \
            exit(1);                                                                               \
        }                                                                                          \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

#define DECK 20u

static DuelSessionState duel, other, scratch;
static uint8_t saved[BOARD_CP_MAX], again[BOARD_CP_MAX];
static uint32_t decks[4][DECK];

/* Synthetic cards. Definition = 1000 * level + ATK / 10; definition 9 is not a monster. */
static int facts(const void *catalog, DefinitionId definition, CardFacts *out) {
    (void)catalog;
    memset(out, 0, sizeof *out);
    if (definition.value == 9u) {
        return 0;
    }
    out->is_monster = 1u;
    out->level = definition.value / 1000u;
    out->atk = (int32_t)(definition.value % 1000u) * 10;
    return out->level < 1u || out->level > 12u;
}

static const CardCatalog CATALOG = {facts, NULL, 77u, {NULL, NULL, NULL}};

static BoardSetup setup_with(uint8_t seats, const uint32_t *definition_of_seat) {
    BoardSetup setup;
    memset(&setup, 0, sizeof setup);
    setup.seat_count = seats;
    setup.life_points = 8000;
    setup.opening_hand = 5u;
    setup.max_turns = 60u;
    setup.seed = 1234u;
    for (uint32_t seat = 0u; seat < seats; seat++) {
        for (uint32_t i = 0u; i < DECK; i++) {
            decks[seat][i] = definition_of_seat[seat];
        }
        setup.deck[seat] = (BoardDeck){decks[seat], DECK};
    }
    return setup;
}

static BoardStatus act(DuelSessionState *s, uint16_t kind, uint32_t p0, uint32_t p1) {
    SubmittedDecision who = {s->core.pending.id, s->core.pending.revision, s->core.pending.actor};
    Action action = {kind, {p0, p1}};
    BoardStatus st = board_submit(s, &who, &action);
    CHECK(board_invariant_holds(s));
    if (st == BOARD_OK) {
        st = board_advance(s);
        CHECK(board_invariant_holds(s));
    }
    return st;
}

static InstanceId at(const DuelSessionState *s, ZoneId zone, uint32_t position) {
    InstanceId card = {0u};
    (void)zones_at(&s->board.zones, zone, position, &card);
    return card;
}

static InstanceId first_in_hand(const DuelSessionState *s) {
    return at(s,
              board_zone(&s->board, board_active_seat(&s->board, s->board.turn.player), ZONE_HAND),
              0u);
}

static uint32_t events_of(const DuelSessionState *s, uint16_t kind) {
    uint32_t n = 0u;
    for (uint32_t i = 0u; i < s->core.journal.committed; i++) {
        n += s->core.journal.events[i].kind == kind ? 1u : 0u;
    }
    return n;
}

static void begin(DuelSessionState *s, uint8_t seats, const uint32_t *definitions) {
    BoardSetup setup = setup_with(seats, definitions);
    CHECK(board_start(s, &setup, &CATALOG) == BOARD_OK && board_invariant_holds(s));
    CHECK(board_advance(s) == BOARD_WAITING && s->board.turn.phase == PHASE_MAIN1);
}

static void save_and_restore(DuelSessionState *from, DuelSessionState *to) {
    size_t n = 0u, m = 0u;
    CHECK(board_cp_write(from, saved, sizeof saved, &n) == BOARD_CP_OK);
    memset(to, 0xA5, sizeof *to);
    to->catalog = CATALOG;
    CHECK(board_cp_restore(to, &scratch, saved, n) == BOARD_CP_OK);
    CHECK(board_cp_write(to, again, sizeof again, &m) == BOARD_CP_OK && m == n &&
          memcmp(saved, again, n) == 0);
    CHECK(to->rng.seed == from->rng.seed && to->rng.cursor == from->rng.cursor &&
          from->rng.cursor > 0u);
    CHECK(to->core.pending.id.value == from->core.pending.id.value &&
          to->board.lp[0] == from->board.lp[0] && to->board.lp[1] == from->board.lp[1]);
}

/* Draw, summon, attack, life points and victory in one duel. */
static void test_a_duel_is_played_to_its_end(void) {
    static const uint32_t CARDS[2] = {4180u, 4100u}; /* ATK 1800 against ATK 1000 */
    begin(&duel, 2u, CARDS);
    CHECK(zones_count(&duel.board.zones, (ZoneId){0u, ZONE_HAND}) == 6u &&
          zones_count(&duel.board.zones, (ZoneId){0u, ZONE_DECK}) == 14u);
    CHECK(zones_count(&duel.board.zones, (ZoneId){1u, ZONE_HAND}) == 5u);
    InstanceId attacker = first_in_hand(&duel);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, attacker.value, 0u) == BOARD_WAITING);
    CHECK(at(&duel, (ZoneId){0u, ZONE_MONSTER}, 0u).value == attacker.value &&
          events_of(&duel, JOURNAL_KIND_SUMMON) == 1u);
    CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_WAITING &&
          duel.board.turn.turn == 2u && duel.core.pending.actor.value == 1u);
    InstanceId victim = first_in_hand(&duel);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, victim.value, 0u) == BOARD_WAITING);
    CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_NEXT_PHASE, 0u, 0u) == BOARD_WAITING);
    CHECK(act(&duel, BOARD_ACTION_ATTACK, attacker.value, victim.value) == BOARD_WAITING);
    CHECK(duel.board.lp[1] == 7200 && duel.board.lp[0] == 8000);
    CHECK(at(&duel, (ZoneId){1u, ZONE_GRAVEYARD}, 0u).value == victim.value &&
          events_of(&duel, JOURNAL_KIND_DESTROYED) == 1u);
    CHECK(act(&duel, BOARD_ACTION_ATTACK, attacker.value, 0u) ==
          BOARD_ILLEGAL); /* one attack per turn */
    uint32_t guard = 0u;
    BoardStatus st = BOARD_WAITING;
    while (st == BOARD_WAITING && guard++ < 60u) {
        st = act(&duel, BOARD_ACTION_END_TURN, 0u, 0u);
        if (st == BOARD_WAITING && duel.board.turn.player == 0u) {
            CHECK(act(&duel, BOARD_ACTION_NEXT_PHASE, 0u, 0u) == BOARD_WAITING);
            st = act(&duel, BOARD_ACTION_ATTACK, attacker.value, 0u);
        }
    }
    CHECK(st == BOARD_FINISHED && duel.board.finish == BOARD_WON_BY_LIFE_POINTS &&
          duel.board.winner == 0u && duel.board.lp[1] == 0);
    CHECK(board_advance(&duel) == BOARD_FINISHED && events_of(&duel, JOURNAL_KIND_FINISHED) == 1u);
    PASS("a_duel_runs_from_the_draw_through_summons_and_battles_to_a_win_on_life_points");
}

/* The defect that started this module: a summon counted as a random draw. */
static void test_random_draws_replay_in_a_real_duel(void) {
    static const uint32_t CARDS[2] = {4180u, 4100u};
    uint32_t bounds[2u * DECK];
    size_t n = 0u;
    uint32_t bad = 0u;
    begin(&duel, 2u, CARDS);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, first_in_hand(&duel).value, 0u) == BOARD_WAITING);
    for (uint32_t seat = 0u; seat < 2u; seat++) {
        for (uint32_t last = DECK; last > 1u; last--) {
            bounds[n++] = last;
        }
    }
    CHECK(rngrec_count(&duel.core.journal) == n);
    CHECK(rngrec_replay(1234u, &duel.core.journal, bounds, n, &bad) == RNGREC_OK);
    PASS("the_recorded_random_draws_replay_when_the_journal_also_holds_summons_and_phases");
}

/* Plays the same script on the original and on a copy restored at every decision. */
static void test_restore_at_every_decision_continues_identically(void) {
    static const uint32_t CARDS[4] = {4180u, 4100u, 4150u, 4000u};
    size_t n = 0u, m = 0u;
    begin(&duel, 4u, CARDS);
    begin(&other, 4u, CARDS);
    for (uint32_t i = 0u; i < 120u && duel.board.finish == BOARD_RUNNING; i++) {
        static DuelSessionState restored;
        save_and_restore(&other, &restored);
        memcpy(&other, &restored, sizeof other);
        uint8_t side = duel.board.turn.player;
        ZoneId mine = {side, ZONE_MONSTER}, theirs = {(uint8_t)(1u - side), ZONE_MONSTER};
        uint16_t kind = BOARD_ACTION_NEXT_PHASE;
        uint32_t p0 = 0u, p1 = 0u;
        if (duel.board.turn.phase == PHASE_MAIN1 && !duel.board.ordinary.used[side] &&
            zones_count(&duel.board.zones, mine) < 5u) {
            kind = BOARD_ACTION_SUMMON;
            p0 = first_in_hand(&duel).value;
        } else if (duel.board.turn.phase == PHASE_BATTLE && duel.board.turn.turn > 1u) {
            for (uint32_t slot = 0u; slot < 5u && p0 == 0u; slot++) {
                InstanceId card = at(&duel, mine, slot);
                p0 = card.value != 0u &&
                             duel.board.attacked_turn[card.value - 1u] != duel.board.turn.turn
                         ? card.value
                         : 0u;
            }
            for (uint32_t slot = 0u; slot < 5u && p1 == 0u; slot++) {
                p1 = at(&duel, theirs, slot).value;
            }
            kind = p0 != 0u ? BOARD_ACTION_ATTACK : BOARD_ACTION_NEXT_PHASE;
            p1 = p0 != 0u ? p1 : 0u;
        }
        BoardStatus a = act(&duel, kind, p0, p1);
        CHECK(a == act(&other, kind, p0, p1) && a != BOARD_ILLEGAL && a != BOARD_FAULT);
    }
    CHECK(events_of(&duel, JOURNAL_KIND_ATTACK) > 0u &&
          events_of(&duel, JOURNAL_KIND_DESTROYED) > 0u);
    CHECK(board_cp_write(&duel, saved, sizeof saved, &n) == BOARD_CP_OK &&
          board_cp_write(&other, again, sizeof again, &m) == BOARD_CP_OK);
    CHECK(n == m && memcmp(saved, again, n) == 0);
    PASS("a_tag_duel_restored_at_every_decision_ends_in_the_same_bytes_as_one_never_interrupted");
}

static void test_tag_seats_follow_the_original_table(void) {
    static const uint32_t CARDS[4] = {4180u, 4100u, 4150u, 4090u};
    static const uint8_t EXPECTED[2][8] = {{0u, 1u, 2u, 3u, 0u, 1u, 2u, 3u},
                                           {1u, 0u, 3u, 2u, 1u, 0u, 3u, 2u}};
    for (uint8_t first = 0u; first < 2u; first++) {
        BoardSetup setup = setup_with(4u, CARDS);
        setup.first_side = first;
        CHECK(board_start(&duel, &setup, &CATALOG) == BOARD_OK &&
              board_advance(&duel) == BOARD_WAITING);
        for (uint32_t t = 0u; t < 8u; t++) {
            CHECK(duel.core.pending.actor.value == EXPECTED[first][t]);
            if (t == 0u) {
                CHECK(act(&duel, BOARD_ACTION_SUMMON, first_in_hand(&duel).value, 0u) ==
                      BOARD_WAITING);
            }
            CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_WAITING);
        }
    }
    /* the whole of duel_tag_slot, including the side that is not playing: [starting
     * side][side][turn & 3] */
    static const uint8_t TABLE[2][2][4] = {{{0u, 0u, 2u, 2u}, {3u, 1u, 1u, 3u}},
                                           {{2u, 0u, 0u, 2u}, {1u, 1u, 3u, 3u}}};
    begin(&duel, 4u, CARDS);
    for (uint32_t k = 0u; k < 16u; k++) {
        duel.board.first_side = (uint8_t)(k >> 3);
        duel.board.turn.turn = (k & 3u) + 1u;
        CHECK(board_active_seat(&duel.board, (uint8_t)(k >> 2 & 1u)) ==
              TABLE[k >> 3][k >> 2 & 1u][k & 3u]);
    }
    /* partners share the field, not the hand */
    begin(&duel, 4u, CARDS);
    InstanceId card = first_in_hand(&duel);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, card.value, 0u) == BOARD_WAITING);
    CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_WAITING);
    CHECK(duel.core.pending.actor.value == 2u &&
          act(&duel, BOARD_ACTION_SUMMON, at(&duel, (ZoneId){0u, ZONE_HAND}, 0u).value, 0u) ==
              BOARD_ILLEGAL);
    CHECK(act(&duel, BOARD_ACTION_NEXT_PHASE, 0u, 0u) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_ATTACK, card.value, 0u) == BOARD_WAITING);
    CHECK(duel.board.lp[1] == 6200);
    CHECK(board_zone(&duel.board, 2u, ZONE_GRAVEYARD).player == 0u &&
          board_zone(&duel.board, 2u, ZONE_DECK).player == 2u);
    CHECK(board_zone(&duel.board, 4u, ZONE_DECK).player == TEAMS_NONE &&
          board_active_seat(NULL, 0u) == TEAMS_NONE);
    PASS("tag_partners_alternate_like_the_original_and_share_field_and_life_points_but_not_the_"
         "hand");
}

static void test_refused_actions_change_nothing(void) {
    static const uint32_t CARDS[2] = {
        7250u, 9u}; /* level 7 needs two tributes; seat 1 holds no monsters */
    size_t n = 0u, m = 0u;
    begin(&duel, 2u, CARDS);
    CHECK(board_cp_write(&duel, saved, sizeof saved, &n) == BOARD_CP_OK);
    uint32_t card = first_in_hand(&duel).value;
    CHECK(act(&duel, BOARD_ACTION_SUMMON, card, 0u) == BOARD_ILLEGAL &&
          act(&duel, BOARD_ACTION_SUMMON, card, 3u) == BOARD_ILLEGAL);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, card, 1u << 5) == BOARD_ILLEGAL &&
          act(&duel, BOARD_ACTION_SUMMON, 0u, 0u) == BOARD_ILLEGAL);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, 5000u, 0u) == BOARD_ILLEGAL &&
          act(&duel, BOARD_ACTION_ATTACK, card, 0u) == BOARD_ILLEGAL);
    CHECK(act(&duel, 0u, 0u, 0u) == BOARD_ILLEGAL &&
          act(&duel, BOARD_ACTION_END_TURN, 1u, 0u) == BOARD_ILLEGAL);
    SubmittedDecision who = {duel.core.pending.id, duel.core.pending.revision, {1u}};
    Action end = {BOARD_ACTION_END_TURN, {0u, 0u}};
    CHECK(board_submit(&duel, &who, &end) == BOARD_STALE);
    who.actor.value = 0u;
    who.revision += 1u;
    CHECK(board_submit(&duel, &who, &end) == BOARD_STALE &&
          board_submit(&duel, NULL, &end) == BOARD_INVALID_ARGUMENT);
    CHECK(board_cp_write(&duel, again, sizeof again, &m) == BOARD_CP_OK && n == m &&
          memcmp(saved, again, n) == 0);
    CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_WAITING);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, first_in_hand(&duel).value, 0u) == BOARD_ILLEGAL);
    PASS("refused_and_stale_actions_leave_every_byte_of_the_duel_unchanged");
}

static void test_tributes_and_statuses(void) {
    static const uint32_t CARDS[2] = {4100u, 4120u};
    begin(&duel, 2u, CARDS);
    InstanceId tribute = first_in_hand(&duel);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, tribute.value, 0u) == BOARD_WAITING);
    CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_WAITING);
    InstanceId foe = first_in_hand(&duel);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, foe.value, 0u) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_WAITING);
    /* +500 until the end of this turn: 1000 becomes 1500 and beats 1200 */
    StatusSpec boost;
    StatusId id;
    memset(&boost, 0, sizeof boost);
    boost.source_effect = 1u;
    boost.beneficiary = (CardRef){tribute, duel.board.ids.incarnation[tribute.value - 1u]};
    boost.kind = STATUS_ATK;
    boost.value = 500;
    boost.reset = STATUS_RESET_ON_LEAVE;
    CHECK(status_apply(&duel.board.statuses, &boost, &id) == STATUS_OK);
    CHECK(sched_add(&duel.board.schedule, id, SCHED_TURN_CLOSE, 0u, 0u, 1u, duel.board.turn.turn,
                    1) == TIME_OK);
    save_and_restore(&duel, &other);
    CHECK(act(&other, BOARD_ACTION_NEXT_PHASE, 0u, 0u) == BOARD_WAITING &&
          act(&other, BOARD_ACTION_ATTACK, tribute.value, foe.value) == BOARD_WAITING);
    CHECK(other.board.lp[1] == 7700 && status_count_in(&other.board.statuses, STATUS_ACTIVE) == 1u);
    CHECK(act(&other, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_WAITING &&
          status_count_in(&other.board.statuses, STATUS_EXPIRED) == 1u);
    /* a tribute summon sends the tribute to the graveyard, and its status ends with it */
    uint32_t big = first_in_hand(&duel).value;
    duel.board.ids.definition[big - 1u].value = 5200u;
    CHECK(act(&duel, BOARD_ACTION_SUMMON, big, 0u) == BOARD_ILLEGAL &&
          act(&duel, BOARD_ACTION_SUMMON, big, 1u) == BOARD_WAITING);
    CHECK(at(&duel, (ZoneId){0u, ZONE_MONSTER}, 0u).value == big &&
          at(&duel, (ZoneId){0u, ZONE_GRAVEYARD}, 0u).value == tribute.value);
    CHECK(status_count_in(&duel.board.statuses, STATUS_ACTIVE) == 0u &&
          sched_pending(&duel.board.schedule) == 0u);
    PASS("a_restored_status_changes_the_battle_and_ends_with_the_turn_or_with_its_card");
}

static void test_deck_out_turn_limit_and_zero_attack(void) {
    static const uint32_t CARDS[2] = {4000u, 4000u};
    begin(&duel, 2u, CARDS);
    InstanceId mine = first_in_hand(&duel);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, mine.value, 0u) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_WAITING);
    InstanceId foe = first_in_hand(&duel);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, foe.value, 0u) == BOARD_WAITING &&
          act(&duel, BOARD_ACTION_NEXT_PHASE, 0u, 0u) == BOARD_WAITING);
    CHECK(act(&duel, BOARD_ACTION_ATTACK, foe.value, mine.value) == BOARD_WAITING);
    CHECK(events_of(&duel, JOURNAL_KIND_DESTROYED) == 0u && duel.board.lp[0] == 8000 &&
          duel.board.lp[1] == 8000);
    BoardStatus st = BOARD_WAITING;
    while (st == BOARD_WAITING) {
        st = act(&duel, BOARD_ACTION_END_TURN, 0u, 0u);
    }
    CHECK(st == BOARD_FINISHED && duel.board.finish == BOARD_WON_BY_DECK_OUT &&
          duel.board.winner == 1u);
    save_and_restore(&duel, &other);
    CHECK(board_advance(&other) == BOARD_FINISHED);
    PASS("an_empty_deck_loses_and_zero_against_zero_destroys_nobody");
}

/* Recomputes the hash so that the content checks, not the hash, must refuse the file. */
static void reseal(uint8_t *data, size_t length) {
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, data, length - SHA256_DIGEST_SIZE);
    sha256_final(&sha, data + length - SHA256_DIGEST_SIZE);
}

static void test_damaged_checkpoints(void) {
    static const uint32_t CARDS[2] = {4180u, 4100u};
    static DuelSessionState before;
    size_t n = 0u;
    uint32_t refused = 0u;
    begin(&duel, 2u, CARDS);
    begin(&other, 2u, CARDS);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, first_in_hand(&duel).value, 0u) == BOARD_WAITING);
    CHECK(board_cp_write(&duel, saved, sizeof saved, &n) == BOARD_CP_OK);
    memcpy(&before, &other, sizeof before);
    CHECK(board_cp_restore(&other, &scratch, saved, n - 1u) == BOARD_CP_BAD_FORMAT &&
          board_cp_restore(&other, &scratch, saved, 10u) == BOARD_CP_BAD_FORMAT);
    saved[n / 2u] ^= 1u;
    CHECK(board_cp_restore(&other, &scratch, saved, n) == BOARD_CP_BAD_HASH);
    saved[n / 2u] ^= 1u;
    saved[4] = 1u;
    CHECK(board_cp_restore(&other, &scratch, saved, n) == BOARD_CP_BAD_VERSION);
    saved[4] = BOARD_CP_VERSION;
    other.catalog.identity = 78u;
    CHECK(board_cp_restore(&other, &scratch, saved, n) == BOARD_CP_OTHER_CATALOG);
    other.catalog.identity = 77u;
    for (size_t i = 20u; i < n - SHA256_DIGEST_SIZE;
         i++) { /* every byte of the body, with a valid hash: no crash, no bad state */
        memcpy(again, saved, n);
        again[i] ^= 0x80u;
        reseal(again, n);
        BoardCpStatus st = board_cp_restore(&other, &scratch, again, n);
        CHECK(st == BOARD_CP_OK || st == BOARD_CP_BAD_CONTENT);
        if (st == BOARD_CP_OK) {
            CHECK(board_invariant_holds(&other));
            memcpy(&other, &before, sizeof other);
        } else {
            CHECK(memcmp(&other, &before, sizeof other) == 0);
            refused++;
        }
    }
    CHECK(refused > 0u);
    CHECK(board_cp_restore(&duel, &duel, saved, n) == BOARD_CP_INVALID_ARGUMENT &&
          board_cp_restore(NULL, &scratch, saved, n) == BOARD_CP_INVALID_ARGUMENT);
    PASS("a_damaged_file_never_changes_the_session_even_when_its_hash_is_valid");
}

static void test_write_limits_and_faults(void) {
    static const uint32_t CARDS[2] = {4180u, 4100u};
    size_t n = 1u;
    begin(&duel, 2u, CARDS);
    size_t full = 0u;
    CHECK(board_cp_write(&duel, saved, sizeof saved, &full) == BOARD_CP_OK);
    for (size_t cap = 0u; cap < full; cap++) {
        CHECK(board_cp_write(&duel, again, cap, &n) == BOARD_CP_BUFFER_TOO_SMALL && n == 0u);
    }
    CHECK(board_cp_write(&duel, again, full, &n) == BOARD_CP_OK && n == full);
    CHECK(board_cp_write(NULL, saved, sizeof saved, &n) == BOARD_CP_INVALID_ARGUMENT);
    CHECK(journal_begin(&duel.core.journal) == JOURNAL_OK &&
          board_cp_write(&duel, saved, sizeof saved, &n) == BOARD_CP_NOT_SAFE);
    CHECK(journal_discard(&duel.core.journal) == JOURNAL_OK);
    /* a full journal refuses the action before it is accepted */
    uint32_t committed = duel.core.journal.committed;
    duel.core.journal.committed = JOURNAL_CAPACITY - 3u;
    CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_LIMIT && duel.core.pending.active);
    duel.core.journal.committed = committed;
    /* an action that fails while being applied leaves the board as it was and stops the duel */
    static DuelBoard before;
    uint32_t card = first_in_hand(&duel).value;
    duel.board.ids.incarnation[card - 1u].value = UINT32_MAX;
    memcpy(&before, &duel.board, sizeof before);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, card, 0u) == BOARD_FAULT &&
          memcmp(&before, &duel.board, sizeof before) == 0);
    CHECK(board_advance(&duel) == BOARD_FAULT &&
          board_cp_write(&duel, saved, sizeof saved, &n) == BOARD_CP_NOT_SAFE);
    PASS("limits_are_reported_before_acceptance_and_a_failed_application_rolls_the_board_back");
}

static void test_setup_arguments(void) {
    static const uint32_t CARDS[2] = {4180u, 4100u};
    BoardSetup setup = setup_with(2u, CARDS);
    CHECK(board_start(NULL, &setup, &CATALOG) == BOARD_INVALID_ARGUMENT &&
          board_start(&duel, &setup, NULL) == BOARD_INVALID_ARGUMENT);
    setup.seat_count = 3u;
    CHECK(board_start(&duel, &setup, &CATALOG) == BOARD_INVALID_ARGUMENT);
    setup = setup_with(2u, CARDS);
    setup.opening_hand = DECK + 1u;
    CHECK(board_start(&duel, &setup, &CATALOG) == BOARD_INVALID_ARGUMENT);
    setup = setup_with(2u, CARDS);
    decks[1][3] = 500u; /* level 0: the catalog refuses it */
    CHECK(board_start(&duel, &setup, &CATALOG) == BOARD_UNKNOWN_CARD);
    CHECK(board_advance(NULL) == BOARD_INVALID_ARGUMENT && !board_invariant_holds(NULL));
    begin(&duel, 2u, CARDS);
    duel.board.lp[0] = -1;
    CHECK(!board_invariant_holds(&duel));
    duel.board.lp[0] = 8000;
    duel.board.turn.player = 1u;
    CHECK(!board_invariant_holds(&duel));
    PASS("bad_setups_and_broken_invariants_are_reported");
}

/* Attack 1000, defense 1800 for the defender; the catalog of the other tests has no defense. */
static int guard_facts(const void *catalog, DefinitionId definition, CardFacts *out) {
    int unknown = facts(catalog, definition, out);
    out->def = 1800;
    return unknown;
}

static void test_defense_position(void) {
    static const uint32_t CARDS[2] = {4100u, 4150u};
    BoardSetup setup = setup_with(2u, CARDS);
    const CardCatalog guarded = {guard_facts, NULL, 77u, {NULL, NULL, NULL}};
    CHECK(board_start(&duel, &setup, &guarded) == BOARD_OK &&
          board_advance(&duel) == BOARD_WAITING);
    InstanceId wall = first_in_hand(&duel);
    Action probe = {BOARD_ACTION_SET_MONSTER, {wall.value, 0u}};
    CHECK(board_action_legal(&duel, &probe) && duel.board.in_defense[wall.value - 1u] == 0u);
    CHECK(act(&duel, BOARD_ACTION_SET_MONSTER, wall.value, 0u) == BOARD_WAITING);
    CHECK(duel.board.in_defense[wall.value - 1u] == 1u &&
          events_of(&duel, JOURNAL_KIND_SET) == 1u && duel.board.face_down[wall.value - 1u] == 1u &&
          !board_action_legal(&duel, &probe));
    save_and_restore(&duel, &other);
    CHECK(other.board.in_defense[wall.value - 1u] == 1u);
    CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_WAITING);
    InstanceId foe = first_in_hand(&duel);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, foe.value, 0u) == BOARD_WAITING);
    CHECK(act(&duel, BOARD_ACTION_NEXT_PHASE, 0u, 0u) == BOARD_WAITING);
    /* 1500 beats the wall's 1000 attack but not its 1800 defense: the attacker's side loses 300 */
    CHECK(act(&duel, BOARD_ACTION_ATTACK, foe.value, wall.value) == BOARD_WAITING);
    CHECK(duel.board.lp[0] == 8000 && duel.board.lp[1] == 7700 &&
          events_of(&duel, JOURNAL_KIND_DESTROYED) == 0u);
    /* with 500 less defense (1300) the same attack destroys it, without damage */
    StatusSpec weaken;
    StatusId id;
    memset(&weaken, 0, sizeof weaken);
    weaken.source_effect = 1u;
    weaken.beneficiary = (CardRef){wall, duel.board.ids.incarnation[wall.value - 1u]};
    weaken.kind = STATUS_DEF;
    weaken.value = -500;
    weaken.reset = STATUS_RESET_ON_LEAVE;
    CHECK(status_apply(&duel.board.statuses, &weaken, &id) == STATUS_OK);
    CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_WAITING);
    CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_WAITING);
    CHECK(act(&duel, BOARD_ACTION_NEXT_PHASE, 0u, 0u) == BOARD_WAITING);
    CHECK(act(&duel, BOARD_ACTION_ATTACK, foe.value, wall.value) == BOARD_WAITING);
    CHECK(duel.board.lp[0] == 8000 && duel.board.lp[1] == 7700 &&
          events_of(&duel, JOURNAL_KIND_DESTROYED) == 1u);
    CHECK(duel.board.in_defense[wall.value - 1u] == 0u);
    /* a monster in defense position cannot attack */
    CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_WAITING);
    wall = first_in_hand(&duel);
    CHECK(act(&duel, BOARD_ACTION_SET_MONSTER, wall.value, 0u) == BOARD_WAITING);
    CHECK(act(&duel, BOARD_ACTION_NEXT_PHASE, 0u, 0u) == BOARD_WAITING);
    CHECK(act(&duel, BOARD_ACTION_ATTACK, wall.value, foe.value) == BOARD_ILLEGAL);
    duel.board.in_defense[duel.board.ids.count - 1u] = 1u;
    CHECK(!board_invariant_holds(&duel));
    PASS("a_defending_monster_uses_its_defense_cannot_attack_and_survives_a_restore");
}

static void test_partner_events_and_shared_field(void) {
    static const uint32_t CARDS[4] = {4180u, 4100u, 4150u, 4090u};
    begin(&duel, 4u, CARDS);
    for (uint32_t t = 1u; t < 7u; t++) {
        CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_WAITING);
    }
    CHECK(events_of(&duel, JOURNAL_KIND_PARTNER) == 5u); /* turns 3 to 7 */
    for (uint32_t i = 0u; i < duel.core.journal.committed; i++) {
        const JournalEvent *e = &duel.core.journal.events[i];
        CHECK(e->kind != JOURNAL_KIND_PARTNER ||
              (e->actor == (e->value[0] - 1u) % 4u && e->value[1] == (e->value[0] + 1u) % 4u));
    }
    InstanceId card = first_in_hand(&duel);
    CHECK(zones_move(&duel.board.zones, card, (ZoneId){2u, ZONE_MONSTER}, 0u) == ZONES_OK);
    CHECK(!board_invariant_holds(&duel)); /* a partner has no field of its own */
    PASS("every_partner_change_is_recorded_and_a_separate_partner_field_is_an_error");
}

static void test_turn_limit_by_life_points(void) {
    static const uint32_t CARDS[2] = {4180u, 4100u};
    BoardSetup setup = setup_with(2u, CARDS);
    setup.max_turns = 1u;
    CHECK(board_start(&duel, &setup, &CATALOG) == BOARD_OK &&
          board_advance(&duel) == BOARD_WAITING);
    duel.board.lp[0] = 7999;
    CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_FINISHED);
    CHECK(duel.board.finish == BOARD_TURN_LIMIT && duel.board.winner == 1u);
    Action any = {BOARD_ACTION_END_TURN, {0u, 0u}};
    CHECK(!board_action_legal(&duel, &any) && !board_action_legal(NULL, &any));
    /* equal life points: the duel goes on, and the first difference decides it */
    CHECK(board_start(&duel, &setup, &CATALOG) == BOARD_OK &&
          board_advance(&duel) == BOARD_WAITING);
    InstanceId attacker = first_in_hand(&duel);
    CHECK(act(&duel, BOARD_ACTION_SUMMON, attacker.value, 0u) == BOARD_WAITING);
    CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_WAITING && duel.board.turn.turn == 2u);
    CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_WAITING);
    save_and_restore(&duel, &other);
    CHECK(act(&other, BOARD_ACTION_NEXT_PHASE, 0u, 0u) == BOARD_WAITING);
    CHECK(act(&other, BOARD_ACTION_ATTACK, attacker.value, 0u) == BOARD_FINISHED);
    CHECK(other.board.finish == BOARD_TURN_LIMIT && other.board.winner == 0u &&
          other.board.lp[1] == 6200);
    PASS("the_turn_limit_goes_to_the_side_with_more_life_points");
}

static uint32_t first_event(const DuelSessionState *s, uint16_t kind) {
    uint32_t i = 0u;
    while (i < s->core.journal.committed && s->core.journal.events[i].kind != kind) {
        i++;
    }
    return i;
}

static void test_damage_comes_before_destruction(void) {
    static const uint32_t CARDS[2] = {4180u, 4100u};
    for (uint32_t lethal = 0u; lethal < 2u; lethal++) {
        begin(&duel, 2u, CARDS);
        uint32_t attacker = first_in_hand(&duel).value;
        CHECK(act(&duel, BOARD_ACTION_SUMMON, attacker, 0u) == BOARD_WAITING);
        CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_WAITING);
        uint32_t victim = first_in_hand(&duel).value;
        CHECK(act(&duel, BOARD_ACTION_SUMMON, victim, 0u) == BOARD_WAITING);
        CHECK(act(&duel, BOARD_ACTION_END_TURN, 0u, 0u) == BOARD_WAITING);
        CHECK(act(&duel, BOARD_ACTION_NEXT_PHASE, 0u, 0u) == BOARD_WAITING);
        duel.board.lp[1] = lethal ? 800 : 8000;
        CHECK(act(&duel, BOARD_ACTION_ATTACK, attacker, victim) ==
              (lethal ? BOARD_FINISHED : BOARD_WAITING));
        CHECK(first_event(&duel, JOURNAL_KIND_LIFE_POINTS) < duel.core.journal.committed);
        CHECK(first_event(&duel, JOURNAL_KIND_LIFE_POINTS) <
              first_event(&duel, JOURNAL_KIND_DESTROYED));
        CHECK(events_of(&duel, JOURNAL_KIND_DESTROYED) == (lethal ? 0u : 1u));
        CHECK(!lethal || (duel.board.winner == 0u && duel.board.lp[1] == 0));
    }
    PASS("battle_damage_is_applied_before_the_destroyed_monster_leaves");
}

int main(void) {
    test_a_duel_is_played_to_its_end();
    test_random_draws_replay_in_a_real_duel();
    test_restore_at_every_decision_continues_identically();
    test_tag_seats_follow_the_original_table();
    test_refused_actions_change_nothing();
    test_tributes_and_statuses();
    test_deck_out_turn_limit_and_zero_attack();
    test_damaged_checkpoints();
    test_write_limits_and_faults();
    test_setup_arguments();
    test_defense_position();
    test_partner_events_and_shared_field();
    test_turn_limit_by_life_points();
    test_damage_comes_before_destruction();
    test_board_effects();
    return 0;
}
