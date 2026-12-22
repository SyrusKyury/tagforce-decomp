/* Reuse native host mocks, not the legacy test sequence. */
#define main legacy_scoped_main
#include "test_5g10_67_scoped_lua.c"
#undef main
#include <stdlib.h>
static int query(unsigned code,unsigned phase,Tf1LuaRuntimeReply *reply) {
    Tf1LuaRuntimeSnapshot s={0};
    s.card_id=6310;s.controller=0;s.opponent=1;s.phase=(uint16_t)phase;
    s.source_event=(uint16_t)((1u<<12)|(code<<6));s.source_serial=321;
    s.event_subject_kind=1;s.generation=tf1_lua_duel_generation();
    return tf1_lua_runtime_request(&s,reply);
}
static void check_subscription_boundaries(void) {
    Tf1LuaNativeProgram plan={0};
    plan.on_kind=TF1_LUA_ON_FIELD_DEPARTURE;
    plan.event_mask=tf1_lua_logical_event_bit(63u);
    plan.extended_event_mask=tf1_lua_logical_event_bit(64u)|tf1_lua_logical_event_bit(127u);
    assert(tf1_lua_native_subscribes(&plan,63u));
    assert(tf1_lua_native_subscribes(&plan,64u));
    assert(tf1_lua_native_subscribes(&plan,127u));
    assert(!tf1_lua_native_subscribes(&plan,0u));
    assert(!tf1_lua_native_subscribes(&plan,65u));
    assert(!tf1_lua_native_subscribes(&plan,128u));
    plan.event_mask=0u;
    assert(!tf1_lua_native_subscribes(&plan,63u));
    assert(tf1_lua_native_subscribes(&plan,127u));
}
static unsigned exchange_requests, exchange_accepted;
static unsigned expected_removed_serial, expected_gy_serial;
static int banned_public;
static unsigned expected_draw_count;
static unsigned departing_field_slot=5u;
static unsigned expected_removed_relation_classes;
static int expected_tribute_covered;
static int expected_tribute_normal;
static int expected_tribute_ritual;
static int expected_tribute_valkyrion;
static uint32_t expected_cleanup_payload;
static unsigned expected_wire_event=TF1_NATIVE_EVENT_CONTROL_EXCHANGED;
static int exchange_queue(uint32_t header,uint32_t serial,uint32_t payload) {
    Tf1EffectContext ctx={0};
    ctx.card_id=header&8191u;
    ctx.source_event=(uint16_t)((1u<<12)|(((header>>25)&63u)<<6)|(header>>31)|(((header>>16)&15u)<<1));
    ctx.runtime_flags=(uint16_t)((serial&511u)<<6);
    ctx.event_payload=payload;
    assert(tf1_observe_event_code(ctx.source_event,payload)==expected_wire_event);
    if(expected_wire_event==TF1_NATIVE_EVENT_BATTLE_BUFFER_CARD_ID_CHANGED)
        assert(payload==(TF1_OBSERVE_BATTLE_BUFFER_CARD_ID_TAG | 1u |
                         (exchange_requests>=2u ? 2u : 0u)));
    if(expected_wire_event==TF1_NATIVE_EVENT_BATTLE_CLEANUP_COMPLETED)
        assert(payload==expected_cleanup_payload);
    if(expected_wire_event==TF1_NATIVE_EVENT_TOKEN_REMOVED)
        assert((payload&511u)==expected_removed_serial);
    if(expected_wire_event==TF1_NATIVE_EVENT_GRAVEYARD_DEPARTURE)
        assert((payload&511u)==expected_gy_serial);
    if(expected_wire_event==TF1_NATIVE_EVENT_BANISHED_DEPARTURE) {
        uint32_t data=payload&TF1_OBSERVE_EVENT_DATA;
        assert(data==(banned_public ? (6092u<<10)|(1u<<9)|77u : 1u<<9));
    }
    if(expected_wire_event==TF1_NATIVE_EVENT_FIELD_DEPARTURE_COMMITTED) {
        uint32_t data=payload&TF1_OBSERVE_EVENT_DATA;
        int spell_trap=departing_field_slot>=5u;
        assert(!!(payload&TF1_OBSERVE_FIELD_DEPARTURE_SPELL_TRAP)==spell_trap);
        unsigned card=spell_trap ? 6092u : 6093u;
        assert(data==(!spell_trap || public_chain_source ? (card<<10)|(1u<<9)|77u : 1u<<9));
    }
    if(expected_wire_event==TF1_NATIVE_EVENT_DECK_GRAVEYARD_EXCHANGED) {
        unsigned side=(payload>>9)&1u;
        assert((payload&255u)==15u+side && ((payload>>16)&255u)==40u+side);
    }
    if(expected_wire_event==TF1_NATIVE_EVENT_SPELL_TRAP_FACE_CHANGED) {
        uint32_t public_data=public_chain_source ? (511u<<6)|32u : 0u;
        assert(payload==(TF1_OBSERVE_SPELL_TRAP_FACE_TAG | public_data | (5u<<1) | 1u));
    }
    if(expected_wire_event==TF1_NATIVE_EVENT_RELATION_REMOVED)
        assert(((payload>>5)&3u)==expected_removed_relation_classes);
    if(expected_wire_event==TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED &&
       !tf1_observe_is_hand_tribute(payload,TF1_OBSERVE_HAND_TRIBUTE_REQUEST_TAG)) {
        uint32_t identity=tf1_observe_extended_subject(payload);
        assert(!!(payload&TF1_OBSERVE_TRIBUTE_NORMAL_ORIGIN)==expected_tribute_normal);
        assert(((payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_RITUAL_REQUEST_TAG)==expected_tribute_ritual);
        assert(((payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_VALKYRION_REQUEST_TAG)==expected_tribute_valkyrion);
        if(expected_tribute_covered && !(header>>31))
            assert(identity==tf1_observe_player_only(1u));
        else {
            unsigned serial;
            assert(tf1_observe_unpack(identity,NULL,NULL,&serial) && serial==91u);
        }
    }
    if(expected_wire_event==TF1_NATIVE_EVENT_TRIBUTE_COMMITTED && exchange_requests>=70u) {
        if(tf1_observe_is_hand_tribute(payload,TF1_OBSERVE_HAND_TRIBUTE_COMMIT_TAG))
            assert(payload&TF1_OBSERVE_HAND_VALKYRION_ORIGIN);
        else assert((payload&~TF1_OBSERVE_EVENT_DATA)==TF1_OBSERVE_VALKYRION_COMMIT_TAG);
    }
    if(expected_wire_event==TF1_NATIVE_EVENT_DRAW_REQUEST_ADMITTED)
        assert((payload&65535u)==expected_draw_count && (payload&0x10000u));
    ++exchange_requests;
    if(!tf1_mtp_check(&ctx,0)) return 0;
    ++exchange_accepted;
    assert(tf1_mtp_resolve(&ctx,NULL)==0);
    return 1;
}
static void check_exchange_observer(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *phase=chain_state(0x10D8D0u),*present=chain_state(0x10D8CCu);
    g_tf1_duel_text_addr=(uint32_t)(uintptr_t)original_module_mock;
    tf1_onp_prepare();
    uintptr_t base=(uintptr_t)original_module_mock;
    uint32_t *reveal_site=chain_state(0xD6D04u);
    const uint32_t reveal_jal=0x0C000000u | (((uint32_t)(base+0xF7588u)>>2)&0x03FFFFFFu);
    reveal_site[0]=reveal_jal;
    reveal_site[1]=0u;
    assert(tf1_onp_install_hand_card_reveal(base,0x100000u,0x100000u)==-1);
    int reveal_rejected=tf1_onp_install_hand_card_reveal(base,0x100000u,sizeof(original_module_mock));
    assert(reveal_rejected==-2 || reveal_rejected==-3);
    assert(reveal_site[0]==reveal_jal && reveal_site[1]==0u);
    reveal_site[1]=0x00003821u;
    assert(tf1_onp_install_hand_card_reveal(base,0x100000u,sizeof(original_module_mock))==
           (reveal_rejected==-2 ? -2 : 0));
    assert(reveal_site[1]==0x00003821u);
    uint32_t *cancel_site=chain_state(0xCDB6Cu);
    cancel_site[0]=0x0C000000u | (((uint32_t)(base+0xCD678u)>>2)&0x03FFFFFFu);
    cancel_site[1]=1u;
    int cancel_rejected=tf1_onp_install_battle_damage_cancelled(base,0x100000u);
    assert(cancel_rejected==-2 || cancel_rejected==-3);
    assert(cancel_site[1]==1u);
    cancel_site[1]=0u;
    assert(tf1_onp_install_battle_damage_cancelled(base,0x100000u)==(cancel_rejected==-2 ? -2 : 0));
    uint32_t *site=chain_state(0xCDC5Cu);
    assert(tf1_onp_install_rocket_penalty(base,0x100000u,0x110000u)==-1);
    int rejected=tf1_onp_install_rocket_penalty(base,0x100000u,sizeof(original_module_mock));
    assert(rejected==-2 || rejected==-3);
    assert(site[0]==0u);
    uint32_t *standby_slot=chain_state(0x10AC88u);
    assert(tf1_onp_install_standby_skip(base,0x100000u,0x100000u)==-1);
    assert(tf1_onp_install_standby_skip(base,0x100000u,0x10AC8Cu)==-1);
    assert(tf1_onp_install_standby_skip(base,0x100000u,sizeof(original_module_mock))==-3);
    assert(*standby_slot==0u);
    *standby_slot=(uint32_t)(base+0x405C4u);
    assert(tf1_onp_install_standby_skip(base,0x100000u,sizeof(original_module_mock))==0);
    assert(*standby_slot!=(uint32_t)(base+0x405C4u));
    uint32_t *main_slot=chain_state(0x10AC8Cu);
    assert(tf1_onp_install_main1_skip(base,0x100000u,sizeof(original_module_mock))==-3);
    *main_slot=(uint32_t)(base+0x3E208u);
    assert(tf1_onp_install_main1_skip(base,0x100000u,sizeof(original_module_mock))==0);
    assert(*main_slot!=(uint32_t)(base+0x3E208u));
    uint32_t *end_slot=chain_state(0x10AC90u);
    assert(tf1_onp_install_end_skip(base,0x100000u,sizeof(original_module_mock))==-3);
    *end_slot=(uint32_t)(base+0x3D594u);
    assert(tf1_onp_install_end_skip(base,0x100000u,sizeof(original_module_mock))==0);
    assert(*end_slot!=(uint32_t)(base+0x3D594u));
    uint32_t *draw_slot=chain_state(0x10AC84u);
    assert(tf1_onp_install_draw_end(base,0x100000u,sizeof(original_module_mock))==-3);
    *draw_slot=(uint32_t)(base+0x3A98Cu);
    assert(tf1_onp_install_draw_end(base,0x100000u,sizeof(original_module_mock))==0);
    assert(*draw_slot!=(uint32_t)(base+0x3A98Cu));
    simulate_identity_field=1;
    tf1_onp_test_bind_extended(observer_original,exchange_queue);
    identity_field[0][3]=(Tf1FieldIdentity){.card_id=6310,.serial=42,.player=0,.position=3};
    identity_field[1][4]=(Tf1FieldIdentity){.card_id=6310,.serial=77,.player=1,.position=4};
    packet[0]=0x803Eu; packet[1]=0x0401u; packet[2]=0x0300u; packet[3]=6310u;
    *present=1u;
    tf1_onp_test_exchange(original_exchange_consumer);
    assert(exchange_requests==0u);
    *phase=2u;
    *(uint16_t*)chain_state(0x10D8D8u)=6310u;
    graveyard_state(1u)[(TF1_DUEL_FIELD_CARD_ARRAY_OFFSET+4u*TF1_DUEL_FIELD_CARD_STRIDE)/4]=21u<<22;
    graveyard_state(0u)[(TF1_DUEL_FIELD_CARD_ARRAY_OFFSET+3u*TF1_DUEL_FIELD_CARD_STRIDE)/4]=(38u<<22)|(1u<<13);
    tf1_onp_test_exchange(original_exchange_consumer);
    assert(exchange_requests==4u && exchange_accepted==2u);
    tf1_onp_test_exchange(original_exchange_consumer);
    assert(exchange_requests==4u);
}
static unsigned cleanup_next;
static unsigned cleanup_calls;
static int advance_battle_cleanup(unsigned player) {
    assert(player==1u);
    ++cleanup_calls;
    *(uint32_t*)chain_state(0x111C9C)=cleanup_next;
    *(uint32_t*)chain_state(0x111CA0)=0;
    return 0;
}
static void check_battle_cleanup_observer(void) {
    uintptr_t base=(uintptr_t)original_module_mock;
    g_tf1_duel_text_addr=(uint32_t)base;
    uint32_t *entry=chain_state(0x10AB68), *stage=chain_state(0x111C9C);
    uint32_t *substage=chain_state(0x111CA0);
    tf1_onp_prepare();
    *entry=0;
    assert(tf1_onp_install_battle_cleanup(base,0x100000u,0x111CA0u)==-1);
    assert(tf1_onp_install_battle_cleanup(base,0x100000u,sizeof(original_module_mock))==-3);
    assert(*entry==0);
    *entry=(uint32_t)(base+0x38D6Cu);
    assert(tf1_onp_install_battle_cleanup(base,0x100000u,sizeof(original_module_mock))==0);
    assert(*entry!=(uint32_t)(base+0x38D6Cu));
    tf1_onp_test_bind_extended(observer_original,exchange_queue);
    expected_wire_event=TF1_NATIVE_EVENT_BATTLE_CLEANUP_COMPLETED;
    unsigned requests=exchange_requests, accepted=exchange_accepted;
    const unsigned stages[]={1u,2u,12u};
    for(unsigned i=0;i<3u;++i) {
        cleanup_next=stages[i];
        expected_cleanup_payload=TF1_OBSERVE_BATTLE_CLEANUP_TAG | 0x200u | cleanup_next;
        *stage=11u;
        *substage=cleanup_next==1u ? 2u : 1u;
        assert(tf1_onp_test_battle_cleanup(1u,advance_battle_cleanup)==0);
        assert(exchange_requests>requests && exchange_accepted>accepted);
        requests=exchange_requests;
        accepted=exchange_accepted;
        assert(tf1_onp_test_battle_cleanup(1u,advance_battle_cleanup)==0);
        assert(exchange_requests==requests);
    }
    assert(cleanup_calls==6u);
    *stage=11u;
    *substage=1u;
    cleanup_next=1u; /* selection exit requires substage 2 */
    assert(tf1_onp_test_battle_cleanup(1u,advance_battle_cleanup)==0);
    assert(exchange_requests==requests && cleanup_calls==7u);
    assert(!tf1_observe_is_battle_cleanup(TF1_OBSERVE_BATTLE_CLEANUP_TAG | 3u));
    assert(!tf1_observe_is_battle_cleanup(expected_cleanup_payload | 0x10u));
}
static unsigned off_field_request_mode;
static int original_off_field_request(unsigned side,unsigned zone,unsigned id,unsigned serial) {
    assert(side==1u && zone==14u && id==0x193Au && serial==259u);
    if(!off_field_request_mode) return 0;
    Tf1EffectContext *record=chain_state(0x10C9E0u);
    uint32_t *count=chain_state(0x10CE70u);
    record[*count]=(Tf1EffectContext){
        .card_id=id,.source_event=(2u<<12)|(14u<<1)|side,
        .runtime_flags=(serial+(off_field_request_mode==2u ? 2u : 0u))<<TF1_RUNTIME_SOURCE_SERIAL_SHIFT
    };
    ++*count;
    return 1;
}
static void check_off_field_effect_observer(void) {
    uintptr_t base=(uintptr_t)original_module_mock;
    g_tf1_duel_text_addr=(uint32_t)base;
    uint32_t *site=chain_state(0x1CBC8u);
    *site=0x0C000000u|(((uint32_t)(base+0x31D18u)>>2)&0x03FFFFFFu);
    site[1]=0x2405000Eu;
    unsigned installed=tf1_onp_install_off_field_effect_requests(base,0x100000u);
    assert(installed==0u || installed==4u); /* host code can be outside the MIPS JAL segment */
    tf1_onp_test_bind_extended(observer_original,exchange_queue);
    expected_wire_event=TF1_NATIVE_EVENT_OFF_FIELD_EFFECT_REQUEST_ADMITTED;
    unsigned requests=exchange_requests,accepted=exchange_accepted;
    uint32_t *count=chain_state(0x10CE70u);
    for(off_field_request_mode=0;off_field_request_mode<3u;++off_field_request_mode) {
        *count=0;
        assert(tf1_onp_test_off_field_effect(original_off_field_request,1u,14u,0x193Au,259u)
               ==(off_field_request_mode!=0u));
        assert(*count==(off_field_request_mode!=0u));
        assert(exchange_requests==requests+(off_field_request_mode!=0u ? 2u : 0u));
        assert(exchange_accepted==accepted+(off_field_request_mode!=0u ? 2u : 0u));
    }
    *count=0;
    assert(!tf1_observe_is_off_field_effect(TF1_OBSERVE_OFF_FIELD_EFFECT_TAG|11u));
}

static void original_deck_graveyard_consumer(void) {
    uint32_t *phase=chain_state(0x10D8D0u);
    if(*phase==0u) {
        for(unsigned side=0;side<2u;++side) {
            uint32_t *state=graveyard_state(side);
            uint32_t deck=state[TF1_DUEL_DECK_COUNT_OFFSET/4u];
            state[TF1_DUEL_DECK_COUNT_OFFSET/4u]=state[TF1_DUEL_GRAVEYARD_COUNT_OFFSET/4u];
            state[TF1_DUEL_GRAVEYARD_COUNT_OFFSET/4u]=deck;
        }
        *phase=1u;
    }
}
static void check_deck_graveyard_observer(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *phase=chain_state(0x10D8D0u),*present=chain_state(0x10D8CCu);
    expected_wire_event=TF1_NATIVE_EVENT_DECK_GRAVEYARD_EXCHANGED;
    exchange_requests=exchange_accepted=0;
    packet[0]=0x805Au;
    *phase=0u; *present=1u;
    tf1_onp_test_deck_graveyard(original_deck_graveyard_consumer);
    assert(exchange_requests==0u);
    packet[0]=0x805Bu;
    *phase=0u;
    for(unsigned side=0;side<2u;++side) {
        graveyard_state(side)[TF1_DUEL_DECK_COUNT_OFFSET/4u]=40u+side;
        graveyard_state(side)[TF1_DUEL_GRAVEYARD_COUNT_OFFSET/4u]=15u+side;
    }
    tf1_onp_test_deck_graveyard(original_deck_graveyard_consumer);
    assert(exchange_requests==4u && exchange_accepted==2u);
    tf1_onp_test_deck_graveyard(original_deck_graveyard_consumer);
    assert(exchange_requests==4u);
}
static void check_lp_paid_observer(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *phase=chain_state(0x10D8D0u);
    expected_wire_event=TF1_NATIVE_EVENT_LP_PAID;
    exchange_requests=exchange_accepted=0;
    packet[0]=0x8025u;
    packet[2]=2u;
    *phase=4u;
    damage_delta=0u;
    tf1_onp_test_damage_commit(original_damage_consumer);
    assert(exchange_requests==0u);
    damage_delta=250u;
    packet[2]=4u;
    tf1_onp_test_damage_commit(original_damage_consumer);
    assert(exchange_requests==0u);
    packet[2]=2u;
    tf1_onp_test_damage_commit(original_damage_consumer);
    assert(exchange_requests==2u && exchange_accepted==2u);
    expected_wire_event=TF1_NATIVE_EVENT_LP_DEDUCTED;
    packet[2]=3u;
    tf1_onp_test_damage_commit(original_damage_consumer);
    assert(exchange_requests==4u && exchange_accepted==4u);
}
static unsigned random_consumer_calls;
static void original_random_result_consumer(void) {
    ++random_consumer_calls;
    *(uint32_t*)chain_state(0x10D8D0u)=1u;
}
static void check_random_results(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *active=chain_state(0x10D8CCu),*phase=chain_state(0x10D8D0u);
    exchange_requests=exchange_accepted=random_consumer_calls=0;
    expected_wire_event=TF1_NATIVE_EVENT_COINS_TOSSED;
    packet[0]=0x805Cu; packet[2]=0x103u; packet[3]=4u;
    *active=1u; *phase=0u;
    tf1_onp_test_random_result(original_random_result_consumer,0x5Cu);
    tf1_onp_test_random_result(original_random_result_consumer,0x5Cu);
    assert(exchange_requests==2u && exchange_accepted==2u);
    packet[2]=0x111u; *phase=0u;
    tf1_onp_test_random_result(original_random_result_consumer,0x5Cu);
    packet[2]=0x103u; packet[3]=8u; *phase=0u;
    tf1_onp_test_random_result(original_random_result_consumer,0x5Cu);
    assert(exchange_requests==2u);
    expected_wire_event=TF1_NATIVE_EVENT_DIE_ROLLED;
    packet[0]=0x5Du; packet[2]=6u; packet[3]=0; *phase=0u;
    tf1_onp_test_random_result(original_random_result_consumer,0x5Du);
    assert(exchange_requests==4u && exchange_accepted==4u);
    packet[2]=7u; *phase=0u;
    tf1_onp_test_random_result(original_random_result_consumer,0x5Du);
    assert(exchange_requests==4u && random_consumer_calls==6u);
}
static unsigned deck_reverse_calls;
static void original_deck_reverse_consumer(void) {
    ++deck_reverse_calls;
    if(*(uint32_t*)chain_state(0x10D8D0u)!=0u) return;
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *flags=chain_state(0x110444u);
    *flags=(*flags&~4u)|(packet[1] ? 4u : 0u);
    *(uint32_t*)chain_state(0x10D8CCu)=0u;
}
static void check_decks_reversed(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *phase=chain_state(0x10D8D0u),*active=chain_state(0x10D8CCu);
    uint32_t *flags=chain_state(0x110444u);
    uint32_t *first=chain_state(TF1_DUEL_PLAYER_STATE_OFFSET+TF1_DUEL_DECK_COUNT_OFFSET);
    uint32_t *second=first+TF1_DUEL_PLAYER_STATE_STRIDE/4u;
    uint32_t saved0=*first,saved1=*second,saved_flags=*flags;
    expected_wire_event=TF1_NATIVE_EVENT_DECKS_REVERSED;
    exchange_requests=exchange_accepted=deck_reverse_calls=0;
    *first=2u; *second=5u;
    packet[0]=0x59u; packet[1]=1u;
    *flags=4u; *phase=1u; *active=1u;
    tf1_onp_test_decks_reversed(original_deck_reverse_consumer);
    assert(exchange_requests==0u && *active==1u);
    *phase=0;
    tf1_onp_test_decks_reversed(original_deck_reverse_consumer);
    tf1_onp_test_decks_reversed(original_deck_reverse_consumer);
    assert(exchange_requests==2u && exchange_accepted==2u && deck_reverse_calls==3u);
    *active=1u;
    tf1_onp_test_decks_reversed(original_deck_reverse_consumer);
    assert(exchange_requests==4u && exchange_accepted==4u);
    packet[1]=0u; *second=0u; *active=1u;
    tf1_onp_test_decks_reversed(original_deck_reverse_consumer);
    assert(exchange_requests==6u && exchange_accepted==6u && deck_reverse_calls==5u);
    *first=saved0; *second=saved1; *flags=saved_flags;
}
static uint32_t *source_reorder_cards;
static int source_reorder_swap;
static void original_source_reorder_consumer(void) {
    if(source_reorder_swap) {
        uint32_t first=source_reorder_cards[0];
        source_reorder_cards[0]=source_reorder_cards[1];
        source_reorder_cards[1]=first;
    }
    *(uint32_t*)chain_state(0x10D8D0u)=1u;
}
static void check_source_reorder(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *active=chain_state(0x10D8CCu),*phase=chain_state(0x10D8D0u);
    unsigned base=TF1_DUEL_PLAYER_STATE_OFFSET+TF1_DUEL_PLAYER_STATE_STRIDE;
    expected_wire_event=TF1_NATIVE_EVENT_SOURCE_ZONE_REORDERED;
    exchange_requests=exchange_accepted=0;
    for(unsigned command=0x28u;command<=0x29u;++command) {
        int banished=command==0x29u;
        uint32_t *count=chain_state(base+(banished ? TF1_DUEL_BANISHED_COUNT_OFFSET : TF1_DUEL_GRAVEYARD_COUNT_OFFSET));
        source_reorder_cards=chain_state(base+(banished ? TF1_DUEL_BANISHED_ARRAY_OFFSET : TF1_DUEL_GRAVEYARD_ARRAY_OFFSET));
        const uint32_t first=6093u|(1u<<22),second=6093u|(2u<<22);
        *count=2; source_reorder_cards[0]=first;source_reorder_cards[1]=second;
        packet[0]=(uint16_t)(0x8000u|command);
        packet[1]=banished ? TF1_ZONE_BANISHED : TF1_ZONE_GRAVEYARD;
        packet[2]=2u;
        *phase=0; *active=1;
        source_reorder_swap=1;
        tf1_onp_test_source_reorder(original_source_reorder_consumer,command);
        unsigned expected=(command-0x27u)*2u;
        assert(exchange_requests==expected && exchange_accepted==expected);
        source_reorder_swap=0;
        *phase=0;
        tf1_onp_test_source_reorder(original_source_reorder_consumer,command);
        packet[2]=123u; *phase=0;
        tf1_onp_test_source_reorder(original_source_reorder_consumer,command);
        assert(exchange_requests==expected);
        *count=0;
    }
}
static unsigned field_shuffle_notify_calls;
static void original_field_shuffle_notify(unsigned code,unsigned side,unsigned mask,unsigned extra) {
    assert(code==0x27u && side==1u && (mask==17u || mask==1u) && extra==0u);
    ++field_shuffle_notify_calls;
}
static void check_field_shuffle(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *active=chain_state(0x10D8CCu),*phase=chain_state(0x10D8D0u);
    expected_wire_event=TF1_NATIVE_EVENT_FIELD_MONSTERS_SHUFFLED;
    field_shuffle_notify_calls=exchange_requests=exchange_accepted=0;
    packet[0]=0x8049u;
    packet[3]=17u;
    *phase=0u;
    *active=1u;
    tf1_onp_test_field_shuffle(original_field_shuffle_notify,0x27u,1u,17u,0u);
    assert(field_shuffle_notify_calls==1u && exchange_requests==2u && exchange_accepted==2u);
    *phase=1u;
    tf1_onp_test_field_shuffle(original_field_shuffle_notify,0x27u,1u,17u,0u);
    *phase=0u;
    tf1_onp_test_field_shuffle(original_field_shuffle_notify,0x27u,1u,1u,0u);
    packet[3]=1u;
    tf1_onp_test_field_shuffle(original_field_shuffle_notify,0x27u,1u,1u,0u);
    packet[0]=0x8054u;
    packet[3]=17u;
    tf1_onp_test_field_shuffle(original_field_shuffle_notify,0x27u,1u,17u,0u);
    assert(field_shuffle_notify_calls==5u && exchange_requests==2u);
}
static unsigned lp_assignment_busy,lp_assignment_calls;
static void original_lp_assign_consumer(void) {
    ++lp_assignment_calls;
    if(lp_assignment_busy) return;
    lp[1]=((uint16_t*)chain_state(0x10D0C0u))[1];
    *(uint32_t*)chain_state(0x10D8CCu)=0u;
}
static void check_lp_assigned(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *active=chain_state(0x10D8CCu),*phase=chain_state(0x10D8D0u);
    expected_wire_event=TF1_NATIVE_EVENT_LP_ASSIGNED;
    exchange_requests=exchange_accepted=lp_assignment_calls=0;
    packet[0]=0x8026u;
    packet[1]=0u;
    int saved_lp=lp[1];
    lp[1]=65535u;
    *phase=1u;
    *active=1u;
    lp_assignment_busy=1u;
    tf1_onp_test_lp_assigned(original_lp_assign_consumer);
    assert(exchange_requests==0u && *active==1u && lp[1]==65535u);
    lp_assignment_busy=0u;
    tf1_onp_test_lp_assigned(original_lp_assign_consumer);
    assert(exchange_requests==2u && exchange_accepted==2u && lp_assignment_calls==2u);
    assert(*active==0u);
    lp[1]=0u;
    *active=1u;
    tf1_onp_test_lp_assigned(original_lp_assign_consumer);
    assert(exchange_requests==2u && lp_assignment_calls==3u);
    uint32_t oldest=tf1_observe_save_lp_assignment(0u,0,65535u);
    for(unsigned i=1;i<=40;++i) assert(tf1_observe_save_lp_assignment(1u,(int)i,0u));
    uint8_t player;
    int32_t before;
    uint16_t after;
    assert(tf1_observe_read_lp_assignment(oldest,&player,&before,&after));
    assert(player==0u && before==0 && after==65535u);
    tf1_observe_clear_lp_assignments();
    assert(!tf1_observe_read_lp_assignment(oldest,NULL,NULL,NULL));
    uint32_t fresh=tf1_observe_save_lp_assignment(0u,0,65535u);
    assert(fresh && fresh!=oldest && tf1_observe_read_lp_assignment(fresh,NULL,NULL,NULL));
    assert(!tf1_observe_read_lp_assignment(oldest,NULL,NULL,NULL));
    tf1_observe_clear_lp_assignments();
    lp[1]=saved_lp;
}
static unsigned damage_cancel_calls;
static void original_damage_cancel_consumer(void) {
    uint32_t *record=chain_state(0x10C650u);
    ++damage_cancel_calls;
    record[0]=0;
    *(uint32_t*)chain_state(0x10D8CCu)=0;
}
static void check_battle_damage_cancelled(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *active=chain_state(0x10D8CCu);
    uint32_t *first=chain_state(0x10C63Cu),*second=chain_state(0x10C650u);
    expected_wire_event=TF1_NATIVE_EVENT_BATTLE_DAMAGE_CANCELLED;
    exchange_requests=exchange_accepted=damage_cancel_calls=0;
    first[0]=900u;
    first[3]=0u;
    second[0]=700u;
    second[3]=1u;
    packet[0]=0x8027u;
    *active=1u;
    tf1_onp_test_battle_damage_cancelled(original_damage_cancel_consumer);
    assert(damage_cancel_calls==1u && exchange_requests==2u && exchange_accepted==2u);
    assert(first[0]==900u && second[0]==0u);
    *active=1u;
    tf1_onp_test_battle_damage_cancelled(original_damage_cancel_consumer);
    assert(damage_cancel_calls==2u && exchange_requests==2u);
    second[0]=700u;
    packet[0]=0x8026u;
    *active=1u;
    tf1_onp_test_battle_damage_cancelled(original_damage_cancel_consumer);
    assert(damage_cancel_calls==3u && exchange_requests==2u);
}
static void original_card_reveal_consumer(void) {
    *(uint32_t*)chain_state(0x10D8CCu)=0u;
}
static void check_card_reveal_observer(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *present=chain_state(0x10D8CCu);
    expected_wire_event=TF1_NATIVE_EVENT_CARD_REVEAL_REQUESTED;
    exchange_requests=exchange_accepted=0;
    packet[0]=0x2Bu;
    packet[1]=512u;
    *present=1u;
    tf1_onp_test_card_reveal(original_card_reveal_consumer);
    assert(exchange_requests==0u && *present==0u);
    packet[1]=511u;
    tf1_onp_test_card_reveal(original_card_reveal_consumer);
    assert(exchange_requests==0u);
    *present=1u;
    tf1_onp_test_card_reveal(original_card_reveal_consumer);
    assert(exchange_requests==2u && exchange_accepted==2u);
    tf1_onp_test_card_reveal(original_card_reveal_consumer);
    assert(exchange_requests==2u);
}
static unsigned hand_reveal_calls;
static void original_hand_card_reveal(unsigned request,unsigned side,unsigned position,unsigned extra) {
    (void)request;
    assert(side==1u && position==4u && extra==0u);
    ++hand_reveal_calls;
}
static void check_hand_card_reveal_observer(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *present=chain_state(0x10D8CCu);
    uint32_t *phase=chain_state(0x10D8D0u);
    expected_wire_event=TF1_NATIVE_EVENT_HAND_CARD_REVEAL_REQUESTED;
    exchange_requests=exchange_accepted=hand_reveal_calls=0;
    packet[0]=0x8051u;
    *present=1u;
    *phase=2u;
    tf1_onp_test_hand_card_reveal(original_hand_card_reveal,0x11u,1u,4u,0u);
    *phase=1u;
    tf1_onp_test_hand_card_reveal(original_hand_card_reveal,0x12u,1u,4u,0u);
    packet[0]=0x0051u;
    tf1_onp_test_hand_card_reveal(original_hand_card_reveal,0x11u,1u,4u,0u);
    assert(hand_reveal_calls==3u && exchange_requests==0u);
    packet[0]=0x8051u;
    tf1_onp_test_hand_card_reveal(original_hand_card_reveal,0x11u,1u,4u,0u);
    assert(hand_reveal_calls==4u && exchange_requests==2u && exchange_accepted==2u);
    *present=*phase=0u;
}
static unsigned rewrite_calls;
static uint32_t *rewrite_record;
static uint16_t *rewrite_map;
static void original_field_id_consumer(void) {
    ++rewrite_calls;
    *rewrite_record=(*rewrite_record&~8191u)|6484u;
}
static void check_field_id_observer(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *present=chain_state(0x10D8CCu);
    rewrite_record=chain_state(0x10E4ECu+0xFACu+0x30u+7u*20u);
    rewrite_map=chain_state(0x110458u+258u*4u);
    expected_wire_event=TF1_NATIVE_EVENT_FIELD_CARD_ID_CHANGED;
    exchange_requests=exchange_accepted=rewrite_calls=0;
    packet[0]=0x8044u;
    packet[1]=0x0106u;
    packet[2]=6484u;
    *present=1u;
    *rewrite_record=(129u<<22)|6092u;
    *rewrite_map=6092u;
    tf1_onp_test_field_card_id(original_field_id_consumer);
    assert(rewrite_calls==1u && exchange_requests==0u);
    *rewrite_map=6484u;
    tf1_onp_test_field_card_id(original_field_id_consumer);
    assert(rewrite_calls==2u && exchange_requests==0u);
    *rewrite_record=129u<<22;
    tf1_onp_test_field_card_id(original_field_id_consumer);
    assert(rewrite_calls==3u && exchange_requests==0u);
    *rewrite_record=(129u<<22)|6092u;
    tf1_onp_test_field_card_id(original_field_id_consumer);
    assert(rewrite_calls==4u && exchange_requests==2u && exchange_accepted==2u);
    assert(tf1_observe_event_code(0x3Fu<<6,TF1_OBSERVE_FIELD_CARD_ID_TAG|(11u<<1))!=
           TF1_NATIVE_EVENT_FIELD_CARD_ID_CHANGED);
    *present=0u;
}
static void check_off_field_id_observer(void) {
    static const unsigned arrays[]={0x120u,0x620u,0x3A0u,0x710u,0xA80u};
    static const unsigned counts[]={0xCu,0x18u,0x10u,0x14u,0x1Cu};
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *present=chain_state(0x10D8CCu);
    unsigned state=0x10E4ECu+0xFACu;
    *rewrite_map=6484u;
    *present=1u;
    packet[0]=0x8044u;
    packet[2]=6484u;
    expected_wire_event=TF1_NATIVE_EVENT_OFF_FIELD_CARD_ID_CHANGED;
    exchange_requests=exchange_accepted=rewrite_calls=0;
    for(unsigned i=0;i<5u;++i) {
        uint32_t *count=chain_state(state+counts[i]);
        rewrite_record=chain_state(state+arrays[i]+4u);
        packet[1]=(uint16_t)(0x100u+11u+i);
        *count=1u;
        *rewrite_record=(129u<<22)|6092u;
        tf1_onp_test_field_card_id(original_field_id_consumer);
        assert(exchange_requests==2u*i);
        *count=2u;
        *rewrite_record=(129u<<22)|6092u;
        tf1_onp_test_field_card_id(original_field_id_consumer);
        assert(exchange_requests==2u*(i+1u) && exchange_accepted==exchange_requests);
        tf1_onp_test_field_card_id(original_field_id_consumer);
        assert(exchange_requests==2u*(i+1u));
        *count=0u;
    }
    assert(rewrite_calls==15u);
    *present=0u;
}
static void check_battle_buffer_id_observer(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *present=chain_state(0x10D8CCu);
    uint32_t *attacker=chain_state(0x10C5A0u);
    uint32_t *slot=chain_state(0x10C5BCu);
    uint32_t *attacker_buffer=chain_state(0x10C664u);
    uint32_t *defender_buffer=chain_state(0x10C678u);
    *rewrite_map=6484u;
    *present=1u;
    packet[0]=0x8044u;
    packet[1]=0x407u;
    packet[2]=6484u;
    expected_wire_event=TF1_NATIVE_EVENT_BATTLE_BUFFER_CARD_ID_CHANGED;
    exchange_requests=exchange_accepted=rewrite_calls=0;
    for(unsigned route=0;route<3u;++route) {
        *attacker=route==1u ? 0u : 1u;
        *slot=route==2u ? 6u : 7u;
        *attacker_buffer=*defender_buffer=(129u<<22)|6092u;
        rewrite_record=route==0u ? attacker_buffer : defender_buffer;
        tf1_onp_test_field_card_id(original_field_id_consumer);
        assert(exchange_requests==2u*(route+1u) && exchange_accepted==exchange_requests);
        assert(*(route==0u ? defender_buffer : attacker_buffer)==((129u<<22)|6092u));
        tf1_onp_test_field_card_id(original_field_id_consumer);
        assert(exchange_requests==2u*(route+1u));
    }
    assert(rewrite_calls==6u);
    *present=0u;
}
static void original_descriptor_clear(void) {
    ++rewrite_calls;
    *rewrite_record &= ~8191u;
    *rewrite_map &= (uint16_t)~8191u;
}
static void check_descriptor_clear_observer(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *present=chain_state(0x10D8CCu);
    unsigned state=0x10E4ECu+0xFACu;
    uint32_t *hand_count=chain_state(state+0xCu);
    const unsigned records[]={state+0x30u+7u*20u,state+0x120u,0x10C664u};
    const uint16_t coords[]={7u,11u,0x407u};
    *(uint32_t*)chain_state(0x10C5A0u)=1u;
    *(uint32_t*)chain_state(0x10C5BCu)=7u;
    *hand_count=1u;
    *present=1u;
    packet[0]=0x8044u;
    packet[2]=0u;
    expected_wire_event=TF1_NATIVE_EVENT_CARD_DESCRIPTOR_ID_CLEARED;
    exchange_requests=exchange_accepted=rewrite_calls=0;
    for(unsigned route=0;route<3u;++route) {
        packet[1]=coords[route];
        rewrite_record=chain_state(records[route]);
        *rewrite_record=(129u<<22)|6092u;
        *rewrite_map=0xA000u;
        tf1_onp_test_field_card_id(original_descriptor_clear);
        assert(exchange_requests==2u*route);
        *rewrite_record=(129u<<22)|6092u;
        *rewrite_map=0xA000u|6092u;
        tf1_onp_test_field_card_id(original_descriptor_clear);
        tf1_onp_test_field_card_id(original_descriptor_clear);
        assert(exchange_requests==2u*(route+1u) && exchange_accepted==exchange_requests);
        assert(*rewrite_record==(129u<<22) && *rewrite_map==0xA000u);
    }
    assert(rewrite_calls==9u);
    *present=*hand_count=0u;
}
static unsigned state_flag_original_calls;
static void original_state_flag_consumer(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *flags=chain_state(0x110444u);
    ++state_flag_original_calls;
    *flags=(*flags&~(1u<<packet[1]))|((packet[2]!=0u)<<packet[1]);
    *(uint32_t*)chain_state(0x10D8CCu)=0u;
}
static void original_state_flag_clear_both(void) {
    *(uint32_t*)chain_state(0x110444u)&=~3u;
    ++state_flag_original_calls;
}
static void original_state_flag_enqueue(unsigned command,unsigned bit,unsigned enabled,unsigned extra) {
    assert(command==9u && bit==1u && enabled==1u && !extra);
    ++state_flag_original_calls;
}
static void original_state_flag_set(unsigned bit,unsigned enabled) {
    uint32_t *flags=chain_state(0x110444u);
    assert(bit==1u && enabled==1u);
    ++state_flag_original_calls;
    *flags|=2u;
}
static void check_battle_state_flag_observer(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *flags=chain_state(0x110444u);
    uint32_t *active=chain_state(0x10D8CCu);
    expected_wire_event=TF1_NATIVE_EVENT_BATTLE_STATE_FLAG_CHANGED;
    exchange_requests=exchange_accepted=state_flag_original_calls=0;
    *flags=0x87u;
    tf1_onp_test_battle_state_flag_local(original_state_flag_enqueue,9u,1u,1u,0u);
    assert(exchange_requests==2u && exchange_accepted==2u);
    packet[0]=9u;
    packet[1]=1u;
    packet[2]=1u;
    packet[3]=0u;
    *active=1u;
    tf1_onp_test_battle_state_flag(original_state_flag_consumer);
    assert(exchange_requests==2u && *flags==0x87u);
    packet[1]=0u;
    packet[2]=0u;
    *active=1u;
    tf1_onp_test_battle_state_flag(original_state_flag_consumer);
    assert(exchange_requests==4u && exchange_accepted==4u && *flags==0x86u);
    packet[1]=2u;
    *active=1u;
    tf1_onp_test_battle_state_flag(original_state_flag_consumer);
    assert(exchange_requests==4u && state_flag_original_calls==4u && *flags==0x82u);
    for(unsigned direct=0;direct<2u;++direct) {
        *flags=0x84u;
        tf1_onp_test_battle_state_flag_set(original_state_flag_set,direct,1u,1u);
        assert(exchange_requests==6u+2u*direct && exchange_accepted==exchange_requests);
        tf1_onp_test_battle_state_flag_set(original_state_flag_set,direct,1u,1u);
        assert(exchange_requests==6u+2u*direct && *flags==0x86u);
    }
    assert(state_flag_original_calls==8u);
    *flags=0x87u;
    packet[1]=0u;
    packet[2]=0u;
    tf1_onp_test_battle_state_flag_command(original_state_flag_consumer,0x1Eu);
    tf1_onp_test_battle_state_flag_command(original_state_flag_consumer,0x1Eu);
    assert(exchange_requests==10u && *flags==0x86u);
    packet[2]=1u;
    tf1_onp_test_battle_state_flag_command(original_state_flag_consumer,0x1Du);
    assert(exchange_requests==12u && exchange_accepted==12u && *flags==0x87u);
    tf1_onp_test_battle_state_flag_command(original_state_flag_clear_both,0x1Cu);
    tf1_onp_test_battle_state_flag_command(original_state_flag_clear_both,0x1Cu);
    assert(exchange_requests==16u && exchange_accepted==16u && *flags==0x84u);
    *flags=0u;
}
static void original_field_environment_consumer(void) {
    const uint16_t *packet=chain_state(0x10D0C0u);
    *(uint32_t*)chain_state(0x110450u)=packet[1];
    *(uint32_t*)chain_state(0x10D8D0u)=1u;
}
static void check_field_environment_observer(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *active=chain_state(0x10D8CCu),*phase=chain_state(0x10D8D0u);
    expected_wire_event=TF1_NATIVE_EVENT_FIELD_ENVIRONMENT_CHANGED;
    exchange_requests=exchange_accepted=0;
    *active=1u;
    *phase=0u;
    *(uint32_t*)chain_state(0x110450u)=4340u;
    packet[0]=0x14u;
    packet[1]=5387u;
    tf1_onp_test_field_environment(original_field_environment_consumer);
    assert(exchange_requests==2u && exchange_accepted==2u);
    tf1_onp_test_field_environment(original_field_environment_consumer);
    *phase=0u;
    tf1_onp_test_field_environment(original_field_environment_consumer);
    assert(exchange_requests==2u);
    *phase=0u;
    packet[1]=0u;
    tf1_onp_test_field_environment(original_field_environment_consumer);
    assert(exchange_requests==4u && exchange_accepted==4u);
    *active=*phase=0u;
}
static int substitute_defender;
static void publish_attack_target(unsigned code,uint32_t payload) {
    publish_attack(code,payload);
    if(substitute_defender) ++identity_field[1][4].serial;
}
static void check_attack_target_observer(void) {
    uint32_t *bypass=chain_state(0x10C5A8u);
    *(uint32_t*)chain_state(0x10C5A0u)=0u;
    *(uint32_t*)chain_state(0x10C5A4u)=1u;
    *(uint32_t*)chain_state(0x10C5BCu)=3u;
    *(uint32_t*)chain_state(0x10C5C0u)=4u;
    expected_wire_event=TF1_NATIVE_EVENT_ATTACK_TARGETED;
    exchange_requests=exchange_accepted=0;
    tf1_onp_test_attack(publish_attack_target,exchange_queue,0x12u,1u,0u,3u);
    unsigned original=attack_publications;
    *bypass=1u;
    tf1_onp_test_attack_target(0x12u,1u);
    assert(exchange_requests==0u);
    *bypass=0u;
    substitute_defender=1;
    tf1_onp_test_attack_target(0x12u,1u);
    assert(exchange_requests==0u);
    substitute_defender=0;
    tf1_onp_test_attack_target(0x12u,1u);
    assert(exchange_requests==2u && exchange_accepted==2u);
    covered_position_subject=1;
    tf1_onp_test_attack_target(0x12u,1u);
    assert(exchange_requests==3u && exchange_accepted==2u);
    assert(attack_publications==original+4u);
    covered_position_subject=0;
    expected_wire_event=TF1_NATIVE_EVENT_DIRECT_ATTACK_DECLARED;
    *bypass=1u;
    tf1_onp_test_attack_target(0x12u,1u);
    assert(exchange_requests==3u);
    *(uint32_t*)chain_state(0x10C5C0u)=5u;
    tf1_onp_test_attack_target(0x12u,1u);
    assert(exchange_requests==5u && exchange_accepted==4u);
    assert(attack_publications==original+6u);
    expected_wire_event=TF1_NATIVE_EVENT_ATTACK_REDECLARED;
    *(uint32_t*)chain_state(0x10C5C0u)=4u;
    uint32_t *repeat=chain_state(0x10C5B8u);
    *repeat=0u;
    tf1_onp_test_attack_target(0x12u,0u);
    *repeat=1u;
    tf1_onp_test_attack_target(0x12u,1u);
    assert(exchange_requests==5u);
    tf1_onp_test_attack_target(0x12u,0u);
    assert(exchange_requests==7u && exchange_accepted==6u);
    assert(attack_publications==original+9u);
}
static unsigned draw_skip_clear_calls;
static void original_draw_skip_clear(unsigned side,unsigned flag,unsigned value) {
    (void)side;(void)flag;(void)value;
    ++draw_skip_clear_calls;
}
static void check_draw_skip_observer(void) {
    *(uint32_t*)chain_state(0x111C60u)=1u;
    expected_wire_event=TF1_NATIVE_EVENT_DRAW_PHASE_SKIPPED;
    exchange_requests=exchange_accepted=0;
    tf1_onp_test_draw_skip(0u,0u,0u,original_draw_skip_clear);
    tf1_onp_test_draw_skip(1u,1u,0u,original_draw_skip_clear);
    tf1_onp_test_draw_skip(1u,0u,1u,original_draw_skip_clear);
    assert(exchange_requests==0u && draw_skip_clear_calls==3u);
    tf1_onp_test_draw_skip(1u,0u,0u,original_draw_skip_clear);
    assert(exchange_requests==2u && exchange_accepted==2u && draw_skip_clear_calls==4u);
}
static unsigned standby_next;
static int original_standby_advance(void) {
    *(uint32_t*)chain_state(0x111C90u)=standby_next;
    return standby_next==0u;
}
static int original_standby_done(void) {return 1;}
static void check_standby_skip_observer(void) {
    uint32_t *stage=chain_state(0x111C90u);
    *(uint32_t*)chain_state(0x111C60u)=1u;
    expected_wire_event=TF1_NATIVE_EVENT_STANDBY_PHASE_SKIPPED;
    exchange_requests=exchange_accepted=0;
    *stage=0u;
    standby_next=1u;
    assert(tf1_onp_test_standby_skip(original_standby_advance)==0);
    assert(exchange_requests==0u);
    *stage=0u;
    standby_next=200u;
    assert(tf1_onp_test_standby_skip(original_standby_advance)==0);
    assert(exchange_requests==2u && exchange_accepted==2u);
    assert(tf1_onp_test_standby_skip(original_standby_advance)==0);
    assert(exchange_requests==2u);
    standby_next=0u;
    assert(tf1_onp_test_standby_skip(original_standby_advance)==1);
    expected_wire_event=TF1_NATIVE_EVENT_STANDBY_PHASE_ENDED;
    *stage=200u;
    standby_next=201u;
    assert(tf1_onp_test_standby_skip(original_standby_advance)==0);
    assert(exchange_requests==2u);
    assert(tf1_onp_test_standby_skip(original_standby_done)==1);
    assert(exchange_requests==4u && exchange_accepted==4u);
}
static void check_main1_skip_observer(void) {
    uint32_t *stage=chain_state(0x111C90u);
    uint32_t *flags=graveyard_state(1u)+0x11C/4;
    expected_wire_event=TF1_NATIVE_EVENT_MAIN_PHASE_1_SKIPPED;
    exchange_requests=exchange_accepted=0;
    *flags=0u;
    *stage=0u;
    standby_next=0u;
    assert(tf1_onp_test_main1_skip(original_standby_advance)==1);
    assert(exchange_requests==0u);
    *flags=1u<<24;
    standby_next=10u;
    assert(tf1_onp_test_main1_skip(original_standby_advance)==0);
    assert(exchange_requests==0u);
    standby_next=0u;
    assert(tf1_onp_test_main1_skip(original_standby_advance)==1);
    assert(exchange_requests==0u);
    assert(tf1_onp_test_main1_skip(original_standby_advance)==1);
    assert(exchange_requests==2u && exchange_accepted==2u);
}
static void check_end_skip_observer(void) {
    uint32_t *stage=chain_state(0x111C90u);
    uint32_t *flags=graveyard_state(1u)+0x11C/4;
    expected_wire_event=TF1_NATIVE_EVENT_END_PHASE_SKIPPED;
    exchange_requests=exchange_accepted=0;
    *flags=0u;
    *stage=0u;
    standby_next=1u;
    assert(tf1_onp_test_end_skip(original_standby_advance)==0);
    assert(exchange_requests==0u);
    *flags=1u<<24;
    *stage=0u;
    assert(tf1_onp_test_end_skip(original_standby_advance)==0);
    assert(exchange_requests==2u && exchange_accepted==2u);
    standby_next=2u;
    assert(tf1_onp_test_end_skip(original_standby_advance)==0);
    assert(exchange_requests==2u);
}
static void original_turn_skip_consumer(void) {
    const uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *flags=graveyard_state(packet[0]>>15)+0x11C/4;
    uint32_t bit=1u<<(packet[1]&31u);
    *flags=packet[2] ? *flags|bit : *flags&~bit;
    *(uint32_t*)chain_state(0x10D8CCu)=0u;
}
static void check_turn_skip_observer(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *work=chain_state(0x10D8CCu);
    uint32_t *flags=graveyard_state(1u)+0x11C/4;
    expected_wire_event=TF1_NATIVE_EVENT_TURN_SKIP_APPLIED;
    exchange_requests=exchange_accepted=0;
    *flags=0u;
    packet[0]=0x8022u; packet[1]=22u; packet[2]=1u;
    *work=1u;
    tf1_onp_test_turn_skip(original_turn_skip_consumer);
    assert(*flags==(1u<<22) && exchange_requests==0u);
    packet[1]=24u;
    *work=1u;
    tf1_onp_test_turn_skip(original_turn_skip_consumer);
    assert(*flags==((1u<<22)|(1u<<24)) && exchange_requests==2u && exchange_accepted==2u);
    *work=1u;
    tf1_onp_test_turn_skip(original_turn_skip_consumer);
    assert(exchange_requests==2u);
    packet[2]=0u;
    *work=1u;
    tf1_onp_test_turn_skip(original_turn_skip_consumer);
    assert(*flags==(1u<<22) && exchange_requests==2u);    expected_wire_event=TF1_NATIVE_EVENT_BATTLE_PROTECTION_APPLIED;
    packet[1]=23u; packet[2]=1u;
    *work=1u;
    tf1_onp_test_turn_skip(original_turn_skip_consumer);
    assert(*flags==((1u<<22)|(1u<<23)) && exchange_requests==4u && exchange_accepted==4u);
    *work=1u;
    tf1_onp_test_turn_skip(original_turn_skip_consumer);
    assert(exchange_requests==4u);
}

static unsigned rocket_node, rocket_calls;
static int rocket_replace_target;
static void original_rocket_consumer(void) {
    uint16_t *pool=chain_state(TF1_DUEL_PLAYER_STATE_OFFSET+0x276Cu);
    uint16_t *head=chain_state(TF1_DUEL_PLAYER_STATE_OFFSET+
        TF1_DUEL_PLAYER_STATE_STRIDE+0x3Au+4u*TF1_DUEL_FIELD_CARD_STRIDE);
    if(rocket_node) {
        uint16_t *link=rocket_node==1u ? head : &pool[4u*(rocket_node-1u)+3u];
        *link=(uint16_t)rocket_node;
        pool[4u*rocket_node]=((uint16_t*)chain_state(0x10D0C0u))[2];
        pool[4u*rocket_node+1u]=((uint16_t*)chain_state(0x10D0C0u))[1]>>8;
    }
    if(rocket_replace_target) ++identity_field[1][4].serial;
    ++rocket_calls;
    *(uint32_t*)chain_state(0x10D8CCu)=0u;
}

static void check_rocket_penalty_observer(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *active=chain_state(0x10D8CCu);
    expected_wire_event=TF1_NATIVE_EVENT_ROCKET_WARRIOR_PENALTY_APPLIED;
    exchange_requests=exchange_accepted=0;
    packet[0]=0x8036u; packet[1]=0x204u; packet[2]=5067u; packet[3]=0u;
    rocket_node=0;
    *active=1u;
    tf1_onp_test_rocket_penalty(original_rocket_consumer);
    assert(exchange_requests==0u);
    for(rocket_node=1u;rocket_node<=2u;++rocket_node) {
        *active=1u;
        tf1_onp_test_rocket_penalty(original_rocket_consumer);
        assert(exchange_requests==2u*rocket_node && exchange_accepted==exchange_requests);
    }
    rocket_replace_target=1;
    *active=1u;
    tf1_onp_test_rocket_penalty(original_rocket_consumer);
    assert(exchange_requests==4u && rocket_calls==4u);
    rocket_replace_target=0;
    --identity_field[1][4].serial;

    uint16_t *pool=chain_state(TF1_DUEL_PLAYER_STATE_OFFSET+0x276Cu);
    pool[4u*3u+3u]=512u;
    rocket_node=0;
    *active=1u;
    tf1_onp_test_rocket_penalty(original_rocket_consumer);
    assert(exchange_requests==4u && rocket_calls==5u && !*active);
    pool[4u*3u+3u]=1u;
    *active=1u;
    tf1_onp_test_rocket_penalty(original_rocket_consumer);
    assert(exchange_requests==4u && rocket_calls==6u && !*active);

    pool[4u*3u+3u]=0u;
    rocket_node=4;
    packet[1]=0x304u;
    *active=1u;
    tf1_onp_test_rocket_penalty(original_rocket_consumer);
    assert(exchange_requests==4u && rocket_calls==7u && !*active);

    expected_wire_event=TF1_NATIVE_EVENT_AMAZONESS_BLOWPIPER_PENALTY_APPLIED;
    packet[1]=0x204u;
    packet[2]=5646u;
    rocket_node=5u;
    *active=1u;
    tf1_onp_test_rocket_penalty(original_rocket_consumer);
    assert(exchange_requests==6u && exchange_accepted==6u && rocket_calls==8u);

    packet[2]=5647u;
    rocket_node=6u;
    *active=1u;
    tf1_onp_test_rocket_penalty(original_rocket_consumer);
    assert(exchange_requests==6u && rocket_calls==9u && !*active);

    expected_wire_event=TF1_NATIVE_EVENT_EXARION_UNIVERSE_PENALTY_APPLIED;
    packet[2]=5452u;
    rocket_node=7u;
    *active=1u;
    tf1_onp_test_rocket_penalty(original_rocket_consumer);
    assert(exchange_requests==8u && exchange_accepted==8u && rocket_calls==10u);

    expected_wire_event=TF1_NATIVE_EVENT_BATTLE_ATK_PENALTY_APPLIED;
    packet[2]=5245u;
    rocket_node=8u;
    *active=1u;
    tf1_onp_test_rocket_penalty(original_rocket_consumer);
    assert(exchange_requests==8u && rocket_calls==11u);
    packet[1]=0x304u;
    rocket_node=9u;
    *active=1u;
    tf1_onp_test_rocket_penalty(original_rocket_consumer);
    assert(exchange_requests==10u && exchange_accepted==10u && rocket_calls==12u);

}

static unsigned token_notifications;
static int token_classification=1;
static int original_token_classifier(unsigned id) {
    assert(id==5115u);
    return token_classification;
}
static void original_token_notify(unsigned code,unsigned coordinates,unsigned id,unsigned serial) {
    assert(code==0x1Bu && coordinates==0x4009u && id==5115u);
    assert(serial==77u || serial==78u);
    ++token_notifications;
}
static void check_token_placed_observer(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *active=chain_state(0x10D8CCu),*phase=chain_state(0x10D8D0u);
    expected_wire_event=TF1_NATIVE_EVENT_TOKEN_PLACED;
    exchange_requests=exchange_accepted=0;
    packet[0]=0x8048u; packet[1]=0x4100u; packet[2]=5115u;
    *active=1u;
    *phase=0u;
    identity_field[1][2]=(Tf1FieldIdentity){.card_id=5115,.serial=77,.player=1,.position=2};
    tf1_onp_test_token_placed(original_token_notify,original_token_classifier,0x1Bu,0x4009u,5115u,77u);
    assert(exchange_requests==0u);
    identity_field[1][2].serial=78u;
    Tf1FieldIdentity saved=identity_field[1][4];
    identity_field[1][4]=(Tf1FieldIdentity){.card_id=5115,.serial=77,.player=1,.position=4};
    tf1_onp_test_token_placed(original_token_notify,original_token_classifier,0x1Bu,0x4009u,5115u,78u);
    assert(exchange_requests==0u);
    *phase=1u;
    tf1_onp_test_token_placed(original_token_notify,original_token_classifier,0x1Bu,0x4009u,5115u,77u);
    assert(exchange_requests==0u);
    *phase=0u;
    tf1_onp_test_token_placed(original_token_notify,original_token_classifier,0x1Bu,0x4009u,5115u,77u);
    assert(exchange_requests==1u && exchange_accepted==1u && token_notifications==4u);
    token_classification=0;
    tf1_onp_test_token_placed(original_token_notify,original_token_classifier,0x1Bu,0x4009u,5115u,77u);
    assert(exchange_requests==1u && exchange_accepted==1u && token_notifications==5u);
    identity_field[1][4]=saved;
    identity_field[1][2]=(Tf1FieldIdentity){0};
}

static unsigned token_remove_calls;
static int clear_token_slot;
static void original_token_remove(void) {
    ++token_remove_calls;
    if(clear_token_slot) identity_field[1][2]=(Tf1FieldIdentity){0};
}
static void check_token_removed_observer(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    *(uint32_t*)chain_state(0x10D8CCu)=1u;
    expected_wire_event=TF1_NATIVE_EVENT_TOKEN_REMOVED;
    exchange_requests=exchange_accepted=0;
    token_classification=1;
    packet[0]=0x8031u; packet[1]=2u; packet[2]=16u; packet[3]=77u;
    Tf1FieldIdentity token={.card_id=5115,.serial=77,.player=1,.position=2};
    identity_field[1][2]=token;
    tf1_onp_test_token_removed(original_token_remove,original_token_classifier);
    assert(exchange_requests==0u);
    clear_token_slot=1;
    packet[3]=78u;
    expected_removed_serial=77u;
    tf1_onp_test_token_removed(original_token_remove,original_token_classifier);
    assert(exchange_requests==2u && exchange_accepted==2u);
    packet[3]=77u;
    const uint16_t destinations[]={11u,14u,15u,16u};
    for(unsigned i=0;i<sizeof(destinations)/sizeof(destinations[0]);++i) {
        packet[2]=destinations[i];
        identity_field[1][2]=token;
        tf1_onp_test_token_removed(original_token_remove,original_token_classifier);
    }
    tf1_onp_test_token_removed(original_token_remove,original_token_classifier);
    assert(exchange_requests==10u && exchange_accepted==10u && token_remove_calls==7u);
}

static unsigned gy_departure_calls;
static uint32_t original_graveyard_remove(unsigned side,const uint32_t *source) {
    assert(side==1u && source);
    ++gy_departure_calls;
    uint32_t *entries=graveyard_state(side)+TF1_DUEL_GRAVEYARD_ARRAY_OFFSET/4;
    uint32_t *count=graveyard_state(side)+TF1_DUEL_GRAVEYARD_COUNT_OFFSET/4;
    for(unsigned i=*count;i>0u;--i) {
        if(entries[i-1u]!=*source) continue;
        memmove(&entries[i-1u],&entries[i],(*count-i)*sizeof(*entries));
        --*count;
        return 1u;
    }
    return 0u;
}
static uint32_t mock_hidden_remove(unsigned side,const uint32_t *descriptor,unsigned offset) {
    assert(side==1u && descriptor);
    uint32_t *count=graveyard_state(side)+offset/4;
    if(!*count || *descriptor!=6092u) return 0u;
    --*count;
    return 1u;
}
static uint32_t original_hand_remove(unsigned side,const uint32_t *descriptor) {
    return mock_hidden_remove(side,descriptor,TF1_DUEL_HAND_COUNT_OFFSET);
}
static uint32_t original_deck_remove(unsigned side,const uint32_t *descriptor) {
    return mock_hidden_remove(side,descriptor,TF1_DUEL_DECK_COUNT_OFFSET);
}
static uint32_t original_fusion_deck_remove(unsigned side,const uint32_t *descriptor) {
    return mock_hidden_remove(side,descriptor,TF1_DUEL_FUSION_DECK_COUNT_OFFSET);
}
static int banished_departure_visibility(unsigned side,unsigned zone,unsigned slot) {
    assert(side==1u && zone==TF1_ZONE_BANISHED && slot==0u);
    assert(graveyard_state(side)[TF1_DUEL_BANISHED_COUNT_OFFSET/4]==1u);
    return banned_public;
}
static uint32_t original_banished_remove(unsigned side,unsigned slot) {
    uint32_t *count=graveyard_state(side)+TF1_DUEL_BANISHED_COUNT_OFFSET/4;
    if(slot>=*count) return 0u;
    --*count;
    graveyard_state(side)[TF1_DUEL_BANISHED_ARRAY_OFFSET/4]=0u;
    return 1u;
}
static uint32_t original_draw_pop(unsigned player,unsigned slot,uint32_t *descriptor) {
    uint32_t *count=graveyard_state(player)+TF1_DUEL_DECK_COUNT_OFFSET/4;
    if(!*count || slot) return 0u;
    --*count;
    *descriptor=6092u;
    return 1u;
}
static uint32_t no_field_clear(void *record) {
    assert(record);
    return 17u;
}
static uint32_t original_field_clear(void *record) {
    assert(record==(char*)graveyard_state(1u)+TF1_DUEL_FIELD_CARD_ARRAY_OFFSET+
                   departing_field_slot*TF1_DUEL_FIELD_CARD_STRIDE);
    memset(record,0,TF1_DUEL_FIELD_CARD_STRIDE);
    identity_field[1][departing_field_slot]=(Tf1FieldIdentity){0};
    return 17u;
}
static uint32_t tribute_clear_noop(unsigned side,unsigned zone,unsigned index) {
    assert(side==1u && zone==2u && index==0u);
    return 17u;
}
static uint32_t tribute_clear_original(unsigned side,unsigned zone,unsigned index) {
    tribute_clear_noop(side,zone,index);
    return original_field_clear((char*)graveyard_state(side)+TF1_DUEL_FIELD_CARD_ARRAY_OFFSET+
                                (zone+index)*TF1_DUEL_FIELD_CARD_STRIDE);
}
static uint32_t tribute_hand_clear(unsigned side,unsigned zone,unsigned index) {
    assert(side==1u && zone==TF1_ZONE_HAND && index==0u);
    uint32_t *state=graveyard_state(side);
    state[TF1_DUEL_HAND_COUNT_OFFSET/4u]=0u;
    state[TF1_DUEL_HAND_ARRAY_OFFSET/4u]=0u;
    return 17u;
}
static uint32_t original_draw_request(unsigned command,unsigned aux,unsigned count,unsigned options) {
    uint32_t *queued=chain_state(0x10D8C8u);
    if(*queued<256u) {
        uint16_t *entry=chain_state(0x10D0C8u+8u*(*queued));
        entry[0]=(uint16_t)command;
        entry[1]=(uint16_t)aux;
        entry[2]=(uint16_t)count;
        entry[3]=(uint16_t)options;
        ++*queued;
    }
    return 17u;
}
static uint32_t original_tribute_hand_release(unsigned side,unsigned index,unsigned mode) {
    assert(side==1u && index==0u && mode<=1u);
    return tf1_onp_test_tribute_request(original_draw_request,0x8046u,11u,13u,91u);
}
static uint32_t original_normal_release(unsigned side,uint32_t mask) {
    assert(side==1u && mask==(1u<<18));
    return tf1_onp_test_tribute_request(original_draw_request,0x8046u,2u,14u,91u);
}
static uint32_t original_ritual_field_release(void *context,uint32_t mask) {
    assert(context==NULL);
    return original_normal_release(1u,mask);
}
static int tribute_commit_queue(uint32_t header,uint32_t serial,uint32_t payload) {
    unsigned code=tf1_observe_event_code((uint16_t)(((header>>25)&63u)<<6),payload);
    if(code==TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED || code==TF1_NATIVE_EVENT_FIELD_DEPARTURE_COMMITTED)
        return 0;
    return exchange_queue(header,serial,payload);
}
static void original_finish_draw(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    if(packet[2] && --packet[2]==0u)
        *(uint32_t*)chain_state(0x10D8CCu)=0u;
}
static void original_shortfall_consumer(void) {
    graveyard_state(1u)[TF1_DUEL_DRAW_SHORTFALL_OFFSET/4u]=1u;
    *(uint32_t*)chain_state(0x10D8CCu)=0u;
}
static unsigned corrupt_draw_redirect;
static void original_draw_redirect(unsigned side) {
    uint32_t *source=graveyard_state(side), *dest=graveyard_state(0u);
    --source[TF1_DUEL_DECK_COUNT_OFFSET/4u];
    unsigned slot=dest[TF1_DUEL_FUSION_DECK_COUNT_OFFSET/4u]++;
    dest[TF1_DUEL_FUSION_DECK_ARRAY_OFFSET/4u+slot]=
        source[TF1_DUEL_DECK_ARRAY_OFFSET/4u]^(corrupt_draw_redirect<<22);
}
static uint32_t counter_after;
static uint32_t *test_counter(void) {
    return graveyard_state(1u)+(TF1_DUEL_FIELD_CARD_ARRAY_OFFSET+
           2u*TF1_DUEL_FIELD_CARD_STRIDE+TF1_DUEL_FIELD_COUNTER_OFFSET)/4u;
}
static void original_counter_consumer(void) {
    *test_counter()=counter_after;
    *(uint32_t*)chain_state(0x10D8D0u)=1u;
}
static unsigned added_counter_records;
static void original_counter_record_consumer(void) {
    uint16_t *pool=(uint16_t*)((char*)graveyard_state(0u)+0x276Cu);
    pool[7]=added_counter_records ? 2u : 0u;
    for(unsigned i=0;i<added_counter_records;++i) {
        uint16_t *record=pool+4u*(i+2u);
        record[0]=((const uint16_t*)chain_state(0x10D0C0u))[3];
        record[1]=3u;
        record[3]=i+1u<added_counter_records ? (uint16_t)(i+3u) : 0u;
    }
    *(uint32_t*)chain_state(0x10D8D0u)=1u;
}
static void original_spell_trap_toggle(void) {
    public_chain_source=!public_chain_source;
}
static void original_spell_trap_replacement(void) {
    original_spell_trap_toggle();
    ++identity_field[1][5].serial;
}
static void original_spell_trap_busy(void) {}
static void original_relation_remove_miss(void) {
    *(uint32_t*)chain_state(0x10D8CCu)=0u;
}
static void original_relation_remove_commit(void) {
    uint16_t *head=(uint16_t*)((char*)graveyard_state(1u)+0x3Au+2u*TF1_DUEL_FIELD_CARD_STRIDE);
    *head=0u;
    original_relation_remove_miss();
}
static void original_relation_remove_replace(void) {
    original_relation_remove_commit();
    ++identity_field[1][2].serial;
}
static void original_cover_cleanup(unsigned side,unsigned slot) {
    assert(side==1u && slot==4u);
    original_relation_remove_commit();
}
static void original_defense_cleanup(void) {
    *position_word()=1u;
    original_relation_remove_commit();
}
static void original_counter_reset(unsigned side,unsigned slot) {
    assert(side==1u && slot==2u);
    *test_counter()=0u;
}
static void check_graveyard_departure_observer(void) {
    uint32_t *count=graveyard_state(1u)+TF1_DUEL_GRAVEYARD_COUNT_OFFSET/4;
    uint32_t *entries=graveyard_state(1u)+TF1_DUEL_GRAVEYARD_ARRAY_OFFSET/4;
    expected_wire_event=TF1_NATIVE_EVENT_GRAVEYARD_DEPARTURE;
    exchange_requests=exchange_accepted=0;
    *count=2u;
    entries[0]=6092u|(49u<<22)|(1u<<13);
    entries[1]=6092u|(38u<<22)|(1u<<13);
    const uint32_t missing=6092u|(51u<<22)|(1u<<13);
    assert(tf1_onp_test_graveyard_departure(original_graveyard_remove,1,&missing)==0u);
    assert(exchange_requests==0u && *count==2u);
    expected_gy_serial=99u;
    assert(tf1_onp_test_graveyard_departure(original_graveyard_remove,1,&entries[0])==1u);
    assert(exchange_requests==2u && exchange_accepted==2u && *count==1u && entries[0]==entries[1]);
    expected_gy_serial=77u;
    assert(tf1_onp_test_graveyard_departure(original_graveyard_remove,1,&entries[0])==1u);
    assert(exchange_requests==4u && exchange_accepted==4u && *count==0u);
    assert(tf1_onp_test_graveyard_departure(original_graveyard_remove,1,&entries[0])==0u);
    assert(exchange_requests==4u && gy_departure_calls==4u);
    uint32_t *deck_count=graveyard_state(1u)+TF1_DUEL_DECK_COUNT_OFFSET/4;
    expected_wire_event=TF1_NATIVE_EVENT_DECK_DEPARTURE;
    uint16_t wire=(uint16_t)((1u<<12)|(TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED<<6));
    assert(tf1_observe_event_code(wire,TF1_OBSERVE_DECK_DEPARTURE_TAG)==expected_wire_event);
    assert(tf1_observe_event_code(wire,TF1_OBSERVE_DECK_DEPARTURE_TAG|1u)!=expected_wire_event);
    const uint32_t present=6092u, absent=6092u|(1u<<22);
    *deck_count=1u;
    assert(tf1_onp_test_deck_departure(original_deck_remove,1,&absent)==0u);
    assert(exchange_requests==4u && *deck_count==1u);
    assert(tf1_onp_test_deck_departure(original_deck_remove,1,&present)==1u);
    assert(exchange_requests==6u && exchange_accepted==6u && *deck_count==0u);
    assert(tf1_onp_test_deck_departure(original_deck_remove,1,&present)==0u);
    assert(exchange_requests==6u);
    uint32_t *hand_count=graveyard_state(1u)+TF1_DUEL_HAND_COUNT_OFFSET/4;
    expected_wire_event=TF1_NATIVE_EVENT_HAND_DEPARTURE;
    assert(tf1_observe_event_code(wire,TF1_OBSERVE_HAND_DEPARTURE_TAG)==expected_wire_event);
    assert(tf1_observe_event_code(wire,TF1_OBSERVE_HAND_DEPARTURE_TAG|1u)!=expected_wire_event);
    *hand_count=1u;
    assert(tf1_onp_test_hand_departure(original_hand_remove,1,&absent)==0u);
    assert(exchange_requests==6u && *hand_count==1u);
    assert(tf1_onp_test_hand_departure(original_hand_remove,1,&present)==1u);
    assert(exchange_requests==8u && exchange_accepted==8u && *hand_count==0u);
    assert(tf1_onp_test_hand_departure(original_hand_remove,1,&present)==0u);
    assert(exchange_requests==8u);
    expected_wire_event=TF1_NATIVE_EVENT_DECK_DEPARTURE;
    *deck_count=2u;
    uint32_t popped=0;
    assert(tf1_onp_test_draw_deck_pop(original_draw_pop,1,0,&popped)==1u && popped==6092u);
    assert(tf1_onp_test_draw_deck_pop(original_draw_pop,1,0,&popped)==1u);
    assert(tf1_onp_test_draw_deck_pop(original_draw_pop,1,0,&popped)==0u);
    assert(exchange_requests==12u && exchange_accepted==12u && *deck_count==0u);
    assert(*hand_count==0u);
    uint32_t *fusion_count=graveyard_state(1u)+TF1_DUEL_FUSION_DECK_COUNT_OFFSET/4;
    expected_wire_event=TF1_NATIVE_EVENT_FUSION_DECK_DEPARTURE;
    assert(tf1_observe_event_code(wire,TF1_OBSERVE_FUSION_DECK_DEPARTURE_TAG|1u)!=expected_wire_event);
    *fusion_count=1u;
    assert(tf1_onp_test_fusion_deck_departure(original_fusion_deck_remove,1,&absent)==0u);
    assert(exchange_requests==12u && *fusion_count==1u);
    assert(tf1_onp_test_fusion_deck_departure(original_fusion_deck_remove,1,&present)==1u);
    assert(exchange_requests==14u && exchange_accepted==14u && *fusion_count==0u);
    assert(tf1_onp_test_fusion_deck_departure(original_fusion_deck_remove,1,&present)==0u);
    assert(exchange_requests==14u);
    uint32_t *banished_count=graveyard_state(1u)+TF1_DUEL_BANISHED_COUNT_OFFSET/4;
    expected_wire_event=TF1_NATIVE_EVENT_BANISHED_DEPARTURE;
    assert(tf1_observe_event_code(wire,TF1_OBSERVE_BANISHED_DEPARTURE_TAG|1u)!=expected_wire_event);
    for(banned_public=0;banned_public<=1;++banned_public) {
        *banished_count=1u;
        uint32_t descriptor=6092u|(38u<<22)|(1u<<13);
        graveyard_state(1u)[TF1_DUEL_BANISHED_ARRAY_OFFSET/4]=descriptor;
        assert(tf1_onp_test_banished_departure(original_banished_remove,banished_departure_visibility,1,1)==0u);
        assert(tf1_onp_test_banished_departure(original_banished_remove,banished_departure_visibility,1,0)==1u);
        assert(tf1_onp_test_banished_departure(original_banished_remove,banished_departure_visibility,1,0)==0u);
    }
    assert(exchange_requests==18u && exchange_accepted==18u);
    expected_wire_event=TF1_NATIVE_EVENT_FIELD_DEPARTURE_COMMITTED;
    void *record=(char*)graveyard_state(1u)+TF1_DUEL_FIELD_CARD_ARRAY_OFFSET+
                 5u*TF1_DUEL_FIELD_CARD_STRIDE;
    for(public_chain_source=0;public_chain_source<=1;++public_chain_source) {
        identity_field[1][5]=(Tf1FieldIdentity){.card_id=6092,.serial=77,.player=1,.position=5};
        *(uint32_t*)record=6092u;
        assert(tf1_onp_test_field_departure_commit(no_field_clear,record)==17u);
        assert(tf1_onp_test_field_departure_commit(original_field_clear,record)==17u);
        assert(tf1_onp_test_field_departure_commit(original_field_clear,record)==17u);
    }
    public_chain_source=0;
    assert(exchange_requests==22u && exchange_accepted==22u);
    departing_field_slot=2u;
    record=(char*)graveyard_state(1u)+TF1_DUEL_FIELD_CARD_ARRAY_OFFSET+
           departing_field_slot*TF1_DUEL_FIELD_CARD_STRIDE;
    identity_field[1][2]=(Tf1FieldIdentity){.card_id=6093,.serial=77,.player=1,.position=2};
    *(uint32_t*)record=6093u;
    assert(tf1_onp_test_field_departure_commit(original_field_clear,record)==17u);
    assert(exchange_requests==24u && exchange_accepted==24u);
    uint16_t *command=chain_state(0x10D0C0u);
    uint32_t *active=chain_state(0x10D8CCu);
    uint32_t *shortfall=graveyard_state(1u)+TF1_DUEL_DRAW_SHORTFALL_OFFSET/4u;
    expected_wire_event=TF1_NATIVE_EVENT_DRAW_SHORTFALL;
    *command=0x8054u;
    *active=1u;
    *shortfall=0u;
    tf1_onp_test_draw_shortfall(original_shortfall_consumer);
    assert(exchange_requests==24u);
    *command=0x8055u;
    command[2]=513u;
    *active=1u;
    *shortfall=0u;
    tf1_onp_test_draw_shortfall(original_shortfall_consumer);
    assert(exchange_requests==26u && exchange_accepted==26u && *active==0u);
    *active=1u;
    tf1_onp_test_draw_shortfall(original_shortfall_consumer);
    assert(exchange_requests==26u);
    expected_wire_event=TF1_NATIVE_EVENT_DRAW_REQUEST_ADMITTED;
    uint32_t *queued=chain_state(0x10D8C8u);
    expected_draw_count=1u;
    *queued=254u;
    assert(tf1_onp_test_draw_request(original_draw_request,0x8054u,1,1,0)==17u);
    assert(exchange_requests==26u && *queued==255u);
    assert(tf1_onp_test_draw_request(original_draw_request,0x8055u,1,1,0)==17u);
    assert(exchange_requests==28u && exchange_accepted==28u && *queued==256u);
    assert(tf1_onp_test_draw_request(original_draw_request,0x8055u,1,1,0)==17u);
    assert(exchange_requests==28u && *queued==256u);
    *queued=0u;
    expected_draw_count=5u;
    assert(tf1_onp_test_draw_request(original_draw_request,0x8055u,0,5,0)==17u);
    assert(exchange_requests==30u && exchange_accepted==30u && *queued==1u);
    assert(tf1_onp_test_draw_request(original_draw_request,0x8055u,0,0,0)==17u);
    assert(exchange_requests==30u && *queued==2u);
    *queued=0u;
    expected_wire_event=TF1_NATIVE_EVENT_DRAW_BATCH_COMPLETED;
    *command=0x8055u;
    *active=1u;
    *(uint32_t*)chain_state(0x10D8D0u)=2u;
    command[2]=2u;
    tf1_onp_test_draw_shortfall(original_finish_draw);
    assert(exchange_requests==30u && *active==1u && command[2]==1u);
    tf1_onp_test_draw_shortfall(original_finish_draw);
    assert(exchange_requests==32u && exchange_accepted==32u && *active==0u);
    tf1_onp_test_draw_shortfall(original_finish_draw);
    assert(exchange_requests==32u);
    expected_wire_event=TF1_NATIVE_EVENT_DRAW_REDIRECTED_TO_FUSION_DECK;
    *deck_count=2u;
    graveyard_state(1u)[TF1_DUEL_DECK_ARRAY_OFFSET/4u]=6092u|(38u<<22);
    graveyard_state(0u)[TF1_DUEL_FUSION_DECK_COUNT_OFFSET/4u]=0u;
    corrupt_draw_redirect=1u;
    tf1_onp_test_draw(original_draw_redirect,1u);
    assert(exchange_requests==32u);
    corrupt_draw_redirect=0u;
    tf1_onp_test_draw(original_draw_redirect,1u);
    assert(exchange_requests==34u && exchange_accepted==34u);
    expected_wire_event=TF1_NATIVE_EVENT_COUNTERS_CHANGED;
    identity_field[1][2]=(Tf1FieldIdentity){.card_id=6093,.serial=511,.player=1,.position=2};
    *command=0x803Cu;
    command[1]=2u; command[2]=9u; command[3]=0u;
    *active=1u;
    uint32_t *phase=chain_state(0x10D8D0u);
    *phase=0u;
    *test_counter()=2u;
    counter_after=4u;
    tf1_onp_test_counters_changed(original_counter_consumer);
    assert(exchange_requests==36u && exchange_accepted==36u);
    tf1_onp_test_counters_changed(original_counter_consumer);
    *phase=0u;
    tf1_onp_test_counters_changed(original_counter_consumer);
    assert(exchange_requests==36u);
    *phase=0u;
    command[3]=1u;
    counter_after=1u;
    tf1_onp_test_counters_changed(original_counter_consumer);
    assert(exchange_requests==38u && exchange_accepted==38u);
    uint16_t *head=(uint16_t*)((char*)graveyard_state(1u)+0x3Au+2u*TF1_DUEL_FIELD_CARD_STRIDE);
    uint16_t *pool=(uint16_t*)((char*)graveyard_state(0u)+0x276Cu);
    *head=1u;
    pool[4]=513u; pool[5]=1u; pool[7]=0u;
    command[3]=6800u;
    uint32_t counter_record_tag=TF1_OBSERVE_COUNTER_RECORD_EXACT_TAG;
    assert(tf1_observe_event_code(wire,counter_record_tag|513u)!=expected_wire_event);
    assert(tf1_observe_event_code(wire,counter_record_tag|0xFC01u)!=expected_wire_event);
    assert(tf1_observe_event_code(wire,counter_record_tag|0xFFFFu)==expected_wire_event);
    *phase=0u;
    added_counter_records=2u;
    tf1_onp_test_counters_changed(original_counter_record_consumer);
    *phase=0u;
    added_counter_records=0u;
    tf1_onp_test_counters_changed(original_counter_record_consumer);
    assert(exchange_requests==42u && exchange_accepted==42u);
    *phase=0u;
    pool[7]=1u; /* Malformed cycle may never be used to infer a change. */
    tf1_onp_test_counters_changed(original_counter_record_consumer);
    assert(exchange_requests==42u);
    *head=0u;
    expected_wire_event=TF1_NATIVE_EVENT_COUNTERS_CLEARED_ON_SET;
    *test_counter()=40000u;
    tf1_onp_test_counters_cleared_on_set(original_counter_reset,1u,2u);
    assert(exchange_requests==42u);
    covered_battle_buffer=1;
    *test_counter()=40000u;
    tf1_onp_test_counters_cleared_on_set(original_counter_reset,1u,2u);
    assert(exchange_requests==44u && exchange_accepted==44u);
    tf1_onp_test_counters_cleared_on_set(original_counter_reset,1u,2u);
    assert(exchange_requests==44u);
    covered_battle_buffer=0;
    identity_field[1][2]=(Tf1FieldIdentity){0};
    expected_wire_event=TF1_NATIVE_EVENT_SPELL_TRAP_FACE_CHANGED;
    identity_field[1][5]=(Tf1FieldIdentity){.card_id=6092,.serial=511,.player=1,.position=5};
    *command=0x8035u;
    command[1]=5u;
    *phase=2u;
    public_chain_source=0;
    tf1_onp_test_spell_trap_face(original_spell_trap_busy);
    assert(exchange_requests==44u);
    tf1_onp_test_spell_trap_face(original_spell_trap_toggle);
    assert(exchange_requests==46u && exchange_accepted==46u);
    tf1_onp_test_spell_trap_face(original_spell_trap_toggle);
    assert(exchange_requests==48u && exchange_accepted==48u);
    tf1_onp_test_spell_trap_face(original_spell_trap_replacement);
    assert(exchange_requests==48u);
    identity_field[1][2]=(Tf1FieldIdentity){.card_id=6093,.serial=511,.player=1,.position=2};
    expected_wire_event=TF1_NATIVE_EVENT_RELATION_REMOVED;
    expected_removed_relation_classes=2u;
    uint32_t relation_payload=TF1_OBSERVE_RELATION_REMOVED_TAG | 0x15u | (0x12u<<14);
    assert(tf1_observe_event_code(wire,relation_payload)!=expected_wire_event);
    assert(tf1_observe_event_code(wire,relation_payload|0x20u)==expected_wire_event);
    assert(tf1_observe_event_code(wire,relation_payload|0xA0u)!=expected_wire_event);
    identity_field[1][5].serial=77u;
    *command=0x8037u;
    command[1]=0xA02u; command[2]=0x501u; command[3]=1u;
    pool[4]=0x501u; pool[5]=11u; pool[7]=0u;
    *head=1u; *active=1u;
    tf1_onp_test_relation_removed(original_relation_remove_miss);
    assert(exchange_requests==48u);
    *active=1u;
    tf1_onp_test_relation_removed(original_relation_remove_commit);
    assert(exchange_requests==50u && exchange_accepted==50u);
    *active=1u;
    tf1_onp_test_relation_removed(original_relation_remove_commit);
    assert(exchange_requests==50u);
    *active=1u; *head=1u;
    tf1_onp_test_relation_removed(original_relation_remove_replace);
    assert(exchange_requests==50u);
    *active=1u; *head=1u; pool[5]=7u;
    tf1_onp_test_relation_removed(original_relation_remove_commit);
    assert(exchange_requests==50u);
    identity_field[1][2].serial=91u;
    identity_field[1][5]=(Tf1FieldIdentity){0};
    *active=1u; *head=1u; pool[5]=10u;
    expected_removed_relation_classes=1u;
    tf1_onp_test_relation_removed(original_relation_remove_commit);
    assert(exchange_requests==52u && exchange_accepted==52u);
    Tf1FieldIdentity previous_source_slot=identity_field[1][4];
    identity_field[1][4]=(Tf1FieldIdentity){.card_id=6092,.serial=77,.player=1,.position=4};
    covered_position_subject=1;
    *head=1u; pool[4]=0x401u; pool[7]=2u;
    pool[8]=0x401u; pool[9]=11u; pool[11]=0u;
    expected_removed_relation_classes=3u;
    tf1_onp_test_counters_cleared_on_set(original_cover_cleanup,1u,4u);
    assert(exchange_requests==53u && exchange_accepted==53u);
    tf1_onp_test_counters_cleared_on_set(original_cover_cleanup,1u,4u);
    assert(exchange_requests==53u);
    covered_position_subject=0;
    *command=0x8034u; command[1]=4u; command[2]=0u;
    *phase=2u; *position_word()=0u;
    *head=1u;
    tf1_onp_test_position(original_defense_cleanup);
    assert(exchange_requests==54u && exchange_accepted==54u);
    tf1_onp_test_position(original_defense_cleanup);
    assert(exchange_requests==54u);
    identity_field[1][4]=previous_source_slot;
    expected_wire_event=TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED;
    *queued=256u;
    assert(tf1_onp_test_tribute_request(original_draw_request,0x8046u,2u,14u,91u)==17u);
    assert(exchange_requests==54u);
    *queued=0u;
    assert(tf1_onp_test_tribute_request(original_draw_request,0x8046u,2u,14u,90u)==17u);
    assert(exchange_requests==54u && *queued==1u);
    assert(tf1_onp_test_tribute_request(original_draw_request,0x8046u,2u,14u,91u)==17u);
    assert(exchange_requests==56u && exchange_accepted==56u);
    covered_battle_buffer=expected_tribute_covered=expected_tribute_normal=1;
    assert(tf1_onp_test_normal_tribute_origin(original_normal_release,1u,1u<<18)==17u);
    assert(exchange_requests==58u && exchange_accepted==58u);
    covered_battle_buffer=expected_tribute_covered=expected_tribute_normal=0;
    expected_wire_event=TF1_NATIVE_EVENT_TRIBUTE_COMMITTED;
    tf1_onp_test_bind_extended(observer_original,tribute_commit_queue);
    *(uint32_t*)chain_state(0x111CF4u)=1u;
    *(uint32_t*)chain_state(0x111C7Cu)=0u;
    *active=1u;
    for(unsigned marked_first=0;marked_first<2u;++marked_first) {
        tf1_onp_test_tribute_provenance_enable();
        *queued=0u;
        identity_field[1][2]=(Tf1FieldIdentity){.card_id=6093,.serial=91,.player=1,.position=2};
        *(uint32_t*)record=6093u;
        if(!marked_first) original_draw_request(0x8046u,2u,14u,91u);
        assert(tf1_onp_test_normal_tribute_origin(original_normal_release,1u,1u<<18)==17u);
        if(marked_first) original_draw_request(0x8046u,2u,14u,91u);
        command[0]=0x8046u; command[1]=2u; command[2]=14u; command[3]=91u;
        tf1_onp_test_tribute_promoted(2u,command);
        assert(tf1_onp_test_tribute_clear(tribute_clear_noop,1u,2u,0u)==17u);
        assert(exchange_requests==58u);
        assert(tf1_onp_test_tribute_clear(tribute_clear_original,1u,2u,0u)==17u);
        tf1_onp_test_tribute_promoted(1u,command);
        assert(tf1_onp_test_tribute_clear(tribute_clear_original,1u,2u,0u)==17u);
        assert(exchange_requests==58u+2u*marked_first && exchange_accepted==exchange_requests);
    }
    tf1_onp_test_tribute_provenance_enable();
    *queued=0u;
    identity_field[1][2]=(Tf1FieldIdentity){.card_id=6093,.serial=91,.player=1,.position=2};
    *(uint32_t*)record=6093u;
    assert(tf1_onp_test_tribute_request(original_draw_request,0x8046u,2u,14u,91u)==17u);
    tf1_onp_test_tribute_promoted(1u,command);
    assert(tf1_onp_test_field_departure_commit(original_field_clear,record)==17u);
    assert(exchange_requests==60u && exchange_accepted==60u);
    tf1_onp_test_tribute_provenance_enable();
    tf1_onp_test_bind_extended(observer_original,exchange_queue);
    uint32_t *hand_state=graveyard_state(1u);
    hand_state[TF1_DUEL_HAND_COUNT_OFFSET/4u]=1u;
    hand_state[TF1_DUEL_HAND_ARRAY_OFFSET/4u]=6093u|(45u<<22)|(1u<<13);
    expected_wire_event=TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED;
    *queued=0u;
    assert(tf1_onp_test_ritual_hand_origin(original_tribute_hand_release,1u,0u,1u)==17u);
    assert(exchange_requests==62u && exchange_accepted==62u);
    command[1]=11u; command[2]=13u;
    tf1_onp_test_tribute_promoted(1u,command);
    expected_wire_event=TF1_NATIVE_EVENT_TRIBUTE_COMMITTED;
    assert(tf1_onp_test_tribute_clear(tribute_hand_clear,1u,11u,0u)==17u);
    assert(exchange_requests==64u && exchange_accepted==64u);
    assert(tf1_onp_test_tribute_clear(tribute_hand_clear,1u,11u,0u)==17u);
    assert(exchange_requests==64u);
    tf1_onp_test_tribute_provenance_enable();
    *queued=0u;
    *(uint32_t*)record=6093u;
    identity_field[1][2]=(Tf1FieldIdentity){.card_id=6093,.serial=91,.player=1,.position=2};
    expected_wire_event=TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED;
    expected_tribute_ritual=1;
    assert(tf1_onp_test_ritual_field_origin(original_ritual_field_release,NULL,1u<<18)==17u);
    assert(exchange_requests==66u && exchange_accepted==66u);
    expected_tribute_ritual=0;
    command[1]=2u; command[2]=14u;
    tf1_onp_test_tribute_promoted(1u,command);
    expected_wire_event=TF1_NATIVE_EVENT_TRIBUTE_COMMITTED;
    assert(tf1_onp_test_tribute_clear(tribute_clear_original,1u,2u,0u)==17u);
    assert(exchange_requests==68u && exchange_accepted==68u);
    tf1_onp_test_tribute_provenance_enable();
    *queued=0u;
    *(uint32_t*)record=6093u;
    identity_field[1][2]=(Tf1FieldIdentity){.card_id=6093,.serial=91,.player=1,.position=2};
    expected_wire_event=TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED;
    expected_tribute_valkyrion=1;
    assert(tf1_onp_test_valkyrion_field_origin(original_normal_release,1u,1u<<18)==17u);
    assert(exchange_requests==70u && exchange_accepted==70u);
    expected_tribute_valkyrion=0;
    tf1_onp_test_tribute_promoted(1u,command);
    expected_wire_event=TF1_NATIVE_EVENT_TRIBUTE_COMMITTED;
    assert(tf1_onp_test_tribute_clear(tribute_clear_original,1u,2u,0u)==17u);
    assert(exchange_requests==72u && exchange_accepted==72u);
    tf1_onp_test_tribute_provenance_enable();
    *queued=0u;
    hand_state[TF1_DUEL_HAND_COUNT_OFFSET/4u]=1u;
    hand_state[TF1_DUEL_HAND_ARRAY_OFFSET/4u]=6093u|(45u<<22)|(1u<<13);
    expected_wire_event=TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED;
    assert(tf1_onp_test_valkyrion_hand_origin(original_tribute_hand_release,1u,0u,0u)==17u);
    assert(exchange_requests==74u && exchange_accepted==74u);
    command[1]=11u; command[2]=13u;
    tf1_onp_test_tribute_promoted(1u,command);
    expected_wire_event=TF1_NATIVE_EVENT_TRIBUTE_COMMITTED;
    assert(tf1_onp_test_tribute_clear(tribute_hand_clear,1u,11u,0u)==17u);
    assert(exchange_requests==76u && exchange_accepted==76u);
    tf1_onp_test_tribute_provenance_enable();
    *queued=0u;
    public_chain_source=0;
    identity_field[1][2]=(Tf1FieldIdentity){0};
    identity_field[1][5]=(Tf1FieldIdentity){0};
}

static void original_turn_cleanup(void) {
    for(unsigned side=0;side<2u;++side)
        graveyard_state(side)[0x11C/4]&=0xFFFFu;
    *(uint32_t*)chain_state(0x10D8CCu)=0u;
}
static void check_turn_skip_clear_observer(void) {
    uint16_t *packet=chain_state(0x10D0C0u);
    uint32_t *work=chain_state(0x10D8CCu);
    uint32_t *scheduler=chain_state(0x111C8Cu);
    uint32_t *stage=chain_state(0x111C90u);
    *(uint32_t*)chain_state(0x111C60u)=1u;
    expected_wire_event=TF1_NATIVE_EVENT_TURN_SKIP_CLEARED;
    exchange_requests=exchange_accepted=0;
    *scheduler=5u; *stage=1u;
    packet[0]=0x8003u;
    graveyard_state(0u)[0x11C/4]=1u<<24;
    graveyard_state(1u)[0x11C/4]=0u;
    *work=1u;
    tf1_onp_test_turn_skip_clear(original_turn_cleanup);
    assert(exchange_requests==0u);
    graveyard_state(1u)[0x11C/4]=1u<<24;
    *work=1u;
    tf1_onp_test_turn_skip_clear(original_turn_cleanup);
    assert(exchange_requests==2u && exchange_accepted==2u);
    *work=1u;
    tf1_onp_test_turn_skip_clear(original_turn_cleanup);
    assert(exchange_requests==2u);
}
static void check_draw_end_observer(void) {
    uint32_t *stage=chain_state(0x111C90u);
    *(uint32_t*)chain_state(0x111C60u)=1u;
    expected_wire_event=TF1_NATIVE_EVENT_DRAW_PHASE_ENDED;
    exchange_requests=exchange_accepted=0;
    *stage=0u;
    assert(tf1_onp_test_draw_end(original_standby_done)==1);
    assert(exchange_requests==0u);
    *stage=8u;
    standby_next=7u;
    assert(tf1_onp_test_draw_end(original_standby_advance)==0);
    assert(exchange_requests==0u);
    *stage=8u;
    standby_next=9u;
    assert(tf1_onp_test_draw_end(original_standby_advance)==0);
    assert(exchange_requests==0u);
    assert(tf1_onp_test_draw_end(original_standby_done)==1);
    assert(exchange_requests==2u && exchange_accepted==2u);
}
static int original_end_wait(void) {return 0;}
static void check_end_phase_end_observer(void) {
    uint32_t *stage=chain_state(0x111C90u);
    *(uint32_t*)chain_state(0x111C60u)=1u;
    expected_wire_event=TF1_NATIVE_EVENT_END_PHASE_ENDED;
    exchange_requests=exchange_accepted=0;
    *stage=20u;
    standby_next=21u;
    assert(tf1_onp_test_end_skip(original_standby_advance)==0);
    assert(*stage==21u && exchange_requests==0u);
    assert(tf1_onp_test_end_skip(original_end_wait)==0);
    assert(exchange_requests==0u);
    assert(tf1_onp_test_end_skip(original_standby_done)==1);
    assert(exchange_requests==2u && exchange_accepted==2u);
}
static void check_main_sequence_end_observer(void) {
    uint32_t *stage=chain_state(0x111C90u);
    uint32_t *phase=chain_state(0x111C6Cu);
    *(uint32_t*)chain_state(0x111C60u)=1u;
    expected_wire_event=TF1_NATIVE_EVENT_MAIN_SEQUENCE_ENDED;
    exchange_requests=exchange_accepted=0;
    *stage=30u;
    *phase=0u;
    assert(tf1_onp_test_main1_skip(original_standby_done)==1);
    assert(exchange_requests==0u);
    *phase=2u;
    assert(tf1_onp_test_main1_skip(original_end_wait)==0);
    assert(exchange_requests==0u);
    assert(tf1_onp_test_main1_skip(original_standby_done)==1);
    assert(exchange_requests==2u && exchange_accepted==0u);
    *phase=4u;
    assert(tf1_onp_test_main1_skip(original_standby_done)==1);
    assert(exchange_requests==4u && exchange_accepted==2u);
}
int main(int argc,char **argv) {
    char path[512];Tf1LuaRuntimeReply r;int status;
    assert(argc==3);
    check_subscription_boundaries();
    tf1_manifest_test_reset();assert(tf1_manifest_scan_once(argv[1])==1);
    assert(tf1_lua_start()==0);
    snprintf(path,sizeof(path),"%s/hero-avian/effect.lua",argv[1]);
    status=tf1_lua_load_card(6310,path);
    if(atoi(argv[2])<0) {
        assert(status<0);assert(tf1_lua_loaded_count()==0);
        assert(tf1_lua_native_program_count()==0);tf1_lua_stop();return 0;
    }
    if (atoi(argv[2]) >= 128) {
        unsigned code = (unsigned)atoi(argv[2]) - 128u;
        assert(status == 1 && tf1_lua_loaded_count() == 1);
        assert(tf1_lua_native_program_count() == 1);
        const Tf1LuaNativeProgram *plan = tf1_lua_native_program_find(6310);
        assert(plan && plan->group == TF1_EFFECT_GROUP_FACEUP_MANUAL);
        for (unsigned event = 1; event < TF1_LUA_EVENT_CAPACITY; ++event)
            assert(tf1_lua_native_has_exact_event(plan, event) == (event == code));
        tf1_mtp_prepare();
        assert(tf1_mtp_count() == 1 && tf1_mtp_has_event(6310, code));
        tf1_lua_stop();
        return 0;
    }
    if (atoi(argv[2]) >= 3) {
        const int mixed = atoi(argv[2]) == 3;
        assert(status == 1 && tf1_lua_loaded_count() == 1);
        assert(tf1_lua_native_program_count() == (unsigned)mixed);
        if (mixed)
            assert(tf1_lua_native_program_find(6310)->event_mask == TF1_LUA_EVENT_MASK_NORMAL);
        g_tf1_duel_text_addr = (uint32_t)(uintptr_t)original_module_mock;
        *(uint32_t *)chain_state(0x111C88) = 3u;
        *(uint32_t *)chain_state(0x111C74) = 2u;
        *(uint32_t *)chain_state(0x10C2A4) = 2u;
        *(uint32_t *)chain_state(0x10C2A8) = 2u;
        *(uint32_t *)chain_state(0x10E518 + 0xFAC) = 2u;
        for (unsigned duel = 0; duel < 2; ++duel) {
            tf1_lua_duel_begin(0x09000000);
            tf1_lua_duel_result_tick(original_module_mock, sizeof(original_module_mock));
            tf1_lua_duel_result_tick(original_module_mock, sizeof(original_module_mock));
            tf1_lua_duel_end();
        }
        tf1_lua_stop();
        return 0;
    }
    assert(status==1 && tf1_lua_loaded_count()==1 && tf1_lua_native_program_count()==1);
    assert(tf1_lua_load_card(6310,path)==-2);
    assert(tf1_lua_native_program_find(6310)->event_mask==
        (TF1_LUA_EVENT_MASK_NORMAL|TF1_LUA_EVENT_MASK_FLIP|TF1_LUA_EVENT_MASK_SPECIAL|tf1_lua_native_event_bit(0x24)|tf1_lua_native_event_bit(TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED)));
    uint64_t expected_extended=UINT64_C(274875809791) |
        (tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_SPELL_TRAP_FACE_CHANGED) |
         tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_RELATION_REMOVED) |
         tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_TRIBUTE_REQUEST_ADMITTED) |
         tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_TRIBUTE_COMMITTED) |
         tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_BATTLE_CLEANUP_COMPLETED)|
         tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_OFF_FIELD_EFFECT_REQUEST_ADMITTED) |
         tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_BATTLE_DAMAGE_CANCELLED) |
         tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_LP_ASSIGNED) |
         tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_FIELD_MONSTERS_SHUFFLED) |
         tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_SOURCE_ZONE_REORDERED) |
         tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_DECKS_REVERSED) |
         tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_COINS_TOSSED) |
         tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_DIE_ROLLED) |
         tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_HAND_CARD_REVEAL_REQUESTED) |
         tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_FIELD_CARD_ID_CHANGED) |
         tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_OFF_FIELD_CARD_ID_CHANGED) |
         tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_BATTLE_BUFFER_CARD_ID_CHANGED) |
         tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_CARD_DESCRIPTOR_ID_CLEARED) |
         tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_BATTLE_STATE_FLAG_CHANGED) |
         tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_FIELD_ENVIRONMENT_CHANGED));
    if(atoi(argv[2])==2)
        expected_extended&=~(tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_ROCKET_WARRIOR_PENALTY_APPLIED) |
                             tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_AMAZONESS_BLOWPIPER_PENALTY_APPLIED) |
                             tf1_lua_logical_event_bit(TF1_NATIVE_EVENT_BATTLE_ATK_PENALTY_APPLIED));
    assert(tf1_lua_native_program_find(6310)->extended_event_mask==expected_extended);
    tf1_mtp_prepare();assert(tf1_mtp_count()==1);
    assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);
    assert(g_tf1_custom_group_count[1]==1 && g_tf1_custom_group_count[3]==0);
    tf1_lua_duel_begin(0x09000000);active=1;
    assert(!pthread_create(&worker_thread,NULL,worker,NULL));
    assert(query(6,TF1_LUA_RUNTIME_CHECK,&r)==1 && r.condition_ok);
    assert(query(6,TF1_LUA_RUNTIME_RESOLVE,&r)==1 && r.count==1 && r.operations[0].argument==111);
    assert(query(7,TF1_LUA_RUNTIME_CHECK,&r)==1 && r.condition_ok);
    assert(query(7,TF1_LUA_RUNTIME_RESOLVE,&r)==1 && r.count==1 && r.operations[0].argument==222);
    assert(query(0x24,TF1_LUA_RUNTIME_CHECK,&r)==1 && r.condition_ok);
    assert(query(TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED,TF1_LUA_RUNTIME_CHECK,&r)==1 && r.condition_ok);
    assert(query(0x24,TF1_LUA_RUNTIME_RESOLVE,&r)==1 && !r.count);
    assert(query(0x24,TF1_LUA_RUNTIME_CHECK,&r)==1 && !r.condition_ok);
    assert(query(TF1_NATIVE_EVENT_HAND_VISIBILITY_CHANGED,TF1_LUA_RUNTIME_CHECK,&r)==1 && !r.condition_ok);
    assert(query(5,TF1_LUA_RUNTIME_CHECK,&r)==1 && !r.condition_ok && !r.count);
    memset(&r,0,sizeof(r));
    assert(query(8,TF1_LUA_RUNTIME_RESOLVE,&r)==1 && r.count==0); /* emitted command rolled back */
    assert(query(8,TF1_LUA_RUNTIME_CHECK,&r)==1 && !r.condition_ok); /* only this trigger disabled */
    assert(query(6,TF1_LUA_RUNTIME_RESOLVE,&r)==1 && r.count==1 && r.operations[0].argument==111);
    tf1_mtp_set_ready(1);
    Tf1EffectContext exchange={0};
    exchange.card_id=6310u;
    exchange.source_event=(uint16_t)((1u<<12)|(0x3Fu<<6));
    exchange.event_payload=TF1_OBSERVE_EXCHANGE_TAG|512u;
    assert(tf1_mtp_check(&exchange,0)==1);
    check_exchange_observer();
    check_deck_graveyard_observer();
    check_lp_paid_observer();
    check_battle_damage_cancelled();
    check_lp_assigned();
    check_field_shuffle();
    check_source_reorder();
    check_decks_reversed();
    check_random_results();
    check_card_reveal_observer();
    check_hand_card_reveal_observer();
    check_field_id_observer();
    check_off_field_id_observer();
    check_battle_buffer_id_observer();
    check_descriptor_clear_observer();
    check_battle_state_flag_observer();
    check_field_environment_observer();
    check_attack_target_observer();
    check_draw_skip_observer();
    check_standby_skip_observer();
    check_draw_end_observer();
    check_main1_skip_observer();
    check_main_sequence_end_observer();
    check_end_skip_observer();
    check_end_phase_end_observer();
    check_turn_skip_observer();
    check_rocket_penalty_observer();
    check_token_placed_observer();
    check_token_removed_observer();
    check_graveyard_departure_observer();
    check_turn_skip_clear_observer();
    check_battle_cleanup_observer();
    check_off_field_effect_observer();
    exchange.event_payload|=0x00800000u;
    assert(tf1_mtp_check(&exchange,0)==0);
    active=0;assert(!pthread_join(worker_thread,NULL));
    tf1_lua_duel_end();tf1_lua_duel_begin(0x09000000);active=1;
    assert(!pthread_create(&worker_thread,NULL,worker,NULL));
    assert(query(8,TF1_LUA_RUNTIME_CHECK,&r)==1 && r.condition_ok); /* duel reset */
    active=0;assert(!pthread_join(worker_thread,NULL));tf1_lua_stop();
    puts("PASS multi-effect: separate files, one G1, exact dispatch, rollback, sibling isolation, duel reset");
    return 0;
}
