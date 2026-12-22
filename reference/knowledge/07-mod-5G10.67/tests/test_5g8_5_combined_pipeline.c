/* Host-only contract tests of explicit Lua selection -> native slot1/4 -> CardRef. */
#include "tf1_lua_engine.h"
#include "tf1_lua_native.h"
#include "tf1_registry.h"
#include "tf1_api.h"
#include "tf1_relations.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
static volatile int active;
static pthread_t worker_thread;
static Tf1EffectContext ctx;
static int lp[2]={5000,3500};
static uint16_t field_serial=321;
static int monster_atk=2500;
static int monster_face_up=1;
static uint16_t selected_serial;
static unsigned destroyed, native_calls, pays;
static int allow_native=1;
static void *worker(void *arg) { (void)arg;while(active) {tf1_lua_runtime_worker_tick();usleep(1000);}return NULL; }
static void save(const char *source) {FILE *f=fopen("build/5g81_script.lua","wb");assert(f);assert(fwrite(source,1,strlen(source),f)==strlen(source));assert(!fclose(f));}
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
/* 5G.10 host fixture: unused in this legacy test, required to link the
 * generic runtime resolver which now supports native return-to-hand. */
Tf1Status effect_return_to_hand(Tf1EffectContext *c,Tf1Target t) {
    (void)c;(void)t;return TF1_STATUS_OK;
}
Tf1Status effect_destroy(Tf1EffectContext *c,Tf1Target t) {
    (void)c; assert(t.player==1 && t.position==0);++destroyed;return TF1_STATUS_OK;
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
static void start(const char *text) {
 const Tf1LuaNativeProgram *plan;
 assert(tf1_lua_start()==0);save(text);assert(tf1_lua_load_card(4348,"build/5g81_script.lua")==1);
 plan=tf1_lua_native_program_find(4348);assert(plan && plan->runtime_mode && plan->dynamic_target);
 assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);
 assert(g_tf1_custom_group_table[0][0].slot0==(uint32_t)(uintptr_t)&tf1_lua_native_resolve);
 assert(g_tf1_custom_group_table[0][0].slot1==(uint32_t)(uintptr_t)&tf1_lua_r5_lua_accept);
 if(plan->dynamic_cost || plan->dynamic_condition || plan->cost.kind!=TF1_SPELL_COST_NONE) {
  assert(g_tf1_custom_group_table[0][0].slot2==(uint32_t)(uintptr_t)&tf1_lua_native_check_cost);
  assert(g_tf1_custom_group_table[0][0].slot3==((plan->dynamic_cost || plan->cost.kind!=TF1_SPELL_COST_NONE)
    ? (uint32_t)(uintptr_t)&tf1_lua_native_prepare_cost : 0u));
 } else {
  assert(g_tf1_custom_group_table[0][0].slot2==0);
  assert(g_tf1_custom_group_table[0][0].slot3==0);
 }
 assert(g_tf1_custom_group_table[0][0].slot4==(uint32_t)(uintptr_t)&tf1_lua_r5_lua_select);
 tf1_lua_duel_begin(0x09000000);active=1;assert(!pthread_create(&worker_thread,NULL,worker,NULL));
 memset(&ctx,0,sizeof(ctx));ctx.card_id=4348;field_serial=321;selected_serial=0;
 monster_atk=2500;monster_face_up=1;allow_native=1;
}
static void end(void){active=0;assert(!pthread_join(worker_thread,NULL));tf1_lua_duel_end();tf1_registry_clear();tf1_lua_stop();}
int main(void) {
 const char *combined=
   "return effect{card_id=4348,condition=function(ctx) return ctx.player.lp>4000 end,"
   "cost=function(ctx) if ctx.player.lp>=4700 then ctx:pay_lp(200) else ctx:pay_lp(100) end end,"
   "target=function(ctx) local m=filter(ctx:monsters('opponent'),function(m) return m.face_up and m.atk and m.atk>=2000 end);ctx:select_target(m,1) end,"
   "resolve=function(ctx) if ctx.targets[1] then ctx:destroy(ctx.targets[1]) end end}";
 unsigned before, m0, hits;
 start(combined);
 assert(lp[0]==5000);
 assert(tf1_lua_native_check_cost(&ctx,0)==1); /* condition + cost */
 assert(pays==0);
 m0=tf1_lua_r5_cache_misses;hits=tf1_lua_r5_cache_hits;
 assert(tf1_lua_r5_lua_accept(&ctx,1,0)==1);
 assert(tf1_lua_r5_lua_accept(&ctx,1,0)==1);
 assert(tf1_lua_r5_cache_misses==m0+1 && tf1_lua_r5_cache_hits==hits+1);
 monster_atk=1500;assert(tf1_lua_r5_lua_accept(&ctx,1,0)==0); /* invalidates snapshot */
 monster_atk=2500;assert(tf1_lua_r5_lua_accept(&ctx,1,0)==1);
 allow_native=0;hits=tf1_lua_r5_cache_hits;
 assert(tf1_lua_r5_lua_accept(&ctx,1,0)==0 && tf1_lua_r5_cache_hits==hits+1); /* always revalidate */
 allow_native=1;
 before=pays; assert(tf1_lua_native_prepare_cost(&ctx,NULL)==1 && pays==before+1 && lp[0]==4800);
 assert(tf1_lua_native_prepare_cost(&ctx,NULL)==0 && pays==before+1); /* no double payment */
 before=native_calls;assert(tf1_lua_r5_lua_select(&ctx,NULL)==1 && native_calls==before+1);
 before=destroyed;assert(tf1_lua_native_resolve(&ctx,NULL)==0 && destroyed==before+1);
 lp[0]=4000;ctx.cardref_count=0;ctx.operand_count=0;
 assert(tf1_lua_native_check_cost(&ctx,0)==0 && pays==1); /* false condition */
 assert(tf1_lua_native_prepare_cost(&ctx,NULL)==0 && pays==1);
 lp[0]=4300;assert(tf1_lua_native_check_cost(&ctx,0)==1);
 assert(tf1_lua_native_prepare_cost(&ctx,NULL)==1 && lp[0]==4200 && pays==2); /* live cost branch */
 end();
 /* 5G8.6 negative activation tests: these emulate *native* admission order.
  * slot3 MUST NOT run after a failed slot2 or a slot1 scan with no candidates.
  * The host cannot prove the PSP scheduler will observe that order. */
 start(combined); lp[0]=5000;
 {
   unsigned old_pays=pays, old_calls=native_calls, old_destroyed=destroyed;
   /* No eligible ATK: slot2 succeeds, but native slot1 finds no targets. */
   monster_atk=1500;
   assert(tf1_lua_native_check_cost(&ctx,0)==1);
   m0=tf1_lua_r5_cache_misses;hits=tf1_lua_r5_cache_hits;
   assert(tf1_lua_r5_lua_accept(&ctx,1,0)==0);
   assert(tf1_lua_r5_lua_accept(&ctx,1,0)==0);
   assert(tf1_lua_r5_cache_misses==m0+1 && tf1_lua_r5_cache_hits==hits+1);
   assert(lp[0]==5000 && pays==old_pays && native_calls==old_calls && destroyed==old_destroyed);
   /* An actually empty field must also be unavailable. */
   field_serial=0;
   assert(tf1_lua_native_check_cost(&ctx,0)==1);
   assert(tf1_lua_r5_lua_accept(&ctx,1,0)==0);
   assert(tf1_lua_r5_lua_accept(&ctx,1,0)==0);
   assert(pays==old_pays && native_calls==old_calls);
   /* Face-down monster: Lua does not see its ATK/id; cannot pass face_up. */
   field_serial=321;monster_face_up=0;monster_atk=2500;
   assert(tf1_lua_native_check_cost(&ctx,0)==1);
   assert(tf1_lua_r5_lua_accept(&ctx,1,0)==0);
   assert(pays==old_pays && native_calls==old_calls);
   /* Lua callback remains enabled after no targets: target becomes eligible. */
   monster_face_up=1;
   assert(tf1_lua_native_check_cost(&ctx,0)==1);
   assert(tf1_lua_r5_lua_accept(&ctx,1,0)==1);
   /* Eligibility can change after a cached positive Lua response. */
   allow_native=0;
   assert(tf1_lua_r5_lua_accept(&ctx,1,0)==0);
   allow_native=1;
   assert(tf1_lua_r5_lua_accept(&ctx,1,0)==1);
   assert(tf1_lua_native_prepare_cost(&ctx,NULL)==1);
   assert(pays==old_pays+1 && lp[0]==4800);
   assert(tf1_lua_r5_lua_select(&ctx,NULL)==1);
   /* The selected physical monster is replaced at the same field coordinate:
    * vanilla CardRef must reject the replacement, even with matching position. */
   field_serial=322;
   assert(tf1_lua_native_resolve(&ctx,NULL)==0);
   assert(destroyed==old_destroyed);
   /* A new legitimate activation should still work with the replacement. */
   memset(&ctx,0,sizeof(ctx));ctx.card_id=4348;
   assert(tf1_lua_native_check_cost(&ctx,0)==1);
   assert(tf1_lua_r5_lua_accept(&ctx,1,0)==1);
   assert(tf1_lua_native_prepare_cost(&ctx,NULL)==1 && lp[0]==4600);
   assert(tf1_lua_r5_lua_select(&ctx,NULL)==1);
   assert(tf1_lua_native_resolve(&ctx,NULL)==0 && destroyed==old_destroyed+1);
   assert(pays==old_pays+2);
 }
 /* An aborted feasibility check cannot leak a payable pending cost. */
 memset(&ctx,0,sizeof(ctx));ctx.card_id=4348;lp[0]=5000;
 assert(tf1_lua_native_check_cost(&ctx,0)==1);
 lp[0]=100; /* amount is no longer payable after slot2 */
 assert(tf1_lua_native_prepare_cost(&ctx,NULL)==0 && lp[0]==100);
 assert(tf1_lua_native_prepare_cost(&ctx,NULL)==0);
 /* A second check with false condition clears the previous frozen cost. */
 lp[0]=5000;assert(tf1_lua_native_check_cost(&ctx,0)==1);
 lp[0]=4000;assert(tf1_lua_native_check_cost(&ctx,0)==0);
 lp[0]=5000;assert(tf1_lua_native_prepare_cost(&ctx,NULL)==0 && lp[0]==5000);
 /* A new event/activation cannot consume a previous event's pending plan. */
 assert(tf1_lua_native_check_cost(&ctx,0)==1);
 ctx.source_event=2;
 assert(tf1_lua_native_prepare_cost(&ctx,NULL)==0 && lp[0]==5000);
 ctx.source_event=0;
 assert(tf1_lua_native_prepare_cost(&ctx,NULL)==0);
 /* Clean duel boundary: no cost plan can cross into the following duel. */
 assert(tf1_lua_native_check_cost(&ctx,0)==1);
 end();
 start(combined);lp[0]=5000;
 assert(tf1_lua_native_prepare_cost(&ctx,NULL)==0 && lp[0]==5000);
 end();
 /* Condition-only: slot2 present, slot3 deliberately absent. */
 start("return effect{card_id=4348,condition=function(ctx) return ctx.player.lp>4000 end,"
       "target=function(ctx) ctx:select_target(ctx:monsters('opponent'),1) end,"
       "resolve=function(ctx) if ctx.targets[1] then ctx:destroy(ctx.targets[1]) end end}");
 lp[0]=5000;
 assert(tf1_lua_native_check_cost(&ctx,0)==1);
 assert(tf1_lua_r5_lua_accept(&ctx,1,0)==1);
 assert(tf1_lua_r5_lua_select(&ctx,NULL)==1);
 before=destroyed;assert(tf1_lua_native_resolve(&ctx,NULL)==0 && destroyed==before+1);
 end();
 /* Static native LP cost and dynamic condition with target selection. */
 start("return effect{card_id=4348,condition=function(ctx) return ctx.player.lp>4000 end,"
       "cost={pay_lp(300)},target=function(ctx) ctx:select_target(ctx:monsters('opponent'),1) end,"
       "resolve=function(ctx) if ctx.targets[1] then ctx:destroy(ctx.targets[1]) end end}");
 lp[0]=5000;before=pays;
 assert(tf1_lua_native_check_cost(&ctx,0)==1);
 assert(tf1_lua_r5_lua_accept(&ctx,1,0)==1);
 assert(tf1_lua_native_prepare_cost(&ctx,NULL)==1 && lp[0]==4700 && pays==before+1);
 assert(tf1_lua_r5_lua_select(&ctx,NULL)==1);
 before=destroyed;assert(tf1_lua_native_resolve(&ctx,NULL)==0 && destroyed==before+1);
 end();
 /* The entirely proven 5G8.4 shape stays bit-for-bit registration compatible. */
 start("return effect{card_id=4348,target=function(ctx) ctx:select_target(ctx:monsters('opponent'),1) end,"
       "resolve=function(ctx) if ctx.targets[1] then ctx:destroy(ctx.targets[1]) end end}");
 assert(tf1_lua_r5_lua_accept(&ctx,1,0)==1);
 assert(tf1_lua_r5_lua_select(&ctx,NULL)==1);
 before=destroyed;assert(tf1_lua_native_resolve(&ctx,NULL)==0 && destroyed==before+1);
 end();
 remove("build/5g81_script.lua");
 puts("5G8.6 combined/negative/identity/cost-lifecycle host PASS (PSP negative cases still untested)");
 return 0;
}
