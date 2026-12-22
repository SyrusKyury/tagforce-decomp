#include <pspkernel.h>
#include <stdint.h>

#include "constants.h"
#include "tf1_candidate_registry.h"
#include "tf1_effect.h"
#include "tf1_api.h"

#define TF1_CARD(card_id) extern const Tf1Card tf1_card_##card_id;
#include "tf1_cards.inc"
#undef TF1_CARD
#ifdef TF1_ENABLE_NEW_CARDS
#define TF1_NEW_CARD_ID(card_id) extern const Tf1Card tf1_card_##card_id;
#include "tf1_new_cards.inc"
#undef TF1_NEW_CARD_ID
#endif

static const Tf1Card *const g_tf1_candidate_cards[] = {
#ifdef TF1_LUA_NATIVE_V2
    NULL,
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
    TF1_CANDIDATE_COMPILED_CARD_COUNT =
        (int)(sizeof(g_tf1_candidate_cards) / sizeof(g_tf1_candidate_cards[0])),

    TF1_B8BC8_WORD0 = 0x27BDFFF0u,
    TF1_B8BC8_WORD1 = 0x00A04821u,
    TF1_B8C28_WORD0 = 0x27BDFFF0u,
    TF1_B8C28_WORD1 = 0xAFBF000Cu
};

uint32_t g_tf1_candidate_bound_duel_base;
static const Tf1EffectContext *g_candidate_context;

static volatile uint32_t *native_word(uint32_t duel_base, uint32_t offset)
{
    return (volatile uint32_t *)(uintptr_t)(duel_base + offset);
}

static uint32_t make_jal_address(uintptr_t target)
{
    return 0x0C000000u
        | (((uint32_t)target >> 2) & 0x03FFFFFFu);
}

static uint32_t make_jal(const void *target)
{
    return make_jal_address((uintptr_t)target);
}

/*
 * These five native call sites carry R_MIPS_26 relocations in the EU PRX.
 * After the PSP loader relocates modduel_eng, the instruction word therefore
 * encodes (duel_base + target_offset), not the link-time target offset alone.
 */
static uint32_t native_jal(uint32_t duel_base, uint32_t target_offset)
{
    return make_jal_address((uintptr_t)duel_base + target_offset);
}

static int backend_is_pristine(uint32_t duel_base)
{
    return *native_word(duel_base, TF1_DUEL_CANDIDATE_ENUMERATE_RESET_OFFSET)
            == TF1_B8BC8_WORD0
        && *native_word(duel_base, TF1_DUEL_CANDIDATE_ENUMERATE_RESET_OFFSET + 4)
            == TF1_B8BC8_WORD1
        && *native_word(duel_base, TF1_DUEL_CANDIDATE_ENUMERATE_COUNT_OFFSET)
            == TF1_B8C28_WORD0
        && *native_word(duel_base, TF1_DUEL_CANDIDATE_ENUMERATE_COUNT_OFFSET + 4)
            == TF1_B8C28_WORD1
        && *native_word(duel_base, TF1_DUEL_CANDIDATE_FEASIBILITY_CALL_OFFSET)
            == native_jal(duel_base, TF1_DUEL_CANDIDATE_ENUMERATE_COUNT_OFFSET)
        && *native_word(duel_base, TF1_DUEL_CANDIDATE_SELECTOR_COUNT_CALL_OFFSET)
            == native_jal(duel_base, TF1_DUEL_CANDIDATE_ENUMERATE_COUNT_OFFSET)
        && *native_word(duel_base, TF1_DUEL_CANDIDATE_EFFECT_LIST_CALL_OFFSET)
            == native_jal(duel_base, TF1_DUEL_GENERIC_LIST_BUILD_OFFSET)
        && *native_word(duel_base, TF1_DUEL_CANDIDATE_SCOPED_RESET_CALL_0_OFFSET)
            == native_jal(duel_base, TF1_DUEL_CANDIDATE_ENUMERATE_RESET_OFFSET)
        && *native_word(duel_base, TF1_DUEL_CANDIDATE_SCOPED_RESET_CALL_1_OFFSET)
            == native_jal(duel_base, TF1_DUEL_CANDIDATE_ENUMERATE_RESET_OFFSET);
}

