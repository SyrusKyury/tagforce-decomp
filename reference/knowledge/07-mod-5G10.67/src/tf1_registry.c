#include <stddef.h>
#include <stdint.h>

#include "constants.h"
#include "tf1_effect.h"
#include "tf1_registry.h"
#ifdef TF1_FUSION_TRIGGER_PROBE
#include "tf1_fusion_trigger_probe.h"
#ifdef TF1_NATIVE_NORMAL_TRIGGER_PROBE
#include "tf1_normal_trigger_probe.h"
#ifdef TF1_NATIVE_MULTI_TRIGGER_PROBE
#include "tf1_multi_trigger_probe.h"
#endif
#endif
#endif
#ifdef TF1_LUA_NATIVE_V2
#include "tf1_lua_native.h"
#endif
#ifdef TF1_LUA_MINIMAL_TEST
#include "tf1_lua_engine.h"
#include "tf1_5g2_diag.h"
#endif

#define TF1_CARD(card_id) extern const Tf1Card tf1_card_##card_id;
#include "tf1_cards.inc"
#undef TF1_CARD
#ifdef TF1_ENABLE_NEW_CARDS
#define TF1_NEW_CARD_ID(card_id) extern const Tf1Card tf1_card_##card_id;
#include "tf1_new_cards.inc"
#undef TF1_NEW_CARD_ID
#endif

#ifdef TF1_LUA_MINIMAL_TEST
volatile uint32_t g_tf1_diag_5g2_total;
volatile uint32_t g_tf1_diag_5g2_groups[4];
volatile uint32_t g_tf1_diag_5g2_match;
volatile uint32_t g_tf1_diag_5g2_resolve;
volatile uint32_t g_tf1_diag_5g2_bad_context;
volatile int32_t g_tf1_diag_5g2_lp_rc;
#if defined(TF1_LUA_RUNTIME_CTX) && defined(TF1_LUA_MINIMAL_TEST)
volatile uint32_t g_tf1_diag_5g5_enter;
volatile uint32_t g_tf1_diag_5g5_bad_ctx;
volatile uint32_t g_tf1_diag_5g5_request_ok;
volatile uint32_t g_tf1_diag_5g5_request_fail;
volatile uint32_t g_tf1_diag_5g5_actions;
volatile uint32_t g_tf1_diag_5g5_native_fail;
volatile int32_t g_tf1_diag_5g5_last_request;
#endif
#if defined(TF1_LUA_FIELD_QUERY) && defined(TF1_LUA_MINIMAL_TEST)
volatile uint32_t g_tf1_diag_5g6_field_ok;
volatile uint32_t g_tf1_diag_5g6_field_fail;
#endif
void tf1_diag_5g2_reset(void) {
    unsigned i;
    g_tf1_diag_5g2_total = 0;
    for (i = 0; i != 4; ++i) g_tf1_diag_5g2_groups[i] = 0;
    g_tf1_diag_5g2_match = 0;
    g_tf1_diag_5g2_resolve = 0;
    g_tf1_diag_5g2_bad_context = 0;
    g_tf1_diag_5g2_lp_rc = -999;
#if defined(TF1_LUA_RUNTIME_CTX) && defined(TF1_LUA_MINIMAL_TEST)
    g_tf1_diag_5g5_enter=0;
    g_tf1_diag_5g5_bad_ctx=0;
    g_tf1_diag_5g5_request_ok=0;
    g_tf1_diag_5g5_request_fail=0;
    g_tf1_diag_5g5_actions=0;
    g_tf1_diag_5g5_native_fail=0;
    g_tf1_diag_5g5_last_request=0;
#endif
#if defined(TF1_LUA_FIELD_QUERY) && defined(TF1_LUA_MINIMAL_TEST)
    g_tf1_diag_5g6_field_ok=0;
    g_tf1_diag_5g6_field_fail=0;
#endif
}
#endif

