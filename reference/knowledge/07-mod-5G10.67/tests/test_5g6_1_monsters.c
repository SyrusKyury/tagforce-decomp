#include "tf1_lua_engine.h"
#include "tf1_lua_native.h"
#include "tf1_registry.h"
#include "tf1_5g2_diag.h"
#include "tf1_field_algorithms.h"
#include "tf1_state.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static volatile int running;
static unsigned drawn[2], gained[2], collect_calls, state_calls;
static int lp[2]={8000,8000};
static int stale, bad_query, fail_stats, bad_face, hide_foe;
static int foe_atk=2000;
static void script(const char *path,const char *content) {
    FILE *f=fopen(path,"wb");assert(f);assert(fwrite(content,1,strlen(content),f)==strlen(content));assert(fclose(f)==0);
}
static void *worker(void *ignored) {
    (void)ignored;
    while(running) { tf1_lua_runtime_worker_tick();usleep(1000); }
    return NULL;
}
int get_effect_controller(const Tf1EffectContext *ctx) {return ctx->source_event&1u;}
int get_effect_opponent(const Tf1EffectContext *ctx) {return get_effect_controller(ctx)^1;}
int get_lifepoints(int player) {return lp[player];}
Tf1Status effect_gain_lifepoints_for_player(int player,unsigned amount) {gained[player]+=amount;return TF1_STATUS_OK;}
Tf1Status effect_draw_for_player(int player,unsigned amount) {drawn[player]+=amount;return TF1_STATUS_OK;}
Tf1Status effect_gain_lifepoints(Tf1EffectContext *ctx,unsigned n) {return effect_gain_lifepoints_for_player(get_effect_controller(ctx),n);}
Tf1Status effect_draw(Tf1EffectContext *ctx,unsigned n) {return effect_draw_for_player(get_effect_controller(ctx),n);}
int tf1_spell_cost_is_feasible(const Tf1EffectContext *ctx,const Tf1SpellCost *cost) {(void)ctx;(void)cost;return 1;}
int tf1_spell_prepare_cost(Tf1EffectContext *ctx,const Tf1SpellCost *cost) {(void)ctx;(void)cost;return 1;}
/* Mocks mirror contract of previously reverse-engineered field API. */
Tf1Status tf1_collect_monsters(Tf1EffectContext *ctx,const Tf1MonsterQuery *q,Tf1FieldIdentity out[10],unsigned *count) {
    int self=get_effect_controller(ctx);
    ++collect_calls;
    if (q->sides!=3 || q->face!=-1 || q->battle!=-1 || q->exclude_source || bad_query) return TF1_STATUS_ENGINE_UNAVAILABLE;
    out[0]=(Tf1FieldIdentity){.card_id=6830,.serial=12,.player=(uint8_t)self,.position=0};
    out[1]=(Tf1FieldIdentity){.card_id=6002,.serial=13,.player=(uint8_t)(self^1),.position=1}; /* hidden */
    out[2]=(Tf1FieldIdentity){.card_id=6831,.serial=14,.player=(uint8_t)(self^1),.position=2};
    *count=3;
    return TF1_STATUS_OK;
}
Tf1Status tf1_revalidate_field_identity(const Tf1FieldIdentity *identity) {
    if (stale && identity->card_id==6831) return TF1_STATUS_TARGET_UNAVAILABLE;
    return TF1_STATUS_OK;
}
Tf1FaceState get_field_face_state(int player,int position) {
    (void)player;
    if (bad_face && position==1) return TF1_FACE_STATE_UNKNOWN;
    return position==1 || (hide_foe && position==2) ? TF1_FACE_STATE_DOWN : TF1_FACE_STATE_UP;
}
int get_card_base_atk(uint16_t id) {return id==6830?2500:1800;}
int get_card_base_def(uint16_t id) {return id==6830?1500:1200;}
Tf1Status tf1_read_effective_monster_state(const Tf1FieldIdentity *id,Tf1EffectiveMonsterState *out) {
    ++state_calls;
    if (fail_stats && id->card_id==6831) return TF1_STATUS_TARGET_UNAVAILABLE;
    *out=(Tf1EffectiveMonsterState){.attack=id->card_id==6830?3100:foe_atk,.defense=1500,.level=7,.type=1,.attribute=4};
    return TF1_STATUS_OK;
}

