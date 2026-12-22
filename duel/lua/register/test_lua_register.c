#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lua_register.h"

#define CHECK(cond)                                                   \
    do {                                                              \
        if (!(cond)) {                                                \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            exit(1);                                                  \
        }                                                             \
    } while (0)
#define PASS(name) printf("PASS %s\n", name)
#define LOAD(sb, t, stem, text, err) reg_load((sb), (t), (stem), (text), strlen(text), 1000000u, (err), sizeof(err))

static LuaSandbox *fresh(void)
{
    LuaSandbox *sb = luasb_open(4u * 1024u * 1024u);
    CHECK(sb != NULL && reg_install(sb) == REG_OK);
    return sb;
}

static void test_observer_example_registers(void)
{
    LuaSandbox *sb = fresh();
    RegTable t;
    char err[200];
    reg_table_init(&t);
    CHECK(LOAD(sb, &t, "welcome",
               "return Effect.trigger { on = Event.normal_summon, observe = 'other', zone = 'field',\n"
               "  condition = function(ctx, event) return true end, resolve = function(ctx) end }", err) == REG_OK);
    const RegDescriptor *d = reg_find(&t, "welcome");
    CHECK(d != NULL && d->family == REG_FAMILY_TRIGGER && d->event == REG_EVENT_NORMAL_SUMMON && d->scope == REG_SCOPE_OTHER);
    CHECK(d->zone == REG_ZONE_FIELD && d->has_condition == 1 && d->has_resolve == 1 && strcmp(d->stem, "welcome") == 0 && t.count == 1u);
    luasb_close(sb);
    PASS("the_observer_example_registers_with_all_its_fields");
}

static void test_defaults_and_ignition(void)
{
    LuaSandbox *sb = fresh();
    RegTable t;
    char err[200];
    reg_table_init(&t);
    CHECK(LOAD(sb, &t, "plain", "return Effect.trigger { on = Event.flip_summon, resolve = function() end }", err) == REG_OK);
    const RegDescriptor *d = reg_find(&t, "plain");
    CHECK(d->scope == REG_SCOPE_SELF && d->zone == REG_ZONE_FIELD && d->has_condition == 0);
    CHECK(LOAD(sb, &t, "boost", "return Effect.ignition { zone = 'hand', resolve = function() end }", err) == REG_OK);
    d = reg_find(&t, "boost");
    CHECK(d->family == REG_FAMILY_IGNITION && d->event == REG_EVENT_NONE && d->zone == REG_ZONE_HAND);
    luasb_close(sb);
    PASS("scope_and_zone_default_and_ignition_has_no_event");
}

static void test_each_event_name_maps(void)
{
    static const struct { const char *name; RegEvent ev; } E[] = {
        {"normal_summon", REG_EVENT_NORMAL_SUMMON}, {"flip_summon", REG_EVENT_FLIP_SUMMON}, {"special_summon", REG_EVENT_SPECIAL_SUMMON},
        {"destroyed", REG_EVENT_DESTROYED}, {"sent_to_graveyard", REG_EVENT_SENT_TO_GRAVEYARD}, {"attack_declared", REG_EVENT_ATTACK_DECLARED},
        {"phase_start", REG_EVENT_PHASE_START}, {"phase_end", REG_EVENT_PHASE_END}};
    for (size_t i = 0; i < sizeof E / sizeof E[0]; i++) {
        LuaSandbox *sb = fresh();
        RegTable t;
        char err[200], text[200], stem[16];
        reg_table_init(&t);
        snprintf(text, sizeof text, "return Effect.trigger { on = Event.%s, resolve = function() end }", E[i].name);
        snprintf(stem, sizeof stem, "e%zu", i);
        CHECK(LOAD(sb, &t, stem, text, err) == REG_OK && reg_find(&t, stem)->event == E[i].ev);
        luasb_close(sb);
    }
    PASS("every_event_name_maps_to_its_code");
}