static Tf1CandidateEnumeratorCallback custom_enumerator(uint32_t card_id)
{
    unsigned index;
    uint16_t wanted = (uint16_t)(card_id & 0xFFFFu);

    for (index = 0; index < (unsigned)TF1_CANDIDATE_COMPILED_CARD_COUNT; ++index) {
        const Tf1Card *card = g_tf1_candidate_cards[index];
        if (card != 0
            && card->card_id == wanted
            && card->enumerate_candidates != 0) {
            return card->enumerate_candidates;
        }
    }
    return 0;
}

int tf1_candidate_has_custom(uint32_t effect_card_id)
{
    return custom_enumerator(effect_card_id) != 0;
}

int tf1_candidate_dispatch_reset_custom(
    int requesting_player,
    uint32_t effect_card_id,
    uint32_t parameter
)
{
    volatile uint32_t *candidate_count;
    Tf1CandidateEnumeratorCallback enumerate;

    if (g_tf1_candidate_bound_duel_base == 0) {
        return 0;
    }

    candidate_count = (volatile uint32_t *)(uintptr_t)(
        g_tf1_candidate_bound_duel_base + TF1_DUEL_CANDIDATE_COUNT_STATE_OFFSET
    );
    *candidate_count = 0;

    enumerate = custom_enumerator(effect_card_id);
    if (enumerate != 0) {
        enumerate(requesting_player, effect_card_id, parameter);
    }
    return (int)*candidate_count;
}

int tf1_candidate_dispatch_delta_custom(
    int requesting_player,
    uint32_t effect_card_id,
    uint32_t parameter
)
{
    volatile uint32_t *candidate_count;
    Tf1CandidateEnumeratorCallback enumerate;
    uint32_t before;
    uint32_t after;

    if (g_tf1_candidate_bound_duel_base == 0) {
        return 0;
    }

    candidate_count = (volatile uint32_t *)(uintptr_t)(
        g_tf1_candidate_bound_duel_base + TF1_DUEL_CANDIDATE_COUNT_STATE_OFFSET
    );
    before = *candidate_count;

    enumerate = custom_enumerator(effect_card_id);
    if (enumerate != 0) {
        enumerate(requesting_player, effect_card_id, parameter);
    }

    after = *candidate_count;
    *candidate_count = before;
    return (int)(after - before);
}

const Tf1EffectContext *tf1_candidate_current_context(uint32_t effect_card_id)
{
    return g_candidate_context != NULL && g_candidate_context->card_id == effect_card_id
        ? g_candidate_context : NULL;
}

int tf1_candidate_dispatch_context_count(const Tf1EffectContext *context,
    int requesting_player, uint32_t parameter)
{
    const Tf1EffectContext *saved = g_candidate_context;
    int result;
    if (context == NULL) return TF1_CANDIDATE_REGISTRY_ERROR_ARGUMENT;
    g_candidate_context = context;
    result = tf1_candidate_dispatch_delta_custom(requesting_player, context->card_id, parameter);
    g_candidate_context = saved;
    return result;
}

