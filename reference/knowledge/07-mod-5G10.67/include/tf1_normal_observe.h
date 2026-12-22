#ifndef TF1_NORMAL_OBSERVE_H
#define TF1_NORMAL_OBSERVE_H
#include <stdint.h>
#include "tf1_lua_native.h"
/* 5G10.65: The original queue copies arg3 to Tf1EffectContext.event_payload
 * (EU +0x49DB0). Bits 0..8 serial, 9 player, 10..22 card ID;
 * bits 24..31 tag. No pointer, actor slot or Lua value crosses to G1. */
#define TF1_OBSERVE_TAG UINT32_C(0xA5000000)
static inline uint32_t tf1_observe_pack(unsigned card_id,unsigned player,unsigned serial) {
    return (card_id>=1u && card_id<=8191u && player<=1u && serial<=511u)
        ? TF1_OBSERVE_TAG | ((uint32_t)card_id<<10) | ((uint32_t)player<<9) | (uint32_t)serial : 0u;
}
static inline int tf1_observe_unpack(uint32_t payload,unsigned *card_id,unsigned *player,unsigned *serial) {
    unsigned id;
    if ((payload & UINT32_C(0xFF800000)) != TF1_OBSERVE_TAG) return 0;
    id=(payload>>10)&0x1FFFu;
    if (!id) return 0;
    if(card_id)*card_id=id;
    if(player)*player=(payload>>9)&1u;
    if(serial)*serial=payload&511u;
    return 1;
}
static inline unsigned tf1_normal_observe_scope(const Tf1LuaNativeProgram *plan) {
    return plan && plan->observe_normal ? plan->observe_normal : TF1_LUA_OBSERVE_SELF;
}
static inline unsigned tf1_observe_scope(const Tf1LuaNativeProgram *plan,unsigned code) {
    if (!plan) return TF1_LUA_OBSERVE_SELF;
    if (code==TF1_NATIVE_EVENT_NORMAL_SUMMON) return tf1_normal_observe_scope(plan);
    if (code==TF1_NATIVE_EVENT_FLIP_SUMMON) return plan->observe_flip ? plan->observe_flip : TF1_LUA_OBSERVE_SELF;
    if (code==TF1_NATIVE_EVENT_SPECIAL_SUMMON) return plan->observe_special ? plan->observe_special : TF1_LUA_OBSERVE_SELF;
    return TF1_LUA_OBSERVE_SELF;
}
static inline int tf1_summon_observe_allows(const Tf1LuaNativeProgram *plan,unsigned code,int is_other) {
    unsigned scope=tf1_observe_scope(plan,code);
    return plan && (scope==TF1_LUA_OBSERVE_ANY || scope==(is_other?TF1_LUA_OBSERVE_OTHER:TF1_LUA_OBSERVE_SELF));
}
/* Keep legacy C fixtures source-compatible. */
static inline int tf1_normal_observe_allows(const Tf1LuaNativeProgram *plan,int is_other) {
    return tf1_summon_observe_allows(plan,TF1_NATIVE_EVENT_NORMAL_SUMMON,is_other);
}
/* Original Normal+other +0xB97F4 dispatch uses Group1, code6 and observer location. */
#define TF1_OBSERVE_REQUEST_BASE UINT32_C(0x0C200000)
static inline uint32_t tf1_observe_request_event(unsigned code,unsigned id,unsigned player,unsigned pos) {
    return (code>=TF1_NATIVE_EVENT_NORMAL_SUMMON && code<=TF1_NATIVE_EVENT_SPECIAL_SUMMON &&
            id>=1u && id<=8191u && player<=1u && pos<5u)
        ? ((uint32_t)code<<25) | UINT32_C(0x00200000) |
          ((uint32_t)player<<31) | ((uint32_t)pos<<16) | (uint32_t)id : 0u;
}
static inline uint32_t tf1_observe_request(unsigned id,unsigned player,unsigned pos) {
    return tf1_observe_request_event(TF1_NATIVE_EVENT_NORMAL_SUMMON,id,player,pos);
}
/* Called by native callback thread. Historical self producer remains untouched. */
void tf1_onp_prepare(void);
unsigned tf1_onp_count(void);
uint32_t tf1_onp_native_jal(uintptr_t base); /* relocated original PRX call */
int tf1_onp_native_site_matches(uintptr_t base,uint32_t jal,uint32_t delay);
int tf1_onp_install(uintptr_t base,uint32_t text_size);
/* Independent opt-in hooks; failure cannot disable established self producers. */
unsigned tf1_onp_flip_count(void);
unsigned tf1_onp_special_count(void);
int tf1_onp_install_flip(uintptr_t base,uint32_t text_size);
int tf1_onp_install_special(uintptr_t base,uint32_t text_size);
void tf1_onp_dispatch_flip(int summoned_player,int summoned_position);
int tf1_onp_dispatch_special(uint32_t request,uint32_t serial,uint32_t native_payload);
void tf1_onp_forget(void);
void tf1_onp_worker_tick(void);
void tf1_onp_dispatch(int summoned_player,int summoned_position);
#ifdef TF1_HOST_TEST
void tf1_onp_test_dispatch(int summoned_player,int summoned_position);
void tf1_onp_test_bind(void (*original)(int,int),int (*queue)(uint32_t,uint32_t,uint32_t));
void tf1_onp_test_bind_extended(void (*original)(int,int),int (*queue)(uint32_t,uint32_t,uint32_t));
#endif
#endif
