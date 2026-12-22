#include "tf1_lua_engine.h"
#include "tf1_lua_native.h"
#include "tf1_registry.h"
#include "tf1_spell_program.h"
#include "tf1_api.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static unsigned gained[2], drawn[2], resolutions;
#ifdef TF1_LUA_COST_V1
/* Test the shared SDK cost adapter contract, not a second payment implementation.
 * Production tf1_spell_* functions are already validated in test_spell_authoring. */
static unsigned cost_checks, cost_calls, last_cost_amount, current_lp=4000;
int tf1_spell_cost_is_feasible(const Tf1EffectContext *ctx,const Tf1SpellCost *cost) {
    assert(ctx && cost && cost->kind==TF1_SPELL_COST_LIFEPOINTS);
    ++cost_checks;
    return current_lp > cost->amount;
}
int tf1_spell_prepare_cost(Tf1EffectContext *ctx,const Tf1SpellCost *cost) {
    assert(ctx && cost && cost->kind==TF1_SPELL_COST_LIFEPOINTS);
    ++cost_calls;
    last_cost_amount=cost->amount;
    assert(current_lp > cost->amount);
    current_lp-=cost->amount;
    return 1;
}
#endif

static void put(const char *p,const char *src) {
    FILE *f=fopen(p,"wb");assert(f);assert(fwrite(src,1,strlen(src),f)==strlen(src));assert(!fclose(f));
}
int get_effect_opponent(const Tf1EffectContext *ctx) {
    assert(ctx);
    return ((int)(ctx->source_event & 1u)) ^ 1;
}
Tf1Status effect_gain_lifepoints_for_player(int player, unsigned n) {
    assert(player==0 || player==1); gained[player]+=n; ++resolutions; return TF1_STATUS_OK;
}
Tf1Status effect_draw_for_player(int player, unsigned n) {
    assert(player==0 || player==1); drawn[player]+=n; ++resolutions; return TF1_STATUS_OK;
}
Tf1Status effect_gain_lifepoints(Tf1EffectContext *ctx, unsigned n) {
    assert(ctx && (ctx->card_id==4348 || ctx->card_id==4349));
    return effect_gain_lifepoints_for_player((int)(ctx->source_event&1u),n);
}
Tf1Status effect_draw(Tf1EffectContext *ctx, unsigned n) {
    assert(ctx && (ctx->card_id==4348 || ctx->card_id==4349));
    return effect_draw_for_player((int)(ctx->source_event&1u),n);
}
int tf1_spell_accept_field_candidate(const Tf1SpellSelection *s,Tf1EffectContext *c,int p,int z) {
    (void)s;(void)c;(void)p;(void)z;return 0;
}
int tf1_spell_candidate_matches(const Tf1SpellSelection *s,uint16_t id) {
    (void)s;(void)id;return 0;
}
unsigned tf1_spell_enumerate_candidates(const Tf1SpellSelection *s,int p,Tf1CardPredicate f) {
    (void)s;(void)p;(void)f;return 0;
}
int main(void) {
    Tf1EffectContext ctx={0};
    unsigned group, i, entries=0;
    assert(tf1_lua_native_original_group(4348,&group) && group==0);
    assert(!tf1_lua_native_original_group(65535,&group));
    assert(tf1_lua_start()==0);
    /* Before any scripts: always keep vanilla, even though original fixture is compiled. */
    assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);
    for(i=0;i<4;++i) assert(g_tf1_custom_group_count[i]==0);
    put("build/5g3_invalid.lua","return effect { card_id=4348, cost={banish(1)}, resolve={gain_lp(1900)} }");
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")<0);
    assert(tf1_lua_native_program_count()==0);
    put("build/5g3_invalid.lua","return effect { card_id=4348, resolve={gain_lp(1900), choose(1)} }");
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")<0);
    put("build/5g3_invalid.lua","return effect { card_id=4348, resolve={gain_lp(1900),draw(1),gain_lp(100)} }");
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")==1);
    assert(tf1_lua_native_program_count()==1);
    assert(tf1_lua_native_program_find(4348)->count==3);
    assert(tf1_lua_native_program_find(4348)->operations[0].argument==1900);
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")==-2);
    put("build/5g3_second.lua","return effect { card_id=4349, resolve={draw(2)} }");
    assert(tf1_lua_load_card(4349,"build/5g3_second.lua")==1);
    assert(tf1_lua_native_program_count()==2);
    assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);
    for(i=0;i<4;++i) entries+=g_tf1_custom_group_count[i];
    assert(entries==2);
    ctx.card_id=4348;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0);
    assert(gained[0]==2000 && gained[1]==0 && drawn[0]==1 && drawn[1]==0 && resolutions==3);
    ctx.card_id=4349;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0);
    assert(gained[0]==2000 && gained[1]==0 && drawn[0]==3 && drawn[1]==0 && resolutions==4);
    ctx.card_id=4321;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0 && resolutions==4);
    for(i=0;i<3;++i) {
        tf1_lua_duel_begin(0x09000000+i*0x1000);
        assert(tf1_lua_native_program_count()==2);
        tf1_lua_duel_end();
    }
    tf1_registry_clear();
    tf1_lua_stop();
    assert(tf1_lua_native_program_count()==0);
    assert(tf1_lua_start()==0);
    assert(tf1_lua_native_scan_originals("build/5g3_nonexistent")==0);
    assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);
    for(i=0;i<4;++i) assert(g_tf1_custom_group_count[i]==0);
    assert(mkdir("build/5g3_cards",0700)==0);
    assert(mkdir("build/5g3_cards/4348",0700)==0);
    assert(mkdir("build/5g3_cards/4349",0700)==0);
    assert(mkdir("build/5g3_cards/6830",0700)==0);
    put("build/5g3_cards/4348/effect.lua","return effect { card_id=4348, resolve={gain_lp(1900)} }");
    put("build/5g3_cards/4349/effect.lua","return effect { card_id=4349, resolve={draw(1)} }");
    put("build/5g3_cards/6830/effect.lua","return effect { card_id=6830, resolve={gain_lp(99)} }");
    assert(tf1_lua_native_scan_originals("build/5g3_cards")==2);
    assert(tf1_lua_native_program_count()==2);
    assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);
    entries=0;
    for(i=0;i<4;++i) entries+=g_tf1_custom_group_count[i];
    assert(entries==2);
    tf1_lua_stop();
    assert(!remove("build/5g3_cards/4348/effect.lua"));
    assert(!remove("build/5g3_cards/4349/effect.lua"));
    assert(!remove("build/5g3_cards/6830/effect.lua"));
    assert(!rmdir("build/5g3_cards/4348"));
    assert(!rmdir("build/5g3_cards/4349"));
    assert(!rmdir("build/5g3_cards/6830"));
    assert(!rmdir("build/5g3_cards"));
    remove("build/5g3_invalid.lua");remove("build/5g3_second.lua");
    /* 5G3.2: authoring errors and malformed operation tables cannot silently change recipient. */
    assert(tf1_lua_start()==0);
    put("build/5g3_invalid.lua","return effect {card_id=4348,resolve={gain_lp(100, 'other')} }");
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")==-6);
    put("build/5g3_invalid.lua","return effect {card_id=4348,resolve={draw(1, 1)} }");
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")==-6);
    put("build/5g3_invalid.lua","return effect {card_id=4348,resolve={draw(1, nil)} }");
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")==-6);
    put("build/5g3_invalid.lua","return effect {card_id=4348,resolve={gain_lp(100, 'self', 'opponent')} }");
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")==-6);
    put("build/5g3_invalid.lua","return effect {card_id=4348,resolve={{op='draw',amount=1,player='other'}} }");
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")==-7);
    put("build/5g3_invalid.lua","return effect {card_id=4348,resolve={{op='draw',amount=1,player='self',extra=1}} }");
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")==-7);
    put("build/5g3_invalid.lua","return effect {card_id=4348,resolve={{op='draw',amount=1}} }");
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")==-7);
    assert(tf1_lua_native_program_count()==0);

    /* First source controller 0: defaults and explicit self act on player 0; opponent on 1. */
    put("build/5g3_invalid.lua", "return effect {card_id=4348, resolve={gain_lp(1900), draw(1, 'self'), gain_lp(300, 'opponent'), draw(2, 'opponent')} }");
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")==1);
    assert(tf1_lua_native_program_find(4348)->count==4);
    assert(tf1_lua_native_program_find(4348)->operations[0].player==TF1_LUA_PLAYER_SELF);
    assert(tf1_lua_native_program_find(4348)->operations[1].player==TF1_LUA_PLAYER_SELF);
    assert(tf1_lua_native_program_find(4348)->operations[2].player==TF1_LUA_PLAYER_OPPONENT);
    assert(tf1_lua_native_program_find(4348)->operations[3].player==TF1_LUA_PLAYER_OPPONENT);
    /* Second source controller 1: opponent resolves to player 0, not a hard-coded 1. */
    put("build/5g3_second.lua", "return effect {card_id=4349,resolve={draw(2,'opponent'),gain_lp(150,'opponent')} }");
    assert(tf1_lua_load_card(4349,"build/5g3_second.lua")==1);
    assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);
    ctx.source_event=0; ctx.card_id=4348;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0);
    ctx.source_event=1; ctx.card_id=4349;
    assert(tf1_lua_native_resolve(&ctx,NULL)==0);
    assert(gained[0]==4050 && gained[1]==300);
    assert(drawn[0]==6 && drawn[1]==2 && resolutions==10);
    tf1_lua_stop();
    remove("build/5g3_invalid.lua");remove("build/5g3_second.lua");
