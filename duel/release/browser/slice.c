#include "slice.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "../../ai/view/ai_view.h"
#include "../../core/execution/accept/duel_accept.h"
#include "../../core/execution/checkpoint-write/duel_checkpoint.h"
#include "../../core/execution/pending/duel_advance.h"
#include "../../lua/determinism/lua_determinism.h"
#include "../../lua/failure/lua_failure.h"
#include "../../lua/malicious/lua_malicious.h"
#include "../../lua/queries/lua_queries.h"
#include "../../lua/register/lua_register.h"

#define ORDINARY_SUMMON_ROUTE 0x01010101u    /* summon/history packing: ordinary route, direct, completed, proper */
#define SCRIPT_BUDGET 200000u

typedef struct Out {
    char *buf;
    size_t cap;
    size_t len;
} Out;

static void say(Out *o, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    if (o->len + 1u < o->cap) {
        int n = vsnprintf(o->buf + o->len, o->cap - o->len, fmt, ap);
        if (n > 0) {
            o->len += (size_t)n < o->cap - o->len ? (size_t)n : o->cap - o->len - 1u;
        }
    }
    va_end(ap);
}

static SliceStatus fail(Out *o, int step, const char *what)
{
    say(o, "FAILED step %d: %s\n", step, what);
    return SLICE_STEP_FAILED;
}

static const char EFFECT_FILE[] =
    "return Effect.trigger {\n"
    "  on = Event.normal_summon,\n"
    "  observe = 'other',\n"
    "  zone = 'field',\n"
    "  condition = function(ctx, event) return true end,\n"
    "  resolve = function(ctx) ctx:gain_lp(ctx.controller, 300) end\n"
    "}\n";

/* glue: the stored resolve function is not callable from the registry yet (W06-G records presence only), so the slice runs the
 * same body as text. */
static const char RESOLVE_BODY[] = "ctx:gain_lp(ctx.controller, 300)";

static void put(ZoneTable *t, unsigned id, unsigned player, ZoneKind kind, unsigned pos)
{
    InstanceId i = {id};
    ZoneId z = {(uint8_t)player, (uint8_t)kind};
    (void)zones_place(t, i, z, pos);
}

/* glue: the rules layer would roll this die; the rule here only proves a bounded, chunked, recorded advance. */
static StepResult die_rule(StepContext *ctx, RuleOutput *out)
{
    uint32_t v = 0u;
    StepResult r = step_draw(ctx, 6u, &v);
    if (r != STEP_DONE) {
        return r;
    }
    out->next = (journal_count(ctx->journal) >= 40u) ? RULE_FINISHED : RULE_CONTINUE;
    return STEP_DONE;
}

static AcceptSession session;
static ZoneTable zones;
static TeamLayout layout;
static DuelRng duel_rng;
static DuelRng ai_rng;
static RegTable regs;
static AiObservation obs;
static LegalList host_list;
static DecisionRequest request;
static ViewEntry view[AI_VIEW_MAX_ENTRIES];
static char ckpt[CKPT_ENCODED_MAX];

