/* 5G3: one native resolver for all worker-compiled existing-card Lua programs. */
#include "tf1_lua_native.h"
#ifdef TF1_NATIVE_NORMAL_OTHER
#include "tf1_normal_observe.h"
#endif
#include "tf1_api.h"
#ifdef TF1_LUA_NATIVE_SELECTION
#include "tf1_relations.h"
#endif
#include "tf1_lua_engine.h"
#include <string.h>
/* 5G8.2: bounded, real-PSP-only selector tracing for the Dian Keto probe.
 * Keep the host and every other card byte-for-byte equivalent in behavior.
 * Two substitutions per format avoid PPSSPP's UNIMPL fmt truncation. */
#if defined(TF1_LUA_NATIVE_SELECTION) && defined(TF1_LUA_RUNTIME_CTX) && !defined(TF1_HOST_TEST)
#include <pspkernel.h>
#define TF1_SELECTION_TRACE(...) sceKernelPrintf(__VA_ARGS__)
#else
#define TF1_SELECTION_TRACE(...) ((void)0)
#endif
#ifdef TF1_LUA_MINIMAL_TEST
#include "tf1_5g2_diag.h"
#endif
/* 5G8.3: recreate the old runtime-proven R5 field-target probe verbatim in
 * callback topology. No worker request, no s_field_request, no slot2 gate.
 * Only the opt-in legacy probe for Dian Keto is redirected (see registry.c).
 * Do not promote to the public selection API; a diagnostic baseline only. */
#if defined(TF1_LUA_NATIVE_SELECTION) && defined(TF1_LUA_LEGACY_SELECTOR_PROBE)
static unsigned s_legacy_slot1_trace, s_legacy_slot4_trace, s_legacy_slot0_trace;
int tf1_lua_legacy_probe_accept(Tf1EffectContext *ctx,int player,int position) {
    int accepted=ctx && ctx->card_id == 4348u &&
        player == get_effect_opponent(ctx) && position>=0 && position<5 &&
        get_field_card_id(player,position) != 0u;
    if (s_legacy_slot1_trace++ < 8u)
        TF1_SELECTION_TRACE("[TF1M] 5G8.3 legacy slot1 accepted=%d\n",accepted);
    return accepted;
}
int tf1_lua_legacy_probe_select(Tf1EffectContext *ctx,Tf1EffectContext *previous) {
    int result;
    if (s_legacy_slot4_trace<8u)
        TF1_SELECTION_TRACE("[TF1M] 5G8.3 legacy slot4 ENTER\n");
    /* SDK wrapper invokes the original libduel_eng + 0xA4330 coroutine. */
    result=select_target(ctx,previous);
    if (s_legacy_slot4_trace++ < 8u)
        TF1_SELECTION_TRACE("[TF1M] 5G8.3 legacy slot4 rc=%d\n",result);
    return result;
}
int tf1_lua_legacy_probe_resolve(Tf1EffectContext *ctx,Tf1EffectContext *previous) {
    (void)ctx;(void)previous;
    if (s_legacy_slot0_trace++ < 3u)
        TF1_SELECTION_TRACE("[TF1M] 5G8.3 legacy slot0 NOOP\n");
    /* Old Probe A: intentionally no LP gain or destruction. Native cleanup
     * should return a Normal Spell to the GY when slot0 completes. */
    return 0;
}
#endif

#if defined(TF1_LUA_R5_LUA_BRIDGE) && defined(TF1_LUA_NATIVE_SELECTION) && defined(TF1_LUA_RUNTIME_CTX) && defined(TF1_LUA_FIELD_QUERY)
/* 5G8.4 isolated proof: callback registration mirrors the runtime-proven R5
 * topology. Candidate lists are derived ON DEMAND from Lua in slot1, instead
 * of being frozen in slot2 (which can be reentered with transient contexts).
 * No independent global *selection* state is created: native EffectContext
 * still owns all selected CardRefs. A bounded read-only candidate cache added
 * in 5G8.5 also accepts empty results in 5G8.6.
 */
static unsigned s_r5_lua_gate_trace, s_r5_lua_ui_trace, s_r5_lua_resolve_trace;
/* In-scan memoization. The key covers the entire immutable Lua-visible
 * snapshot and source event; revalidation is still performed natively for
 * every candidate. No target is stored outside native EffectContext. */
