#include "duel_handles.h"

#include <stddef.h>
#include <string.h>

void handles_init(HandleAllocator *allocator)
{
    if (allocator != NULL) {
        memset(allocator, 0, sizeof *allocator);
    }
}

bool handles_effect_definition_valid(EffectDefinitionId id)
{
    return id.value != 0u;
}

bool handles_effect_instance_valid(EffectInstanceId id)
{
    return id.value != 0u;
}

bool handles_status_valid(StatusHandleId id)
{
    return id.value != 0u;
}

bool handles_schedule_valid(ScheduleId id)
{
    return id.value != 0u;
}

/* Advances one counter and returns the new value, or 0 when it cannot advance. */
static uint32_t advance(uint32_t *counter)
{
    if (*counter == UINT32_MAX) {
        return 0u;
    }
    *counter += 1u;
    return *counter;
}

HandlesStatus handles_next_effect_instance(HandleAllocator *allocator, EffectInstanceId *out)
{
    if (allocator == NULL || out == NULL) {
        return HANDLES_INVALID_ARGUMENT;
    }
    uint32_t v = advance(&allocator->effect_instances);
    if (v == 0u) {
        return HANDLES_EXHAUSTED;
    }
    out->value = v;
    return HANDLES_OK;
}

HandlesStatus handles_next_status(HandleAllocator *allocator, StatusHandleId *out)
{
    if (allocator == NULL || out == NULL) {
        return HANDLES_INVALID_ARGUMENT;
    }
    uint32_t v = advance(&allocator->statuses);
    if (v == 0u) {
        return HANDLES_EXHAUSTED;
    }
    out->value = v;
    return HANDLES_OK;
}

HandlesStatus handles_next_schedule(HandleAllocator *allocator, ScheduleId *out)
{
    if (allocator == NULL || out == NULL) {
        return HANDLES_INVALID_ARGUMENT;
    }
    uint32_t v = advance(&allocator->schedules);
    if (v == 0u) {
        return HANDLES_EXHAUSTED;
    }
    out->value = v;
    return HANDLES_OK;
}

static bool issued(uint32_t id, uint32_t count)
{
    return id >= 1u && id <= count;
}

bool handles_effect_instance_issued(const HandleAllocator *allocator, EffectInstanceId id)
{
    return allocator != NULL && issued(id.value, allocator->effect_instances);
}

bool handles_status_issued(const HandleAllocator *allocator, StatusHandleId id)
{
    return allocator != NULL && issued(id.value, allocator->statuses);
}

bool handles_schedule_issued(const HandleAllocator *allocator, ScheduleId id)
{
    return allocator != NULL && issued(id.value, allocator->schedules);
}
