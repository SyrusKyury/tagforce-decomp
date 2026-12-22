/* Presentation is neutral: showing, skipping or failing a clip never changes a decision, the journal or the random generator.
 *
 * neutral_present is a pure OBSERVER of a duel that has been played: it takes the core by const pointer, walks the journal and, for
 * every phase event, plans the cue of that moment (a summon clip at the DRAW phase of a player, an attack clip at the BATTLE phase)
 * with cue_plan, then counts the outcomes. It cannot write to the duel (const) and the test also compares the bytes of the core
 * before and after. The media state that decides what is played (found clips, bytes, worker up or down, bounds) is supplied by the
 * caller in a NeutralMedia; a disabled presentation (headless) is `enabled = 0`, which plans nothing.
 *
 * neutral_run plays a duel with turn_play and then presents it. Because the presenter only reads, the same seed, turns and answers
 * give the same journal and digest for ANY NeutralMedia, which is what the tests establish for valid, absent, corrupt, oversized,
 * video, ambiguous, worker-down and disabled media.
 *
 * Unknown U-W11H-1: there is no engine-side callback yet, so the presenter runs after the duel (or after any committed prefix, the
 * journal being append-only) and is not interleaved with duel_advance. The property is still structural: no media type in this
 * layer has a pointer to a writable duel.
 *
 * Threading: one duel; no allocation.
 */
#ifndef MEDIA_NEUTRAL_H
#define MEDIA_NEUTRAL_H

#include <stddef.h>
#include <stdint.h>

#include "../../core/execution/turn/duel_turn.h"
#include "../cues/media_cues.h"

typedef struct NeutralMedia {
    uint32_t enabled;                       /* 0: presentation off, nothing is planned */
    CueSet set;                             /* what discovery found in the card folder */
    const uint8_t *data[CUE_KIND_COUNT];    /* bytes of each found clip, NULL when unreadable */
    size_t size[CUE_KIND_COUNT];
    uint32_t worker_up;
    MediaLimits limits;
} NeutralMedia;

typedef struct NeutralReport {
    uint32_t events_seen;       /* journal events looked at */
    uint32_t cues_planned;
    uint32_t played;
    uint32_t skipped;
    uint32_t warned;
    uint32_t frames_shown;      /* sum of frames of played clips */
} NeutralReport;

typedef enum NeutralStatus { NEUTRAL_OK = 0, NEUTRAL_INVALID_ARGUMENT, NEUTRAL_DUEL_FAILED } NeutralStatus;

NeutralStatus neutral_present(const DuelCore *core, const NeutralMedia *media, NeutralReport *report);

NeutralStatus neutral_run(uint64_t seed, uint32_t max_turns, const uint8_t *answers, uint32_t answer_count,
                          const NeutralMedia *media, DuelCore *core, TurnResult *result, NeutralReport *report);

#endif
