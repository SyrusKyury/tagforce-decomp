/* 5G8.0: worker Lua activation conditions integrated with native slot2. */
#include "tf1_lua_engine.h"
#include "tf1_lua_native.h"
#include "tf1_registry.h"
#include "tf1_api.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
static volatile int running;
static pthread_t thread;
static int life[2]={5000,3000};
static unsigned pays,draws[2],gains[2],checks;
static int qualified_monster;
static Tf1EffectContext card;
static void *worker(void *arg){(void)arg;while(running){tf1_lua_runtime_worker_tick();usleep(1000);}return NULL;}
static void write_script(const char *s){FILE *f=fopen("build/5g80_script.lua","wb");assert(f);assert(fwrite(s,1,strlen(s),f)==strlen(s));assert(!fclose(f));}
int tf1_lua_collect_monster_snapshot(Tf1EffectContext *c,Tf1LuaRuntimeSnapshot *s){
    (void)c;s->monster_count=(uint8_t)(qualified_monster ? 1 : 0);
    if (qualified_monster) {
        Tf1LuaMonsterSnapshot *m=&s->monsters[0];
        m->player=(uint8_t)(s->controller^1u);m->face_up=1;m->id=777;
        m->available=1;m->atk=2500;m->def=2000;m->level=8;
    }
    return 1;
}
int get_effect_controller(const Tf1EffectContext *c){return c->source_event & 1u;}
int get_effect_opponent(const Tf1EffectContext *c){return get_effect_controller(c)^1;}
int get_lifepoints(int p){return life[p];}
Tf1Status effect_gain_lifepoints_for_player(int p,unsigned n){life[p]+=(int)n;gains[p]+=n;return TF1_STATUS_OK;}
Tf1Status effect_draw_for_player(int p,unsigned n){draws[p]+=n;return TF1_STATUS_OK;}
Tf1Status effect_gain_lifepoints(Tf1EffectContext *c,unsigned n){return effect_gain_lifepoints_for_player(get_effect_controller(c),n);}
Tf1Status effect_draw(Tf1EffectContext *c,unsigned n){return effect_draw_for_player(get_effect_controller(c),n);}
int tf1_spell_cost_is_feasible(const Tf1EffectContext *c,const Tf1SpellCost *cost){++checks;return cost->kind==TF1_SPELL_COST_LIFEPOINTS && life[get_effect_controller(c)]>(int)cost->amount;}
int tf1_spell_prepare_cost(Tf1EffectContext *c,const Tf1SpellCost *cost){assert(tf1_spell_cost_is_feasible(c,cost));life[get_effect_controller(c)]-=(int)cost->amount;++pays;return 1;}
static void start(const char *s,int cost){const Tf1LuaNativeProgram *p;
  assert(tf1_lua_start()==0);write_script(s);assert(tf1_lua_load_card(4348,"build/5g80_script.lua")==1);
  p=tf1_lua_native_program_find(4348);assert(p&&p->dynamic_condition==1&&p->dynamic_cost==(unsigned)cost);
  assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);
  assert(g_tf1_custom_group_table[0][0].slot2==(uint32_t)(uintptr_t)&tf1_lua_native_check_cost);
  assert(g_tf1_custom_group_table[0][0].slot3==((cost || p->cost.kind!=TF1_SPELL_COST_NONE) ? (uint32_t)(uintptr_t)&tf1_lua_native_prepare_cost : 0));
  assert(g_tf1_custom_group_table[0][0].slot4==0);
  tf1_lua_duel_begin(0x09000000);running=1;assert(!pthread_create(&thread,NULL,worker,NULL));
  memset(&card,0,sizeof(card));card.card_id=4348;
}
static void stop(void){running=0;assert(!pthread_join(thread,NULL));tf1_lua_duel_end();tf1_registry_clear();tf1_lua_stop();}
int main(void){unsigned before;
  start("return effect{card_id=4348,condition=function(ctx) return ctx.player.lp>4000 end,resolve=function(ctx) ctx:draw(1) end}",0);
  assert(tf1_lua_native_check_cost(&card,0)==1);
  assert(tf1_lua_native_prepare_cost(&card,NULL)==0); /* no slot3 callback registered */
  before=draws[0];assert(tf1_lua_native_resolve(&card,NULL)==0&&draws[0]==before+1);
  life[0]=4000;assert(tf1_lua_native_check_cost(&card,0)==0);
  life[0]=4200;assert(tf1_lua_native_check_cost(&card,0)==1); /* not permanently disabled */
  card.source_event=1;assert(tf1_lua_native_check_cost(&card,0)==0); /* controller relative */
  stop();
  life[0]=6000;life[1]=3000;
  start("return effect{card_id=4348,condition=function(ctx) return ctx.player.lp>3500 end,cost=function(ctx) if ctx.player.lp>5000 then ctx:pay_lp(300) else ctx:pay_lp(100) end end,resolve=function(ctx) ctx:gain_lp(200) end}",1);
  before=pays;assert(tf1_lua_native_check_cost(&card,0)==1&&pays==before);
  life[0]=4800;assert(tf1_lua_native_prepare_cost(&card,NULL)==1); /* frozen cost 300 */
  assert(life[0]==4500&&pays==before+1);
  assert(tf1_lua_native_prepare_cost(&card,NULL)==0&&pays==before+1);
  before=gains[0];assert(tf1_lua_native_resolve(&card,NULL)==0&&gains[0]==before+200);
  card.source_event=1;assert(tf1_lua_native_check_cost(&card,0)==0);
  assert(tf1_lua_native_prepare_cost(&card,NULL)==0);
  card.source_event=0;life[0]=4000;assert(tf1_lua_native_check_cost(&card,0)==1);
  assert(tf1_lua_native_prepare_cost(&card,NULL)==1&&life[0]==3900);
  life[0]=3400;assert(tf1_lua_native_check_cost(&card,0)==0);
  stop();
  life[0]=5000;
  qualified_monster=0;
  start("return effect{card_id=4348,condition=function(ctx) return any(ctx:monsters('opponent'), function(m) return m.face_up and m.atk and m.atk>=2000 end) end,resolve=function(ctx) ctx:draw(1) end}",0);
  assert(tf1_lua_native_check_cost(&card,0)==0);
  qualified_monster=1;assert(tf1_lua_native_check_cost(&card,0)==1);
  qualified_monster=0;assert(tf1_lua_native_check_cost(&card,0)==0);
  stop();
  start("return effect{card_id=4348,condition=function(ctx) return true end,cost={pay_lp(150)},resolve=function(ctx) ctx:draw(1) end}",0);
  assert(tf1_lua_native_check_cost(&card,0)==1);
  before=pays;assert(tf1_lua_native_prepare_cost(&card,NULL)==1&&pays==before+1&&life[0]==4850);
  stop();
  life[0]=5000;
  start("return effect{card_id=4348,condition=function(ctx) return false end,cost=function(ctx) error('cost should never run') end,resolve=function(ctx) ctx:draw(1) end}",1);
  assert(tf1_lua_native_check_cost(&card,0)==0);assert(tf1_lua_native_check_cost(&card,0)==0);stop();
  start("return effect{card_id=4348,condition=function(ctx) return 1 end,resolve=function(ctx) ctx:draw(1) end}",0);
  assert(tf1_lua_native_check_cost(&card,0)==0);assert(tf1_lua_native_check_cost(&card,0)==0);stop();
  start("return effect{card_id=4348,condition=function(ctx) ctx:draw(1); return true end,resolve=function(ctx) ctx:draw(1) end}",0);
  before=draws[0];assert(tf1_lua_native_check_cost(&card,0)==0&&draws[0]==before);stop();
  /* Test the exact user-facing example as loaded from disk. */
  {FILE *f=fopen("examples/5G8_0_4348/effect.lua","rb"); char example[4096];size_t n;assert(f);
   n=fread(example,1,sizeof(example)-1,f);assert(n>0&&n<sizeof(example)-1&&!ferror(f));assert(!fclose(f));example[n]=0;
   life[0]=5000;start(example,1);
   before=pays;assert(tf1_lua_native_check_cost(&card,0)==1&&pays==before);
   assert(tf1_lua_native_prepare_cost(&card,NULL)==1&&life[0]==4800);
   before=draws[0];assert(tf1_lua_native_resolve(&card,NULL)==0&&draws[0]==before+1);
   life[0]=3000;assert(tf1_lua_native_check_cost(&card,0)==0);stop();}
  remove("build/5g80_script.lua");puts("5G8.0 condition tests PASS (host only)");return 0;
}
