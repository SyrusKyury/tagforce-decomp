#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ai_legal.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static ZoneTable table;
static DecisionRequest req;
static PendingDecision pending;
static LegalList list;

static void put(uint32_t id, uint8_t player, ZoneKind kind, uint32_t pos)
{
    InstanceId i = {id};
    ZoneId z = {player, (uint8_t)kind};
    CHECK(zones_place(&table, i, z, pos) == ZONES_OK);
}

/* P0: hand 4,5  monster slot0 = 6.  P1: hand 13,14  monster slot1 = 15. `swap` exchanges the identities of P1's hand cards. */
static void setup(int swap)
{
    CHECK(zones_init(&table, 2u) == ZONES_OK);
    put(4u, 0u, ZONE_HAND, 0u); put(5u, 0u, ZONE_HAND, 1u); put(6u, 0u, ZONE_MONSTER, 0u);
    put(swap ? 14u : 13u, 1u, ZONE_HAND, 0u); put(swap ? 13u : 14u, 1u, ZONE_HAND, 1u); put(15u, 1u, ZONE_MONSTER, 1u);
    pending.active = true;
    pending.id.value = 9u;
    pending.revision = 4u;
    pending.actor.value = 0u;
    memset(&req, 0, sizeof req);
    req.id.value = 9u;
    req.revision = 4u;
    req.actor.value = 0u;
}

static void add(uint16_t kind, uint32_t instance, uint32_t amount)
{
    req.choice[req.count].kind = kind;
    req.choice[req.count].instance = instance;
    req.choice[req.count].amount = amount;
    req.count++;
}

static void test_list_is_sorted_and_deduplicated(void)
{
    PlayerId me = {0u};
    setup(0);
    add(2u, 5u, 0u);
    add(1u, 6u, 0u);
    add(2u, 4u, 0u);
    add(1u, 6u, 0u);       /* an exact duplicate */
    add(1u, 4u, 3u);
    CHECK(legal_build(&pending, &req, &table, me, &list) == LEGAL_OK && list.count == 4u);
    for (uint32_t i = 1u; i < list.count; i++) {
        CHECK(list.action[i].kind > list.action[i - 1u].kind ||
              (list.action[i].kind == list.action[i - 1u].kind && list.action[i].token >= list.action[i - 1u].token));
        CHECK(list.action[i].index == i);
    }
    CHECK(list.action[0].kind == 1u && list.action[3].kind == 2u);
    PASS("the_list_is_sorted_by_kind_and_token_and_exact_duplicates_are_dropped");
}

static void test_enumeration_order_cannot_be_read_from_the_list(void)
{
    LegalList a, b;
    PlayerId me = {0u};
    setup(0);
    add(1u, 4u, 0u); add(1u, 5u, 0u); add(1u, 6u, 0u); add(3u, 0u, 7u);
    CHECK(legal_build(&pending, &req, &table, me, &a) == LEGAL_OK);
    setup(0);
    add(3u, 0u, 7u); add(1u, 6u, 0u); add(1u, 5u, 0u); add(1u, 4u, 0u);
    CHECK(legal_build(&pending, &req, &table, me, &b) == LEGAL_OK);
    CHECK(a.count == b.count && memcmp(a.action, b.action, a.count * sizeof a.action[0]) == 0);
    PASS("two_enumeration_orders_of_the_same_choices_give_the_same_list");
}

static void test_hidden_cards_expose_a_place_not_an_identity(void)
{
    PlayerId me = {0u};
    setup(0);
    add(1u, 13u, 0u);       /* the opponent's hand card: legal to choose, hidden to me */
    add(1u, 15u, 0u);       /* the opponent's monster: public */
    add(1u, 4u, 0u);        /* my own hand card */
    CHECK(legal_build(&pending, &req, &table, me, &list) == LEGAL_OK && list.count == 3u);
    int hidden = 0, own = 0, pub = 0;
    for (uint32_t i = 0u; i < list.count; i++) {
        CHECK(list.action[i].token != 0u);
        if (list.action[i].visible_instance == 0u) {
            hidden++;
        } else if (list.action[i].visible_instance == 4u) {
            own++;
        } else if (list.action[i].visible_instance == 15u) {
            pub++;
        }
    }
    CHECK(hidden == 1 && own == 1 && pub == 1);
    for (uint32_t i = 0u; i < list.count; i++) {
        CHECK(list.action[i].token != 13u && list.action[i].token != 14u && list.action[i].token != 4u && list.action[i].token != 15u);
    }
    PASS("a_hidden_card_in_a_choice_gets_a_token_and_no_visible_instance");
}

static void test_permuting_invisible_cards_gives_the_same_list(void)
{
    LegalList a, b;
    PlayerId me = {0u};
    setup(0);
    add(1u, 13u, 0u); add(1u, 14u, 0u); add(2u, 6u, 0u);
    CHECK(legal_build(&pending, &req, &table, me, &a) == LEGAL_OK);
    setup(1);                                   /* the opponent's two hand cards swap identities */
    add(1u, 13u, 0u); add(1u, 14u, 0u); add(2u, 6u, 0u);
    CHECK(legal_build(&pending, &req, &table, me, &b) == LEGAL_OK);
    CHECK(a.count == b.count && memcmp(a.action, b.action, a.count * sizeof a.action[0]) == 0);
    PASS("swapping_the_identities_of_hidden_cards_does_not_change_the_list");
}

