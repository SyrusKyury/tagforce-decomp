/* Per-effect binding verification.
 *
 * A script binding replaces or adds one behavior (a binding key, see duel_provider.h). It is only QUALIFIED when it has been shown
 * to behave like the original: for each of four scenarios (solo or Tag Duel, activation allowed or denied) the trace produced
 * with the binding is compared with the reference trace using shadow_compare, and all four must be identical. A scenario that was
 * not run, or a binding with no runs, is UNQUALIFIED, not "probably fine": a path that was missed stays unqualified. One
 * difference makes the binding DIVERGED and the first difference of the first diverging scenario is kept for the report.
 * For an ADD (no original behavior) the reference is the author's own expected trace for the same scenarios; the check is the same.
 * Results are stored per key in a VerifyBook; a new run for a scenario replaces the old result of that scenario (a later fix can
 * qualify a binding). verify_gate lists the script bindings of a manifest that are not qualified: those must not be activated
 * for a duel that requires verified behavior. Original (C) bindings are never listed.
 *
 * Threading: one session; not thread safe. No allocation.
 */
#ifndef DUEL_VERIFY_H
#define DUEL_VERIFY_H

#include <stdint.h>

#include "../provider/duel_provider.h"
#include "../shadow/duel_shadow.h"

#define VERIFY_SCENARIOS 4u
#define VERIFY_KEYS_MAX PROV_MAX

typedef enum VerifyScenario {
    SC_SOLO_ALLOWED = 0,
    SC_SOLO_DENIED = 1,
    SC_TAG_ALLOWED = 2,
    SC_TAG_DENIED = 3
} VerifyScenario;

typedef enum VerifyState {
    VERIFY_UNQUALIFIED = 0,     /* at least one scenario has no run */
    VERIFY_QUALIFIED = 1,       /* all four ran and matched */
    VERIFY_DIVERGED = 2         /* a scenario ran and differed */
} VerifyState;

typedef struct ScenarioResult {
    uint8_t ran;
    uint8_t same;
    ShadowReport report;        /* the first difference when ran and not same */
} ScenarioResult;

typedef struct VerifyEntry {
    BindingKey key;
    ScenarioResult scenario[VERIFY_SCENARIOS];
} VerifyEntry;

typedef struct VerifyBook {
    uint32_t count;
    VerifyEntry entry[VERIFY_KEYS_MAX];
} VerifyBook;

typedef enum VerifyStatus {
    VERIFY_OK = 0,
    VERIFY_INVALID_ARGUMENT,
    VERIFY_FULL,
    VERIFY_BAD_TRACE,           /* a trace was not valid JSON Lines; the run is not recorded */
    VERIFY_NOT_FOUND
} VerifyStatus;

void verify_init(VerifyBook *book);

/* Compares `reference` with `produced` (trace texts) for one scenario of one binding and records the result. */
VerifyStatus verify_run(VerifyBook *book, BindingKey key, VerifyScenario scenario, const char *reference, const char *produced);

VerifyState verify_state(const VerifyBook *book, BindingKey key);

/* First difference of the lowest diverging scenario. VERIFY_NOT_FOUND when the binding has none (qualified, unqualified or unknown). */
VerifyStatus verify_first_difference(const VerifyBook *book, BindingKey key, VerifyScenario *scenario, ShadowReport *report);

/* Script bindings of `manifest` that are not QUALIFIED, in manifest order. Returns how many were written to out[] (capacity cap);
 * *total gets the full count. */
VerifyStatus verify_gate(const VerifyBook *book, const Manifest *manifest, BindingKey *out, uint32_t cap, uint32_t *total);

#endif