static struct {
    const Tf1EffectContext *ctx;
    uint16_t source_event,source_serial;
    uint32_t event_payload;
    uint8_t valid;
    Tf1LuaRuntimeSnapshot snapshot;
    Tf1LuaRuntimeReply reply;
} s_r5_lua_cache;
static void r5_lua_invalidate_cache(void) {
    s_r5_lua_cache.valid=0;
    s_r5_lua_cache.ctx=NULL;
}
#ifdef TF1_HOST_TEST
unsigned tf1_lua_r5_cache_misses;
unsigned tf1_lua_r5_cache_hits;
#endif
/* Native snapshot defined below. */
static int native_snapshot(Tf1EffectContext *ctx,unsigned phase,Tf1LuaRuntimeSnapshot *snapshot);
int tf1_lua_r5_lua_accept(Tf1EffectContext *ctx,int player,int position) {
    Tf1LuaRuntimeSnapshot snapshot;
    Tf1LuaRuntimeReply reply;
    Tf1FieldIdentity live;
    unsigned i;
    int ok=0, req_rc=0;
    const Tf1LuaNativeProgram *plan=ctx ? tf1_lua_native_program_find(ctx->card_id) : NULL;
    if (!ctx || !plan || !plan->runtime_mode || !plan->dynamic_target ||
        player<0 || player>1 || position<0 || position>=5 ||
        tf1_capture_field_identity(player,position,&live)!=TF1_STATUS_OK) goto done;
    if (!native_snapshot(ctx,TF1_LUA_RUNTIME_TARGET,&snapshot)) goto done;
    if (s_r5_lua_cache.valid && s_r5_lua_cache.ctx==ctx &&
        s_r5_lua_cache.source_event==ctx->source_event &&
        s_r5_lua_cache.source_serial==(uint16_t)(ctx->runtime_flags&0x7fc0u) &&
        s_r5_lua_cache.event_payload==ctx->event_payload &&
        memcmp(&s_r5_lua_cache.snapshot,&snapshot,sizeof(snapshot))==0) {
        reply=s_r5_lua_cache.reply;
        req_rc=1;
#ifdef TF1_HOST_TEST
        ++tf1_lua_r5_cache_hits;
#endif
    } else {
        memset(&reply,0,sizeof(reply));
        req_rc=tf1_lua_runtime_request(&snapshot,&reply);
#ifdef TF1_HOST_TEST
        ++tf1_lua_r5_cache_misses;
#endif
        /* Only successful, typed target replies (including an empty set)
         * can be memoized. VM faults always force a fresh request. */
        r5_lua_invalidate_cache();
        if (req_rc==1 && reply.select_kind==TF1_LUA_SELECT_TARGET &&
            reply.select_count==1 && reply.candidate_count<=10 &&
            !reply.count && !reply.cost_count) {
            s_r5_lua_cache.ctx=ctx;
            s_r5_lua_cache.source_event=ctx->source_event;
            s_r5_lua_cache.source_serial=(uint16_t)(ctx->runtime_flags&0x7fc0u);
            s_r5_lua_cache.event_payload=ctx->event_payload;
            s_r5_lua_cache.snapshot=snapshot;
            s_r5_lua_cache.reply=reply;
            s_r5_lua_cache.valid=1;
        }
    }
    if(req_rc!=1 || reply.select_kind!=TF1_LUA_SELECT_TARGET || reply.select_count!=1 ||
       !reply.candidate_count || reply.candidate_count>10 || reply.count || reply.cost_count) goto done;
    for(i=0;i<reply.candidate_count;++i) {
        if(reply.candidates[i].player==(unsigned)player &&
           reply.candidates[i].position==(unsigned)position &&
           reply.candidates[i].serial==live.serial &&
           condition_is_targetable_monster(ctx,player,position)) {ok=1;break;}
    }
    /* Native callbacks may run while building available actions. No persistent
     * mutable candidate cache and no side effects on failed queries. */
 done:
    if(s_r5_lua_gate_trace++<24u) {
        TF1_SELECTION_TRACE("[TF1M] 5G9 slot1 card=%u p=%d\n",(unsigned)(ctx?ctx->card_id:0),player);
        TF1_SELECTION_TRACE("[TF1M] 5G9 slot1 pos=%d accepted=%d\n",position,ok);
        TF1_SELECTION_TRACE("[TF1M] 5G9 slot1 lua_reply=%d\n",req_rc);
    }
    return ok;
}
int tf1_lua_r5_lua_select(Tf1EffectContext *ctx,Tf1EffectContext *previous) {
    const Tf1LuaNativeProgram *plan=ctx ? tf1_lua_native_program_find(ctx->card_id) : NULL;
    int rc;
    if (!plan || !plan->runtime_mode || !plan->dynamic_target) return -1;
    rc=select_target(ctx,previous);
    /* Keep an in-progress asynchronous selector untouched (rc=0). On
     * completion the next activation must build a fresh snapshot. */
    if (rc!=0) r5_lua_invalidate_cache();
    if(s_r5_lua_ui_trace++<12u) {
        TF1_SELECTION_TRACE("[TF1M] 5G9 slot4 card=%u rc=%d\n",(unsigned)ctx->card_id,rc);
        TF1_SELECTION_TRACE("[TF1M] 5G9 slot4 refs=%u operands=%u\n",
            (unsigned)(ctx?ctx->cardref_count:0),(unsigned)(ctx?ctx->operand_count:0));
    }
    return rc;
}
#endif
#ifdef TF1_LUA_RUNTIME_CTX
/* Only the callback thread reads duel state. No raw pointers cross to Lua. */
static int native_snapshot(Tf1EffectContext *ctx, unsigned phase, Tf1LuaRuntimeSnapshot *snapshot) {
    int controller,opponent;
    if (!ctx || !snapshot) return 0;
    controller=get_effect_controller(ctx);opponent=get_effect_opponent(ctx);
    if ((unsigned)controller>1u || (unsigned)opponent>1u || controller==opponent) return 0;
    memset(snapshot,0,sizeof(*snapshot));
    snapshot->phase=(uint16_t)phase;
    snapshot->card_id=ctx->card_id;
    snapshot->source_event=ctx->source_event;
    /* Same audited source-serial extraction used by the native target/cost API.
     * The physical serial is NOT the method of Summoning or a target identity. */
    snapshot->source_serial=(uint16_t)((ctx->runtime_flags >> TF1_RUNTIME_SOURCE_SERIAL_SHIFT) & TF1_RUNTIME_SOURCE_SERIAL_MASK);
    snapshot->controller=(uint16_t)controller;
    snapshot->opponent=(uint16_t)opponent;
    snapshot->player_lp=get_lifepoints(controller);
    snapshot->opponent_lp=get_lifepoints(opponent);
    snapshot->generation=tf1_lua_duel_generation();
#ifdef TF1_NATIVE_NORMAL_OTHER
    if(phase==TF1_LUA_RUNTIME_CHECK &&
       (((ctx->source_event>>6)&63u)==TF1_NATIVE_EVENT_NORMAL_SUMMON ||
        ((ctx->source_event>>6)&63u)==TF1_NATIVE_EVENT_FLIP_SUMMON ||
        ((ctx->source_event>>6)&63u)==TF1_NATIVE_EVENT_SPECIAL_SUMMON)) {
        unsigned id=0,player=0,serial=0;
        if(tf1_observe_unpack(ctx->event_payload,&id,&player,&serial)) {
            snapshot->event_subject_kind=2u;
            snapshot->event_subject_card_id=(uint16_t)id;
            snapshot->event_subject_player=(uint8_t)player;
            snapshot->event_subject_serial=(uint16_t)serial;
        } else {
            snapshot->event_subject_kind=1u;
            snapshot->event_subject_card_id=ctx->card_id;
            snapshot->event_subject_player=(uint8_t)controller;
            snapshot->event_subject_serial=snapshot->source_serial;
        }
    }
#endif
    if (snapshot->player_lp<0 || snapshot->opponent_lp<0) return 0;
#ifdef TF1_LUA_NATIVE_SELECTION
    if (phase==TF1_LUA_RUNTIME_RESOLVE && ctx->cardref_count) {
        unsigned i;
        snapshot->selected_count=ctx->cardref_count>5 ? 5 : ctx->cardref_count;
        for(i=0;i<snapshot->selected_count;++i) {
            Tf1Target t;
            if (get_selected_target(ctx,i,&t)==TF1_STATUS_OK &&
                t.player<=1 && t.position<5 && condition_is_targetable_monster(ctx,t.player,t.position)) {
                snapshot->selected_valid|=(uint8_t)(1u<<i);
                snapshot->selected_player[i]=t.player;
                snapshot->selected_position[i]=t.position;
            }
        }
    }
#endif
#ifdef TF1_LUA_FIELD_QUERY
    if (!tf1_lua_collect_monster_snapshot(ctx,snapshot)) return 0;
#endif
    return 1;
}
/* 5G.9: pending payments belong to the native activation's source identity,
 * not one global "last queried card". Native slot2 may check other cards
 * between a successful feasibility query and this card's slot3.
 * The physical source serial is bits 6..14 of runtime_flags (TF1 EU ABI).
 * Never use the pointer: slot2 may receive a transient EffectContext. */
