#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ai_view.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static ZoneTable table;
static TeamLayout layout;
static PendingDecision pending;
static DecisionRequest req;
static AiObservation obs, obs2;
static LegalList host;

static void put(uint32_t id, uint8_t player, ZoneKind kind, uint32_t pos)
{
    InstanceId i = {id};
    ZoneId z = {player, (uint8_t)kind};
    CHECK(zones_place(&table, i, z, pos) == ZONES_OK);
}

/* `perm` changes only identities the actor cannot see: the opponent's hand and both decks. */
static void setup(int perm)
{
    CHECK(zones_init(&table, 2u) == ZONES_OK && teams_layout_init(&layout, 2u) == TEAMS_OK);
    put(4u, 0u, ZONE_HAND, 0u); put(5u, 0u, ZONE_HAND, 1u); put(6u, 0u, ZONE_MONSTER, 0u);
    put(perm ? 21u : 20u, 0u, ZONE_DECK, 0u); put(perm ? 20u : 21u, 0u, ZONE_DECK, 1u);
    put(perm ? 14u : 13u, 1u, ZONE_HAND, 0u); put(perm ? 13u : 14u, 1u, ZONE_HAND, 1u); put(15u, 1u, ZONE_MONSTER, 1u);
    put(perm ? 32u : 31u, 1u, ZONE_DECK, 0u); put(perm ? 31u : 32u, 1u, ZONE_DECK, 1u);
    pending.active = true;
    pending.id.value = 3u;
    pending.revision = 2u;
    pending.actor.value = 0u;
    memset(&req, 0, sizeof req);
    req.id.value = 3u;
    req.revision = 2u;
    req.actor.value = 0u;
    req.optional = true;
    req.choice[0] = (Choice){1u, 6u, 0u};
    req.choice[1] = (Choice){2u, 13u, 0u};         /* a hidden opponent card as a target */
    req.choice[2] = (Choice){2u, 14u, 0u};
    req.choice[3] = (Choice){3u, 4u, 1u};
    req.count = 4u;
}

static void test_observation_holds_the_view_and_the_legal_list(void)
{
    PlayerId me = {0u};
    setup(0);
    CHECK(ai_observe(&pending, &req, &table, &layout, me, &obs, &host) == AIVIEW_OK);
    CHECK(obs.self == 0u && obs.revision == 2u && obs.view_count == 10u && obs.action_count == 5u);
    uint32_t hidden = 0u;
    for (uint32_t i = 0u; i < obs.view_count; i++) {
        hidden += obs.view[i].instance == 0u;
    }
    CHECK(hidden == 6u);           /* my deck 2, the opponent's hand 2 and deck 2 */
    PASS("the_observation_contains_the_masked_view_and_the_legal_actions");
}

static void test_invisible_permutations_give_identical_bytes_and_decisions(void)
{
    PlayerId me = {0u};
    DuelRng ra, rb;
    uint32_t ia = 0u, ib = 0u;
    setup(0);
    CHECK(ai_observe(&pending, &req, &table, &layout, me, &obs, &host) == AIVIEW_OK);
    setup(1);
    CHECK(ai_observe(&pending, &req, &table, &layout, me, &obs2, NULL) == AIVIEW_OK);
    CHECK(memcmp(&obs, &obs2, sizeof obs) == 0);
    CHECK(ai_decide_first(&obs, &ia) == AI_OK && ai_decide_first(&obs2, &ib) == AI_OK && ia == ib);
    CHECK(rng_init(&ra, 4u) == RNG_OK && rng_init(&rb, 4u) == RNG_OK);
    for (int i = 0; i < 25; i++) {
        CHECK(ai_decide_seeded(&obs, &ra, &ia) == AI_OK && ai_decide_seeded(&obs2, &rb, &ib) == AI_OK && ia == ib);
    }
    PASS("permuting_invisible_cards_gives_byte_identical_observations_and_the_same_decisions");
}

