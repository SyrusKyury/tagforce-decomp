#ifndef TF1_CANDIDATE_REGISTRY_H
#define TF1_CANDIDATE_REGISTRY_H

#include <stdint.h>
#include "tf1_effect.h"

enum {
    TF1_CANDIDATE_REGISTRY_OK = 0,
    TF1_CANDIDATE_REGISTRY_ERROR_ARGUMENT = -1,
    TF1_CANDIDATE_REGISTRY_ERROR_NATIVE_IMAGE = -2,
    TF1_CANDIDATE_REGISTRY_ERROR_PATCH_VERIFY = -3,
    TF1_CANDIDATE_REGISTRY_ERROR_SCOPED_PATCH = -4
};

/*
 * Bind/validate the pristine EU candidate backend. No native call site is
 * persistently patched. The validated JAL sites are R_MIPS_26, so runtime
 * checks/restores are encoded from duel_text_addr + native target offset.
 * Custom hooks exist only while a custom C callback is synchronously executing
 * feasibility/selection code.
 */
int tf1_candidate_registry_bind(uint32_t duel_text_addr);

/* Defensive restore of every call site that may ever be scoped. */
void tf1_candidate_registry_restore(uint32_t duel_text_addr);

/* Forget plugin-side state only; safe after modduel_eng has unloaded. */
void tf1_candidate_registry_forget(void);

/* Number of card-owned enumerators compiled into the overlay. */
unsigned tf1_candidate_registry_count(void);

/* Context is available only inside synchronous scoped custom enumeration.
 * Never retain this pointer in card code or use it outside the scope. */
const Tf1EffectContext *tf1_candidate_current_context(uint32_t effect_card_id);
int tf1_candidate_dispatch_context_count(const Tf1EffectContext *context,
    int requesting_player, uint32_t parameter);

/* Internal API support. */
int tf1_candidate_has_custom(uint32_t effect_card_id);
int tf1_candidate_dispatch_reset_custom(
    int requesting_player,
    uint32_t effect_card_id,
    uint32_t parameter
);
int tf1_candidate_dispatch_delta_custom(
    int requesting_player,
    uint32_t effect_card_id,
    uint32_t parameter
);

/* Scope A45F8 itself for a custom card. A466C/A46CC are restored before return. */
int tf1_candidate_dispatch_selector_custom(
    Tf1EffectContext *current,
    Tf1EffectContext *previous
);

/* Called only from the scoped A46CC redirection. 47158/5A34 are restored before return. */
int tf1_candidate_dispatch_effect_list_custom(
    int requesting_player,
    int mode,
    uint32_t effect_card_id,
    uint32_t parameter
);

int tf1_candidate_dispatch_selector_exact2(Tf1EffectContext *,Tf1EffectContext *);
int tf1_candidate_dispatch_selector_up_to2(Tf1EffectContext *,Tf1EffectContext *);
/* Scope only list-builder reset sites during a native top-Deck order request.
 * count1..32, matching prefix enumerator required; all sites/context restored. */
int tf1_candidate_dispatch_order_list(Tf1EffectContext *,unsigned count);
int tf1_candidate_dispatch_selector_append1(Tf1EffectContext *,Tf1EffectContext *);
#endif
