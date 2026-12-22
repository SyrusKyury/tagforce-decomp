/* Host-only contract tests of explicit Lua selection -> native slot1/4 -> CardRef. */
#include "tf1_lua_engine.h"
#include "tf1_lua_native.h"
#include "tf1_registry.h"
#include "tf1_api.h"
#include "tf1_relations.h"
#include "tf1_dynamic_cards.h"
#include "tf1_fusion_trigger_probe.h"
#include "tf1_normal_trigger_probe.h"
#include "tf1_multi_trigger_probe.h"
#include "tf1_flip_trigger_probe.h"
#include "tf1_standby_trigger_probe.h"
#include "tf1_end_phase_trigger_probe.h"
#include "tf1_normal_observe.h"
#include "tf1_card_manifest.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
void tf1_ftp_bridge(void) {}
void tf1_ntp_bridge(void) {} /* Host-only stub for production MIPS bridge. */
void tf1_flp_bridge(void) {}
void tf1_stb_bridge(void) {}
void tf1_end_bridge(void) {}
volatile uint32_t g_tf1_duel_text_addr=0; /* host-only native collector address */
static volatile int active;
static uint32_t original_module_mock[0xC0000/4];
static pthread_t worker_thread;
static int lp[2]={5000,3500};
static uint16_t field_serial=321;
static int simulate_identity_field=0;
static Tf1FieldIdentity identity_field[2][5];
static unsigned native_collector_calls,native_observer_requests,native_observer_accepted;
static unsigned native_special_original_calls;
static int monster_atk=2500;
static int monster_face_up=1;
static uint16_t selected_serial;
static unsigned destroyed, bounced, native_calls, pays;
static int allow_native=1;
static void *worker(void *arg) { (void)arg;while(active) {tf1_lua_runtime_worker_tick();usleep(1000);}return NULL; }
int tf1_lua_collect_monster_snapshot(Tf1EffectContext *c,Tf1LuaRuntimeSnapshot *s) {
    Tf1LuaMonsterSnapshot *m; (void)c;
    /* A vacant board must be genuinely vacant in the Lua snapshot. */
    if (!field_serial) {s->monster_count=0;return 1;}
    s->monster_count=1; m=&s->monsters[0];
    m->player=(uint8_t)s->opponent;m->position=0;m->serial=field_serial;
    m->face_up=(uint8_t)monster_face_up;m->available=1;m->id=777;m->atk=monster_atk;m->def=1800;
    return 1;
}
Tf1Status tf1_capture_field_identity(int player,int position,Tf1FieldIdentity *out) {
    if(simulate_identity_field) {
        if(!out || player<0 || player>1 || position<0 || position>=5 ||
           !identity_field[player][position].card_id)return TF1_STATUS_TARGET_UNAVAILABLE;
        *out=identity_field[player][position];return TF1_STATUS_OK;
    }
    if (!out || player!=1 || position!=0 || !field_serial) return TF1_STATUS_TARGET_UNAVAILABLE;
    memset(out,0,sizeof(*out));out->serial=field_serial;out->card_id=777;out->player=1;out->position=0;
    return TF1_STATUS_OK;
}
uint16_t get_field_card_id(int p,int pos) {
    if(simulate_identity_field) return (p>=0&&p<=1&&pos>=0&&pos<5) ? identity_field[p][pos].card_id : 0;
    return p==1 && pos==0 && field_serial ? 777u : 0u;
}
Tf1FaceState get_field_face_state(int p,int pos) {
    return get_field_card_id(p,pos) ? TF1_FACE_STATE_UP : TF1_FACE_STATE_UNKNOWN;
}
Tf1Status tf1_capture_effect_source_identity(const Tf1EffectContext *c,Tf1FieldIdentity *out) {
    unsigned player=(unsigned)c->source_event&1u, pos=(c->source_event>>1)&31u;
    if(tf1_capture_field_identity((int)player,(int)pos,out)!=TF1_STATUS_OK)return TF1_STATUS_TARGET_UNAVAILABLE;
    return out->card_id==c->card_id && out->serial==((c->runtime_flags>>6)&511u)
        ? TF1_STATUS_OK : TF1_STATUS_TARGET_UNAVAILABLE;
}
static void observer_original(int p,int pos) {(void)p;(void)pos;native_collector_calls++;}
static int observer_queue(uint32_t request,uint32_t owner_serial,uint32_t actor_payload) {
    Tf1EffectContext c={0};
    unsigned id=request&0xffffu,owner=(request>>31)&1u,pos=(request>>16)&31u;
    unsigned actor_id,actor_p,actor_serial;
    {unsigned code=(request>>25)&63u;
     assert(code==6u || code==7u || code==8u);
     assert((request&0x00200000u)!=0);
     if(code==8u && !tf1_observe_unpack(actor_payload,NULL,NULL,NULL)) {
         if(id==777u) {
             assert(actor_payload==0x1234u && owner_serial==333u);
             ++native_special_original_calls;return 1;
         }
         if(id==6313u && actor_payload==0x1234u) {
             Tf1EffectContext own={0};
             own.card_id=6313u;
             own.source_event=(uint16_t)((1u<<12)|(8u<<6)|owner|(pos<<1));
             own.runtime_flags=(uint16_t)(owner_serial<<6);
             assert(tf1_mtp_check(&own,0)==1);
             assert(tf1_mtp_resolve(&own,NULL)==0);
             ++native_special_original_calls;return 1;
         }
         return 0; /* original native queue may reject invalid payloads */
     }
    }
    assert(tf1_observe_unpack(actor_payload,&actor_id,&actor_p,&actor_serial));
    assert(actor_id && actor_p<=1 && actor_serial<=511 && pos<5);
    assert(identity_field[owner][pos].card_id==id);
    assert(identity_field[owner][pos].serial==owner_serial);
    c.card_id=(uint16_t)id;
    c.source_event=(uint16_t)((1u<<12)|(((request>>25)&63u)<<6)|owner|(pos<<1));
    c.runtime_flags=(uint16_t)(owner_serial<<6);
    c.event_payload=actor_payload;
    ++native_observer_requests;
    if(!tf1_mtp_check(&c,0))return 0;
    ++native_observer_accepted;
    assert(tf1_mtp_resolve(&c,NULL)==0);
    return 1;
}
int condition_is_targetable_monster(Tf1EffectContext *c,int p,int pos) {(void)c;return allow_native && p==1 && pos==0 && field_serial!=0;}
int select_target(Tf1EffectContext *c,Tf1EffectContext *prev) {
    (void)prev; ++native_calls;
    c->cardref_count=1;c->operand_count=1;
    selected_serial=field_serial; /* vanilla A2EAC stores the physical identity */
    return 1;
}
Tf1Status get_selected_target(Tf1EffectContext *c,unsigned index,Tf1Target *out) {
    if(!c || !out || index!=0 || c->cardref_count!=1 || !field_serial ||
       field_serial!=selected_serial) return TF1_STATUS_TARGET_UNAVAILABLE;
    out->player=1;out->position=0;return TF1_STATUS_OK;
}
Tf1Status effect_destroy(Tf1EffectContext *c,Tf1Target t) {
    (void)c; assert(t.player==1 && t.position==0);++destroyed;return TF1_STATUS_OK;
}
Tf1Status effect_return_to_hand(Tf1EffectContext *c,Tf1Target t) {
    (void)c; assert(t.player==1 && t.position==0);++bounced;return TF1_STATUS_OK;
}
int get_effect_controller(const Tf1EffectContext *c){return c->source_event&1u;}
int get_effect_opponent(const Tf1EffectContext *c){return get_effect_controller(c)^1;}
int get_lifepoints(int p){return lp[p];}
Tf1Status effect_gain_lifepoints_for_player(int p,unsigned n){lp[p]+=(int)n;return TF1_STATUS_OK;}
Tf1Status effect_draw_for_player(int p,unsigned n){(void)p;(void)n;return TF1_STATUS_OK;}
Tf1Status effect_gain_lifepoints(Tf1EffectContext *c,unsigned n){return effect_gain_lifepoints_for_player(get_effect_controller(c),n);}
Tf1Status effect_draw(Tf1EffectContext *c,unsigned n){return effect_draw_for_player(get_effect_controller(c),n);}
int tf1_spell_cost_is_feasible(const Tf1EffectContext *c,const Tf1SpellCost *cost){return cost && cost->kind==TF1_SPELL_COST_LIFEPOINTS && lp[get_effect_controller(c)]>(int)cost->amount;}
int tf1_spell_prepare_cost(Tf1EffectContext *c,const Tf1SpellCost *cost){if (!tf1_spell_cost_is_feasible(c,cost))return 0; lp[get_effect_controller(c)]-=(int)cost->amount; ++pays;return 1;}

