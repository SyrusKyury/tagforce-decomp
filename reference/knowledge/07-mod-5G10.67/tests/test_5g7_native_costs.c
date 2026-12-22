/* 5G7: three declarative native cost kinds, correct slot wiring and separation
 * from resolve. Native primitives are mocked only at the SDK boundary. */
#include "tf1_lua_engine.h"
#include "tf1_lua_native.h"
#include "tf1_registry.h"
#include "tf1_api.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>

static volatile int worker_running;
static void *worker(void *arg) { (void)arg;while(worker_running) {tf1_lua_runtime_worker_tick();usleep(1000);} return NULL; }
static int lp[2]={8000,8000};
static unsigned resources[2][3]={{3,2,0},{2,3,0}};
static unsigned checks, payments, last_kind, last_amount, last_player, draws;
static void write_script(const char *path,const char *src) {
    FILE *f=fopen(path,"wb"); assert(f);
    assert(fwrite(src,1,strlen(src),f)==strlen(src));assert(!fclose(f));
}
int get_effect_controller(const Tf1EffectContext *c) {return c->source_event&1u;}
int get_effect_opponent(const Tf1EffectContext *c) {return get_effect_controller(c)^1;}
int get_lifepoints(int p) {return lp[p];}
Tf1Status effect_gain_lifepoints_for_player(int p,unsigned n) {lp[p]+=(int)n;return TF1_STATUS_OK;}
Tf1Status effect_draw_for_player(int p,unsigned n) {(void)p;draws+=n;return TF1_STATUS_OK;}
Tf1Status effect_gain_lifepoints(Tf1EffectContext *c,unsigned n) {return effect_gain_lifepoints_for_player(get_effect_controller(c),n);}
Tf1Status effect_draw(Tf1EffectContext *c,unsigned n) {return effect_draw_for_player(get_effect_controller(c),n);}
int tf1_spell_cost_is_feasible(const Tf1EffectContext *c,const Tf1SpellCost *cost) {
    unsigned p=(unsigned)get_effect_controller(c);
    ++checks; assert(cost && p<=1);
    switch(cost->kind) {
    case TF1_SPELL_COST_LIFEPOINTS: return lp[p]>(int)cost->amount;
    case TF1_SPELL_COST_DISCARD: return resources[p][0]>=cost->amount;
    case TF1_SPELL_COST_RELEASE: return resources[p][1]>=cost->amount;
    default: return 0;
    }
}
int tf1_spell_prepare_cost(Tf1EffectContext *c,const Tf1SpellCost *cost) {
    unsigned p=(unsigned)get_effect_controller(c);
    assert(tf1_spell_cost_is_feasible(c,cost));
    ++payments;last_kind=(unsigned)cost->kind;last_amount=cost->amount;last_player=p;
    if(cost->kind==TF1_SPELL_COST_LIFEPOINTS)lp[p]-=(int)cost->amount;
    if(cost->kind==TF1_SPELL_COST_DISCARD)resources[p][0]-=cost->amount;
    if(cost->kind==TF1_SPELL_COST_RELEASE)resources[p][1]-=cost->amount;
    return 1;
}
static void invalid(const char *src) {
    assert(tf1_lua_start()==0);
    write_script("build/5g7_cost_invalid.lua",src);
    assert(tf1_lua_load_card(4348,"build/5g7_cost_invalid.lua")<0);
    assert(tf1_lua_native_program_count()==0);
    tf1_lua_stop();
}
static void test_cost(const char *name, Tf1SpellCostKind kind,unsigned amount,unsigned controller) {
    char src[400];Tf1EffectContext c={0}; const Tf1LuaNativeProgram *program;
    unsigned previous_payments=payments, previous_draws=draws;
    assert(snprintf(src,sizeof(src),
        "return effect{card_id=4348,cost={%s(%u)},resolve={draw(1)}}",name,amount)>0);
    assert(tf1_lua_start()==0);
    write_script("build/5g7_cost.lua",src);
    assert(tf1_lua_load_card(4348,"build/5g7_cost.lua")==1);
    program=tf1_lua_native_program_find(4348);
    assert(program && program->cost.kind==kind && program->cost.amount==amount);
    assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);
    assert(g_tf1_custom_group_count[0]==1);
    assert(g_tf1_custom_group_table[0][0].slot2==(uint32_t)(uintptr_t)&tf1_lua_native_check_cost);
    assert(g_tf1_custom_group_table[0][0].slot3==(uint32_t)(uintptr_t)&tf1_lua_native_prepare_cost);
    assert(g_tf1_custom_group_table[0][0].slot4==0); /* no false selection claim */
    c.card_id=4348;c.source_event=controller;
    assert(tf1_lua_native_check_cost(&c,0)==1);
    assert(payments==previous_payments); /* slot2 must never charge */
    assert(tf1_lua_native_prepare_cost(&c,NULL)==1);
    assert(payments==previous_payments+1);
    assert(last_kind==(unsigned)kind && last_amount==amount && last_player==controller);
    assert(tf1_lua_native_resolve(&c,NULL)==0);
    assert(payments==previous_payments+1 && draws==previous_draws+1); /* slot0 only draws */
    tf1_registry_clear();tf1_lua_stop();
}
int main(void) {
    Tf1EffectContext c={0};c.card_id=4348;
    invalid("return effect{card_id=4348,cost={pay_lp(0)},resolve={draw(1)}}");
    invalid("return effect{card_id=4348,cost={discard(6)},resolve={draw(1)}}");
    invalid("return effect{card_id=4348,cost={release(0)},resolve={draw(1)}}");
    invalid("return effect{card_id=4348,cost={discard(1,'opponent')},resolve={draw(1)}}");
    invalid("return effect{card_id=4348,cost={release(1),pay_lp(100)},resolve={draw(1)}}");
    invalid("return effect{card_id=4348,cost={{op='discard',amount=1,player='opponent'}},resolve={draw(1)}}");
    invalid("return effect{card_id=4348,cost={foo=discard(1)},resolve={draw(1)}}");
    invalid("return effect{card_id=4348,cost={pay_lp(100)},select={1},resolve={draw(1)}}");
    test_cost("pay_lp",TF1_SPELL_COST_LIFEPOINTS,500,0);
    test_cost("discard",TF1_SPELL_COST_DISCARD,1,0);
    test_cost("release",TF1_SPELL_COST_RELEASE,2,1);
    assert(lp[0]==7500 && resources[0][0]==2 && resources[1][1]==1);
    /* Full dynamic resolver + native cost in one program (5G.6.4 baseline).
     * Still only slot3 is allowed to pay; runtime ctx only decides the effect. */
    {
        Tf1EffectContext dynamic={0};pthread_t thread;unsigned before=payments;
        const char *src="return effect{card_id=4348,cost={pay_lp(300)},"
            "resolve=function(ctx) if ctx.player.lp<=4000 then "
            "ctx:gain_lp(1200) else ctx:draw(1) end end}";
        assert(tf1_lua_start()==0);
        write_script("build/5g7_dynamic.lua",src);
        assert(tf1_lua_load_card(4348,"build/5g7_dynamic.lua")==1);
        assert(tf1_lua_native_program_find(4348)->runtime_mode==1);
        assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);
        assert(g_tf1_custom_group_table[0][0].slot3==(uint32_t)(uintptr_t)&tf1_lua_native_prepare_cost);
        dynamic.card_id=4348;dynamic.source_event=1;
        lp[1]=3500;
        tf1_lua_duel_begin(0x09000000);
        worker_running=1;assert(!pthread_create(&thread,NULL,worker,NULL));
        assert(tf1_lua_native_check_cost(&dynamic,0)==1);
        assert(tf1_lua_native_prepare_cost(&dynamic,NULL)==1);
        assert(lp[1]==3200 && payments==before+1);
        assert(tf1_lua_native_resolve(&dynamic,NULL)==0);
        assert(lp[1]==4400 && payments==before+1);
        worker_running=0;assert(!pthread_join(thread,NULL));
        tf1_lua_duel_end();tf1_registry_clear();tf1_lua_stop();
        remove("build/5g7_dynamic.lua");
    }
    /* No amount of source-code Lua can call a native cost without a registered plan. */
    assert(tf1_lua_native_check_cost(&c,0)==0);
    assert(tf1_lua_native_prepare_cost(&c,NULL)==0);
    remove("build/5g7_cost.lua"); remove("build/5g7_cost_invalid.lua");
    puts("5G7 native costs: validation, LP/discard/release, slot2/3, controller, no re-payment PASS");
    return 0;
}
