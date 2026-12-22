#include "tf1_lua_engine.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void put(const char *path, const char *data) {
    FILE *f = fopen(path, "wb");
    assert(f && fwrite(data, 1, strlen(data), f) == strlen(data));
    assert(fclose(f) == 0);
}
int main(void) {
    const char *path = "build/tf1_5f1_host_effect.lua";
    const char *script =
        "assert(tf1.bridge_version==1 and tf1.card_id==6830)\n"
        "assert(not tf1.duel_active() and tf1.duel_generation()==0)\n"
        "local starts=0; local ends=0; local probes=0\n"
        "return { card_id=6830,\n"
        " on_duel_start=function(e) starts=starts+1; assert(e.kind=='on_duel_start' and e.generation==starts and e.card_id==6830); assert(tf1.duel_active() and tf1.duel_generation()==starts) end,\n"
        " on_duel_end=function(e) ends=ends+1; assert(e.kind=='on_duel_end' and e.generation==ends); assert(not tf1.duel_active() and tf1.duel_generation()==ends) end,\n"
        " on_fusion_summoned=function(e) probes=probes+1; assert(tf1.duel_active() and e.kind=='fusion_summoned' and e.card_id==6830 and e.generation==starts); assert(e.controller==0 or e.controller==1); return e.controller==0 end }\n";
    const char *bad_return =
        "return {card_id=6831, on_fusion_summoned=function(e) return 'invalid' end}\n";
    const char *loop =
        "return {card_id=6832, on_fusion_summoned=function(e) while true do end end}\n";
    const char *independent =
        "return {card_id=6833, on_duel_start=function(e) assert(tf1.duel_active() and tf1.duel_generation()==e.generation) end, on_duel_end=function(e) assert(not tf1.duel_active()) end, on_fusion_summoned=function(e) return false end}\n";
    assert(tf1_lua_observe_fusion(6830,0)==-1);
    assert(tf1_lua_start()==0);
    put(path, script); assert(tf1_lua_load_card(6830,path)==1);
    put(path, bad_return); assert(tf1_lua_load_card(6831,path)==1);
    put(path, loop); assert(tf1_lua_load_card(6832,path)==1);
    put(path, independent); assert(tf1_lua_load_card(6833,path)==1);
    assert(tf1_lua_loaded_count()==4);
    assert(tf1_lua_observe_fusion(6830,0)==-1);
    for (unsigned i=0;i<3;i++) {
        tf1_lua_duel_begin((uint32_t)(0x0a147300u + i*0x1000u));
        assert(tf1_lua_duel_generation()==i+1);
        assert(tf1_lua_observe_fusion(6830,2)==-1);
        assert(tf1_lua_observe_fusion(9999,0)==-2);
        assert(tf1_lua_observe_fusion(6830,0)==1);
        assert(tf1_lua_observe_fusion(6830,1)==0);
        assert(tf1_lua_observe_fusion(6833,0)==0);
        if (i==0) {
            assert(tf1_lua_observe_fusion(6831,0)==-5);
            assert(tf1_lua_observe_fusion(6832,0)==-4);
        }
        assert(tf1_lua_observe_fusion(6831,0)==0);
        assert(tf1_lua_observe_fusion(6832,0)==0);
        tf1_lua_duel_end();
        assert(tf1_lua_observe_fusion(6830,0)==-1);
    }
    tf1_lua_stop();
    assert(tf1_lua_loaded_count()==0);
    assert(tf1_lua_observe_fusion(6830,0)==-1);
    remove(path);
    puts("5F1 worker-only Lua bridge host integration PASS");
    return 0;
}
