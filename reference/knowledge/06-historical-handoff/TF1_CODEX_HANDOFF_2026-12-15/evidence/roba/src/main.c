#include "tf1_capability_extensions.h"
#include "tf1_advanced_effects.h"
#include "tf1_invocation.h"
/* TF1 custom effects probe built directly on xan1242's PSPModBase. */

#include <pspsdk.h>
#include <pspuser.h>
#include <pspkernel.h>
#include <pspintrman.h>
#include <stdint.h>
#include <string.h>

#include "injector.h"
#include "constants.h"
#include "tf1_effect.h"
#include "tf1_new_card.h"
#ifdef TF1_LUA_ENGINE
#include "tf1_lua_engine.h"
#ifdef TF1_LUA_MINIMAL_TEST
#include "tf1_5g2_diag.h"
#endif
#include <stdio.h>
#endif
#ifdef TF1_NATIVE_RECIPES
#include "tf1_native_recipes.h"
#endif
#ifdef TF1_DYNAMIC_CARDS
#include "tf1_dynamic_cards.h"
#ifdef TF1_VANILLA_HERO_BATCH
#include "tf1_card_manifest.h"
#endif
#include "tf1_archetypes.h"
#endif
#ifdef TF1_GRAPHICS_RAM_ALIAS
#include "tf1_graphics_ram.h"
#endif
#ifdef TF1_THUMBNAIL_DONOR
#include "tf1_thumbnail_alias.h"
#endif
#ifdef TF1_GRAPHICS_DECODE_TRACE
#include "tf1_graphics_decode_trace.h"
#endif
#ifdef TF1_IMAGE_PROBE
#include "tf1_image_probe.h"
#endif
#ifdef TF1_CARD_DB_ENABLE
#include "tf1_card_db_overlay.h"
#include "tf1_custom_card_state.h"
#ifdef TF1_RENTAL_PERSIST
#include "tf1_rental_persist.h"
#endif
#include "tf1_ownership_guard.h"
#endif
#ifdef TF1_PASSWORD_PROBE
#include "tf1_password_probe.h"
#endif
#ifdef TF1_FUSION_OBSERVER
#include "tf1_fusion_observer.h"
#endif
#ifdef TF1_FUSION_TRIGGER_PROBE
#include "tf1_fusion_trigger_probe.h"
#endif
#ifdef TF1_NATIVE_NORMAL_TRIGGER_PROBE
#ifdef TF1_NATIVE_FLIP_TRIGGER_PROBE
#include "tf1_flip_trigger_probe.h"
#endif
#include "tf1_normal_trigger_probe.h"
#ifdef TF1_NATIVE_NORMAL_OTHER
#include "tf1_normal_observe.h"
#endif
#ifdef TF1_NATIVE_STANDBY_TRIGGER
#include "tf1_standby_trigger_probe.h"
#ifdef TF1_NATIVE_END_PHASE_TRIGGER
#include "tf1_end_phase_trigger_probe.h"
#endif
#endif
#ifdef TF1_NATIVE_MULTI_TRIGGER_PROBE
#include "tf1_multi_trigger_probe.h"
#include "tf1_trigger_readiness.h"
#endif
#endif
#include "tf1_candidate_registry.h"
#include "tf1_module.h"
#include "tf1_registry.h"
#ifdef TF1_LUA_RUNTIME_CTX
#include "tf1_lua_native.h"
#endif
#include "tf1_secondary_registry.h"
#include "tf1_stats.h"
#include "tf1_attack.h"
#include "tf1_restrictions.h"
#include "tf1_usage.h"
#include "tf1_stat_formula_backend.h"
#ifdef TF1_AUTHORING_PROTOCOLS_PROBE
#ifdef TF1_CAPABILITY_GAPS_PROBE
#include "../probes/capability_gaps/provider.h"
#else
#include "../probes/authoring_protocols/provider.h"
#endif
#endif
#ifdef TF1_MIXED_MONSTERS_PROBE
#include "../probes/mixed_monsters/provider.h"
#endif
#if defined(TF1_DYNAMIC_FORMULA_PROBE)
#include "../probes/dynamic_formula/provider.h"
#elif defined(TF1_CONTINUOUS_FORMULA_PROBE)
#include "../probes/continuous_formula/provider.h"
#endif

#define MODULE_NAME "TF1Effects"
#define MODULE_VERSION_MAJOR 1
#define MODULE_VERSION_MINOR 2
#define TF1_MAIN_MODULE_NAME "modehsys"
#define TF1_WORKER_NAME "TF1ModBase"
#define TF1_WORKER_PRIORITY 32
#define TF1_WORKER_STACK 0x10000
#define TF1_WAIT_US 1
#define TF1_ACTIVE_POLL_US 10000
#ifndef TF1_PROBE_PADDING_SIZE
#define TF1_PROBE_PADDING_SIZE 0x18000
#endif

#ifndef TF1_BUILD_PROFILE_NAME
#define TF1_BUILD_PROFILE_NAME "additive_stats_class2_probe"
#endif

#ifndef __INTELLISENSE__
PSP_MODULE_INFO(MODULE_NAME, PSP_MODULE_USER,
    MODULE_VERSION_MAJOR, MODULE_VERSION_MINOR);
#ifdef TF1_LUA_ENGINE
/* PSP newlib otherwise allocates almost all available user RAM at the first
 * Lua malloc/realloc. Keep game PRX load space available. This limits the
 * entire TF1Effects newlib heap, not just Lua's separate 1 MiB budget. */
PSP_HEAP_SIZE_KB(2048);
#endif
#endif

/* Read by the existing MIPS ABI bridge without relying on the game's $gp. */
volatile uint32_t g_tf1_duel_text_addr;

static volatile int g_hook_installed;
static Tf1Module g_duel_module;
static volatile uint32_t *g_hook_site;
static volatile unsigned char g_padding_guard;
#ifdef TF1_CARD_DB_ENABLE
/* The root pointer is written by the EBOOT resource loader. It is NOT safe
 * to clone CARD_Prop while the EHP is still loading. */
static uintptr_t s_tf1_main_base;
static uint32_t s_tf1_main_image_size;
static int s_tf1_db_state;
static int s_tf1_db_last_wait = -1;
static int s_tf1_db_last_pointer_mask = -1;
static Tf1DbOverlay s_tf1_db_overlay;
/* The unsafe native ownership lookup must be guarded before publishing 4661. */
static int s_tf1_ownership_guard_ready;
volatile uint32_t g_tf1_eboot_inventory_base;
/* All custom records are plugin-owned and initialized from each card's
 * restriction field before the original EBOOT inventory hook is installed. */
static uint32_t s_tf1_custom_last_status = UINT32_MAX;
static void tf1_log_custom_card_states(void)
{
    uint32_t i;
    uint32_t combined = 0;
    if (s_tf1_db_state != 1) return;
    for (i = 0; i < g_tf1_custom_card_state_count; ++i)
        combined ^= g_tf1_custom_card_states[i].status
            ^ (g_tf1_custom_card_states[i].card_id * 0x9e3779b9u);
    if (combined == s_tf1_custom_last_status) return;
    s_tf1_custom_last_status = combined;
    for (i = 0; i < g_tf1_custom_card_state_count; ++i) {
        const Tf1CustomCardState *entry = &g_tf1_custom_card_states[i];
        uint32_t state = entry->status;
        sceKernelPrintf("[TF1M] custom card %u rental state=%08X unlocked=%u deck_limit=%u (session-only)\n",
            (unsigned)entry->card_id, (unsigned)state,
            (unsigned)(state & 1u), (unsigned)tf1_custom_state_limit(state));
    }
}
extern void tf1_ownership_guard_hook(void);
static int tf1_install_ownership_guard(const Tf1Module *main_module)
{
    uintptr_t base = (uintptr_t)main_module->text_addr;
    uintptr_t site = base + TF1_OWNERSHIP_LOOKUP_OFFSET;
    volatile uint32_t *words;
    uint32_t jump;
    unsigned intr;
    if (main_module->text_size < TF1_OWNERSHIP_LOOKUP_CONTINUE + 4u)
        return -1;
    if ((base & 3u) || ((site + 4u) & 0xf0000000u)
        != ((uintptr_t)&tf1_ownership_guard_hook & 0xf0000000u))
        return -2;
    words = (volatile uint32_t *)site;
    if (words[0] != TF1_OWNERSHIP_LOOKUP_WORD0
        || words[1] != TF1_OWNERSHIP_LOOKUP_WORD1)
        return -3;
    jump = 0x08000000u | (((uint32_t)(uintptr_t)&tf1_ownership_guard_hook >> 2) & 0x03ffffffu);
    g_tf1_eboot_inventory_base = (uint32_t)base;
    intr = sceKernelCpuSuspendIntr();
    if (words[0] != TF1_OWNERSHIP_LOOKUP_WORD0
        || words[1] != TF1_OWNERSHIP_LOOKUP_WORD1) {
        sceKernelCpuResumeIntr(intr);
        return -4;
    }
    words[0] = jump;
    words[1] = 0;
    sceKernelDcacheWritebackInvalidateAll();
    sceKernelIcacheInvalidateAll();
    if (words[0] != jump || words[1] != 0) {
        words[0] = TF1_OWNERSHIP_LOOKUP_WORD0;
        words[1] = TF1_OWNERSHIP_LOOKUP_WORD1;
        sceKernelDcacheWritebackInvalidateAll();
        sceKernelIcacheInvalidateAll();
        sceKernelCpuResumeIntr(intr);
        return -5;
    }
    sceKernelCpuResumeIntr(intr);
    return 0;
}

/* Print each new waiting reason once; avoid flooding PPSSPP on the fast
 * module polling loop. These messages are essential when the lab says no. */