#ifdef TF1_LUA_COST_V1
typedef struct Tf1PendingCost {
    uint16_t card_id,source_event,source_serial,controller;
    unsigned generation;
    Tf1SpellCost cost;
    uint8_t valid;
} Tf1PendingCost;
static Tf1PendingCost s_pending_cost[TF1_LUA_MAX_CARDS];
static uint16_t pending_source_serial(const Tf1EffectContext *ctx) {
    return ctx ? (uint16_t)(ctx->runtime_flags & 0x7fc0u) : 0u;
}
static int pending_matches(const Tf1PendingCost *entry,const Tf1EffectContext *ctx) {
    return entry->valid && ctx && entry->card_id==ctx->card_id &&
        entry->source_event==ctx->source_event &&
        entry->source_serial==pending_source_serial(ctx) &&
        entry->controller==(unsigned)get_effect_controller(ctx) &&
        entry->generation==tf1_lua_duel_generation();
}
static Tf1PendingCost *pending_find(const Tf1EffectContext *ctx) {
    unsigned i;
    for(i=0;i<TF1_LUA_MAX_CARDS;++i)
        if(pending_matches(&s_pending_cost[i],ctx)) return &s_pending_cost[i];
    return NULL;
}
static void pending_discard(const Tf1EffectContext *ctx) {
    Tf1PendingCost *entry=pending_find(ctx);
    if(entry) entry->valid=0;
}
/* A mismatched slot3 for the same Card ID invalidates old plans for that
 * Card ID, but never clears unrelated cards' pending costs. */
