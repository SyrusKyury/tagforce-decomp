/* Independent optional presentation clips of a card folder: summon.* and attack.*.
 *
 * Discovery works on the file NAMES of one card folder (no file is opened). A clip is a file whose stem is exactly "summon" or
 * "attack" and whose extension (any letter case) is a known media extension. Files such as summon-KEY.lua, effect-KEY.lua,
 * card.toml or artwork.png are never clips. For each kind separately:
 *   no candidate        CUE_ABSENT     normal, nothing to warn about
 *   one candidate       CUE_FOUND      `index` is its position in the name list the caller gave
 *   several candidates  CUE_AMBIGUOUS  none is used, whatever the order of the list; the caller warns
 * The two kinds do not influence each other: an ambiguous summon clip leaves the attack clip untouched.
 *
 * cue_plan decides, from the bytes and the bounds, whether a found clip is played or skipped, and why. Format is taken from the
 * content, never from the extension. A video container (mp4, webm, mov by extension) is always SKIP / CUE_VIDEO_UNSUPPORTED: this
 * build does not decode video. Skipping is always safe: no plan reads or changes decisions, rules or the random generator, and
 * this module has no access to them. A skip with `warn` set means the media itself is wrong; absent files and a worker that is down
 * do not warn.
 *
 * Threading: pure; no allocation.
 */
#ifndef MEDIA_CUES_H
#define MEDIA_CUES_H

#include <stddef.h>
#include <stdint.h>

#include "../animated/media_animated.h"
#include "../bounds/media_bounds.h"

typedef enum CueKind { CUE_SUMMON = 0, CUE_ATTACK = 1, CUE_KIND_COUNT = 2 } CueKind;

typedef enum CueFind { CUE_ABSENT = 0, CUE_FOUND, CUE_AMBIGUOUS } CueFind;

typedef struct CueSlot {
    uint32_t find;      /* a CueFind */
    uint32_t index;     /* position of the file in the name list, only with CUE_FOUND */
    uint32_t video;     /* 1 when the extension names a video container */
} CueSlot;

typedef struct CueSet {
    CueSlot slot[CUE_KIND_COUNT];
} CueSet;

typedef enum CueReason {
    CUE_REASON_PLAY = 0,
    CUE_REASON_ABSENT,
    CUE_REASON_AMBIGUOUS,
    CUE_REASON_VIDEO_UNSUPPORTED,
    CUE_REASON_WORKER_DOWN,
    CUE_REASON_UNKNOWN_FORMAT,
    CUE_REASON_CORRUPT,
    CUE_REASON_TOO_BIG
} CueReason;

typedef struct CuePlan {
    uint32_t play;          /* 1 play, 0 skip */
    uint32_t reason;        /* a CueReason */
    uint32_t warn;          /* 1 when the media itself is wrong */
    uint32_t width;
    uint32_t height;
    uint32_t frames;
    uint32_t duration_ms;
    uint32_t bound;         /* a MediaBound with CUE_REASON_TOO_BIG, else 0 */
} CuePlan;

typedef enum CueStatus { CUE_OK = 0, CUE_INVALID_ARGUMENT } CueStatus;

/* `names` are the entries of one card folder (file names only, no path). Entries may be NULL (ignored). */
CueStatus cue_discover(const char *const *names, size_t count, CueSet *set);

/* `data`/`size` are the bytes of the found clip, or NULL when they could not be read. `worker_up` is 0 when the media worker is
 * down. For a slot that is not CUE_FOUND the plan is a skip with CUE_REASON_ABSENT or CUE_REASON_AMBIGUOUS. */
CueStatus cue_plan(const CueSlot *slot, const uint8_t *data, size_t size, int worker_up, const MediaLimits *limits, CuePlan *plan);

#endif
