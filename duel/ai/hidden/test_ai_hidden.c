#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ai_hidden.h"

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
static AiObservation obs;

static void put(uint32_t id, uint8_t player, ZoneKind kind, uint32_t pos)
{
    InstanceId i = {id};
    ZoneId z = {player, (uint8_t)kind};
    CHECK(zones_place(&table, i, z, pos) == ZONES_OK);
}

static void setup(void)
{
    PlayerId me = {0u};
    CHECK(zones_init(&table, 2u) == ZONES_OK && teams_layout_init(&layout, 2u) == TEAMS_OK);
    put(4u, 0u, ZONE_HAND, 0u); put(6u, 0u, ZONE_MONSTER, 0u); put(20u, 0u, ZONE_DECK, 0u);
    put(13u, 1u, ZONE_HAND, 0u); put(15u, 1u, ZONE_MONSTER, 1u); put(31u, 1u, ZONE_DECK, 0u);
    pending.active = true;
    pending.id.value = 3u;
    pending.revision = 2u;
    pending.actor.value = 0u;
    memset(&req, 0, sizeof req);
    req.id.value = 3u;
    req.revision = 2u;
    req.actor.value = 0u;
    req.choice[0] = (Choice){1u, 6u, 0u};
    req.choice[1] = (Choice){2u, 13u, 0u};      /* hidden opponent hand card */
    req.choice[2] = (Choice){2u, 15u, 0u};      /* public monster */
    req.count = 3u;
    CHECK(ai_observe(&pending, &req, &table, &layout, me, &obs, NULL) == AIVIEW_OK);
}

static int same(AiPlace a, AiPlace b)
{
    return memcmp(&a, &b, sizeof a) == 0;
}

static void test_visible_cards_answer_and_hidden_ones_are_denied(void)
{
    setup();
    AiPlace mine = ai_ask_instance(&obs, 4u);
    CHECK(mine.status == AIQ_OK && mine.player == 0u && mine.kind == ZONE_HAND && mine.position == 0u && mine.instance == 4u);
    AiPlace pub = ai_ask_instance(&obs, 15u);
    CHECK(pub.status == AIQ_OK && pub.player == 1u && pub.kind == ZONE_MONSTER && pub.position == 1u);
    CHECK(ai_ask_instance(&obs, 13u).status == AIQ_DENIED);     /* hidden opponent hand */
    CHECK(ai_ask_instance(&obs, 31u).status == AIQ_DENIED);     /* hidden opponent deck */
    CHECK(ai_ask_instance(&obs, 20u).status == AIQ_DENIED);     /* my own deck: nobody sees order */
    PASS("visible_cards_answer_with_their_place_and_hidden_ones_are_denied");
}

static void test_hidden_and_nonexistent_ids_give_the_same_answer(void)
{
    setup();
    AiPlace hidden = ai_ask_instance(&obs, 13u);
    AiPlace absent = ai_ask_instance(&obs, 777u);
    AiPlace zero = ai_ask_instance(&obs, 0u);
    CHECK(same(hidden, absent) && same(hidden, zero) && hidden.status == AIQ_DENIED);
    CHECK(hidden.player == 0u && hidden.kind == 0u && hidden.position == 0u && hidden.instance == 0u);
    CHECK(same(ai_ask_instance(&obs, 4294967295u), hidden));
    PASS("a_hidden_card_and_an_invented_id_are_indistinguishable");
}

static void test_probing_every_id_finds_exactly_the_visible_cards(void)
{
    setup();
    uint32_t found = 0u;
    for (uint32_t id = 0u; id < 2000u; id++) {
        AiPlace p = ai_ask_instance(&obs, id);
        if (p.status == AIQ_OK) {
            found++;
            CHECK(p.instance == id);
        } else {
            CHECK(p.player == 0u && p.kind == 0u && p.position == 0u && p.instance == 0u);
        }
    }
    CHECK(found == 3u);      /* my hand card 4, my monster 6 and the public monster 15 */
    PASS("probing_ids_one_by_one_learns_only_what_the_view_already_listed");
}

static void test_tokens(void)
{
    setup();
    int visible_tokens = 0, hidden_tokens = 0;
    for (uint32_t i = 0u; i < obs.action_count; i++) {
        uint32_t t = obs.action[i].token;
        if (t == 0u) {
            continue;
        }
        AiPlace p = ai_ask_token(&obs, t);
        CHECK(p.status == AIQ_OK);
        if (obs.action[i].visible_instance == 0u) {
            CHECK(p.instance == 0u && p.player == 1u && p.kind == ZONE_HAND);       /* the place only */
            hidden_tokens++;
        } else {
            CHECK(p.instance == obs.action[i].visible_instance);
            visible_tokens++;
        }
    }
    CHECK(hidden_tokens == 1 && visible_tokens == 2);
    AiPlace unknown = ai_ask_token(&obs, 0x80010005u);
    CHECK(unknown.status == AIQ_DENIED && same(unknown, ai_ask_token(&obs, 123u)) && same(unknown, ai_ask_token(&obs, 0u)));
    PASS("tokens_answer_with_a_place_only_and_unknown_tokens_are_denied_like_everything_else");
}

static void test_arguments(void)
{
    setup();
    AiObservation bad = obs;
    CHECK(ai_ask_instance(NULL, 4u).status == AIQ_DENIED && ai_ask_token(NULL, 1u).status == AIQ_DENIED);
    bad.view_count = AI_VIEW_MAX_ENTRIES + 1u;
    CHECK(ai_ask_instance(&bad, 4u).status == AIQ_DENIED);
    bad = obs;
    bad.action_count = LEGAL_MAX_CHOICES + 2u;
    CHECK(ai_ask_token(&bad, obs.action[0].token == 0u ? 1u : obs.action[0].token).status == AIQ_DENIED);
    PASS("a_missing_or_damaged_observation_is_denied_not_read");
}

int main(void)
{
    test_visible_cards_answer_and_hidden_ones_are_denied();
    test_hidden_and_nonexistent_ids_give_the_same_answer();
    test_probing_every_id_finds_exactly_the_visible_cards();
    test_tokens();
    test_arguments();
    return 0;
}
