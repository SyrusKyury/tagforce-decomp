/* 5G3: one native resolver for all worker-compiled existing-card Lua programs. */
#include "tf1_lua_native.h"
#ifdef TF1_NATIVE_NORMAL_OTHER
#include "tf1_normal_observe.h"
#endif
#include "tf1_api.h"
#include "tf1_engine.h"
#include "tf1_damage.h"
#include "tf1_resolution_inputs.h"
#include "tf1_position.h"
#include "tf1_counters.h"
#include "tf1_deck_tools.h"
#include "tf1_field_set.h"
#include "tf1_authoring_protocols.h"
#include "tf1_extended_tools.h"
#ifdef TF1_LUA_NATIVE_SELECTION
#include "tf1_relations.h"
#endif
#include "tf1_lua_engine.h"
#include <string.h>
#include <stdlib.h>

#if defined(TF1_NATIVE_NORMAL_OTHER) && defined(TF1_NATIVE_BATTLE_SUBSCRIPTIONS)
/* Tokens survive native promotion and deferred insertion since the payload is
 * copied by value. Entries are immutable until the duel module is forgotten.
 * Never reissue a token, even after freeing the old module's records. */
typedef struct Tf1LpAssignment {
    int32_t before;
    uint16_t after;
    uint8_t player;
} Tf1LpAssignment;

static Tf1LpAssignment *s_lp_assignments;
static uint32_t s_lp_assignment_first=1u,s_lp_assignment_count,s_lp_assignment_capacity;

uint32_t tf1_observe_save_lp_assignment(unsigned player,int before,uint16_t after) {
    uint32_t token=s_lp_assignment_first+s_lp_assignment_count;
    if(player>1u || before<0 || before==after || token>TF1_OBSERVE_LP_ASSIGNMENT_TOKEN)
        return 0;
    if(s_lp_assignment_count==s_lp_assignment_capacity) {
        uint32_t capacity=s_lp_assignment_capacity ? s_lp_assignment_capacity*2u : 16u;
        uint32_t remaining=TF1_OBSERVE_LP_ASSIGNMENT_TOKEN-s_lp_assignment_first+1u;
        if(capacity>remaining) capacity=remaining;
        Tf1LpAssignment *records=realloc(s_lp_assignments,capacity*sizeof(*records));
        if(!records) return 0;
        s_lp_assignments=records;
        s_lp_assignment_capacity=capacity;
    }
    s_lp_assignments[s_lp_assignment_count++]=(Tf1LpAssignment){before,after,(uint8_t)player};
    return TF1_OBSERVE_LP_ASSIGNED_TAG | token;
}

int tf1_observe_read_lp_assignment(uint32_t payload,uint8_t *player,int32_t *before,uint16_t *after) {
    uint32_t token=payload&TF1_OBSERVE_LP_ASSIGNMENT_TOKEN;
    if((payload&~TF1_OBSERVE_LP_ASSIGNMENT_TOKEN)!=TF1_OBSERVE_LP_ASSIGNED_TAG ||
       token<s_lp_assignment_first || token-s_lp_assignment_first>=s_lp_assignment_count) return 0;
    const Tf1LpAssignment *record=&s_lp_assignments[token-s_lp_assignment_first];
    if(player) *player=record->player;
    if(before) *before=record->before;
    if(after) *after=record->after;
    return 1;
}