static int tf1_db_wait(int reason)
{
    if (reason == s_tf1_db_last_wait) return 0;
    s_tf1_db_last_wait = reason;
    sceKernelPrintf("[TF1M] card DB waiting reason=%d state=%d\n",
        reason, s_tf1_db_state);
    return 1;
}
static void tf1_try_install_card_db(void)
{
    volatile Tf1CardDbRoot *root;
    volatile const uint32_t *root_location;
    uintptr_t root_addr;
    const Tf1NewCard *card;
    int status;
    (void)card;
    if (!s_tf1_ownership_guard_ready || s_tf1_db_state == -100 || s_tf1_db_state == -200) return;
    if (!s_tf1_main_base || s_tf1_main_image_size < TF1_DB_ROOT_PTR_OFFSET + 4u) {
        tf1_db_wait(1); /* Could not validate EBOOT memory span. */
        return;
    }
    root_location = (volatile const uint32_t *)(s_tf1_main_base + TF1_DB_ROOT_PTR_OFFSET);
    root_addr = (uintptr_t)*root_location;
    if (root_addr < 0x08800000u || root_addr >= 0x0C000000u || (root_addr & 3u)) {
        tf1_db_wait(2); /* EBOOT CardInfo root not initialized. */
        return;
    }
    root = (volatile Tf1CardDbRoot *)root_addr;
    if (!root->genre || !root->internal_id) {
        tf1_db_wait(3); /* CardInfo members still loading. */
        return;
    }
    if (s_tf1_db_state == 1) {
        unsigned mask = tf1_db_overlay_attached_mask(&s_tf1_db_overlay, root);
        if (mask == 0xffu) {
            s_tf1_db_last_pointer_mask = 0xff;
            return;
        }
        if ((int)mask != s_tf1_db_last_pointer_mask) {
            s_tf1_db_last_pointer_mask = (int)mask;
            sceKernelPrintf("[TF1M] card DB root diverged mask=%u (expected 255)\n", mask);
        }
        status = tf1_db_overlay_rebind(&s_tf1_db_overlay, root);
        if (status == TF1_DB_NOT_READY) { tf1_db_wait(4); return; }
        if (status == TF1_DB_OK) {
            s_tf1_db_last_wait = -1;
            s_tf1_db_last_pointer_mask = 0xff;
            sceKernelDcacheWritebackInvalidateAll();
#ifdef TF1_DB_DIAG_HIDE_ID
            sceKernelPrintf("[TF1M] DIAGNOSTIC: DB overlay REATTACHED, card 4661 HIDDEN\n");
#else
            sceKernelPrintf("[TF1M] 5A2 card DB overlay REATTACHED count=%u\n",
#ifdef TF1_DYNAMIC_CARDS
                tf1_dynamic_count()
#else
                1u
#endif
            );
#endif
        } else {
            tf1_db_wait(5);
            sceKernelPrintf("[TF1M] card DB reattach failed=%d (vanilla preserved)\n", status);
        }
        return;
    }
#ifdef TF1_DYNAMIC_CARDS
    {
        const Tf1NewCard *cards[TF1_DYNAMIC_MAX_CARDS];
        unsigned i,n=tf1_dynamic_count();
        if(!n){s_tf1_db_state=-100;tf1_db_wait(6);return;}
        for(i=0;i<n;++i)cards[i]=tf1_dynamic_at(i);
        status=tf1_db_overlay_install_many(&s_tf1_db_overlay,root,cards,n);
    }
#else
    card = tf1_new_card_find(4661u);
    if (!card) { s_tf1_db_state = -100; tf1_db_wait(6); return; }
    status = tf1_db_overlay_install(&s_tf1_db_overlay, root, card);
#endif
    if (status == TF1_DB_NOT_READY) { tf1_db_wait(7); return; }
    if (status != TF1_DB_OK) {
        if (tf1_db_wait(800 - status))
            sceKernelPrintf("[TF1M] card DB overlay install failed=%d\n", status);
        if (status == TF1_DB_NO_MEMORY) s_tf1_db_state = -200;
        /* A transient loader state must not permanently disable the next
         * attempt. Do not return ID 4661 until the full overlay is ready. */
        return;
    }
    s_tf1_db_state = 1;
#ifdef TF1_DYNAMIC_CARDS
    sceKernelPrintf("[TF1M] [5H] CardInfo DB PUBLISHED new_cards=%u\n",tf1_dynamic_count());
#endif
    s_tf1_db_last_wait = -1;
    s_tf1_db_last_pointer_mask = 0xff;
    sceKernelDcacheWritebackInvalidateAll();
#ifdef TF1_DB_DIAG_HIDE_ID
    sceKernelPrintf("[TF1M] DIAGNOSTIC: DB overlay attached, card 4661 deliberately HIDDEN\n");
#else
#ifdef TF1_DYNAMIC_CARDS
    sceKernelPrintf("[TF1M] 5A1 CardInfo RAM overlay attached count=%u\n",tf1_dynamic_count());
#else
    sceKernelPrintf("[TF1M] card DB RAM overlay result=0 id=4661 pwd=22222222\n");
#endif
    sceKernelPrintf("[TF1M] card DB PSP arena bytes=%u uid=%d\n",
                    (unsigned)s_tf1_db_overlay.arena_bytes, (int)s_tf1_db_overlay.arena_uid);
#endif
    sceKernelPrintf("[TF1M] card DB published root=%08X mask=%u\n",
        (unsigned)root_addr, (unsigned)tf1_db_overlay_attached_mask(&s_tf1_db_overlay, root));
    sceKernelPrintf("[TF1M] card DB source lengths name=%u desc=%u\n",
        (unsigned)s_tf1_db_overlay.source_name_size,
        (unsigned)s_tf1_db_overlay.source_description_size);
#ifdef TF1_DYNAMIC_CARDS
    {
        unsigned i;
        for (i = 0; i < tf1_dynamic_count(); ++i) {
            const Tf1NewCard *c = tf1_dynamic_at(i);
            uint32_t off = ((uint32_t)c->card_id - TF1_DB_EXTERNAL_ID_BASE)*2u;
            sceKernelPrintf("[TF1M] 5A2 CardInfo id=%u slot=%u kind=%u\n",
                (unsigned)c->card_id,
                (unsigned)(s_tf1_db_overlay.internal_id[off] |
                    (s_tf1_db_overlay.internal_id[off+1u]<<8)),
                (unsigned)c->properties.kind);
        }
    }
#else
    sceKernelPrintf("[TF1M] card 4661 native map=%u\n",
        (unsigned)s_tf1_db_overlay.internal_id[(4661u-4000u)*2u]
        | (unsigned)(s_tf1_db_overlay.internal_id[(4661u-4000u)*2u+1u]<<8));
#endif
}
#endif
#ifdef TF1_IMAGE_PROBE
/* Independent main-module hook: remains installed across duels. */
volatile uint32_t g_tf1_eboot_image_base;
extern void tf1_image_request_hook(void);
extern void tf1_image_result_hook(void);

static int tf1_install_image_probe(const Tf1Module *main_module)
{
    volatile uint32_t *request_site;
    volatile uint32_t *result_site;
    uint32_t request_words[2], result_words[2], jumps[2];
    int status;
    const uintptr_t base = (uintptr_t)main_module->text_addr;
    if (main_module->text_size < TF1_IMAGE_RESULT_CONTINUE + 8u)
        return -10;
    request_site = (volatile uint32_t *)(base + TF1_IMAGE_REQUEST_OFFSET);
    result_site = (volatile uint32_t *)(base + TF1_IMAGE_RESULT_OFFSET);
    request_words[0] = request_site[0];
    request_words[1] = request_site[1];
    result_words[0] = result_site[0];
    result_words[1] = result_site[1];
    status = tf1_image_probe_plan(request_words, result_words, base,
        (uintptr_t)&tf1_image_request_hook,
        (uintptr_t)&tf1_image_result_hook, jumps);
    if (status < 0) return status;
    g_tf1_eboot_image_base = (uint32_t)base;
    /* Both sites are fully validated before the first mutation. If an
     * unexpected instruction/region is found, neither site is modified. */
    request_site[0] = jumps[0];
    request_site[1] = 0;
    result_site[0] = jumps[1];
    result_site[1] = 0;
    sceKernelDcacheWritebackInvalidateAll();
    sceKernelIcacheInvalidateAll();
    if (request_site[0] != jumps[0] || request_site[1] != 0
        || result_site[0] != jumps[1] || result_site[1] != 0) {
        /* Restore both sites if any write failed. */
        request_site[0] = request_words[0];
        request_site[1] = request_words[1];
        result_site[0] = result_words[0];
        result_site[1] = result_words[1];
        sceKernelDcacheWritebackInvalidateAll();
        sceKernelIcacheInvalidateAll();
        g_tf1_eboot_image_base = 0;
        return -11;
    }
    return 0;
}
#endif



#ifdef TF1_GRAPHICS_RAM_ALIAS
extern void tf1_graphics_ram_getter_hook(void);
static int tf1_install_graphics_ram_alias(const Tf1Module *mod)
{
    uintptr_t base = (uintptr_t)mod->text_addr;
    uintptr_t site = base + TF1_RAM_INDEX_GETTER_OFFSET;
    volatile uint32_t *words;
    uint32_t jump;
    unsigned intr;
    if (mod->text_size < TF1_RAM_INDEX_GETTER_OFFSET + 16u) return -1;
    if ((site & 3u) || ((site + 4u) & 0xf0000000u)
        != ((uintptr_t)&tf1_graphics_ram_getter_hook & 0xf0000000u)) return -2;
    words = (volatile uint32_t *)site;
    jump = 0x08000000u | (((uint32_t)(uintptr_t)&tf1_graphics_ram_getter_hook >> 2) & 0x03ffffffu);
    intr = sceKernelCpuSuspendIntr();
    if (words[0] != TF1_RAM_INDEX_GETTER_WORD0 ||
        words[1] != TF1_RAM_INDEX_GETTER_WORD1 ||
        words[2] != TF1_RAM_INDEX_GETTER_WORD2 ||
        words[3] != TF1_RAM_INDEX_GETTER_WORD3) {
        sceKernelCpuResumeIntr(intr);
        return -3;
    }
    words[0] = jump;
    words[1] = 0;
    sceKernelDcacheWritebackInvalidateAll();
    sceKernelIcacheInvalidateAll();
    if (words[0] != jump || words[1] != 0) {
        words[0] = TF1_RAM_INDEX_GETTER_WORD0;
        words[1] = TF1_RAM_INDEX_GETTER_WORD1;
        sceKernelDcacheWritebackInvalidateAll();
        sceKernelIcacheInvalidateAll();
        sceKernelCpuResumeIntr(intr);
        return -4;
    }
    sceKernelCpuResumeIntr(intr);
    return 0;
}
#endif

#ifdef TF1_PASSWORD_PROBE
volatile uint32_t g_tf1_eboot_password_base;
extern void tf1_password_search_hook(void);

static int tf1_install_password_probe(const Tf1Module *main_module)
{
    volatile uint32_t *site;
    uint32_t original[2], jump;
    uintptr_t base = (uintptr_t)main_module->text_addr;
    int status;
    if (main_module->text_size < TF1_PASSWORD_SEARCH_CONTINUE + 4u)
        return -10;
    site = (volatile uint32_t *)(base + TF1_PASSWORD_SEARCH_OFFSET);
    original[0] = site[0];
    original[1] = site[1];
    status = tf1_password_probe_plan(original, base,
        (uintptr_t)&tf1_password_search_hook, &jump);
    if (status < 0) return status;
    g_tf1_eboot_password_base = (uint32_t)base;
    site[0] = jump;
    site[1] = 0u;
    sceKernelDcacheWritebackInvalidateAll();
    sceKernelIcacheInvalidateAll();
    if (site[0] != jump || site[1] != 0u) {
        site[0] = original[0];
        site[1] = original[1];
        sceKernelDcacheWritebackInvalidateAll();
        sceKernelIcacheInvalidateAll();
        g_tf1_eboot_password_base = 0;
        return -11;
    }
    return 0;
}
#endif