int main(void) {
    Tf1EffectContext ctx={0};
    pthread_t worker_thread;
    assert(tf1_lua_start()==0);
    script("build/5g61_monsters.lua",
        "return effect { card_id=4348, resolve=function(ctx) "
        "local own=ctx:monsters();local foe=ctx:monsters('opponent');local both=ctx:monsters('both') "
        "assert(#own==1 and #foe==2 and #both==3) "
        "assert(own[1].id==6830 and own[1].atk==3100 and own[1].base_atk==2500) "
        "assert(own[1].position==0 and own[1].side=='self' and own[1].player==ctx.player.index) "
        "assert(foe[1].face_up==false and foe[1].id==nil and foe[1].atk==nil and foe[1].base_atk==nil) "
        "assert(foe[1].position==1 and foe[1].player==ctx.opponent.index) "
        "assert(foe[2].face_up and foe[2].atk==2000 and foe[2].level==7 and foe[2].type==1 and foe[2].attribute==4) "
        "assert(count(both)==3 and all(both,function(m) return m.position>=0 end)) "
        "assert(any(foe,function(m) return m.atk and m.atk>=2000 end)) "
        "assert(#filter(both,function(m) return m.face_up end)==2) "
        "assert(sum(both,function(m) return m.atk or 0 end)==5100) "
        "assert(find(foe,function(m) return m.id==6831 end).position==2) "
        "assert(count(both)==3 and count(foe)==2) "
        "assert(count(foe,function(m) return m.face_up end)==1) "
        "assert(any(foe,function(m) return m.atk==2000 end)) "
        "assert(any(own,function(m) return m.atk==3100 end)) "
        "assert(not any(foe,function(m) return m.atk==3100 end)) "
        "local strongest,idx=max_by(foe,function(m) return m.atk end) "
        "assert(strongest.id==6831 and idx==2 and strongest.atk==2000) "
        "assert(min_by(foe,function(m) return m.atk end).id==6831) "
        "assert(max_by(filter(foe,function(m) return m.atk and m.atk>4000 end),function(m) return m.atk end)==nil) "
        "assert(ctx.has_monster==nil and ctx.monster_count==nil and ctx.strongest_monster==nil and ctx.weakest_monster==nil) "
        "assert(tf1.has_monster==nil and tf1.monster_count==nil and tf1.strongest_monster==nil and tf1.weakest_monster==nil) "
        "local best,ix,score=max_by({{n=1},{n=8},{n=5}},function(m) return m.n end) "
        "assert(best.n==8 and ix==2 and score==8) "
        "local low,li,ls=min_by({{n=nil},{n=8},{n=5}},function(m) return m.n end) "
        "assert(low.n==5 and li==3 and ls==5) "
        "assert(max_by({false},function() return nil end)==nil) "
        "local valid=pcall(function() max_by({1},function() return 'x' end) end);assert(not valid) "
        "local ok=pcall(function() ctx:monsters('bad') end);assert(not ok) "
        "ok=pcall(function() ctx:monsters(3) end);assert(not ok) "
        "ctx:draw(1) "
        "end }"
    );
    assert(tf1_lua_load_card(4348,"build/5g61_monsters.lua")==1);
    assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);
    tf1_lua_duel_begin(0x09000000);
    running=1;assert(!pthread_create(&worker_thread,NULL,worker,NULL));
    ctx.card_id=4348;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0);
    assert(drawn[0]==1 && gained[0]==0 && collect_calls==1 && state_calls==2);
    ctx.source_event=1;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0);
    assert(drawn[1]==1 && collect_calls==2);
    /* Failure to construct a complete snapshot means no worker requests/actions. */
    stale=1;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0);
    assert(drawn[1]==1 && collect_calls==3);
    stale=0;bad_face=1;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0);
    assert(drawn[1]==1);
    bad_face=0;bad_query=1;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0);
    assert(drawn[1]==1);
    bad_query=0;
    running=0;assert(!pthread_join(worker_thread,NULL));
    tf1_lua_duel_end();tf1_registry_clear();tf1_lua_stop();
    /* Stats-unavailable must be explicitly absent, never silently replaced by base ATK. */
    assert(tf1_lua_start()==0);
    script("build/5g61_nostats.lua",
        "return effect {card_id=4348,resolve=function(ctx) "
        "local m=ctx:monsters('opponent')[2];assert(m.id==6831 and m.atk==nil and m.base_atk==1800) "
        "ctx:gain_lp(200) end}"
    );
    assert(tf1_lua_load_card(4348,"build/5g61_nostats.lua")==1);
    assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);tf1_lua_duel_begin(0x09000000);
    fail_stats=1;running=1;assert(!pthread_create(&worker_thread,NULL,worker,NULL));
    ctx.source_event=0;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0 && gained[0]==200);
    running=0;assert(!pthread_join(worker_thread,NULL));
    tf1_lua_duel_end();tf1_registry_clear();tf1_lua_stop();
    /* The exact published smoke-test effect, not only inline generated scripts. */
    assert(tf1_lua_start()==0);
    assert(tf1_lua_load_card(4348,"examples/5G6_1_4348/effect.lua")==1);
    assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);tf1_lua_duel_begin(0x09000000);
    running=1;assert(!pthread_create(&worker_thread,NULL,worker,NULL));
    fail_stats=0;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0);
    assert(drawn[0]==2); /* earlier draw once + this face-up ATK >=2000 */
    fail_stats=1;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0);
    assert(gained[0]==1400); /* earlier 200 + current fallback 1200 */
    running=0;assert(!pthread_join(worker_thread,NULL));
    tf1_lua_duel_end();tf1_registry_clear();tf1_lua_stop();
    remove("build/5g61_monsters.lua");remove("build/5g61_nostats.lua");
    /* 5G6.4: the exact shipped minimal-API batch example, with four field scenarios and
     * a reverse-controller check, all using the real Lua worker/SDK mock. */
    assert(tf1_lua_start()==0);
    assert(tf1_lua_load_card(4348,"examples/5G6_4_4348/effect.lua")==1);
    assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);tf1_lua_duel_begin(0x09000000);
    running=1; assert(!pthread_create(&worker_thread,NULL,worker,NULL));
    ctx.source_event=0;ctx.card_id=4348;fail_stats=0;hide_foe=0;
    foe_atk=2600;
    {unsigned before=drawn[0];assert(tf1_lua_native_resolve(&ctx,NULL)==0);assert(drawn[0]==before+2);}
    foe_atk=2200;
    {unsigned before=drawn[0];assert(tf1_lua_native_resolve(&ctx,NULL)==0);assert(drawn[0]==before+1);}
    foe_atk=1900;
    {unsigned before=gained[0];assert(tf1_lua_native_resolve(&ctx,NULL)==0);assert(gained[0]==before+1200);}
    foe_atk=2600;hide_foe=1;
    {unsigned before=gained[0];assert(tf1_lua_native_resolve(&ctx,NULL)==0);assert(gained[0]==before+1200);}
    hide_foe=0;fail_stats=1;
    {unsigned before=gained[0];assert(tf1_lua_native_resolve(&ctx,NULL)==0);assert(gained[0]==before+1200);}
    fail_stats=0;foe_atk=2600;ctx.source_event=1;
    {unsigned before=drawn[1];assert(tf1_lua_native_resolve(&ctx,NULL)==0);assert(drawn[1]==before+2);}
    running=0;assert(!pthread_join(worker_thread,NULL));
    tf1_lua_duel_end();tf1_registry_clear();tf1_lua_stop();
    puts("5G6.4 minimal monster query PASS (range branches, covered cards, unknown stats, controller swap)");
    puts("5G6.1 monster snapshots PASS (hidden-card masking, effective stats, generic collections, controller swap, fail-closed)");
    return 0;
}
