#include "duel_procedure.h"

#include <stddef.h>
#include <string.h>

void proc_table_init(ProcedureTable *table)
{
    if (table != NULL) {
        memset(table, 0, sizeof *table);
    }
}

const Procedure *proc_find(const ProcedureTable *table, uint32_t key)
{
    if (table == NULL || key == 0u) {
        return NULL;
    }
    for (uint32_t i = 0u; i < table->count; i++) {
        if (table->entry[i].key == key) {
            return &table->entry[i];
        }
    }
    return NULL;
}

static int slot_valid(const MaterialSlot *s)
{
    if (s->count == 0u || s->count > PROC_MAX_COUNT) {
        return 0;
    }
    if (s->consume < (uint8_t)PROC_TO_GRAVEYARD || s->consume > (uint8_t)PROC_KEEP) {
        return 0;
    }
    if (s->flexible > 1u) {
        return 0;
    }
    return s->flexible ? s->definition == 0u : s->definition != 0u;
}

ProcStatus proc_define(ProcedureTable *table, const Procedure *def)
{
    if (table == NULL || def == NULL || def->key == 0u) {
        return PROC_INVALID_ARGUMENT;
    }
    if (proc_find(table, def->key) != NULL) {
        return PROC_DUPLICATE_KEY;
    }
    if (def->method < (uint8_t)PROC_ORDINARY || def->method > (uint8_t)PROC_FUSION ||
        def->origin < (uint8_t)PROC_DIRECT || def->origin > (uint8_t)PROC_BY_EFFECT) {
        return PROC_INVALID_DEFINITION;
    }
    if ((def->origin == (uint8_t)PROC_BY_EFFECT) != (def->responsible_effect != 0u)) {
        return PROC_INVALID_DEFINITION;
    }
    Procedure stored = *def;
    if (def->recipe_of != 0u) {
        const Procedure *r = proc_find(table, def->recipe_of);
        if (r == NULL) {
            return PROC_UNKNOWN_RECIPE;
        }
        stored.slot_count = r->slot_count;
        memcpy(stored.slot, r->slot, sizeof stored.slot);
    } else {
        if (def->slot_count == 0u || def->slot_count > PROC_MAX_SLOTS) {
            return PROC_INVALID_DEFINITION;
        }
        for (uint32_t i = 0u; i < def->slot_count; i++) {
            if (!slot_valid(&def->slot[i])) {
                return PROC_INVALID_DEFINITION;
            }
        }
        for (uint32_t i = def->slot_count; i < PROC_MAX_SLOTS; i++) {
            memset(&stored.slot[i], 0, sizeof stored.slot[i]);
        }
    }
    if (table->count >= PROC_MAX_PROCEDURES) {
        return PROC_TABLE_FULL;
    }
    table->entry[table->count++] = stored;
    return PROC_OK;
}

uint32_t proc_material_total(const Procedure *p)
{
    uint32_t n = 0u;
    if (p == NULL) {
        return 0u;
    }
    for (uint32_t i = 0u; i < p->slot_count && i < PROC_MAX_SLOTS; i++) {
        n += p->slot[i].count;
    }
    return n;
}