static void test_validation_before_activation(void)
{
    static const struct { const char *text; const char *fragment; } BAD[] = {
        {"return Effect.trigger { on = Event.normal_summon }", "missing resolve"},
        {"return Effect.trigger { resolve = function() end }", "missing on"},
        {"return Effect.trigger { on = 'nonsense', resolve = function() end }", "bad on"},
        {"return Effect.trigger { on = Event.nonsense, resolve = function() end }", "unknown event"},
        {"return Effect.trigger { on = Event.normal_summon, observe = 'nobody', resolve = function() end }", "bad observe"},
        {"return Effect.trigger { on = Event.phase_end, observe = 'any', resolve = function() end }", "not allowed on phase_end"},
        {"return Effect.trigger { on = Event.normal_summon, zone = 'moon', resolve = function() end }", "bad zone"},
        {"return Effect.trigger { on = Event.normal_summon, resolve = 5 }", "must be a function"},
        {"return Effect.trigger { on = Event.normal_summon, condition = 'x', resolve = function() end }", "condition must be a function"},
        {"return Effect.trigger { on = Event.normal_summon, zzz = 1, aaa = 2, resolve = function() end }", "unknown field aaa"},
        {"return Effect.trigger { on = Event.normal_summon, [1] = 1, resolve = function() end }", "unknown field <number key>"},
        {"return Effect.trigger(5)", "expected a table"},
        {"return Effect.continuous { }", "unsupported family"},
        {"return Effect.rule { }", "unsupported family"},
        {"return 5", "descriptor table"},
        {"return {}", "no family"},
        {"return nil", "descriptor table"},
        {"return Effect.nonexistent {}", "attempt to call"},
        {"error('boom')", "boom"},
        {"return +", "unexpected symbol"},
    };
    LuaSandbox *sb = fresh();
    RegTable t;
    char err[300];
    reg_table_init(&t);
    for (size_t i = 0; i < sizeof BAD / sizeof BAD[0]; i++) {
        RegStatus st = LOAD(sb, &t, "bad", BAD[i].text, err);
        CHECK(st == REG_SCRIPT_REJECTED);
        if (strstr(err, BAD[i].fragment) == NULL) {
            printf("case %zu: wanted '%s' in '%s'\n", i, BAD[i].fragment, err);
            exit(1);
        }
        CHECK(t.count == 0u);
    }
    luasb_close(sb);
    PASS("invalid_descriptors_are_rejected_with_the_first_problem_and_register_nothing");
}

static void test_hand_made_tables_do_not_bypass_validation(void)
{
    LuaSandbox *sb = fresh();
    RegTable t;
    char err[200];
    reg_table_init(&t);
    CHECK(LOAD(sb, &t, "h1", "return {family = 'trigger', on = 'normal_summon', observe = 'galaxy', resolve = function() end}", err) == REG_SCRIPT_REJECTED);
    CHECK(LOAD(sb, &t, "h2", "return {family = 'trigger', on = 'phase_end', observe = 'any', resolve = function() end}", err) == REG_SCRIPT_REJECTED);
    CHECK(LOAD(sb, &t, "h3", "return {family = 'trigger', on = 'normal_summon', zone = 'moon', resolve = function() end}", err) == REG_SCRIPT_REJECTED);
    CHECK(LOAD(sb, &t, "h4", "return {family = 'wizard', resolve = function() end}", err) == REG_SCRIPT_REJECTED);
    CHECK(LOAD(sb, &t, "h5", "return {family = 'trigger', on = 'moon', resolve = function() end}", err) == REG_SCRIPT_REJECTED);
    CHECK(LOAD(sb, &t, "h6", "return {family = 'trigger', on = 'normal_summon', observe = 5, resolve = function() end}", err) == REG_SCRIPT_REJECTED);
    CHECK(LOAD(sb, &t, "h7", "return {family = 'trigger', on = 'normal_summon', zone = 5, resolve = function() end}", err) == REG_SCRIPT_REJECTED);
    CHECK(LOAD(sb, &t, "h8", "return {family = 'trigger', on = 5, resolve = function() end}", err) == REG_SCRIPT_REJECTED);
    const char *invalid_zone = "return {family='ignition', zone='hand\\0extra', resolve=function() end}";
    CHECK(LOAD(sb, &t, "invalid-zone", invalid_zone, err) == REG_SCRIPT_REJECTED);
    CHECK(LOAD(sb, &t, "h9", "return {family = 'trigger', on = 'destroyed'}", err) == REG_SCRIPT_REJECTED);
    CHECK(t.count == 0u);
    CHECK(LOAD(sb, &t, "ok", "return {family = 'trigger', on = 'destroyed', observe = 'any', zone = 'graveyard', resolve = function() end}", err) == REG_OK);
    CHECK(reg_find(&t, "ok")->scope == REG_SCOPE_ANY && reg_find(&t, "ok")->zone == REG_ZONE_GRAVEYARD);
    luasb_close(sb);
    PASS("a_table_built_by_hand_is_checked_by_the_host_too");
}

static void test_one_registration_per_stem(void)
{
    LuaSandbox *sb = fresh();
    RegTable t;
    char err[200];
    const char *ok = "return Effect.ignition { resolve = function() end }";
    reg_table_init(&t);
    CHECK(LOAD(sb, &t, "same", ok, err) == REG_OK);
    CHECK(LOAD(sb, &t, "same", ok, err) == REG_DUPLICATE_STEM && t.count == 1u && strstr(err, "already") != NULL);
    CHECK(LOAD(sb, &t, "other", ok, err) == REG_OK && t.count == 2u);
    luasb_close(sb);
    PASS("a_stem_registers_once");
}

