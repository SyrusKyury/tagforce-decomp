#include "duel_solo.h"

#include <string.h>

LocalStatus solo_play(SoloDuel *duel, const SoloConfig *config, SoloResult *result) {
    if (config == NULL) {
        return LOCAL_INVALID_ARGUMENT;
    }
    LocalConfig local;
    memset(&local, 0, sizeof local);
    local.seat_count = SOLO_PLAYERS;
    local.seed = config->seed;
    memcpy(local.ai_seed, config->ai_seed, sizeof config->ai_seed);
    local.max_turns = config->max_turns;
    local.first_ai_only = config->first_ai_only;
    return local_play(duel, &local, result);
}
