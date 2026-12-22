#ifndef TF1_NORMAL_OBSERVE_H
#define TF1_NORMAL_OBSERVE_H
#include <stdint.h>
#include "tf1_lua_native.h"
/* 5G10.65: The original queue copies arg3 to Tf1EffectContext.event_payload
 * (EU +0x49DB0). Bits 0..8 serial, 9 player, 10..22 card ID;
 * bit 23 marks a destructive departure, bits 24..31 tag. No pointer, actor slot or Lua value crosses to G1. */
#define TF1_OBSERVE_PUBLIC_BATTLE_BUFFER UINT32_C(0x00800000)
#define TF1_OBSERVE_PUBLIC_BANISH UINT32_C(0x00800000)
#define TF1_OBSERVE_DISCARD_BANISH UINT32_C(0x00800000)
#define TF1_OBSERVE_BATTLE_RETURN_CROSS_SIDE UINT32_C(0x00800000)
#define TF1_OBSERVE_POSITION_DEFENSE UINT32_C(0x00800000)
#define TF1_OBSERVE_DESTRUCTION UINT32_C(0x00800000)
#define TF1_OBSERVE_VALKYRION_SUMMON UINT32_C(0x00800000)
#define TF1_OBSERVE_VALKYRION_SELF_TAG UINT32_C(0xA9000000)
#define TF1_OBSERVE_RITUAL_SUMMON_TAG UINT32_C(0xAA000000)
#define TF1_OBSERVE_FUSION_SUMMON_TAG UINT32_C(0xAB000000)
#define TF1_OBSERVE_REVIVAL_SUMMON_TAG UINT32_C(0xAC000000)
#define TF1_OBSERVE_DECK_SUMMON_TAG UINT32_C(0xAD000000)
#define TF1_OBSERVE_BANISHED_RETURN_SUMMON_TAG UINT32_C(0xAE000000)
static inline uint32_t tf1_observe_spell_summon_tag(unsigned code,uint32_t payload) {
    uint32_t tag=payload&UINT32_C(0xFF800000);
    return code==TF1_NATIVE_EVENT_SPECIAL_SUMMON &&
           (tag==TF1_OBSERVE_RITUAL_SUMMON_TAG || tag==TF1_OBSERVE_FUSION_SUMMON_TAG ||
            tag==TF1_OBSERVE_REVIVAL_SUMMON_TAG || tag==TF1_OBSERVE_DECK_SUMMON_TAG ||
            tag==TF1_OBSERVE_BANISHED_RETURN_SUMMON_TAG) ? tag : 0u;
}
#define TF1_OBSERVE_TAG UINT32_C(0xA5000000)
static inline int tf1_observe_valkyrion_self(unsigned code,uint32_t payload) {
    return code==TF1_NATIVE_EVENT_SPECIAL_SUMMON &&
           (payload&UINT32_C(0xFF800000))==TF1_OBSERVE_VALKYRION_SELF_TAG;
}
/* Seven tag bits, two count bits, and the original 23-bit identity. */
#define TF1_OBSERVE_NORMAL_TRIBUTE_TAG UINT32_C(0xB0000000)
#define TF1_OBSERVE_NORMAL_TRIBUTE_MASK UINT32_C(0xFE000000)
static inline int tf1_observe_normal_tribute_tag(unsigned code,uint32_t payload) {
    return code==TF1_NATIVE_EVENT_NORMAL_SUMMON &&
           (payload&TF1_OBSERVE_NORMAL_TRIBUTE_MASK)==TF1_OBSERVE_NORMAL_TRIBUTE_TAG;
}
static inline uint32_t tf1_observe_summon_subject(unsigned code,uint32_t payload) {
    if(tf1_observe_valkyrion_self(code,payload) || tf1_observe_spell_summon_tag(code,payload) ||
       tf1_observe_normal_tribute_tag(code,payload))
        return TF1_OBSERVE_TAG|(payload&UINT32_C(0x007FFFFF));
    return code==TF1_NATIVE_EVENT_SPECIAL_SUMMON ? payload&~TF1_OBSERVE_VALKYRION_SUMMON : payload;
}
static inline uint32_t tf1_observe_pack(unsigned card_id,unsigned player,unsigned serial) {
    return (card_id>=1u && card_id<=8191u && player<=1u && serial<=511u)
        ? TF1_OBSERVE_TAG | ((uint32_t)card_id<<10) | ((uint32_t)player<<9) | (uint32_t)serial : 0u;
}
static inline int tf1_observe_unpack(uint32_t payload,unsigned *card_id,unsigned *player,unsigned *serial) {
    unsigned id;
    if ((payload & UINT32_C(0xFF800000)) != TF1_OBSERVE_TAG) return 0;
    id=(payload>>10)&0x1FFFu;
    if (!id) return 0;
    if(card_id)*card_id=id;
    if(player)*player=(payload>>9)&1u;
    if(serial)*serial=payload&511u;
    return 1;
}
/* Event-specific full-byte tags retain the requested destination. */
#define TF1_OBSERVE_DEPARTURE_GY_TAG UINT32_C(0xA6000000)
#define TF1_OBSERVE_DEPARTURE_BANISH_TAG UINT32_C(0xA7000000)
static inline unsigned tf1_observe_departure_destination(uint32_t payload) {
    uint32_t tag=payload&UINT32_C(0xFF000000);
    return tag==TF1_OBSERVE_DEPARTURE_GY_TAG ? 14u :
           tag==TF1_OBSERVE_DEPARTURE_BANISH_TAG ? 15u : 0u;
}
static inline uint32_t tf1_observe_departure_subject(uint32_t payload) {
    payload&=~TF1_OBSERVE_DESTRUCTION;
    if(tf1_observe_departure_destination(payload))
        payload=(payload&UINT32_C(0x00FFFFFF))|TF1_OBSERVE_TAG;
    return payload;
}
/* Private subjects use the usual side bit without a card ID or serial. */
static inline uint32_t tf1_observe_player_only(unsigned player) {
    return TF1_OBSERVE_TAG | ((uint32_t)player<<9);
}
#define TF1_OBSERVE_HAND_FROM_MONSTER_TAG UINT32_C(0xCD000000)
#define TF1_OBSERVE_HAND_FROM_SPELL_TRAP_TAG UINT32_C(0xCE000000)
#define TF1_OBSERVE_HAND_FROM_BATTLE_BUFFER_TAG UINT32_C(0xCF000000)
#define TF1_OBSERVE_HAND_FROM_OFF_FIELD_TAG UINT32_C(0xD2000000)
#define TF1_OBSERVE_HAND_FROM_OFF_FIELD_MASK UINT32_C(0xFE000000)
#define TF1_OBSERVE_FROM_GRAVEYARD_TAG (TF1_OBSERVE_HAND_FROM_OFF_FIELD_TAG | ((TF1_ZONE_GRAVEYARD-TF1_ZONE_FUSION_DECK)<<23))
#define TF1_OBSERVE_HAND_CROSS_SIDE UINT32_C(0x20000000)
static inline uint32_t tf1_observe_hand_source_tag(unsigned code,uint32_t payload) {
    uint32_t tag=payload&(UINT32_C(0xFF800000)&~TF1_OBSERVE_HAND_CROSS_SIDE);
    if(code==TF1_NATIVE_EVENT_SPELL_TRAP_SET)
        return tag==TF1_OBSERVE_FROM_GRAVEYARD_TAG ? tag : 0u;
    if(code!=TF1_NATIVE_EVENT_ADDED_TO_HAND) return 0u;
    return tag==TF1_OBSERVE_HAND_FROM_MONSTER_TAG || tag==TF1_OBSERVE_HAND_FROM_SPELL_TRAP_TAG ||
           tag==TF1_OBSERVE_HAND_FROM_BATTLE_BUFFER_TAG ||
           (tag&TF1_OBSERVE_HAND_FROM_OFF_FIELD_MASK)==TF1_OBSERVE_HAND_FROM_OFF_FIELD_TAG
           ? tag : 0u;
}
static inline uint32_t tf1_observe_hand_subject(unsigned code,uint32_t payload) {
    return tf1_observe_hand_source_tag(code,payload)
        ? TF1_OBSERVE_TAG | (payload&UINT32_C(0x007FFFFF)) : payload;
}
static inline int tf1_observe_private_matches_owner(uint32_t payload,unsigned owner) {
    unsigned player=0;
    return tf1_observe_unpack(payload,NULL,&player,NULL) ? player==owner
        : payload==tf1_observe_player_only(owner^1u);
}
static inline int tf1_observe_banish_matches_owner(uint32_t payload,unsigned owner) {
    if(payload&TF1_OBSERVE_PUBLIC_BANISH)
        return tf1_observe_unpack(payload&~TF1_OBSERVE_PUBLIC_BANISH,NULL,NULL,NULL);
    return tf1_observe_private_matches_owner(payload,owner);
}
/* Each operand carries slot (4), side (1) and physical serial (9). */
#define TF1_OBSERVE_RELATION_TAG UINT32_C(0xD0000000)
#define TF1_OBSERVE_RELATION_CLASS_11_TAG UINT32_C(0x60000000)
#define TF1_OBSERVE_RELATION_REMOVED_TAG UINT32_C(0x70000000)
static inline int tf1_observe_is_relation_tag(uint32_t payload,uint32_t tag) {
    return (payload&UINT32_C(0xF0000000))==tag &&
           (payload&15u)<11u && ((payload>>14)&15u)<11u &&
           (payload&31u)!=((payload>>14)&31u);
}
static inline unsigned tf1_observe_relation_class(uint32_t payload) {
    if(tf1_observe_is_relation_tag(payload,TF1_OBSERVE_RELATION_TAG)) return 10u;
    if(tf1_observe_is_relation_tag(payload,TF1_OBSERVE_RELATION_CLASS_11_TAG)) return 11u;
    return 0u;
}
static inline int tf1_observe_is_damage(uint32_t payload) {
    return (payload&UINT32_C(0xFFFE0000))==TF1_OBSERVE_TAG && (payload&0xFFFFu)!=0;
}
static inline unsigned tf1_normal_observe_scope(const Tf1LuaNativeProgram *plan) {
    return plan && plan->observe_normal ? plan->observe_normal : TF1_LUA_OBSERVE_SELF;
}
static inline unsigned tf1_observe_scope(const Tf1LuaNativeProgram *plan,unsigned code) {
    if (!plan) return TF1_LUA_OBSERVE_SELF;
    if (code==TF1_NATIVE_EVENT_NORMAL_SUMMON) return tf1_normal_observe_scope(plan);
    if (code==TF1_NATIVE_EVENT_FLIP_SUMMON) return plan->observe_flip ? plan->observe_flip : TF1_LUA_OBSERVE_SELF;
    if (code==TF1_NATIVE_EVENT_SPECIAL_SUMMON) return plan->observe_special ? plan->observe_special : TF1_LUA_OBSERVE_SELF;
    return TF1_LUA_OBSERVE_SELF;
}
static inline int tf1_summon_observe_allows(const Tf1LuaNativeProgram *plan,unsigned code,int is_other) {
    unsigned scope=tf1_observe_scope(plan,code);
    return plan && (scope==TF1_LUA_OBSERVE_ANY || scope==(is_other?TF1_LUA_OBSERVE_OTHER:TF1_LUA_OBSERVE_SELF));
}
/* Keep legacy C fixtures source-compatible. */
static inline int tf1_normal_observe_allows(const Tf1LuaNativeProgram *plan,int is_other) {
    return tf1_summon_observe_allows(plan,TF1_NATIVE_EVENT_NORMAL_SUMMON,is_other);
}
#define TF1_OBSERVE_HAND_TRIBUTE_REQUEST_TAG UINT32_C(0xC5000000)
#define TF1_OBSERVE_HAND_TRIBUTE_COMMIT_TAG UINT32_C(0xC6000000)
#define TF1_OBSERVE_RITUAL_REQUEST_TAG UINT32_C(0xC7000000)
#define TF1_OBSERVE_RITUAL_COMMIT_TAG UINT32_C(0xC8000000)
#define TF1_OBSERVE_VALKYRION_REQUEST_TAG UINT32_C(0xC9000000)
#define TF1_OBSERVE_VALKYRION_COMMIT_TAG UINT32_C(0xCA000000)
#define TF1_OBSERVE_HAND_VALKYRION_ORIGIN UINT32_C(0x8000)
#define TF1_OBSERVE_HAND_RITUAL_ORIGIN UINT32_C(0x4000)
#define TF1_OBSERVE_TRIBUTE_NORMAL_ORIGIN UINT32_C(0x00800000)
#define TF1_OBSERVE_TRIBUTE_COMMIT_TAG UINT32_C(0xC4000000)
#define TF1_OBSERVE_TRIBUTE_REQUEST_TAG UINT32_C(0xC3000000)
#define TF1_OBSERVE_SPELL_TRAP_FACE_TAG UINT32_C(0xC2000000)
#define TF1_OBSERVE_COUNTERS_CLEARED_ON_SET_TAG UINT32_C(0xC1000000)
#define TF1_OBSERVE_COUNTERS_CHANGED_MASK UINT32_C(0xF8000000)
#define TF1_OBSERVE_COUNTERS_CHANGED_TAG UINT32_C(0xA8000000)
#define TF1_OBSERVE_COUNTER_RECORD_ONE_TAG UINT32_C(0xB0000000)
#define TF1_OBSERVE_COUNTER_RECORD_MANY_TAG UINT32_C(0xB8000000)
#define TF1_OBSERVE_COUNTER_RECORD_TWO_TAG UINT32_C(0x90000000)
#define TF1_OBSERVE_COUNTER_RECORD_EXACT_TAG UINT32_C(0x98000000)
#define TF1_OBSERVE_COUNTER_RECORD_CHANNEL_MASK UINT32_C(0x3FF)
#define TF1_OBSERVE_COUNTER_RECORD_MAGNITUDE_SHIFT 10u
#define TF1_OBSERVE_COUNTER_RECORD_MAGNITUDE_MAX 64u
#define TF1_OBSERVE_OFF_FIELD_EFFECT_TAG UINT32_C(0xFF080000)
#define TF1_OBSERVE_DRAW_REDIRECTED_TAG UINT32_C(0xFF060000)
#define TF1_OBSERVE_DRAW_BATCH_COMPLETED_TAG UINT32_C(0xFF040000)
#define TF1_OBSERVE_DRAW_REQUEST_ADMITTED_TAG UINT32_C(0xFF020000)
#define TF1_OBSERVE_DRAW_SHORTFALL_TAG UINT32_C(0xFF000000)
#define TF1_OBSERVE_FIELD_DEPARTURE_SPELL_TRAP UINT32_C(0x00800000)
#define TF1_OBSERVE_FIELD_DEPARTURE_COMMITTED_TAG UINT32_C(0xFE000000)
#define TF1_OBSERVE_BANISHED_DEPARTURE_TAG UINT32_C(0xFD000000)
#define TF1_OBSERVE_FUSION_DECK_DEPARTURE_TAG UINT32_C(0xFC000000)
#define TF1_OBSERVE_HAND_DEPARTURE_TAG UINT32_C(0xFB000000)
#define TF1_OBSERVE_DECK_DEPARTURE_TAG UINT32_C(0xFA000000)
#define TF1_OBSERVE_GRAVEYARD_DEPARTURE_TAG UINT32_C(0xF9000000)
#define TF1_OBSERVE_TOKEN_REMOVED_TAG UINT32_C(0xF8000000)
#define TF1_OBSERVE_TOKEN_PLACED_TAG UINT32_C(0xF7000000)
#define TF1_OBSERVE_BATTLE_ATK_PENALTY_TAG UINT32_C(0xF6000000)
#define TF1_OBSERVE_EXARION_PENALTY_TAG UINT32_C(0xF5000000)
#define TF1_OBSERVE_AMAZONESS_PENALTY_TAG UINT32_C(0xF4000000)
#define TF1_OBSERVE_ROCKET_PENALTY_TAG UINT32_C(0xF3000000)
#define TF1_OBSERVE_BATTLE_PROTECTION_TAG UINT32_C(0xF2000000)
#define TF1_OBSERVE_MAIN_SEQUENCE_END_TAG UINT32_C(0xF1000000)
#define TF1_OBSERVE_END_PHASE_END_TAG UINT32_C(0xF0000000)
#define TF1_OBSERVE_DRAW_END_TAG UINT32_C(0xEF000000)
#define TF1_OBSERVE_STANDBY_END_TAG UINT32_C(0xEE000000)
#define TF1_OBSERVE_TURN_SKIP_CLEARED_TAG UINT32_C(0xED000000)
#define TF1_OBSERVE_TURN_SKIP_TAG UINT32_C(0xEC000000)
#define TF1_OBSERVE_END_SKIP_TAG UINT32_C(0xEB000000)
#define TF1_OBSERVE_MAIN1_SKIP_TAG UINT32_C(0xEA000000)
#define TF1_OBSERVE_STANDBY_SKIP_TAG UINT32_C(0xE9000000)
#define TF1_OBSERVE_DRAW_SKIP_TAG UINT32_C(0xE8000000)
#define TF1_OBSERVE_ATTACK_REDECLARED_TAG UINT32_C(0xE7000000)
#define TF1_OBSERVE_DIRECT_ATTACK_TAG UINT32_C(0xE6000000)
#define TF1_OBSERVE_ATTACK_TARGET_TAG UINT32_C(0xE5000000)
#define TF1_OBSERVE_CARD_REVEAL_TAG UINT32_C(0xE4000000)
#define TF1_OBSERVE_LP_DEDUCTED_TAG UINT32_C(0xE3000000)
#define TF1_OBSERVE_LP_PAID_TAG UINT32_C(0xE2000000)
#define TF1_OBSERVE_BATTLE_DAMAGE_CANCELLED_TAG UINT32_C(0xD1000000)
#define TF1_OBSERVE_LP_ASSIGNED_TAG UINT32_C(0xD3000000)
#define TF1_OBSERVE_LP_ASSIGNMENT_TOKEN UINT32_C(0x00FFFFFF)
#define TF1_OBSERVE_FIELD_SHUFFLE_TAG UINT32_C(0xD4000000)
#define TF1_OBSERVE_FIELD_SHUFFLE_MASK UINT32_C(0x1F)
#define TF1_OBSERVE_FIELD_SHUFFLE_PLAYER_SHIFT 5u
#define TF1_OBSERVE_SOURCE_REORDER_TAG UINT32_C(0xD5000000)
#define TF1_OBSERVE_SOURCE_REORDER_BANISHED UINT32_C(0x20000)
#define TF1_OBSERVE_DECKS_REVERSED_TAG UINT32_C(0xD6000000)
#define TF1_OBSERVE_DECKS_REVERSED_FLAG UINT32_C(0x10000)
#define TF1_OBSERVE_COINS_TOSSED_TAG UINT32_C(0xD7000000)
#define TF1_OBSERVE_DIE_ROLLED_TAG UINT32_C(0xD8000000)
#define TF1_OBSERVE_RANDOM_PLAYER_SHIFT 21u
#define TF1_OBSERVE_COIN_REQUEST_SHIFT 22u
#define TF1_OBSERVE_FIELD_ENVIRONMENT_TAG UINT32_C(0xDF000000)
#define TF1_OBSERVE_BATTLE_STATE_FLAG_TAG UINT32_C(0xDE000000)
#define TF1_OBSERVE_DESCRIPTOR_ID_CLEARED_TAG UINT32_C(0xDD000000)
#define TF1_OBSERVE_DESCRIPTOR_ATTACKER_BUFFER 16u
#define TF1_OBSERVE_DESCRIPTOR_DEFENDER_BUFFER 17u
#define TF1_OBSERVE_BATTLE_BUFFER_CARD_ID_TAG UINT32_C(0xDC000000)
#define TF1_OBSERVE_OFF_FIELD_CARD_ID_TAG UINT32_C(0xDB000000)
#define TF1_OBSERVE_FIELD_CARD_ID_TAG UINT32_C(0xDA000000)
#define TF1_OBSERVE_HAND_CARD_REVEAL_TAG UINT32_C(0xD9000000)
#define TF1_OBSERVE_LP_DATA UINT32_C(0x0001FFFF)
#define TF1_OBSERVE_DECK_GRAVEYARD_TAG UINT32_C(0xE1000000)
#define TF1_OBSERVE_EXCHANGE_TAG UINT32_C(0xE0000000)
#define TF1_OBSERVE_EVENT_DATA UINT32_C(0x007FFFFF)
#define TF1_OBSERVE_COPIED_SPELL_TAG UINT32_C(0xAF000000)
#define TF1_OBSERVE_BATTLE_CLEANUP_TAG UINT32_C(0xCC000000)
#define TF1_OBSERVE_FUSION_MATERIALS_TAG UINT32_C(0xCB000000)
/* 0x47138 clears 0x200 bytes of 4-byte selection descriptors. */
#define TF1_FUSION_MATERIAL_CAPACITY 128u
static inline int tf1_observe_is_fusion_materials(uint32_t payload) {
    unsigned count=payload&255u;
    return (payload&~UINT32_C(0x000100FF))==TF1_OBSERVE_FUSION_MATERIALS_TAG &&
           count>0u && count<=TF1_FUSION_MATERIAL_CAPACITY;
}
#define TF1_COPY_SPELL_CARD_ID 6206u
static inline int tf1_observe_is_copied_spell(uint32_t payload) {
    return (payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_COPIED_SPELL_TAG &&
           (payload>>10&8191u)!=0u && (payload>>10&8191u)!=TF1_COPY_SPELL_CARD_ID;
}
static inline int tf1_observe_is_hand_tribute(uint32_t payload,uint32_t tag) {
    unsigned destination=(payload>>10)&15u;
    const uint32_t origin=payload&(TF1_OBSERVE_HAND_RITUAL_ORIGIN|TF1_OBSERVE_HAND_VALKYRION_ORIGIN);
    return (payload&~UINT32_C(0xFE00))==tag && destination>=12u && origin!=UINT32_C(0xC000);
}
static inline int tf1_observe_is_battle_cleanup(uint32_t payload) {
    unsigned stage=payload&15u;
    return (payload&~UINT32_C(0x20F))==TF1_OBSERVE_BATTLE_CLEANUP_TAG &&
           (stage==1u || stage==2u || stage==12u);
}
static inline int tf1_observe_is_off_field_effect(uint32_t payload) {
    unsigned zone=payload&15u;
    return (payload&~UINT32_C(0x20F))==TF1_OBSERVE_OFF_FIELD_EFFECT_TAG &&
           zone>=TF1_ZONE_FUSION_DECK && zone<=TF1_ZONE_GRAVEYARD;
}
static inline int tf1_observe_field_shuffle_has_multiple(unsigned mask) {
    return (mask & (mask-1u)) != 0u;
}
static inline int tf1_observe_valid_coin_result(unsigned count,unsigned bits) {
    return count>0u && count<=16u && (bits>>count)==0u;
}
static inline unsigned tf1_observe_event_code(unsigned source, uint32_t payload) {
    unsigned code=tf1_lua_native_source_code(source);
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~TF1_OBSERVE_LP_ASSIGNMENT_TOKEN)==TF1_OBSERVE_LP_ASSIGNED_TAG &&
       (payload&TF1_OBSERVE_LP_ASSIGNMENT_TOKEN))
        return TF1_NATIVE_EVENT_LP_ASSIGNED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x3F))==TF1_OBSERVE_FIELD_SHUFFLE_TAG &&
       tf1_observe_field_shuffle_has_multiple(payload&TF1_OBSERVE_FIELD_SHUFFLE_MASK))
        return TF1_NATIVE_EVENT_FIELD_MONSTERS_SHUFFLED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x3FFFF))==TF1_OBSERVE_SOURCE_REORDER_TAG &&
       (payload&255u)<((payload>>8)&255u))
        return TF1_NATIVE_EVENT_SOURCE_ZONE_REORDERED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x1FFFF))==TF1_OBSERVE_DECKS_REVERSED_TAG)
        return TF1_NATIVE_EVENT_DECKS_REVERSED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x7FFFFF))==TF1_OBSERVE_COINS_TOSSED_TAG &&
       tf1_observe_valid_coin_result((payload>>16)&31u,payload&65535u))
        return TF1_NATIVE_EVENT_COINS_TOSSED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x200007))==TF1_OBSERVE_DIE_ROLLED_TAG &&
       (payload&7u)>0u && (payload&7u)<=6u)
        return TF1_NATIVE_EVENT_DIE_ROLLED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(1))==TF1_OBSERVE_HAND_CARD_REVEAL_TAG)
        return TF1_NATIVE_EVENT_HAND_CARD_REVEAL_REQUESTED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(31))==TF1_OBSERVE_FIELD_CARD_ID_TAG && ((payload>>1)&15u)<11u)
        return TF1_NATIVE_EVENT_FIELD_CARD_ID_CHANGED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(31))==TF1_OBSERVE_OFF_FIELD_CARD_ID_TAG && ((payload>>1)&15u)>=11u)
        return TF1_NATIVE_EVENT_OFF_FIELD_CARD_ID_CHANGED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(3))==TF1_OBSERVE_BATTLE_BUFFER_CARD_ID_TAG)
        return TF1_NATIVE_EVENT_BATTLE_BUFFER_CARD_ID_CHANGED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(63))==TF1_OBSERVE_DESCRIPTOR_ID_CLEARED_TAG &&
       ((payload>>1)&31u)<=TF1_OBSERVE_DESCRIPTOR_DEFENDER_BUFFER)
        return TF1_NATIVE_EVENT_CARD_DESCRIPTOR_ID_CLEARED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(3))==TF1_OBSERVE_BATTLE_STATE_FLAG_TAG)
        return TF1_NATIVE_EVENT_BATTLE_STATE_FLAG_CHANGED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x1FFF))==TF1_OBSERVE_FIELD_ENVIRONMENT_TAG)
        return TF1_NATIVE_EVENT_FIELD_ENVIRONMENT_CHANGED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED && tf1_observe_is_off_field_effect(payload))
        return TF1_NATIVE_EVENT_OFF_FIELD_EFFECT_REQUEST_ADMITTED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED && tf1_observe_is_battle_cleanup(payload))
        return TF1_NATIVE_EVENT_BATTLE_CLEANUP_COMPLETED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED && tf1_observe_is_fusion_materials(payload))
        return TF1_NATIVE_EVENT_FUSION_MATERIALS_RECORDED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED && tf1_observe_is_copied_spell(payload))
        return TF1_NATIVE_EVENT_COPIED_SPELL_RESOLUTION_ENDED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       tf1_observe_is_hand_tribute(payload,TF1_OBSERVE_HAND_TRIBUTE_COMMIT_TAG))
        return TF1_NATIVE_EVENT_TRIBUTE_COMMITTED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       tf1_observe_is_hand_tribute(payload,TF1_OBSERVE_HAND_TRIBUTE_REQUEST_TAG))
        return TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       ((payload&~(TF1_OBSERVE_EVENT_DATA|TF1_OBSERVE_TRIBUTE_NORMAL_ORIGIN))==TF1_OBSERVE_TRIBUTE_COMMIT_TAG ||
        (payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_RITUAL_COMMIT_TAG ||
        (payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_VALKYRION_COMMIT_TAG))
        return TF1_NATIVE_EVENT_TRIBUTE_COMMITTED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       ((payload&~(TF1_OBSERVE_EVENT_DATA|TF1_OBSERVE_TRIBUTE_NORMAL_ORIGIN))==TF1_OBSERVE_TRIBUTE_REQUEST_TAG ||
        (payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_RITUAL_REQUEST_TAG ||
        (payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_VALKYRION_REQUEST_TAG))
        return TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       !(payload&UINT32_C(0x3F80)) && (payload&UINT32_C(0x60)) &&
       tf1_observe_is_relation_tag(payload,TF1_OBSERVE_RELATION_REMOVED_TAG))
        return TF1_NATIVE_EVENT_RELATION_REMOVED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_EXCHANGE_TAG)
        return TF1_NATIVE_EVENT_CONTROL_EXCHANGED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_ATTACK_TARGET_TAG)
        return TF1_NATIVE_EVENT_ATTACK_TARGETED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_DIRECT_ATTACK_TAG)
        return TF1_NATIVE_EVENT_DIRECT_ATTACK_DECLARED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_ATTACK_REDECLARED_TAG)
        return TF1_NATIVE_EVENT_ATTACK_REDECLARED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x200))==TF1_OBSERVE_DRAW_SKIP_TAG)
        return TF1_NATIVE_EVENT_DRAW_PHASE_SKIPPED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x200))==TF1_OBSERVE_STANDBY_SKIP_TAG)
        return TF1_NATIVE_EVENT_STANDBY_PHASE_SKIPPED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x200))==TF1_OBSERVE_MAIN1_SKIP_TAG)
        return TF1_NATIVE_EVENT_MAIN_PHASE_1_SKIPPED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x200))==TF1_OBSERVE_END_SKIP_TAG)
        return TF1_NATIVE_EVENT_END_PHASE_SKIPPED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x200))==TF1_OBSERVE_TURN_SKIP_TAG)
        return TF1_NATIVE_EVENT_TURN_SKIP_APPLIED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x200))==TF1_OBSERVE_TURN_SKIP_CLEARED_TAG)
        return TF1_NATIVE_EVENT_TURN_SKIP_CLEARED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x200))==TF1_OBSERVE_STANDBY_END_TAG)
        return TF1_NATIVE_EVENT_STANDBY_PHASE_ENDED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x200))==TF1_OBSERVE_DRAW_END_TAG)
        return TF1_NATIVE_EVENT_DRAW_PHASE_ENDED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x200))==TF1_OBSERVE_END_PHASE_END_TAG)
        return TF1_NATIVE_EVENT_END_PHASE_ENDED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x201))==TF1_OBSERVE_MAIN_SEQUENCE_END_TAG)
        return TF1_NATIVE_EVENT_MAIN_SEQUENCE_ENDED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_ROCKET_PENALTY_TAG)
        return TF1_NATIVE_EVENT_ROCKET_WARRIOR_PENALTY_APPLIED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_AMAZONESS_PENALTY_TAG)
        return TF1_NATIVE_EVENT_AMAZONESS_BLOWPIPER_PENALTY_APPLIED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_EXARION_PENALTY_TAG)
        return TF1_NATIVE_EVENT_EXARION_UNIVERSE_PENALTY_APPLIED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_BATTLE_ATK_PENALTY_TAG)
        return TF1_NATIVE_EVENT_BATTLE_ATK_PENALTY_APPLIED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_TOKEN_PLACED_TAG)
        return TF1_NATIVE_EVENT_TOKEN_PLACED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_TOKEN_REMOVED_TAG)
        return TF1_NATIVE_EVENT_TOKEN_REMOVED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&TF1_OBSERVE_COUNTERS_CHANGED_MASK)==TF1_OBSERVE_COUNTERS_CHANGED_TAG &&
       (payload&UINT32_C(0xFFFF)))
        return TF1_NATIVE_EVENT_COUNTERS_CHANGED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x000FFFFF))==TF1_OBSERVE_COUNTERS_CLEARED_ON_SET_TAG &&
       ((payload>>17)&7u)<5u && (payload&UINT32_C(0xFFFF)))
        return TF1_NATIVE_EVENT_COUNTERS_CLEARED_ON_SET;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x7FFF))==TF1_OBSERVE_SPELL_TRAP_FACE_TAG &&
       ((payload>>1)&15u)>=5u && ((payload>>1)&15u)<11u &&
       ((payload&32u) || !(payload>>6 & 511u)))
        return TF1_NATIVE_EVENT_SPELL_TRAP_FACE_CHANGED;
    uint32_t counter_tag=payload&TF1_OBSERVE_COUNTERS_CHANGED_MASK;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       counter_tag==TF1_OBSERVE_COUNTER_RECORD_EXACT_TAG &&
       (payload&TF1_OBSERVE_COUNTER_RECORD_CHANNEL_MASK)>1u &&
       (payload&UINT32_C(0xFC00)))
        return TF1_NATIVE_EVENT_COUNTERS_CHANGED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (counter_tag==TF1_OBSERVE_COUNTER_RECORD_ONE_TAG ||
        counter_tag==TF1_OBSERVE_COUNTER_RECORD_TWO_TAG ||
        counter_tag==TF1_OBSERVE_COUNTER_RECORD_MANY_TAG) &&
       (payload&UINT32_C(0xFFFF))>1u)
        return TF1_NATIVE_EVENT_COUNTERS_CHANGED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x201))==TF1_OBSERVE_DRAW_REDIRECTED_TAG)
        return TF1_NATIVE_EVENT_DRAW_REDIRECTED_TO_FUSION_DECK;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x200))==TF1_OBSERVE_DRAW_BATCH_COMPLETED_TAG)
        return TF1_NATIVE_EVENT_DRAW_BATCH_COMPLETED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x0001FFFF))==TF1_OBSERVE_DRAW_REQUEST_ADMITTED_TAG &&
       (payload&UINT32_C(0xFFFF))!=0u)
        return TF1_NATIVE_EVENT_DRAW_REQUEST_ADMITTED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x0001FFFF))==TF1_OBSERVE_DRAW_SHORTFALL_TAG &&
       (payload&UINT32_C(0xFFFF))!=0u)
        return TF1_NATIVE_EVENT_DRAW_SHORTFALL;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~(TF1_OBSERVE_EVENT_DATA|TF1_OBSERVE_FIELD_DEPARTURE_SPELL_TRAP))==TF1_OBSERVE_FIELD_DEPARTURE_COMMITTED_TAG &&
       ((payload&TF1_OBSERVE_EVENT_DATA&~UINT32_C(0x200))==0u ||
        tf1_observe_unpack(TF1_OBSERVE_TAG | (payload&TF1_OBSERVE_EVENT_DATA),NULL,NULL,NULL)))
        return TF1_NATIVE_EVENT_FIELD_DEPARTURE_COMMITTED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_BANISHED_DEPARTURE_TAG &&
       ((payload&TF1_OBSERVE_EVENT_DATA&~UINT32_C(0x200))==0u ||
        tf1_observe_unpack(TF1_OBSERVE_TAG | (payload&TF1_OBSERVE_EVENT_DATA),NULL,NULL,NULL)))
        return TF1_NATIVE_EVENT_BANISHED_DEPARTURE;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x200))==TF1_OBSERVE_FUSION_DECK_DEPARTURE_TAG)
        return TF1_NATIVE_EVENT_FUSION_DECK_DEPARTURE;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x200))==TF1_OBSERVE_HAND_DEPARTURE_TAG)
        return TF1_NATIVE_EVENT_HAND_DEPARTURE;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x200))==TF1_OBSERVE_DECK_DEPARTURE_TAG)
        return TF1_NATIVE_EVENT_DECK_DEPARTURE;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_GRAVEYARD_DEPARTURE_TAG)
        return TF1_NATIVE_EVENT_GRAVEYARD_DEPARTURE;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x200))==TF1_OBSERVE_BATTLE_PROTECTION_TAG)
        return TF1_NATIVE_EVENT_BATTLE_PROTECTION_APPLIED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED &&
       (payload&~UINT32_C(0x00FF02FF))==TF1_OBSERVE_DECK_GRAVEYARD_TAG)
        return TF1_NATIVE_EVENT_DECK_GRAVEYARD_EXCHANGED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED && payload==TF1_OBSERVE_CARD_REVEAL_TAG)
        return TF1_NATIVE_EVENT_CARD_REVEAL_REQUESTED;
    if(code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED && (payload&0xFFFFu)) {
        uint32_t tag=payload&~TF1_OBSERVE_LP_DATA;
        if(tag==TF1_OBSERVE_LP_PAID_TAG) return TF1_NATIVE_EVENT_LP_PAID;
        if(tag==TF1_OBSERVE_BATTLE_DAMAGE_CANCELLED_TAG) return TF1_NATIVE_EVENT_BATTLE_DAMAGE_CANCELLED;
        if(tag==TF1_OBSERVE_LP_DEDUCTED_TAG) return TF1_NATIVE_EVENT_LP_DEDUCTED;
    }
    return code;
}
static inline uint32_t tf1_observe_extended_subject(uint32_t payload) {
    return TF1_OBSERVE_TAG | (payload&TF1_OBSERVE_EVENT_DATA);
}
/* Original Normal+other +0xB97F4 dispatch uses Group1, code6 and observer location. */
#define TF1_OBSERVE_REQUEST_BASE UINT32_C(0x0C200000)
/* 49E40 and 49BB0 rederive keys 0/1 by card ID. Their context
 * builders retain only nine bits, so bit 9 preserves an explicit key. */
