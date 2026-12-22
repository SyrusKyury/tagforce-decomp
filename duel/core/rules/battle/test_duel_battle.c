#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "duel_battle.h"
#include "../../status/recompute/duel_recompute.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)

static IdsRegistry ids;
static ZoneTable zones;
static StatusStore st;
static CardRef atk_card, def_card, other;
static const ZoneId MON0 = {0u, (uint8_t)ZONE_MONSTER};
static const ZoneId MON1 = {1u, (uint8_t)ZONE_MONSTER};
static const ZoneId GY1 = {1u, (uint8_t)ZONE_GRAVEYARD};

static void setup(void)
{
    ids_registry_init(&ids);
    CHECK(zones_init(&zones, 2u) == ZONES_OK);
    status_init(&st);
    CHECK(ids_instance_create(&ids, (DefinitionId){1u}, &atk_card) == IDS_OK && zones_place(&zones, atk_card.instance, MON0, 0u) == ZONES_OK);
    CHECK(ids_instance_create(&ids, (DefinitionId){2u}, &def_card) == IDS_OK && zones_place(&zones, def_card.instance, MON1, 0u) == ZONES_OK);
    CHECK(ids_instance_create(&ids, (DefinitionId){3u}, &other) == IDS_OK && zones_place(&zones, other.instance, MON1, 1u) == ZONES_OK);
}

typedef struct Reader {
    CardRef a, t;
    int32_t base_a, base_t;
    uint32_t calls;
} Reader;

static int read_values(void *user, int32_t *a, int32_t *t)
{
    Reader *r = (Reader *)user;
    Effective ea, et;
    r->calls++;
    if (status_effective(&st, r->a, STATUS_ATK, r->base_a, &ea) != RECOMPUTE_OK || status_effective(&st, r->t, STATUS_ATK, r->base_t, &et) != RECOMPUTE_OK) {
        return 1;
    }
    *a = ea.value;
    *t = et.value;
    return 0;
}

static void boost(CardRef who, int32_t v, uint32_t src)
{
    StatusSpec s;
    memset(&s, 0, sizeof s);
    s.source_effect = src;
    s.beneficiary = who;
    s.kind = STATUS_ATK;
    s.value = v;
    CHECK(status_apply(&st, &s, NULL) == STATUS_OK);
}

static void test_t20_atk_change_before_the_calculation_changes_the_damage(void)
{
    Battle b;
    Reader r = {{{0u}, {0u}}, {{0u}, {0u}}, 1800, 2000, 0u};
    DamageOutcome o;
    setup();
    r.a = atk_card;
    r.t = def_card;
    CHECK(battle_declare(&b, atk_card, 0u, 1u, TARGET_ATTACK, def_card, MON1, 0u) == BATTLE_OK);
    CHECK(battle_begin_damage(&b, &ids, &zones) == BATTLE_OK && b.state == B_DAMAGE);
    CHECK(battle_step(&b, read_values, &r) == BATTLE_OK);                       /* START -> BEFORE_CALC */
    boost(atk_card, 600, 50u);                                                  /* a response in the window: 1800 -> 2400 */
    CHECK(battle_step(&b, read_values, &r) == BATTLE_OK && b.dmg.step == DS_CALC && r.calls == 1u);
    boost(atk_card, 5000, 51u);                                                 /* after the calculation: no effect */
    CHECK(battle_step(&b, read_values, &r) == BATTLE_OK && battle_step(&b, read_values, &r) == BATTLE_OK && battle_step(&b, read_values, &r) == BATTLE_OK);
    CHECK(b.state == B_FINISHED && r.calls == 1u && b.reads == 1u);
    CHECK(battle_result(&b, &o) == BATTLE_OK && o.target_destroyed == 1u && o.damage == 400u && o.damaged_player == 1u);
    PASS("t20_an_atk_change_made_before_the_calculation_changes_the_damage_and_the_values_are_read_once");
}