static void pending_discard_card(const Tf1EffectContext *ctx) {
    unsigned i;
    if (!ctx) return;
    for(i=0;i<TF1_LUA_MAX_CARDS;++i)
        if(s_pending_cost[i].valid && s_pending_cost[i].card_id==ctx->card_id &&
           s_pending_cost[i].generation==tf1_lua_duel_generation())
            s_pending_cost[i].valid=0;
}
static Tf1PendingCost *pending_reserve(const Tf1EffectContext *ctx) {
    Tf1PendingCost *entry=pending_find(ctx);
    unsigned i;
    if (entry) return entry;
    for(i=0;i<TF1_LUA_MAX_CARDS;++i)
        if(!s_pending_cost[i].valid) return &s_pending_cost[i];
    return NULL; /* never overwrite another card's unpaid activation */
}
void tf1_lua_native_clear_pending_cost(void) {
    memset(s_pending_cost,0,sizeof(s_pending_cost));
#if defined(TF1_LUA_R5_LUA_BRIDGE) && defined(TF1_LUA_NATIVE_SELECTION) && defined(TF1_LUA_FIELD_QUERY)
    r5_lua_invalidate_cache();
#endif
}
#else
void tf1_lua_native_clear_pending_cost(void) {}
#endif
#endif
#ifdef TF1_LUA_COST_V1
/* Native engine owns callback ordering. Never charge at resolve time.
 * The feasibility gate is slot2 and the prepare/payment is slot3. */
static const Tf1SpellCost *find_native_cost(const Tf1EffectContext *ctx) {
    const Tf1LuaNativeProgram *plan;
    if (!ctx) return NULL;
    plan=tf1_lua_native_program_find(ctx->card_id);
    if (!plan || plan->cost.amount==0u) return NULL;
    switch(plan->cost.kind) {
    case TF1_SPELL_COST_LIFEPOINTS:
        return plan->cost.amount<=16000u ? &plan->cost : NULL;
    case TF1_SPELL_COST_DISCARD:
    case TF1_SPELL_COST_RELEASE:
        return plan->cost.amount<=5u ? &plan->cost : NULL;
    default:
        return NULL;
    }
}
static int tf1_lua_check_activation_core(Tf1EffectContext *ctx, int query_argument) {
    const Tf1LuaNativeProgram *plan=ctx ? tf1_lua_native_program_find(ctx->card_id) : NULL;
    const Tf1SpellCost *cost;
    (void)query_argument;
#ifdef TF1_LUA_RUNTIME_CTX
    /* Every slot2 query replaces the previous pending plan. An aborted
     * activation cannot leave a payable plan for the next card query. */
    pending_discard(ctx);
    if (plan && (plan->dynamic_cost || plan->dynamic_condition)) {
        Tf1LuaRuntimeSnapshot snapshot;
        Tf1LuaRuntimeReply reply;
        if (!native_snapshot(ctx,plan->dynamic_condition ? TF1_LUA_RUNTIME_CHECK : TF1_LUA_RUNTIME_COST,&snapshot)) return 0;
        memset(&reply,0,sizeof(reply));
        if (tf1_lua_runtime_request(&snapshot,&reply)!=1 ||
            (plan->dynamic_condition && !reply.condition_ok) || reply.count!=0u) return 0;
        if (!plan->dynamic_cost) {
            if (reply.cost_count) return 0;
            cost=find_native_cost(ctx);
            return cost ? tf1_spell_cost_is_feasible(ctx,cost) : 1;
        }
        if (reply.cost_count!=1u) return 0;
        cost=&reply.cost;
        if (cost->amount==0u ||
            (cost->kind==TF1_SPELL_COST_LIFEPOINTS && cost->amount>16000u) ||
            ((cost->kind==TF1_SPELL_COST_DISCARD || cost->kind==TF1_SPELL_COST_RELEASE) && cost->amount>5u) ||
            (cost->kind!=TF1_SPELL_COST_LIFEPOINTS && cost->kind!=TF1_SPELL_COST_DISCARD && cost->kind!=TF1_SPELL_COST_RELEASE)) return 0;
        if (!tf1_spell_cost_is_feasible(ctx,cost)) return 0;
        {
            Tf1PendingCost *entry=pending_reserve(ctx);
            if (!entry) return 0;
            entry->valid=1;
            entry->card_id=ctx->card_id;
            entry->source_event=ctx->source_event;
            entry->source_serial=pending_source_serial(ctx);
            entry->controller=snapshot.controller;
            entry->generation=snapshot.generation;
            entry->cost=*cost;
        }
        return 1;
    }
#endif
    cost=find_native_cost(ctx);
    return cost ? tf1_spell_cost_is_feasible(ctx,cost) : 0;
}
#if defined(TF1_LUA_NATIVE_SELECTION) && defined(TF1_LUA_RUNTIME_CTX)
/* Only relevant during current native slot2 -> slot4 selection attempt.
 * Never used to resolve old chain links: CardRef operands belong to the engine. */