static unsigned g_exact_selection;
static unsigned g_order_count;
int tf1_candidate_dispatch_effect_list_custom(
    int requesting_player,
    int mode,
    uint32_t effect_card_id,
    uint32_t parameter
)
{
    typedef int (*Tf1NativeListBuildFunction)(int, int, uint32_t, uint32_t);
    volatile uint32_t *reset_call_0;
    volatile uint32_t *reset_call_1;
    Tf1NativeListBuildFunction native_list_build;
    uint32_t duel_base = g_tf1_candidate_bound_duel_base;
    uint32_t custom_jal;
    int result;

    if (duel_base == 0 || !tf1_candidate_has_custom(effect_card_id)) {
        return TF1_CANDIDATE_REGISTRY_ERROR_ARGUMENT;
    }
    if ((mode != 6 && !((g_exact_selection == 2 && mode == 8)||(g_exact_selection == 41 && mode == 41)||(g_order_count && mode==(int)(6u+g_order_count))))
        || *native_word(duel_base, TF1_DUEL_CANDIDATE_SCOPED_RESET_CALL_0_OFFSET)
            != native_jal(duel_base, TF1_DUEL_CANDIDATE_ENUMERATE_RESET_OFFSET)
        || *native_word(duel_base, TF1_DUEL_CANDIDATE_SCOPED_RESET_CALL_1_OFFSET)
            != native_jal(duel_base, TF1_DUEL_CANDIDATE_ENUMERATE_RESET_OFFSET)) {
        return TF1_CANDIDATE_REGISTRY_ERROR_SCOPED_PATCH;
    }

    reset_call_0 = native_word(duel_base, TF1_DUEL_CANDIDATE_SCOPED_RESET_CALL_0_OFFSET);
    reset_call_1 = native_word(duel_base, TF1_DUEL_CANDIDATE_SCOPED_RESET_CALL_1_OFFSET);
    custom_jal = make_jal((const void *)&tf1_candidate_dispatch_reset_custom);

    *reset_call_0 = custom_jal;
    *reset_call_1 = custom_jal;
    sceKernelDcacheWritebackInvalidateAll();
    sceKernelIcacheInvalidateAll();

#ifdef TF1_HOST_TEST
    {
        extern int tf1_host_test_native_list_build(int, int, uint32_t, uint32_t);
        native_list_build = tf1_host_test_native_list_build;
    }
#else
    native_list_build = (Tf1NativeListBuildFunction)(uintptr_t)(
        duel_base + TF1_DUEL_GENERIC_LIST_BUILD_OFFSET
    );
#endif
    result = native_list_build(requesting_player, mode, effect_card_id, parameter);

    *reset_call_0 = native_jal(duel_base, TF1_DUEL_CANDIDATE_ENUMERATE_RESET_OFFSET);
    *reset_call_1 = native_jal(duel_base, TF1_DUEL_CANDIDATE_ENUMERATE_RESET_OFFSET);
    sceKernelDcacheWritebackInvalidateAll();
    sceKernelIcacheInvalidateAll();
    return result;
}

int tf1_candidate_dispatch_order_list(Tf1EffectContext *ctx,unsigned count)
{
 const Tf1EffectContext *saved;unsigned old;int result;
 if(!ctx||!count||count>32||!g_tf1_candidate_bound_duel_base||!tf1_candidate_has_custom(ctx->card_id))return TF1_CANDIDATE_REGISTRY_ERROR_ARGUMENT;
 saved=g_candidate_context;old=g_order_count;g_candidate_context=ctx;g_order_count=count;
 result=tf1_candidate_dispatch_effect_list_custom(get_effect_controller(ctx),(int)(6u+count),ctx->card_id,0);
 g_candidate_context=saved;g_order_count=old;return result;
}