SliceStatus slice_run(unsigned long long seed, char *out, size_t capacity)
{
    if (out == NULL || capacity < SLICE_MIN_OUTPUT) {
        return SLICE_INVALID_ARGUMENT;
    }
    Out o = {out, capacity, 0u};
    out[0] = '\0';
    char err[160];
    int32_t lp[2] = {8000, 8000};

    accept_init(&session);
    (void)rng_init(&duel_rng, seed);
    (void)rng_init(&ai_rng, seed ^ 0x5DEECE66Dull);
    (void)zones_init(&zones, 2u);
    (void)teams_layout_init(&layout, 2u);
    reg_table_init(&regs);
    Journal *journal = &session.core.journal;

    /* 1 */
    LuaSandbox *sb = luasb_open(4u * 1024u * 1024u);
    if (sb == NULL || reg_install(sb) != REG_OK || malg_install(sb) != MALG_OK || det_install(sb, &duel_rng, journal) != DET_OK ||
        ops_install(sb) != OPS_OK) {
        luasb_close(sb);
        return fail(&o, 1, "sandbox setup");
    }
    say(&o, "sandbox ready: guards, deterministic pairs, registration, operations\n");

    /* 2 */
    if (reg_load(sb, &regs, "welcome", EFFECT_FILE, sizeof EFFECT_FILE - 1u, SCRIPT_BUDGET, err, sizeof err) != REG_OK) {
        luasb_close(sb);
        return fail(&o, 2, err);
    }
    const RegDescriptor *d = reg_find(&regs, "welcome");
    if (d == NULL) {
        luasb_close(sb);
        return fail(&o, 2, "descriptor missing");
    }
    say(&o, "registered %s family=%d event=%d scope=%d zone=%d condition=%d resolve=%d\n", d->stem, (int)d->family, (int)d->event,
        (int)d->scope, (int)d->zone, (int)d->has_condition, (int)d->has_resolve);

    /* 3 */
    put(&zones, 1u, 0u, ZONE_DECK, 0u); put(&zones, 2u, 0u, ZONE_DECK, 1u); put(&zones, 3u, 0u, ZONE_DECK, 2u);
    put(&zones, 4u, 0u, ZONE_HAND, 0u); put(&zones, 5u, 0u, ZONE_HAND, 1u);
    put(&zones, 6u, 0u, ZONE_MONSTER, 1u);                      /* the effect's source, already on the field */
    put(&zones, 11u, 1u, ZONE_DECK, 0u); put(&zones, 12u, 1u, ZONE_DECK, 1u); put(&zones, 13u, 1u, ZONE_HAND, 0u);
    put(&zones, 14u, 1u, ZONE_MONSTER, 0u);
    InstanceId summoned = {4u};
    if (zones_move(&zones, summoned, (ZoneId){0u, ZONE_MONSTER}, 0u) != ZONES_OK || journal_begin(journal) != JOURNAL_OK ||
        journal_append(journal, (uint16_t)JOURNAL_KIND_SUMMON, 0u, 4u, ORDINARY_SUMMON_ROUTE, NULL) != JOURNAL_OK || journal_commit(journal) != JOURNAL_OK) {
        luasb_close(sb);
        return fail(&o, 3, "normal summon");
    }
    say(&o, "player 0 normal summons card 4: monster zone holds %u cards\n", (unsigned)zones_count(&zones, (ZoneId){0u, ZONE_MONSTER}));

    /* 4: glue: the trigger match (event, scope "other" = the summoned card is not the source) */
    OpContext ctx = {0u, 2u, OPCAP_LIFE_POINTS};
    if (d->event == REG_EVENT_NORMAL_SUMMON && d->scope == REG_SCOPE_OTHER && summoned.value != 6u) {
        EffectScripts scripts = {NULL, 0u, RESOLVE_BODY, sizeof RESOLVE_BODY - 1u};
        EffectReport rep;
        EffectOutcome eo = effect_run(sb, &ctx, &scripts, journal, lp, SCRIPT_BUDGET, &rep);
        if (eo != EFFECT_RESOLVED) {
            luasb_close(sb);
            return fail(&o, 4, rep.error);
        }
        say(&o, "trigger fired: life points %d / %d, resolve events %u\n", (int)lp[0], (int)lp[1], (unsigned)rep.resolve_events);
    }

    /* 5 */
    size_t n = 0u;
    int64_t r1 = 0, r2 = 0, r3 = 0;
    if (view_build(&zones, &layout, 0u, view, AI_VIEW_MAX_ENTRIES, &n) != VIEW_OK || qry_install(sb, view, n) != QRY_OK) {
        luasb_close(sb);
        return fail(&o, 5, "view");
    }
    static const char Q1[] = "return View.count(0, 'monster')";
    static const char Q2[] = "return View.count(1, 'hand')";
    static const char Q3[] = "return #View.cards(1, 'hand')";
    if (luasb_run(sb, Q1, sizeof Q1 - 1u, "q1", SCRIPT_BUDGET, &r1, err, sizeof err) != LUASB_OK ||
        luasb_run(sb, Q2, sizeof Q2 - 1u, "q2", SCRIPT_BUDGET, &r2, err, sizeof err) != LUASB_OK ||
        luasb_run(sb, Q3, sizeof Q3 - 1u, "q3", SCRIPT_BUDGET, &r3, err, sizeof err) != LUASB_OK) {
        luasb_close(sb);
        return fail(&o, 5, err);
    }
    say(&o, "player 0 sees: own monsters %d, opponent hand count %d, opponent hand named %d\n", (int)r1, (int)r2, (int)r3);
    luasb_close(sb);

    /* 6: glue: the decision request the rules layer would state */
    DecisionId did = {1u};
    PlayerId cpu = {1u};
    if (accept_open_decision(&session, did, cpu) != SUBMIT_OK) {
        return fail(&o, 6, "open decision");
    }
    memset(&request, 0, sizeof request);
    request.id = did;
    request.actor = cpu;
    request.revision = session.core.pending.revision;
    request.optional = true;
    request.choice[0] = (Choice){1u, 13u, 0u};      /* play card 13 */
    request.choice[1] = (Choice){2u, 4u, 0u};       /* attack card 4 */
    request.choice[2] = (Choice){2u, 6u, 0u};       /* attack card 6 */
    request.count = 3u;
    if (ai_observe(&session.core.pending, &request, &zones, &layout, cpu, &obs, &host_list) != AIVIEW_OK) {
        return fail(&o, 6, "observation");
    }
    uint32_t idx = 0u;
    Action act;
    if (ai_decide_seeded(&obs, &ai_rng, &idx) != AI_OK || legal_to_action(&request, &host_list, idx, &act) != LEGAL_OK) {
        return fail(&o, 6, "decision");
    }
    SubmittedDecision who = {did, request.revision, cpu};
    Receipt receipt, again;
    ValidateStatus why = VALIDATE_OK;
    if (accept_submit(&session, &who, &act, &receipt, &why) != ACCEPT_OK ||
        accept_submit(&session, &who, &act, &again, &why) != ACCEPT_DUPLICATE || again.number != receipt.number) {
        return fail(&o, 6, "submission");
    }
    say(&o, "cpu legal actions %u, view entries %u, chose index %u kind %u, receipt %u (duplicate answered with the same receipt)\n",
        (unsigned)obs.action_count, (unsigned)obs.view_count, (unsigned)idx, (unsigned)act.kind, (unsigned)receipt.number);

    /* 7 */
    {
        AdvanceReport rep;
        unsigned calls = 0u;
        AdvanceStatus st;
        do {
            st = duel_advance(&session.core, &duel_rng, die_rule, NULL, 2u, &rep);
            calls++;
        } while (st == ADVANCE_YIELDED && calls < 64u);
        if (st != ADVANCE_FINISHED) {
            return fail(&o, 7, "advance");
        }
        say(&o, "bounded advance finished after %u calls, journal holds %u events, rng draws %u\n", calls,
            (unsigned)journal_count(journal), (unsigned)rngrec_count(journal));
    }

    /* 8 */
    size_t len = 0u;
    char hex[SHA256_HEX_SIZE];
    if (checkpoint_encode(&session.core, ckpt, sizeof ckpt, &len, hex) != CKPT_OK || !checkpoint_verify(ckpt, len)) {
        return fail(&o, 8, "checkpoint");
    }
    say(&o, "checkpoint %u bytes\nstate_hash %s\n", (unsigned)len, hex);
    return SLICE_OK;
}