#ifdef TF1_LUA_COST_V1
    /* 5G4: invalid costs leave vanilla, no native entry published. */
    assert(tf1_lua_start()==0);
    put("build/5g3_invalid.lua","return effect{card_id=4348,cost={pay_lp(0)},resolve={draw(1)}}");
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")==-6);
    put("build/5g3_invalid.lua","return effect{card_id=4348,cost={pay_lp(300,'opponent')},resolve={draw(1)}}");
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")==-6);
    put("build/5g3_invalid.lua","return effect{card_id=4348,cost={pay_lp(16001)},resolve={draw(1)}}");
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")==-6);
    put("build/5g3_invalid.lua","return effect{card_id=4348,cost={pay_lp(100),pay_lp(200)},resolve={draw(1)}}");
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")==-7);
    put("build/5g3_invalid.lua","return effect{card_id=4348,cost=pay_lp(100),resolve={draw(1)}}");
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")==-7);
    put("build/5g3_invalid.lua","return effect{card_id=4348,cost={{op='pay_lp',amount=300,player='self'}},resolve={draw(1)}}");
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")==-7);
    put("build/5g3_invalid.lua","return effect{card_id=4348,cost={[2]=pay_lp(300)},resolve={draw(1)}}");
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")==-7);
    assert(tf1_lua_native_program_count()==0);
    assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);
    for(i=0;i<4;++i) assert(g_tf1_custom_group_count[i]==0);
    /* Exact one-cost plan, installed only in slot2+slot3 (not in resolve). */
    put("build/5g3_invalid.lua","return effect{card_id=4348,cost={pay_lp(300)},resolve={draw(1),gain_lp(1200)}}");
    assert(tf1_lua_load_card(4348,"build/5g3_invalid.lua")==1);
    assert(tf1_lua_native_program_count()==1);
    assert(tf1_lua_native_program_find(4348)->cost.kind==TF1_SPELL_COST_LIFEPOINTS);
    assert(tf1_lua_native_program_find(4348)->cost.amount==300);
    assert(tf1_registry_bind(0x09000000)==TF1_REGISTRY_OK);
    assert(g_tf1_custom_group_count[0]==1);
    assert(g_tf1_custom_group_table[0][0].slot2==(uint32_t)(uintptr_t)&tf1_lua_native_check_cost);
    assert(g_tf1_custom_group_table[0][0].slot3==(uint32_t)(uintptr_t)&tf1_lua_native_prepare_cost);
    assert(g_tf1_custom_group_table[0][0].slot4==0);
    ctx.source_event=0; ctx.card_id=4348;
    current_lp=300; assert(tf1_lua_native_check_cost(&ctx,0)==0 && cost_calls==0);
    current_lp=301; assert(tf1_lua_native_check_cost(&ctx,0)==1 && cost_calls==0);
    current_lp=4000; assert(tf1_lua_native_check_cost(&ctx,0)==1 && cost_calls==0);
    assert(tf1_lua_native_prepare_cost(&ctx,NULL)==1);
    assert(current_lp==3700 && last_cost_amount==300 && cost_calls==1 && cost_checks==4);
    assert(tf1_lua_native_resolve(&ctx,NULL)==0);
    assert(cost_calls==1); /* resolve never pays twice */
    tf1_lua_stop();
    remove("build/5g3_invalid.lua");
    puts("5G4 native fixed LP cost: validation, slot2/slot3, one payment, resolve separation PASS");
#endif
    puts("5G3.2 recipient self/opponent, validation, both controllers and multi-op tests PASS");
    return 0;
}
