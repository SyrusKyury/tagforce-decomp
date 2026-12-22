/* The special and contact summon routes.
 *
 * A direct special procedure (PROC_SPECIAL) and a contact procedure (PROC_CONTACT) are attempted by the player on their own turn
 * in a Main Phase (engineering default, unknown U-W08C-1: not yet compared with TF1 captures). Unlike the ordinary summon they have
 * no once-per-turn cap in this model; a card-specific limit belongs to the usage-limit part. The two routes differ:
 *   special  the materials may come from the locations the procedure allows (checked by the material model and the solver); this
 *            route only checks how many materials were chosen and that there is room;
 *   contact  all materials are on the summoning player's field and leave it as part of the summon, so the zone space is the free
 *            slots plus the materials that leave the monster zone.
 * The reported window is WINDOW_SPECIAL or WINDOW_CONTACT, never WINDOW_ORDINARY, so responses and history tell routes apart (T10).
 * The check does not move anything and does not consume a once-per-turn flag.
 *
 * Threading: reentrant, no globals. No allocation.
 */
#ifndef DUEL_SPECIAL_H
#define DUEL_SPECIAL_H

#include <stdint.h>

#include "../model/duel_procedure.h"
#include "../ordinary/duel_ordinary.h"

typedef struct SpecialInput {
    uint8_t turn_player;
    OrdPhase phase;
    uint8_t player;                 /* who attempts the summon */
    uint32_t materials_chosen;      /* cards chosen for the materials */
    uint32_t materials_on_field;    /* of those, how many are on `player`'s monster zone */
    uint32_t free_slots;            /* free monster slots before the summon */
} SpecialInput;

typedef enum SpecialVerdict {
    SPECIAL_ALLOWED = 0,
    SPECIAL_INVALID_ARGUMENT,
    SPECIAL_WRONG_METHOD,           /* the procedure is not a special or contact one */
    SPECIAL_NOT_YOUR_TURN,
    SPECIAL_NOT_MAIN_PHASE,
    SPECIAL_WRONG_MATERIAL_COUNT,
    SPECIAL_MATERIALS_NOT_ON_FIELD, /* contact only */
    SPECIAL_NO_ZONE_SPACE
} SpecialVerdict;

typedef struct SpecialDecision {
    SpecialVerdict verdict;
    uint32_t window;                /* WINDOW_SPECIAL or WINDOW_CONTACT when allowed, 0 otherwise */
    uint32_t materials_required;
} SpecialDecision;

/* `out` is always filled. */
SpecialVerdict special_check(const Procedure *proc, const SpecialInput *in, SpecialDecision *out);

#endif
