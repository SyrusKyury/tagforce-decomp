/* A summon procedure described as data, validated when it is defined.
 *
 * A Procedure has a key, a method (ordinary, special, contact, fusion), an origin (a direct procedure the player attempts, or an
 * invocation produced by a resolving effect, with the responsible effect key) and 1..PROC_MAX_SLOTS material slots. A slot says
 * how many materials it takes (default 1), whether it is flexible (any card) or constrained (one definition id), and what
 * happens to the material (consume mode). Method alone never proves a Fusion Summon: the method field only declares what the
 * procedure is meant to be; the history of what actually happened is a later part (W08-I).
 * A procedure may reuse the slots of an already defined recipe (`recipe_of`): the reference must name a procedure that exists
 * (so unknown references and cycles cannot be defined: a reference points only backwards). The materials of a reused recipe
 * are the same slots, not additional ones.
 * Validation refuses: key 0, duplicate key, unknown method/origin/consume, an effect-origin without a responsible effect, a
 * direct origin with one, 0 slots or more than the maximum, a slot with count 0 or above PROC_MAX_COUNT, a constrained slot
 * without a definition, a flexible slot with one, and an unknown recipe.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_PROCEDURE_H
#define DUEL_PROCEDURE_H

#include <stdint.h>

#define PROC_MAX_SLOTS 5u
#define PROC_MAX_COUNT 5u
#define PROC_MAX_PROCEDURES 64u

typedef enum ProcMethod { PROC_ORDINARY = 1, PROC_SPECIAL, PROC_CONTACT, PROC_FUSION } ProcMethod;
typedef enum ProcOrigin { PROC_DIRECT = 1, PROC_BY_EFFECT } ProcOrigin;
typedef enum ProcConsume { PROC_TO_GRAVEYARD = 1, PROC_BANISH, PROC_RETURN_TO_DECK, PROC_KEEP } ProcConsume;

typedef struct MaterialSlot {
    uint8_t count;              /* how many cards this slot takes, 1..PROC_MAX_COUNT */
    uint8_t flexible;           /* 1: any card; 0: exactly `definition` */
    uint32_t definition;        /* constrained slots only */
    uint8_t consume;            /* a ProcConsume */
} MaterialSlot;

typedef struct Procedure {
    uint32_t key;
    uint8_t method;
    uint8_t origin;
    uint32_t responsible_effect;    /* effect key when origin is BY_EFFECT, else 0 */
    uint32_t recipe_of;             /* key of the procedure whose slots are reused, or 0 */
    uint32_t slot_count;
    MaterialSlot slot[PROC_MAX_SLOTS];
} Procedure;

typedef struct ProcedureTable {
    uint32_t count;
    Procedure entry[PROC_MAX_PROCEDURES];
} ProcedureTable;

typedef enum ProcStatus {
    PROC_OK = 0,
    PROC_INVALID_ARGUMENT,
    PROC_DUPLICATE_KEY,
    PROC_INVALID_DEFINITION,
    PROC_UNKNOWN_RECIPE,
    PROC_TABLE_FULL
} ProcStatus;

void proc_table_init(ProcedureTable *table);

/* Validates and stores a copy. Nothing changes on a non-OK status. When recipe_of is set the slots are copied from that
 * recipe and `def->slot*` is ignored. */
ProcStatus proc_define(ProcedureTable *table, const Procedure *def);

/* The stored procedure with its effective slots, or NULL. */
const Procedure *proc_find(const ProcedureTable *table, uint32_t key);

/* Total number of cards the procedure consumes (sum of slot counts). */
uint32_t proc_material_total(const Procedure *p);

#endif
