/* Restoring a duel from a checkpoint written by ../checkpoint-write.
 *
 * Order of checks, each with its own status so a caller (and a test) can tell them apart:
 *   1. the layout "<canonical text>\n<64 hex>\n" and the state hash (CKPT_RESTORE_BAD_HASH: damaged or truncated);
 *   2. the schema version: the major number is the integer after "version"; a major other than 1 is refused as
 *      CKPT_RESTORE_INCOMPATIBLE and nothing else is looked at (a newer file is never half read);
 *   3. a strict parse of exactly the documented structure (CKPT_RESTORE_BAD_FORMAT for anything else: unknown or reordered keys,
 *      leading zeros, signs, numbers above 4294967295, extra text);
 *   4. invariants (CKPT_RESTORE_INCONSISTENT): event ids are 1..n in order, kinds and actors in range, a decision is pending only
 *      with a nonzero id and a pending revision not above the duel revision, the pending actor is a valid player.
 * Only when all four pass is the caller's DuelCore replaced, in one assignment: a failed restore leaves it untouched ("no
 * partial restore"). The restored journal has no open transaction.
 *
 * Threading: one duel; no allocation; the work core is on the stack of the call (large: about 100 KB).
 */
#ifndef DUEL_RESTORE_H
#define DUEL_RESTORE_H

#include <stddef.h>

#include "../checkpoint-write/duel_checkpoint.h"

#define CKPT_SCHEMA_MAJOR 1u

typedef enum CkptRestoreStatus {
    CKPT_RESTORE_OK = 0,
    CKPT_RESTORE_INVALID_ARGUMENT,
    CKPT_RESTORE_BAD_HASH,
    CKPT_RESTORE_INCOMPATIBLE,      /* another schema major */
    CKPT_RESTORE_BAD_FORMAT,
    CKPT_RESTORE_INCONSISTENT,
    CKPT_RESTORE_READ_FAILED        /* checkpoint_read only: the store could not read the file */
} CkptRestoreStatus;

/* Restores from bytes. `data` is the whole file content. */
CkptRestoreStatus checkpoint_restore(const char *data, size_t length, DuelCore *core);

/* Reads `path` through `store` into `work` (CKPT_ENCODED_MAX bytes or more) and restores from it. */
CkptRestoreStatus checkpoint_read(const CheckpointStore *store, const char *path, char *work, size_t work_size, DuelCore *core);

#endif