static void test_only_the_actor_gets_a_list_for_the_open_decision(void)
{
    PlayerId partner = {1u};
    setup(0);
    add(1u, 4u, 0u);
    CHECK(legal_build(&pending, &req, &table, partner, &list) == LEGAL_NOT_ACTOR && list.count == 0u);
    PlayerId me = {0u};
    req.revision = 3u;
    CHECK(legal_build(&pending, &req, &table, me, &list) == LEGAL_STALE && list.count == 0u);
    req.revision = 4u;
    req.id.value = 8u;
    CHECK(legal_build(&pending, &req, &table, me, &list) == LEGAL_STALE);
    req.id.value = 9u;
    pending.active = false;
    CHECK(legal_build(&pending, &req, &table, me, &list) == LEGAL_STALE);
    pending.active = true;
    req.actor.value = 1u;
    CHECK(legal_build(&pending, &req, &table, me, &list) == LEGAL_STALE);
    PASS("only_the_actor_of_the_pending_decision_gets_a_list_and_stale_requests_get_none");
}

static void test_decline_and_empty_lists(void)
{
    PlayerId me = {0u};
    setup(0);
    CHECK(legal_build(&pending, &req, &table, me, &list) == LEGAL_NO_ACTIONS && list.count == 0u);
    req.optional = true;
    CHECK(legal_build(&pending, &req, &table, me, &list) == LEGAL_OK && list.count == 1u && list.action[0].kind == LEGAL_KIND_DECLINE);
    add(5u, 4u, 0u);
    CHECK(legal_build(&pending, &req, &table, me, &list) == LEGAL_OK && list.count == 2u);
    CHECK(list.action[0].kind == 5u && list.action[1].kind == LEGAL_KIND_DECLINE && list.action[1].index == 1u);
    PASS("declining_closes_the_list_when_allowed_and_an_empty_unskippable_list_is_reported");
}

static void test_mapping_back_to_a_submittable_action(void)
{
    PlayerId me = {0u};
    Action a;
    setup(0);
    req.optional = true;
    add(2u, 13u, 5u);
    add(1u, 6u, 0u);
    CHECK(legal_build(&pending, &req, &table, me, &list) == LEGAL_OK && list.count == 3u);
    CHECK(legal_to_action(&req, &list, 0u, &a) == LEGAL_OK && a.kind == 1u && a.param[0] == 6u && a.param[1] == 0u);
    CHECK(legal_to_action(&req, &list, 1u, &a) == LEGAL_OK && a.kind == 2u && a.param[0] == 13u && a.param[1] == 5u);
    CHECK(legal_to_action(&req, &list, 2u, &a) == LEGAL_OK && a.kind == LEGAL_KIND_DECLINE && a.param[0] == 0u);
    CHECK(legal_to_action(&req, &list, 3u, &a) == LEGAL_INVALID_ARGUMENT);
    PASS("the_chosen_index_maps_back_to_the_real_action_including_decline");
}

static void test_inconsistent_requests_and_arguments(void)
{
    PlayerId me = {0u};
    Action a;
    setup(0);
    add(1u, 999u, 0u);
    CHECK(legal_build(&pending, &req, &table, me, &list) == LEGAL_UNKNOWN_CARD && list.count == 0u);
    setup(0);
    add(LEGAL_KIND_DECLINE, 0u, 0u);
    CHECK(legal_build(&pending, &req, &table, me, &list) == LEGAL_INVALID_ARGUMENT);
    setup(0);
    req.count = LEGAL_MAX_CHOICES + 1u;
    CHECK(legal_build(&pending, &req, &table, me, &list) == LEGAL_INVALID_ARGUMENT);
    req.count = 0u;
    CHECK(legal_build(NULL, &req, &table, me, &list) == LEGAL_INVALID_ARGUMENT);
    CHECK(legal_build(&pending, NULL, &table, me, &list) == LEGAL_INVALID_ARGUMENT);
    CHECK(legal_build(&pending, &req, NULL, me, &list) == LEGAL_INVALID_ARGUMENT);
    CHECK(legal_build(&pending, &req, &table, me, NULL) == LEGAL_INVALID_ARGUMENT);
    CHECK(legal_to_action(NULL, &list, 0u, &a) == LEGAL_INVALID_ARGUMENT);
    CHECK(legal_to_action(&req, NULL, 0u, &a) == LEGAL_INVALID_ARGUMENT);
    CHECK(legal_to_action(&req, &list, 0u, NULL) == LEGAL_INVALID_ARGUMENT);
    add(1u, 4u, 0u);
    CHECK(legal_build(&pending, &req, &table, me, &list) == LEGAL_OK);
    list.source[0] = 50u;                       /* a damaged list */
    CHECK(legal_to_action(&req, &list, 0u, &a) == LEGAL_INVALID_ARGUMENT);
    PASS("inconsistent_requests_and_bad_arguments_are_refused_with_an_empty_list");
}

static void test_full_list(void)
{
    PlayerId me = {0u};
    setup(0);
    for (uint32_t i = 0u; i < LEGAL_MAX_CHOICES; i++) {
        add(1u, 0u, i);
    }
    req.optional = true;
    CHECK(legal_build(&pending, &req, &table, me, &list) == LEGAL_OK && list.count == LEGAL_MAX_CHOICES + 1u);
    PASS("a_full_request_plus_decline_fits_the_list");
}

int main(void)
{
    test_list_is_sorted_and_deduplicated();
    test_enumeration_order_cannot_be_read_from_the_list();
    test_hidden_cards_expose_a_place_not_an_identity();
    test_permuting_invisible_cards_gives_the_same_list();
    test_only_the_actor_gets_a_list_for_the_open_decision();
    test_decline_and_empty_lists();
    test_mapping_back_to_a_submittable_action();
    test_inconsistent_requests_and_arguments();
    test_full_list();
    return 0;
}
