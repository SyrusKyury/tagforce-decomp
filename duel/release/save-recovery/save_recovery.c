#include "save_recovery.h"

#include <stdio.h>
#include <string.h>

SaveRecovery save_recover(const CheckpointStore *store, const char *path, char *work, size_t work_size, DuelCore *core)
{
    if (store == NULL || store->read == NULL || store->remove == NULL || path == NULL || work == NULL || work_size < CKPT_ENCODED_MAX ||
        core == NULL || strlen(path) == 0u || strlen(path) > CKPT_PATH_MAX) {
        return SAVE_INVALID_ARGUMENT;
    }
    char tmp[CKPT_PATH_MAX + 8u];
    (void)snprintf(tmp, sizeof tmp, "%s.tmp", path);
    if (store->remove(store->context, tmp) != 0) {
        return SAVE_CLEANUP_FAILED;
    }
    size_t len = 0u;
    if (store->read(store->context, path, work, CKPT_ENCODED_MAX, &len) != 0) {
        return SAVE_NONE;
    }
    return checkpoint_restore(work, len, core) == CKPT_RESTORE_OK ? SAVE_RESTORED : SAVE_CORRUPT;
}
