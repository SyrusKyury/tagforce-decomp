#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_chain_run.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static Chain c;

typedef struct Plan {
    LinkOutcome outcome[CHAIN_MAX_LINKS + 1u];   /* by source id */
    uint32_t calls;
    uint32_t seen[CHAIN_MAX_LINKS + 1u];
} Plan;

static LinkOutcome follow_plan(const ChainLink *link, void *user)
{
    Plan *p = (Plan *)user;
    if (p->calls < CHAIN_MAX_LINKS) {
        p->seen[p->calls] = link->source;
    }
    p->calls++;
    return p->outcome[link->source];
}

static void build(uint32_t n)
{
    chain_init(&c);
    for (uint32_t i = 1u; i <= n; i++) {
        PlayerId p = {(uint8_t)(i % 2u)};
        CHECK(chain_add_link(&c, i, p, 2u, i, NULL) == CHAIN_OK);
    }
}

static void test_each_link_is_resolved_once_newest_first(void)
{
    Plan plan;
    ChainTrace tr;
    memset(&plan, 0, sizeof plan);
    build(4u);
    CHECK(chain_run(&c, follow_plan, &plan, &tr) == CHAIN_RUN_OK);
    CHECK(plan.calls == 4u && plan.seen[0] == 4u && plan.seen[1] == 3u && plan.seen[2] == 2u && plan.seen[3] == 1u);
    CHECK(tr.count == 4u && tr.id[0].value == 4u && tr.id[3].value == 1u);
    for (uint32_t i = 0u; i < tr.count; i++) {
        CHECK(tr.outcome[i] == LINK_RESOLVED);
        for (uint32_t j = i + 1u; j < tr.count; j++) {
            CHECK(tr.id[i].value != tr.id[j].value);
        }
    }
    CHECK(c.state == CHAIN_IDLE && c.count == 0u);
    PASS("every_link_is_resolved_exactly_once_newest_first_and_the_chain_ends_idle");
}

static void test_a_negated_link_is_recorded_and_the_rest_continue(void)
{
    Plan plan;
    ChainTrace tr;
    memset(&plan, 0, sizeof plan);
    plan.outcome[3] = LINK_NEGATED;
    build(4u);
    CHECK(chain_run(&c, follow_plan, &plan, &tr) == CHAIN_RUN_OK && plan.calls == 4u);
    CHECK(tr.outcome[0] == LINK_RESOLVED && tr.outcome[1] == LINK_NEGATED && tr.outcome[2] == LINK_RESOLVED && tr.outcome[3] == LINK_RESOLVED);
    CHECK(c.state == CHAIN_IDLE);
    PASS("a_negated_link_does_not_stop_the_older_links");
}

static void test_a_fault_stops_and_keeps_the_faulty_link(void)
{
    Plan plan;
    ChainTrace tr;
    memset(&plan, 0, sizeof plan);
    plan.outcome[2] = LINK_FAULT;
    build(4u);
    CHECK(chain_run(&c, follow_plan, &plan, &tr) == CHAIN_RUN_FAULT);
    CHECK(plan.calls == 3u && tr.count == 3u && tr.outcome[2] == LINK_FAULT);
    CHECK(c.state == CHAIN_RESOLVING && c.count == 2u && c.link[1].source == 2u && c.link[0].source == 1u);
    chain_discard(&c);
    CHECK(c.state == CHAIN_IDLE && c.count == 0u);
    ChainLinkId id;
    CHECK(chain_add_link(&c, 9u, (PlayerId){0u}, 2u, 0u, &id) == CHAIN_OK && id.value == 5u);       /* ids are kept */
    PASS("a_fault_keeps_the_faulty_and_older_links_and_discard_returns_to_idle_keeping_ids");
}

static LinkOutcome garbage(const ChainLink *link, void *user)
{
    (void)link;
    (void)user;
    return (LinkOutcome)42;
}

static void test_an_unknown_outcome_is_a_fault(void)
{
    ChainTrace tr;
    build(2u);
    CHECK(chain_run(&c, garbage, NULL, &tr) == CHAIN_RUN_FAULT && tr.count == 1u && tr.outcome[0] == LINK_FAULT && c.count == 2u);
    PASS("an_unknown_callback_answer_is_treated_as_a_fault");
}

static void test_single_link_and_full_chain(void)
{
    Plan plan;
    ChainTrace tr;
    memset(&plan, 0, sizeof plan);
    build(1u);
    CHECK(chain_run(&c, follow_plan, &plan, &tr) == CHAIN_RUN_OK && tr.count == 1u && plan.calls == 1u);
    build(CHAIN_MAX_LINKS);
    memset(&plan, 0, sizeof plan);
    CHECK(chain_run(&c, follow_plan, &plan, &tr) == CHAIN_RUN_OK && tr.count == CHAIN_MAX_LINKS && plan.calls == CHAIN_MAX_LINKS);
    PASS("a_single_link_and_a_full_chain_both_resolve");
}

static void test_state_and_arguments(void)
{
    Plan plan;
    ChainTrace tr;
    memset(&plan, 0, sizeof plan);
    chain_init(&c);
    CHECK(chain_run(&c, follow_plan, &plan, &tr) == CHAIN_RUN_BAD_STATE && plan.calls == 0u && tr.count == 0u);      /* empty */
    build(2u);
    CHECK(chain_begin_resolution(&c) == CHAIN_OK);
    CHECK(chain_run(&c, follow_plan, &plan, &tr) == CHAIN_RUN_BAD_STATE && plan.calls == 0u && c.count == 2u);       /* already resolving */
    CHECK(chain_run(NULL, follow_plan, &plan, &tr) == CHAIN_RUN_INVALID_ARGUMENT);
    CHECK(chain_run(&c, NULL, &plan, &tr) == CHAIN_RUN_INVALID_ARGUMENT);
    CHECK(chain_run(&c, follow_plan, &plan, NULL) == CHAIN_RUN_BAD_STATE);
    chain_discard(NULL);
    build(2u);
    CHECK(chain_run(&c, follow_plan, &plan, NULL) == CHAIN_RUN_OK);
    PASS("a_chain_that_is_empty_or_already_resolving_is_refused_and_arguments_are_checked");
}

int main(void)
{
    test_each_link_is_resolved_once_newest_first();
    test_a_negated_link_is_recorded_and_the_rest_continue();
    test_a_fault_stops_and_keeps_the_faulty_link();
    test_an_unknown_outcome_is_a_fault();
    test_single_link_and_full_chain();
    test_state_and_arguments();
    return 0;
}
