/* Startup recovery after a save that may have been interrupted, and the exercise that proves it.
 *
 * save_recover(store, path, work, core):
 *   1. removes a stale "<path>.tmp" (an interrupted write leaves one; it is never read as a checkpoint);
 *   2. restores `path` into `core` (checkpoint-restore). A checkpoint that is missing is SAVE_NONE (a new duel starts); one that
 *      exists but fails validation is SAVE_CORRUPT and `core` is untouched, so the caller decides (offer the player a new duel);
 *      it is never loaded half way.
 * Because checkpoint_write only replaces `path` with a file it has already read back and verified, a crash at any point leaves
 * `path` as the previous checkpoint or the new one. The exercise in the tests injects a crash at every storage operation
 * (and, for a write, after every prefix of the bytes) and checks exactly that.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef SAVE_RECOVERY_H
#define SAVE_RECOVERY_H

#include <stddef.h>

#include "../../core/execution/checkpoint-restore/duel_restore.h"

typedef enum SaveRecovery {
    SAVE_RESTORED = 0,          /* `core` holds the saved duel */
    SAVE_NONE,                  /* no checkpoint file: nothing to restore */
    SAVE_CORRUPT,               /* a file exists but does not validate; `core` untouched */
    SAVE_INVALID_ARGUMENT,
    SAVE_CLEANUP_FAILED         /* the stale temporary file could not be removed; `core` untouched */
} SaveRecovery;

/* `work` has CKPT_ENCODED_MAX bytes or more. */
SaveRecovery save_recover(const CheckpointStore *store, const char *path, char *work, size_t work_size, DuelCore *core);

#endif
