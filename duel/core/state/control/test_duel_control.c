#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_control.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static ControlTable t;
#define P(n) ((PlayerId){(n)})
#define I(n) ((InstanceId){(n)})

static void test_register_sets_all_three_to_the_owner(void)
{
    ControlEntry e;
    CHECK(control_init(&t, 2u) == CONTROL_OK && t.count == 0u);
    CHECK(control_register(&t, I(1u), P(1u)) == CONTROL_OK);
    CHECK(control_get(&t, I(1u), &e) == CONTROL_OK && e.owner.value == 1u && e.controller.value == 1u && e.holder.value == 1u);
    PASS("a_new_card_belongs_is_controlled_and_held_by_its_owner");
}

static void test_the_three_facts_are_independent(void)
{
    ControlEntry e;
    control_init(&t, 2u);
    control_register(&t, I(1u), P(0u));
    CHECK(control_set_controller(&t, I(1u), P(1u)) == CONTROL_OK);
    CHECK(control_get(&t, I(1u), &e) == CONTROL_OK && e.owner.value == 0u && e.controller.value == 1u && e.holder.value == 0u);
    CHECK(control_set_holder(&t, I(1u), P(1u)) == CONTROL_OK);
    CHECK(control_get(&t, I(1u), &e) == CONTROL_OK && e.owner.value == 0u && e.controller.value == 1u && e.holder.value == 1u);
    CHECK(control_set_controller(&t, I(1u), P(0u)) == CONTROL_OK);
    CHECK(control_get(&t, I(1u), &e) == CONTROL_OK && e.controller.value == 0u && e.holder.value == 1u);
    PASS("owner_controller_and_holder_change_independently");
}

static void test_return_to_owner(void)
{
    ControlEntry e;
    control_init(&t, 2u);
    control_register(&t, I(1u), P(0u));
    control_set_controller(&t, I(1u), P(1u));
    control_set_holder(&t, I(1u), P(1u));
    CHECK(control_return_to_owner(&t, I(1u)) == CONTROL_OK);
    CHECK(control_get(&t, I(1u), &e) == CONTROL_OK && e.owner.value == 0u && e.controller.value == 0u && e.holder.value == 0u);
    PASS("leaving_play_sends_control_and_holding_back_to_the_owner");
}

static void test_registration_order_and_limits(void)
{
    control_init(&t, 4u);
    CHECK(control_register(&t, I(2u), P(0u)) == CONTROL_OUT_OF_ORDER);
    CHECK(control_register(&t, I(1u), P(0u)) == CONTROL_OK);
    CHECK(control_register(&t, I(1u), P(0u)) == CONTROL_OUT_OF_ORDER);
    CHECK(control_register(&t, I(2u), P(4u)) == CONTROL_UNKNOWN_PLAYER && t.count == 1u);
    CHECK(control_register(&t, I(0u), P(0u)) == CONTROL_INVALID_ARGUMENT);
    for (uint32_t i = 2u; i <= IDS_MAX_INSTANCES; i++) {
        CHECK(control_register(&t, I(i), P(3u)) == CONTROL_OK);
    }
    CHECK(control_register(&t, I(IDS_MAX_INSTANCES + 1u), P(0u)) == CONTROL_FULL);
    PASS("registration_follows_instance_order_and_is_bounded");
}

static void test_unknown_and_invalid_inputs_change_nothing(void)
{
    ControlTable before;
    ControlEntry e = {{9u}, {9u}, {9u}};
    control_init(&t, 2u);
    control_register(&t, I(1u), P(0u));
    memcpy(&before, &t, sizeof t);
    CHECK(control_set_controller(&t, I(2u), P(1u)) == CONTROL_UNKNOWN_INSTANCE);
    CHECK(control_set_controller(&t, I(0u), P(1u)) == CONTROL_INVALID_ARGUMENT);
    CHECK(control_set_controller(&t, I(1u), P(2u)) == CONTROL_UNKNOWN_PLAYER);
    CHECK(control_set_holder(&t, I(2u), P(1u)) == CONTROL_UNKNOWN_INSTANCE);
    CHECK(control_set_holder(&t, I(1u), P(2u)) == CONTROL_UNKNOWN_PLAYER);
    CHECK(control_set_holder(&t, I(0u), P(0u)) == CONTROL_INVALID_ARGUMENT);
    CHECK(control_return_to_owner(&t, I(5u)) == CONTROL_UNKNOWN_INSTANCE);
    CHECK(control_return_to_owner(&t, I(0u)) == CONTROL_INVALID_ARGUMENT);
    CHECK(control_get(&t, I(3u), &e) == CONTROL_UNKNOWN_INSTANCE && e.owner.value == 9u);
    CHECK(control_get(&t, I(0u), &e) == CONTROL_INVALID_ARGUMENT);
    CHECK(memcmp(&before, &t, sizeof t) == 0);
    PASS("failed_calls_leave_the_table_unchanged");
}

static void test_null_pointers(void)
{
    ControlEntry e;
    CHECK(control_init(NULL, 2u) == CONTROL_INVALID_ARGUMENT);
    CHECK(control_init(&t, 3u) == CONTROL_INVALID_ARGUMENT);
    control_init(&t, 2u);
    control_register(&t, I(1u), P(0u));
    CHECK(control_register(NULL, I(1u), P(0u)) == CONTROL_INVALID_ARGUMENT);
    CHECK(control_get(NULL, I(1u), &e) == CONTROL_INVALID_ARGUMENT);
    CHECK(control_get(&t, I(1u), NULL) == CONTROL_INVALID_ARGUMENT);
    CHECK(control_set_controller(NULL, I(1u), P(0u)) == CONTROL_INVALID_ARGUMENT);
    CHECK(control_set_holder(NULL, I(1u), P(0u)) == CONTROL_INVALID_ARGUMENT);
    CHECK(control_return_to_owner(NULL, I(1u)) == CONTROL_INVALID_ARGUMENT);
    CHECK(!control_same_team(NULL, P(0u), P(0u)));
    PASS("null_pointers_and_bad_player_counts_are_rejected");
}

static void test_same_team_uses_the_layout(void)
{
    control_init(&t, 4u);
    CHECK(control_same_team(&t, P(0u), P(2u)) && control_same_team(&t, P(1u), P(3u)));
    CHECK(!control_same_team(&t, P(0u), P(1u)) && !control_same_team(&t, P(0u), P(4u)));
    control_init(&t, 2u);
    CHECK(!control_same_team(&t, P(0u), P(1u)) && control_same_team(&t, P(1u), P(1u)) && !control_same_team(&t, P(2u), P(2u)));
    PASS("teams_follow_the_seat_layout");
}

int main(void)
{
    test_register_sets_all_three_to_the_owner();
    test_the_three_facts_are_independent();
    test_return_to_owner();
    test_registration_order_and_limits();
    test_unknown_and_invalid_inputs_change_nothing();
    test_null_pointers();
    test_same_team_uses_the_layout();
    return 0;
}
