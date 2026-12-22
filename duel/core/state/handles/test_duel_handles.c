#include <stdio.h>
#include <stdlib.h>

#include "duel_handles.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static void test_zero_is_never_valid(void)
{
    EffectDefinitionId d = {0}, d1 = {1};
    EffectInstanceId e = {0}, e1 = {1};
    StatusHandleId s = {0}, s1 = {1};
    ScheduleId c = {0}, c1 = {1};
    CHECK(!handles_effect_definition_valid(d) && handles_effect_definition_valid(d1));
    CHECK(!handles_effect_instance_valid(e) && handles_effect_instance_valid(e1));
    CHECK(!handles_status_valid(s) && handles_status_valid(s1));
    CHECK(!handles_schedule_valid(c) && handles_schedule_valid(c1));
    PASS("zero_handle_is_invalid_for_every_kind");
}

static void test_counters_are_independent_and_start_at_one(void)
{
    HandleAllocator a;
    EffectInstanceId e;
    StatusHandleId s;
    ScheduleId c;
    handles_init(&a);
    CHECK(handles_next_effect_instance(&a, &e) == HANDLES_OK && e.value == 1u);
    CHECK(handles_next_effect_instance(&a, &e) == HANDLES_OK && e.value == 2u);
    CHECK(handles_next_status(&a, &s) == HANDLES_OK && s.value == 1u);
    CHECK(handles_next_schedule(&a, &c) == HANDLES_OK && c.value == 1u);
    CHECK(handles_next_schedule(&a, &c) == HANDLES_OK && c.value == 2u);
    CHECK(handles_next_status(&a, &s) == HANDLES_OK && s.value == 2u);
    handles_init(NULL);
    PASS("each_kind_counts_on_its_own_from_one");
}

static void test_bad_arguments_change_nothing(void)
{
    HandleAllocator a;
    EffectInstanceId e = {77};
    StatusHandleId s = {77};
    ScheduleId c = {77};
    handles_init(&a);
    CHECK(handles_next_effect_instance(NULL, &e) == HANDLES_INVALID_ARGUMENT);
    CHECK(handles_next_effect_instance(&a, NULL) == HANDLES_INVALID_ARGUMENT);
    CHECK(handles_next_status(NULL, &s) == HANDLES_INVALID_ARGUMENT);
    CHECK(handles_next_status(&a, NULL) == HANDLES_INVALID_ARGUMENT);
    CHECK(handles_next_schedule(NULL, &c) == HANDLES_INVALID_ARGUMENT);
    CHECK(handles_next_schedule(&a, NULL) == HANDLES_INVALID_ARGUMENT);
    CHECK(a.effect_instances == 0u && a.statuses == 0u && a.schedules == 0u && e.value == 77u && s.value == 77u && c.value == 77u);
    PASS("null_arguments_change_nothing");
}

static void test_exhaustion_never_wraps(void)
{
    HandleAllocator a;
    EffectInstanceId e = {5};
    StatusHandleId s = {5};
    ScheduleId c = {5};
    handles_init(&a);
    a.effect_instances = a.statuses = a.schedules = UINT32_MAX;
    CHECK(handles_next_effect_instance(&a, &e) == HANDLES_EXHAUSTED && e.value == 5u && a.effect_instances == UINT32_MAX);
    CHECK(handles_next_status(&a, &s) == HANDLES_EXHAUSTED && s.value == 5u && a.statuses == UINT32_MAX);
    CHECK(handles_next_schedule(&a, &c) == HANDLES_EXHAUSTED && c.value == 5u && a.schedules == UINT32_MAX);
    PASS("exhaustion_is_reported_never_wrapped");
}

static void test_issued_distinguishes_real_from_forged(void)
{
    HandleAllocator a;
    EffectInstanceId e, e0 = {0}, e_future = {2};
    StatusHandleId s, s_future = {2};
    ScheduleId c, c_future = {2};
    handles_init(&a);
    handles_next_effect_instance(&a, &e);
    handles_next_status(&a, &s);
    handles_next_schedule(&a, &c);
    CHECK(handles_effect_instance_issued(&a, e) && handles_status_issued(&a, s) && handles_schedule_issued(&a, c));
    CHECK(!handles_effect_instance_issued(&a, e0));
    CHECK(!handles_effect_instance_issued(&a, e_future) && !handles_status_issued(&a, s_future) && !handles_schedule_issued(&a, c_future));
    CHECK(!handles_effect_instance_issued(NULL, e) && !handles_status_issued(NULL, s) && !handles_schedule_issued(NULL, c));
    PASS("only_handed_out_handles_are_issued");
}

int main(void)
{
    test_zero_is_never_valid();
    test_counters_are_independent_and_start_at_one();
    test_bad_arguments_change_nothing();
    test_exhaustion_never_wraps();
    test_issued_distinguishes_real_from_forged();
    return 0;
}