static void test_t20_removed_target_stops_the_damage_step_and_never_hits_the_new_occupant(void)
{
    Battle b;
    DamageOutcome o;
    setup();
    CHECK(battle_declare(&b, atk_card, 0u, 1u, TARGET_ATTACK, def_card, MON1, 0u) == BATTLE_OK);
    CHECK(zones_move(&zones, def_card.instance, GY1, 0u) == ZONES_OK);          /* the target leaves */
    CHECK(battle_begin_damage(&b, &ids, &zones) == BATTLE_TARGET_GONE && b.state == B_TARGET_GONE);
    CHECK(battle_result(&b, &o) == BATTLE_BAD_STATE && o.damage == 0u);           /* no damage, no step */
    CHECK(battle_step(&b, read_values, NULL) == BATTLE_BAD_STATE);
    PASS("a_target_that_left_stops_the_attack_before_the_damage_step_with_no_damage");
}

static void test_replay_to_another_target_or_direct(void)
{
    Battle b;
    Reader r;
    DamageOutcome o;
    setup();
    r.a = atk_card;
    r.t = other;
    r.base_a = 1800;
    r.base_t = 1000;
    r.calls = 0u;
    CHECK(battle_declare(&b, atk_card, 0u, 1u, TARGET_ATTACK, def_card, MON1, 0u) == BATTLE_OK);
    CHECK(zones_move(&zones, def_card.instance, GY1, 0u) == ZONES_OK);
    CHECK(battle_begin_damage(&b, &ids, &zones) == BATTLE_TARGET_GONE);
    CHECK(battle_replay(&b, TARGET_ATTACK, other, MON1, 1u) == BATTLE_OK && b.state == B_DECLARED && b.replays == 1u);
    CHECK(battle_begin_damage(&b, &ids, &zones) == BATTLE_OK);
    for (int i = 0; i < 5; i++) {
        CHECK(battle_step(&b, read_values, &r) == BATTLE_OK);
    }
    CHECK(battle_result(&b, &o) == BATTLE_OK && o.target_destroyed == 1u && o.damage == 800u);
    /* a direct attack after the target is gone */
    CHECK(battle_declare(&b, atk_card, 0u, 1u, TARGET_ATTACK, other, MON1, 1u) == BATTLE_OK);
    CHECK(zones_remove(&zones, other.instance) == ZONES_OK);
    CHECK(battle_begin_damage(&b, &ids, &zones) == BATTLE_TARGET_GONE);
    CHECK(battle_replay(&b, TARGET_DIRECT, atk_card, MON1, 0u) == BATTLE_OK && battle_begin_damage(&b, &ids, &zones) == BATTLE_OK);
    r.calls = 0u;
    for (int i = 0; i < 5; i++) {
        CHECK(battle_step(&b, read_values, &r) == BATTLE_OK);
    }
    CHECK(battle_result(&b, &o) == BATTLE_OK && o.damage == 1800u && o.damaged_player == 1u && o.target_destroyed == 0u);
    PASS("after_a_removed_target_the_attacker_can_replay_against_another_monster_or_directly");
}

static void test_a_new_card_in_the_old_slot_is_not_the_target(void)
{
    Battle b;
    CardRef fresh;
    setup();
    CHECK(battle_declare(&b, atk_card, 0u, 1u, TARGET_ATTACK, def_card, MON1, 0u) == BATTLE_OK);
    CHECK(zones_remove(&zones, def_card.instance) == ZONES_OK);
    CHECK(ids_instance_create(&ids, (DefinitionId){9u}, &fresh) == IDS_OK && zones_place(&zones, fresh.instance, MON1, 0u) == ZONES_OK);
    CHECK(battle_begin_damage(&b, &ids, &zones) == BATTLE_TARGET_GONE);
    CHECK(stale_leave_and_return(&ids, &zones, fresh.instance, MON1, 0u, &fresh) == STALE_OK);       /* same slot again, new incarnation */
    PASS("a_different_card_or_a_new_incarnation_in_the_slot_is_never_taken_for_the_declared_target");
}

