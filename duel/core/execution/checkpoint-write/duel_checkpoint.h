/* Writing a checkpoint of the duel at a safe boundary, so a crash or a full disk never destroys the previous one.
 *
 * Content: the canonical text (trace/values, keys sorted) of
 *   {"events":[[id,kind,actor,value0,value1],...],"pending":{"active":0|1,"actor":n,"id":n,"revision":n},"revision":n,"version":1}
 * followed by "\n", the state hash (64 hex characters, ../serialize) and "\n". Restoring is a separate part; this one only
 * writes, and its validation is: re-read the bytes just written and check that the hash matches the text.
 *
 * Safe boundary: no open journal transaction (a duel mid-step has staged events that are not state). Otherwise
 * CKPT_NOT_SAFE and nothing is written.
 *
 * Write order: temporary file `<path>.tmp` -> read it back and verify -> replace `<path>` with it (atomic where the storage
 * can). Any failure removes the temporary file and leaves `<path>` exactly as it was. Storage is a table of functions so a host
 * can supply its own (and tests can fail each step); a stdio store is provided: its replace is rename(), atomic on POSIX; on
 * Windows rename refuses an existing target, so the stdio store removes the target first and a crash between the two calls can
 * lose the old checkpoint there (recorded, U-W05E-1; a Windows host should supply ReplaceFile).
 *
 * Threading: one duel; not thread safe. No allocation: the caller supplies the work buffer.
 */
#ifndef DUEL_CHECKPOINT_H
#define DUEL_CHECKPOINT_H

#include <stddef.h>
#include <stdint.h>

#include "../actions/duel_actions.h"
#include "../serialize/duel_serialize.h"

#define CKPT_PATH_MAX 480u
#define CKPT_ENCODED_MAX 262144u                    /* enough for a full journal (4096 events at most 58 characters each) */
#define CKPT_WORK_SIZE (2u * CKPT_ENCODED_MAX)      /* encoded text and its read-back */

typedef struct CheckpointStore {
    void *context;
    int (*write)(void *context, const char *path, const void *data, size_t size);                       /* 0 on success */
    int (*read)(void *context, const char *path, void *buffer, size_t capacity, size_t *size);          /* 0 on success */
    int (*replace)(void *context, const char *from_path, const char *to_path);                          /* 0 on success */
    int (*remove)(void *context, const char *path);                                                      /* 0 on success or absent */
} CheckpointStore;

typedef enum CkptStatus {
    CKPT_OK = 0,
    CKPT_INVALID_ARGUMENT,      /* null pointer, path too long, work buffer too small */
    CKPT_NOT_SAFE,              /* a journal transaction is open */
    CKPT_ENCODE_FAILED,         /* the state does not fit the buffer or breaks the canonical rules */
    CKPT_WRITE_FAILED,
    CKPT_VERIFY_FAILED,         /* the bytes read back do not match what was written */
    CKPT_REPLACE_FAILED
} CkptStatus;

/* Encodes into out[0..capacity): canonical text, newline, hash, newline. `length` receives the byte count and `hex` (may be NULL,
 * 65 bytes) the state hash. */
CkptStatus checkpoint_encode(const DuelCore *core, char *out, size_t capacity, size_t *length, char *hex);

/* True when `data` is "<text>\n<hash>\n" and the hash is the state hash of the text. */
int checkpoint_verify(const char *data, size_t length);

/* Writes the checkpoint of `core` to `path`. `work` has CKPT_WORK_SIZE bytes or more. */
CkptStatus checkpoint_write(const CheckpointStore *store, const char *path, const DuelCore *core, char *work, size_t work_size,
                            char *hex);

/* A store on stdio (fopen, rename, remove). */
CheckpointStore checkpoint_stdio_store(void);

#endif