static int native_exact2(Tf1EffectContext *ctx,Tf1EffectContext *previous)
{
#ifdef TF1_HOST_TEST
 extern int tf1_host_exact2_selector(Tf1EffectContext *,Tf1EffectContext *);
 if(g_exact_selection==41){extern int tf1_host_up_to2_selector(Tf1EffectContext *,Tf1EffectContext *);return tf1_host_up_to2_selector(ctx,previous);}
 return tf1_host_exact2_selector(ctx,previous);
#else
 typedef uint32_t (*Init)(Tf1EffectContext *);
 typedef void (*Prompt)(int,unsigned);
 typedef const unsigned char *(*Rank)(unsigned);
 typedef int (*Location)(void);
 typedef void (*Append)(Tf1EffectContext *,int,int,unsigned);
 volatile unsigned *phase=(volatile unsigned *)(uintptr_t)(g_tf1_candidate_bound_duel_base+0x10CF98u);
 unsigned parameter=((Init)(uintptr_t)(g_tf1_candidate_bound_duel_base+0xA4394u))(ctx);
 int player=get_effect_controller(ctx);unsigned i;
 (void)previous;
 if(*phase==0){
  ctx->cardref_count=ctx->operand_count=0;
  if(!condition_has_off_field_candidates(ctx,g_exact_selection==41?1u:2u))return 1;
  ((Prompt)(uintptr_t)(g_tf1_candidate_bound_duel_base+0x4589Cu))(player,0x5Eu);
  *phase=1;return 0;
 }
 if(*phase==1){
  int status=tf1_candidate_dispatch_effect_list_custom(player,g_exact_selection==41?41:8,ctx->card_id,parameter);
  if(status<0)return 1;
  *phase=2;return 0;
 }
 if(*phase==2){
  Rank rank=(Rank)(uintptr_t)(g_tf1_candidate_bound_duel_base+0x47820u);
  Location location=(Location)(uintptr_t)(g_tf1_candidate_bound_duel_base+0x4736Cu);
  Append append=(Append)(uintptr_t)(g_tf1_candidate_bound_duel_base+0xA300Cu);
  /* Persist both descriptors before any resolution can shift zone indices. */
  unsigned selected=*(const volatile unsigned *)(uintptr_t)(g_tf1_candidate_bound_duel_base+0x111CB4u);
  if(selected>2u||(g_exact_selection!=41&&selected!=2u))return 1;
  for(i=0;i<selected;++i){
   const unsigned char *entry=rank(i+1u);unsigned second,side,identity;
   if(!entry)return 1;
   side=(entry[1]>>5)&1u;second=entry[2]|((unsigned)entry[3]<<8);
   identity=(((second>>6)&255u)<<1)|side;
   append(ctx,(int)side,location(),identity);
  }
  return 1;
 }
 return 1;
#endif
}
/* Single off-field selection appended after a field CardRef. Original
 * A45F8's reset would erase that reference; retain the prefix explicitly. */
