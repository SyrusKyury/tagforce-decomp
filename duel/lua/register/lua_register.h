/* Registration of card effects from Lua files (LUA-API-SPECIFICATION.md).
 *
 * The first slice of W06: it only describes triggers and ignitions. The engine loads cards with ../effects, which covers the whole
 * interface and runs the functions; do not extend this module.
 *
 * An effect file `effect-KEY.lua` returns ONE descriptor built by a constructor of the global `Effect` (for example
 * `Effect.trigger{...}`). The file has no duel handle and no way to register anything by side effect: there is no
 * `Effect.register`, and the only product of the run is the returned table. The host then reads it into a RegDescriptor
 * and puts it in a RegTable under the file-name stem; a stem can appear once per card.
 *
 * Everything is validated BEFORE activation: unknown keys, unknown events and scopes, required fields, scopes on events
 * without a subject, and families the engine does not implement yet. A failure names the first problem (keys are checked in
 * sorted order so the message does not depend on table order) and leaves the table unchanged.
 *
 * Families implemented here: trigger and ignition. The others (continuous, quick, activate, replacement, restriction, rule)
 * are refused with "unsupported family", as the content specification requires for unsupported declarations.
 */
#ifndef LUA_REGISTER_H
#define LUA_REGISTER_H

#include <stddef.h>
#include <stdint.h>

#include "duel_lua.h"

#define REG_MAX_EFFECTS 16u
#define REG_STEM_MAX 48u

typedef enum RegFamily { REG_FAMILY_TRIGGER = 1, REG_FAMILY_IGNITION = 2 } RegFamily;
typedef enum RegEvent {
    REG_EVENT_NONE = 0,
    REG_EVENT_NORMAL_SUMMON,
    REG_EVENT_FLIP_SUMMON,
    REG_EVENT_SPECIAL_SUMMON,
    REG_EVENT_DESTROYED,
    REG_EVENT_SENT_TO_GRAVEYARD,
    REG_EVENT_ATTACK_DECLARED,
    REG_EVENT_PHASE_START,      /* subjectless */
    REG_EVENT_PHASE_END         /* subjectless */
} RegEvent;
typedef enum RegScope { REG_SCOPE_SELF = 0, REG_SCOPE_OTHER, REG_SCOPE_ANY } RegScope;
typedef enum RegZone { REG_ZONE_FIELD = 0, REG_ZONE_HAND, REG_ZONE_GRAVEYARD } RegZone;

typedef struct RegDescriptor {
    char stem[REG_STEM_MAX];
    RegFamily family;
    RegEvent event;         /* REG_EVENT_NONE for ignition */
    RegScope scope;
    RegZone zone;
    uint8_t has_condition;
    uint8_t has_resolve;
} RegDescriptor;

typedef struct RegTable {
    uint32_t count;
    RegDescriptor entry[REG_MAX_EFFECTS];
} RegTable;

typedef enum RegStatus {
    REG_OK = 0,
    REG_INVALID_ARGUMENT,   /* null pointer or a bad stem */
    REG_DUPLICATE_STEM,     /* an effect with this stem is already registered */
    REG_TABLE_FULL,
    REG_SCRIPT_REJECTED,    /* the script failed or returned an invalid descriptor; `error` has the first problem */
    REG_INSTALL_FAILED
} RegStatus;

void reg_table_init(RegTable *table);

/* Adds the `Effect` and `Event` globals to a fresh sandbox. Once per sandbox. */
RegStatus reg_install(LuaSandbox *sandbox);

/* True for a stem made of lowercase letters, digits and hyphens that starts with a letter, at most REG_STEM_MAX - 1 long. */
int reg_stem_valid(const char *stem);

/* Runs one effect file and registers its descriptor under `stem`. On any failure the table is unchanged and `error`
 * (if not NULL) holds the problem text, always terminated. */
RegStatus reg_load(LuaSandbox *sandbox, RegTable *table, const char *stem, const char *text, size_t length,
                   uint32_t instruction_budget, char *error, size_t error_size);

/* Finds a registered descriptor by stem; NULL when absent. */
const RegDescriptor *reg_find(const RegTable *table, const char *stem);

#endif
