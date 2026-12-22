#include "tf1_chain.h"
#include "tf1_engine.h"
#define EFFECT_NEGATED 0x0002u
#define EFFECT_TERMINAL 0x0008u
#define ACTIVE_CHAIN_BASE 0x10CCE0u
#define ACTIVE_CHAIN_COUNT 0x10CE60u
#define ACTIVE_CHAIN_READABLE_CAPACITY ((ACTIVE_CHAIN_COUNT - ACTIVE_CHAIN_BASE) / sizeof(Tf1EffectContext))
#define NATIVE_COUNTER_SOURCE_EXCLUSION 0xFC230u
int condition_effect_event(const Tf1EffectContext *context, Tf1EffectEvent event)
{
    return context != NULL && event >= TF1_EVENT_MANUAL_OR_UNSPECIFIED
        && event <= TF1_EVENT_DECK_REEVALUATION && get_effect_event_code(context) == (int)event;
}
int condition_effect_is_negated(const Tf1EffectContext *context)
{ return context != NULL && (context->runtime_flags & EFFECT_NEGATED) != 0; }
int condition_effect_is_terminal(const Tf1EffectContext *context)
{ return context != NULL && (context->runtime_flags & EFFECT_TERMINAL) != 0; }

int get_active_chain_count(void)
{
    uint32_t base = g_tf1_duel_text_addr;
    uint32_t count;
    if (!base || base > UINT32_MAX - ACTIVE_CHAIN_COUNT - 4u) return -1;
    count = *(volatile const uint32_t *)(uintptr_t)(base + ACTIVE_CHAIN_COUNT);
    return count <= ACTIVE_CHAIN_READABLE_CAPACITY ? (int)count : -1;
}

const Tf1EffectContext *get_active_chain_context(unsigned index)
{
    int count = get_active_chain_count();
    if (count <= 0 || index >= (unsigned)count) return NULL;
    return (const Tf1EffectContext *)(uintptr_t)(g_tf1_duel_text_addr
        + ACTIVE_CHAIN_BASE + index * sizeof(Tf1EffectContext));
}

const Tf1EffectContext *tf1_get_response_context(int query_argument)
{
    uint32_t base = g_tf1_duel_text_addr;
    uint32_t address = (uint32_t)query_argument;
    uint32_t start, offset;
    int count = get_active_chain_count();
    if (count <= 0) return NULL;
    start = base + ACTIVE_CHAIN_BASE;
    /* 4DE54 copies pending -> active and stops at 16 (4DEA4). This
     * matches the span before count metadata; older prose said 32. */
    if (address < start) return NULL;
    offset = address - start;
    if (offset % sizeof(Tf1EffectContext) || offset / sizeof(Tf1EffectContext) >= (unsigned)count) return NULL;
    return (const Tf1EffectContext *)(uintptr_t)address;
}

int condition_native_counter_response(const Tf1EffectContext *context,
    int query_argument, Tf1ResponseSource source)
{
    typedef int (*SourceExclusion)(uint16_t);
    SourceExclusion excluded;
    const Tf1EffectContext *previous;
    unsigned location, group;
    int type;
    if (!context || source < TF1_RESPONSE_SOURCE_SPELL || source > TF1_RESPONSE_SOURCE_SPELL_OR_TRAP)
        return 0;
    previous = tf1_get_response_context(query_argument);
    if (!previous || context == previous || !previous->card_id || condition_effect_is_terminal(previous)) return 0;
    location = (previous->source_event >> 1) & 31u;
    group = (previous->source_event >> 12) & 3u;
    if (location >= 11u || group != 0u) return 0;
#ifdef TF1_HOST_TEST
    {
        extern int tf1_host_counter_source_excluded(uint16_t);
        excluded = tf1_host_counter_source_excluded;
    }
#else
    excluded = (SourceExclusion)tf1_engine_address(NATIVE_COUNTER_SOURCE_EXCLUSION);
#endif
    if (excluded(previous->card_id)) return 0;
    type = get_card_base_type(previous->card_id);
    return (type == 0x16 && (source & TF1_RESPONSE_SOURCE_SPELL))
        || (type == 0x17 && (source & TF1_RESPONSE_SOURCE_TRAP));
}
int tf1_resolve_negate_and_destroy_previous(Tf1EffectContext *context,
    Tf1EffectContext *previous)
{
    typedef int (*NativeResolve)(Tf1EffectContext *, Tf1EffectContext *);
    NativeResolve resolve;
    if (!context || !previous || context == previous || !g_tf1_duel_text_addr
        || condition_effect_is_terminal(previous)) return 0;
#ifdef TF1_HOST_TEST
    {
        extern int tf1_host_negate_destroy(Tf1EffectContext *, Tf1EffectContext *);
        resolve = tf1_host_negate_destroy;
    }
#else
    resolve = (NativeResolve)tf1_engine_address(TF1_DUEL_NEGATE_PREVIOUS_AND_DESTROY_OFFSET);
#endif
    return resolve(context, previous);
}