static void test_replay_limit_and_state_checks(void)
{
    Battle b;
    DamageOutcome o;
    setup();
    CHECK(battle_declare(&b, atk_card, 0u, 1u, TARGET_ATTACK, def_card, MON1, 0u) == BATTLE_OK);
    CHECK(battle_replay(&b, TARGET_DIRECT, atk_card, MON1, 0u) == BATTLE_BAD_STATE);   /* not gone yet */
    CHECK(battle_result(&b, &o) == BATTLE_BAD_STATE);
    CHECK(zones_remove(&zones, def_card.instance) == ZONES_OK);
    for (uint32_t i = 0u; i < BATTLE_MAX_REPLAYS; i++) {
        CHECK(battle_begin_damage(&b, &ids, &zones) == BATTLE_TARGET_GONE);
        CHECK(battle_replay(&b, TARGET_ATTACK, def_card, MON1, 0u) == BATTLE_OK);
    }
    CHECK(battle_begin_damage(&b, &ids, &zones) == BATTLE_TARGET_GONE);
    CHECK(battle_replay(&b, TARGET_ATTACK, def_card, MON1, 0u) == BATTLE_REPLAY_LIMIT && b.state == B_TARGET_GONE);
    CHECK(battle_begin_damage(&b, &ids, &zones) == BATTLE_BAD_STATE);
    PASS("a_replay_needs_a_gone_target_and_is_bounded");
}

static void test_a_gone_attacker_cancels_the_battle(void)
{
    static const ZoneId GY0 = {0u, (uint8_t)ZONE_GRAVEYARD};
    Battle b;
    DamageOutcome o;
    CardRef again;
    setup();                                                    /* it left the field */
    CHECK(battle_declare(&b, atk_card, 0u, 1u, TARGET_ATTACK, def_card, MON1, 0u) == BATTLE_OK);
    CHECK(zones_move(&zones, atk_card.instance, GY0, 0u) == ZONES_OK);
    CHECK(battle_begin_damage(&b, &ids, &zones) == BATTLE_CANCELLED && b.state == B_CANCELLED);
    CHECK(battle_result(&b, &o) == BATTLE_BAD_STATE && o.damage == 0u && o.target_destroyed == 0u);
    CHECK(battle_replay(&b, TARGET_DIRECT, atk_card, MON1, 0u) == BATTLE_BAD_STATE);
    setup();                                                    /* it came back to the same slot: not the declared attacker */
    CHECK(battle_declare(&b, atk_card, 0u, 1u, TARGET_DIRECT, atk_card, MON1, 0u) == BATTLE_OK);
    CHECK(stale_leave_and_return(&ids, &zones, atk_card.instance, MON0, 0u, &again) == STALE_OK);
    CHECK(battle_begin_damage(&b, &ids, &zones) == BATTLE_CANCELLED);
    setup();                                                    /* the opponent took control of it */
    CHECK(battle_declare(&b, atk_card, 0u, 1u, TARGET_ATTACK, def_card, MON1, 0u) == BATTLE_OK);
    CHECK(zones_move(&zones, atk_card.instance, MON1, 3u) == ZONES_OK);
    CHECK(battle_begin_damage(&b, &ids, &zones) == BATTLE_CANCELLED);
    PASS("an_attacker_that_left_returned_or_changed_side_cancels_the_battle_without_damage");
}