extern const unsigned char g_tf1_probe_padding[TF1_PROBE_PADDING_SIZE];
extern void tf1_lookup_hook_asm(void);

static int find_module(const char *name, Tf1Module *out)
{
    SceUID modules[64];
    int count = 0;
    int index;
    int status = sceKernelGetModuleIdList(modules, sizeof(modules), &count);

    if (status < 0) {
        return status;
    }
    if (count > 64) {
        count = 64;
    }

    for (index = 0; index < count; ++index) {
        SceKernelModuleInfo info;
        memset(&info, 0, sizeof(info));
        info.size = sizeof(info);
        if (sceKernelQueryModuleInfo(modules[index], &info) < 0) {
            continue;
        }
        if (strcmp(info.name, name) != 0) {
            continue;
        }

        out->uid = modules[index];
        out->text_addr = info.text_addr;
        out->text_size = info.text_size;
        /* The audited EU Duel Engine has one PT_LOAD segment. Avoid treating
         * text_size alone as the readable span for its data registrations. */
        out->image_size = info.nsegment == 1
            && (uint32_t)info.segmentaddr[0] == info.text_addr
            && info.segmentsize[0] > 0 ? (unsigned int)info.segmentsize[0] : 0;
        return 1;
    }
    return 0;
}

#ifdef TF1_CARD_DB_ENABLE
/* libselect_card.prx, module name "modselect_card". The original rental
 * enumeration filters every valid Card ID through a separate sorted table
 * (resource selector 0x8031). The vanilla lookup may exclude added ID 4661.
 * Preserve its native binary search for all original IDs; the bridge only
 * supplies 4661 as an eligible *index* when that resource table exists.
 * The native bit-0 password-unlock gate is still checked separately. */
#define TF1_RENTAL_MODULE_NAME "modselect_card"
#define TF1_RENTAL_LOOKUP_OFFSET 0x0B98u
#define TF1_RENTAL_LOOKUP_CONTINUE 0x0BA8u
#define TF1_RENTAL_ORIGINAL_BRANCH 0x14A00003u
#define TF1_RENTAL_ORIGINAL_DELAY 0x00001021u
#define TF1_RENTAL_CAPACITY_ORIGINAL 0x24050993u
#define TF1_RENTAL_CAPACITY_EXPANDED 0x24050994u /* single-card legacy */
volatile uint32_t g_tf1_rental_binary_search_continue;
extern void tf1_rental_binary_search_bridge(void);
static int s_tf1_rental_attempt_status = 777;
static SceUID s_tf1_rental_attempt_uid;
static uintptr_t s_tf1_rental_attempt_base;
static void tf1_try_install_rental_index(void)
{
    Tf1Module mod;
    uintptr_t base, patch_pc;
    volatile uint32_t *target;
    volatile uint32_t *capacities[3];
    uint32_t jump, expanded = TF1_RENTAL_CAPACITY_EXPANDED;
    unsigned intr, i;
#ifdef TF1_DYNAMIC_CARDS
    if (tf1_dynamic_count() == 0 || tf1_dynamic_count() > TF1_DYNAMIC_MAX_CARDS) return;
    expanded = TF1_RENTAL_CAPACITY_ORIGINAL + tf1_dynamic_count();
#endif
    int found, status;
    static const uint32_t cap_offsets[3] = {0x5A94u, 0x5B04u, 0x5B5Cu};
    if (s_tf1_db_state != 1 || !s_tf1_ownership_guard_ready) return;
    found = find_module(TF1_RENTAL_MODULE_NAME, &mod);
    if (found != 1) {
        s_tf1_rental_attempt_uid = 0;
        s_tf1_rental_attempt_base = 0;
        s_tf1_rental_attempt_status = 777;
        return;
    }
    base = (uintptr_t)mod.text_addr;
    patch_pc = base + TF1_RENTAL_LOOKUP_OFFSET;
    status = 0;
    if (mod.text_size <= 0x5B60u) status = -1;
    else if ((patch_pc & 3u) || ((patch_pc + 4u) & 0xf0000000u)
        != ((uintptr_t)&tf1_rental_binary_search_bridge & 0xf0000000u)) status = -2;
    if (status == 0) {
        target = (volatile uint32_t *)patch_pc;
        jump = 0x08000000u
            | (((uint32_t)(uintptr_t)&tf1_rental_binary_search_bridge >> 2) & 0x03ffffffu);
        for (i = 0; i < 3u; ++i) capacities[i] =
            (volatile uint32_t *)(base + cap_offsets[i]);
        /* Re-check each poll: modules can unload/reload at the same base. */
        if (target[0] == jump && target[1] == 0u
            && capacities[0][0] == expanded
            && capacities[1][0] == expanded
            && capacities[2][0] == expanded) return;
        if (target[0] != TF1_RENTAL_ORIGINAL_BRANCH
            || target[1] != TF1_RENTAL_ORIGINAL_DELAY
            || ((volatile uint32_t *)(base+TF1_RENTAL_LOOKUP_CONTINUE))[0] != 0x94A30000u)
            status = -3;
        for (i = 0; i < 3u; ++i)
            if (capacities[i][0] != TF1_RENTAL_CAPACITY_ORIGINAL) status = -4;
        if (status == 0) {
            intr = sceKernelCpuSuspendIntr();
            g_tf1_rental_binary_search_continue = (uint32_t)(base + TF1_RENTAL_LOOKUP_CONTINUE);
            /* +1 entry in all three card-list capacities, before exposure. */
            for (i = 0; i < 3u; ++i) capacities[i][0] = expanded;
            target[0] = jump;
            target[1] = 0u;
            sceKernelDcacheWritebackInvalidateAll();
            sceKernelIcacheInvalidateAll();
            if (target[0] != jump || target[1] != 0u) {
                target[0] = TF1_RENTAL_ORIGINAL_BRANCH;
                target[1] = TF1_RENTAL_ORIGINAL_DELAY;
                for (i = 0; i < 3u; ++i)
                    capacities[i][0] = TF1_RENTAL_CAPACITY_ORIGINAL;
                sceKernelDcacheWritebackInvalidateAll();
                sceKernelIcacheInvalidateAll();
                status = -5;
            }
            sceKernelCpuResumeIntr(intr);
        }
    }
    if (s_tf1_rental_attempt_uid != mod.uid || s_tf1_rental_attempt_base != base
        || s_tf1_rental_attempt_status != status) {
        s_tf1_rental_attempt_uid = mod.uid;
        s_tf1_rental_attempt_base = base;
        s_tf1_rental_attempt_status = status;
        sceKernelPrintf("[TF1M] rental index hook install=%d base=%08X capacity=%u cards=%u\n",
            status, (unsigned)base, (unsigned)(expanded & 0xffffu),
#ifdef TF1_DYNAMIC_CARDS
            (unsigned)tf1_dynamic_count()
#else
            1u
#endif
            );
    }
}
#endif

static int module_is_same(const Tf1Module *expected)
{
    SceKernelModuleInfo info;

    memset(&info, 0, sizeof(info));
    info.size = sizeof(info);
    if (sceKernelQueryModuleInfo(expected->uid, &info) < 0) {
        return 0;
    }
    return strcmp(info.name, TF1_DUEL_MODULE_NAME) == 0
        && info.text_addr == expected->text_addr
        && info.text_size == expected->text_size;
}