/* TOML discovery fixture: no linked per-card C objects, exactly as on PSP. */
static Tf1NewCard custom_spell={.card_id=6830,.properties={.kind=13}};
static Tf1NewCard custom_monster={.card_id=6831,.properties={.kind=1}};
static Tf1NewCard custom_normal={.card_id=6832,.properties={.kind=0}};
static Tf1NewCard custom_fusion={.card_id=6833,.properties={.kind=3}};
static Tf1NewCard custom_fusion_on={.card_id=6834,.properties={.kind=1}};
static Tf1NewCard custom_effect_invalid={.card_id=6835,.properties={.kind=0}};
static Tf1NewCard custom_subscribed={.card_id=6836,.properties={.kind=1}};
static Tf1NewCard custom_flip={.card_id=6839,.properties={.kind=1}};
const Tf1NewCard *tf1_dynamic_find(uint16_t id) {
    if(id==6830) return &custom_spell;
    if(id==6831) return &custom_monster;
    if(id==6832) return &custom_normal;
    if(id==6833) return &custom_fusion;
    if(id==6834) return &custom_fusion_on;
    if(id==6835) return &custom_effect_invalid;
    if(id==6836) return &custom_subscribed;
    if(id==6839) return &custom_flip;
    return NULL;
}

int get_card_kind(uint16_t id) {
    /* Original cardinfo checked independently in the Python host driver. */
    if((id>=6310 && id<=6313)||id==6653)return 0;
    return 1;
}
static const Tf1CardEffectEntry *find_entry(unsigned group,unsigned card_id){
    unsigned i;
    for(i=0;i<g_tf1_custom_group_count[group];++i){
        const Tf1CardEffectEntry *e=&g_tf1_custom_group_table[group][i];
        if(e->card_id==card_id)return e;
    }
    return NULL;
}
static void check_trigger(unsigned id,unsigned code,unsigned amount){
    Tf1EffectContext ctx={0};
    unsigned old;
    ctx.card_id=(uint16_t)id;
    ctx.runtime_flags=0x1980;
    ctx.source_event=(uint16_t)((1u<<12)|(code<<6));
    lp[0]=5000;old=(unsigned)lp[0];
    if(amount){
        assert(tf1_mtp_check(&ctx,0)==1);
        assert(tf1_mtp_resolve(&ctx,NULL)==0);
        assert((unsigned)lp[0]==old+amount);
    }else{
        assert(tf1_mtp_check(&ctx,0)==0);
        assert((unsigned)lp[0]==old);
    }
}
static void check_standby_context(int starting_lp, int has_opponent,
                                  unsigned a, unsigned b, unsigned c, unsigned d, unsigned e) {
    static const unsigned ids[5]={6310,6311,6312,6313,6478};
    unsigned expected[5]={a,b,c,d,e};
    unsigned i;
    for(i=0;i<5;++i) {
        Tf1EffectContext ctx={0};
        ctx.card_id=ids[i];ctx.runtime_flags=0x1980;
        ctx.source_event=(uint16_t)((1u<<12)|(TF1_NATIVE_EVENT_STANDBY_PHASE<<6));
        lp[0]=starting_lp;
        field_serial=has_opponent?321:0;
        if (expected[i]) {
            assert(tf1_mtp_check(&ctx,0)==1);
            assert(tf1_mtp_resolve(&ctx,NULL)==0);
            assert(lp[0]==starting_lp+(int)expected[i]);
        } else {
            assert(tf1_mtp_check(&ctx,0)==0);
            assert(lp[0]==starting_lp);
        }
    }
    field_serial=321;
}
static void check_end_context(int starting_lp, int has_opponent,
                              unsigned a, unsigned b, unsigned c, unsigned d, unsigned e) {
    static const unsigned ids[5]={6310,6311,6312,6313,6478};
    unsigned expected[5]={a,b,c,d,e}, i;
    for(i=0;i<5;++i) {
        Tf1EffectContext ctx={0};
        ctx.card_id=ids[i];ctx.runtime_flags=0x1980;
        ctx.source_event=(uint16_t)((1u<<12)|(TF1_NATIVE_EVENT_END_PHASE<<6));
        lp[0]=starting_lp;
        field_serial=has_opponent?321:0;
        if(expected[i]) {
            assert(tf1_mtp_check(&ctx,0)==1);
            assert(tf1_mtp_resolve(&ctx,NULL)==0);
            assert(lp[0]==starting_lp+(int)expected[i]);
        } else {
            assert(tf1_mtp_check(&ctx,0)==0);
            assert(lp[0]==starting_lp);
        }
    }
    field_serial=321;
}
int main(void){
    const char *root="build/5g10_67_heroes/cards";
    unsigned i,j;
    static const unsigned ids[5]={6310,6311,6312,6313,6478};
    static const unsigned amounts[5][8]={{100,100,100,0,0,100,0,0},
                                          {0,200,0,0,200,0,200,0},
                                          {0,0,0,300,0,0,0,300},
                                          {400,400,400,400,400,400,400,400},
                                          {500,0,0,0,500,500,0,500}};
    static const unsigned codes[8]={2,5,6,7,8,18,20,22};
    assert(tf1_manifest_scan_once(root)==5);
    assert(tf1_manifest_errors()==0);
    assert(tf1_manifest_count()==5);
    for(i=0;i<5;++i){
        const Tf1Manifest *e=tf1_manifest_find((uint16_t)ids[i]);
        const char *folder;
        char path[240];
        assert(e && e->vanilla_effect);
        folder=tf1_manifest_dirname((uint16_t)ids[i]);
        assert(folder && strncmp(folder,"hero-",5)==0);
        assert(tf1_manifest_path(path,sizeof(path),root,(uint16_t)ids[i],"effect.lua")==0);
        assert(strstr(path,folder)!=NULL);
        assert(tf1_dynamic_find((uint16_t)ids[i])==NULL); /* NOT new card info */
    }
    assert(tf1_lua_start()==0);
    assert(tf1_lua_native_scan_vanilla_manifests(root)==5);
    assert(tf1_lua_native_program_count()==5);
    for(i=0;i<5;++i){
        const Tf1LuaNativeProgram *p=tf1_lua_native_program_find((uint16_t)ids[i]);
        assert(p&&p->group==3&&p->runtime_mode&&p->on_kind==TF1_LUA_ON_MAX&&
               p->event_mask==(uint32_t)(
                  (i==0 ? TF1_LUA_EVENT_MASK_NORMAL|TF1_LUA_EVENT_MASK_STANDBY|TF1_LUA_EVENT_MASK_END|TF1_LUA_EVENT_MASK_ATTACK :
                   i==1 ? TF1_LUA_EVENT_MASK_NORMAL|TF1_LUA_EVENT_MASK_SPECIAL|TF1_LUA_EVENT_MASK_STANDBY|TF1_LUA_EVENT_MASK_END|TF1_LUA_EVENT_MASK_DAMAGE_STEP :
                   i==2 ? TF1_LUA_EVENT_MASK_NORMAL|TF1_LUA_EVENT_MASK_FLIP|TF1_LUA_EVENT_MASK_STANDBY|TF1_LUA_EVENT_MASK_END|TF1_LUA_EVENT_MASK_BATTLE_DESTROYED :
                   i==3 ? TF1_LUA_EVENT_MASK_ALL_WITH_END|TF1_LUA_EVENT_MASK_BATTLE :
                          TF1_LUA_EVENT_MASK_NORMAL|TF1_LUA_EVENT_MASK_SPECIAL|TF1_LUA_EVENT_MASK_STANDBY|TF1_LUA_EVENT_MASK_END|TF1_LUA_EVENT_MASK_ATTACK|TF1_LUA_EVENT_MASK_BATTLE_DESTROYED)) &&
               p->dynamic_condition==(i!=0 && i!=3) &&
               tf1_normal_observe_scope(p)==(i==0?TF1_LUA_OBSERVE_SELF:i==3?TF1_LUA_OBSERVE_ANY:TF1_LUA_OBSERVE_OTHER) &&
               tf1_observe_scope(p,TF1_NATIVE_EVENT_FLIP_SUMMON)==((i==2||i==3)?TF1_LUA_OBSERVE_ANY:TF1_LUA_OBSERVE_SELF) &&
               tf1_observe_scope(p,TF1_NATIVE_EVENT_SPECIAL_SUMMON)==((i==1||i==3||i==4)?TF1_LUA_OBSERVE_ANY:TF1_LUA_OBSERVE_SELF));
    }
    tf1_mtp_prepare();tf1_ftp_prepare();tf1_ntp_prepare();tf1_flp_prepare();tf1_stb_prepare();tf1_end_prepare();
    tf1_onp_prepare();
    assert(tf1_mtp_count()==5 && tf1_ftp_count()==3 && tf1_ntp_count()==5 && tf1_flp_count()==2 && tf1_stb_count()==5 && tf1_end_count()==5 && tf1_onp_count()==4 && tf1_onp_flip_count()==2 && tf1_onp_special_count()==3);
    for(i=0;i<5;++i) assert(tf1_mtp_card_at(i)==ids[i]);
    assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);
    assert(g_tf1_custom_group_count[1]==5 && g_tf1_custom_group_count[3]==0);
    for(i=0;i<5;++i){
        const Tf1CardEffectEntry *e=find_entry(1,ids[i]);
        assert(e&&e->slot0==(uint32_t)(uintptr_t)&tf1_mtp_resolve);
        assert(e->slot2==(uint32_t)(uintptr_t)&tf1_mtp_check);
        assert(!e->slot1&&!e->slot3&&!e->slot4);
        assert(!find_entry(3,ids[i]));
    }
    /* The real installer checks PSP-relocated JALs at three independent
       callsites, preserving their original delay slots. Test success,
       tamper rejection, and all three patches against a synthetic image. */
    {
        uintptr_t base=(uintptr_t)original_module_mock;
        uint32_t *n=(uint32_t*)(base+0x1E45Cu);
        uint32_t *f=(uint32_t*)(base+0x1ED68u);
        uint32_t *sp=(uint32_t*)(base+0x200A0u);
        uint32_t queue_jal=0x0C000000u | (((uint32_t)(base+0x49E40u)>>2)&0x03FFFFFFu);
        n[0]=tf1_onp_native_jal(base); n[1]=0x00022F02u;
        f[0]=tf1_onp_native_jal(base); f[1]=0x00022F02u;
        sp[0]=queue_jal; sp[1]=0x304501FFu;
        f[0]^=1u;assert(tf1_onp_install_flip(base,0xC0000u)==-3);f[0]^=1u;
        sp[1]^=1u;assert(tf1_onp_install_special(base,0xC0000u)==-3);sp[1]^=1u;
        assert(tf1_onp_install(base,0xC0000u)==0);
        assert(tf1_onp_install_flip(base,0xC0000u)==0);
        assert(tf1_onp_install_special(base,0xC0000u)==0);
        assert(n[0]!=tf1_onp_native_jal(base) && n[1]==0x00022F02u);
        assert(f[0]!=tf1_onp_native_jal(base) && f[1]==0x00022F02u);
        assert(sp[0]!=queue_jal && sp[1]==0x304501FFu);
        tf1_onp_forget();
    }
    tf1_mtp_set_ready(1);
    tf1_lua_duel_begin(0x09000000);
    active=1;assert(!pthread_create(&worker_thread,NULL,worker,NULL));
    /* Default 5000 LP, opponent has one live monster. */
    for(i=0;i<5;++i)for(j=0;j<8;++j)check_trigger(ids[i],codes[j],amounts[i][j]);
    /* 5G10.66: PSP R_MIPS_26 relocates the original collector JAL. A check
       against its on-disk 0x0C02E5FD used to fail (-3) in real PPSSPP. */
    assert(tf1_onp_native_jal(0x08800000u)==0x0E22E5FDu);
    assert(tf1_onp_native_site_matches(0x08800000u,0x0E22E5FDu,0x00022F02u));
    assert(!tf1_onp_native_site_matches(0x08800000u,0x0C02E5FDu,0x00022F02u));
    assert(!tf1_onp_native_site_matches(0x08800000u,0x0E22E5FDu,0u));
    assert(!tf1_onp_native_site_matches(0x08800000u,0x0E22E5FCu,0x00022F02u));
    /* Normal self: backward-compatible default. Other-only cards reject their
       own Normal Summon; Sparkman any accepts both. */
    assert(tf1_observe_pack(6311,0,511)!=0 && tf1_observe_pack(0,0,1)==0);
    assert(tf1_observe_request(6311,0,1)==0x0C2118A7u);
    {
        Tf1EffectContext c={0};
        c.source_event=(uint16_t)((1u<<12)|(6u<<6));
        c.runtime_flags=(uint16_t)(88u<<6);
        for(i=0;i<5;++i){c.card_id=ids[i];c.event_payload=0;
           assert(tf1_mtp_check(&c,0)==(i==0||i==3));}
    }
    /* Simulated native invocation of 0x1E45C. No second G1 registration,
       including for a second physical copy of the same Card ID. */
    {
        unsigned count_pre;
        memset(identity_field,0,sizeof(identity_field));
        simulate_identity_field=1;
        for(i=0;i<5;++i){identity_field[0][i].card_id=(uint16_t)ids[i];
            identity_field[0][i].serial=(uint16_t)(i+15);
            identity_field[0][i].player=0;identity_field[0][i].position=(uint8_t)i;}
        identity_field[1][0].card_id=777;identity_field[1][0].serial=333;
        identity_field[1][0].player=1;identity_field[1][0].position=0;
        tf1_onp_test_bind(observer_original,observer_queue);
        native_collector_calls=native_observer_requests=native_observer_accepted=0;
        lp[0]=5000;
        tf1_onp_dispatch(1,0);
        assert(native_collector_calls==1 && native_observer_requests==4 && native_observer_accepted==4);
        assert(lp[0]==6400);  /* 200+300+400+500; Avian stays self-only */
        /* Same printed Card ID, different physical serial: still OTHER. */
        memset(identity_field,0,sizeof(identity_field));
        identity_field[0][0]=(Tf1FieldIdentity){.card_id=6311,.serial=17,.player=0,.position=0};
        identity_field[0][1]=(Tf1FieldIdentity){.card_id=6311,.serial=29,.player=0,.position=1};
        count_pre=native_observer_accepted;
        lp[0]=5000;
        tf1_onp_dispatch(0,1);
        assert(native_observer_accepted==count_pre+1 && lp[0]==5200);
        /* A tagged event for the physically same source is rejected. */
        {Tf1EffectContext bad={0};bad.card_id=6311;
         bad.source_event=(1u<<12)|(6u<<6);bad.runtime_flags=17u<<6;
         bad.event_payload=tf1_observe_pack(6311,0,17);
         assert(tf1_mtp_check(&bad,0)==0);}
        tf1_onp_forget();
        simulate_identity_field=0;
    }
    /* NEW 5G10.67: the very same native Burattinaio collector is called from
       Flip +0x1ED68. Only Clayman/Sparkman observe Flip OTHER. */
    {
        memset(identity_field,0,sizeof(identity_field));
        simulate_identity_field=1;
        for(i=0;i<5;++i){identity_field[0][i].card_id=(uint16_t)ids[i];
            identity_field[0][i].serial=(uint16_t)(i+15);
            identity_field[0][i].player=0;identity_field[0][i].position=(uint8_t)i;}
        identity_field[1][0]=(Tf1FieldIdentity){.card_id=777,.serial=333,.player=1,.position=0};
        tf1_onp_test_bind_extended(observer_original,observer_queue);
        lp[0]=5000;native_collector_calls=native_observer_requests=native_observer_accepted=0;
        tf1_onp_dispatch_flip(1,0);
        assert(native_collector_calls==1 && native_observer_requests==2 && native_observer_accepted==2);
        assert(lp[0]==5700); /* Clayman OTHER +300, Sparkman OTHER +400 */
        /* Original SPECIAL queue is forwarded with exact request and payload;
           then Burst +200, Spark +400, Wildheart +500 observe the subject. */
        lp[0]=5000;native_observer_requests=native_observer_accepted=native_special_original_calls=0;
        assert(tf1_onp_dispatch_special(tf1_observe_request_event(8,777,1,0),333,0x1234u)==1);
        assert(native_special_original_calls==1 && native_observer_requests==3 && native_observer_accepted==3);
        assert(lp[0]==6100);
        /* A Flip Summon of a physically distinct second Clayman triggers the
           first Clayman's OTHER subscription; card ID equality is irrelevant. */
        memset(identity_field,0,sizeof(identity_field));
        identity_field[0][0]=(Tf1FieldIdentity){.card_id=6312,.serial=17,.player=0,.position=0};
        identity_field[0][1]=(Tf1FieldIdentity){.card_id=6312,.serial=29,.player=0,.position=1};
        lp[0]=5000;native_observer_requests=native_observer_accepted=0;
        tf1_onp_dispatch_flip(0,1);
        assert(native_observer_requests==1 && native_observer_accepted==1 && lp[0]==5300);
        /* Two Sparkman copies: native self-Special + tagged OTHER of the
           first copy, even though both have the same printed ID 6313. */
        memset(identity_field,0,sizeof(identity_field));
        identity_field[0][0]=(Tf1FieldIdentity){.card_id=6313,.serial=17,.player=0,.position=0};
        identity_field[0][1]=(Tf1FieldIdentity){.card_id=6313,.serial=29,.player=0,.position=1};
        lp[0]=5000;native_special_original_calls=native_observer_accepted=0;
        assert(tf1_onp_dispatch_special(tf1_observe_request_event(8,6313,0,1),29,0x1234u)==1);
        assert(native_special_original_calls==1 && native_observer_accepted==1 && lp[0]==5800);
        /* Bogus actor slot and wrong serial must NOT emit a Special OTHER. */
        native_observer_requests=native_observer_accepted=0;
        assert(tf1_onp_dispatch_special(tf1_observe_request_event(8,6312,0,1),77,0)==0);
        assert(native_observer_requests==0);
        tf1_onp_forget();simulate_identity_field=0;
    }
    /* Lower LP enables Burstinatrix's extra Standby subscription. */
    check_standby_context(3500,1,100,200,300,400,500);
    check_standby_context(5000,0,100,0,0,400,0);
    check_standby_context(3500,0,100,200,0,400,0);
    /* Revisit one native window on the host: the broker never locks its G1
       subscription after a first successful activation. PPSSPP must still
       establish true once-per-window timing and any original native gate. */
    check_standby_context(5000,1,100,0,0,400,500);
    /* End Phase: 5 cards times 4 distinct state contexts. These are NOT
       native PPSSPP timing proofs; only real C+Lua callback tests. */
    check_end_context(5000,1,100,200,0,400,0);
    check_end_context(3500,1,100,0,0,400,500);
    check_end_context(5000,0,100,200,300,400,0);
    check_end_context(3500,0,100,0,300,400,0);
    /* Never admit a manually activated effect or another group. */
    {Tf1EffectContext bad={0};bad.card_id=6312;bad.source_event=6u<<6;
     assert(tf1_mtp_check(&bad,0)==0);bad.source_event=(1u<<12)|(6u<<6);
     bad.cardref_count=1;assert(tf1_mtp_check(&bad,0)==0);
     bad.cardref_count=0;bad.card_id=6393;assert(tf1_mtp_check(&bad,0)==0);}
    assert(tf1_stb_match(6312)==0);tf1_stb_test_set_installed(1);
    for(i=0;i<5;++i)assert(tf1_stb_match(ids[i])==1);
    assert(tf1_stb_match(6653)==0 && tf1_stb_match(6393)==0);
    assert(tf1_end_match(6312)==0);tf1_end_test_set_installed(1);
    for(i=0;i<5;++i)assert(tf1_end_match(ids[i])==1);
    assert(tf1_end_match(6653)==0 && tf1_end_match(6393)==0);
    active=0;assert(!pthread_join(worker_thread,NULL));
    tf1_lua_duel_end();tf1_registry_clear();tf1_lua_stop();
    puts("PASS 5G10.67: 80 legacy C/Lua windows + scoped Flip/Special OTHER + same-ID physical identity, one G1 per card");
    return 0;
}
