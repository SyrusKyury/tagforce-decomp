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
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
void tf1_ftp_bridge(void) {}
void tf1_ntp_bridge(void) {} /* Host-only stub for production MIPS bridge. */
void tf1_flp_bridge(void) {}
static volatile int active;
static pthread_t worker_thread;
static int lp[2]={5000,3500};
static uint16_t field_serial=321;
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
    if (!out || player!=1 || position!=0 || !field_serial) return TF1_STATUS_TARGET_UNAVAILABLE;
    memset(out,0,sizeof(*out));out->serial=field_serial;out->card_id=777;out->player=1;out->position=0;
    return TF1_STATUS_OK;
}
uint16_t get_field_card_id(int p,int pos) {return p==1 && pos==0 && field_serial ? 777u : 0u;}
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
static void save_script(const char *path,const char *script) {
    FILE *f=fopen(path,"wb");assert(f);
    assert(fwrite(script,1,strlen(script),f)==strlen(script));
    assert(!fclose(f));
}
static void write_script(unsigned card_id,unsigned amount,const char *path) {
    char code[768];
    int n=snprintf(code,sizeof(code),
       "return effect{card_id=%u,condition=function(ctx) return ctx.player.lp>4000 end,"
       "cost=function(ctx) ctx:pay_lp(%u) end,"
       "target=function(ctx) local m=filter(ctx:monsters('opponent'),function(m) "
       "return m.face_up and m.atk and m.atk>=2000 end);ctx:select_target(m,1) end,"
       "resolve=function(ctx) if ctx.targets[1] then ctx:destroy(ctx.targets[1]) end end}",
       card_id,amount);
    assert(n>0 && n<(int)sizeof(code));save_script(path,code);
}
static const Tf1CardEffectEntry *lookup(unsigned group,unsigned id) {
    unsigned i;
    for(i=0;i<g_tf1_custom_group_count[group];++i)
        if(g_tf1_custom_group_table[group][i].card_id==id)
            return &g_tf1_custom_group_table[group][i];
    return NULL;
}
static void assert_r5_registration(unsigned id,unsigned group) {
    const Tf1CardEffectEntry *e=lookup(group,id);
    const Tf1LuaNativeProgram *p=tf1_lua_native_program_find(id);
    assert(p && p->group==group && p->dynamic_target && p->dynamic_cost && p->dynamic_condition);
    assert(e && e->slot0==(uint32_t)(uintptr_t)&tf1_lua_native_resolve);
    assert(e->slot1==(uint32_t)(uintptr_t)&tf1_lua_r5_lua_accept);
    assert(e->slot2==(uint32_t)(uintptr_t)&tf1_lua_native_check_cost);
    assert(e->slot3==(uint32_t)(uintptr_t)&tf1_lua_native_prepare_cost);
    assert(e->slot4==(uint32_t)(uintptr_t)&tf1_lua_r5_lua_select);
}
int main(void) {
    Tf1EffectContext a,b,c,d,e;
    unsigned before;
    assert(tf1_lua_start()==0);
    write_script(4348,200,"build/5g9_a.lua");
    write_script(4349,300,"build/5g9_b.lua");
    write_script(6830,400,"build/5g9_c.lua");
    write_script(6831,100,"build/5g9_d.lua");
    save_script("build/5g9_e.lua","return effect{card_id=6832,resolve=function(ctx) ctx:draw(1) end}");
    assert(tf1_lua_load_card(4348,"build/5g9_a.lua")==1);
    assert(tf1_lua_load_card(4349,"build/5g9_b.lua")==1);
    assert(tf1_lua_load_card(6830,"build/5g9_c.lua")==1);
    assert(tf1_lua_load_card(6831,"build/5g9_d.lua")==1);
    /* New Fusion Effect monster: runtime Lua bounce, one validated CardRef. */
    assert(tf1_lua_load_card(6833,"examples/5G10_6830/effect.lua")==-5); /* explicit ID mismatch */
    save_script("build/5g10_fusion.lua",
        "return effect{card_id=6833,target=function(ctx) "
        "ctx:select_target(ctx:monsters('both'),1) end, "
        "resolve=function(ctx) if ctx.targets[1] then "
        "ctx:return_to_hand(ctx.targets[1]) end end}");
    assert(tf1_lua_load_card(6833,"build/5g10_fusion.lua")==1);
    /* A Normal Monster must not silently accept a gameplay callback. */
    assert(tf1_lua_load_card(6832,"build/5g9_e.lua")==-7);
    assert(tf1_lua_native_program_find(6832)==NULL);
    /* Reject unsupported kinds, malformed triggers and target/cost combos. */
    save_script("build/5g106_bad_kind.lua", "return effect{card_id=6835,on='monster_summoned',resolve=function(ctx) ctx:gain_lp(1) end}");
    assert(tf1_lua_load_card(6835,"build/5g106_bad_kind.lua")==-7);
    save_script("build/5g106_bad_name.lua", "return effect{card_id=6834,on='fusion_summoned',resolve=function(ctx) ctx:gain_lp(1) end}");
    assert(tf1_lua_load_card(6834,"build/5g106_bad_name.lua")==-7);
    save_script("build/5g106_bad_cost.lua", "return effect{card_id=6834,on='monster_summoned',cost={pay_lp(100)},resolve=function(ctx) ctx:gain_lp(1) end}");
    assert(tf1_lua_load_card(6834,"build/5g106_bad_cost.lua")==-7);
    save_script("build/5g106_bad_target.lua", "return effect{card_id=6834,on='monster_summoned',target=function(ctx) ctx:select_target(ctx:monsters('both'),1) end,resolve=function(ctx) ctx:gain_lp(1) end}");
    assert(tf1_lua_load_card(6834,"build/5g106_bad_target.lua")==-7);
    save_script("build/5g106_event.lua",
        "return effect{card_id=6834,on='monster_summoned',"
        "condition=function(ctx,event) return event.type=='monster_summoned' "
        "and event.card_id==ctx.card.id and (event.native_code==8 or event.native_code==6) "
        "and event.method==nil and event.summon==nil "
        "and ctx.self.id==6834 and ctx.self.controller==ctx.player.index "
        "and event.card==ctx.self and event.card.id==ctx.card.id "
        "and event.card~={id=6834} "
        "and not summon_type(event,'fusion') and not summon_type(event,'special') "
        "and not pcall(function() ctx.self.id=123 end) "
        "and ctx.self.id==6834 and ctx.player.lp<6000 end,"
        "resolve=function(ctx) ctx:gain_lp(1000) end}");
    assert(tf1_lua_load_card(6834,"build/5g106_event.lua")==1);
    /* A second, independent Effect Monster gets its own script and predicate.
     * The callback broker is shared; native Special is deliberately the only
     * accepted code for this second card via condition(ctx,event). */
    save_script("build/5g1051_b.lua",
        "return effect{card_id=6836,on='monster_summoned',"
        "condition=function(ctx,event) return event.native_code==8 end,"
        "resolve=function(ctx) ctx:gain_lp(300) end}");
    assert(tf1_lua_load_card(6836,"build/5g1051_b.lua")==1);
    assert(tf1_lua_load_card(6839,"examples/5G10_52_6839/effect.lua")==1);
    assert(tf1_lua_native_program_count()==8);
    {const Tf1LuaNativeProgram *plan=tf1_lua_native_program_find(6834);
     assert(plan && plan->group==3 && plan->runtime_mode==1 &&
            plan->on_kind==TF1_LUA_ON_MONSTER_SUMMONED && plan->dynamic_condition);}
    tf1_mtp_prepare();
    tf1_ftp_prepare();
    tf1_ntp_prepare();
    tf1_flp_prepare();
    assert(tf1_flp_count()==3);
    assert(tf1_mtp_count()==3 && tf1_mtp_card()==6834 && tf1_mtp_card_at(1)==6836);
    assert(tf1_ntp_count()==3 && tf1_ntp_card(0)==6834 && tf1_ntp_card(1)==6836 && tf1_ntp_card(2)==6839);
    assert(tf1_ftp_count()==3 && tf1_ftp_card(0)==6834 && tf1_ftp_card(1)==6836 && tf1_ftp_card(2)==6839);
    assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);
    assert(g_tf1_custom_group_count[0]==3 && g_tf1_custom_group_count[3]==2);
    assert(g_tf1_custom_group_count[1]==3);
    tf1_mtp_set_ready(1);
    assert(lookup(3,6834)==NULL && lookup(3,6836)==NULL); /* The author opted out of manual activation. */
    {const Tf1CardEffectEntry *trigger=lookup(1,6834);
     assert(trigger && trigger->slot0==(uint32_t)(uintptr_t)&tf1_mtp_resolve);
     assert(trigger->slot2==(uint32_t)(uintptr_t)&tf1_mtp_check);
     assert(!trigger->slot1 && !trigger->slot3 && !trigger->slot4);}
    {const Tf1CardEffectEntry *trigger=lookup(1,6836);
     assert(trigger && trigger->slot0==(uint32_t)(uintptr_t)&tf1_mtp_resolve);
     assert(trigger->slot2==(uint32_t)(uintptr_t)&tf1_mtp_check);
     assert(!trigger->slot1 && !trigger->slot3 && !trigger->slot4);}
    {const Tf1CardEffectEntry *trigger=lookup(1,6839);
     assert(trigger && trigger->slot0==(uint32_t)(uintptr_t)&tf1_mtp_resolve);
     assert(trigger->slot2==(uint32_t)(uintptr_t)&tf1_mtp_check);
     assert(!lookup(3,6839));}
    assert_r5_registration(4348,0);
    assert_r5_registration(4349,0);
    assert_r5_registration(6830,0);
    assert_r5_registration(6831,3);
    {const Tf1CardEffectEntry *entry=lookup(3,6833);
     const Tf1LuaNativeProgram *plan=tf1_lua_native_program_find(6833);
     assert(plan && plan->runtime_mode && plan->dynamic_target && !plan->dynamic_cost && !plan->dynamic_condition);
     assert(entry && entry->slot0==(uint32_t)(uintptr_t)&tf1_lua_native_resolve);
     assert(entry->slot1==(uint32_t)(uintptr_t)&tf1_lua_r5_lua_accept);
     assert(entry->slot4==(uint32_t)(uintptr_t)&tf1_lua_r5_lua_select);
     assert(!entry->slot2 && !entry->slot3);}
    tf1_lua_duel_begin(0x09000000);
    active=1;assert(!pthread_create(&worker_thread,NULL,worker,NULL));
    memset(&a,0,sizeof(a));a.card_id=4348;a.runtime_flags=0x0080;
    memset(&b,0,sizeof(b));b.card_id=4349;b.runtime_flags=0x00c0;
    memset(&c,0,sizeof(c));c.card_id=6830;c.runtime_flags=0x0100;
    memset(&d,0,sizeof(d));d.card_id=6831;d.runtime_flags=0x0140;
    memset(&e,0,sizeof(e));e.card_id=6833;e.runtime_flags=0x0180;
    field_serial=321;monster_atk=2500;monster_face_up=1;allow_native=1;
    lp[0]=5000;lp[1]=3500;selected_serial=0;
    {Tf1EffectContext on={0};
     on.card_id=6834;on.source_event=(uint16_t)((8u<<6)|(1u<<12));
     /* Unverifiable source serial: event.card must be absent, not a guessed
      * card or a fake ID-only match. The condition must fail closed. */
     assert(tf1_mtp_check(&on,0)==0);
     on.runtime_flags=0x1980; /* audited 9-bit source serial = 102 */
     assert(tf1_mtp_check(&on,0)==1);
     before=(unsigned)lp[0];
     assert(tf1_mtp_resolve(&on,NULL)==0 && (unsigned)lp[0]==before+1000u);
     /* Lua condition must reject a repeated trigger when its predicate fails. */
     assert(tf1_mtp_check(&on,0)==0);
     /* A second native event, code 6, uses the SAME G1 entry and Lua script. */
     on.source_event=(uint16_t)((6u<<6)|(1u<<12));
     lp[0]=5000;
     assert(tf1_mtp_check(&on,0)==1);
     before=(unsigned)lp[0];
     assert(tf1_mtp_resolve(&on,NULL)==0 && (unsigned)lp[0]==before+1000u);
     before=(unsigned)lp[0];
     on.source_event=(uint16_t)((8u<<6)|(1u<<12));on.cardref_count=1;
     assert(tf1_mtp_resolve(&on,NULL)==0 && (unsigned)lp[0]==before);
     on.cardref_count=0;on.card_id=6833;
     assert(tf1_mtp_check(&on,0)==0);
     /* Event check must fail closed if Lua receives the wrong code. */
    }
    /* Second loaded Lua script is scoped to card 6836 and event 0x08. */
    {Tf1EffectContext sub={0};
     unsigned oldlp;
     sub.card_id=6836;sub.runtime_flags=0x1980;
     sub.source_event=(uint16_t)((1u<<12)|(6u<<6));
     oldlp=(unsigned)lp[0];
     assert(tf1_mtp_check(&sub,0)==0 && (unsigned)lp[0]==oldlp);
     sub.source_event=(uint16_t)((1u<<12)|(8u<<6));
     assert(tf1_mtp_check(&sub,0)==1);
     assert(tf1_mtp_resolve(&sub,NULL)==0 && (unsigned)lp[0]==oldlp+300u);
     lp[0]=5000;
     sub.card_id=6834; /* other card's predicate and gain remain isolated */
     assert(tf1_mtp_check(&sub,0)==1);
    }
    /* Third Lua script responds only to native Flip Summon code 7. */
    {Tf1EffectContext flip={0};
     unsigned oldlp;
     flip.card_id=6839;flip.source_event=(uint16_t)((1u<<12)|(6u<<6));
     oldlp=(unsigned)lp[0];
     assert(tf1_mtp_check(&flip,0)==0 && (unsigned)lp[0]==oldlp);
     flip.source_event=(uint16_t)((1u<<12)|(8u<<6));
     assert(tf1_mtp_check(&flip,0)==0 && (unsigned)lp[0]==oldlp);
     flip.source_event=(uint16_t)((1u<<12)|(7u<<6));
     assert(tf1_mtp_check(&flip,0)==1);
     assert(tf1_mtp_resolve(&flip,NULL)==0 && (unsigned)lp[0]==oldlp+700u);
     lp[0]=5000;
     flip.card_id=6836;
     assert(tf1_mtp_check(&flip,0)==0); /* Special-only must reject Flip */
     flip.card_id=6834;
     assert(tf1_mtp_check(&flip,0)==0); /* Normal/Special fixture rejects Flip */
     flip.card_id=6839;flip.source_event=(uint16_t)((3u<<12)|(7u<<6));
     assert(tf1_mtp_check(&flip,0)==0);
     flip.source_event=(uint16_t)((1u<<12)|(7u<<6));flip.cardref_count=1;
     assert(tf1_mtp_check(&flip,0)==0);
    }
    lp[0]=5000;
    /* Interleaved slot2 checks MUST NOT destroy another card's cost plan. */
    assert(tf1_lua_native_check_cost(&a,0)==1);
    assert(tf1_lua_native_check_cost(&b,0)==1);
    assert(tf1_lua_native_check_cost(&c,0)==1);
    assert(tf1_lua_native_check_cost(&d,0)==1);
    before=pays;
    assert(tf1_lua_native_prepare_cost(&b,NULL)==1 && lp[0]==4700);
    assert(tf1_lua_native_prepare_cost(&a,NULL)==1 && lp[0]==4500);
    assert(tf1_lua_native_prepare_cost(&c,NULL)==1 && lp[0]==4100);
    assert(tf1_lua_native_prepare_cost(&d,NULL)==1 && lp[0]==4000);
    assert(pays==before+4);
    assert(tf1_lua_native_prepare_cost(&a,NULL)==0);
    assert(tf1_lua_native_prepare_cost(&b,NULL)==0);
    lp[0]=5000;
    /* Different Card IDs must get their own Lua target predicate and native
     * CardRef operands, despite a shared bounded candidate memoization slot. */
    assert(tf1_lua_r5_lua_accept(&a,1,0)==1);
    assert(tf1_lua_r5_lua_accept(&b,1,0)==1);
    assert(tf1_lua_r5_lua_accept(&c,1,0)==1);
    assert(tf1_lua_r5_lua_accept(&d,1,0)==1);
    assert(tf1_lua_r5_lua_select(&a,NULL)==1);
    assert(tf1_lua_r5_lua_select(&b,NULL)==1);
    assert(tf1_lua_r5_lua_select(&c,NULL)==1);
    assert(tf1_lua_r5_lua_select(&d,NULL)==1);
    assert(a.cardref_count==1 && b.cardref_count==1 &&
           c.cardref_count==1 && d.cardref_count==1);
    before=destroyed;
    assert(tf1_lua_native_resolve(&c,NULL)==0);
    assert(tf1_lua_native_resolve(&a,NULL)==0);
    assert(tf1_lua_native_resolve(&d,NULL)==0);
    assert(tf1_lua_native_resolve(&b,NULL)==0);
    assert(destroyed==before+4);
    /* Stale physical identity fails closed, also on a different Card ID. */
    selected_serial=field_serial;field_serial=322;
    before=destroyed;assert(tf1_lua_native_resolve(&d,NULL)==0 && destroyed==before);
    /* Bounce must run through the exact same native CardRef validation as
     * destroy; a changed serial must invalidate it at resolve. */
    field_serial=901;selected_serial=0;allow_native=1;
    assert(tf1_lua_r5_lua_accept(&e,1,0)==1);
    assert(tf1_lua_r5_lua_select(&e,NULL)==1);
    before=bounced;
    assert(tf1_lua_native_resolve(&e,NULL)==0 && bounced==before+1);
    field_serial=902;before=bounced;
    assert(tf1_lua_native_resolve(&e,NULL)==0 && bounced==before);
    active=0;assert(!pthread_join(worker_thread,NULL));
    tf1_lua_duel_end();tf1_registry_clear();tf1_lua_stop();
    remove("build/5g9_a.lua");remove("build/5g9_b.lua");remove("build/5g9_c.lua");
    remove("build/5g9_d.lua");remove("build/5g9_e.lua");remove("build/5g10_fusion.lua");
    remove("build/5g106_bad_kind.lua");remove("build/5g106_bad_name.lua");
    remove("build/5g106_bad_cost.lua");remove("build/5g106_bad_target.lua");
    remove("build/5g106_event.lua");remove("build/5g1051_b.lua");
    puts("PASS 5G10.52 real Lua: 3 subscriptions, one G1/card, independent event6/7/8 predicates and LP gains");
    return 0;
}
