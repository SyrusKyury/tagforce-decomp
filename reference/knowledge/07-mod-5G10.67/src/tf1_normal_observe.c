/* 5G10.67 native summon observers. Original Group-1 admission remains
 * authoritative. The three opt-in callsite hooks never modify the collector
 * or the queue's native implementation and never execute Lua in game callbacks.
 *
 * NORMAL +0x1E45C -> collector +0xB97F4, FLIP +0x1ED68 -> SAME collector.
 * SPECIAL +0x200A0 -> queue +0x49E40 is one verified code-8 producer,
 * NOT a claim of exhaustive coverage of every Special Summon route.
 */
#include <stdint.h>
#include "tf1_normal_observe.h"
#include "tf1_multi_trigger_probe.h"
#include "tf1_relations.h"
#include "tf1_api.h"
#include "tf1_engine.h"
#ifndef TF1_HOST_TEST
#include <pspkernel.h>
#endif
#define TF1_ONP_NORMAL_SITE 0x0001E45Cu
#define TF1_ONP_FLIP_SITE 0x0001ED68u
#define TF1_ONP_SPECIAL_SITE 0x000200A0u
#define TF1_ONP_COLLECTOR 0x000B97F4u
#define TF1_ONP_QUEUE 0x00049E40u
#define TF1_ONP_COLLECTOR_DELAY UINT32_C(0x00022F02)
#define TF1_ONP_SPECIAL_DELAY UINT32_C(0x304501FF)
#define TF1_ONP_EVENTS 3u
/* A native path must never become an implicit parallel global event bus.
 * Each dispatch is tied to an original JAL and calls that original exactly
 * once, with existing arguments and its original return semantics. */
static const unsigned s_event_codes[TF1_ONP_EVENTS] = {
    TF1_NATIVE_EVENT_NORMAL_SUMMON,TF1_NATIVE_EVENT_FLIP_SUMMON,TF1_NATIVE_EVENT_SPECIAL_SUMMON
};
static unsigned s_counts[TF1_ONP_EVENTS],s_installed[TF1_ONP_EVENTS],s_ticks;
static volatile uint32_t s_events[TF1_ONP_EVENTS],s_requests[TF1_ONP_EVENTS];
static volatile uint32_t s_queued[TF1_ONP_EVENTS],s_skipped[TF1_ONP_EVENTS];
static uint32_t s_logged_events[TF1_ONP_EVENTS],s_logged_requests[TF1_ONP_EVENTS];
static uint32_t s_logged_queued[TF1_ONP_EVENTS],s_logged_skipped[TF1_ONP_EVENTS];
static void (*s_collector)(int,int);
static int (*s_queue)(uint32_t,uint32_t,uint32_t);

uint32_t tf1_onp_native_jal(uintptr_t base) {
    return UINT32_C(0x0C000000) |
        (((uint32_t)(base+TF1_ONP_COLLECTOR)>>2)&UINT32_C(0x03FFFFFF));
}
int tf1_onp_native_site_matches(uintptr_t base,uint32_t jal,uint32_t delay) {
    return jal==tf1_onp_native_jal(base) && delay==TF1_ONP_COLLECTOR_DELAY;
}
void tf1_onp_prepare(void) {
    unsigned i,j;
    s_ticks=0u;s_collector=0;s_queue=0;
    for(j=0;j<TF1_ONP_EVENTS;++j) {
        s_counts[j]=s_installed[j]=0u;
        s_events[j]=s_requests[j]=s_queued[j]=s_skipped[j]=0u;
        s_logged_events[j]=s_logged_requests[j]=s_logged_queued[j]=s_logged_skipped[j]=0u;
    }
    for(i=0;i<tf1_mtp_count();++i) {
        uint16_t id=tf1_mtp_card_at(i);
        const Tf1LuaNativeProgram *p=tf1_lua_native_program_find(id);
        for(j=0;j<TF1_ONP_EVENTS;++j) {
            if(tf1_mtp_has_event(id,s_event_codes[j]) && p &&
               (tf1_observe_scope(p,s_event_codes[j])&TF1_LUA_OBSERVE_OTHER)) ++s_counts[j];
        }
    }
}
unsigned tf1_onp_count(void) {return s_counts[0];}
unsigned tf1_onp_flip_count(void) {return s_counts[1];}
unsigned tf1_onp_special_count(void) {return s_counts[2];}

