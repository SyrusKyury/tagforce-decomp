#include "tf1_lua_engine.h"
#include "tf1_lua_native.h"
#include "tf1_registry.h"
#include "tf1_5g2_diag.h"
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
static void write_script(const char *p, const char *s) {
    FILE *f=fopen(p,"wb");assert(f);assert(fwrite(s,1,strlen(s),f)==strlen(s));assert(!fclose(f));
}
static void *worker(void *unused) {
    (void)unused;
    while(worker_running) { tf1_lua_runtime_worker_tick(); usleep(1000); }
    return NULL;
}
int get_effect_controller(const Tf1EffectContext *ctx) {return (int)(ctx->source_event & 1u);}
int get_effect_opponent(const Tf1EffectContext *ctx) {return get_effect_controller(ctx)^1;}
int get_lifepoints(int p) {assert((unsigned)p<2);return life[p];}
Tf1Status effect_gain_lifepoints_for_player(int p,unsigned n) {assert((unsigned)p<2);gained[p]+=n;life[p]+=(int)n;return TF1_STATUS_OK;}
Tf1Status effect_draw_for_player(int p,unsigned n) {assert((unsigned)p<2);drawn[p]+=n;return TF1_STATUS_OK;}
Tf1Status effect_gain_lifepoints(Tf1EffectContext *ctx,unsigned n) {return effect_gain_lifepoints_for_player(get_effect_controller(ctx),n);}
Tf1Status effect_draw(Tf1EffectContext *ctx,unsigned n) {return effect_draw_for_player(get_effect_controller(ctx),n);}
int tf1_spell_cost_is_feasible(const Tf1EffectContext *ctx,const Tf1SpellCost *cost) {(void)ctx;(void)cost;return 1;}
int tf1_spell_prepare_cost(Tf1EffectContext *ctx,const Tf1SpellCost *cost) {(void)ctx;(void)cost;return 1;}
int main(void) {
    Tf1EffectContext ctx={0};
    pthread_t thread;
    assert(tf1_lua_start()==0);
    write_script("build/5g5_dynamic.lua", "return effect { card_id=4348, resolve=function(ctx) if ctx.card.id~=4348 then error('bad id') end if ctx.player.lp<=4000 then for i=1,2 do ctx:gain_lp(600) end else ctx:draw(1) end end }");
    assert(tf1_lua_load_card(4348,"build/5g5_dynamic.lua")==1);
    assert(tf1_lua_native_program_find(4348)->runtime_mode==1);
    assert(tf1_lua_native_program_find(4348)->count==0);
    write_script("build/5g5_invalid.lua", "return effect { card_id=4349, resolve=function(ctx) ctx:draw(1); ctx:draw(-1) end }");
    assert(tf1_lua_load_card(4349,"build/5g5_invalid.lua")==1);
    assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);
    tf1_lua_duel_begin(0x09000000);
    worker_running=1; assert(!pthread_create(&thread,NULL,worker,NULL));
    ctx.card_id=4348;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0); /* 8000 LP -> draw */
    assert(drawn[0]==1 && gained[0]==0 && drawn[1]==0);
    assert(g_tf1_diag_5g5_enter==1 && g_tf1_diag_5g5_request_ok==1);
    assert(g_tf1_diag_5g5_actions==1 && g_tf1_diag_5g2_resolve==1);
    life[0]=2000;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0); /* 2000 LP -> gain */
    assert(drawn[0]==1 && gained[0]==1200);
    ctx.source_event=1;life[1]=1000;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0); /* opponent becomes controller */
    assert(gained[1]==1200 && gained[0]==1200);
    ctx.card_id=4349;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0); /* Lua error => no native mutations */
    assert(drawn[0]==1 && gained[1]==1200);
    assert(tf1_lua_native_resolve(&ctx,NULL)==0); /* callback disabled, no more actions */
    worker_running=0;assert(!pthread_join(thread,NULL));
    /* No worker: request must time out, never execute the Lua VM on this thread
     * or apply commands. Then a new request must not leave the mailbox wedged. */
    ctx.card_id=4348;
    { Tf1LuaRuntimeSnapshot req={0}; Tf1LuaRuntimeReply reply={0};
      req.card_id=4348; req.controller=1; req.opponent=0;
      req.player_lp=1000; req.opponent_lp=3000;
      req.generation=tf1_lua_duel_generation();
      assert(tf1_lua_runtime_request(&req,&reply)==-3);
      assert(tf1_lua_runtime_request(&req,&reply)==-3);
    }
    assert(gained[1]==1200 && drawn[0]==1);
    tf1_lua_duel_end();tf1_registry_clear();tf1_lua_stop();
    /* Also exercise the exact published Lua example (not just generated fixtures). */
    assert(tf1_lua_start()==0);
    assert(tf1_lua_load_card(4348,"examples/5G5_0_4348/effect.lua")==1);
    assert(tf1_lua_native_program_find(4348)->runtime_mode==1);
    tf1_lua_stop();
    remove("build/5g5_dynamic.lua");remove("build/5g5_invalid.lua");
    puts("5G5 runtime context host PASS, published script accepted");return 0;
}
