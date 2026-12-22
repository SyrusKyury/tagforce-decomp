#include "duel_ordinary.h"

#include <stddef.h>
#include <string.h>

uint32_t ordinary_tributes_required(uint32_t level)
{
    if (level <= 4u) {
        return 0u;
    }
    return level <= 6u ? 1u : 2u;
}

OrdinaryVerdict ordinary_check(const OrdinaryState *state, uint8_t player, uint32_t level, uint32_t tributes_offered,
                               uint32_t free_slots, OrdinaryDecision *out)
{
    OrdinaryVerdict v = ORD_ALLOWED;
    if (out != NULL) {
        memset(out, 0, sizeof *out);
    }
    if (state == NULL || out == NULL || player > 1u || state->turn_player > 1u || level == 0u || level > ORD_LEVEL_MAX ||
        free_slots > ORD_SLOTS || tributes_offered > ORD_SLOTS) {
        if (out != NULL) {
            out->verdict = ORD_INVALID_ARGUMENT;
        }
        return ORD_INVALID_ARGUMENT;
    }
    out->tributes_required = ordinary_tributes_required(level);
    if (player != state->turn_player) {
        v = ORD_NOT_YOUR_TURN;
    } else if (state->phase != ORD_PHASE_MAIN1 && state->phase != ORD_PHASE_MAIN2) {
        v = ORD_NOT_MAIN_PHASE;
    } else if (state->used[player]) {
        v = ORD_ALREADY_USED;
    } else if (tributes_offered != out->tributes_required) {
        v = ORD_WRONG_TRIBUTE_COUNT;
    } else if (free_slots + tributes_offered < 1u) {
        v = ORD_NO_ZONE_SPACE;
    }
    out->verdict = v;
    out->window = v == ORD_ALLOWED ? WINDOW_ORDINARY : 0u;
    return v;
}

OrdinaryVerdict ordinary_commit(OrdinaryState *state, uint8_t player, uint32_t level, uint32_t tributes_offered, uint32_t free_slots,
                                OrdinaryDecision *out)
{
    OrdinaryVerdict v = ordinary_check(state, player, level, tributes_offered, free_slots, out);
    if (v == ORD_ALLOWED) {
        state->used[player] = 1u;
    }
    return v;
}

void ordinary_new_turn(OrdinaryState *state, uint8_t turn_player)
{
    if (state == NULL || turn_player > 1u) {
        return;
    }
    memset(state, 0, sizeof *state);
    state->turn_player = turn_player;
    state->phase = ORD_PHASE_DRAW;
}