static struct {
    uint16_t card_id,source_event,controller;
    uint32_t generation;
    uint8_t count,valid;
    struct {uint16_t serial;uint8_t player,position;} candidates[10];
} s_field_request;
static void clear_field_request(void) {memset(&s_field_request,0,sizeof(s_field_request));}
/* Counters cap logging so the native engine's hot candidate scan is not flooded.
 * Scoped to Dian Keto for legacy trace compatibility, not gameplay. */
static unsigned s_trace_check, s_trace_gate, s_trace_slot4, s_trace_resolve;
static int trace_4348(const Tf1EffectContext *ctx) {return ctx && ctx->card_id==4348u;}

static int has_native_candidate(Tf1EffectContext *ctx,int player,int position) {
    Tf1FieldIdentity id;unsigned i;
    if (!ctx || !s_field_request.valid || s_field_request.card_id!=ctx->card_id ||
        s_field_request.source_event!=ctx->source_event ||
        s_field_request.controller!=(unsigned)get_effect_controller(ctx) ||
        s_field_request.generation!=tf1_lua_duel_generation() ||
        tf1_capture_field_identity(player,position,&id)!=TF1_STATUS_OK) return 0;
    for(i=0;i<s_field_request.count;++i)
        if(s_field_request.candidates[i].player==player &&
           s_field_request.candidates[i].position==position &&
           s_field_request.candidates[i].serial==id.serial)
            return condition_is_targetable_monster(ctx,player,position);
    return 0;
}
int tf1_lua_native_accept_target(Tf1EffectContext *ctx,int player,int position) {
    int ok=has_native_candidate(ctx,player,position);
    if (trace_4348(ctx) && s_trace_gate++<12u) {
        TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot1 candidate p=%d pos=%d\n",player,position);
        TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot1 accepted=%d request=%u\n",ok,(unsigned)s_field_request.valid);
        if (!ok) {
            TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot1 source ctx=%u req=%u\n",
                (unsigned)ctx->source_event,(unsigned)s_field_request.source_event);
        }
    }
    return ok;
}
int tf1_lua_native_select_target(Tf1EffectContext *ctx,Tf1EffectContext *previous) {
    Tf1Target t; int result;
    int trace=trace_4348(ctx) && s_trace_slot4++<12u;
    if (trace) {
        TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot4 entry valid=%u refs=%u\n",
            (unsigned)s_field_request.valid,(unsigned)ctx->cardref_count);
        TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot4 operands=%u event=%u\n",
            (unsigned)ctx->operand_count,(unsigned)ctx->source_event);
        TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot4 saved_event=%u n=%u\n",
            (unsigned)s_field_request.source_event,(unsigned)s_field_request.count);
    }
    if (!ctx || !s_field_request.valid || ctx->cardref_count>1 ||
        ctx->operand_count!=ctx->cardref_count) {
        if (trace) TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot4 reject PRECHECK\n");
        return -1;
    }
    if (ctx->cardref_count==1) {
        int ok=get_selected_target(ctx,0,&t)==TF1_STATUS_OK &&
            has_native_candidate(ctx,t.player,t.position);
        if (trace) TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot4 existing_ref ok=%d\n",ok);
        return ok ? 1 : -1;
    }
    if (trace) TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot4 CALL native select_target\n");
    result=select_target(ctx,previous);
    if (trace) {
        TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot4 native_rc=%d refs=%u\n",result,(unsigned)ctx->cardref_count);
        TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot4 after operands=%u event=%u\n",
            (unsigned)ctx->operand_count,(unsigned)ctx->source_event);
    }
    if(result!=1) return result;
    if(ctx->cardref_count!=1 || ctx->operand_count!=1 ||
       get_selected_target(ctx,0,&t)!=TF1_STATUS_OK ||
       !has_native_candidate(ctx,t.player,t.position)) {
        if (trace) TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot4 reject POSTCHECK\n");
        return -1;
    }
    /* Keep candidate mask until the next slot2 query; the engine may perform
     * a final slot1 validation after slot4 reports completion. */
    if (trace) TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot4 FINISHED\n");
    return 1;
}
#endif
int tf1_lua_native_check_cost(Tf1EffectContext *ctx,int query_argument) {
    const Tf1LuaNativeProgram *plan=ctx ? tf1_lua_native_program_find(ctx->card_id) : NULL;
    int ok;
#if defined(TF1_LUA_NATIVE_SELECTION) && defined(TF1_LUA_RUNTIME_CTX)
    if (trace_4348(ctx) && s_trace_check<20u) {
        TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot2 query=%d event=%u\n",query_argument,(unsigned)ctx->source_event);
        TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot2 prior_valid=%u prior_event=%u\n",
            (unsigned)s_field_request.valid,(unsigned)s_field_request.source_event);
    }
    if (trace_4348(ctx)) ++s_trace_check;
    clear_field_request();
