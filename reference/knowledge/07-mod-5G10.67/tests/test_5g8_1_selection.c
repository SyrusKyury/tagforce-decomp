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
static unsigned destroyed, native_calls, pays;
static int allow_native=1;
static void *worker(void *arg) { (void)arg;while(active) {tf1_lua_runtime_worker_tick();usleep(1000);}return NULL; }
static void save(const char *source) {FILE *f=fopen("build/5g81_script.lua","wb");assert(f);assert(fwrite(source,1,strlen(source),f)==strlen(source));assert(!fclose(f));}
int tf1_lua_collect_monster_snapshot(Tf1EffectContext *c,Tf1LuaRuntimeSnapshot *s) {
    Tf1LuaMonsterSnapshot *m; (void)c;
    s->monster_count=1; m=&s->monsters[0];
    m->player=(uint8_t)s->opponent;m->position=0;m->serial=field_serial;
    m->face_up=1;m->available=1;m->id=777;m->atk=2500;m->def=1800;
    return 1;
}
Tf1Status tf1_capture_field_identity(int player,int position,Tf1FieldIdentity *out) {
    if (!out || player!=1 || position!=0 || !field_serial) return TF1_STATUS_TARGET_UNAVAILABLE;
    memset(out,0,sizeof(*out));out->serial=field_serial;out->card_id=777;out->player=1;out->position=0;
    return TF1_STATUS_OK;
}
int condition_is_targetable_monster(Tf1EffectContext *c,int p,int pos) {(void)c;return allow_native && p==1 && pos==0 && field_serial!=0;}
int select_target(Tf1EffectContext *c,Tf1EffectContext *prev) {
    (void)prev; ++native_calls;
    c->cardref_count=1;c->operand_count=1;
    return 1;
}
Tf1Status get_selected_target(Tf1EffectContext *c,unsigned index,Tf1Target *out) {
    if(!c || !out || index!=0 || c->cardref_count!=1 || field_serial!=321) return TF1_STATUS_TARGET_UNAVAILABLE;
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
 assert(g_tf1_custom_group_table[0][0].slot1==(uint32_t)(uintptr_t)&tf1_lua_native_accept_target);
 assert(g_tf1_custom_group_table[0][0].slot4==(uint32_t)(uintptr_t)&tf1_lua_native_select_target);
 tf1_lua_duel_begin(0x09000000);active=1;assert(!pthread_create(&worker_thread,NULL,worker,NULL));
 memset(&ctx,0,sizeof(ctx));ctx.card_id=4348;field_serial=321;allow_native=1;
}
static void end(void){active=0;assert(!pthread_join(worker_thread,NULL));tf1_lua_duel_end();tf1_registry_clear();tf1_lua_stop();}
int main(void) {
 const char *script=
  "return effect{card_id=4348,condition=function(ctx) return true end,"
  "target=function(ctx) local cards=filter(ctx:monsters('opponent'),function(m) return m.atk and m.atk>=2000 end);ctx:select_target(cards,1) end,"
  "resolve=function(ctx) if ctx.targets[1] then ctx:destroy(ctx.targets[1]) end end}";
 unsigned prev;
 start(script);
 assert(tf1_lua_native_check_cost(&ctx,0)==1);
 assert(tf1_lua_native_accept_target(&ctx,1,0)==1);
 assert(tf1_lua_native_accept_target(&ctx,0,0)==0);
 assert(tf1_lua_native_accept_target(&ctx,1,1)==0);
 assert(tf1_lua_native_select_target(&ctx,NULL)==1);
 assert(ctx.cardref_count==1 && native_calls==1);
 prev=destroyed;assert(tf1_lua_native_resolve(&ctx,NULL)==0 && destroyed==prev+1);
 /* A second resolve cannot fabricate a different native field instance. */
 field_serial=0;prev=destroyed;assert(tf1_lua_native_resolve(&ctx,NULL)==0 && destroyed==prev);
 end();
 start(script);assert(tf1_lua_native_check_cost(&ctx,0)==1);
 field_serial=322;assert(tf1_lua_native_accept_target(&ctx,1,0)==0);
 assert(tf1_lua_native_select_target(&ctx,NULL)==-1);end();
 start(script);allow_native=0;assert(tf1_lua_native_check_cost(&ctx,0)==0);end();
 /* Explicit other kinds are never silently reinterpreted as targeting. */
 start("return effect{card_id=4348,target=function(ctx) ctx:select_card(ctx:monsters('opponent'),1) end,resolve=function(ctx) ctx:draw(1) end}");
 assert(tf1_lua_native_check_cost(&ctx,0)==0);end();
 /* The on-disk example is part of the release, and must compile and resolve. */
 { FILE *f=fopen("examples/5G8_1_4348/effect.lua","rb"); char example[4096];size_t n;
   assert(f);n=fread(example,1,sizeof(example)-1,f);assert(n>0 && n<sizeof(example)-1);assert(!fclose(f));example[n]=0;
   start(example); assert(tf1_lua_native_check_cost(&ctx,0)==1);
   assert(tf1_lua_native_select_target(&ctx,NULL)==1);
   prev=destroyed;assert(tf1_lua_native_resolve(&ctx,NULL)==0 && destroyed==prev+1);end(); }
 start("return effect{card_id=4348,condition=function(ctx) return true end,cost=function(ctx) ctx:pay_lp(200) end,target=function(ctx) ctx:select_target(ctx:monsters('opponent'),1) end,resolve=function(ctx) ctx:destroy(ctx.targets[1]) end}");
 prev=pays;assert(tf1_lua_native_check_cost(&ctx,0)==1 && pays==prev);
 assert(tf1_lua_native_prepare_cost(&ctx,NULL)==1 && pays==prev+1);
 assert(tf1_lua_native_select_target(&ctx,NULL)==1);
 prev=destroyed;assert(tf1_lua_native_resolve(&ctx,NULL)==0 && destroyed==prev+1);end();
 remove("build/5g81_script.lua");puts("5G8.1 selection bridge host PASS; PSP runtime not tested");return 0;
}