static void tf1_onp_scan(int summoned_player,int summoned_position,
                        const Tf1FieldIdentity *subject,unsigned index) {
    unsigned owner,slot;
    uint32_t payload=tf1_observe_pack(subject->card_id,subject->player,subject->serial);
    unsigned code=s_event_codes[index];
    if(!payload){++s_skipped[index];return;}
    ++s_events[index];
    for(owner=0;owner<2u;++owner) for(slot=0;slot<5u;++slot) {
        Tf1FieldIdentity observer;
        const Tf1LuaNativeProgram *p;
        uint32_t request;
        if(owner==(unsigned)summoned_player && slot==(unsigned)summoned_position) continue;
        if(get_field_face_state((int)owner,(int)slot)!=TF1_FACE_STATE_UP ||
           tf1_capture_field_identity((int)owner,(int)slot,&observer)!=TF1_STATUS_OK) continue;
        if(observer.player==subject->player && observer.serial==subject->serial) continue;
        if(!tf1_mtp_has_event(observer.card_id,code)) continue;
        p=tf1_lua_native_program_find(observer.card_id);
        if(!p || !(tf1_observe_scope(p,code)&TF1_LUA_OBSERVE_OTHER)) continue;
        request=tf1_observe_request_event(code,observer.card_id,owner,slot);
        if(!request) continue;
        ++s_requests[index];
        if(s_queue(request,observer.serial,payload)) ++s_queued[index];
    }
}
static void tf1_onp_field_dispatch(int player,int position,unsigned index) {
    Tf1FieldIdentity subject;
    int valid=player>=0 && player<=1 && position>=0 && position<5 &&
        tf1_capture_field_identity(player,position,&subject)==TF1_STATUS_OK;
    /* Preserve Burattinaio Misterioso and every original collector outcome. */
    if(s_collector) s_collector(player,position);
    if(!s_installed[index] || !s_queue || !valid) {++s_skipped[index];return;}
    tf1_onp_scan(player,position,&subject,index);
}
void tf1_onp_dispatch(int player,int position) { tf1_onp_field_dispatch(player,position,0u); }
void tf1_onp_dispatch_flip(int player,int position) { tf1_onp_field_dispatch(player,position,1u); }

int tf1_onp_dispatch_special(uint32_t request,uint32_t serial,uint32_t native_payload) {
    Tf1FieldIdentity subject;
    unsigned player=(request>>31)&1u,position=(request>>16)&31u,id=request&0x1FFFu;
    int valid= ((request>>25)&63u)==TF1_NATIVE_EVENT_SPECIAL_SUMMON &&
        (request&UINT32_C(0x00200000))!=0 && position<5u && id!=0u && serial<=511u &&
        tf1_capture_field_identity((int)player,(int)position,&subject)==TF1_STATUS_OK &&
        subject.card_id==id && subject.serial==serial;
    /* Do NOT rewrite the original method/flags/payload. Native queue always
     * sees the exact three arguments it would have received before the hook. */
    int outcome=s_queue ? s_queue(request,serial,native_payload) : 0;
    if(!s_installed[2] || !valid || !s_queue) {++s_skipped[2];return outcome;}
    tf1_onp_scan((int)player,(int)position,&subject,2u);
    return outcome;
}