#endif
#if defined(TF1_LUA_R5_LUA_BRIDGE) && defined(TF1_LUA_NATIVE_SELECTION) && defined(TF1_LUA_RUNTIME_CTX) && defined(TF1_LUA_FIELD_QUERY)
    if (plan && ctx && plan->runtime_mode && plan->dynamic_target) {
        /* R5 mode: NEVER construct the 5G8.1 global field request in slot2.
         * Return 1 so the native activation path continues its slot1 scan.
         * Costs/conditions retain their already-proven native feasibility. */
        r5_lua_invalidate_cache();
        return (plan->dynamic_cost || plan->dynamic_condition ||
                plan->cost.kind!=TF1_SPELL_COST_NONE)
            ? tf1_lua_check_activation_core(ctx,query_argument) : 1;
    }
#endif
    ok=(plan && plan->dynamic_target && !plan->dynamic_cost && !plan->dynamic_condition &&
        plan->cost.kind==TF1_SPELL_COST_NONE) ? 1 : tf1_lua_check_activation_core(ctx,query_argument);
#if defined(TF1_LUA_NATIVE_SELECTION) && defined(TF1_LUA_RUNTIME_CTX)
    if (trace_4348(ctx) && s_trace_check<20u)
        TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot2 condition_rc=%d\n",ok);
#endif
    if(ok!=1) return ok;
#if defined(TF1_LUA_NATIVE_SELECTION) && defined(TF1_LUA_RUNTIME_CTX)
    if(plan && plan->dynamic_target) {
        Tf1LuaRuntimeSnapshot snapshot; Tf1LuaRuntimeReply reply; unsigned i;
        int runtime_rc;
        if(!native_snapshot(ctx,TF1_LUA_RUNTIME_TARGET,&snapshot)) {
            if(trace_4348(ctx) && s_trace_check<20u)
                TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot2 TARGET_SNAPSHOT_FAILED\n");
            return 0;
        }
        memset(&reply,0,sizeof(reply));
        runtime_rc=tf1_lua_runtime_request(&snapshot,&reply);
        if(trace_4348(ctx) && s_trace_check<20u) {
            TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot2 target_rc=%d kind=%u\n",runtime_rc,(unsigned)reply.select_kind);
            TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot2 target_n=%u candidate_n=%u\n",
                (unsigned)reply.select_count,(unsigned)reply.candidate_count);
        }
        if(runtime_rc!=1 || reply.select_kind!=TF1_LUA_SELECT_TARGET || reply.select_count!=1 ||
           reply.candidate_count<1 || reply.candidate_count>10 || reply.count || reply.cost_count) {
            return 0;
        }
        s_field_request.card_id=ctx->card_id;
        s_field_request.source_event=ctx->source_event;
        s_field_request.controller=snapshot.controller;
        s_field_request.generation=snapshot.generation;
        for(i=0;i<reply.candidate_count;++i) {
            Tf1FieldIdentity live;
            const uint8_t player=reply.candidates[i].player,position=reply.candidates[i].position;
            if(player>1 || position>=5 || tf1_capture_field_identity(player,position,&live)!=TF1_STATUS_OK ||
               live.serial!=reply.candidates[i].serial || !condition_is_targetable_monster(ctx,player,position))
                {
                    if(trace_4348(ctx) && s_trace_check<20u)
                        TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot2 CANDIDATE_REJECT index=%u\n",i);
                    clear_field_request();return 0;
                }
            s_field_request.candidates[i].serial=live.serial;
            s_field_request.candidates[i].player=player;
            s_field_request.candidates[i].position=position;
        }
        s_field_request.count=reply.candidate_count;
        s_field_request.valid=1;
        if(trace_4348(ctx) && s_trace_check<20u)
            TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot2 TARGET_READY count=%u\n",
                (unsigned)s_field_request.count);
    }
