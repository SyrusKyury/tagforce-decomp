#include "duel_ids.h"

#include <stddef.h>
#include <string.h>

/* Maps an instance id to its table slot, or reports why it has none. A valid id is 1..count. */
static IdsStatus slot_of(const IdsRegistry *registry, InstanceId instance, uint32_t *slot)
{
    if (registry == NULL || instance.value == 0u) {
        return IDS_INVALID_ARGUMENT;
    }
    if (instance.value > registry->count) {
        return IDS_UNKNOWN_INSTANCE;
    }
    *slot = instance.value - 1u;
    return IDS_OK;
}

void ids_registry_init(IdsRegistry *registry)
{
    if (registry != NULL) {
        memset(registry, 0, sizeof *registry);
    }
}

bool ids_definition_valid(DefinitionId definition)
{
    return definition.value != 0u;
}

bool ids_ref_equal(CardRef a, CardRef b)
{
    return a.instance.value == b.instance.value && a.incarnation.value == b.incarnation.value;
}

IdsStatus ids_instance_create(IdsRegistry *registry, DefinitionId definition, CardRef *out)
{
    if (registry == NULL || out == NULL || !ids_definition_valid(definition)) {
        return IDS_INVALID_ARGUMENT;
    }
    if (registry->count >= IDS_MAX_INSTANCES) {
        return IDS_EXHAUSTED;
    }
    uint32_t slot = registry->count;
    registry->definition[slot] = definition;
    registry->incarnation[slot].value = 1u;
    registry->count += 1u;
    out->instance.value = registry->count;
    out->incarnation.value = 1u;
    return IDS_OK;
}

IdsStatus ids_instance_new_incarnation(IdsRegistry *registry, InstanceId instance, CardRef *out)
{
    uint32_t slot = 0u;
    if (out == NULL) {
        return IDS_INVALID_ARGUMENT;
    }
    IdsStatus found = slot_of(registry, instance, &slot);
    if (found != IDS_OK) {
        return found;
    }
    if (registry->incarnation[slot].value == UINT32_MAX) {
        return IDS_EXHAUSTED;
    }
    registry->incarnation[slot].value += 1u;
    out->instance = instance;
    out->incarnation = registry->incarnation[slot];
    return IDS_OK;
}

IdsStatus ids_ref_check(const IdsRegistry *registry, CardRef ref)
{
    uint32_t slot = 0u;
    if (ref.incarnation.value == 0u) {
        return IDS_INVALID_ARGUMENT;
    }
    IdsStatus found = slot_of(registry, ref.instance, &slot);
    if (found != IDS_OK) {
        return found;
    }
    return registry->incarnation[slot].value == ref.incarnation.value ? IDS_OK : IDS_STALE;
}

IdsStatus ids_definition_of(const IdsRegistry *registry, InstanceId instance, DefinitionId *out)
{
    uint32_t slot = 0u;
    if (out == NULL) {
        return IDS_INVALID_ARGUMENT;
    }
    IdsStatus found = slot_of(registry, instance, &slot);
    if (found != IDS_OK) {
        return found;
    }
    *out = registry->definition[slot];
    return IDS_OK;
}
