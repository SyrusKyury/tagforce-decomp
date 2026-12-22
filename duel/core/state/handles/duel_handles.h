/* Typed handles for effects, statuses and schedules.
 *
 * An effect DEFINITION is what a card script declares (stable, from the catalog). An effect INSTANCE is one live copy of
 * it in a duel. A STATUS is one lasting modification, a SCHEDULE is one deferred action. Each has its own struct type, so
 * passing a status where an effect instance is expected does not compile. Zero is never valid.
 *
 * Instance, status and schedule numbers come from one allocator per duel, count up and are never reused or wrapped:
 * running out is reported. The legacy effect table recycles entries by scanning for a free kind (W01-G), which lets a
 * stale entry be read as a new one.
 *
 * Threading: an allocator is owned by one duel and is not thread safe. No function allocates memory.
 */
#ifndef DUEL_HANDLES_H
#define DUEL_HANDLES_H

#include <stdbool.h>
#include <stdint.h>

typedef struct EffectDefinitionId { uint32_t value; } EffectDefinitionId;
typedef struct EffectInstanceId { uint32_t value; } EffectInstanceId;
typedef struct StatusHandleId { uint32_t value; } StatusHandleId;
typedef struct ScheduleId { uint32_t value; } ScheduleId;

typedef enum HandlesStatus {
    HANDLES_OK = 0,
    HANDLES_INVALID_ARGUMENT,  /* null output pointer; nothing was changed */
    HANDLES_EXHAUSTED          /* the counter is at its maximum; nothing was changed */
} HandlesStatus;

typedef struct HandleAllocator {
    uint32_t effect_instances;   /* how many were handed out; the next id is this + 1 */
    uint32_t statuses;
    uint32_t schedules;
} HandleAllocator;

void handles_init(HandleAllocator *allocator);

bool handles_effect_definition_valid(EffectDefinitionId id);
bool handles_effect_instance_valid(EffectInstanceId id);
bool handles_status_valid(StatusHandleId id);
bool handles_schedule_valid(ScheduleId id);

/* Hand out the next id of each kind. On any non-OK status the allocator and `out` are unchanged. */
HandlesStatus handles_next_effect_instance(HandleAllocator *allocator, EffectInstanceId *out);
HandlesStatus handles_next_status(HandleAllocator *allocator, StatusHandleId *out);
HandlesStatus handles_next_schedule(HandleAllocator *allocator, ScheduleId *out);

/* True when `id` has been handed out by this allocator (1..count). Lets a holder tell a real handle from a forged one. */
bool handles_effect_instance_issued(const HandleAllocator *allocator, EffectInstanceId id);
bool handles_status_issued(const HandleAllocator *allocator, StatusHandleId id);
bool handles_schedule_issued(const HandleAllocator *allocator, ScheduleId id);

#endif