static int native_append1(Tf1EffectContext *ctx,Tf1EffectContext *previous)
{
#ifdef TF1_HOST_TEST
 extern int tf1_host_append1_selector(Tf1EffectContext *,Tf1EffectContext *);
 return tf1_host_append1_selector(ctx,previous);
#else
 typedef unsigned (*Init)(Tf1EffectContext *);typedef void (*Prompt)(int,unsigned);
 typedef const unsigned char *(*Chosen)(void);typedef int (*Location)(void);
 typedef void (*Append)(Tf1EffectContext *,int,int,unsigned);
 volatile unsigned *phase=(volatile unsigned *)(uintptr_t)(g_tf1_candidate_bound_duel_base+0x10CF98u);
 unsigned parameter=((Init)(uintptr_t)(g_tf1_candidate_bound_duel_base+0xA4394u))(ctx);
 int p=get_effect_controller(ctx);(void)previous;
 if(ctx->cardref_count!=1||ctx->operand_count!=1)return -1;
 if(*phase==0){if(!condition_has_off_field_candidates(ctx,1))return -1;
  ((Prompt)(uintptr_t)(g_tf1_candidate_bound_duel_base+0x4589Cu))(p,0x5E);*phase=1;return 0;}
 if(*phase==1){int status=tf1_candidate_dispatch_effect_list_custom(p,6,ctx->card_id,parameter);
  if(status<0)return -1;
  *phase=2;return 0;}
 if(*phase==2){const unsigned char *entry=((Chosen)(uintptr_t)(g_tf1_candidate_bound_duel_base+0x47334u))();
  int zone=((Location)(uintptr_t)(g_tf1_candidate_bound_duel_base+0x4736Cu))();unsigned second,owner,serial;
  if(!entry)return -1;
  second=entry[2]|((unsigned)entry[3]<<8);owner=(entry[1]>>5)&1u;serial=owner|(((second>>6)&255u)<<1);
  ((Append)(uintptr_t)(g_tf1_candidate_bound_duel_base+0xA300Cu))(ctx,(entry[1]>>5)&1u,zone,serial);
  return ctx->cardref_count==2&&ctx->operand_count==2?1:-1;}
 return -1;
#endif
}
static int dispatch_selector(
    Tf1EffectContext *current,
    Tf1EffectContext *previous, unsigned exact
)
{
    typedef int (*Tf1NativeSelectorFunction)(Tf1EffectContext *, Tf1EffectContext *);
    volatile uint32_t *count_call;
    volatile uint32_t *list_call;
    Tf1NativeSelectorFunction native_selector;
    uint32_t duel_base = g_tf1_candidate_bound_duel_base;
    uint32_t card_id;
    const Tf1EffectContext *saved_context;
    int result;
    unsigned saved_exact;

    if (duel_base == 0 || current == 0) {
        return TF1_CANDIDATE_REGISTRY_ERROR_ARGUMENT;
    }
    card_id = current->card_id;
    if (!tf1_candidate_has_custom(card_id)) {
        return TF1_CANDIDATE_REGISTRY_ERROR_ARGUMENT;
    }
    if (*native_word(duel_base, TF1_DUEL_CANDIDATE_SELECTOR_COUNT_CALL_OFFSET)
            != native_jal(duel_base, TF1_DUEL_CANDIDATE_ENUMERATE_COUNT_OFFSET)
        || *native_word(duel_base, TF1_DUEL_CANDIDATE_EFFECT_LIST_CALL_OFFSET)
            != native_jal(duel_base, TF1_DUEL_GENERIC_LIST_BUILD_OFFSET)
        || *native_word(duel_base, TF1_DUEL_CANDIDATE_SCOPED_RESET_CALL_0_OFFSET)
            != native_jal(duel_base, TF1_DUEL_CANDIDATE_ENUMERATE_RESET_OFFSET)
        || *native_word(duel_base, TF1_DUEL_CANDIDATE_SCOPED_RESET_CALL_1_OFFSET)
            != native_jal(duel_base, TF1_DUEL_CANDIDATE_ENUMERATE_RESET_OFFSET)) {
        return TF1_CANDIDATE_REGISTRY_ERROR_SCOPED_PATCH;
    }

    count_call = native_word(duel_base, TF1_DUEL_CANDIDATE_SELECTOR_COUNT_CALL_OFFSET);
    list_call = native_word(duel_base, TF1_DUEL_CANDIDATE_EFFECT_LIST_CALL_OFFSET);

    *count_call = make_jal((const void *)&tf1_candidate_dispatch_delta_custom);
    *list_call = make_jal((const void *)&tf1_candidate_dispatch_effect_list_custom);
    sceKernelDcacheWritebackInvalidateAll();
    sceKernelIcacheInvalidateAll();

#ifdef TF1_HOST_TEST
    {
        extern int tf1_host_test_native_selector(Tf1EffectContext *, Tf1EffectContext *);
        native_selector = tf1_host_test_native_selector;
    }
#else
    native_selector = (Tf1NativeSelectorFunction)(uintptr_t)(
        duel_base + TF1_DUEL_MULTI_ZONE_SELECT_OFFSET
    );
#endif
    if (exact) native_selector = exact==100?native_append1:native_exact2;
    saved_exact = g_exact_selection;
    g_exact_selection = exact;
    saved_context = g_candidate_context;
    g_candidate_context = current;
    result = native_selector(current, previous);
    g_candidate_context = saved_context;
    g_exact_selection = saved_exact;

    *count_call = native_jal(duel_base, TF1_DUEL_CANDIDATE_ENUMERATE_COUNT_OFFSET);
    *list_call = native_jal(duel_base, TF1_DUEL_GENERIC_LIST_BUILD_OFFSET);
    sceKernelDcacheWritebackInvalidateAll();
    sceKernelIcacheInvalidateAll();
    return result;
}

