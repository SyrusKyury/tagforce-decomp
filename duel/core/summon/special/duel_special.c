#include "duel_special.h"

#include <stddef.h>
#include <string.h>

SpecialVerdict special_check(const Procedure *proc, const SpecialInput *in, SpecialDecision *out)
{
    if (out != NULL) {
        memset(out, 0, sizeof *out);
    }
    if (proc == NULL || in == NULL || out == NULL || in->turn_player > 1u || in->player > 1u || in->free_slots > ORD_SLOTS ||
        in->materials_chosen > PROC_MAX_SLOTS * PROC_MAX_COUNT || in->materials_on_field > in->materials_chosen) {
        if (out != NULL) {
            out->verdict = SPECIAL_INVALID_ARGUMENT;
        }
        return SPECIAL_INVALID_ARGUMENT;
    }
    SpecialVerdict v = SPECIAL_ALLOWED;
    int contact = proc->method == (uint8_t)PROC_CONTACT;
    out->materials_required = proc_material_total(proc);
    if (proc->method != (uint8_t)PROC_SPECIAL && !contact) {
        v = SPECIAL_WRONG_METHOD;
    } else if (in->player != in->turn_player) {
        v = SPECIAL_NOT_YOUR_TURN;
    } else if (in->phase != ORD_PHASE_MAIN1 && in->phase != ORD_PHASE_MAIN2) {
        v = SPECIAL_NOT_MAIN_PHASE;
    } else if (in->materials_chosen != out->materials_required) {
        v = SPECIAL_WRONG_MATERIAL_COUNT;
    } else if (contact && in->materials_on_field != in->materials_chosen) {
        v = SPECIAL_MATERIALS_NOT_ON_FIELD;
    } else {
        uint32_t leaving = contact ? in->materials_chosen : 0u;
        if (in->free_slots + leaving < 1u) {
            v = SPECIAL_NO_ZONE_SPACE;
        }
    }
    out->verdict = v;
    out->window = v != SPECIAL_ALLOWED ? 0u : (contact ? WINDOW_CONTACT : WINDOW_SPECIAL);
    return v;
}
