/* 5G10.50: single native G1 callback pair for a NORMAL and a SPECIAL
 * event produced by two independently validated vanilla producers.
 * Explicit one-card diagnostic only; compiler option OFF by default.
 * No Lua worker, game-state change, or effect action occurs in either producer.
 */
#include <stdint.h>
#include <string.h>
#include "tf1_multi_trigger_probe.h"
#include "tf1_dynamic_cards.h"
#ifdef TF1_VANILLA_HERO_BATCH
#include "tf1_card_manifest.h"
#include "tf1_api.h"
#endif
#include "tf1_lua_native.h"
#ifdef TF1_NATIVE_NORMAL_OTHER
#include "tf1_normal_observe.h"
#include "tf1_relations.h"
#endif
#ifndef TF1_MULTI_PROBE_CARD_ID
#define TF1_MULTI_PROBE_CARD_ID 0
#endif
#ifndef TF1_HOST_TEST
#include <pspkernel.h>
#endif
#ifdef TF1_VANILLA_HERO_BATCH
static const uint16_t s_original_g1[] = {
#include "tf1_original_g1_ids.inc"
};
static int original_g1_exists(uint16_t id) {
    unsigned lo=0,hi=sizeof(s_original_g1)/sizeof(s_original_g1[0]);
    while(lo<hi){unsigned mid=lo+(hi-lo)/2;
        if(s_original_g1[mid]<id)lo=mid+1;else hi=mid;}
    return lo<sizeof(s_original_g1)/sizeof(s_original_g1[0]) && s_original_g1[lo]==id;
}
#endif
static uint16_t s_cards[TF1_DYNAMIC_MAX_CARDS];
static unsigned s_count;
static int s_ready;
static volatile uint32_t s_checks_6,s_checks_8,s_resolves_6,s_resolves_8,s_rejected;
static volatile uint32_t s_checks_2,s_resolves_2;
static volatile uint32_t s_checks_5,s_resolves_5;
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
static volatile uint32_t s_checks_18,s_checks_20,s_checks_22,s_resolves_18,s_resolves_20,s_resolves_22;
static uint32_t s_last_battle[6];
static volatile uint32_t s_seen_battle[3],s_rejected_battle[3];
static uint32_t s_last_seen_battle[3],s_last_rejected_battle[3];
#endif
/* Raw code-8 context samples support method RE; NEVER claim method from flags. */
typedef struct Tf1SummonTrace {uint16_t id,source,flags,operand0;uint32_t payload;} Tf1SummonTrace;
static Tf1SummonTrace s_summon_trace[32];
static volatile unsigned s_summon_head,s_summon_tail,s_summon_dropped;
static unsigned s_summon_reported_drop;
#ifdef TF1_NATIVE_FLIP_TRIGGER_PROBE
static volatile uint32_t s_checks_7,s_resolves_7;
static uint32_t s_last7,s_last_r7;
#endif
static uint32_t s_last6,s_last8,s_last_r6,s_last_r8,s_last_rej;
static uint32_t s_last2,s_last_r2;
static uint32_t s_last5,s_last_r5;
static unsigned s_ticks;