static const Tf1Card *const g_tf1_compiled_cards[] = {
#ifdef TF1_LUA_NATIVE_V2
    NULL, /* PSP C does not need a zero-length initializer; count is 0. */
#endif
#define TF1_CARD(card_id) &tf1_card_##card_id,
#include "tf1_cards.inc"
#undef TF1_CARD
#ifdef TF1_ENABLE_NEW_CARDS
#define TF1_NEW_CARD_ID(card_id) &tf1_card_##card_id,
#include "tf1_new_cards.inc"
#undef TF1_NEW_CARD_ID
#endif
};

enum {
    TF1_COMPILED_CARD_COUNT =
#ifdef TF1_LUA_NATIVE_V2
        0,
#else
        (int)(sizeof(g_tf1_compiled_cards) / sizeof(g_tf1_compiled_cards[0])),
#endif
    TF1_REGISTRY_ENTRY_CAPACITY = TF1_COMPILED_CARD_COUNT * 4
#ifdef TF1_LUA_NATIVE_V2
        + TF1_LUA_MAX_CARDS
#ifdef TF1_FUSION_TRIGGER_PROBE
        + TF1_LUA_MAX_CARDS /* extra group-1 no-op entries, never same group */
#endif
#endif
};

static Tf1CardEffectEntry g_tf1_registry_storage[
    TF1_REGISTRY_ENTRY_CAPACITY > 0 ? TF1_REGISTRY_ENTRY_CAPACITY : 1
];

Tf1CardEffectEntry *volatile g_tf1_custom_group_table[4];
volatile uint32_t g_tf1_custom_group_count[4];

static int resolve_binding(
    const Tf1CallbackBinding *binding,
    uintptr_t local_address,
    uint32_t duel_text_addr,
    uint32_t *result
)
{
    switch (binding->kind) {
    case TF1_CALLBACK_NONE:
        *result = 0;
        return TF1_REGISTRY_OK;

    case TF1_CALLBACK_LOCAL:
        if (local_address == 0) {
            return TF1_REGISTRY_ERROR_BINDING;
        }
        *result = (uint32_t)local_address;
        return TF1_REGISTRY_OK;

    case TF1_CALLBACK_DUEL_OFFSET:
        if (duel_text_addr == 0 || binding->target.duel_offset == 0
            || (binding->target.duel_offset & 3u)
            || duel_text_addr > UINT32_MAX - binding->target.duel_offset) {
            return TF1_REGISTRY_ERROR_BINDING;
        }
        *result = duel_text_addr + binding->target.duel_offset;
        return TF1_REGISTRY_OK;

    default:
        return TF1_REGISTRY_ERROR_BINDING;
    }
}

static int materialize_effect(
    Tf1CardEffectEntry *destination,
    const Tf1Card *card,
    const Tf1Effect *effect,
    uint32_t duel_text_addr
)
{
    int status;

    destination->card_id = card->card_id;

    status = resolve_binding(
        &effect->resolve,
        (uintptr_t)effect->resolve.target.resolve,
        duel_text_addr,
        &destination->slot0
    );
    if (status < 0) return status;

    status = resolve_binding(
        &effect->accept_candidate,
        (uintptr_t)effect->accept_candidate.target.accept_candidate,
        duel_text_addr,
        &destination->slot1
    );
    if (status < 0) return status;

    status = resolve_binding(
        &effect->check_feasibility,
        (uintptr_t)effect->check_feasibility.target.check_feasibility,
        duel_text_addr,
        &destination->slot2
    );
    if (status < 0) return status;

    status = resolve_binding(
        &effect->prepare_cost,
        (uintptr_t)effect->prepare_cost.target.prepare_cost,
        duel_text_addr,
        &destination->slot3
    );
    if (status < 0) return status;

    return resolve_binding(
        &effect->select_operands,
        (uintptr_t)effect->select_operands.target.select_operands,
        duel_text_addr,
        &destination->slot4
    );
}