int tf1_candidate_dispatch_selector_custom(Tf1EffectContext *c,Tf1EffectContext *p)
{return dispatch_selector(c,p,0);}
int tf1_candidate_dispatch_selector_exact2(Tf1EffectContext *c,Tf1EffectContext *p)
{return dispatch_selector(c,p,2);}

int tf1_candidate_dispatch_selector_up_to2(Tf1EffectContext *c,Tf1EffectContext *p)
{return dispatch_selector(c,p,41);}

int tf1_candidate_dispatch_selector_append1(Tf1EffectContext *c,Tf1EffectContext *p)
{return dispatch_selector(c,p,100);}

int tf1_candidate_registry_bind(uint32_t duel_text_addr)
{

    tf1_candidate_registry_forget();
    if (duel_text_addr == 0 || !backend_is_pristine(duel_text_addr)) {
        return duel_text_addr == 0
            ? TF1_CANDIDATE_REGISTRY_ERROR_ARGUMENT
            : TF1_CANDIDATE_REGISTRY_ERROR_NATIVE_IMAGE;
    }

    g_tf1_candidate_bound_duel_base = duel_text_addr;
    /* Custom dispatch is scoped to this card's selector invocation. Existing
     * vanilla enumerator rows may coexist: they remain untouched and are used
     * by all ordinary native paths outside the custom scope. */

    return TF1_CANDIDATE_REGISTRY_OK;
}

void tf1_candidate_registry_restore(uint32_t duel_text_addr)
{
    if (duel_text_addr != 0
        && duel_text_addr == g_tf1_candidate_bound_duel_base) {
        /* Defensive reset: no site is supposed to remain patched after a
         * custom API call, but unload must restore baseline even after an
         * interrupted scope. */
        *native_word(duel_text_addr, TF1_DUEL_CANDIDATE_FEASIBILITY_CALL_OFFSET) =
            native_jal(duel_text_addr, TF1_DUEL_CANDIDATE_ENUMERATE_COUNT_OFFSET);
        *native_word(duel_text_addr, TF1_DUEL_CANDIDATE_SELECTOR_COUNT_CALL_OFFSET) =
            native_jal(duel_text_addr, TF1_DUEL_CANDIDATE_ENUMERATE_COUNT_OFFSET);
        *native_word(duel_text_addr, TF1_DUEL_CANDIDATE_EFFECT_LIST_CALL_OFFSET) =
            native_jal(duel_text_addr, TF1_DUEL_GENERIC_LIST_BUILD_OFFSET);
        *native_word(duel_text_addr, TF1_DUEL_CANDIDATE_SCOPED_RESET_CALL_0_OFFSET) =
            native_jal(duel_text_addr, TF1_DUEL_CANDIDATE_ENUMERATE_RESET_OFFSET);
        *native_word(duel_text_addr, TF1_DUEL_CANDIDATE_SCOPED_RESET_CALL_1_OFFSET) =
            native_jal(duel_text_addr, TF1_DUEL_CANDIDATE_ENUMERATE_RESET_OFFSET);
        sceKernelDcacheWritebackInvalidateAll();
        sceKernelIcacheInvalidateAll();
    }
    tf1_candidate_registry_forget();
}

void tf1_candidate_registry_forget(void)
{
    g_order_count=0;
    g_tf1_candidate_bound_duel_base = 0;
    g_candidate_context = NULL;
}

unsigned tf1_candidate_registry_count(void)
{
    unsigned index;
    unsigned count = 0;

    for (index = 0; index < (unsigned)TF1_CANDIDATE_COMPILED_CARD_COUNT; ++index) {
        const Tf1Card *card = g_tf1_candidate_cards[index];
        if (card != 0 && card->enumerate_candidates != 0) {
            ++count;
        }
    }
    return count;
}