static void test_a_visible_change_changes_the_observation(void)
{
    PlayerId me = {0u};
    setup(0);
    CHECK(ai_observe(&pending, &req, &table, &layout, me, &obs, &host) == AIVIEW_OK);
    setup(0);
    CHECK(zones_move(&table, (InstanceId){5u}, (ZoneId){0u, ZONE_GRAVEYARD}, 0u) == ZONES_OK);
    req.choice[3] = (Choice){3u, 6u, 1u};
    CHECK(ai_observe(&pending, &req, &table, &layout, me, &obs2, NULL) == AIVIEW_OK);
    CHECK(memcmp(&obs, &obs2, sizeof obs) != 0);
    PASS("a_change_the_player_can_see_does_change_the_observation");
}

static void test_the_chosen_index_submits_through_the_normal_path(void)
{
    PlayerId me = {0u};
    uint32_t idx = 99u;
    Action act;
    setup(0);
    CHECK(ai_observe(&pending, &req, &table, &layout, me, &obs, &host) == AIVIEW_OK);
    CHECK(ai_decide_first(&obs, &idx) == AI_OK && idx < obs.action_count);
    CHECK(legal_to_action(&req, &host, idx, &act) == LEGAL_OK);
    CHECK(act.kind == 1u && act.param[0] == 6u);
    PASS("the_chosen_index_maps_to_an_action_for_duel_submit");
}

static void test_refusals_leave_an_empty_observation(void)
{
    PlayerId me = {0u}, other = {1u};
    setup(0);
    CHECK(ai_observe(&pending, &req, &table, &layout, other, &obs, NULL) == AIVIEW_NOT_ACTOR && obs.action_count == 0u && obs.view_count == 0u);
    req.revision = 9u;
    CHECK(ai_observe(&pending, &req, &table, &layout, me, &obs, &host) == AIVIEW_STALE && obs.view_count == 0u);
    req.revision = 2u;
    req.count = 0u;
    req.optional = false;
    CHECK(ai_observe(&pending, &req, &table, &layout, me, &obs, &host) == AIVIEW_NO_ACTIONS);
    req.count = 1u;
    req.choice[0] = (Choice){1u, 999u, 0u};
    CHECK(ai_observe(&pending, &req, &table, &layout, me, &obs, &host) == AIVIEW_BAD_STATE);
    TeamLayout four;
    CHECK(teams_layout_init(&four, 4u) == TEAMS_OK);
    req.choice[0] = (Choice){1u, 6u, 0u};
    CHECK(ai_observe(&pending, &req, &table, &four, me, &obs, NULL) == AIVIEW_BAD_STATE && obs.action_count == 0u);
    CHECK(ai_observe(NULL, &req, &table, &layout, me, &obs, NULL) == AIVIEW_INVALID_ARGUMENT);
    CHECK(ai_observe(&pending, NULL, &table, &layout, me, &obs, NULL) == AIVIEW_INVALID_ARGUMENT);
    CHECK(ai_observe(&pending, &req, NULL, &layout, me, &obs, NULL) == AIVIEW_INVALID_ARGUMENT);
    CHECK(ai_observe(&pending, &req, &table, NULL, me, &obs, NULL) == AIVIEW_INVALID_ARGUMENT);
    CHECK(ai_observe(&pending, &req, &table, &layout, me, NULL, NULL) == AIVIEW_INVALID_ARGUMENT);
    DuelRng r;
    uint32_t i = 0u;
    CHECK(rng_init(&r, 1u) == RNG_OK);
    CHECK(ai_decide_first(NULL, &i) == AI_INVALID_ARGUMENT && ai_decide_seeded(NULL, &r, &i) == AI_INVALID_ARGUMENT);
    PASS("a_refused_observation_is_empty_and_bad_arguments_are_reported");
}

int main(void)
{
    test_observation_holds_the_view_and_the_legal_list();
    test_invisible_permutations_give_identical_bytes_and_decisions();
    test_a_visible_change_changes_the_observation();
    test_the_chosen_index_submits_through_the_normal_path();
    test_refusals_leave_an_empty_observation();
    return 0;
}