static void test_a_script_cannot_register_by_side_effect(void)
{
    LuaSandbox *sb = fresh();
    RegTable t;
    char err[200];
    reg_table_init(&t);
    CHECK(LOAD(sb, &t, "sneaky", "Effect.register = function() end local d = Effect.ignition { resolve = function() end } return 5", err) == REG_SCRIPT_REJECTED);
    CHECK(t.count == 0u && luasb_has_global(sb, "register") == 0 && luasb_has_global(sb, "Effect") == 1);
    luasb_close(sb);
    PASS("only_the_returned_descriptor_registers_anything");
}

static void test_table_limits_and_stems(void)
{
    LuaSandbox *sb = fresh();
    RegTable t;
    char err[200], stem[16];
    const char *ok = "return Effect.ignition { resolve = function() end }";
    reg_table_init(&t);
    for (uint32_t i = 0; i < REG_MAX_EFFECTS; i++) {
        snprintf(stem, sizeof stem, "e%u", i);
        CHECK(LOAD(sb, &t, stem, ok, err) == REG_OK);
    }
    CHECK(LOAD(sb, &t, "one-more", ok, err) == REG_TABLE_FULL && t.count == REG_MAX_EFFECTS);
    CHECK(reg_stem_valid("effect-1") && reg_stem_valid("a") && !reg_stem_valid("") && !reg_stem_valid("1a") && !reg_stem_valid("A")
          && !reg_stem_valid("a_b") && !reg_stem_valid("a b") && !reg_stem_valid("a.lua") && !reg_stem_valid(NULL));
    char longstem[REG_STEM_MAX + 2];
    memset(longstem, 'a', sizeof longstem);
    longstem[sizeof longstem - 1u] = '\0';
    CHECK(!reg_stem_valid(longstem));
    reg_table_init(&t);
    CHECK(LOAD(sb, &t, "Bad Stem", ok, err) == REG_INVALID_ARGUMENT);
    luasb_close(sb);
    PASS("stem_grammar_and_the_per_card_limit_are_enforced");
}

static void test_budget_applies_to_registration(void)
{
    LuaSandbox *sb = fresh();
    RegTable t;
    char err[200];
    reg_table_init(&t);
    CHECK(reg_load(sb, &t, "loop", "while true do end", 17u, 20000u, err, sizeof err) == REG_SCRIPT_REJECTED && strstr(err, "budget") != NULL);
    CHECK(reg_load(sb, &t, "ok", "return Effect.ignition { resolve = function() end }", 51u, 100000u, err, sizeof err) == REG_OK);
    luasb_close(sb);
    PASS("an_endless_registration_file_hits_the_instruction_budget");
}

static void test_arguments(void)
{
    LuaSandbox *sb = fresh();
    RegTable t;
    reg_table_init(&t);
    reg_table_init(NULL);
    CHECK(reg_install(NULL) == REG_INVALID_ARGUMENT);
    CHECK(reg_load(NULL, &t, "a", "return 1", 8u, 1000u, NULL, 0u) == REG_INVALID_ARGUMENT);
    CHECK(reg_load(sb, NULL, "a", "return 1", 8u, 1000u, NULL, 0u) == REG_INVALID_ARGUMENT);
    CHECK(reg_load(sb, &t, "a", NULL, 8u, 1000u, NULL, 0u) == REG_INVALID_ARGUMENT);
    CHECK(reg_load(sb, &t, NULL, "return 1", 8u, 1000u, NULL, 0u) == REG_INVALID_ARGUMENT);
    CHECK(reg_find(NULL, "a") == NULL && reg_find(&t, NULL) == NULL && reg_find(&t, "a") == NULL);
    luasb_close(sb);
    LuaSandbox *tiny = luasb_open(24u * 1024u);
    if (tiny != NULL) {
        RegStatus st = reg_install(tiny);
        CHECK(st == REG_INSTALL_FAILED || st == REG_OK);
        luasb_close(tiny);
    }
    PASS("null_arguments_are_rejected_and_a_tiny_sandbox_does_not_crash");
}

int main(void)
{
    test_observer_example_registers();
    test_defaults_and_ignition();
    test_each_event_name_maps();
    test_validation_before_activation();
    test_hand_made_tables_do_not_bypass_validation();
    test_one_registration_per_stem();
    test_a_script_cannot_register_by_side_effect();
    test_table_limits_and_stems();
    test_budget_applies_to_registration();
    test_arguments();
    return 0;
}
