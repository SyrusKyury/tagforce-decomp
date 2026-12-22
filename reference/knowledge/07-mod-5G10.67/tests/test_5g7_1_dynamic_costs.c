/* 5G7.1: worker-generated native cost, frozen slot2->slot3, no double payment. */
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
static int life[2]={6000,3000};
static unsigned hand[2]={3,3},field[2]={2,3};
static unsigned payments,checks,drawn[2],gained[2],last_amount,last_kind,last_controller;
static void *worker(void *v){(void)v;while(running){tf1_lua_runtime_worker_tick();usleep(1000);}return NULL;}
static void write_script(const char *p,const char *s){FILE *f=fopen(p,"wb");assert(f);assert(fwrite(s,1,strlen(s),f)==strlen(s));assert(!fclose(f));}
/* Match the complete make-all feature profile: field snapshots are enabled.
 * This test stubs only the game reader; 5G6 tests validate actual field traversal. */
int tf1_lua_collect_monster_snapshot(Tf1EffectContext *ctx,Tf1LuaRuntimeSnapshot *snapshot){
    (void)ctx;snapshot->monster_count=0;return 1;
}
int get_effect_controller(const Tf1EffectContext *ctx){return ctx->source_event&1u;}
int get_effect_opponent(const Tf1EffectContext *ctx){return get_effect_controller(ctx)^1;}
int get_lifepoints(int p){assert((unsigned)p<2);return life[p];}
Tf1Status effect_gain_lifepoints_for_player(int p,unsigned n){life[p]+=(int)n;gained[p]+=n;return TF1_STATUS_OK;}
Tf1Status effect_draw_for_player(int p,unsigned n){drawn[p]+=n;return TF1_STATUS_OK;}
Tf1Status effect_gain_lifepoints(Tf1EffectContext *c,unsigned n){return effect_gain_lifepoints_for_player(get_effect_controller(c),n);}
Tf1Status effect_draw(Tf1EffectContext *c,unsigned n){return effect_draw_for_player(get_effect_controller(c),n);}
int tf1_spell_cost_is_feasible(const Tf1EffectContext *c,const Tf1SpellCost *cost){
    int p=get_effect_controller(c);++checks;
    switch(cost->kind){
    case TF1_SPELL_COST_LIFEPOINTS:return life[p]>(int)cost->amount;
    case TF1_SPELL_COST_DISCARD:return hand[p]>=cost->amount;
    case TF1_SPELL_COST_RELEASE:return field[p]>=cost->amount;
    default:return 0;
    }
}
int tf1_spell_prepare_cost(Tf1EffectContext *c,const Tf1SpellCost *cost){
    int p=get_effect_controller(c);
    assert(tf1_spell_cost_is_feasible(c,cost));
    ++payments;last_amount=cost->amount;last_kind=(unsigned)cost->kind;last_controller=(unsigned)p;
    switch(cost->kind){
    case TF1_SPELL_COST_LIFEPOINTS:life[p]-=(int)cost->amount;break;
    case TF1_SPELL_COST_DISCARD:hand[p]-=cost->amount;break;
    case TF1_SPELL_COST_RELEASE:field[p]-=cost->amount;break;
    default:assert(0);
    }
    return 1;
}
static pthread_t thread;
static Tf1EffectContext card={0};
static void start(const char *script){
    assert(tf1_lua_start()==0);
    write_script("build/5g71_script.lua",script);
    assert(tf1_lua_load_card(4348,"build/5g71_script.lua")==1);
    assert(tf1_lua_native_program_find(4348)->dynamic_cost==1);
    assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);
    assert(g_tf1_custom_group_table[0][0].slot2==(uint32_t)(uintptr_t)&tf1_lua_native_check_cost);
    assert(g_tf1_custom_group_table[0][0].slot3==(uint32_t)(uintptr_t)&tf1_lua_native_prepare_cost);
    assert(g_tf1_custom_group_table[0][0].slot4==0);
    tf1_lua_duel_begin(0x09000000);
    running=1;assert(!pthread_create(&thread,NULL,worker,NULL));
    card.card_id=4348;card.source_event=0;
}
static void stop(void){running=0;assert(!pthread_join(thread,NULL));tf1_lua_duel_end();tf1_registry_clear();tf1_lua_stop();}
static const char *dynamic_lp=
    "return effect {card_id=4348,"
    "cost=function(ctx) if ctx.player.lp>4000 then ctx:pay_lp(500) else ctx:pay_lp(200) end end,"
    "resolve=function(ctx) if ctx.player.lp>=4000 then ctx:draw(1) else ctx:gain_lp(100) end end}";