static void sort_group(Tf1CardEffectEntry *entries, uint32_t count)
{
    uint32_t index;

    for (index = 1; index < count; ++index) {
        Tf1CardEffectEntry value = entries[index];
        uint32_t position = index;

        while (position > 0
            && entries[position - 1].card_id > value.card_id) {
            entries[position] = entries[position - 1];
            --position;
        }
        entries[position] = value;
    }
}

void tf1_registry_clear(void)
{
    int group;

    /* Publish all counts first: the assembly reader treats every table empty. */
    for (group = 0; group < TF1_MAIN_EFFECT_GROUP_COUNT; ++group) {
        g_tf1_custom_group_count[group] = 0;
    }
    for (group = 0; group < TF1_MAIN_EFFECT_GROUP_COUNT; ++group) {
        g_tf1_custom_group_table[group] = NULL;
    }
}

int tf1_registry_bind(uint32_t duel_text_addr)
{
    Tf1CardEffectEntry *group_start[TF1_MAIN_EFFECT_GROUP_COUNT];
    uint32_t group_count[TF1_MAIN_EFFECT_GROUP_COUNT] = { 0, 0, 0, 0 };
    uint32_t group_write[TF1_MAIN_EFFECT_GROUP_COUNT] = { 0, 0, 0, 0 };
    uint32_t storage_used = 0;
    int card_index;
    int group;

    tf1_registry_clear();
    if (!duel_text_addr || (duel_text_addr & 3u)) return TF1_REGISTRY_ERROR_BINDING;

    for (card_index = 0; card_index < TF1_COMPILED_CARD_COUNT; ++card_index) {
        const Tf1Card *card = g_tf1_compiled_cards[card_index];
#if defined(TF1_LUA_MINIMAL_TEST) && !defined(TF1_LUA_NATIVE_V2)
        if (card && card->card_id == 4348u && !tf1_lua_minimal_ready()) continue;
#endif
        uint32_t group_mask = 0;
        uint16_t effect_index;
        int previous_card;

        if (card == NULL || (card->effect_count && card->effects == NULL)
            || (card->effect_count == 0 && !(card->flags & TF1_CARD_FLAG_NEW_CARD))) {
            return TF1_REGISTRY_ERROR_CARD;
        }
        if (!(card->flags & (TF1_CARD_FLAG_OVERRIDE_VANILLA | TF1_CARD_FLAG_NEW_CARD))
            && card->card_id < TF1_CUSTOM_CARD_ID_MIN) {
            return TF1_REGISTRY_ERROR_CARD;
        }

        for (previous_card = 0; previous_card < card_index; ++previous_card) {
            if (g_tf1_compiled_cards[previous_card]->card_id == card->card_id) {
                return TF1_REGISTRY_ERROR_DUPLICATE;
            }
        }

        for (effect_index = 0; effect_index < card->effect_count; ++effect_index) {
            unsigned int effect_group = (unsigned int)card->effects[effect_index].group;
            uint32_t group_bit;

            if (effect_group >= TF1_MAIN_EFFECT_GROUP_COUNT) {
                return TF1_REGISTRY_ERROR_GROUP;
            }
            group_bit = 1u << effect_group;
            if (group_mask & group_bit) {
                /* TF1 has no same-ID duplicate inside one main group. */
                return TF1_REGISTRY_ERROR_DUPLICATE;
            }
            group_mask |= group_bit;
            ++group_count[effect_group];
        }
    }

#ifdef TF1_LUA_NATIVE_V2
    {
        unsigned i;
        for (i=0; i<tf1_lua_native_program_count(); ++i) {
            const Tf1LuaNativeProgram *plan=tf1_lua_native_program_at(i);
            if (!plan || plan->group >= TF1_MAIN_EFFECT_GROUP_COUNT) return TF1_REGISTRY_ERROR_GROUP;
#ifdef TF1_FUSION_TRIGGER_PROBE
            if (plan->on_kind && plan->on_kind<=TF1_LUA_ON_MAX) continue; /* Group 1 via tf1_ftp */
#endif
            ++group_count[plan->group];
        }
    }
#endif
#ifdef TF1_NATIVE_TRIGGER_SUBSCRIPTIONS
    /* 5G10.59: each broker-owned card has EXACTLY ONE G1 entry, regardless
     * of which producer is subscribed. A Normal-only/Flip-only card has no
     * obligation to occur in the Special catalog. Native Fusion-only entries
     * and legacy Normal-only entries remain independently registered. */
    group_count[TF1_EFFECT_GROUP_FIELD_REVEAL] += tf1_mtp_count();
#ifdef TF1_FUSION_TRIGGER_PROBE
    {
        unsigned j;
        for (j=0;j<tf1_ftp_count();++j)
            if (!tf1_mtp_is_eligible(tf1_ftp_card(j)))
                ++group_count[TF1_EFFECT_GROUP_FIELD_REVEAL];
    }
#endif
#ifdef TF1_NATIVE_NORMAL_TRIGGER_PROBE
    {
        unsigned j;
        for (j=0;j<tf1_ntp_count();++j)
            if (!tf1_mtp_is_eligible(tf1_ntp_card(j)))
                ++group_count[TF1_EFFECT_GROUP_FIELD_REVEAL];
    }
#endif
#else /* historical 5G10.50/51 no-exact-subscription mode */
#ifdef TF1_FUSION_TRIGGER_PROBE
    group_count[TF1_EFFECT_GROUP_FIELD_REVEAL] += tf1_ftp_count();
#endif
#ifdef TF1_NATIVE_NORMAL_TRIGGER_PROBE
#ifdef TF1_NATIVE_MULTI_TRIGGER_PROBE
    {
        unsigned j;
        unsigned shared_summon=0;
        for(j=0;j<tf1_mtp_count();++j) {
            uint16_t id=tf1_mtp_card_at(j);
            if(!tf1_ftp_is_eligible(id))return TF1_REGISTRY_ERROR_CARD;
            if(tf1_mtp_has_event(id,TF1_NATIVE_EVENT_NORMAL_SUMMON)) {
                if(!tf1_ntp_is_eligible(id))return TF1_REGISTRY_ERROR_CARD;
                ++shared_summon;
            }
        }
        if(shared_summon>tf1_ntp_count())return TF1_REGISTRY_ERROR_CARD;
        group_count[TF1_EFFECT_GROUP_FIELD_REVEAL] += tf1_ntp_count()-shared_summon;
    }
#else
    group_count[TF1_EFFECT_GROUP_FIELD_REVEAL] += tf1_ntp_count();
#endif
#endif
#endif /* TF1_NATIVE_TRIGGER_SUBSCRIPTIONS */
    for (group = 0; group < TF1_MAIN_EFFECT_GROUP_COUNT; ++group) {
        group_start[group] = &g_tf1_registry_storage[storage_used];
        storage_used += group_count[group];
    }
    if (storage_used > TF1_REGISTRY_ENTRY_CAPACITY) {
        return TF1_REGISTRY_ERROR_CAPACITY;
    }

    for (card_index = 0; card_index < TF1_COMPILED_CARD_COUNT; ++card_index) {
        const Tf1Card *card = g_tf1_compiled_cards[card_index];
#if defined(TF1_LUA_MINIMAL_TEST) && !defined(TF1_LUA_NATIVE_V2)
        if (card && card->card_id == 4348u && !tf1_lua_minimal_ready()) continue;
#endif
        uint16_t effect_index;

        for (effect_index = 0; effect_index < card->effect_count; ++effect_index) {
            const Tf1Effect *effect = &card->effects[effect_index];
            unsigned int effect_group = (unsigned int)effect->group;
            Tf1CardEffectEntry *entry =
                &group_start[effect_group][group_write[effect_group]++];
            int status = materialize_effect(
                entry, card, effect, duel_text_addr
            );

            if (status < 0) {
                return status;
            }
        }
    }

#ifdef TF1_LUA_NATIVE_V2
    {
        unsigned i;
        for (i=0; i<tf1_lua_native_program_count(); ++i) {
            const Tf1LuaNativeProgram *plan=tf1_lua_native_program_at(i);
#ifdef TF1_FUSION_TRIGGER_PROBE
            if (plan->on_kind && plan->on_kind<=TF1_LUA_ON_MAX) continue;
#endif
            Tf1CardEffectEntry *entry=&group_start[plan->group][group_write[plan->group]++];
            entry->card_id=plan->card_id;
            entry->slot0=(uint32_t)(uintptr_t)&tf1_lua_native_resolve;
            entry->slot1=0; entry->slot2=0; entry->slot3=0; entry->slot4=0;
#ifdef TF1_LUA_COST_V1
            if (plan->dynamic_cost || plan->dynamic_condition || plan->cost.kind == TF1_SPELL_COST_LIFEPOINTS ||
                plan->cost.kind == TF1_SPELL_COST_DISCARD ||
                plan->cost.kind == TF1_SPELL_COST_RELEASE) {
                entry->slot2=(uint32_t)(uintptr_t)&tf1_lua_native_check_cost;
                if (plan->dynamic_cost || plan->cost.kind != TF1_SPELL_COST_NONE)
                    entry->slot3=(uint32_t)(uintptr_t)&tf1_lua_native_prepare_cost;
            }
#endif
#ifdef TF1_LUA_NATIVE_SELECTION
            if (plan->dynamic_target) {
                entry->slot1=(uint32_t)(uintptr_t)&tf1_lua_native_accept_target;
                entry->slot2=(uint32_t)(uintptr_t)&tf1_lua_native_check_cost;
                entry->slot4=(uint32_t)(uintptr_t)&tf1_lua_native_select_target;
            }
#ifdef TF1_LUA_R5_LUA_BRIDGE
            if (plan->runtime_mode && plan->dynamic_target) {
                /* 5G.9: reuse PPSSPP-proven R5 callback topology for EVERY
                 * eligible native plan, including new TOML cards. No
                 * preconstructed global target request or slot4 precheck. */
                entry->slot0=(uint32_t)(uintptr_t)&tf1_lua_native_resolve;
                entry->slot1=(uint32_t)(uintptr_t)&tf1_lua_r5_lua_accept;
                entry->slot4=(uint32_t)(uintptr_t)&tf1_lua_r5_lua_select;
                if (!plan->dynamic_cost && !plan->dynamic_condition &&
                    plan->cost.kind==TF1_SPELL_COST_NONE) {
                    entry->slot2=0; /* exact 5G8.4 baseline */
                    entry->slot3=0;
                } else {
                    entry->slot2=(uint32_t)(uintptr_t)&tf1_lua_native_check_cost;
                    entry->slot3=(plan->dynamic_cost || plan->cost.kind!=TF1_SPELL_COST_NONE)
                        ? (uint32_t)(uintptr_t)&tf1_lua_native_prepare_cost : 0;
                }
            }
#endif
#ifdef TF1_LUA_LEGACY_SELECTOR_PROBE
            if (plan->card_id==4348u && plan->group==0u && plan->dynamic_target) {
                /* Exact R5 Probe A topology: no activation slot2 / no cost. */
                entry->slot0=(uint32_t)(uintptr_t)&tf1_lua_legacy_probe_resolve;
                entry->slot1=(uint32_t)(uintptr_t)&tf1_lua_legacy_probe_accept;
                entry->slot2=0;
                entry->slot3=0;
                entry->slot4=(uint32_t)(uintptr_t)&tf1_lua_legacy_probe_select;
            }
#endif
#endif
        }
    }
#endif
#ifdef TF1_NATIVE_TRIGGER_SUBSCRIPTIONS
    /* Canonical Group-1 broker records, sorted together with other sources. */
    {
        unsigned i;
        for (i=0;i<tf1_mtp_count();++i) {
            Tf1CardEffectEntry *e=&group_start[TF1_EFFECT_GROUP_FIELD_REVEAL]
                [group_write[TF1_EFFECT_GROUP_FIELD_REVEAL]++];
            e->card_id=tf1_mtp_card_at(i);
            e->slot0=(uint32_t)(uintptr_t)&tf1_mtp_resolve;
            e->slot2=(uint32_t)(uintptr_t)&tf1_mtp_check;
            e->slot1=0u;e->slot3=0u;e->slot4=0u;
        }
    }
#endif
#ifdef TF1_FUSION_TRIGGER_PROBE
    {
        unsigned i;
        for(i=0;i<tf1_ftp_count();++i) {
#ifdef TF1_NATIVE_TRIGGER_SUBSCRIPTIONS
            if (tf1_mtp_is_eligible(tf1_ftp_card(i))) continue;
#endif
            Tf1CardEffectEntry *e=&group_start[TF1_EFFECT_GROUP_FIELD_REVEAL]
                [group_write[TF1_EFFECT_GROUP_FIELD_REVEAL]++];
            e->card_id=tf1_ftp_card(i);
#ifdef TF1_NATIVE_MULTI_TRIGGER_PROBE
            e->slot0=(uint32_t)(uintptr_t)(tf1_mtp_is_eligible(e->card_id) ?
                        &tf1_mtp_resolve : &tf1_ftp_lua_resolve);
            e->slot2=(uint32_t)(uintptr_t)(tf1_mtp_is_eligible(e->card_id) ?
                        &tf1_mtp_check : &tf1_ftp_check);
#else
            e->slot0=(uint32_t)(uintptr_t)&tf1_ftp_lua_resolve;
            e->slot2=(uint32_t)(uintptr_t)&tf1_ftp_check;
#endif
            e->slot1=0u;
            e->slot3=e->slot4=0u;
        }
    }
#endif
#ifdef TF1_NATIVE_NORMAL_TRIGGER_PROBE
    {
        unsigned i;
        for (i=0;i<tf1_ntp_count();++i) {
#if defined(TF1_NATIVE_MULTI_TRIGGER_PROBE) || defined(TF1_NATIVE_TRIGGER_SUBSCRIPTIONS)
            if (tf1_mtp_is_eligible(tf1_ntp_card(i))) continue;
#endif
            Tf1CardEffectEntry *e=&group_start[TF1_EFFECT_GROUP_FIELD_REVEAL]
                [group_write[TF1_EFFECT_GROUP_FIELD_REVEAL]++];
            e->card_id=tf1_ntp_card(i);
            e->slot0=(uint32_t)(uintptr_t)&tf1_ntp_resolve;
            e->slot1=0u;
            e->slot2=(uint32_t)(uintptr_t)&tf1_ntp_check;
            e->slot3=e->slot4=0u;
        }
    }
#endif
    for (group = 0; group < TF1_MAIN_EFFECT_GROUP_COUNT; ++group) {
        uint32_t index;

        sort_group(group_start[group], group_count[group]);
        for (index = 1; index < group_count[group]; ++index) {
            if (group_start[group][index - 1].card_id
                == group_start[group][index].card_id) {
                return TF1_REGISTRY_ERROR_DUPLICATE;
            }
        }
    }

    /* Publish pointers first and counts last; a nonzero count is readiness. */
    for (group = 0; group < TF1_MAIN_EFFECT_GROUP_COUNT; ++group) {
        g_tf1_custom_group_table[group] = group_start[group];
        g_tf1_custom_group_count[group] = group_count[group];
    }

    return TF1_REGISTRY_OK;
}