static void test_a_card_leaving_inside_the_damage_step(void)
{
    static const ZoneId GY0 = {0u, (uint8_t)ZONE_GRAVEYARD};
    Battle b;
    Reader r = {{{0u}, {0u}}, {{0u}, {0u}}, 1800, 1000, 0u};
    DamageOutcome o;
    setup();
    r.a = atk_card;
    r.t = def_card;
    CHECK(battle_declare(&b, atk_card, 0u, 1u, TARGET_ATTACK, def_card, MON1, 0u) == BATTLE_OK);
    CHECK(battle_confirm(&b, &ids, &zones) == BATTLE_BAD_STATE);
    CHECK(battle_begin_damage(&b, &ids, &zones) == BATTLE_OK && battle_confirm(&b, &ids, &zones) == BATTLE_OK);
    CHECK(zones_move(&zones, def_card.instance, GY1, 0u) == ZONES_OK);
    CHECK(battle_confirm(&b, &ids, &zones) == BATTLE_CANCELLED && b.state == B_CANCELLED && battle_result(&b, &o) == BATTLE_BAD_STATE);
    setup();
    CHECK(battle_declare(&b, atk_card, 0u, 1u, TARGET_ATTACK, def_card, MON1, 0u) == BATTLE_OK && battle_begin_damage(&b, &ids, &zones) == BATTLE_OK);
    CHECK(battle_step(&b, read_values, &r) == BATTLE_OK && battle_step(&b, read_values, &r) == BATTLE_OK);
    CHECK(zones_move(&zones, atk_card.instance, GY0, 0u) == ZONES_OK);        /* after the calculation the result stands */
    CHECK(battle_confirm(&b, &ids, &zones) == BATTLE_OK && b.state == B_DAMAGE);
    CHECK(battle_confirm(NULL, &ids, &zones) == BATTLE_INVALID_ARGUMENT);
    PASS("a_participant_leaving_before_the_calculation_cancels_and_after_it_does_not");
}

static int failing_read(void *user, int32_t *a, int32_t *t)
{
    (void)user;
    (void)a;
    (void)t;
    return 1;
}

static void test_read_failure_and_arguments(void)
{
    Battle b;
    Reader r = {{{0u}, {0u}}, {{0u}, {0u}}, 1, 1, 0u};
    CardRef none = {{0u}, {0u}};
    setup();
    CHECK(battle_declare(&b, atk_card, 0u, 1u, TARGET_ATTACK, def_card, MON1, 0u) == BATTLE_OK && battle_begin_damage(&b, &ids, &zones) == BATTLE_OK);
    CHECK(battle_step(&b, failing_read, &r) == BATTLE_OK);                             /* START -> BEFORE_CALC does not read */
    CHECK(battle_step(&b, failing_read, &r) == BATTLE_READ_FAILED && b.dmg.step == DS_BEFORE_CALC && b.reads == 0u);
    CHECK(battle_declare(NULL, atk_card, 0u, 1u, TARGET_ATTACK, def_card, MON1, 0u) == BATTLE_INVALID_ARGUMENT);
    CHECK(battle_declare(&b, none, 0u, 1u, TARGET_ATTACK, def_card, MON1, 0u) == BATTLE_INVALID_ARGUMENT);
    CHECK(battle_declare(&b, atk_card, 0u, 0u, TARGET_ATTACK, def_card, MON1, 0u) == BATTLE_INVALID_ARGUMENT);
    CHECK(battle_declare(&b, atk_card, 0u, 1u, (TargetMode)9, def_card, MON1, 0u) == BATTLE_INVALID_ARGUMENT);
    CHECK(battle_declare(&b, atk_card, 0u, 1u, TARGET_ATTACK, none, MON1, 0u) == BATTLE_INVALID_ARGUMENT);   /* a monster target needs a reference */
    CHECK(battle_begin_damage(NULL, &ids, &zones) == BATTLE_INVALID_ARGUMENT && battle_step(NULL, failing_read, NULL) == BATTLE_INVALID_ARGUMENT);
    CHECK(battle_result(NULL, NULL) == BATTLE_INVALID_ARGUMENT);
    PASS("a_failing_value_read_stops_the_calculation_and_bad_arguments_are_refused");
}

int main(void)
{
    test_t20_atk_change_before_the_calculation_changes_the_damage();
    test_t20_removed_target_stops_the_damage_step_and_never_hits_the_new_occupant();
    test_replay_to_another_target_or_direct();
    test_a_new_card_in_the_old_slot_is_not_the_target();
    test_replay_limit_and_state_checks();
    test_a_gone_attacker_cancels_the_battle();
    test_a_card_leaving_inside_the_damage_step();
    test_read_failure_and_arguments();
    return 0;
}