int main(void){
    unsigned before;
    start(dynamic_lp);
    assert(tf1_lua_native_prepare_cost(&card,NULL)==0); /* cannot pay without slot2 */
    assert(tf1_lua_native_check_cost(&card,0)==1);
    assert(payments==0 && last_amount==0);
    /* Snapshot cost must not be recalculated at slot3. */
    life[0]=3900;
    assert(tf1_lua_native_prepare_cost(&card,NULL)==1);
    assert(life[0]==3400 && last_amount==500 && last_kind==TF1_SPELL_COST_LIFEPOINTS);
    assert(tf1_lua_native_prepare_cost(&card,NULL)==0); /* no double charge */
    assert(payments==1);
    assert(tf1_lua_native_resolve(&card,NULL)==0);
    assert(life[0]==3500 && gained[0]==100 && drawn[0]==0);
    card.source_event=1;
    assert(tf1_lua_native_check_cost(&card,0)==1);
    assert(tf1_lua_native_prepare_cost(&card,NULL)==1);
    assert(life[1]==2800 && last_amount==200 && last_controller==1);
    assert(tf1_lua_native_resolve(&card,NULL)==0);
    assert(life[1]==2900 && gained[1]==100);
    card.source_event=0;
    assert(tf1_lua_native_check_cost(&card,0)==1);
    card.source_event=1;
    assert(tf1_lua_native_prepare_cost(&card,NULL)==0); /* mismatched activation */
    card.source_event=0;
    /* A mismatch also destroys the frozen payment, even if context matches later. */
    before=payments;
    assert(tf1_lua_native_prepare_cost(&card,NULL)==0);
    assert(tf1_lua_native_check_cost(&card,0)==1);
    life[0]=100; /* native revalidation after slot2 */
    assert(tf1_lua_native_prepare_cost(&card,NULL)==0);
    assert(payments==before && life[0]==100);
    assert(tf1_lua_native_prepare_cost(&card,NULL)==0);
    /* No state where cost is affordable; Lua may choose 200, native rejects. */
    assert(tf1_lua_native_check_cost(&card,0)==0);
    stop();

    life[0]=6000;
    start("return effect{card_id=4348,cost=function(ctx) ctx:discard(1) end,resolve=function(ctx) ctx:draw(1) end}");
    before=payments;
    assert(tf1_lua_native_check_cost(&card,0)==1);
    assert(tf1_lua_native_prepare_cost(&card,NULL)==1);
    assert(payments==before+1 && hand[0]==2 && last_kind==TF1_SPELL_COST_DISCARD);
    assert(tf1_lua_native_resolve(&card,NULL)==0 && drawn[0]==1);
    stop();

    start("return effect{card_id=4348,cost=function(ctx) ctx:release(2) end,resolve=function(ctx) ctx:draw(1) end}");
    assert(tf1_lua_native_check_cost(&card,0)==1);
    assert(tf1_lua_native_prepare_cost(&card,NULL)==1);
    assert(field[0]==0 && last_kind==TF1_SPELL_COST_RELEASE);
    assert(tf1_lua_native_check_cost(&card,0)==0); /* not enough monsters */
    stop();

    start("return effect{card_id=4348,cost=function(ctx) ctx:pay_lp(300);ctx:pay_lp(200) end,resolve=function(ctx) ctx:draw(1) end}");
    before=payments;
    assert(tf1_lua_native_check_cost(&card,0)==0);
    assert(tf1_lua_native_prepare_cost(&card,NULL)==0 && payments==before);
    stop();

    start("return effect{card_id=4348,cost=function(ctx) ctx:draw(1) end,resolve=function(ctx) ctx:draw(1) end}");
    assert(tf1_lua_native_check_cost(&card,0)==0); /* no resolve actions permitted in cost */
    stop();

    start("return effect{card_id=4348,cost=function(ctx) if ctx.player.lp<100 then ctx:pay_lp(10) end end,resolve=function(ctx) ctx:draw(1) end}");
    assert(tf1_lua_native_check_cost(&card,0)==0); /* no cost emitted, reject */
    life[0]=70;
    assert(tf1_lua_native_check_cost(&card,0)==1); /* not permanently disabled */
    assert(tf1_lua_native_prepare_cost(&card,NULL)==1 && life[0]==60);
    stop();

    life[0]=6000;
    start(dynamic_lp);
    assert(tf1_lua_native_check_cost(&card,0)==1);
    running=0;assert(!pthread_join(thread,NULL));tf1_lua_duel_end();
    assert(tf1_lua_native_prepare_cost(&card,NULL)==0); /* no stale cost across duels */
    tf1_registry_clear();tf1_lua_stop();

    /* Compile and execute the exact Lua example shipped to the user. */
    {
        char published[4096];
        FILE *f=fopen("examples/5G7_1_4348/effect.lua","rb");
        size_t n;
        assert(f);
        n=fread(published,1,sizeof(published)-1,f);
        assert(!ferror(f) && n>0 && n<sizeof(published)-1);
        assert(!fclose(f));published[n]=0;
        life[0]=8000;
        start(published);
        before=payments;
        assert(tf1_lua_native_check_cost(&card,0)==1);
        assert(tf1_lua_native_prepare_cost(&card,NULL)==1);
        assert(last_amount==300 && life[0]==7700 && payments==before+1);
        before=drawn[0];
        assert(tf1_lua_native_resolve(&card,NULL)==0);
        assert(drawn[0]==before+1 && life[0]==7700);
        life[0]=3000;
        assert(tf1_lua_native_check_cost(&card,0)==1);
        assert(tf1_lua_native_prepare_cost(&card,NULL)==1);
        assert(last_amount==100 && life[0]==2900);
        assert(tf1_lua_native_resolve(&card,NULL)==0);
        assert(life[0]==4100);
        life[0]=100;
        assert(tf1_lua_native_check_cost(&card,0)==0);
        stop();
    }
    remove("build/5g71_script.lua");
    puts("5G7.1 dynamic cost tests PASS (host only, including shipped script)");
    return 0;
}