static inline uint32_t tf1_observe_queue_serial(unsigned serial) {
    return serial < 2u ? serial | 0x200u : serial;
}
static inline uint32_t tf1_observe_request_event(unsigned code,unsigned id,unsigned player,unsigned pos) {
    return (((code>=TF1_NATIVE_EVENT_NORMAL_SUMMON && code<=TF1_NATIVE_EVENT_SPECIAL_SUMMON) ||
             code==TF1_NATIVE_EVENT_ATTACK_DECLARED || code==TF1_NATIVE_EVENT_ATTACK_NEGATED || code==TF1_NATIVE_EVENT_DAMAGE_STEP_STARTED ||
             code==TF1_NATIVE_EVENT_BATTLE_DESTROYED || code==TF1_NATIVE_EVENT_DESTRUCTION_REQUESTED || code==TF1_NATIVE_EVENT_FIELD_DEPARTURE ||
             code==TF1_NATIVE_EVENT_DECK_MILLED || code==TF1_NATIVE_EVENT_SENT_TO_GRAVEYARD || code==TF1_NATIVE_EVENT_DRAW ||
             code==TF1_NATIVE_EVENT_POSITION_CHANGED || code==TF1_NATIVE_EVENT_MONSTER_TURNED_DOWN || code==TF1_NATIVE_EVENT_BATTLE_REVEAL_REQUESTED || code==TF1_NATIVE_EVENT_FORCED_ACTIVATION_REQUESTED || code==TF1_NATIVE_EVENT_SPELL_TRAP_REQUEST_ADMITTED || code==TF1_NATIVE_EVENT_CONTROL_CHANGED || code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_BUFFERED || code==TF1_NATIVE_EVENT_BATTLE_PARTICIPANT_RETURNED || code==TF1_NATIVE_EVENT_MONSTER_SET || code==TF1_NATIVE_EVENT_MONSTER_REVEALED || code==TF1_NATIVE_EVENT_BATTLE_DAMAGE ||
             code==TF1_NATIVE_EVENT_EFFECT_DAMAGE || code==TF1_NATIVE_EVENT_LP_GAINED || code==TF1_NATIVE_EVENT_MAIN_PHASE_END_FINAL || code==TF1_NATIVE_EVENT_DRAW_PHASE || code==TF1_NATIVE_EVENT_MAIN_PHASE_END_EARLY || code==TF1_NATIVE_EVENT_BATTLE_PHASE_END || code==TF1_NATIVE_EVENT_SPELL_TRAP_SET || code==TF1_NATIVE_EVENT_ADDED_TO_HAND || code==TF1_NATIVE_EVENT_HAND_DISCARD || code==TF1_NATIVE_EVENT_CARD_BANISHED || code==TF1_NATIVE_EVENT_OFF_FIELD_EFFECT_REQUEST_ADMITTED || code==TF1_NATIVE_EVENT_BATTLE_CLEANUP_COMPLETED || code==TF1_NATIVE_EVENT_FUSION_MATERIALS_RECORDED || code==TF1_NATIVE_EVENT_COPIED_SPELL_RESOLUTION_ENDED || code==TF1_NATIVE_EVENT_TRIBUTE_COMMITTED || code==TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED || code==TF1_NATIVE_EVENT_RELATION_REMOVED || code==TF1_NATIVE_EVENT_RELATION_ESTABLISHED || code==TF1_NATIVE_EVENT_BATTLE_STEP || code==TF1_NATIVE_EVENT_DAMAGE_CALCULATION || code==TF1_NATIVE_EVENT_BATTLE_DAMAGE_PENDING || tf1_lua_native_is_chain_link_event(code) || code==TF1_NATIVE_EVENT_DIAMOND_DUDE_PROXY_REQUESTED || code==TF1_NATIVE_EVENT_HAND_EFFECT_REQUEST_ADMITTED || code==TF1_NATIVE_EVENT_DECK_SHUFFLED || tf1_lua_native_is_phase_transition_event(code) || code==TF1_NATIVE_EVENT_TURN_CHANGED || code==TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED || code==TF1_NATIVE_EVENT_CONTROL_EXCHANGED || code==TF1_NATIVE_EVENT_DECK_GRAVEYARD_EXCHANGED || code==TF1_NATIVE_EVENT_LP_PAID || code==TF1_NATIVE_EVENT_LP_DEDUCTED || code==TF1_NATIVE_EVENT_BATTLE_DAMAGE_CANCELLED || code==TF1_NATIVE_EVENT_LP_ASSIGNED || code==TF1_NATIVE_EVENT_FIELD_MONSTERS_SHUFFLED || code==TF1_NATIVE_EVENT_SOURCE_ZONE_REORDERED || code==TF1_NATIVE_EVENT_DECKS_REVERSED || code==TF1_NATIVE_EVENT_COINS_TOSSED || code==TF1_NATIVE_EVENT_DIE_ROLLED || code==TF1_NATIVE_EVENT_HAND_CARD_REVEAL_REQUESTED || code==TF1_NATIVE_EVENT_FIELD_CARD_ID_CHANGED || code==TF1_NATIVE_EVENT_OFF_FIELD_CARD_ID_CHANGED || code==TF1_NATIVE_EVENT_BATTLE_BUFFER_CARD_ID_CHANGED || code==TF1_NATIVE_EVENT_CARD_DESCRIPTOR_ID_CLEARED || code==TF1_NATIVE_EVENT_BATTLE_STATE_FLAG_CHANGED || code==TF1_NATIVE_EVENT_FIELD_ENVIRONMENT_CHANGED || code==TF1_NATIVE_EVENT_CARD_REVEAL_REQUESTED || code==TF1_NATIVE_EVENT_ATTACK_TARGETED || code==TF1_NATIVE_EVENT_DIRECT_ATTACK_DECLARED || code==TF1_NATIVE_EVENT_ATTACK_REDECLARED || code==TF1_NATIVE_EVENT_DRAW_PHASE_SKIPPED || code==TF1_NATIVE_EVENT_STANDBY_PHASE_SKIPPED || code==TF1_NATIVE_EVENT_MAIN_PHASE_1_SKIPPED || code==TF1_NATIVE_EVENT_END_PHASE_SKIPPED || code==TF1_NATIVE_EVENT_TURN_SKIP_APPLIED || code==TF1_NATIVE_EVENT_TURN_SKIP_CLEARED || code==TF1_NATIVE_EVENT_STANDBY_PHASE_ENDED || code==TF1_NATIVE_EVENT_DRAW_PHASE_ENDED || code==TF1_NATIVE_EVENT_END_PHASE_ENDED || code==TF1_NATIVE_EVENT_MAIN_SEQUENCE_ENDED || code==TF1_NATIVE_EVENT_SPELL_TRAP_FACE_CHANGED || code==TF1_NATIVE_EVENT_COUNTERS_CLEARED_ON_SET || code==TF1_NATIVE_EVENT_COUNTERS_CHANGED || code==TF1_NATIVE_EVENT_DRAW_REDIRECTED_TO_FUSION_DECK || code==TF1_NATIVE_EVENT_DRAW_REQUEST_ADMITTED || code==TF1_NATIVE_EVENT_DRAW_SHORTFALL || code==TF1_NATIVE_EVENT_FIELD_DEPARTURE_COMMITTED || code==TF1_NATIVE_EVENT_BANISHED_DEPARTURE || code==TF1_NATIVE_EVENT_GRAVEYARD_DEPARTURE || code==TF1_NATIVE_EVENT_TOKEN_REMOVED || code==TF1_NATIVE_EVENT_TOKEN_PLACED || tf1_lua_native_is_atk_penalty_event(code) || code==TF1_NATIVE_EVENT_BATTLE_PROTECTION_APPLIED || tf1_lua_native_is_hidden_zone_change(code) || tf1_lua_native_is_summon_attempt(code)) &&
            id>=1u && id<=8191u && player<=1u && pos<5u)
        ? ((uint32_t)(code>=64u ? TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED : code)<<25) | UINT32_C(0x00200000) |
          ((uint32_t)player<<31) | ((uint32_t)pos<<16) | (uint32_t)id : 0u;
}
static inline uint32_t tf1_observe_request(unsigned id,unsigned player,unsigned pos) {
    return tf1_observe_request_event(TF1_NATIVE_EVENT_NORMAL_SUMMON,id,player,pos);
}
/* Called by native callback thread. Historical self producer remains untouched. */
void tf1_onp_prepare(void);
unsigned tf1_onp_count(void);
uint32_t tf1_onp_native_jal(uintptr_t base); /* relocated original PRX call */
int tf1_onp_native_site_matches(uintptr_t base,uint32_t jal,uint32_t delay);
int tf1_onp_install(uintptr_t base,uint32_t text_size);
/* Independent opt-in hooks; failure cannot disable established self producers. */
unsigned tf1_onp_flip_count(void);
unsigned tf1_onp_special_count(void);
int tf1_onp_install_flip(uintptr_t base,uint32_t text_size);
int tf1_onp_install_special(uintptr_t base,uint32_t text_size);
void tf1_onp_dispatch_flip(int summoned_player,int summoned_position);
int tf1_onp_dispatch_special(uint32_t request,uint32_t serial,uint32_t native_payload);
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
int tf1_onp_install_attack(uintptr_t base,uint32_t text_size);
int tf1_onp_install_damage(uintptr_t base,uint32_t text_size);
int tf1_onp_install_summon_attempt(uintptr_t base,uint32_t text_size);
int tf1_onp_install_chain_receive(uintptr_t base,uint32_t text_size);
int tf1_onp_install_chain_replay(uintptr_t base,uint32_t text_size);
int tf1_onp_install_fusion_materials(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_copied_spell_resolution(uintptr_t base,uint32_t text_size);
int tf1_onp_install_chain_resolution(uintptr_t base,uint32_t text_size);
int tf1_onp_install_main_end(uintptr_t base,uint32_t text_size);
int tf1_onp_install_main_end_alt(uintptr_t base,uint32_t text_size);
int tf1_onp_install_main_final(uintptr_t base,uint32_t text_size);
int tf1_onp_install_card_reveal(uintptr_t base,uint32_t text_size);
int tf1_onp_install_deck_graveyard_exchange(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_exchange(uintptr_t base,uint32_t text_size);
int tf1_onp_install_attack_negated(uintptr_t base,uint32_t text_size);
int tf1_onp_install_battle_buffer(uintptr_t base,uint32_t text_size);
int tf1_onp_install_battle_return(uintptr_t base,uint32_t text_size);
int tf1_onp_install_control(uintptr_t base,uint32_t text_size);
int tf1_onp_install_proxy(uintptr_t base,uint32_t text_size);
unsigned tf1_onp_install_off_field_effect_requests(uintptr_t base,uint32_t text_size);
unsigned tf1_onp_install_hand_effect_requests(uintptr_t base,uint32_t text_size);
unsigned tf1_onp_install_alt_spell_trap_requests(uintptr_t base,uint32_t text_size);
int tf1_onp_install_paired_spell_trap_request(uintptr_t base,uint32_t text_size);
int tf1_onp_install_spell_trap_request(uintptr_t base,uint32_t text_size);
int tf1_onp_install_forced_activation(uintptr_t base,uint32_t text_size);
unsigned tf1_onp_install_battle_reveal(uintptr_t base,uint32_t text_size);
int tf1_onp_install_special_result_step(uintptr_t base,uint32_t text_size);
unsigned tf1_onp_install_spell_summon_origins(uintptr_t base,uint32_t text_size);
int tf1_onp_install_valkyrion_summon(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_special_alt_step(uintptr_t base,uint32_t text_size);
int tf1_onp_install_monster_set(uintptr_t base,uint32_t text_size);
unsigned tf1_onp_install_deck_arrival(uintptr_t base,uint32_t text_size);
int tf1_onp_install_hand_visibility(uintptr_t base,uint32_t text_size);
int tf1_onp_install_hand_shuffle(uintptr_t base,uint32_t text_size);
int tf1_onp_install_turn_change(uintptr_t base,uint32_t text_size);
int tf1_onp_install_battle_start(uintptr_t base,uint32_t text_size);
unsigned tf1_onp_install_main_starts(uintptr_t base,uint32_t text_size);
int tf1_onp_install_end_start(uintptr_t base,uint32_t text_size);
unsigned tf1_onp_install_initial_phase_starts(uintptr_t base,uint32_t text_size);
int tf1_onp_install_battle_skip(uintptr_t base,uint32_t text_size);
int tf1_onp_install_battle_skip_alt(uintptr_t base,uint32_t text_size);
int tf1_onp_install_battle_skip_stage(uintptr_t base,uint32_t text_size);
int tf1_onp_install_turn_skip_clear(uintptr_t base,uint32_t text_size);
int tf1_onp_install_turn_skip(uintptr_t base,uint32_t text_size);
int tf1_onp_install_end_skip(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_battle_cleanup(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_main1_skip(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_draw_end(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_standby_skip(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_draw_skip(uintptr_t base,uint32_t text_size);
int tf1_onp_install_draw_phase(uintptr_t base,uint32_t text_size);
int tf1_onp_install_chain_window(uintptr_t base,uint32_t text_size);
int tf1_onp_install_chain_link(uintptr_t base,uint32_t text_size);
int tf1_onp_install_shuffle(uintptr_t base,uint32_t text_size);
int tf1_onp_install_pending_damage(uintptr_t base,uint32_t text_size);
int tf1_onp_install_calculation(uintptr_t base,uint32_t text_size);
int tf1_onp_install_battle_step(uintptr_t base,uint32_t text_size);
int tf1_onp_install_draw_deck_pop(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_deck_departure(uintptr_t base,uint32_t text_size,uint32_t image_size);
unsigned tf1_onp_install_valkyrion_tribute_origin(uintptr_t base,uint32_t text_size,uint32_t image_size);
unsigned tf1_onp_install_ritual_tribute_origin(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_normal_tribute_origin(uintptr_t base,uint32_t text_size);
int tf1_onp_install_tribute_clear(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_tribute_promotion(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_hand_tribute_request(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_tribute_request(uintptr_t base,uint32_t text_size,uint32_t image_size);
unsigned tf1_onp_install_draw_request(uintptr_t base,uint32_t text_size,uint32_t image_size);
unsigned tf1_onp_install_counters_cleared_on_set(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_spell_trap_face(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_counters_changed(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_draw_shortfall(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_field_departure_commit(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_banished_departure(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_fusion_deck_departure(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_hand_departure(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_graveyard_departure(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_token_removed(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_token_placed(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_rocket_penalty(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_relation_removed(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_relation(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_banish(uintptr_t base,uint32_t text_size);
int tf1_onp_install_banish_direct(uintptr_t base,uint32_t text_size);
int tf1_onp_install_discard(uintptr_t base,uint32_t text_size);
int tf1_onp_install_hand(uintptr_t base,uint32_t text_size);
int tf1_onp_install_set(uintptr_t base,uint32_t text_size);
int tf1_onp_install_set_direct(uintptr_t base,uint32_t text_size);
int tf1_onp_install_battle_end(uintptr_t base,uint32_t text_size);
uint32_t tf1_observe_save_lp_assignment(unsigned player,int before,uint16_t after);
int tf1_observe_read_lp_assignment(uint32_t payload,uint8_t *player,int32_t *before,uint16_t *after);
void tf1_observe_clear_lp_assignments(void);
int tf1_onp_install_field_environment(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_battle_state_flag(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_field_card_id(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_hand_card_reveal(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_random_results(uintptr_t base,uint32_t text_size);
int tf1_onp_install_decks_reversed(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_source_reorder(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_field_shuffle(uintptr_t base,uint32_t text_size);
int tf1_onp_install_lp_assigned(uintptr_t base,uint32_t text_size);
int tf1_onp_install_battle_damage_cancelled(uintptr_t base,uint32_t text_size);
int tf1_onp_install_lp_gain(uintptr_t base,uint32_t text_size);
int tf1_onp_install_damage_commit(uintptr_t base,uint32_t text_size);
int tf1_onp_install_reveal(uintptr_t base,uint32_t text_size);
int tf1_onp_install_position(uintptr_t base,uint32_t text_size,uint32_t image_size);
int tf1_onp_install_draw(uintptr_t base,uint32_t text_size);
int tf1_onp_install_graveyard(uintptr_t base,uint32_t text_size);
int tf1_onp_install_departure(uintptr_t base,uint32_t text_size);
int tf1_onp_install_destroy(uintptr_t base,uint32_t text_size);
#ifdef TF1_HOST_TEST
void tf1_onp_test_summon_attempt(unsigned code,uint32_t payload);
int tf1_onp_test_chain_receive(int (*receive)(void),int (*read)(void *));
int tf1_onp_test_chain_read(void *buffer);
int tf1_onp_test_chain_replay(int (*resolver)(Tf1EffectContext *,Tf1EffectContext *),
                              Tf1EffectContext *current,Tf1EffectContext *previous);
void tf1_onp_test_fusion_materials(void (*consume)(void));
int tf1_onp_test_copied_spell_resolution(int (*resolver)(Tf1EffectContext *,Tf1EffectContext *),
                                         Tf1EffectContext *current,Tf1EffectContext *previous);
int tf1_onp_test_chain_resolution(int (*resolver)(Tf1EffectContext *,Tf1EffectContext *),
                                Tf1EffectContext *current,Tf1EffectContext *previous);
int tf1_onp_test_chain_link(int (*selector)(void));
void tf1_onp_test_shuffle(void (*consumer)(void));
void tf1_onp_test_main_end(unsigned code,uint32_t payload);
void tf1_onp_test_main_end_alt(unsigned code,uint32_t payload);
void tf1_onp_test_main_final(unsigned code,uint32_t payload);
void tf1_onp_test_attack_target(unsigned code,uint32_t payload);
void tf1_onp_test_card_reveal(void (*consumer)(void));
void tf1_onp_test_deck_graveyard(void (*consumer)(void));
void tf1_onp_test_exchange(void (*consumer)(void));
void tf1_onp_test_attack_negated(void (*consumer)(void));
void tf1_onp_test_battle_buffer(void (*consumer)(void));
void tf1_onp_test_battle_return(void (*consumer)(void),uint32_t (*lookup)(unsigned));
void tf1_onp_test_control(void (*consumer)(void));
int tf1_onp_test_proxy(uint32_t request,uint32_t serial,uint32_t payload);
int tf1_onp_test_paired_spell_trap_request(int (*matcher)(uint32_t,uint32_t,const Tf1EffectContext *),
                                         uint32_t request,uint32_t serial,const Tf1EffectContext *source);
int tf1_onp_test_hand_effect_request(int (*matcher)(uint32_t,uint32_t),uint32_t request,uint32_t serial);
int tf1_onp_test_spell_trap_request(int (*matcher)(uint32_t,uint32_t),uint32_t request,uint32_t serial);
int tf1_onp_test_forced_activation(int (*queue)(uint32_t,uint32_t),uint32_t request,uint32_t serial);
int tf1_onp_test_battle_reveal(uint32_t request,uint32_t serial,uint32_t payload);
int tf1_onp_test_special_result_step(int (*step)(void));
int tf1_onp_test_spell_summon_submit(int (*submit)(void),uint32_t method_tag);
int tf1_onp_test_valkyrion_summon(int (*step)(void));
int tf1_onp_test_special_alt_step(int (*step)(void),int installed);
void tf1_onp_test_monster_set_installed(int installed);
void tf1_onp_test_monster_set(unsigned code,uint32_t payload);
void tf1_onp_test_deck_arrival(unsigned route,unsigned player,const uint32_t *descriptor,
                               void (*append)(unsigned,const uint32_t *));
void tf1_onp_test_hand_visibility(void (*consume)(void));
int tf1_onp_test_hand_shuffle(unsigned player,int (*shuffle)(unsigned));
void tf1_onp_test_turn_change(void (*advance)(void));
void tf1_onp_test_phase_start(unsigned target,void (*advance)(void));
int tf1_onp_test_off_field_effect(int (*dispatch)(unsigned,unsigned,unsigned,unsigned),
                                     unsigned player,unsigned zone,unsigned id,unsigned serial);
int tf1_onp_test_battle_cleanup(unsigned player,int (*advance)(unsigned));
int tf1_onp_test_battle_skip(unsigned player,int (*dispatch)(unsigned),unsigned alternate);
void tf1_onp_test_turn_skip_clear(void (*consume)(void));
void tf1_onp_test_turn_skip(void (*consume)(void));
int tf1_onp_test_end_skip(int (*advance)(void));
int tf1_onp_test_main1_skip(int (*advance)(void));
int tf1_onp_test_draw_end(int (*advance)(void));
int tf1_onp_test_standby_skip(int (*advance)(void));
void tf1_onp_test_draw_skip(unsigned player,unsigned flag,unsigned value,void (*clear)(unsigned,unsigned,unsigned));
void tf1_onp_test_draw_phase(unsigned code,uint32_t payload);
void tf1_onp_test_pending_damage(unsigned code,uint32_t payload);
void tf1_onp_test_calculation(unsigned code,uint32_t payload);
void tf1_onp_test_battle_step(unsigned code,uint32_t payload);
uint32_t tf1_onp_test_deck_departure(uint32_t (*remove)(unsigned,const uint32_t *),unsigned side,const uint32_t *descriptor);
uint32_t tf1_onp_test_valkyrion_hand_origin(uint32_t (*release)(unsigned,unsigned,unsigned),
                                            unsigned side,unsigned index,unsigned mode);
uint32_t tf1_onp_test_valkyrion_field_origin(uint32_t (*release)(unsigned,uint32_t),
                                             unsigned side,uint32_t mask);
uint32_t tf1_onp_test_ritual_field_origin(uint32_t (*release)(void *,uint32_t),
                                          void *context,uint32_t mask);
uint32_t tf1_onp_test_ritual_hand_origin(uint32_t (*release)(unsigned,unsigned,unsigned),
                                         unsigned side,unsigned index,unsigned mode);
uint32_t tf1_onp_test_normal_tribute_origin(uint32_t (*release)(unsigned,uint32_t),
                                           unsigned side,uint32_t mask);
void tf1_onp_test_tribute_provenance_enable(void);
uint32_t tf1_onp_test_tribute_clear(uint32_t (*clear)(unsigned,unsigned,unsigned),
                                   unsigned side,unsigned source_zone,unsigned source_index);
void tf1_onp_test_tribute_promoted(unsigned depth,const uint16_t *packet);
uint32_t tf1_onp_test_tribute_request(uint32_t (*queue)(unsigned,unsigned,unsigned,unsigned),
                                     unsigned command,unsigned slot,unsigned destination,unsigned serial);
uint32_t tf1_onp_test_draw_request(uint32_t (*queue)(unsigned,unsigned,unsigned,unsigned),unsigned command,unsigned aux,unsigned count,unsigned options);
void tf1_onp_test_counters_cleared_on_set(void (*consume)(unsigned,unsigned),unsigned side,unsigned slot);
void tf1_onp_test_spell_trap_face(void (*consume)(void));
void tf1_onp_test_counters_changed(void (*consume)(void));
void tf1_onp_test_draw_shortfall(void (*consume)(void));
uint32_t tf1_onp_test_field_departure_commit(uint32_t (*clear)(void *),void *record);
uint32_t tf1_onp_test_banished_departure(uint32_t (*remove)(unsigned,unsigned),int (*visible)(unsigned,unsigned,unsigned),unsigned side,unsigned slot);
uint32_t tf1_onp_test_fusion_deck_departure(uint32_t (*remove)(unsigned,const uint32_t *),unsigned side,const uint32_t *descriptor);
uint32_t tf1_onp_test_hand_departure(uint32_t (*remove)(unsigned,const uint32_t *),unsigned side,const uint32_t *descriptor);
uint32_t tf1_onp_test_graveyard_departure(uint32_t (*remove)(unsigned,const uint32_t *),unsigned side,const uint32_t *source);
void tf1_onp_test_token_removed(void (*consumer)(void),int (*classifier)(unsigned));
void tf1_onp_test_token_placed(void (*notify)(unsigned,unsigned,unsigned,unsigned),
                               int (*classifier)(unsigned),unsigned code,unsigned coordinates,
                               unsigned id,unsigned serial);
void tf1_onp_test_rocket_penalty(void (*consumer)(void));
void tf1_onp_test_relation_removed(void (*consumer)(void));
void tf1_onp_test_relation(void (*consumer)(void));
void tf1_onp_test_banish(void (*append)(const uint32_t *,unsigned),
                        int (*visible)(unsigned,unsigned,unsigned),const uint32_t *descriptor,unsigned direct);
void tf1_onp_test_discard(unsigned code,uint32_t payload);
void tf1_onp_test_hand(void (*append)(unsigned,const uint32_t *),
                      unsigned player,const uint32_t *descriptor);
void tf1_onp_test_set(void (*place)(unsigned,unsigned,const uint32_t *,unsigned),
                      unsigned player,unsigned slot,const uint32_t *descriptor,unsigned face);
void tf1_onp_test_battle_end(unsigned code,uint32_t payload);
void tf1_onp_test_field_environment(void (*consume)(void));
void tf1_onp_test_battle_state_flag(void (*consume)(void));
void tf1_onp_test_battle_state_flag_local(void (*enqueue)(unsigned,unsigned,unsigned,unsigned),
                                         unsigned command,unsigned bit,unsigned enabled,unsigned extra);
void tf1_onp_test_battle_state_flag_set(void (*set)(unsigned,unsigned),
                                       unsigned direct,unsigned bit,unsigned enabled);
void tf1_onp_test_battle_state_flag_command(void (*consume)(void),unsigned command);
void tf1_onp_test_field_card_id(void (*consume)(void));
void tf1_onp_test_hand_card_reveal(void (*notify)(unsigned,unsigned,unsigned,unsigned),
                                  unsigned request,unsigned side,unsigned position,unsigned extra);
void tf1_onp_test_random_result(void (*consume)(void),unsigned command);
void tf1_onp_test_decks_reversed(void (*consume)(void));
void tf1_onp_test_source_reorder(void (*consume)(void),unsigned command);
void tf1_onp_test_field_shuffle(void (*notify)(unsigned,unsigned,unsigned,unsigned),
                               unsigned code,unsigned player,unsigned mask,unsigned extra);
void tf1_onp_test_lp_assigned(void (*consumer)(void));
void tf1_onp_test_battle_damage_cancelled(void (*consumer)(void));
void tf1_onp_test_lp_gain(void (*consumer)(void));
void tf1_onp_test_damage_commit(void (*consumer)(void));
void tf1_onp_test_reveal(void (*update)(unsigned,unsigned,unsigned,unsigned),
                        unsigned player,unsigned slot,unsigned face);
void tf1_onp_test_position(void (*consumer)(void));
uint32_t tf1_onp_test_draw_deck_pop(uint32_t (*pop)(unsigned,unsigned,uint32_t *),unsigned side,unsigned slot,uint32_t *descriptor);
void tf1_onp_test_draw(void (*draw)(unsigned),unsigned player);
void tf1_onp_test_graveyard(void (*place)(const uint32_t *),const uint32_t *descriptor);
void tf1_onp_test_departure(uint32_t payload);
void tf1_onp_test_destroy(uint32_t payload);
void tf1_onp_test_damage(uint32_t payload);
void tf1_onp_test_attack(void (*publish)(unsigned,uint32_t),int (*queue)(uint32_t,uint32_t,uint32_t),
                         unsigned code,uint32_t payload,unsigned player,unsigned slot);
#endif
#endif
void tf1_onp_forget(void);
void tf1_onp_worker_tick(void);
void tf1_onp_dispatch(int summoned_player,int summoned_position);
#ifdef TF1_HOST_TEST
void tf1_onp_test_dispatch(int summoned_player,int summoned_position);
void tf1_onp_test_bind(void (*original)(int,int),int (*queue)(uint32_t,uint32_t,uint32_t));
void tf1_onp_test_bind_extended(void (*original)(int,int),int (*queue)(uint32_t,uint32_t,uint32_t));
#endif
#endif