void tf1_observe_clear_lp_assignments(void) {
    free(s_lp_assignments);
    s_lp_assignments=NULL;
    s_lp_assignment_first+=s_lp_assignment_count;
    s_lp_assignment_count=s_lp_assignment_capacity=0;
}
#endif
#if defined(TF1_LUA_NATIVE_SELECTION) && defined(TF1_LUA_RUNTIME_CTX)
static int off_field_selected(Tf1EffectContext *ctx,const Tf1LuaNativeProgram *plan,Tf1OffFieldCard *card) {
    unsigned zone=tf1_lua_native_offfield_zone(plan);
    int player=ctx?get_effect_controller(ctx):-1;
    if(!(zone && ctx && card && player>=0 && player<=1 &&
        ctx->cardref_count==1u && ctx->operand_count==1u &&
        get_selected_off_field_card_in_zone(ctx,0,(Tf1OffFieldZone)zone,card)==TF1_STATUS_OK &&
        card->player==(unsigned)player && card->zone==zone && card->identity<=511u))return 0;
    switch(plan->off_field_kind) {
    case 0u:return 1;
    case 1u:return condition_card_is_monster(card->card_id);
    case 2u:return condition_card_is_spell(card->card_id);
    case 3u:return condition_card_is_trap(card->card_id);
    case 4u:return condition_card_is_nonfield_spell(card->card_id);
    case 5u:return condition_card_is_field_spell(card->card_id);
    default:return 0;
    }
}
#endif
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
    unsigned code=tf1_observe_event_code(ctx->source_event,ctx->event_payload);
    if(code>=64u) snapshot->logical_event=(uint16_t)code;
    if(phase==TF1_LUA_RUNTIME_CHECK &&
       (code==TF1_NATIVE_EVENT_RELATION_ESTABLISHED || code==TF1_NATIVE_EVENT_RELATION_REMOVED)) {
        uint32_t payload=ctx->event_payload;
        unsigned target=payload>>14;
        unsigned source_side=(payload>>4)&1u, source_slot=payload&15u;
        Tf1FieldIdentity target_card;
        if(tf1_capture_field_identity((target>>4)&1u,target&15u,&target_card)!=TF1_STATUS_OK ||
           target_card.serial!=((target>>5)&511u) ||
           get_field_face_state(target_card.player,target_card.position)!=TF1_FACE_STATE_UP) return 0;
        if(code==TF1_NATIVE_EVENT_RELATION_ESTABLISHED) {
            Tf1FieldIdentity source_card;
            unsigned kind=tf1_observe_relation_class(payload);
            if(!kind ||
               tf1_capture_field_identity(source_side,source_slot,&source_card)!=TF1_STATUS_OK ||
               source_card.serial!=((payload>>5)&511u) ||
               get_field_face_state(source_side,source_slot)!=TF1_FACE_STATE_UP) return 0;
            snapshot->event_relation_class=(uint8_t)kind;
            snapshot->event_relation_source_id=source_card.card_id;
            snapshot->event_relation_source_serial=source_card.serial;
        } else snapshot->event_removed_relation_classes=(uint8_t)((payload>>5)&3u);
        snapshot->event_subject_kind=2u;
        snapshot->event_subject_player=target_card.player;
        snapshot->event_subject_card_id=target_card.card_id;
        snapshot->event_subject_serial=target_card.serial;
        snapshot->event_relation_source_player=(uint8_t)source_side;
        snapshot->event_relation_source_position=(uint8_t)source_slot;
    }
    if(phase==TF1_LUA_RUNTIME_CHECK &&
       (tf1_lua_native_is_chain_link_event(code) || code==TF1_NATIVE_EVENT_DIAMOND_DUDE_PROXY_REQUESTED)) {
        unsigned player=(ctx->event_payload>>9)&1u,id,serial;
        snapshot->event_subject_player=(uint8_t)player;
        if(tf1_observe_unpack(ctx->event_payload,&id,NULL,&serial)) {
            snapshot->event_subject_kind=2u;
            snapshot->event_subject_card_id=(uint16_t)id;
            snapshot->event_subject_serial=(uint16_t)serial;
            if(code==TF1_NATIVE_EVENT_CHAIN_LINK_ACCEPTED || tf1_lua_native_is_spell_trap_activation(code)) {
                if(condition_card_is_spell((uint16_t)id))
                    snapshot->event_chain_card_category=TF1_LUA_CHAIN_CARD_SPELL;
                else if(condition_card_is_trap((uint16_t)id))
                    snapshot->event_chain_card_category=TF1_LUA_CHAIN_CARD_TRAP;
            }
        } else if(!tf1_lua_native_is_spell_trap_activation(code) && ctx->event_payload==tf1_observe_player_only(player)) {
            snapshot->event_subject_kind=3u;
        } else return 0;
        if(tf1_lua_native_is_spell_trap_activation(code) && !snapshot->event_chain_card_category) return 0;
    }
    if(phase==TF1_LUA_RUNTIME_CHECK && code==TF1_NATIVE_EVENT_MAIN_SEQUENCE_ENDED) {
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=(uint8_t)((ctx->event_payload>>9)&1u);
        snapshot->event_main_phase=(uint8_t)(1u+(ctx->event_payload&1u));
    }
    if(phase==TF1_LUA_RUNTIME_CHECK && code==TF1_NATIVE_EVENT_DECK_GRAVEYARD_EXCHANGED) {
        snapshot->event_deck_count=(uint8_t)ctx->event_payload;
        snapshot->event_graveyard_count=(uint8_t)(ctx->event_payload>>16);
    }
    if(phase==TF1_LUA_RUNTIME_CHECK && (code==TF1_NATIVE_EVENT_DECK_GRAVEYARD_EXCHANGED || code==TF1_NATIVE_EVENT_DRAW_PHASE_SKIPPED || code==TF1_NATIVE_EVENT_STANDBY_PHASE_SKIPPED || code==TF1_NATIVE_EVENT_MAIN_PHASE_1_SKIPPED || code==TF1_NATIVE_EVENT_END_PHASE_SKIPPED || code==TF1_NATIVE_EVENT_TURN_SKIP_APPLIED || code==TF1_NATIVE_EVENT_TURN_SKIP_CLEARED || code==TF1_NATIVE_EVENT_STANDBY_PHASE_ENDED || code==TF1_NATIVE_EVENT_DRAW_PHASE_ENDED || code==TF1_NATIVE_EVENT_END_PHASE_ENDED || code==TF1_NATIVE_EVENT_BATTLE_PROTECTION_APPLIED)) {
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=(uint8_t)((ctx->event_payload>>9)&1u);
    }
    if(phase==TF1_LUA_RUNTIME_CHECK && code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED) {
        unsigned player=(ctx->event_payload>>9)&1u;
        if((ctx->event_payload&~1u)!=tf1_observe_player_only(player)) return 0;
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=(uint8_t)player;
        snapshot->event_face_up=(uint8_t)(ctx->event_payload&1u);
    }
    if(phase==TF1_LUA_RUNTIME_CHECK &&
       (code==TF1_NATIVE_EVENT_BANISHED_DEPARTURE || code==TF1_NATIVE_EVENT_FIELD_DEPARTURE_COMMITTED)) {
        uint32_t data=ctx->event_payload&TF1_OBSERVE_EVENT_DATA;
        unsigned id,player=(data>>9)&1u,serial;
        if(code==TF1_NATIVE_EVENT_FIELD_DEPARTURE_COMMITTED)
            snapshot->event_source_spell_trap_zone=(ctx->event_payload&TF1_OBSERVE_FIELD_DEPARTURE_SPELL_TRAP)!=0;
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=(uint8_t)player;
        if(tf1_observe_unpack(TF1_OBSERVE_TAG|data,&id,NULL,&serial)) {
            snapshot->event_subject_kind=2u;
            snapshot->event_subject_card_id=(uint16_t)id;
            snapshot->event_subject_serial=(uint16_t)serial;
            snapshot->event_face_up=1u;
        }
    }
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
    if(code==TF1_NATIVE_EVENT_FIELD_ENVIRONMENT_CHANGED) {
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_card_id=ctx->event_payload&TF1_CARD_ID_MASK;
    }
    if(code==TF1_NATIVE_EVENT_BATTLE_STATE_FLAG_CHANGED) {
        snapshot->event_subject_kind=3u;
        snapshot->event_zone_index=(ctx->event_payload>>1)&1u;
        snapshot->event_battle_flag_enabled=ctx->event_payload&1u;
    }
    if(code==TF1_NATIVE_EVENT_CARD_DESCRIPTOR_ID_CLEARED) {
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=ctx->event_payload&1u;
        snapshot->event_zone_index=(ctx->event_payload>>1)&31u;
    }
    if(code==TF1_NATIVE_EVENT_BATTLE_BUFFER_CARD_ID_CHANGED) {
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=ctx->event_payload&1u;
        snapshot->event_rewrite_defender_buffer=(ctx->event_payload>>1)&1u;
    }
    if(code==TF1_NATIVE_EVENT_OFF_FIELD_CARD_ID_CHANGED) {
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=ctx->event_payload&1u;
        snapshot->event_hand_source_zone=(ctx->event_payload>>1)&15u;
    }
    if(code==TF1_NATIVE_EVENT_FIELD_CARD_ID_CHANGED) {
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=ctx->event_payload&1u;
        snapshot->event_zone_index=(ctx->event_payload>>1)&15u;
    }
    if(code==TF1_NATIVE_EVENT_HAND_CARD_REVEAL_REQUESTED) {
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=ctx->event_payload&1u;
        snapshot->event_hand_source_zone=TF1_ZONE_HAND;
    }
    if(code==TF1_NATIVE_EVENT_COINS_TOSSED || code==TF1_NATIVE_EVENT_DIE_ROLLED) {
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=(ctx->event_payload>>TF1_OBSERVE_RANDOM_PLAYER_SHIFT)&1u;
        if(code==TF1_NATIVE_EVENT_COINS_TOSSED) {
            snapshot->event_coin_bits=(uint16_t)ctx->event_payload;
            snapshot->event_coin_count=(ctx->event_payload>>16)&31u;
            snapshot->event_coin_requested=(ctx->event_payload>>TF1_OBSERVE_COIN_REQUEST_SHIFT)&1u;
        } else snapshot->event_die_value=ctx->event_payload&7u;
    }
    if(code==TF1_NATIVE_EVENT_DECKS_REVERSED) {
        snapshot->event_subject_kind=3u;
        snapshot->event_reverse_deck_counts[0]=(uint8_t)ctx->event_payload;
        snapshot->event_reverse_deck_counts[1]=(uint8_t)(ctx->event_payload>>8);
        snapshot->event_deck_reverse_flag=(ctx->event_payload&TF1_OBSERVE_DECKS_REVERSED_FLAG)!=0;
    }
    if(code==TF1_NATIVE_EVENT_SOURCE_ZONE_REORDERED) {
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=(ctx->event_payload>>16)&1u;
        snapshot->event_hand_source_zone=(ctx->event_payload&TF1_OBSERVE_SOURCE_REORDER_BANISHED)
            ? TF1_ZONE_BANISHED : TF1_ZONE_GRAVEYARD;
        snapshot->event_previous_index=(uint8_t)ctx->event_payload;
        snapshot->event_zone_index=(uint8_t)(ctx->event_payload>>8);
    }
    if(code==TF1_NATIVE_EVENT_FIELD_MONSTERS_SHUFFLED) {
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=(ctx->event_payload>>TF1_OBSERVE_FIELD_SHUFFLE_PLAYER_SHIFT)&1u;
        snapshot->event_field_slot_mask=ctx->event_payload&TF1_OBSERVE_FIELD_SHUFFLE_MASK;
    }
    if(code==TF1_NATIVE_EVENT_LP_ASSIGNED) {
        if(!tf1_observe_read_lp_assignment(ctx->event_payload,&snapshot->event_subject_player,
                                           &snapshot->event_previous_lp,&snapshot->event_assigned_lp)) return 0;
        snapshot->event_subject_kind=3u;
    }