static int eligible_plan(const Tf1LuaNativeProgram *plan) {
    const Tf1NewCard *card;
    if (!plan || plan->group!=TF1_EFFECT_GROUP_FACEUP_MANUAL ||
        (plan->on_kind==TF1_LUA_ON_NONE ||
         plan->on_kind>TF1_LUA_ON_MAX) ||
        !plan->runtime_mode || plan->dynamic_target || plan->dynamic_cost ||
        plan->cost.kind!=TF1_SPELL_COST_NONE || plan->cost.amount!=0u)
        return 0;
    card=tf1_dynamic_find(plan->card_id);
    /* G1 ordinary Effect Monsters only. The existing Fusion route stays
     * FTP-owned: subscribing it to Normal would change vanilla semantics. */
    #ifdef TF1_VANILLA_HERO_BATCH
    /* Preserve the original G1 registry: allow vanilla Normal or Effect
     * monsters only when the original card has NO Group-1 callback.
     * Other vanilla groups and their callbacks remain unmodified. */
    if (tf1_manifest_is_vanilla_effect(plan->card_id)) {
        int kind=get_card_kind(plan->card_id);
        return !original_g1_exists(plan->card_id) && (kind==0 || kind==1);
    }
#endif
    return card && card->properties.kind==1u;
}
void tf1_mtp_prepare(void) {
    unsigned i;
    s_count=0;s_ready=0;
    s_checks_6=s_checks_8=s_resolves_6=s_resolves_8=s_rejected=0;
    s_checks_2=s_resolves_2=0;
    s_checks_5=s_resolves_5=s_last5=s_last_r5=0;
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
    s_checks_18=s_checks_20=s_checks_22=s_resolves_18=s_resolves_20=s_resolves_22=0;
    memset(s_last_battle,0,sizeof(s_last_battle));
    memset((void*)s_seen_battle,0,sizeof(s_seen_battle));
    memset((void*)s_rejected_battle,0,sizeof(s_rejected_battle));
    memset(s_last_seen_battle,0,sizeof(s_last_seen_battle));
    memset(s_last_rejected_battle,0,sizeof(s_last_rejected_battle));
#endif
    s_summon_head=s_summon_tail=s_summon_dropped=s_summon_reported_drop=0;
#ifdef TF1_NATIVE_FLIP_TRIGGER_PROBE
    s_checks_7=s_resolves_7=s_last7=s_last_r7=0;
#endif
    s_last6=s_last8=s_last_r6=s_last_r8=s_last_rej=0;
    s_last2=s_last_r2=0;
    s_ticks=0;
#ifdef TF1_NATIVE_TRIGGER_SUBSCRIPTIONS
    /* Legacy authoring on="monster_summoned" stays supported. Exact
     * EVENT.* subscriptions cover all native codes in the event mask. */
    for (i=0;i<tf1_lua_native_program_count();++i) {
        const Tf1LuaNativeProgram *plan=tf1_lua_native_program_at(i);
        unsigned j;
        if (!eligible_plan(plan)) continue;
        for(j=0;j<s_count;++j) if(s_cards[j]==plan->card_id) break;
        if(j==s_count && s_count<TF1_DYNAMIC_MAX_CARDS)
            s_cards[s_count++]=plan->card_id;
    }
#else
    (void)i;
    if (TF1_MULTI_PROBE_CARD_ID >= 6830u && TF1_MULTI_PROBE_CARD_ID <= 8191u) {
        const Tf1LuaNativeProgram *plan=tf1_lua_native_program_find((uint16_t)TF1_MULTI_PROBE_CARD_ID);
        if (eligible_plan(plan) && plan->card_id==(uint16_t)TF1_MULTI_PROBE_CARD_ID)
            s_cards[s_count++]=plan->card_id;
    }
#endif
}
void tf1_mtp_set_ready(int both_installed) { s_ready=both_installed?1:0; }
void tf1_mtp_forget(void) {s_ready=0;}
unsigned tf1_mtp_count(void) { return s_count; }
uint16_t tf1_mtp_card_at(unsigned index) {return index<s_count?s_cards[index]:0u;}
uint16_t tf1_mtp_card(void) {return tf1_mtp_card_at(0u);}
int tf1_mtp_is_eligible(uint32_t id) {
    unsigned i;
    for(i=0;i<s_count;++i) if(id==s_cards[i]) return 1;
    return 0;
}
int tf1_mtp_has_event(uint32_t id, unsigned code) {
    const Tf1LuaNativeProgram *p;
    if (!tf1_mtp_is_eligible(id)) return 0;
    p=tf1_lua_native_program_find((uint16_t)id);
    if (!p) return 0;
    return tf1_lua_native_subscribes(p,code);
}
static int valid_ctx(const Tf1EffectContext *ctx) {
    unsigned code;
    if (!s_ready || !ctx || !tf1_mtp_is_eligible(ctx->card_id)) return 0;
    if (((ctx->source_event>>12)&3u)!=1u) return 0;
#ifdef TF1_NATIVE_NORMAL_OTHER
    code=tf1_observe_event_code(ctx->source_event,ctx->event_payload);
#else
    code=tf1_lua_native_source_code(ctx->source_event);
#endif
#ifdef TF1_NATIVE_NORMAL_OTHER
    if(tf1_observe_valkyrion_self(code,ctx->event_payload)) {
        Tf1FieldIdentity owner;
        unsigned id,player,serial;
        if(!tf1_observe_unpack(tf1_observe_summon_subject(code,ctx->event_payload),&id,&player,&serial) ||
           tf1_capture_effect_source_identity(ctx,&owner)!=TF1_STATUS_OK ||
           id!=5002u || owner.card_id!=id || owner.player!=player || owner.serial!=serial) return 0;
    }
    if ((code==TF1_NATIVE_EVENT_NORMAL_SUMMON ||
         code==TF1_NATIVE_EVENT_FLIP_SUMMON || code==TF1_NATIVE_EVENT_SPECIAL_SUMMON) &&
        !tf1_summon_observe_allows(tf1_lua_native_program_find(ctx->card_id),code,
            !tf1_observe_valkyrion_self(code,ctx->event_payload) &&
            tf1_observe_unpack(tf1_observe_summon_subject(code,ctx->event_payload),NULL,NULL,NULL))) return 0;
#endif
    return tf1_mtp_has_event(ctx->card_id,code) &&
        (code==TF1_NATIVE_EVENT_STANDBY_PHASE ||
         code==TF1_NATIVE_EVENT_END_PHASE ||
         code==TF1_NATIVE_EVENT_NORMAL_SUMMON ||
         code==TF1_NATIVE_EVENT_SPECIAL_SUMMON
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
         || code==TF1_NATIVE_EVENT_ATTACK_DECLARED
         || code==TF1_NATIVE_EVENT_DAMAGE_STEP_STARTED
         || code==TF1_NATIVE_EVENT_BATTLE_DESTROYED
#ifdef TF1_NATIVE_NORMAL_OTHER
         || (code==TF1_NATIVE_EVENT_ATTACK_NEGATED && tf1_observe_unpack(ctx->event_payload,NULL,NULL,NULL))
         || (code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_RETURNED &&
             (tf1_observe_unpack(ctx->event_payload&~TF1_OBSERVE_BATTLE_RETURN_CROSS_SIDE,NULL,NULL,NULL) ||
              (ctx->event_payload&~TF1_OBSERVE_BATTLE_RETURN_CROSS_SIDE)==tf1_observe_player_only((ctx->source_event&1u)^1u)))
         || (code==TF1_NATIVE_EVENT_DESTRUCTION_REQUESTED && (ctx->event_payload&TF1_OBSERVE_DESTRUCTION) &&
             tf1_observe_unpack(tf1_observe_departure_subject(ctx->event_payload),NULL,NULL,NULL))
         || (code==TF1_NATIVE_EVENT_FIELD_DEPARTURE &&
             (tf1_observe_unpack(tf1_observe_departure_subject(ctx->event_payload),NULL,NULL,NULL) ||
              tf1_observe_departure_subject(ctx->event_payload)==tf1_observe_player_only((ctx->source_event&1u)^1u)))
         || (code==TF1_NATIVE_EVENT_POSITION_CHANGED &&
             tf1_observe_unpack(ctx->event_payload&~TF1_OBSERVE_POSITION_DEFENSE,NULL,NULL,NULL))
         || ((code==TF1_NATIVE_EVENT_DECK_MILLED || code==TF1_NATIVE_EVENT_SENT_TO_GRAVEYARD ||
              code==TF1_NATIVE_EVENT_MONSTER_TURNED_DOWN || code==TF1_NATIVE_EVENT_BATTLE_REVEAL_REQUESTED || code==TF1_NATIVE_EVENT_FORCED_ACTIVATION_REQUESTED || code==TF1_NATIVE_EVENT_CONTROL_CHANGED || code==TF1_NATIVE_EVENT_MONSTER_SET || code==TF1_NATIVE_EVENT_MONSTER_REVEALED) &&
             tf1_observe_unpack(ctx->event_payload,NULL,NULL,NULL))
         || ((code==TF1_NATIVE_EVENT_POSITION_CHANGED || code==TF1_NATIVE_EVENT_MONSTER_TURNED_DOWN || code==TF1_NATIVE_EVENT_BATTLE_REVEAL_REQUESTED || code==TF1_NATIVE_EVENT_FORCED_ACTIVATION_REQUESTED || code==TF1_NATIVE_EVENT_CONTROL_CHANGED || code==TF1_NATIVE_EVENT_MONSTER_SET || code==TF1_NATIVE_EVENT_MONSTER_REVEALED) &&
             ctx->event_payload==tf1_observe_player_only((ctx->source_event&1u)^1u))
         || ((code==TF1_NATIVE_EVENT_BATTLE_DAMAGE_PENDING || code==TF1_NATIVE_EVENT_BATTLE_DAMAGE || code==TF1_NATIVE_EVENT_EFFECT_DAMAGE ||
              code==TF1_NATIVE_EVENT_LP_GAINED) &&
             tf1_observe_is_damage(ctx->event_payload))
         || ((code==TF1_NATIVE_EVENT_BATTLE_STEP || code==TF1_NATIVE_EVENT_DAMAGE_CALCULATION) && tf1_observe_unpack(ctx->event_payload,NULL,NULL,NULL))
         || (tf1_lua_native_is_summon_attempt(code) &&
             (tf1_observe_unpack(ctx->event_payload,NULL,NULL,NULL) ||
              ctx->event_payload==tf1_observe_player_only((ctx->source_event&1u)^1u)))
         || ((tf1_lua_native_is_chain_link_event(code) || code==TF1_NATIVE_EVENT_DIAMOND_DUDE_PROXY_REQUESTED) &&
             (tf1_observe_unpack(ctx->event_payload,NULL,NULL,NULL) ||
              (!tf1_lua_native_is_spell_trap_activation(code) && ctx->event_payload==tf1_observe_player_only((ctx->event_payload>>9)&1u))))
         || code==TF1_NATIVE_EVENT_HAND_CARD_REVEAL_REQUESTED
         || code==TF1_NATIVE_EVENT_FIELD_CARD_ID_CHANGED
         || code==TF1_NATIVE_EVENT_OFF_FIELD_CARD_ID_CHANGED
         || code==TF1_NATIVE_EVENT_BATTLE_BUFFER_CARD_ID_CHANGED
         || code==TF1_NATIVE_EVENT_CARD_DESCRIPTOR_ID_CLEARED
         || code==TF1_NATIVE_EVENT_BATTLE_STATE_FLAG_CHANGED
         || code==TF1_NATIVE_EVENT_FIELD_ENVIRONMENT_CHANGED
         || code==TF1_NATIVE_EVENT_COINS_TOSSED || code==TF1_NATIVE_EVENT_DIE_ROLLED
         || code==TF1_NATIVE_EVENT_DECKS_REVERSED
         || code==TF1_NATIVE_EVENT_SOURCE_ZONE_REORDERED
         || code==TF1_NATIVE_EVENT_FIELD_MONSTERS_SHUFFLED /* Exact wire tag and slot count decoded above. */
         || (code==TF1_NATIVE_EVENT_LP_ASSIGNED && tf1_observe_read_lp_assignment(ctx->event_payload,NULL,NULL,NULL))
         || code==TF1_NATIVE_EVENT_BATTLE_DAMAGE_CANCELLED /* Exact wire tag decoded above. */
         || (code==TF1_NATIVE_EVENT_OFF_FIELD_EFFECT_REQUEST_ADMITTED &&
             tf1_observe_is_off_field_effect(ctx->event_payload))
         || (code==TF1_NATIVE_EVENT_BATTLE_CLEANUP_COMPLETED &&
             tf1_observe_is_battle_cleanup(ctx->event_payload))
         || (code==TF1_NATIVE_EVENT_FUSION_MATERIALS_RECORDED &&
             tf1_observe_is_fusion_materials(ctx->event_payload))
         || (code==TF1_NATIVE_EVENT_COPIED_SPELL_RESOLUTION_ENDED &&
             tf1_observe_is_copied_spell(ctx->event_payload))
         || (code==TF1_NATIVE_EVENT_TRIBUTE_COMMITTED &&
             (tf1_observe_is_hand_tribute(ctx->event_payload,TF1_OBSERVE_HAND_TRIBUTE_COMMIT_TAG) ||
              tf1_observe_unpack(tf1_observe_extended_subject(ctx->event_payload),NULL,NULL,NULL) ||
              tf1_observe_extended_subject(ctx->event_payload)==tf1_observe_player_only((ctx->event_payload>>9)&1u)))
         || (code==TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED &&
             (tf1_observe_is_hand_tribute(ctx->event_payload,TF1_OBSERVE_HAND_TRIBUTE_REQUEST_TAG) ||
              tf1_observe_unpack(tf1_observe_extended_subject(ctx->event_payload),NULL,NULL,NULL) ||
              tf1_observe_extended_subject(ctx->event_payload)==tf1_observe_player_only((ctx->source_event&1u)^1u)))
         || code==TF1_NATIVE_EVENT_RELATION_REMOVED
         || (code==TF1_NATIVE_EVENT_RELATION_ESTABLISHED && tf1_observe_relation_class(ctx->event_payload))
         || ((code==TF1_NATIVE_EVENT_DIRECT_ATTACK_DECLARED || code==TF1_NATIVE_EVENT_ATTACK_REDECLARED || code==TF1_NATIVE_EVENT_GRAVEYARD_DEPARTURE || code==TF1_NATIVE_EVENT_TOKEN_REMOVED || code==TF1_NATIVE_EVENT_TOKEN_PLACED || tf1_lua_native_is_atk_penalty_event(code)) &&
             tf1_observe_unpack(tf1_observe_extended_subject(ctx->event_payload),NULL,NULL,NULL))
         || ((code==TF1_NATIVE_EVENT_CONTROL_EXCHANGED || code==TF1_NATIVE_EVENT_ATTACK_TARGETED) &&
             (tf1_observe_unpack(tf1_observe_extended_subject(ctx->event_payload),NULL,NULL,NULL) ||
              tf1_observe_extended_subject(ctx->event_payload)==tf1_observe_player_only((ctx->source_event&1u)^1u)))
         || code==TF1_NATIVE_EVENT_BATTLE_PROTECTION_APPLIED
         || code==TF1_NATIVE_EVENT_MAIN_SEQUENCE_ENDED
         || code==TF1_NATIVE_EVENT_END_PHASE_ENDED
         || code==TF1_NATIVE_EVENT_DRAW_PHASE_ENDED
         || code==TF1_NATIVE_EVENT_STANDBY_PHASE_ENDED
         || code==TF1_NATIVE_EVENT_TURN_SKIP_CLEARED
         || code==TF1_NATIVE_EVENT_TURN_SKIP_APPLIED
         || code==TF1_NATIVE_EVENT_END_PHASE_SKIPPED
         || code==TF1_NATIVE_EVENT_MAIN_PHASE_1_SKIPPED
         || code==TF1_NATIVE_EVENT_STANDBY_PHASE_SKIPPED
         || code==TF1_NATIVE_EVENT_DRAW_PHASE_SKIPPED
         || code==TF1_NATIVE_EVENT_CARD_REVEAL_REQUESTED
         || code==TF1_NATIVE_EVENT_LP_DEDUCTED
         || code==TF1_NATIVE_EVENT_LP_PAID /* exact tag and amount validated by decoder */
         || code==TF1_NATIVE_EVENT_SPELL_TRAP_FACE_CHANGED
         || code==TF1_NATIVE_EVENT_COUNTERS_CLEARED_ON_SET
         || code==TF1_NATIVE_EVENT_COUNTERS_CHANGED
         || code==TF1_NATIVE_EVENT_DRAW_REDIRECTED_TO_FUSION_DECK
         || code==TF1_NATIVE_EVENT_DRAW_BATCH_COMPLETED
         || code==TF1_NATIVE_EVENT_DRAW_REQUEST_ADMITTED
         || code==TF1_NATIVE_EVENT_DRAW_SHORTFALL
         || code==TF1_NATIVE_EVENT_FIELD_DEPARTURE_COMMITTED
         || code==TF1_NATIVE_EVENT_BANISHED_DEPARTURE
         || code==TF1_NATIVE_EVENT_FUSION_DECK_DEPARTURE
         || code==TF1_NATIVE_EVENT_HAND_DEPARTURE
         || code==TF1_NATIVE_EVENT_DECK_DEPARTURE /* exact tag and player validated by decoder */
         || code==TF1_NATIVE_EVENT_DECK_GRAVEYARD_EXCHANGED /* exact tag and player validated by decoder */
         || (code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
             (ctx->event_payload&~1u)==tf1_observe_player_only((ctx->event_payload>>9)&1u))
         || ((tf1_lua_native_is_phase_transition_event(code) || code==TF1_NATIVE_EVENT_TURN_CHANGED || tf1_lua_native_is_hidden_zone_change(code) || code==TF1_NATIVE_EVENT_HAND_EFFECT_REQUEST_ADMITTED || code==TF1_NATIVE_EVENT_DECK_SHUFFLED || code==TF1_NATIVE_EVENT_MAIN_PHASE_END_FINAL || code==TF1_NATIVE_EVENT_DRAW_PHASE || code==TF1_NATIVE_EVENT_MAIN_PHASE_END_EARLY || code==TF1_NATIVE_EVENT_BATTLE_PHASE_END) &&
             ctx->event_payload==tf1_observe_player_only((ctx->event_payload>>9)&1u))
         || ((code==TF1_NATIVE_EVENT_SPELL_TRAP_SET || code==TF1_NATIVE_EVENT_DRAW ||
              code==TF1_NATIVE_EVENT_SPELL_TRAP_REQUEST_ADMITTED ||
              code==TF1_NATIVE_EVENT_ADDED_TO_HAND) &&
             tf1_observe_private_matches_owner(tf1_observe_hand_subject(code,ctx->event_payload),
                                               ctx->source_event&1u))
         || (code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_BUFFERED &&
             ((ctx->event_payload&TF1_OBSERVE_PUBLIC_BATTLE_BUFFER)
               ? tf1_observe_unpack(ctx->event_payload&~TF1_OBSERVE_PUBLIC_BATTLE_BUFFER,NULL,NULL,NULL)
               : tf1_observe_private_matches_owner(ctx->event_payload,ctx->source_event&1u)))
         || (code==TF1_NATIVE_EVENT_CARD_BANISHED &&
             tf1_observe_banish_matches_owner(ctx->event_payload,ctx->source_event&1u))
         || (code==TF1_NATIVE_EVENT_HAND_DISCARD &&
             tf1_observe_private_matches_owner(ctx->event_payload&~TF1_OBSERVE_DISCARD_BANISH,
                                               ctx->source_event&1u))
#endif
#endif
#ifdef TF1_NATIVE_FLIP_TRIGGER_PROBE
         || code==TF1_NATIVE_EVENT_FLIP_SUMMON
#endif
        );
}
int tf1_mtp_check(Tf1EffectContext *ctx,int parameter) {
    unsigned code;
    (void)parameter;
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
    /* Observe G1 admission even when the candidate is ultimately rejected.
     * Native queue presence alone does not prove that the card is admitted. */
    unsigned battle_index=3;
    if(ctx){unsigned raw=tf1_lua_native_source_code(ctx->source_event);
        if(raw==TF1_NATIVE_EVENT_ATTACK_DECLARED)battle_index=0;
        else if(raw==TF1_NATIVE_EVENT_DAMAGE_STEP_STARTED)battle_index=1;
        else if(raw==TF1_NATIVE_EVENT_BATTLE_DESTROYED)battle_index=2;
    }
    if(battle_index<3)++s_seen_battle[battle_index];
#endif
    if (!valid_ctx(ctx) || ctx->cardref_count!=0u) {
        ++s_rejected;
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
        if(battle_index<3)++s_rejected_battle[battle_index];
#endif
        return 0;
    }
#ifdef TF1_NATIVE_NORMAL_OTHER
    code=tf1_observe_event_code(ctx->source_event,ctx->event_payload);
#else
    code=tf1_lua_native_source_code(ctx->source_event);
#endif
#ifdef TF1_NATIVE_NORMAL_OTHER
    if(code==TF1_NATIVE_EVENT_NORMAL_SUMMON || code==TF1_NATIVE_EVENT_FLIP_SUMMON ||
       code==TF1_NATIVE_EVENT_SPECIAL_SUMMON) {
        const Tf1LuaNativeProgram *p=tf1_lua_native_program_find(ctx->card_id);
        unsigned id=0,player=0,serial=0;
        uint32_t payload=tf1_observe_summon_subject(code,ctx->event_payload);
        int other=!tf1_observe_valkyrion_self(code,ctx->event_payload) &&
                  tf1_observe_unpack(payload,&id,&player,&serial);
        if(code==TF1_NATIVE_EVENT_SPECIAL_SUMMON &&
           ((ctx->event_payload&TF1_OBSERVE_VALKYRION_SUMMON) ||
            tf1_observe_spell_summon_tag(code,ctx->event_payload)) && !other) {
            ++s_rejected;
            return 0;
        }
        if(!tf1_summon_observe_allows(p,code,other)) {++s_rejected;return 0;}
        if(other) {
            Tf1FieldIdentity owner;
            /* Physical source identity is verified against the native G1
             * context. A duplicate ID never counts as the same instance. */
            if(tf1_capture_effect_source_identity(ctx,&owner)!=TF1_STATUS_OK ||
               (owner.player==player && owner.serial==serial && owner.card_id==id)) {
                ++s_rejected;return 0;
            }
        }
    }
#endif
    if (code==TF1_NATIVE_EVENT_STANDBY_PHASE) ++s_checks_2;
    else if (code==TF1_NATIVE_EVENT_END_PHASE) ++s_checks_5;
    else if (code==TF1_NATIVE_EVENT_NORMAL_SUMMON) ++s_checks_6;
#ifdef TF1_NATIVE_FLIP_TRIGGER_PROBE
    else if (code==TF1_NATIVE_EVENT_FLIP_SUMMON) ++s_checks_7;
#endif
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
    else if(code==TF1_NATIVE_EVENT_ATTACK_DECLARED) ++s_checks_18;
    else if(code==TF1_NATIVE_EVENT_DAMAGE_STEP_STARTED) ++s_checks_20;
    else if(code==TF1_NATIVE_EVENT_BATTLE_DESTROYED) ++s_checks_22;
#endif
    else {++s_checks_8;
        /* Bounded, producer-neutral, read-only telemetry captured on game thread. */
        unsigned next=(s_summon_head+1u)%32u;
        if(next==s_summon_tail)++s_summon_dropped;
        else { Tf1SummonTrace *p=&s_summon_trace[s_summon_head];
            p->id=ctx->card_id;p->source=ctx->source_event;
            p->flags=ctx->runtime_flags;p->operand0=ctx->operand[0];
            p->payload=ctx->event_payload;s_summon_head=next; }
    }
#ifdef TF1_LUA_COST_V1
    return tf1_lua_native_check_trigger(ctx);
#else
    return 0; /* fail closed if condition callback is not built */
#endif
}
int tf1_mtp_resolve(Tf1EffectContext *ctx,Tf1EffectContext *previous) {
    unsigned code;
    if (!valid_ctx(ctx) || ctx->cardref_count!=0u) {++s_rejected;return 0;}
#ifdef TF1_NATIVE_NORMAL_OTHER
    code=tf1_observe_event_code(ctx->source_event,ctx->event_payload);
#else
    code=tf1_lua_native_source_code(ctx->source_event);
#endif
    if(code==TF1_NATIVE_EVENT_STANDBY_PHASE) ++s_resolves_2;
    else if(code==TF1_NATIVE_EVENT_END_PHASE) ++s_resolves_5;
    else if(code==6u) ++s_resolves_6;
#ifdef TF1_NATIVE_FLIP_TRIGGER_PROBE
    else if(code==7u) ++s_resolves_7;
#endif
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
    else if(code==TF1_NATIVE_EVENT_ATTACK_DECLARED) ++s_resolves_18;
    else if(code==TF1_NATIVE_EVENT_DAMAGE_STEP_STARTED) ++s_resolves_20;
    else if(code==TF1_NATIVE_EVENT_BATTLE_DESTROYED) ++s_resolves_22;
#endif
    else ++s_resolves_8;
    return tf1_lua_native_resolve(ctx,previous);
}
void tf1_mtp_worker_tick(void) {
    if (++s_ticks<75u) return;
#ifndef TF1_HOST_TEST
    {unsigned n=0;
     if(s_summon_dropped!=s_summon_reported_drop){
       s_summon_reported_drop=s_summon_dropped;
       sceKernelPrintf("[TF1SUM] lost=%u\n",s_summon_reported_drop);
     }
     while(s_summon_tail!=s_summon_head && n++<8u){
       const Tf1SummonTrace *p=&s_summon_trace[s_summon_tail];
       sceKernelPrintf("[TF1SUM] id=%u source=%u flags=%u payload=%u op0=%u\n",
         (unsigned)p->id,(unsigned)p->source,(unsigned)p->flags,
         (unsigned)p->payload,(unsigned)p->operand0);
       s_summon_tail=(s_summon_tail+1u)%32u;
     }
    }
#endif
    s_ticks=0;
    if(s_last5==s_checks_5 && s_last_r5==s_resolves_5 &&
       s_last2==s_checks_2 && s_last_r2==s_resolves_2 &&
       s_last6==s_checks_6 && s_last8==s_checks_8 &&
       s_last_r6==s_resolves_6 && s_last_r8==s_resolves_8 &&
#ifdef TF1_NATIVE_FLIP_TRIGGER_PROBE
       s_last7==s_checks_7 && s_last_r7==s_resolves_7 &&
#endif
       s_last_rej==s_rejected
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
       && s_last_battle[0]==s_checks_18 && s_last_battle[1]==s_checks_20 && s_last_battle[2]==s_checks_22
       && s_last_battle[3]==s_resolves_18 && s_last_battle[4]==s_resolves_20 && s_last_battle[5]==s_resolves_22
       && s_last_seen_battle[0]==s_seen_battle[0] && s_last_seen_battle[1]==s_seen_battle[1] && s_last_seen_battle[2]==s_seen_battle[2]
       && s_last_rejected_battle[0]==s_rejected_battle[0] && s_last_rejected_battle[1]==s_rejected_battle[1] && s_last_rejected_battle[2]==s_rejected_battle[2]
#endif
       ) return;
    s_last5=s_checks_5;s_last_r5=s_resolves_5;
    s_last2=s_checks_2;s_last_r2=s_resolves_2;
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
    s_last_battle[0]=s_checks_18;s_last_battle[1]=s_checks_20;s_last_battle[2]=s_checks_22;
    s_last_battle[3]=s_resolves_18;s_last_battle[4]=s_resolves_20;s_last_battle[5]=s_resolves_22;
    s_last_seen_battle[0]=s_seen_battle[0];s_last_seen_battle[1]=s_seen_battle[1];s_last_seen_battle[2]=s_seen_battle[2];
    s_last_rejected_battle[0]=s_rejected_battle[0];s_last_rejected_battle[1]=s_rejected_battle[1];s_last_rejected_battle[2]=s_rejected_battle[2];
#endif
    s_last6=s_checks_6;s_last8=s_checks_8;
    s_last_r6=s_resolves_6;s_last_r8=s_resolves_8;s_last_rej=s_rejected;
#ifdef TF1_NATIVE_FLIP_TRIGGER_PROBE
    s_last7=s_checks_7;s_last_r7=s_resolves_7;
#endif
#ifndef TF1_HOST_TEST
    sceKernelPrintf("[TF1END] check5=%u resolve5=%u\n",
                    (unsigned)s_checks_5,(unsigned)s_resolves_5);
    sceKernelPrintf("[TF1STANDBY] check2=%u resolve2=%u\n",
                    (unsigned)s_checks_2,(unsigned)s_resolves_2);
    sceKernelPrintf("[TF1MULTI] check6=%u check8=%u\n",(unsigned)s_checks_6,(unsigned)s_checks_8);
    sceKernelPrintf("[TF1MULTI] resolve6=%u resolve8=%u\n",(unsigned)s_resolves_6,(unsigned)s_resolves_8);
#ifdef TF1_NATIVE_FLIP_TRIGGER_PROBE
    sceKernelPrintf("[TF1MULTI] check7=%u resolve7=%u\n",(unsigned)s_checks_7,(unsigned)s_resolves_7);
#endif
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
    sceKernelPrintf("[TF1BATTLE] seen=%u,%u,%u rejected=%u,%u,%u\n",
        (unsigned)s_seen_battle[0],(unsigned)s_seen_battle[1],(unsigned)s_seen_battle[2],
        (unsigned)s_rejected_battle[0],(unsigned)s_rejected_battle[1],(unsigned)s_rejected_battle[2]);
    sceKernelPrintf("[TF1BATTLE] checks=%u,%u,%u resolves=%u,%u,%u\n",
        (unsigned)s_checks_18,(unsigned)s_checks_20,(unsigned)s_checks_22,
        (unsigned)s_resolves_18,(unsigned)s_resolves_20,(unsigned)s_resolves_22);
#endif
    sceKernelPrintf("[TF1MULTI] rejected=%u subscriptions=%u\n",(unsigned)s_rejected,(unsigned)s_count);
#endif
}
