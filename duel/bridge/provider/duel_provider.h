/* Provider resolution: for each behavior (binding key) exactly one provider is active, and only the active one may commit.
 *
 * A binding key is (edition, definition id, capability key): one complete, independently dispatchable behavior. Its provider is
 * PROV_ORIGINAL (the C behavior of the game) or PROV_SCRIPT (a custom one). A Manifest lists the active binding per key with a
 * revision. prov_resolve applies the claims of edits to a base manifest:
 *   ADD      a key not in the base: appended as a script binding, revision 1;
 *   REPLACE  a key in the base, with the revision the editor saw: becomes a script binding, revision + 1.
 * Everything else is rejected, and every claimant is reported: two claims for one key (all of them, never "the first one"),
 * an ADD on an occupied key, a REPLACE with no target, a REPLACE with the wrong revision. The result does not depend on the order
 * of the claims: the manifest is sorted by key and the rejections by claimant id. Failure never selects another provider: a rejected
 * claim leaves the base binding exactly as it was.
 *
 * A ProviderSession freezes a manifest for one duel. prov_commit lets a provider commit one occurrence of a behavior: only the
 * active provider is accepted (an isolated candidate may run but its commit is refused), and the same occurrence is accepted once
 * (a retry after a restore does not pay or act twice). Rebind requests made during a duel are only stored; the frozen manifest does
 * not change, and prov_next resolves them against it for the next duel.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_PROVIDER_H
#define DUEL_PROVIDER_H

#include <stdint.h>

#define PROV_MAX 32u
#define PROV_OCCURRENCE_MAX 64u

typedef enum ProviderKind {
    PROV_ORIGINAL = 1,
    PROV_SCRIPT = 2
} ProviderKind;

typedef struct BindingKey {
    uint32_t edition;
    uint32_t definition;
    uint32_t capability;
} BindingKey;

typedef struct Binding {
    BindingKey key;
    uint32_t provider;      /* a ProviderKind */
    uint32_t revision;      /* starts at 1; a replacement adds one */
} Binding;

typedef struct Manifest {
    uint32_t count;
    Binding item[PROV_MAX];     /* sorted by key */
} Manifest;

typedef enum ClaimOp {
    CLAIM_ADD = 1,
    CLAIM_REPLACE = 2
} ClaimOp;

typedef struct Claim {
    uint32_t claimant;          /* who asks; unique and nonzero, used only for reporting */
    uint32_t op;                /* a ClaimOp */
    BindingKey key;
    uint32_t expected_revision; /* REPLACE: the revision the editor saw */
} Claim;

typedef enum RejectReason {
    REJECT_DUPLICATE_CLAIM = 1,
    REJECT_OCCUPIED = 2,
    REJECT_MISSING_TARGET = 3,
    REJECT_WRONG_REVISION = 4,
    REJECT_BAD_CLAIM = 5            /* unknown op, zero claimant or duplicate claimant id */
} RejectReason;

typedef struct Rejection {
    uint32_t claimant;
    uint32_t reason;
} Rejection;

typedef struct Resolution {
    Manifest manifest;
    uint32_t reject_count;
    Rejection reject[PROV_MAX];
} Resolution;

typedef enum ProvStatus {
    PROV_OK = 0,
    PROV_INVALID_ARGUMENT,
    PROV_FULL,
    PROV_NOT_FOUND,         /* no binding for the key */
    PROV_NOT_ACTIVE,        /* the provider is not the active one for the key */
    PROV_DUPLICATE          /* this occurrence already committed */
} ProvStatus;

typedef struct ProviderSession {
    Manifest frozen;
    uint32_t committed_count;
    struct { uint32_t binding; uint32_t occurrence; } committed[PROV_OCCURRENCE_MAX];
    uint32_t pending_count;
    Claim pending[PROV_MAX];
} ProviderSession;

int prov_key_compare(BindingKey a, BindingKey b);

void prov_manifest_init(Manifest *m);
/* Adds an original binding (keeps the manifest sorted). Duplicate keys are refused. */
ProvStatus prov_manifest_add_original(Manifest *m, BindingKey key);

ProvStatus prov_resolve(const Manifest *base, const Claim *claims, uint32_t count, Resolution *out);

ProvStatus prov_session_open(ProviderSession *s, const Manifest *manifest);
ProvStatus prov_commit(ProviderSession *s, BindingKey key, uint32_t provider, uint32_t occurrence);
ProvStatus prov_request_rebind(ProviderSession *s, const Claim *claim);
/* The resolution of the pending requests against the frozen manifest, for the next duel. The session itself is unchanged. */
ProvStatus prov_next(const ProviderSession *s, Resolution *out);

#endif