#endif
    return 1;
}
int tf1_lua_native_prepare_cost(Tf1EffectContext *ctx, Tf1EffectContext *previous) {
    const Tf1LuaNativeProgram *plan=ctx ? tf1_lua_native_program_find(ctx->card_id) : NULL;
    const Tf1SpellCost *cost;
    (void)previous;
#ifdef TF1_LUA_RUNTIME_CTX
    if (plan && plan->dynamic_cost) {
        Tf1SpellCost frozen;
        /* Consume BEFORE invoking native selection/payment, which may re-enter
         * the game callbacks or fail. Prevent double charging on repeated slot3. */
        Tf1PendingCost *entry=pending_find(ctx);
        if (!entry) {pending_discard_card(ctx); return 0;}
        frozen=entry->cost;
        entry->valid=0; /* consume before calling reentrant native payment */
        return tf1_spell_cost_is_feasible(ctx,&frozen) ? tf1_spell_prepare_cost(ctx,&frozen) : 0;
    }
#endif
    cost=find_native_cost(ctx);
    /* Revalidate in native code immediately before payment. */
    return cost && tf1_spell_cost_is_feasible(ctx,cost) ? tf1_spell_prepare_cost(ctx,cost) : 0;
}
#endif

#ifdef TF1_FUSION_TRIGGER_PROBE
int tf1_lua_native_check_trigger(Tf1EffectContext *ctx) {
    const Tf1LuaNativeProgram *plan=ctx ? tf1_lua_native_program_find(ctx->card_id) : NULL;
    unsigned code=ctx ? ((ctx->source_event>>6)&63u) : 0u;
    if (!plan || !plan->on_kind || plan->on_kind>TF1_LUA_ON_MAX ||
        plan->dynamic_cost || plan->dynamic_target || plan->cost.kind!=TF1_SPELL_COST_NONE)
        return 0;
    if (!tf1_lua_native_subscribes(plan,code)) return 0;
    if (!plan->dynamic_condition) return 1;
#ifdef TF1_LUA_RUNTIME_CTX
    {
        Tf1LuaRuntimeSnapshot snapshot;
        Tf1LuaRuntimeReply reply;
        if (!native_snapshot(ctx,TF1_LUA_RUNTIME_CHECK,&snapshot)) return 0;
        memset(&reply,0,sizeof(reply));
        return tf1_lua_runtime_request(&snapshot,&reply)==1 &&
            reply.condition_ok && reply.count==0u && reply.cost_count==0u;
    }
#else
    return 0;
#endif
}
#endif
int tf1_lua_native_resolve(Tf1EffectContext *ctx, Tf1EffectContext *previous) {
    const Tf1LuaNativeProgram *plan;
    unsigned i;
    (void)previous;
    if (!ctx) return 0;
    plan = tf1_lua_native_program_find(ctx->card_id);
    if (!plan) return 0;
#if defined(TF1_LUA_R5_LUA_BRIDGE) && defined(TF1_LUA_NATIVE_SELECTION) && defined(TF1_LUA_RUNTIME_CTX)
    if(plan->dynamic_target) {
        r5_lua_invalidate_cache();
        if(s_r5_lua_resolve_trace++<4u)
            TF1_SELECTION_TRACE("[TF1M] 5G9 slot0 card=%u refs=%u\n",(unsigned)ctx->card_id,(unsigned)ctx->cardref_count);
    }
#endif
#if defined(TF1_LUA_NATIVE_SELECTION) && defined(TF1_LUA_RUNTIME_CTX)
    if (trace_4348(ctx) && s_trace_resolve++<12u) {
        TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot0 RESOLVE refs=%u operands=%u\n",
            (unsigned)ctx->cardref_count,(unsigned)ctx->operand_count);
        TF1_SELECTION_TRACE("[TF1M] 5G8.2 slot0 event=%u request_valid=%u\n",
            (unsigned)ctx->source_event,(unsigned)s_field_request.valid);
    }
