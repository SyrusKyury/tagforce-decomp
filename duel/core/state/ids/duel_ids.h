/* Typed identities of a duel: definition, instance and incarnation.
 *
 * A definition is what a card is (its stable identity in the catalog). An instance is one physical copy in one duel.
 * An incarnation is one stay of that instance in a place: a card that leaves play and returns is the same instance with a
 * NEW incarnation, so a reference taken before it left is detected as stale instead of silently pointing at the card in
 * its slot.
 *
 * Instance ids are handed out in increasing order and are never reused or wrapped inside one duel. The legacy engine
 * wraps its 8-bit counter into live ids (W01-C); this module reports exhaustion instead.
 *
 * Threading: a registry is owned by one duel and is not thread safe. No function allocates memory.
 */
#ifndef DUEL_IDS_H
#define DUEL_IDS_H

#include <stdbool.h>
#include <stdint.h>

/* Upper bound of instances in one duel. The legacy list holds 512; the new engine allows tokens and copies on top. */
#define IDS_MAX_INSTANCES 1024u

/* Distinct struct types so that an instance id can never be passed where a definition id is expected. Zero is never valid. */
typedef struct DefinitionId { uint32_t value; } DefinitionId;
typedef struct InstanceId { uint32_t value; } InstanceId;
typedef struct IncarnationId { uint32_t value; } IncarnationId;

/* A reference that goes stale: it names an instance and the incarnation it was taken at. */
typedef struct CardRef {
    InstanceId instance;
    IncarnationId incarnation;
} CardRef;

typedef enum IdsStatus {
    IDS_OK = 0,
    IDS_INVALID_ARGUMENT,   /* null pointer or a zero id; nothing was changed */
    IDS_EXHAUSTED,          /* no instance or incarnation number is left; nothing was changed */
    IDS_UNKNOWN_INSTANCE,   /* the instance was never created in this registry */
    IDS_STALE               /* the instance exists but the reference names an older incarnation */
} IdsStatus;

typedef struct IdsRegistry {
    uint32_t count;                                 /* instances created so far; ids are 1..count */
    DefinitionId definition[IDS_MAX_INSTANCES];     /* indexed by instance id - 1 */
    IncarnationId incarnation[IDS_MAX_INSTANCES];   /* current incarnation, indexed the same way */
} IdsRegistry;

/* Empties the registry. After this the first instance created is 1. */
void ids_registry_init(IdsRegistry *registry);

/* True for a nonzero definition id. */
bool ids_definition_valid(DefinitionId definition);

/* Two references are equal when both the instance and the incarnation are equal. */
bool ids_ref_equal(CardRef a, CardRef b);

/* Creates a new instance of `definition` and writes its first reference (incarnation 1) to `out`.
 * Failure effects: on any non-OK status the registry and `out` are unchanged. */
IdsStatus ids_instance_create(IdsRegistry *registry, DefinitionId definition, CardRef *out);

/* The instance returns to a place as a new incarnation. Writes the new reference to `out`; every older reference to the
 * same instance becomes stale. Failure effects: on any non-OK status the registry and `out` are unchanged. */
IdsStatus ids_instance_new_incarnation(IdsRegistry *registry, InstanceId instance, CardRef *out);

/* Checks a held reference: IDS_OK when it names the current incarnation, IDS_STALE when it is older,
 * IDS_UNKNOWN_INSTANCE when the instance does not exist, IDS_INVALID_ARGUMENT for a null registry or zero ids. */
IdsStatus ids_ref_check(const IdsRegistry *registry, CardRef ref);

/* Writes the definition of an instance to `out`. Same failure statuses as ids_ref_check, without the stale case. */
IdsStatus ids_definition_of(const IdsRegistry *registry, InstanceId instance, DefinitionId *out);

#endif
