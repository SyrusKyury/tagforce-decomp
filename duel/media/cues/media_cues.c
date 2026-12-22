#include "media_cues.h"

#include <string.h>

static char lower(char c)
{
    return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
}

/* Case-insensitive compare of [s, s+n) with a lowercase literal of the same length. */
static int same_ci(const char *s, size_t n, const char *lit)
{
    size_t i;
    if (strlen(lit) != n) {
        return 0;
    }
    for (i = 0; i < n; i++) {
        if (lower(s[i]) != lit[i]) {
            return 0;
        }
    }
    return 1;
}

/* 0 not a media extension, 1 image/animation, 2 video. */
static int ext_class(const char *e, size_t n)
{
    static const char *const img[] = {"png", "jpg", "jpeg", "gif", "webp", "apng"};
    static const char *const vid[] = {"mp4", "webm", "mov"};
    size_t i;
    for (i = 0; i < sizeof img / sizeof img[0]; i++) {
        if (same_ci(e, n, img[i])) {
            return 1;
        }
    }
    for (i = 0; i < sizeof vid / sizeof vid[0]; i++) {
        if (same_ci(e, n, vid[i])) {
            return 2;
        }
    }
    return 0;
}

/* Returns the kind (0 summon, 1 attack) of a clip name, or -1; sets *cls to the extension class. */
static int clip_kind(const char *name, int *cls)
{
    const char *dot = strchr(name, '.');
    size_t stem;
    int kind;
    if (dot == NULL) {
        return -1;
    }
    stem = (size_t)(dot - name);
    if (stem == 6u && memcmp(name, "summon", 6u) == 0) {
        kind = CUE_SUMMON;
    } else if (stem == 6u && memcmp(name, "attack", 6u) == 0) {
        kind = CUE_ATTACK;
    } else {
        return -1;
    }
    *cls = ext_class(dot + 1, strlen(dot + 1));
    return *cls == 0 ? -1 : kind;
}

CueStatus cue_discover(const char *const *names, size_t count, CueSet *set)
{
    size_t i;
    if (set == NULL || (names == NULL && count != 0u)) {
        return CUE_INVALID_ARGUMENT;
    }
    memset(set, 0, sizeof *set);
    for (i = 0; i < count; i++) {
        int cls = 0;
        int k;
        if (names[i] == NULL) {
            continue;
        }
        k = clip_kind(names[i], &cls);
        if (k < 0) {
            continue;
        }
        if (set->slot[k].find == CUE_ABSENT) {
            set->slot[k].find = CUE_FOUND;
            set->slot[k].index = (uint32_t)i;
            set->slot[k].video = (cls == 2) ? 1u : 0u;
        } else {
            set->slot[k].find = CUE_AMBIGUOUS;
            set->slot[k].index = 0u;
            set->slot[k].video = 0u;
        }
    }
    return CUE_OK;
}

static void skip(CuePlan *p, CueReason r, uint32_t warn)
{
    memset(p, 0, sizeof *p);
    p->reason = (uint32_t)r;
    p->warn = warn;
}

CueStatus cue_plan(const CueSlot *slot, const uint8_t *data, size_t size, int worker_up, const MediaLimits *limits, CuePlan *plan)
{
    AnimInfo ai;
    MediaInfo mi;
    MediaBoundReport rep;
    MediaVerdict v;
    uint32_t w;
    uint32_t h;
    uint32_t frames;
    uint32_t dur;
    if (slot == NULL || limits == NULL || plan == NULL || slot->find > CUE_AMBIGUOUS) {
        return CUE_INVALID_ARGUMENT;
    }
    if (media_limits_validate(limits) != MBOUNDS_OK) {
        return CUE_INVALID_ARGUMENT;
    }
    if (slot->find == CUE_ABSENT) {
        skip(plan, CUE_REASON_ABSENT, 0u);
        return CUE_OK;
    }
    if (slot->find == CUE_AMBIGUOUS) {
        skip(plan, CUE_REASON_AMBIGUOUS, 1u);
        return CUE_OK;
    }
    if (slot->video != 0u) {
        skip(plan, CUE_REASON_VIDEO_UNSUPPORTED, 1u);
        return CUE_OK;
    }
    if (data == NULL) {
        skip(plan, CUE_REASON_ABSENT, 0u);              /* the file could not be read: same as no file */
        return CUE_OK;
    }
    if (!worker_up) {
        skip(plan, CUE_REASON_WORKER_DOWN, 0u);
        return CUE_OK;
    }
    v = media_anim_probe(data, size, &ai);
    if (v == MEDIA_OK) {
        w = ai.width;
        h = ai.height;
        frames = ai.frames;
        dur = ai.duration_ms;
    } else {
        int png_not_animated = (v == MEDIA_BAD && ai.fault == AFAULT_NOT_ANIMATED_CONTAINER);
        if (v == MEDIA_BAD && !png_not_animated) {
            skip(plan, CUE_REASON_CORRUPT, 1u);
            return CUE_OK;
        }
        if (v == MEDIA_UNKNOWN || v == MEDIA_INVALID_ARGUMENT) {
            v = media_probe(data, size, &mi);           /* stills: PNG and JPEG */
            if (v == MEDIA_UNKNOWN || v == MEDIA_UNSUPPORTED) {
                skip(plan, CUE_REASON_UNKNOWN_FORMAT, 1u);
                return CUE_OK;
            }
        } else {
            v = media_probe(data, size, &mi);
        }
        if (v != MEDIA_OK) {
            skip(plan, v == MEDIA_BAD ? CUE_REASON_CORRUPT : CUE_REASON_UNKNOWN_FORMAT, 1u);
            return CUE_OK;
        }
        w = mi.width;
        h = mi.height;
        frames = 1u;
        dur = 0u;
    }
    if (media_bounds_check(limits, w, h, frames, dur, &rep) != MBOUNDS_OK) {
        skip(plan, CUE_REASON_TOO_BIG, 1u);
        plan->bound = rep.bound;
        return CUE_OK;
    }
    plan->play = 1u;
    plan->reason = CUE_REASON_PLAY;
    plan->warn = 0u;
    plan->width = w;
    plan->height = h;
    plan->frames = frames;
    plan->duration_ms = dur;
    plan->bound = 0u;
    return CUE_OK;
}
