#include "tf1_lua_engine.h"
#include "tf1_lua_native.h"
#include "tf1_registry.h"
#include "tf1_api.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static volatile int worker_running;
static unsigned gained[2], drawn[2];
static int life[2]={8000,8000};
static void write_script(const char *path,const char *script) {
    FILE *f=fopen(path,"wb");
    assert(f && fwrite(script,1,strlen(script),f)==strlen(script) && fclose(f)==0);
}
static void *worker(void *unused) {
    (void)unused;
    while (worker_running) {tf1_lua_runtime_worker_tick();usleep(1000);}
    return NULL;
}
int get_effect_controller(const Tf1EffectContext *ctx) {return (int)(ctx->source_event & 1u);}
int get_effect_opponent(const Tf1EffectContext *ctx) {return get_effect_controller(ctx)^1;}
int get_lifepoints(int player) {assert((unsigned)player<2);return life[player];}
Tf1Status effect_gain_lifepoints_for_player(int player,unsigned count) {
    assert((unsigned)player<2);gained[player]+=count;life[player]+=(int)count;return TF1_STATUS_OK;
}
Tf1Status effect_draw_for_player(int player,unsigned count) {
    assert((unsigned)player<2);drawn[player]+=count;return TF1_STATUS_OK;
}
Tf1Status effect_gain_lifepoints(Tf1EffectContext *ctx,unsigned n) {
    return effect_gain_lifepoints_for_player(get_effect_controller(ctx),n);
}
Tf1Status effect_draw(Tf1EffectContext *ctx,unsigned n) {
    return effect_draw_for_player(get_effect_controller(ctx),n);
}
int tf1_spell_cost_is_feasible(const Tf1EffectContext *ctx,const Tf1SpellCost *cost) {
    (void)ctx;(void)cost;return 1;
}
int tf1_spell_prepare_cost(Tf1EffectContext *ctx,const Tf1SpellCost *cost) {
    (void)ctx;(void)cost;return 1;
}
int main(void) {
    Tf1EffectContext ctx={0};
    pthread_t thread;
    assert(tf1_lua_start()==0);
    write_script("build/5g6_helpers.lua",
        "local xs={3,6,9} "
        "assert(tf1.any==any and tf1.contains==contains and tf1.map==map) "
        "assert(any({false, false, true}) and not any({})) "
        "assert(any({0}) and not any({false})) "
        "assert(any(xs,function(v,i) return v==6 and i==2 end)) "
        "assert(all({}) and all({true,true}) and not all({true,false})) "
        "assert(all(xs,function(v) return v%3==0 end)) "
        "assert(none({}) and none({false,false}) and not none({true})) "
        "assert(contains(xs,6) and not contains(xs,11)) "
        "assert(contains('elemental_hero','hero') and not contains('hero','[a-z]')) "
        "assert(index_of(xs,9)==3 and index_of(xs,55)==nil) "
        "local val,ix=find(xs,function(v) return v>4 end) "
        "assert(val==6 and ix==2) "
        "val,ix=find(xs,function(v) return v>99 end) "
        "assert(val==nil and ix==nil) "
        "assert(count(xs)==3 and count({})==0 and count(xs,function(v) return v>4 end)==2) "
        "local filtered=filter(xs,function(v,i) return i>1 end) "
        "assert(#filtered==2 and filtered[1]==6 and filtered[2]==9 and #xs==3) "
        "local mapped=map(xs,function(v) return v*2 end) "
        "assert(#mapped==3 and mapped[1]==6 and mapped[2]==12 and mapped[3]==18) "
        "assert(sum(xs)==18 and sum({})==0 and sum({{atk=120},{atk=330}},function(v) return v.atk end)==450) "
        "local ok=pcall(function() any(5) end); assert(not ok) "
        "ok=pcall(function() map({1},function() return nil end) end); assert(not ok) "
        "ok=pcall(function() contains('text',1) end); assert(not ok) "
        "ok=pcall(function() sum({5},function() return false end) end); assert(not ok) "
        "return effect{card_id=4348,resolve=function(ctx) "
        "local lps={ctx.player.lp,ctx.opponent.lp} "
        "if any(lps,function(lp) return lp<=4000 end) then ctx:gain_lp(1200) else ctx:draw(1) end "
        "end}");
    assert(tf1_lua_load_card(4348,"build/5g6_helpers.lua")==1);
    assert(tf1_lua_native_program_find(4348)->runtime_mode==1);
    /* The global namespace of one card must not leak into another. */
    write_script("build/5g6_isolation.lua",
        "any=function() return false end "
        "return effect{card_id=4349,resolve=function(ctx) ctx:draw(1) end}");
    assert(tf1_lua_load_card(4349,"build/5g6_isolation.lua")==1);
    assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);
    tf1_lua_duel_begin(0x09000000);
    worker_running=1;
    assert(!pthread_create(&thread,NULL,worker,NULL));
    ctx.card_id=4348;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0);
    assert(drawn[0]==1 && gained[0]==0);
    life[0]=2500;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0);
    assert(gained[0]==1200 && drawn[0]==1);
    ctx.source_event=1;
    life[0]=8000;life[1]=8000;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0);
    assert(drawn[1]==1);
    worker_running=0;
    assert(!pthread_join(thread,NULL));
    tf1_lua_duel_end();tf1_registry_clear();tf1_lua_stop();
    remove("build/5g6_helpers.lua");remove("build/5g6_isolation.lua");
    /* Published example loads with the exact same isolated helper bootstrap. */
    assert(tf1_lua_start()==0);
    assert(tf1_lua_load_card(4348,"examples/5G6_0_4348/effect.lua")==1);
    tf1_lua_stop();
    puts("5G6 collection helpers PASS (Lua semantics, isolation, runtime branches)");
    return 0;
}