#endif
#ifdef TF1_LUA_RUNTIME_CTX
    if (plan->runtime_mode) {
        Tf1LuaRuntimeSnapshot snapshot;
        Tf1LuaRuntimeReply reply;
        int request_rc;
        int controller=get_effect_controller(ctx), opponent=get_effect_opponent(ctx);
#ifdef TF1_LUA_MINIMAL_TEST
        ++g_tf1_diag_5g5_enter;
        ++g_tf1_diag_5g2_resolve; /* also count dynamic resolves in old diagnostic */
#endif
        if (!native_snapshot(ctx,TF1_LUA_RUNTIME_RESOLVE,&snapshot)) {
#ifdef TF1_LUA_MINIMAL_TEST
            ++g_tf1_diag_5g5_bad_ctx;
#endif
            return 0;
        }
#ifdef TF1_LUA_FIELD_QUERY
#ifdef TF1_LUA_MINIMAL_TEST
        ++g_tf1_diag_5g6_field_ok;
#endif
#endif
        memset(&reply,0,sizeof(reply));
        request_rc=tf1_lua_runtime_request(&snapshot,&reply);
#ifdef TF1_LUA_MINIMAL_TEST
        g_tf1_diag_5g5_last_request=request_rc;
        if (request_rc==1) ++g_tf1_diag_5g5_request_ok;
        else ++g_tf1_diag_5g5_request_fail;
#endif
        if (request_rc!=1 || reply.count>TF1_LUA_NATIVE_MAX_OPERATIONS) return 0;
        for(i=0;i<reply.count;++i) {
            Tf1Status status;
            const Tf1LuaNativeOperation *op=&reply.operations[i];
            int recipient=op->player==TF1_LUA_PLAYER_SELF ? controller : opponent;
            if (op->player>TF1_LUA_PLAYER_OPPONENT) return 0;
            if (op->op==TF1_LUA_NATIVE_GAIN_LP && op->argument>=1u && op->argument<=16000u)
                status=effect_gain_lifepoints_for_player(recipient,op->argument);
            else if (op->op==TF1_LUA_NATIVE_DRAW && op->argument>=1u && op->argument<=5u)
                status=effect_draw_for_player(recipient,op->argument);
#ifdef TF1_LUA_NATIVE_SELECTION
            else if ((op->op==TF1_LUA_NATIVE_DESTROY_TARGET ||
                      op->op==TF1_LUA_NATIVE_RETURN_TO_HAND_TARGET) &&
                     op->argument<snapshot.selected_count &&
                     (snapshot.selected_valid & (1u<<op->argument))) {
                Tf1Target target;
                status=get_selected_target(ctx,op->argument,&target);
                if (status==TF1_STATUS_OK && target.player==snapshot.selected_player[op->argument] &&
                    target.position==snapshot.selected_position[op->argument] &&
                    condition_is_targetable_monster(ctx,target.player,target.position)) {
                    status=op->op==TF1_LUA_NATIVE_DESTROY_TARGET
                        ? effect_destroy(ctx,target) : effect_return_to_hand(ctx,target);
                } else status=TF1_STATUS_TARGET_UNAVAILABLE;
            }
#endif
            else return 0;
            if(status!=TF1_STATUS_OK) {
#ifdef TF1_LUA_MINIMAL_TEST
                ++g_tf1_diag_5g5_native_fail;
#endif
                break;
            }
#ifdef TF1_LUA_MINIMAL_TEST
            ++g_tf1_diag_5g5_actions;
#endif
        }
        return 0;
    }
#endif
    if (plan->count == 0 || plan->count > TF1_LUA_NATIVE_MAX_OPERATIONS) return 0;
#ifdef TF1_LUA_MINIMAL_TEST
    if (ctx->card_id == 4348u) ++g_tf1_diag_5g2_resolve;
#endif
    for (i=0; i<plan->count; ++i) {
        Tf1Status status;
        const Tf1LuaNativeOperation *op = &plan->operations[i];
        if (op->player != TF1_LUA_PLAYER_SELF && op->player != TF1_LUA_PLAYER_OPPONENT)
            return 0; /* invalid plan: fail closed */
        switch (op->op) {
            case TF1_LUA_NATIVE_GAIN_LP:
                status = op->player == TF1_LUA_PLAYER_SELF
                    ? effect_gain_lifepoints(ctx, op->argument)
                    : effect_gain_lifepoints_for_player(get_effect_opponent(ctx), op->argument);
                break;
            case TF1_LUA_NATIVE_DRAW:
                status = op->player == TF1_LUA_PLAYER_SELF
                    ? effect_draw(ctx, op->argument)
                    : effect_draw_for_player(get_effect_opponent(ctx), op->argument);
                break;
            default: return 0; /* invalid plan: fail closed */
        }
#ifdef TF1_LUA_MINIMAL_TEST
        if (ctx->card_id == 4348u) g_tf1_diag_5g2_lp_rc=(int32_t)status;
#endif
        if (status != TF1_STATUS_OK) break;
    }
    return 0; /* normal native resolution completed; no fabricated wait */
}