static int install_duel_hook(const Tf1Module *duel)
{
    uint32_t expected_jump;
    int registry_status;
    int candidate_registry_status;
    int secondary_status;

    if (duel->text_size < TF1_LOOKUP_HOOK_OFFSET + TF1_LOOKUP_PATCH_SIZE) {
        return -1;
    }

    injector.SetGameBaseAddress(duel->text_addr, duel->text_size);
    if (injector.ReadMemory32(TF1_LOOKUP_HOOK_OFFSET)
            != TF1_LOOKUP_ORIGINAL_WORD_0
        || injector.ReadMemory32(TF1_LOOKUP_HOOK_OFFSET + 4)
            != TF1_LOOKUP_ORIGINAL_WORD_1) {
        return -2;
    }

#ifdef TF1_LUA_MINIMAL_TEST
    tf1_diag_5g2_reset();
#endif
    g_tf1_duel_text_addr = duel->text_addr;
    /* Diagnostic-only checkpoint: an empty plan writes nothing. Custom
     * secondary policies will require a separately validated authoring plan. */
    secondary_status = tf1_secondary_apply(duel->text_addr,
        duel->image_size, NULL, 0);
    sceKernelPrintf("[TF1M] secondary image verify=%08X span=%08X rows=941\n",
        secondary_status, duel->image_size);
    if (secondary_status == TF1_SECONDARY_OK) tf1_secondary_forget();
#ifdef TF1_NATIVE_MULTI_TRIGGER_PROBE
    tf1_mtp_prepare();
    sceKernelPrintf("[TF1MULTI] prepared=%u first=%u\n",tf1_mtp_count(),(unsigned)tf1_mtp_card());
#ifdef TF1_NATIVE_TRIGGER_SUBSCRIPTIONS
    {
        unsigned i;
        for(i=0;i<tf1_mtp_count();++i) {
            uint16_t id=tf1_mtp_card_at(i);
            sceKernelPrintf("[TF1SUB] id=%u N=%u\n",(unsigned)id,
                (unsigned)tf1_mtp_has_event(id,TF1_NATIVE_EVENT_NORMAL_SUMMON));
            sceKernelPrintf("[TF1SUB] id=%u S=%u\n",(unsigned)id,
                (unsigned)tf1_mtp_has_event(id,TF1_NATIVE_EVENT_STANDBY_PHASE));
            sceKernelPrintf("[TF1SUB] id=%u E=%u\n",(unsigned)id,
                (unsigned)tf1_mtp_has_event(id,TF1_NATIVE_EVENT_END_PHASE));
        }
    }
#endif
#endif
#ifdef TF1_NATIVE_NORMAL_OTHER
    tf1_onp_prepare();
    sceKernelPrintf("[TF1OTHER] normal=%u flip=%u\n",tf1_onp_count(),tf1_onp_flip_count());
    sceKernelPrintf("[TF1OTHER] special=%u\n",tf1_onp_special_count());
#endif
#ifdef TF1_NATIVE_FLIP_TRIGGER_PROBE
    tf1_flp_prepare();
    sceKernelPrintf("[TF1FLIP] prepared=%u\n",tf1_flp_count());
#endif
#ifdef TF1_NATIVE_STANDBY_TRIGGER
    tf1_stb_prepare();
    sceKernelPrintf("[TF1STANDBY] subscribed=%u\n",tf1_stb_count());
#endif
#ifdef TF1_NATIVE_END_PHASE_TRIGGER
    tf1_end_prepare();
    sceKernelPrintf("[TF1END] subscribed=%u\n",tf1_end_count());
#endif
#ifdef TF1_FUSION_TRIGGER_PROBE
    tf1_ftp_prepare();
    sceKernelPrintf("[TF1TRIG] group-1 Lua plans=%u (on may filter event)\n",
        tf1_ftp_count());
#endif
#ifdef TF1_NATIVE_NORMAL_TRIGGER_PROBE
    tf1_ntp_prepare();
    sceKernelPrintf("[TF1NORMAL] prepared=%u card=%u\n",tf1_ntp_count(),
                    (unsigned)tf1_ntp_card(0u));
#endif
    registry_status = tf1_registry_bind(duel->text_addr);
    if (registry_status < 0) {
        sceKernelPrintf("[TF1M] registry bind FAIL=%08X\n", registry_status);
        g_tf1_duel_text_addr = 0;
        return -3;
    }
#ifdef TF1_LUA_RUNTIME_CTX
    {
        const Tf1LuaNativeProgram *test=tf1_lua_native_program_find(4348u);
        sceKernelPrintf("[TF1M] 5G5.1 bind 4348 plan=%u runtime=%u group=%d\n",
            test!=NULL, test ? (unsigned)test->runtime_mode : 0u,
            test ? (int)test->group : -1);
    }
#endif
    sceKernelPrintf(
        "[TF1M] registry groups=%u,%u,%u,%u\n",
        (unsigned int)g_tf1_custom_group_count[0],
        (unsigned int)g_tf1_custom_group_count[1],
        (unsigned int)g_tf1_custom_group_count[2],
        (unsigned int)g_tf1_custom_group_count[3]
    );
    /*
     * Candidate enumeration is an optional backend layered under the main
     * semantic effect registry. A candidate-backend validation failure must
     * never disable the central custom-effect lookup: field-only custom cards
     * remain valid and the failure stays visible in the log for diagnosis.
     */
    candidate_registry_status = tf1_candidate_registry_bind(duel->text_addr);
    if (candidate_registry_status < 0) {
        sceKernelPrintf(
            "[TF1M] candidate backend DISABLED status=%08X\n",
            candidate_registry_status
        );
    } else {
        sceKernelPrintf(
            "[TF1M] candidate backend ready custom=%u\n",
            tf1_candidate_registry_count()
        );
    }
    g_hook_site = (volatile uint32_t *)(duel->text_addr
        + TF1_LOOKUP_HOOK_OFFSET);

    injector.MakeJMPwNOP(
        TF1_LOOKUP_HOOK_OFFSET,
        (uintptr_t)&tf1_lookup_hook_asm
    );
    sceKernelDcacheWritebackInvalidateAll();
    sceKernelIcacheInvalidateAll();

    expected_jump = 0x08000000u
        | (((uint32_t)(uintptr_t)&tf1_lookup_hook_asm >> 2) & 0x03FFFFFFu);
    if (g_hook_site[0] != expected_jump || g_hook_site[1] != 0) {
        tf1_candidate_registry_forget();
        tf1_registry_clear();
        g_tf1_duel_text_addr = 0;
        g_hook_site = 0;
        return -5;
    }

#if defined(TF1_CONTINUOUS_FORMULA_PROBE) || defined(TF1_DYNAMIC_FORMULA_PROBE)
    /* Optional diagnostic profile: failure leaves the provider vanilla. */
    sceKernelPrintf("[TF1M] continuous formula bind=%d provider=4675\n",
        tf1_stat_formula_backend_bind(duel->text_addr, &probe_formula_plan));
#endif
#ifdef TF1_AUTHORING_PROTOCOLS_PROBE
    sceKernelPrintf("[TF1M] authoring continuous=%d\n",tf1_stat_formula_backend_bind(duel->text_addr,&authoring_probe_formula_plan));
    sceKernelPrintf("[TF1M] authoring equipment=%d\n",tf1_equipment_formula_bind(duel->text_addr));
#endif
#ifdef TF1_MIXED_MONSTERS_PROBE
    /* Last installation step: only these two secondary alternatives change.
     * Failure leaves all original secondary handlers in place. */
    secondary_status = tf1_secondary_apply(duel->text_addr,duel->image_size,
        mixed_monster_policies,2);
    sceKernelPrintf("[TF1M] mixed monster secondary plan=%08X rows=2\n",secondary_status);
#endif
#ifdef TF1_NATIVE_RECIPES
    {
        int recipe_status=tf1_native_recipes_install(duel->text_addr,duel->image_size);
        sceKernelPrintf("[TF1M] native Fusion/Ritual recipes install=%d (optional)\n",recipe_status);
    }
#endif
#ifdef TF1_NATIVE_ARCHETYPES
    {
        int archetype_status=tf1_archetypes_bridge_install(duel->text_addr,duel->image_size);
        sceKernelPrintf("[TF1M] 5D2 native archetype status=%d hooks=%u\n",
            archetype_status,tf1_archetypes_bridge_installed());
    }
#endif
#ifdef TF1_FUSION_OBSERVER
    /* Optional probe. Failure leaves all existing native effects untouched. */
    {
        int probe_status = tf1_fobs_install(duel->text_addr, duel->text_size);
#ifdef TF1_FOBS_SUMMON_ROUTE
        sceKernelPrintf("[TF1ROUTE] install=%d active_sites=%u\n",
                        probe_status,tf1_fobs_active_site_count());
#else
        sceKernelPrintf("[TF1OBS] call-flow observer install=%d (259 callsites, observe-only)\n",
            probe_status);
#endif
    }
#endif
#ifdef TF1_NATIVE_MULTI_TRIGGER_PROBE
    /* A producer with zero candidates returns 1: this is a successful skip,
     * not a failed hook. Do not publish G1 readiness until ALL requested
     * producer installations, including Standby, have been evaluated. */
    int mtp_special_ok=1, mtp_normal_ok=1, mtp_flip_ok=1, mtp_standby_ok=1, mtp_end_ok=1, mtp_other_ok=1;
#endif
#ifdef TF1_FUSION_TRIGGER_PROBE
    {
        int r=tf1_ftp_install(duel->text_addr,duel->text_size);
        sceKernelPrintf("[TF1TRIG] gate install=%d site=1FD74 lua-group1=%u\n",
                        r,tf1_ftp_count());
#ifdef TF1_NATIVE_MULTI_TRIGGER_PROBE
        mtp_special_ok=tf1_trigger_producer_ready(r,tf1_ftp_count());
#endif
        sceKernelPrintf("[TF1AB] variant=%u target_offset=%u\n",
                        tf1_ftp_ab_variant(),(unsigned)tf1_ftp_ab_target_offset());
    }
#endif
#ifdef TF1_NATIVE_NORMAL_TRIGGER_PROBE
    {
        int r=tf1_ntp_install(duel->text_addr,duel->text_size);
        sceKernelPrintf("[TF1NORMAL] install=%d site=1E684\n",r);
#ifdef TF1_NATIVE_MULTI_TRIGGER_PROBE
        mtp_normal_ok=tf1_trigger_producer_ready(r,tf1_ntp_count());
#endif
    }
#endif
#ifdef TF1_NATIVE_NORMAL_OTHER
    {int r=tf1_onp_install(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OTHER] install=%d site=1E45C\n",r);
#ifdef TF1_NATIVE_MULTI_TRIGGER_PROBE
     mtp_other_ok=tf1_trigger_producer_ready(r,tf1_onp_count());
#endif
    }
    {int r=tf1_onp_install_flip(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OTHER] flip_install=%d site=1ED68\n",r);
    }
    {int r=tf1_onp_install_special(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OTHER] special_install=%d site=200A0\n",r);
    }
#ifdef TF1_NATIVE_BATTLE_SUBSCRIPTIONS
    {int r=tf1_onp_install_attack(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] attack_install=%d site=34870\n",r);
    }
    {int r=tf1_onp_install_damage(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] damage_install=%d site=35800\n",r);
    }
    {int r=tf1_onp_install_summon_attempt(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] summon_attempt_install=%d site=1D8D0\n",r);
    }
    {int r=tf1_onp_install_chain_replay(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] chain_replay_install=%d site=2F84C\n",r);
    }
    {int r=tf1_onp_install_chain_receive(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] chain_receive_install=%d site=48400\n",r);
    }
    {int r=tf1_onp_install_chain_resolution(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] chain_resolution_install=%d site=4D200\n",r);
    }
    {int r=tf1_onp_install_main_end(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] main_end_install=%d site=3E634\n",r);
    }
    {int r=tf1_onp_install_main_end_alt(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] main_end_alt_install=%d site=117C\n",r);
    }
    {int r=tf1_onp_install_main_final(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] main_final_install=%d site=3E79C\n",r);
    }
    {int r=tf1_onp_install_exchange(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] exchange_install=%d site=CDCDC\n",r);
    }
    {int r=tf1_onp_install_attack_negated(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] attack_negated_install=%d site=CDAFC\n",r);
    }
    {int r=tf1_onp_install_battle_buffer(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] battle_buffer_install=%d site=CDB0C\n",r);
    }
    {int r=tf1_onp_install_battle_return(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] battle_return_install=%d site=CDBCC\n",r);
    }
    {int r=tf1_onp_install_control(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] control_install=%d site=CDCCC\n",r);
    }
    {int r=tf1_onp_install_proxy(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] proxy_install=%d site=318B8\n",r);
    }
    {unsigned mask=tf1_onp_install_off_field_effect_requests(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] off_field_effect_request_sites=%u\n",mask);
    }
    {unsigned mask=tf1_onp_install_hand_effect_requests(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] hand_effect_request_sites=%u\n",mask);
    }
    {unsigned mask=tf1_onp_install_alt_spell_trap_requests(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] alt_spell_trap_request_sites=%u\n",mask);
    }
    {int r=tf1_onp_install_paired_spell_trap_request(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] paired_spell_trap_request_install=%d site=2FAF8\n",r);
    }
    {int r=tf1_onp_install_spell_trap_request(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] spell_trap_request_install=%d site=2FB60\n",r);
    }
    {int r=tf1_onp_install_forced_activation(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] forced_activation_install=%d site=8BB20\n",r);
    }
    {unsigned mask=tf1_onp_install_battle_reveal(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] battle_reveal_sites=%u\n",mask);
    }
    {int r=tf1_onp_install_fusion_materials(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] fusion_materials_install=%d site=CDDCC\n",r);
    }
    {int r=tf1_onp_install_copied_spell_resolution(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] copied_spell_resolution_install=%d site=9BFEC\n",r);
    }
    {int r=tf1_onp_install_monster_set(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] monster_set_install=%d site=211E8\n",r);
    }
    {int r=tf1_onp_install_special_result_step(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] special_result_install=%d site=20680\n",r);
    }
    {int r=tf1_onp_install_special_alt_step(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] special_alt_install=%d site=20698\n",r);
    }
    {int r=tf1_onp_install_valkyrion_summon(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] valkyrion_summon_install=%d site=48320\n",r);
    }
    {unsigned failures=tf1_onp_install_spell_summon_origins(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] spell_summon_origin_failures=%u\n",failures);
    }
    {unsigned mask=tf1_onp_install_deck_arrival(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] deck_arrival_install_mask=%u\n",mask);
    }
    {int r=tf1_onp_install_turn_skip_clear(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] turn_skip_clear_install=%d site=CD92C\n",r);}
    {int r=tf1_onp_install_turn_skip(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] turn_skip_install=%d site=CDB1C\n",r);}
    {int r=tf1_onp_install_end_skip(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] end_skip_install=%d slot=10AC90\n",r);}
    {int r=tf1_onp_install_battle_cleanup(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] battle_cleanup_install=%d\n",r);
    }
    {int r=tf1_onp_install_main1_skip(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] main1_skip_install=%d slot=10AC8C\n",r);}
    {int r=tf1_onp_install_draw_end(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] draw_end_install=%d slot=10AC84\n",r);}
    {int r=tf1_onp_install_standby_skip(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] standby_skip_install=%d slot=10AC88\n",r);}
    {int r=tf1_onp_install_draw_skip(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] draw_skip_install=%d site=3AAD4\n",r);}
    {int r=tf1_onp_install_card_reveal(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] card_reveal_install=%d site=CDBAC\n",r);}
    {int r=tf1_onp_install_deck_graveyard_exchange(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] deck_gy_exchange_install=%d site=CDEAC\n",r);}
    {int r=tf1_onp_install_hand_visibility(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] hand_visibility_install=%d site=CDE1C\n",r);
    }
    {int r=tf1_onp_install_hand_shuffle(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] hand_shuffle_install=%d site=D6B5C\n",r);
    }
    {int r=tf1_onp_install_turn_change(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] turn_change_install=%d site=CD93C\n",r);
    }
    {int r=tf1_onp_install_battle_start(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] battle_start_install=%d site=CD9EC\n",r);
    }
    {unsigned mask=tf1_onp_install_main_starts(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] main_start_install_mask=%u\n",mask);
    }
    {int r=tf1_onp_install_end_start(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] end_start_install=%d site=CDA0C\n",r);
    }
    {unsigned mask=tf1_onp_install_initial_phase_starts(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] initial_phase_start_install_mask=%u\n",mask);
    }
    {int r=tf1_onp_install_battle_skip(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] battle_skip_install=%d site=3E658\n",r);
    }
    {int r=tf1_onp_install_battle_skip_alt(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] battle_skip_alt_install=%d site=119C\n",r);
    }
    {int r=tf1_onp_install_battle_skip_stage(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] battle_skip_stage_install=%d site=3EC4C\n",r);
    }
    {int r=tf1_onp_install_draw_phase(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] draw_phase_install=%d site=3AFC8\n",r);
    }
    {int r=tf1_onp_install_chain_window(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] chain_window_install=%d site=4E230\n",r);
    }
    {int r=tf1_onp_install_chain_link(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] chain_link_install=%d site=4E0B8\n",r);
    }
    {int r=tf1_onp_install_shuffle(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] shuffle_install=%d site=CDE3C\n",r);
    }
    {int r=tf1_onp_install_pending_damage(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] pending_damage_install=%d site=36610\n",r);
    }
    {int r=tf1_onp_install_calculation(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] calculation_install=%d site=35FB0\n",r);
    }
    {int r=tf1_onp_install_battle_step(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] battle_step_install=%d site=348C4\n",r);
    }
    {int r=tf1_onp_install_graveyard_departure(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] gy_departure_install=%d site=E06E0\n",r);
    }
    {int r=tf1_onp_install_draw_deck_pop(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] draw_deck_pop_install=%d site=DFAE4\n",r);
    }
    {int r=tf1_onp_install_deck_departure(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] deck_departure_install=%d site=E06D0\n",r);
    }
    {unsigned failures=tf1_onp_install_draw_request(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] draw_request_failures=%u\n",failures);
    }
    {unsigned failures=tf1_onp_install_valkyrion_tribute_origin(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] valkyrion_tribute_origin_failures=%u\n",failures);
    }
    {unsigned failures=tf1_onp_install_ritual_tribute_origin(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] ritual_tribute_origin_failures=%u\n",failures);
    }
    {int result=tf1_onp_install_normal_tribute_origin(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] normal_tribute_origin_install=%d site=1DBCC\n",result);
    }
    {int result=tf1_onp_install_tribute_clear(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] tribute_clear_install=%d site=D35D4\n",result);
    }
    {int result=tf1_onp_install_tribute_promotion(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] tribute_promotion_install=%d site=CE124\n",result);
    }
    {int result=tf1_onp_install_hand_tribute_request(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] hand_tribute_request_install=%d site=C3350\n",result);
    }
    {int result=tf1_onp_install_tribute_request(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] tribute_request_install=%d site=C9AC0\n",result);
    }
    {int result=tf1_onp_install_spell_trap_face(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] spell_trap_face_install=%d site=CDC4C\n",result);
    }
    {unsigned failures=tf1_onp_install_counters_cleared_on_set(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] counters_cleared_on_set_failures=%u\n",failures);
    }
    {int r=tf1_onp_install_counters_changed(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] counters_changed_install=%d site=CDCBC\n",r);
    }
    {int r=tf1_onp_install_draw_shortfall(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] draw_shortfall_install=%d site=CDE4C\n",r);
    }
    {int r=tf1_onp_install_field_departure_commit(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] field_departure_commit_install=%d site=E07A8\n",r);
    }
    {int r=tf1_onp_install_banished_departure(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] banished_departure_install=%d site=E97D0\n",r);
    }
    {int r=tf1_onp_install_fusion_deck_departure(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] fusion_deck_departure_install=%d site=E06C0\n",r);
    }
    {int r=tf1_onp_install_hand_departure(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] hand_departure_install=%d site=E0710\n",r);
    }
    {int r=tf1_onp_install_token_removed(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] token_removed_install=%d site=CDC0C\n",r);
    }
    {int r=tf1_onp_install_token_placed(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] token_placed_install=%d site=CCB7C\n",r);
    }
    {int r=tf1_onp_install_rocket_penalty(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] rocket_penalty_install=%d site=CDC5C\n",r);
    }
    {int r=tf1_onp_install_relation_removed(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] relation_removed_install=%d site=CDC6C\n",r);
    }
    {int r=tf1_onp_install_relation(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] relation_install=%d site=CDD1C\n",r);
    }
    {int r=tf1_onp_install_banish(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] banish_install=%d site=E088C\n",r);
    }
    {int r=tf1_onp_install_banish_direct(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] banish_direct_install=%d site=D4C78\n",r);
    }
    {int r=tf1_onp_install_discard(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] discard_install=%d site=C36D4\n",r);
    }
    {int r=tf1_onp_install_hand(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] hand_install=%d site=E089C\n",r);
    }
    {int r=tf1_onp_install_set(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] set_install=%d site=E08E4\n",r);
    }
    {int r=tf1_onp_install_set_direct(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] set_direct=%d site=D748C\n",r);
    }
    {int r=tf1_onp_install_battle_end(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] battle_end_install=%d site=39C4C\n",r);
    }
    {int r=tf1_onp_install_field_environment(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] field_environment_install=%d\n",r);
    }
    {int r=tf1_onp_install_battle_state_flag(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] battle_state_flag_install=%d\n",r);
    }
    {int r=tf1_onp_install_field_card_id(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] field_card_id_install=%d\n",r);
    }
    {int r=tf1_onp_install_hand_card_reveal(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] hand_card_reveal_install=%d\n",r);
    }
    {int r=tf1_onp_install_random_results(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] random_results_install=%d\n",r);
    }
    {int r=tf1_onp_install_decks_reversed(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] decks_reversed_install=%d\n",r);
    }
    {int r=tf1_onp_install_source_reorder(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] source_reorder_install=%d\n",r);
    }
    {int r=tf1_onp_install_field_shuffle(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] field_shuffle_install=%d site=CC164\n",r);
    }
    {int r=tf1_onp_install_lp_assigned(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] lp_assigned_install=%d site=CDB5C\n",r);
    }
    {int r=tf1_onp_install_battle_damage_cancelled(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] damage_cancel_install=%d site=CDB6C\n",r);
    }
    {int r=tf1_onp_install_lp_gain(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] lp_gain_install=%d site=CDB3C\n",r);
    }
    {int r=tf1_onp_install_damage_commit(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] damage_commit_install=%d site=CDB4C\n",r);
    }
    {int r=tf1_onp_install_reveal(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] reveal_install=%d site=D14C8\n",r);
    }
    {int r=tf1_onp_install_position(duel->text_addr,duel->text_size,duel->image_size);
     sceKernelPrintf("[TF1OBS] position_install=%d site=CDC3C\n",r);
    }
    {int r=tf1_onp_install_draw(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] draw_install=%d site=D4E1C\n",r);
    }
    {int r=tf1_onp_install_graveyard(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] graveyard_install=%d site=E0878\n",r);
    }
    {int r=tf1_onp_install_departure(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] departure_install=%d site=C9D1C\n",r);
    }
    {int r=tf1_onp_install_destroy(duel->text_addr,duel->text_size);
     sceKernelPrintf("[TF1OBS] destroy_install=%d site=CABA0\n",r);
    }
#endif
#endif
#ifdef TF1_NATIVE_FLIP_TRIGGER_PROBE
    {
        int r=tf1_flp_install(duel->text_addr,duel->text_size);
        sceKernelPrintf("[TF1FLIP] install=%d site=1F1B4\n",r);
#ifdef TF1_NATIVE_MULTI_TRIGGER_PROBE
        mtp_flip_ok=tf1_trigger_producer_ready(r,tf1_flp_count());
#endif
    }
#endif
#ifdef TF1_NATIVE_STANDBY_TRIGGER
    {
        int r=tf1_stb_install(duel->text_addr,duel->text_size);
        sceKernelPrintf("[TF1STANDBY] install=%d site=3FE3C\n",r);
#ifdef TF1_NATIVE_MULTI_TRIGGER_PROBE
        mtp_standby_ok=tf1_trigger_producer_ready(r,tf1_stb_count());
#endif
    }
#endif
#ifdef TF1_NATIVE_MULTI_TRIGGER_PROBE
    {
        #ifdef TF1_NATIVE_END_PHASE_TRIGGER
        {int r=tf1_end_install(duel->text_addr,duel->text_size);
         sceKernelPrintf("[TF1END] install=%d site=3B6DC\n",r);
         mtp_end_ok=tf1_trigger_producer_ready(r,tf1_end_count());}
#endif
        /* Other-observer installation is an optional expansion. If it fails,
         * keep all established self/Flip/Special/phase subscriptions usable.
         * Unobserved OTHER requests simply never enter the native queue. */
        int all_ok=mtp_special_ok && mtp_normal_ok && mtp_flip_ok && mtp_standby_ok && mtp_end_ok;
        tf1_mtp_set_ready(all_ok);
        sceKernelPrintf("[TF1MULTI] native_hooks_ready=%u other=%u\n",
                        (unsigned)all_ok,(unsigned)mtp_other_ok);
        sceKernelPrintf("[TF1MULTI] special=%u normal=%u\n",
                        (unsigned)mtp_special_ok,(unsigned)mtp_normal_ok);
        sceKernelPrintf("[TF1MULTI] flip=%u standby=%u\n",
                        (unsigned)mtp_flip_ok,(unsigned)mtp_standby_ok);
        sceKernelPrintf("[TF1MULTI] end=%u\n",(unsigned)mtp_end_ok);
    }
#endif
    g_duel_module = *duel;
    g_hook_installed = 1;
    return 0;
}

static void forget_duel_hook(void)
{
#ifdef TF1_NATIVE_STANDBY_TRIGGER
    tf1_stb_forget();
#endif
#ifdef TF1_NATIVE_END_PHASE_TRIGGER
    tf1_end_forget();
#endif
#ifdef TF1_NATIVE_FLIP_TRIGGER_PROBE
    tf1_flp_forget();
#endif
#ifdef TF1_NATIVE_MULTI_TRIGGER_PROBE
    tf1_mtp_forget();
#endif
#ifdef TF1_NATIVE_NORMAL_OTHER
    tf1_onp_forget();
#endif
#ifdef TF1_NATIVE_NORMAL_TRIGGER_PROBE
    tf1_ntp_forget();
#endif
#ifdef TF1_FUSION_TRIGGER_PROBE
    tf1_ftp_forget();
#endif
#ifdef TF1_FUSION_OBSERVER
    tf1_fobs_forget();
#endif
#ifdef TF1_NATIVE_ARCHETYPES
    tf1_archetypes_bridge_forget();
#endif
#ifdef TF1_NATIVE_RECIPES
    tf1_native_recipes_forget();
#endif
    /* Called only after the native module is gone. */
    tf1_secondary_forget();
    tf1_usage_reset();
    tf1_invocation_reset();
    tf1_equipment_formula_forget();
    tf1_capability_extensions_forget();
    tf1_advanced_battle_forget();
    tf1_attack_backend_forget();
    tf1_restrictions_backend_forget();
    tf1_stat_backend_forget();
    tf1_stat_formula_backend_forget();
    g_hook_installed = 0;
    tf1_candidate_registry_forget();
    tf1_registry_clear();
    g_tf1_duel_text_addr = 0;
    g_hook_site = 0;
}

#ifdef TF1_EXTERNAL_GIM_PREFLIGHT
#include "tf1_graphics_external.h"
#endif
#ifdef TF1_RENTAL_PERSIST
static unsigned s_tf1_unlock_persist_tick;
static void tf1_persist_unlock_tick(void) {
    /* I/O only on worker, never from a native hook or duel callback. */
    if ((++s_tf1_unlock_persist_tick & 63u) == 0u) {
        int r=tf1_rental_persist_flush();
        if (r==1) sceKernelPrintf("[TF1M] custom rental unlocks persisted\n");
        else if (r<0 && (s_tf1_unlock_persist_tick & 8191u)==0u)
            sceKernelPrintf("[TF1M] custom rental persistence write error=%d\n",r);
    }
}
#endif
/* 5H.0: console-only startup audit. These are observation-only snapshots,
 * never used to decide whether an effect is admitted or a card is patched. */
#if defined(TF1_LUA_ENGINE) && defined(TF1_DYNAMIC_CARDS)
static struct { uint16_t id; int status; } s_tf1_new_lua_errors[TF1_DYNAMIC_MAX_CARDS];
static unsigned s_tf1_new_lua_error_count;
static void tf1_report_new_lua_error(unsigned id, int status)
{
    if (s_tf1_new_lua_error_count < TF1_DYNAMIC_MAX_CARDS) {
        s_tf1_new_lua_errors[s_tf1_new_lua_error_count].id=(uint16_t)id;
        s_tf1_new_lua_errors[s_tf1_new_lua_error_count].status=status;
        ++s_tf1_new_lua_error_count;
    }
}
static const char *tf1_report_toml_reason(int status)
{
    switch (status) {
    case -6: return "empty, unreadable or oversized file";
    case -1: return "card capacity reached";
    case -2: return "duplicate card ID";
    case -3: return "invalid TOML or card metadata";
    case -4: return "duplicate card password";
    case -5: return "archetype identifier collision";
    default: return "validation failure";
    }
}
static const char *tf1_report_lua_reason(int status)
{
    switch (status) {
    case -2: return "duplicate script ID";
    case -3: return "script capacity exceeded";
    case -4: case -8: return "invalid Lua environment";
    case -5: return "invalid effect manifest";
    case -6: return "Lua syntax or execution error (see 5F1 log)";
    case -7: return "unsupported native effect definition";
    default: return "script read or loading failure (see 5F1 log)";
    }
}
static void tf1_report_startup(int lua_status, unsigned new_loaded,
                               unsigned new_missing, unsigned new_failed)
{
    unsigned i, original_ready=0, original_fail=0, toml_errors;
    const char *state;
    toml_errors=tf1_dynamic_scan_error_count();
#ifdef TF1_LUA_NATIVE_V2
    original_fail=tf1_lua_original_scan_error_count();
    for (i=0; i<tf1_lua_native_program_count(); ++i) {
        const Tf1LuaNativeProgram *pr=tf1_lua_native_program_at(i);
        if (pr && !tf1_dynamic_find(pr->card_id)) ++original_ready;
    }
#endif
    state=(lua_status<0 || toml_errors || original_fail || new_failed)
        ? "WARNINGS" : "READY";
    sceKernelPrintf("[TF1M] ========== 5H.0 STARTUP REPORT ==========\n");
    sceKernelPrintf("[TF1M] [5H] status=%s (native overrides checked at duel load)\n",state);
    sceKernelPrintf("[TF1M] [5H] new cards TOML accepted=%u rejected=%u\n",
                    tf1_dynamic_count(),toml_errors);
    for (i=0; i<tf1_dynamic_count(); ++i) {
        const Tf1NewCard *card=tf1_dynamic_at(i);
        if (card) sceKernelPrintf("[TF1M] [5H] NEW id=%u name=%s (metadata validated; DB pending)\n",
            (unsigned)card->card_id,card->name ? card->name : "(unnamed)");
    }
#ifdef TF1_EXTERNAL_GIM_PREFLIGHT
    {
        unsigned high=0, medium=0, thumb=0;
        for (i=0; i<tf1_dynamic_count(); ++i) {
            const Tf1NewCard *c=tf1_dynamic_at(i);
            const Tf1ExternalArt *art=c ? tf1_external_graphics_find(c->card_id) : NULL;
            unsigned flags=art ? art->flags : 0u;
            if (flags & TF1_ASSET_READY_HIGH) ++high;
            if (flags & TF1_ASSET_READY_MED) ++medium;
            if (flags & TF1_ASSET_READY_THUMB) ++thumb;
            if (c) sceKernelPrintf("[TF1M] [5H] ART id=%u high=%s medium=%s thumb=%s\n",
                (unsigned)c->card_id,
                (flags & TF1_ASSET_READY_HIGH) ? "direct" : "fallback/unavailable",
                (flags & TF1_ASSET_READY_MED) ? "direct" : "fallback/unavailable",
                (flags & TF1_ASSET_READY_THUMB) ? "direct" : "fallback/unavailable");
        }
        sceKernelPrintf("[TF1M] [5H] direct assets high=%u medium=%u thumbnail=%u of %u new cards\n",
            high,medium,thumb,tf1_dynamic_count());
    }
#endif
    sceKernelPrintf("[TF1M] [5H] Lua VM=%s total_loaded=%u new_loaded=%u new_missing=%u original_effects_prepared=%u\n",
        lua_status>=0 ? "ready" : "FAILED", lua_status>=0 ? tf1_lua_loaded_count() : 0u,
        new_loaded,new_missing,original_ready);
    sceKernelPrintf("[TF1M] [5H] errors TOML=%u original_Lua=%u new_Lua=%u\n",
                    toml_errors, original_fail, new_failed);
    for (i=0; i<toml_errors; ++i) {
        const Tf1DynamicScanError *e=tf1_dynamic_scan_error_at(i);
        if (!e) continue;
        sceKernelPrintf("[TF1M] [5H] ERROR cards/%u/card.toml status=%d line=%u reason=%s\n",
            e->card_id,e->status,e->line,tf1_report_toml_reason(e->status));
    }
    if (toml_errors>TF1_DYNAMIC_MAX_CARDS)
        sceKernelPrintf("[TF1M] [5H] ERROR %u additional TOML failures (details in discovery log)\n",
            toml_errors-TF1_DYNAMIC_MAX_CARDS);
#ifdef TF1_LUA_NATIVE_V2
    for (i=0; i<tf1_lua_native_program_count(); ++i) {
        const Tf1LuaNativeProgram *pr=tf1_lua_native_program_at(i);
        if (pr && !tf1_dynamic_find(pr->card_id))
            sceKernelPrintf("[TF1M] [5H] ORIGINAL id=%u group=%u Lua ready; native override pending\n",
                (unsigned)pr->card_id,(unsigned)pr->group);
    }
    for (i=0; i<original_fail; ++i) {
        const Tf1LuaOriginalScanError *e=tf1_lua_original_scan_error_at(i);
        if (e) sceKernelPrintf("[TF1M] [5H] ERROR original cards/%u/effect.lua status=%d reason=%s\n",
            (unsigned)e->card_id,e->status,tf1_report_lua_reason(e->status));
    }
#endif
    for (i=0; i<s_tf1_new_lua_error_count; ++i)
        sceKernelPrintf("[TF1M] [5H] ERROR new cards/%u/effect.lua status=%d reason=%s\n",
            (unsigned)s_tf1_new_lua_errors[i].id,s_tf1_new_lua_errors[i].status,
            tf1_report_lua_reason(s_tf1_new_lua_errors[i].status));
    if (original_fail>TF1_LUA_MAX_CARDS)
        sceKernelPrintf("[TF1M] [5H] ERROR %u additional original Lua failures (see scan log)\n",
            original_fail-TF1_LUA_MAX_CARDS);
    if (lua_status<0) sceKernelPrintf("[TF1M] [5H] ERROR Lua VM startup status=%d\n",lua_status);
    sceKernelPrintf("[TF1M] ========================================\n");
}
#endif
#if defined(TF1_LUA_NATIVE_V2)
static void tf1_report_native_registration(void)
{
    unsigned group, i, other, previous, total=0, original=0, fresh=0;
    sceKernelPrintf("[TF1M] =========== 5H.0 DUEL REPORT ===========\n");
    for(group=0; group<4; ++group) total+=(unsigned)g_tf1_custom_group_count[group];
    for (group=0; group<4; ++group) {
        for (i=0; i<g_tf1_custom_group_count[group]; ++i) {
            const Tf1CardEffectEntry *entry=&g_tf1_custom_group_table[group][i];
            int already=0;
            /* Count CARD IDs, not effect rows (a card can have several groups). */
            for (other=0; other<=group; ++other) {
                unsigned limit=other==group ? i : (unsigned)g_tf1_custom_group_count[other];
                for (previous=0; previous<limit; ++previous)
                    if (g_tf1_custom_group_table[other][previous].card_id==entry->card_id)
                        already=1;
            }
            if (already) continue;
#ifdef TF1_DYNAMIC_CARDS
            if (tf1_dynamic_find(entry->card_id)) ++fresh;
            else
#endif
                ++original;
            sceKernelPrintf("[TF1M] [5H] %s id=%u group=%u native effect registered\n",
#ifdef TF1_DYNAMIC_CARDS
                tf1_dynamic_find(entry->card_id) ? "NEW-EFFECT" : "ORIGINAL-PATCH",
#else
                "ORIGINAL-PATCH",
#endif
                (unsigned)entry->card_id,group);
        }
    }
    sceKernelPrintf("[TF1M] [5H] native effect rows=%u original cards patched=%u new cards with effects=%u\n",
        total,original,fresh);
#ifdef TF1_CARD_DB_ENABLE
    sceKernelPrintf("[TF1M] [5H] new card DB=%s (published=%u)\n",
        s_tf1_db_state==1 ? "published" : "pending",
        s_tf1_db_state==1 ? tf1_dynamic_count() : 0u);
#endif
    sceKernelPrintf("[TF1M] [5H] native hook=installed; status=READY\n");
    sceKernelPrintf("[TF1M] ========================================\n");
}
#endif
static unsigned s_tf1_rental_scan_tick;
static int duel_worker(SceSize args, void *argp)
{
    (void)args;
    (void)argp;
#ifdef TF1_LUA_MINIMAL_TEST
    unsigned tf1_diag_tick = 0;
#endif

/* 5G9.1: Preserve the proven 5D.3 startup ordering for custom CardInfo.
 * Before the Lua integration, the worker published the CardInfo arena before
 * any Lua/newlib allocation. With custom TOML cards, restore precisely that
 * order; original-card-only Lua builds are deliberately untouched.
 * This is a bounded diagnostic regression fix, not a general sleep at boot. */
#if defined(TF1_LUA_ENGINE) && defined(TF1_CARD_DB_ENABLE) && defined(TF1_DYNAMIC_CARDS)
    if (s_tf1_ownership_guard_ready && tf1_dynamic_count() != 0u) {
        unsigned attempts;
        sceKernelPrintf("[TF1M] 5G9.1 pre-Lua CardInfo first count=%u\n",
                        (unsigned)tf1_dynamic_count());
        for (attempts = 0; attempts < 500u && s_tf1_db_state != 1 &&
             s_tf1_db_state != -200 && s_tf1_db_state != -100; ++attempts) {
            tf1_try_install_card_db();
            if (s_tf1_db_state == 1) break;
            sceKernelDelayThread(10000); /* Wait for the EBOOT CardInfo root. */
        }
        sceKernelPrintf("[TF1M] 5G9.1 pre-Lua CardInfo state=%d attempts=%u\n",
                        s_tf1_db_state, attempts);
        sceKernelPrintf("[TF1M] 5G9.1 pre-Lua memory free=%u max=%u\n",
                        (unsigned)sceKernelTotalFreeMemSize(),
                        (unsigned)sceKernelMaxFreeMemSize());
        if (s_tf1_db_state != 1)
            sceKernelPrintf("[TF1M] 5G9.1 WARNING CardInfo not published before Lua\n");
    }
#endif
#ifdef TF1_LUA_ENGINE
    /* VM lifetime is the plugin lifetime. No Lua call is made from duel hooks. */
    {
        int lua_rc;
        unsigned i;
        unsigned lua_loaded = 0, lua_missing = 0, lua_failed = 0;
        sceKernelPrintf("[TF1M] 5F1 mem before Lua free=%u max=%u\n",
                        (unsigned)sceKernelTotalFreeMemSize(),
                        (unsigned)sceKernelMaxFreeMemSize());
        lua_rc = tf1_lua_start();
        sceKernelPrintf("[TF1M] 5F1 vm startup status=%d free=%u max=%u\n",
                        lua_rc, (unsigned)sceKernelTotalFreeMemSize(),
                        (unsigned)sceKernelMaxFreeMemSize());
        if (lua_rc >= 0) {
#if defined(TF1_LUA_MINIMAL_TEST) && !defined(TF1_LUA_NATIVE_V2)
            /* Opt-in original Spell 4348: loaded on the worker before registry bind. */
            {
                int native_lua_status = tf1_lua_load_card(4348u,
                    "ms0:/PSP/PLUGINS/TF1Effects/cards/4348/effect.lua");
                sceKernelPrintf("[TF1M] 5G2 original card=4348 lua status=%d ready=%d\n",
                    native_lua_status, tf1_lua_minimal_ready());
            }
#endif
#ifdef TF1_LUA_NATIVE_V2
            {
                int count = tf1_lua_native_scan_originals("ms0:/PSP/PLUGINS/TF1Effects/cards");
                sceKernelPrintf("[TF1M] 5G3 original script scan plans=%d\n", count);
#ifdef TF1_VANILLA_HERO_BATCH
                {int n=tf1_lua_native_scan_vanilla_manifests(TF1_MANIFEST_ROOT);
                 sceKernelPrintf("[TF1HERO] original effect-only loaded=%d\n",n);}
#endif
#ifdef TF1_LUA_RUNTIME_CTX
                {
                    const Tf1LuaNativeProgram *test=tf1_lua_native_program_find(4348u);
                    sceKernelPrintf("[TF1M] 5G5.1 boot 4348 plan=%u runtime=%u group=%d (expect 1,1,0)\n",
                        test!=NULL, test ? (unsigned)test->runtime_mode : 0u,
                        test ? (int)test->group : -1);
                }
#endif
            }
#endif
            for (i = 0; i < tf1_dynamic_count(); ++i) {
                const Tf1NewCard *card = tf1_dynamic_at(i);
                char filename[144];
                int loaded;
                if (!card) continue;
#ifdef TF1_VANILLA_HERO_BATCH
                if(tf1_manifest_path(filename,sizeof(filename),TF1_MANIFEST_ROOT,
                                    card->card_id,"effect.lua")<0){++lua_failed;continue;}
#else
                snprintf(filename, sizeof(filename),
                         "ms0:/PSP/PLUGINS/TF1Effects/cards/%u/effect.lua",
                         (unsigned)card->card_id);
#endif
                loaded = tf1_lua_load_card(card->card_id, filename);
                if (loaded == 1) ++lua_loaded;
                else if (loaded == 0) ++lua_missing;
                else { ++lua_failed; tf1_report_new_lua_error(card->card_id,loaded); }
                if (loaded != 0)
                    sceKernelPrintf("[TF1M] 5F1 card=%u script status=%d\n",
                                    (unsigned)card->card_id, loaded);
            }
            sceKernelPrintf("[TF1M] 5F1 script scan discovered=%u loaded=%u missing=%u errors=%u\n",
                            (unsigned)tf1_dynamic_count(), lua_loaded, lua_missing, lua_failed);
            if (lua_loaded == 0)
                sceKernelPrintf("[TF1M] 5F1 WARNING no effect.lua loaded; check installed cards/<ID>/effect.lua\n");
        }
#ifdef TF1_DYNAMIC_CARDS
        tf1_report_startup(lua_rc,lua_loaded,lua_missing,lua_failed);
#endif
    }
#endif
    sceKernelPrintf("[TF1M] PSPModBase worker waiting for modduel_eng\n");
    for (;;) {
#ifdef TF1_CARD_DB_ENABLE
        tf1_try_install_card_db();
        tf1_log_custom_card_states();
#ifdef TF1_RENTAL_PERSIST
        tf1_persist_unlock_tick();
#endif
#ifdef TF1_EXTERNAL_GIM_PREFLIGHT
        if (s_tf1_db_state == 1 && s_tf1_ownership_guard_ready)
            tf1_external_graphics_preflight_once();
#endif
        if ((++s_tf1_rental_scan_tick & 31u) == 0u) {
            tf1_try_install_rental_index();
#ifdef TF1_THUMBNAIL_DONOR
            if (s_tf1_db_state == 1 && s_tf1_ownership_guard_ready)
                tf1_thumb_try_install_modules();
#endif
        }
#endif
        Tf1Module duel;
        int found = find_module(TF1_DUEL_MODULE_NAME, &duel);

        if (found != 1) {
            sceKernelDelayThread(TF1_WAIT_US);
            continue;
        }

        sceKernelPrintf(
            "[TF1M] duel LOADED uid=%08X base=%08X text=%08X\n",
            duel.uid, duel.text_addr, duel.text_size
        );
        found = install_duel_hook(&duel);
        sceKernelPrintf("[TF1M] hook install=%08X\n", found);
        if (found < 0) {
            sceKernelPrintf("[TF1M] [5H] ERROR duel registry/hook install=%d; original effects retained\n",found);
            while (module_is_same(&duel)) {
#ifdef TF1_CARD_DB_ENABLE
                tf1_try_install_card_db();
                tf1_log_custom_card_states();
#ifdef TF1_RENTAL_PERSIST
                tf1_persist_unlock_tick();
#endif
#endif
                sceKernelDelayThread(TF1_ACTIVE_POLL_US);
            }
            continue;
        }

#ifdef TF1_LUA_NATIVE_V2
        tf1_report_native_registration();
#endif
#ifdef TF1_LUA_ENGINE
        tf1_lua_duel_begin(duel.text_addr);
#endif
#ifdef TF1_LUA_MINIMAL_TEST
        tf1_diag_tick = 0;
#ifdef TF1_LUA_NATIVE_V2
        sceKernelPrintf("[TF1M] 5G3 native registry active programs=%u (no field polling)\n",
            tf1_lua_native_program_count());
#else
        sceKernelPrintf("[TF1M] 5G2.1 lookup trace enabled card=4348 (no field polling)\n");
#endif
#endif
        while (module_is_same(&g_duel_module)) {
#ifdef TF1_LUA_ENGINE
            tf1_lua_duel_result_tick((const volatile void *)(uintptr_t)duel.text_addr,
                                     duel.image_size);
#endif
#ifdef TF1_FUSION_TRIGGER_PROBE
            tf1_ftp_worker_tick();
#endif
#ifdef TF1_NATIVE_NORMAL_OTHER
            tf1_onp_worker_tick();
#endif
#ifdef TF1_NATIVE_NORMAL_TRIGGER_PROBE
            tf1_ntp_worker_tick();
#endif
#ifdef TF1_NATIVE_FLIP_TRIGGER_PROBE
            tf1_flp_worker_tick();
#endif
#ifdef TF1_NATIVE_STANDBY_TRIGGER
            tf1_stb_worker_tick();
#endif
#ifdef TF1_NATIVE_END_PHASE_TRIGGER
            tf1_end_worker_tick();
#endif
#ifdef TF1_NATIVE_MULTI_TRIGGER_PROBE
            tf1_mtp_worker_tick();
#endif
#ifdef TF1_FUSION_OBSERVER
            tf1_fobs_worker_tick();
#endif
#ifdef TF1_LUA_RUNTIME_CTX
            tf1_lua_runtime_worker_tick();
#endif
#ifdef TF1_LUA_MINIMAL_TEST
            if (++tf1_diag_tick >= 100u) {
                tf1_diag_tick = 0;
                sceKernelPrintf(
#ifdef TF1_LUA_NATIVE_V2
                    "[TF1M] 5G3 lookup total=%u card4348 groups=%u,%u,%u,%u matched=%u resolve=%u badctx=%u lprc=%d\n",
#else
                    "[TF1M] 5G2.1 lookup total=%u card4348 groups=%u,%u,%u,%u matched=%u resolve=%u badctx=%u lprc=%d\n",
#endif
                    (unsigned)g_tf1_diag_5g2_total,
                    (unsigned)g_tf1_diag_5g2_groups[0],
                    (unsigned)g_tf1_diag_5g2_groups[1],
                    (unsigned)g_tf1_diag_5g2_groups[2],
                    (unsigned)g_tf1_diag_5g2_groups[3],
                    (unsigned)g_tf1_diag_5g2_match,
                    (unsigned)g_tf1_diag_5g2_resolve,
                    (unsigned)g_tf1_diag_5g2_bad_context,
                    (int)g_tf1_diag_5g2_lp_rc);
#ifdef TF1_LUA_RUNTIME_CTX
                sceKernelPrintf("[TF1M] 5G5.1 runtime enter=%u badctx=%u ok=%u fail=%u last_rc=%d actions=%u native_fail=%u\n",
                    (unsigned)g_tf1_diag_5g5_enter,
                    (unsigned)g_tf1_diag_5g5_bad_ctx,
                    (unsigned)g_tf1_diag_5g5_request_ok,
                    (unsigned)g_tf1_diag_5g5_request_fail,
                    (int)g_tf1_diag_5g5_last_request,
                    (unsigned)g_tf1_diag_5g5_actions,
                    (unsigned)g_tf1_diag_5g5_native_fail);
#endif
#ifdef TF1_LUA_FIELD_QUERY
                sceKernelPrintf("[TF1M] 5G6.1 field ok=%u fail=%u\n",
                    (unsigned)g_tf1_diag_5g6_field_ok,
                    (unsigned)g_tf1_diag_5g6_field_fail);
#endif
            }
#endif
#ifdef TF1_CARD_DB_ENABLE
            tf1_try_install_card_db();
            tf1_log_custom_card_states();
#ifdef TF1_RENTAL_PERSIST
            tf1_persist_unlock_tick();
#endif
#endif
            sceKernelDelayThread(TF1_ACTIVE_POLL_US);
        }
        forget_duel_hook();
#ifdef TF1_LUA_ENGINE
        tf1_lua_duel_end();
#endif
        sceKernelPrintf("[TF1M] duel unloaded; waiting next duel\n");
    }

    return 0;
}

int MainInit(void)
{
    SceUID worker;
    int new_card_status = tf1_new_cards_validate_all();
    if (new_card_status != TF1_NEW_CARD_OK) {
        sceKernelPrintf("[TF1M] [5H] ERROR new card validation=%d (no native hooks)\n",new_card_status);
        sceKernelPrintf("[TF1M] new card validation failed=%d (no card hooks enabled)\n", new_card_status);
        /* No experimental native hooks installed: preserve vanilla. */
        return new_card_status;
    }

    g_padding_guard = g_tf1_probe_padding[0]
        ^ g_tf1_probe_padding[TF1_PROBE_PADDING_SIZE - 1];
    worker = sceKernelCreateThread(
        TF1_WORKER_NAME,
        duel_worker,
        TF1_WORKER_PRIORITY,
        TF1_WORKER_STACK,
        0,
        0
    );
    if (worker < 0) {
        sceKernelPrintf("[TF1M] worker create FAIL=%08X\n", worker);
        return worker;
    }
    sceKernelPrintf("[TF1M] MainInit worker=%08X\n", worker);
    return sceKernelStartThread(worker, 0, 0);
}

int module_start(SceSize argc, void *argp)
{
    Tf1Module main_module;
    Tf1Module this_module;
    int found_main;
    int found_self;

    (void)argc;
    (void)argp;
    sceKernelPrintf(
        "[TF1M] module_start PSPModBase path profile=%s\n",
        TF1_BUILD_PROFILE_NAME
    );

    found_main = find_module(TF1_MAIN_MODULE_NAME, &main_module);
    found_self = find_module(MODULE_NAME, &this_module);
    if (found_main != 1 || found_self != 1) {
        sceKernelPrintf(
            "[TF1M] module scan FAIL main=%08X self=%08X\n",
            found_main, found_self
        );
        return -1;
    }

    injector.SetGameBaseAddress(main_module.text_addr, main_module.text_size);
#ifdef TF1_DYNAMIC_CARDS
    /* Must precede ownership state registration and DB publication. */
    {
        int count=tf1_dynamic_scan_once();
        if (count == 0) {
#ifdef TF1_LUA_ENGINE
            /* No new cards: do not install EBOOT/card DB/image hooks.
             * Existing-card effect.lua still needs the normal Lua worker
             * and the native duel-effect registry. In particular, the
             * absence of card.toml for vanilla 4348 is not an error. */
            sceKernelPrintf("[TF1M] 5G2.2 Lua-only mode (no custom card.toml); starting effect worker\n");
            injector.SetModuleBaseAddress(this_module.text_addr, this_module.text_size);
            return MainInit();
#else
            sceKernelPrintf("[TF1M] 5A1 no valid TOML cards; vanilla untouched\n");
            return -1;
#endif
        }
        if (count < 0) {
            /* An unavailable/broken card directory is NOT an empty roster. */
            sceKernelPrintf("[TF1M] [5H] ERROR card discovery status=%d; initialization stopped\n",count);
            sceKernelPrintf("[TF1M] 5G2.2 custom card discovery failed=%d\n", count);
            return -1;
        }
        if (count > (int)TF1_DYNAMIC_MAX_CARDS) return -1;
        /* Multiple cards must never be exposed with only the legacy 4661
         * drawing hooks enabled. Reject before ownership/DB writes. */
        if (count > 1) {
#if !defined(TF1_GRAPHICS_RAM_ALIAS) || !defined(TF1_IMAGE_NEW_CARD_DONOR) || \
    !defined(TF1_GRAPHICS_DIRECT_GIM) || !defined(TF1_THUMB_DIRECT_GIM) || \
    !defined(TF1_EXTERNAL_GIM_PREFLIGHT) || !defined(TF1_THUMBNAIL_DONOR)
            sceKernelPrintf("[TF1M] 5A2 multi-card requires complete image/thumbnail hooks\n");
            return -1;
#endif
        }
        sceKernelPrintf("[TF1M] 5A2 discovered %d cards; native validation still required\n", count);
#ifdef TF1_EXTERNAL_GIM_PREFLIGHT
        /* Preload the immutable image buffers BEFORE CardInfo publishes the
         * new IDs; no render callback performs filesystem IO. */
        tf1_external_graphics_preflight_once();
#endif
    }
#endif
#ifdef TF1_CARD_DB_ENABLE
    if (tf1_custom_states_initialize() != 0) {
        sceKernelPrintf("[TF1M] custom restriction initialization failed; no DB hooks installed\n");
        return -1;
    }
#ifdef TF1_RENTAL_PERSIST
    {
        int loaded = tf1_rental_persist_restore();
        sceKernelPrintf("[TF1M] custom rental unlocks restored=%d (plugin-global)\n",loaded);
        if (loaded < 0) return -1;
    }
#endif
    s_tf1_main_base = main_module.text_addr;
    s_tf1_main_image_size = main_module.image_size;
    sceKernelPrintf("[TF1M] card DB overlay armed base=%08X image_size=%08X\n",
        (unsigned)s_tf1_main_base, (unsigned)s_tf1_main_image_size);
    {
        int guard_status = tf1_install_ownership_guard(&main_module);
        sceKernelPrintf("[TF1M] ownership lookup guard install=%d custom_records=%u mode=plugin-state\n", guard_status, (unsigned)g_tf1_custom_card_state_count);
        if (guard_status != 0) {
            /* No overlay or image changes if guard could not be installed. */
            return -1;
        }
        s_tf1_ownership_guard_ready = 1;
    }
#endif
#ifdef TF1_GRAPHICS_RAM_ALIAS
    /* Enabled only after the inventory guard: no card-database writes here.
     * This hook changes a RAM-only CIP/CPM entry when it is looked up.
     */
    {
        int graphics_status = tf1_install_graphics_ram_alias(&main_module);
        sceKernelPrintf("[TF1M] graphics RAM index alias install=%d donor=4007 targets=registry\n",
                        graphics_status);
        /* A failed optional install must NOT unload the plugin while the
         * already-installed ownership guard points into its text. */
    }
#endif
#ifdef TF1_GRAPHICS_DECODE_TRACE
    tf1_decode_trace_install((uintptr_t)main_module.text_addr, main_module.text_size);
#endif
    injector.SetModuleBaseAddress(this_module.text_addr, this_module.text_size);
#ifdef TF1_IMAGE_PROBE
    {
        int result = tf1_install_image_probe(&main_module);
        sceKernelPrintf("[TF1M] image probe install=%d mode=%s target=4348 donor=4349\n",
            result,
#ifdef TF1_IMAGE_SWAP_TEST
            "donor-swap"
#else
            "observe-only"
#endif
        );
        /* Do not pretend an install failed silently; the duel engine's
         * original effect functionality remains independent. */
    }
#endif
#ifdef TF1_PASSWORD_PROBE
    /* Registration failures must not patch the vanilla EBOOT. */
    if (tf1_new_cards_validate_all() == TF1_NEW_CARD_OK) {
        int status = tf1_install_password_probe(&main_module);
        sceKernelPrintf("[TF1M] password probe install=%d mode=%s\n",
            status,
#ifdef TF1_PASSWORD_DONOR_TEST
            "22222222 -> vanilla donor 4348"
#else
            "observe only, vanilla fallback"
#endif
        );
    }
#endif
    return MainInit();
}