#endif
    if(code==TF1_NATIVE_EVENT_OFF_FIELD_EFFECT_REQUEST_ADMITTED) {
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=(ctx->event_payload>>9)&1u;
        snapshot->event_hand_source_player=snapshot->event_subject_player;
        snapshot->event_hand_source_zone=ctx->event_payload&15u;
    }
    if(code==TF1_NATIVE_EVENT_BATTLE_CLEANUP_COMPLETED) {
        snapshot->event_next_battle_stage=(uint8_t)(ctx->event_payload&15u);
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=(uint8_t)((ctx->event_payload>>9)&1u);
    }
    if(phase==TF1_LUA_RUNTIME_CHECK && code==TF1_NATIVE_EVENT_FUSION_MATERIALS_RECORDED) {
        snapshot->event_fusion_material_count=(uint8_t)(ctx->event_payload&255u);
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=(uint8_t)((ctx->event_payload>>16)&1u);
    }
    if(phase==TF1_LUA_RUNTIME_CHECK && code==TF1_NATIVE_EVENT_COPIED_SPELL_RESOLUTION_ENDED) {
        uint32_t payload=ctx->event_payload;
        snapshot->event_copied_spell_id=(uint16_t)((payload>>10)&8191u);
        snapshot->event_subject_kind=2u;
        snapshot->event_subject_card_id=TF1_COPY_SPELL_CARD_ID;
        snapshot->event_subject_player=(uint8_t)((payload>>9)&1u);
        snapshot->event_subject_serial=(uint16_t)(payload&511u);
    }
    if(phase==TF1_LUA_RUNTIME_CHECK &&
       (code==TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED || code==TF1_NATIVE_EVENT_TRIBUTE_COMMITTED)) {
        uint32_t payload=tf1_observe_extended_subject(ctx->event_payload);
        uint32_t tag=ctx->event_payload&~TF1_OBSERVE_EVENT_DATA;
        snapshot->event_tribute_from_hand=tag==TF1_OBSERVE_HAND_TRIBUTE_REQUEST_TAG ||
                                         tag==TF1_OBSERVE_HAND_TRIBUTE_COMMIT_TAG;
        snapshot->event_tribute_for_normal_summon=(ctx->event_payload&TF1_OBSERVE_TRIBUTE_NORMAL_ORIGIN)!=0;
        snapshot->event_tribute_for_ritual=tag==TF1_OBSERVE_RITUAL_REQUEST_TAG ||
                                          tag==TF1_OBSERVE_RITUAL_COMMIT_TAG ||
                                          (snapshot->event_tribute_from_hand &&
                                           (ctx->event_payload&TF1_OBSERVE_HAND_RITUAL_ORIGIN)!=0);
        snapshot->event_tribute_for_valkyrion=tag==TF1_OBSERVE_VALKYRION_REQUEST_TAG ||
                                             tag==TF1_OBSERVE_VALKYRION_COMMIT_TAG ||
                                             (snapshot->event_tribute_from_hand &&
                                              (ctx->event_payload&TF1_OBSERVE_HAND_VALKYRION_ORIGIN)!=0);
        unsigned id,side,serial;
        if(snapshot->event_tribute_from_hand) {
            snapshot->event_subject_kind=3u;
            snapshot->event_subject_player=(uint8_t)((payload>>9)&1u);
            snapshot->event_destination_zone=(uint8_t)((payload>>10)&15u);
        } else if(tf1_observe_unpack(payload,&id,&side,&serial)) {
            snapshot->event_subject_kind=2u;
            snapshot->event_subject_card_id=(uint16_t)id;
            snapshot->event_subject_player=(uint8_t)side;
            snapshot->event_subject_serial=(uint16_t)serial;
        } else {
            snapshot->event_subject_kind=3u;
            snapshot->event_subject_player=(uint8_t)((payload>>9)&1u);
        }
    }
    if(phase==TF1_LUA_RUNTIME_CHECK && code==TF1_NATIVE_EVENT_SPELL_TRAP_FACE_CHANGED) {
        uint32_t payload=ctx->event_payload;
        unsigned side=payload&1u, slot=(payload>>1)&15u;
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=(uint8_t)side;
        snapshot->event_field_position=(uint8_t)slot;
        snapshot->event_face_up=(uint8_t)((payload>>5)&1u);
        Tf1FieldIdentity subject;
        if(snapshot->event_face_up && get_field_face_state(side,slot)==TF1_FACE_STATE_UP &&
           tf1_capture_field_identity(side,slot,&subject)==TF1_STATUS_OK &&
           subject.serial==((payload>>6)&511u)) {
            snapshot->event_subject_kind=2u;
            snapshot->event_subject_card_id=subject.card_id;
            snapshot->event_subject_serial=subject.serial;
        }
    }
    if(phase==TF1_LUA_RUNTIME_CHECK && code==TF1_NATIVE_EVENT_COUNTERS_CLEARED_ON_SET) {
        uint32_t payload=ctx->event_payload;
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=(uint8_t)((payload>>16)&1u);
        snapshot->event_field_position=(uint8_t)((payload>>17)&7u);
        snapshot->event_counters_cleared=(uint16_t)payload;
    }
    if(phase==TF1_LUA_RUNTIME_CHECK && code==TF1_NATIVE_EVENT_COUNTERS_CHANGED) {
        uint32_t payload=ctx->event_payload;
        unsigned side=(payload>>25)&1u, serial=(payload>>16)&511u;
        uint16_t card_id=0;
        for(unsigned slot=0;slot<TF1_FIELD_MONSTER_POSITION_COUNT;++slot) {
            Tf1FieldIdentity subject;
            if(tf1_capture_field_identity(side,slot,&subject)!=TF1_STATUS_OK ||
               subject.serial!=serial) continue;
            if(card_id || get_field_face_state(side,slot)!=TF1_FACE_STATE_UP) return 0;
            card_id=subject.card_id;
        }
        if(!card_id) return 0;
        snapshot->event_subject_kind=2u;
        snapshot->event_subject_player=(uint8_t)side;
        snapshot->event_subject_card_id=card_id;
        snapshot->event_subject_serial=(uint16_t)serial;
        uint32_t tag=payload&TF1_OBSERVE_COUNTERS_CHANGED_MASK;
        if(tag==TF1_OBSERVE_COUNTERS_CHANGED_TAG) {
            snapshot->event_counter_delta=(int16_t)(uint16_t)payload;
            snapshot->event_counter_channel=(uint16_t)((payload>>26)&1u);
            snapshot->event_counter_increased=snapshot->event_counter_delta>0;
        } else {
            snapshot->event_counter_channel=(uint16_t)payload;
            snapshot->event_counter_increased=(uint8_t)((payload>>26)&1u);
            if(tag==TF1_OBSERVE_COUNTER_RECORD_ONE_TAG)
                snapshot->event_counter_delta=snapshot->event_counter_increased ? 1 : -1;
            else if(tag==TF1_OBSERVE_COUNTER_RECORD_TWO_TAG)
                snapshot->event_counter_delta=snapshot->event_counter_increased ? 2 : -2;
            else if(tag==TF1_OBSERVE_COUNTER_RECORD_EXACT_TAG) {
                int magnitude=1+((uint16_t)payload>>TF1_OBSERVE_COUNTER_RECORD_MAGNITUDE_SHIFT);
                snapshot->event_counter_channel=payload&TF1_OBSERVE_COUNTER_RECORD_CHANNEL_MASK;
                snapshot->event_counter_delta=snapshot->event_counter_increased ? magnitude : -magnitude;
            }
        }
    }
    if(phase==TF1_LUA_RUNTIME_CHECK && code==TF1_NATIVE_EVENT_DRAW_REDIRECTED_TO_FUSION_DECK) {
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=(uint8_t)((ctx->event_payload>>9)&1u);
        snapshot->event_destination_player=(uint8_t)(ctx->event_payload&1u);
    }
    if(phase==TF1_LUA_RUNTIME_CHECK && code==TF1_NATIVE_EVENT_DRAW_REQUEST_ADMITTED) {
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=(uint8_t)((ctx->event_payload>>16)&1u);
        snapshot->event_draw_count=(uint16_t)ctx->event_payload;
    }
    if(phase==TF1_LUA_RUNTIME_CHECK && code==TF1_NATIVE_EVENT_DRAW_SHORTFALL) {
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=(uint8_t)((ctx->event_payload>>16)&1u);
        snapshot->event_missing_count=(uint16_t)ctx->event_payload;
    }
    if(phase==TF1_LUA_RUNTIME_CHECK &&
       (tf1_lua_native_is_phase_transition_event(code) || code==TF1_NATIVE_EVENT_TURN_CHANGED || tf1_lua_native_is_hidden_zone_change(code) || code==TF1_NATIVE_EVENT_HAND_EFFECT_REQUEST_ADMITTED || code==TF1_NATIVE_EVENT_DECK_SHUFFLED || code==TF1_NATIVE_EVENT_MAIN_PHASE_END_FINAL || code==TF1_NATIVE_EVENT_DRAW_PHASE || code==TF1_NATIVE_EVENT_MAIN_PHASE_END_EARLY || code==TF1_NATIVE_EVENT_BATTLE_PHASE_END)) {
        unsigned player=(ctx->event_payload>>9)&1u;
        uint32_t expected=code==TF1_NATIVE_EVENT_DECK_DEPARTURE
            ? TF1_OBSERVE_DECK_DEPARTURE_TAG | (player<<9) : tf1_observe_player_only(player);
        if(code==TF1_NATIVE_EVENT_DRAW_BATCH_COMPLETED)
            expected=TF1_OBSERVE_DRAW_BATCH_COMPLETED_TAG | (player<<9);
        if(code==TF1_NATIVE_EVENT_FUSION_DECK_DEPARTURE)
            expected=TF1_OBSERVE_FUSION_DECK_DEPARTURE_TAG | (player<<9);
        if(code==TF1_NATIVE_EVENT_HAND_DEPARTURE)
            expected=TF1_OBSERVE_HAND_DEPARTURE_TAG | (player<<9);
        if(ctx->event_payload!=expected) return 0;
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=(uint8_t)player;
    }
    if(phase==TF1_LUA_RUNTIME_CHECK &&
       (code==TF1_NATIVE_EVENT_BATTLE_DAMAGE_CANCELLED || code==TF1_NATIVE_EVENT_LP_DEDUCTED || code==TF1_NATIVE_EVENT_LP_PAID || code==TF1_NATIVE_EVENT_BATTLE_DAMAGE_PENDING || code==TF1_NATIVE_EVENT_BATTLE_DAMAGE || code==TF1_NATIVE_EVENT_EFFECT_DAMAGE || code==TF1_NATIVE_EVENT_LP_GAINED)) {
        if(code!=TF1_NATIVE_EVENT_BATTLE_DAMAGE_CANCELLED && code!=TF1_NATIVE_EVENT_LP_DEDUCTED && code!=TF1_NATIVE_EVENT_LP_PAID && !tf1_observe_is_damage(ctx->event_payload)) return 0;
        snapshot->event_subject_kind=3u;
        snapshot->event_subject_player=(uint8_t)((ctx->event_payload>>16)&1u);
        snapshot->event_damage_amount=(uint16_t)ctx->event_payload;
    }
    if(phase==TF1_LUA_RUNTIME_CHECK &&
       (code==TF1_NATIVE_EVENT_NORMAL_SUMMON || code==TF1_NATIVE_EVENT_FLIP_SUMMON ||
        code==TF1_NATIVE_EVENT_SPECIAL_SUMMON || code==TF1_NATIVE_EVENT_ATTACK_DECLARED ||
        code==TF1_NATIVE_EVENT_GRAVEYARD_DEPARTURE || code==TF1_NATIVE_EVENT_TOKEN_REMOVED || code==TF1_NATIVE_EVENT_TOKEN_PLACED || tf1_lua_native_is_atk_penalty_event(code) || code==TF1_NATIVE_EVENT_ATTACK_REDECLARED || code==TF1_NATIVE_EVENT_DIRECT_ATTACK_DECLARED || code==TF1_NATIVE_EVENT_ATTACK_NEGATED || code==TF1_NATIVE_EVENT_DAMAGE_STEP_STARTED || code==TF1_NATIVE_EVENT_BATTLE_DESTROYED ||
        code==TF1_NATIVE_EVENT_DESTRUCTION_REQUESTED || code==TF1_NATIVE_EVENT_FIELD_DEPARTURE || code==TF1_NATIVE_EVENT_DECK_MILLED || code==TF1_NATIVE_EVENT_SENT_TO_GRAVEYARD || code==TF1_NATIVE_EVENT_DRAW || code==TF1_NATIVE_EVENT_POSITION_CHANGED || code==TF1_NATIVE_EVENT_MONSTER_TURNED_DOWN || code==TF1_NATIVE_EVENT_BATTLE_REVEAL_REQUESTED || code==TF1_NATIVE_EVENT_FORCED_ACTIVATION_REQUESTED || code==TF1_NATIVE_EVENT_SPELL_TRAP_REQUEST_ADMITTED || code==TF1_NATIVE_EVENT_CONTROL_CHANGED || (code==TF1_NATIVE_EVENT_CONTROL_EXCHANGED || code==TF1_NATIVE_EVENT_ATTACK_TARGETED) || code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_BUFFERED || code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_RETURNED || code==TF1_NATIVE_EVENT_MONSTER_SET || code==TF1_NATIVE_EVENT_MONSTER_REVEALED || code==TF1_NATIVE_EVENT_SPELL_TRAP_SET || code==TF1_NATIVE_EVENT_ADDED_TO_HAND || code==TF1_NATIVE_EVENT_HAND_DISCARD || code==TF1_NATIVE_EVENT_CARD_BANISHED || code==TF1_NATIVE_EVENT_BATTLE_STEP || code==TF1_NATIVE_EVENT_DAMAGE_CALCULATION || tf1_lua_native_is_summon_attempt(code))) {
        unsigned id=0,player=0,serial=0;
        uint32_t payload=(code==TF1_NATIVE_EVENT_CONTROL_EXCHANGED || code==TF1_NATIVE_EVENT_ATTACK_TARGETED || code==TF1_NATIVE_EVENT_DIRECT_ATTACK_DECLARED || code==TF1_NATIVE_EVENT_ATTACK_REDECLARED || code==TF1_NATIVE_EVENT_GRAVEYARD_DEPARTURE || code==TF1_NATIVE_EVENT_TOKEN_REMOVED || code==TF1_NATIVE_EVENT_TOKEN_PLACED || tf1_lua_native_is_atk_penalty_event(code))
            ? tf1_observe_extended_subject(ctx->event_payload) : ctx->event_payload;
        payload=tf1_observe_summon_subject(code,payload);
        if(code==TF1_NATIVE_EVENT_SPECIAL_SUMMON &&
           ((ctx->event_payload&TF1_OBSERVE_VALKYRION_SUMMON) ||
            tf1_observe_valkyrion_self(code,ctx->event_payload))) {
            if(!tf1_observe_unpack(payload,NULL,NULL,NULL)) return 0;
            snapshot->event_summon_by_valkyrion=1u;
        }
        if(tf1_observe_normal_tribute_tag(code,ctx->event_payload)) {
            if(!tf1_observe_unpack(payload,NULL,NULL,NULL)) return 0;
            snapshot->event_tribute_count=(uint8_t)(1u+((ctx->event_payload>>23)&3u));
        } else if(code==TF1_NATIVE_EVENT_NORMAL_SUMMON) {
            /* The native self request embeds its location and physical key. */
            unsigned slot=(ctx->source_event>>1)&31u;
            uint32_t normal=ctx->event_payload;
            unsigned identity=snapshot->source_serial|((unsigned)controller<<9)|(slot<<10);
            if(slot<5u && (normal&UINT32_C(0xBFFF))==(UINT32_C(0x8000)|identity))
                snapshot->event_tribute_count=(uint8_t)(1u+((normal>>18)&3u));
        }
        uint32_t summon_tag=tf1_observe_spell_summon_tag(code,ctx->event_payload);
        if(summon_tag) {
            if(!tf1_observe_unpack(payload,NULL,NULL,NULL)) return 0;
            snapshot->event_summon_by_ritual=summon_tag==TF1_OBSERVE_RITUAL_SUMMON_TAG;
            snapshot->event_summon_by_fusion=summon_tag==TF1_OBSERVE_FUSION_SUMMON_TAG;
            snapshot->event_summon_by_revival=summon_tag==TF1_OBSERVE_REVIVAL_SUMMON_TAG;
            snapshot->event_summon_from_deck=summon_tag==TF1_OBSERVE_DECK_SUMMON_TAG;
            snapshot->event_summon_from_banished=summon_tag==TF1_OBSERVE_BANISHED_RETURN_SUMMON_TAG;
        }
        if((code==TF1_NATIVE_EVENT_ATTACK_NEGATED || code==TF1_NATIVE_EVENT_GRAVEYARD_DEPARTURE || code==TF1_NATIVE_EVENT_TOKEN_REMOVED || code==TF1_NATIVE_EVENT_TOKEN_PLACED || tf1_lua_native_is_atk_penalty_event(code)) && !tf1_observe_unpack(payload,NULL,NULL,NULL)) return 0;
        if(code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_BUFFERED) {
            snapshot->event_face_up=(payload&TF1_OBSERVE_PUBLIC_BATTLE_BUFFER)!=0;
            if(snapshot->event_face_up) {
                payload&=~TF1_OBSERVE_PUBLIC_BATTLE_BUFFER;
                if(!tf1_observe_unpack(payload,NULL,NULL,NULL)) return 0;
            } else if(!tf1_observe_private_matches_owner(payload,(unsigned)controller)) return 0;
        }
        if(code==TF1_NATIVE_EVENT_CARD_BANISHED) {
            if(!tf1_observe_banish_matches_owner(payload,(unsigned)controller)) return 0;
            snapshot->event_face_up=(payload&TF1_OBSERVE_PUBLIC_BANISH)!=0;
            payload&=~TF1_OBSERVE_PUBLIC_BANISH;
        }
        if(code==TF1_NATIVE_EVENT_HAND_DISCARD) {
            snapshot->event_banishment_scheduled=(payload&TF1_OBSERVE_DISCARD_BANISH)!=0;
            payload&=~TF1_OBSERVE_DISCARD_BANISH;
        }
        uint32_t hand_tag=tf1_observe_hand_source_tag(code,payload);
        if(hand_tag) {
            snapshot->event_hand_source_player=(uint8_t)(((payload>>9)&1u)^
                ((payload&TF1_OBSERVE_HAND_CROSS_SIDE)!=0));
            if((hand_tag&TF1_OBSERVE_HAND_FROM_OFF_FIELD_MASK)==TF1_OBSERVE_HAND_FROM_OFF_FIELD_TAG)
                snapshot->event_hand_source_zone=(uint8_t)(TF1_ZONE_FUSION_DECK+((hand_tag>>23)&3u));
            else if(hand_tag==TF1_OBSERVE_HAND_FROM_BATTLE_BUFFER_TAG)
                snapshot->event_hand_from_battle_buffer=1u;
            else {
                snapshot->event_hand_from_field=1u;
                snapshot->event_source_spell_trap_zone=hand_tag==TF1_OBSERVE_HAND_FROM_SPELL_TRAP_TAG;
            }
            payload=tf1_observe_hand_subject(code,payload);
        }
        if((code==TF1_NATIVE_EVENT_DRAW || code==TF1_NATIVE_EVENT_SPELL_TRAP_REQUEST_ADMITTED ||
            code==TF1_NATIVE_EVENT_SPELL_TRAP_SET ||
            code==TF1_NATIVE_EVENT_ADDED_TO_HAND || code==TF1_NATIVE_EVENT_HAND_DISCARD) &&
           !tf1_observe_private_matches_owner(payload,(unsigned)controller))
            return 0;
        if(code==TF1_NATIVE_EVENT_POSITION_CHANGED) {
            snapshot->event_position_defense=(payload&TF1_OBSERVE_POSITION_DEFENSE)!=0;
            payload&=~TF1_OBSERVE_POSITION_DEFENSE;
        }
        if(code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_RETURNED) {
            snapshot->event_previous_player=(uint8_t)(((payload>>9)&1u)^
                                                    ((payload&TF1_OBSERVE_BATTLE_RETURN_CROSS_SIDE)!=0));
            payload&=~TF1_OBSERVE_BATTLE_RETURN_CROSS_SIDE;
        }
        int departure=code==TF1_NATIVE_EVENT_FIELD_DEPARTURE || code==TF1_NATIVE_EVENT_DESTRUCTION_REQUESTED;
        if(departure) payload=tf1_observe_departure_subject(payload);
        if(code==TF1_NATIVE_EVENT_DESTRUCTION_REQUESTED &&
           (!(ctx->event_payload&TF1_OBSERVE_DESTRUCTION) || !tf1_observe_unpack(payload,NULL,NULL,NULL)))
            return 0;
        if(code==TF1_NATIVE_EVENT_FIELD_DEPARTURE &&
           payload==tf1_observe_player_only((unsigned)controller^1u)) {
            snapshot->event_subject_kind=3u;
            snapshot->event_subject_player=(uint8_t)(controller^1);
            snapshot->event_destruction_marked=(ctx->event_payload&TF1_OBSERVE_DESTRUCTION)!=0;
            snapshot->event_destination_zone=(uint8_t)tf1_observe_departure_destination(ctx->event_payload);
        } else if(tf1_observe_unpack(payload,&id,&player,&serial)) {
            snapshot->event_subject_kind=2u;
            snapshot->event_destruction_marked=departure &&
                (ctx->event_payload&TF1_OBSERVE_DESTRUCTION)!=0;
            if(departure)
                snapshot->event_destination_zone=(uint8_t)tf1_observe_departure_destination(ctx->event_payload);
            snapshot->event_subject_card_id=(uint16_t)id;
            snapshot->event_subject_player=(uint8_t)player;
            snapshot->event_subject_serial=(uint16_t)serial;
        } else if(code==TF1_NATIVE_EVENT_DRAW ||
                  ((tf1_lua_native_is_summon_attempt(code) || code==TF1_NATIVE_EVENT_POSITION_CHANGED || code==TF1_NATIVE_EVENT_MONSTER_TURNED_DOWN || code==TF1_NATIVE_EVENT_BATTLE_REVEAL_REQUESTED || code==TF1_NATIVE_EVENT_FORCED_ACTIVATION_REQUESTED || code==TF1_NATIVE_EVENT_SPELL_TRAP_REQUEST_ADMITTED || code==TF1_NATIVE_EVENT_CONTROL_CHANGED || (code==TF1_NATIVE_EVENT_CONTROL_EXCHANGED || code==TF1_NATIVE_EVENT_ATTACK_TARGETED) || code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_BUFFERED || code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_RETURNED || code==TF1_NATIVE_EVENT_MONSTER_SET || code==TF1_NATIVE_EVENT_MONSTER_REVEALED || code==TF1_NATIVE_EVENT_SPELL_TRAP_SET || code==TF1_NATIVE_EVENT_ADDED_TO_HAND || code==TF1_NATIVE_EVENT_HAND_DISCARD || code==TF1_NATIVE_EVENT_CARD_BANISHED) &&
                   payload==tf1_observe_player_only((unsigned)controller^1u))) {
            snapshot->event_subject_kind=3u;
            snapshot->event_subject_player=(uint8_t)(controller^1);
        } else if(code!=TF1_NATIVE_EVENT_ATTACK_DECLARED) {
            snapshot->event_subject_kind=1u;
            snapshot->event_subject_card_id=ctx->card_id;
            snapshot->event_subject_player=(uint8_t)controller;
            snapshot->event_subject_serial=snapshot->source_serial;
        }
    }