static int tf1_onp_install_one(uintptr_t base,uint32_t size,unsigned index,
                               unsigned site_offset,unsigned target_offset,
                               uint32_t delay,uintptr_t hook) {
    volatile uint32_t *site;
    uint32_t patched,original_call;
#ifndef TF1_HOST_TEST
    unsigned irq;
#endif
    if(s_installed[index]) return -10;
    if(!s_counts[index]) return 1;
    if(!base || (base&3u) || size<=site_offset+8u ||
       size<=TF1_ONP_QUEUE+4u || size<=TF1_ONP_COLLECTOR+4u) return -1;
    if(((base+site_offset+4u)^hook)&UINT32_C(0xF0000000))return -2;
    site=(volatile uint32_t*)(base+site_offset);
    original_call=UINT32_C(0x0C000000) |
        (((uint32_t)(base+target_offset)>>2)&UINT32_C(0x03FFFFFF));
    patched=UINT32_C(0x0C000000)|(((uint32_t)hook>>2)&UINT32_C(0x03FFFFFF));
#ifndef TF1_HOST_TEST
    irq=sceKernelCpuSuspendIntr();
#endif
    if(site[0]!=original_call || site[1]!=delay) {
#ifndef TF1_HOST_TEST
        sceKernelPrintf("[TF1OBS] site=%u actual=%u\n",site_offset,site[0]);
        sceKernelPrintf("[TF1OBS] expected=%u delay=%u\n",original_call,site[1]);
        sceKernelCpuResumeIntr(irq);
#endif
        return -3;
    }
    s_collector=(void(*)(int,int))tf1_engine_address(TF1_ONP_COLLECTOR);
    s_queue=(int(*)(uint32_t,uint32_t,uint32_t))tf1_engine_address(TF1_ONP_QUEUE);
    site[0]=patched; /* Original delay instruction is not modified. */
#ifndef TF1_HOST_TEST
    sceKernelDcacheWritebackInvalidateAll();sceKernelIcacheInvalidateAll();
#endif
    if(site[0]!=patched || site[1]!=delay) {
        site[0]=original_call;
#ifndef TF1_HOST_TEST
        sceKernelDcacheWritebackInvalidateAll();sceKernelIcacheInvalidateAll();
        sceKernelCpuResumeIntr(irq);
#endif
        return -4;
    }
    s_installed[index]=1u;
#ifndef TF1_HOST_TEST
    sceKernelCpuResumeIntr(irq);
#endif
    return 0;
}
int tf1_onp_install(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,0u,TF1_ONP_NORMAL_SITE,TF1_ONP_COLLECTOR,
                              TF1_ONP_COLLECTOR_DELAY,(uintptr_t)&tf1_onp_dispatch);
}
int tf1_onp_install_flip(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,1u,TF1_ONP_FLIP_SITE,TF1_ONP_COLLECTOR,
                              TF1_ONP_COLLECTOR_DELAY,(uintptr_t)&tf1_onp_dispatch_flip);
}
int tf1_onp_install_special(uintptr_t base,uint32_t size) {
    return tf1_onp_install_one(base,size,2u,TF1_ONP_SPECIAL_SITE,TF1_ONP_QUEUE,
                              TF1_ONP_SPECIAL_DELAY,(uintptr_t)&tf1_onp_dispatch_special);
}
void tf1_onp_forget(void) {
    unsigned j;
    for(j=0;j<TF1_ONP_EVENTS;++j)s_installed[j]=0;
    s_collector=0;s_queue=0;
}
void tf1_onp_worker_tick(void) {
    unsigned j;
    if(++s_ticks<75u)return;
    s_ticks=0u;
    for(j=0;j<TF1_ONP_EVENTS;++j) {
        if(s_logged_events[j]==s_events[j] && s_logged_requests[j]==s_requests[j] &&
           s_logged_queued[j]==s_queued[j] && s_logged_skipped[j]==s_skipped[j])continue;
        s_logged_events[j]=s_events[j];s_logged_requests[j]=s_requests[j];
        s_logged_queued[j]=s_queued[j];s_logged_skipped[j]=s_skipped[j];
#ifndef TF1_HOST_TEST
        sceKernelPrintf("[TF1OBS] code=%u seen=%u\n",s_event_codes[j],(unsigned)s_events[j]);
        sceKernelPrintf("[TF1OBS] code=%u request=%u\n",s_event_codes[j],(unsigned)s_requests[j]);
        sceKernelPrintf("[TF1OBS] code=%u queued=%u\n",s_event_codes[j],(unsigned)s_queued[j]);
        sceKernelPrintf("[TF1OBS] code=%u skipped=%u\n",s_event_codes[j],(unsigned)s_skipped[j]);
#endif
    }
}
#ifdef TF1_HOST_TEST
void tf1_onp_test_dispatch(int p,int s) {tf1_onp_dispatch(p,s);}
void tf1_onp_test_bind(void (*original)(int,int),int (*queue)(uint32_t,uint32_t,uint32_t)) {
    s_collector=original;s_queue=queue;s_installed[0]=1u;
}
void tf1_onp_test_bind_extended(void (*original)(int,int),int (*queue)(uint32_t,uint32_t,uint32_t)) {
    unsigned i;
    s_collector=original;s_queue=queue;
    for(i=0;i<TF1_ONP_EVENTS;++i)s_installed[i]=1u;
}
#endif