#endif
    if (snapshot->player_lp<0 || snapshot->opponent_lp<0) return 0;
#ifdef TF1_LUA_NATIVE_SELECTION
    if (phase==TF1_LUA_RUNTIME_RESOLVE) {
        const Tf1LuaNativeProgram *plan=tf1_lua_native_program_find(ctx->card_id);
        unsigned i;
        if(tf1_lua_native_offfield_zone(plan)) {
            Tf1OffFieldCard card;
            if(!off_field_selected(ctx,plan,&card))return 0;
            snapshot->selected_count=1u;
            /* Not a field target: no off-field descriptor/hidden metadata
             * crosses to worker Lua and selected_valid deliberately stays0. */
        } else {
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

#if defined(TF1_LUA_NATIVE_SELECTION) && defined(TF1_LUA_RUNTIME_CTX)
int tf1_lua_native_offfield_check(Tf1EffectContext *ctx,int query) {
    const Tf1LuaNativeProgram *plan=ctx?tf1_lua_native_program_find(ctx->card_id):NULL;
    if(!tf1_lua_native_offfield_zone(plan))return 0;
#ifdef TF1_LUA_COST_V1
    if(plan->dynamic_condition && tf1_lua_check_activation_core(ctx,query)!=1)return 0;
#else
    (void)query;
    if(plan->dynamic_condition)return 0;
#endif
    /* Returning1 would request the vanilla field candidate scan. */
    return condition_has_off_field_candidates(ctx,1u)?2:0;
}
int tf1_lua_native_offfield_select(Tf1EffectContext *ctx,Tf1EffectContext *previous) {
    const Tf1LuaNativeProgram *plan=ctx?tf1_lua_native_program_find(ctx->card_id):NULL;
    Tf1OffFieldCard card;
    int result;
    if(!tf1_lua_native_offfield_zone(plan))return -1;
    /* Selection precedes slot0; discard private state left in a reused frame. */
    if(plan->native_procedure==TF1_LUA_PROCEDURE_SET_DECK_SPELL_AND_SHUFFLE ||
       plan->native_procedure==TF1_LUA_PROCEDURE_SPECIAL_SUMMON_DECK_AND_SHUFFLE ||
       plan->native_procedure==TF1_LUA_PROCEDURE_SPECIAL_SUMMON_DECK_FACEDOWN_AND_SHUFFLE)ctx->operand[4]=0;
    result=select_off_field_cards(ctx,previous);
    if(result<=0)return result;
    /* A45F8 may return1 with no candidates and no actual CardRef. */
    return off_field_selected(ctx,plan,&card)?1:-1;
}
#endif
#ifdef TF1_FUSION_TRIGGER_PROBE
int tf1_lua_native_check_trigger(Tf1EffectContext *ctx) {
    const Tf1LuaNativeProgram *plan=ctx ? tf1_lua_native_program_find(ctx->card_id) : NULL;
    unsigned code=ctx ? tf1_lua_native_source_code(ctx->source_event) : 0u;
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
#if defined(TF1_LUA_NATIVE_SELECTION) && defined(TF1_LUA_RUNTIME_CTX)
/* Plugin-owned marker in unused inline cell4, never a global pending effect. */
#define TF1_SET_SHUFFLE_PENDING 0x5354u
#define TF1_SUMMON_SHUFFLE_PENDING 0x5356u
#define TF1_SUMMON_FACEDOWN_SHUFFLE_PENDING 0x5358u
static int resolve_selected_deck_and_shuffle(Tf1EffectContext *ctx,const Tf1LuaNativeProgram *plan) {
    unsigned phase,marker,complete_marker,state;
    int wait_after_shuffle;
    Tf1OffFieldCard card;
    switch(plan->native_procedure) {
    case TF1_LUA_PROCEDURE_SET_DECK_SPELL_AND_SHUFFLE:marker=TF1_SET_SHUFFLE_PENDING;break;
    case TF1_LUA_PROCEDURE_SPECIAL_SUMMON_DECK_AND_SHUFFLE:marker=TF1_SUMMON_SHUFFLE_PENDING;break;
    case TF1_LUA_PROCEDURE_SPECIAL_SUMMON_DECK_FACEDOWN_AND_SHUFFLE:marker=TF1_SUMMON_FACEDOWN_SHUFFLE_PENDING;break;
    default:return 0;
    }
    wait_after_shuffle=plan->native_procedure!=TF1_LUA_PROCEDURE_SET_DECK_SPELL_AND_SHUFFLE;
    complete_marker=marker+0x10u; /* plugin state, not a native flag */
    state=ctx->operand[4]&0xFFFEu;
    if(tf1_lua_native_offfield_zone(plan)!=TF1_ZONE_DECK || plan->runtime_mode || plan->count ||
       plan->dynamic_condition || ctx->cardref_count!=1u || ctx->operand_count!=1u ||
       !g_tf1_duel_text_addr || g_tf1_duel_text_addr>UINT32_MAX-0x10CF8Cu) {
        if(state==marker || (wait_after_shuffle && state==complete_marker))ctx->operand[4]=0;
        return 0;
    }
    phase=*(const volatile uint32_t *)(uintptr_t)(g_tf1_duel_text_addr+0x10CF88u);
    if(wait_after_shuffle && state==complete_marker) {
        if((ctx->operand[4]&1u)!=(unsigned)get_effect_controller(ctx)){ctx->operand[4]=0;return 0;}
        if(phase==0x80u || phase==0x7Fu)return 0x7E; /* already submitted; do not replay */
        ctx->operand[4]=0;return 0; /* expected7E completion, or fail-closed unknown phase */
    }
    if(phase==0x80u) {
        Tf1Status status;
        if((ctx->operand[4]&0xFFFEu)==marker) {
            if((ctx->operand[4]&1u)==(unsigned)get_effect_controller(ctx))return 0x7F;
            ctx->operand[4]=0;return 0;
        }
        if(!off_field_selected(ctx,plan,&card))return 0;
        if(plan->native_procedure==TF1_LUA_PROCEDURE_SET_DECK_SPELL_AND_SHUFFLE)
            status=effect_set_selected_deck_spell(ctx,0);
        else if(plan->native_procedure==TF1_LUA_PROCEDURE_SPECIAL_SUMMON_DECK_AND_SHUFFLE)
            status=effect_special_summon_selected(ctx,0,TF1_ZONE_DECK,TF1_SPECIAL_SUMMON_STANDARD_EFFECT);
        else status=effect_special_summon_selected_facedown(ctx,0,TF1_ZONE_DECK);
        if(status!=TF1_STATUS_OK)return 0;
        ctx->operand[4]=(uint16_t)(marker|card.player);
        if(plan->native_procedure==TF1_LUA_PROCEDURE_SET_DECK_SPELL_AND_SHUFFLE)
            TF1_SELECTION_TRACE("[TF1M] deck-set accepted owner=%u\n",(unsigned)card.player);
        else TF1_SELECTION_TRACE("[TF1M] deck-summon procedure=%u owner=%u\n",(unsigned)plan->native_procedure,(unsigned)card.player);
        return 0x7F;
    }
    if((ctx->operand[4]&0xFFFEu)!=marker)return 0;
    if((ctx->operand[4]&1u)!=(unsigned)get_effect_controller(ctx)){ctx->operand[4]=0;return 0;}
    ctx->operand[4]=0; /* consume before enqueue, even if the shuffle fails */
    if(phase==0x7Fu) {
        unsigned player=(unsigned)get_effect_controller(ctx);
        Tf1Status status=effect_shuffle_deck_for_player((int)player);
        TF1_SELECTION_TRACE("[TF1M] deck-shuffle owner=%u status=%d\n",player,(int)status);
        if(wait_after_shuffle && status==TF1_STATUS_OK) {
            ctx->operand[4]=(uint16_t)(complete_marker|player);return 0x7E;
        }
    }
    return 0;
}
#endif
int tf1_lua_native_resolve(Tf1EffectContext *ctx, Tf1EffectContext *previous) {
    const Tf1LuaNativeProgram *plan;
    unsigned i;
    (void)previous;
    if (!ctx) return 0;
    plan = tf1_lua_native_program_find(ctx->card_id);
    if (!plan) return 0;
    if(plan->native_procedure) {
#if defined(TF1_LUA_NATIVE_SELECTION) && defined(TF1_LUA_RUNTIME_CTX)
        if(plan->native_procedure==TF1_LUA_PROCEDURE_SET_DECK_SPELL_AND_SHUFFLE ||
           plan->native_procedure==TF1_LUA_PROCEDURE_SPECIAL_SUMMON_DECK_AND_SHUFFLE ||
           plan->native_procedure==TF1_LUA_PROCEDURE_SPECIAL_SUMMON_DECK_FACEDOWN_AND_SHUFFLE)
            return resolve_selected_deck_and_shuffle(ctx,plan);
#endif
        if(plan->native_procedure!=TF1_LUA_PROCEDURE_SHUFFLE_ALL_BANISHED ||
           (plan->group!=0u && plan->group!=3u) || plan->runtime_mode || plan->count ||
           plan->on_kind || plan->off_field_zone || plan->off_field_kind || plan->dynamic_target ||
           plan->dynamic_cost || plan->dynamic_condition || plan->cost.kind!=TF1_SPELL_COST_NONE ||
           ctx->cardref_count || ctx->operand_count)return 0;
#ifdef TF1_HOST_TEST
        {extern int tf1_host_native_phased_resolve(uint32_t,Tf1EffectContext *,Tf1EffectContext *);
        return tf1_host_native_phased_resolve(TF1_DUEL_SHUFFLE_ALL_BANISHED_RESOLVE_OFFSET,ctx,previous);}
#else
        if(!g_tf1_duel_text_addr)return 0;
        return ((int (*)(Tf1EffectContext *,Tf1EffectContext *))tf1_engine_address(
            TF1_DUEL_SHUFFLE_ALL_BANISHED_RESOLVE_OFFSET))(ctx,previous);
#endif
    }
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
            if (op->op!=TF1_LUA_NATIVE_CHANGE_COUNTERS_TARGET && op->value!=0) return 0;
            if (op->op==TF1_LUA_NATIVE_GAIN_LP && op->argument>=1u && op->argument<=16000u)
                status=effect_gain_lifepoints_for_player(recipient,op->argument);
            else if (op->op==TF1_LUA_NATIVE_DRAW && op->argument>=1u && op->argument<=5u)
                status=effect_draw_for_player(recipient,op->argument);
            else if (op->op==TF1_LUA_NATIVE_DEAL_DAMAGE && op->argument>=1u)
                status=effect_deal_damage(ctx,recipient,op->argument);
            else if (op->op==TF1_LUA_NATIVE_MILL_TOP_DECK && op->argument>=1u)
                status=effect_mill_top_deck(ctx,recipient,op->argument);
            else if (op->op==TF1_LUA_NATIVE_SHUFFLE_DECK && !op->argument)
                status=effect_shuffle_deck_for_player(recipient);
            else if (op->op==TF1_LUA_NATIVE_DISCARD_RANDOM_HAND && !op->argument)
                status=effect_discard_random_hand_card(ctx,recipient);
            else if(op->op==TF1_LUA_NATIVE_RETURN_ALL_SPELLS_TRAPS && !op->argument &&
                    op->player==TF1_LUA_PLAYER_SELF)
                status=effect_return_all_spells_traps_to_hand(ctx);
            else if(op->op==TF1_LUA_NATIVE_DESTROY_ALL_SPELLS_TRAPS && !op->argument &&
                    op->player==TF1_LUA_PLAYER_SELF)
                status=effect_destroy_all_spells_traps(ctx);
            else if (op->op==TF1_LUA_NATIVE_EXCHANGE_DECKS_GRAVEYARDS &&
                     !op->argument && op->player==TF1_LUA_PLAYER_SELF)
                status=effect_exchange_decks_and_graveyards(ctx);
#ifdef TF1_LUA_NATIVE_SELECTION
            else if((op->op==TF1_LUA_NATIVE_SELECTED_TO_HAND ||
                     op->op==TF1_LUA_NATIVE_DISCARD_SELECTED_HAND ||
                     op->op==TF1_LUA_NATIVE_BANISH_SELECTED_GRAVEYARD ||
                     op->op==TF1_LUA_NATIVE_SHUFFLE_SELECTED_INTO_DECK ||
                     op->op==TF1_LUA_NATIVE_BANISH_SELECTED_HAND_FACEDOWN ||
                     op->op==TF1_LUA_NATIVE_BANISH_SELECTED_DECK_FACEDOWN ||
                     op->op==TF1_LUA_NATIVE_SET_SELECTED_DECK_SPELL ||
                     op->op==TF1_LUA_NATIVE_SET_SELECTED_SPELL_TRAP ||
                     op->op==TF1_LUA_NATIVE_REVEAL_SELECTED_OFF_FIELD ||
                     op->op==TF1_LUA_NATIVE_SPECIAL_SUMMON_SELECTED_FACEDOWN ||
                     op->op==TF1_LUA_NATIVE_SPECIAL_SUMMON_SELECTED) && !op->argument &&
                     op->player==TF1_LUA_PLAYER_SELF && snapshot.selected_count==1u &&
                     !snapshot.selected_valid) {
                Tf1OffFieldCard card;
                unsigned zone=tf1_lua_native_offfield_zone(plan);
                int valid_zone=0;
                switch(op->op) {
                case TF1_LUA_NATIVE_SELECTED_TO_HAND:
                    valid_zone=zone==TF1_ZONE_GRAVEYARD || zone==TF1_ZONE_DECK || zone==TF1_ZONE_BANISHED;break;
                case TF1_LUA_NATIVE_DISCARD_SELECTED_HAND:
                case TF1_LUA_NATIVE_BANISH_SELECTED_HAND_FACEDOWN:
                    valid_zone=zone==TF1_ZONE_HAND;break;
                case TF1_LUA_NATIVE_BANISH_SELECTED_DECK_FACEDOWN:
                case TF1_LUA_NATIVE_SET_SELECTED_DECK_SPELL:
                    valid_zone=zone==TF1_ZONE_DECK;break;
                case TF1_LUA_NATIVE_SPECIAL_SUMMON_SELECTED:
                case TF1_LUA_NATIVE_SPECIAL_SUMMON_SELECTED_FACEDOWN:
                case TF1_LUA_NATIVE_REVEAL_SELECTED_OFF_FIELD:
                    valid_zone=zone==TF1_ZONE_HAND || zone==TF1_ZONE_GRAVEYARD || zone==TF1_ZONE_DECK || zone==TF1_ZONE_BANISHED;break;
                case TF1_LUA_NATIVE_SET_SELECTED_SPELL_TRAP:
                    valid_zone=zone==TF1_ZONE_HAND || zone==TF1_ZONE_GRAVEYARD;break;
                case TF1_LUA_NATIVE_BANISH_SELECTED_GRAVEYARD:
                    valid_zone=zone==TF1_ZONE_GRAVEYARD;break;
                case TF1_LUA_NATIVE_SHUFFLE_SELECTED_INTO_DECK:
                    valid_zone=zone==TF1_ZONE_HAND || zone==TF1_ZONE_GRAVEYARD || zone==TF1_ZONE_BANISHED;break;
                }
                if(!valid_zone || !off_field_selected(ctx,plan,&card))
                    status=TF1_STATUS_TARGET_UNAVAILABLE;
                else switch(op->op) {
                case TF1_LUA_NATIVE_SELECTED_TO_HAND:
                    status=effect_move_selected_to_hand(ctx,0,(Tf1OffFieldZone)zone);break;
                case TF1_LUA_NATIVE_DISCARD_SELECTED_HAND:
                    status=effect_discard_selected_hand(ctx,0);break;
                case TF1_LUA_NATIVE_BANISH_SELECTED_HAND_FACEDOWN:
                    status=effect_banish_selected_hand_facedown(ctx,0);break;
                case TF1_LUA_NATIVE_BANISH_SELECTED_DECK_FACEDOWN:
                    status=effect_banish_selected_deck_facedown(ctx,0);break;
                case TF1_LUA_NATIVE_SET_SELECTED_DECK_SPELL:
                    status=effect_set_selected_deck_spell(ctx,0);break;
                case TF1_LUA_NATIVE_SPECIAL_SUMMON_SELECTED:
                    status=effect_special_summon_selected(ctx,0,(Tf1OffFieldZone)zone,TF1_SPECIAL_SUMMON_STANDARD_EFFECT);break;
                case TF1_LUA_NATIVE_SPECIAL_SUMMON_SELECTED_FACEDOWN:
                    status=effect_special_summon_selected_facedown(ctx,0,(Tf1OffFieldZone)zone);break;
                case TF1_LUA_NATIVE_REVEAL_SELECTED_OFF_FIELD:
                    status=effect_reveal_selected_off_field(ctx,0,(Tf1OffFieldZone)zone);break;
                case TF1_LUA_NATIVE_SET_SELECTED_SPELL_TRAP:
                    status=effect_set_selected_spell_trap(ctx,0,(Tf1OffFieldZone)zone);break;
                case TF1_LUA_NATIVE_BANISH_SELECTED_GRAVEYARD:
                    status=effect_banish_selected_graveyard(ctx,0);break;
                case TF1_LUA_NATIVE_SHUFFLE_SELECTED_INTO_DECK:
                    status=zone==TF1_ZONE_HAND?effect_shuffle_selected_hand_into_deck(ctx,0)
                        :zone==TF1_ZONE_GRAVEYARD?effect_shuffle_selected_graveyard_into_deck(ctx,0)
                        :effect_shuffle_selected_banished_into_deck(ctx,0);break;
                }
            }
            else if ((op->op==TF1_LUA_NATIVE_DESTROY_TARGET ||
                      op->op==TF1_LUA_NATIVE_RETURN_TO_HAND_TARGET ||
                      op->op==TF1_LUA_NATIVE_BANISH_TARGET ||
                      op->op==TF1_LUA_NATIVE_SEND_TO_GRAVEYARD_TARGET ||
                      op->op==TF1_LUA_NATIVE_RETURN_TO_DECK_TOP_TARGET ||
                      op->op==TF1_LUA_NATIVE_RETURN_TO_DECK_BOTTOM_TARGET ||
                      op->op==TF1_LUA_NATIVE_RELEASE_TARGET ||
                      (op->op>=TF1_LUA_NATIVE_SET_FACEDOWN_TARGET &&
                       op->op<=TF1_LUA_NATIVE_CHANGE_COUNTERS_TARGET)) &&
                     op->argument<snapshot.selected_count &&
                     (snapshot.selected_valid & (1u<<op->argument))) {
                Tf1Target target;
                status=get_selected_target(ctx,op->argument,&target);
                if (status==TF1_STATUS_OK && target.player==snapshot.selected_player[op->argument] &&
                    target.position==snapshot.selected_position[op->argument] &&
                    condition_is_targetable_monster(ctx,target.player,target.position)) {
                    if(op->op>=TF1_LUA_NATIVE_SET_FACEDOWN_TARGET) {
                        Tf1FieldIdentity identity;
                        status=tf1_capture_field_identity(target.player,target.position,&identity);
                        if(status==TF1_STATUS_OK) {
                            switch(op->op) {
                                case TF1_LUA_NATIVE_SET_FACEDOWN_TARGET: status=effect_set_monster_facedown(ctx,&identity);break;
                                case TF1_LUA_NATIVE_REVEAL_TARGET: status=effect_reveal_monster(ctx,&identity);break;
                                case TF1_LUA_NATIVE_CHANGE_TO_ATTACK_TARGET: status=effect_set_faceup_battle_position(ctx,&identity,1);break;
                                case TF1_LUA_NATIVE_CHANGE_TO_DEFENSE_TARGET: status=effect_set_faceup_battle_position(ctx,&identity,0);break;
                                case TF1_LUA_NATIVE_RELEASE_TARGET: {
                                    uint32_t applied=0;
                                    status=effect_release_monster_set(ctx,&identity,1,&applied);
                                    break;
                                }
                                default: status=effect_change_native_counters(ctx,&identity,op->value);break;
                            }
                        }
                    } else switch(op->op) {
                        case TF1_LUA_NATIVE_DESTROY_TARGET: status=effect_destroy(ctx,target);break;
                        case TF1_LUA_NATIVE_RETURN_TO_HAND_TARGET: status=effect_return_to_hand(ctx,target);break;
                        case TF1_LUA_NATIVE_BANISH_TARGET: status=effect_banish(ctx,target);break;
                        case TF1_LUA_NATIVE_SEND_TO_GRAVEYARD_TARGET: status=effect_send_to_graveyard(ctx,target);break;
                        case TF1_LUA_NATIVE_RETURN_TO_DECK_TOP_TARGET: status=effect_return_to_deck_top(ctx,target);break;
                        default: status=effect_return_to_deck_bottom(ctx,target);break;
                    }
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
