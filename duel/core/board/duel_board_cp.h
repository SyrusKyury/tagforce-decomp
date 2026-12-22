/* Checkpoint of a whole duel: journal, open decision, generator and every part of the board,
 * written and restored as one unit.
 *
 * ../execution/checkpoint-write saves the journal and the open decision only. This format wraps
 * those bytes and the status layer's
 * (../status/checkpoint) and adds everything else, so a restored duel continues exactly like one
 * that was never interrupted.
 *
 * Format (version 4): "TFBD", version, catalog identity (u64), body length, body, SHA-256 of all
 * the bytes before it. Integers are little-endian u32 unless noted; no struct padding is written.
 * One function describes the body for both directions, so writing and reading cannot disagree about
 * the order. Reading checks size, magic, version, catalog identity and hash, then every field
 * range, then the invariants of the whole board. The caller's session is replaced only when all of
 * it holds.
 *
 * Safe boundary: no open journal transaction and no fault. An open decision is fine.
 * To write the bytes to disk use a store with a verified replace, as checkpoint_write does.
 *
 * Threading: one duel; not thread safe. No allocation: the caller supplies the scratch session
 * (large).
 */
#ifndef DUEL_BOARD_CP_H
#define DUEL_BOARD_CP_H

#include <stddef.h>
#include <stdint.h>

#include "duel_board.h"

#define BOARD_CP_VERSION 4u  /* 4: several effects per card, equips, set monsters, summons */
#define BOARD_CP_MAX 524288u /* a full journal, a full status layer and 1024 cards fit */

typedef enum BoardCpStatus {
    BOARD_CP_OK = 0,
    BOARD_CP_INVALID_ARGUMENT,
    BOARD_CP_NOT_SAFE,
    BOARD_CP_BUFFER_TOO_SMALL,
    BOARD_CP_BAD_FORMAT, /* not this format, truncated, or trailing bytes */
    BOARD_CP_BAD_VERSION,
    BOARD_CP_OTHER_CATALOG, /* saved with different card data */
    BOARD_CP_BAD_HASH,
    BOARD_CP_BAD_CONTENT /* a field out of range or a broken invariant */
} BoardCpStatus;

/* `length` receives the bytes written, 0 on any non-OK status. The same state always gives the same
 * bytes. */
BoardCpStatus board_cp_write(const DuelSessionState *s, uint8_t *out, size_t capacity,
                             size_t *length);

/* Restores into `s`, which must have its catalog set. `scratch` is a different session whose
 * contents are overwritten. On any non-OK status `s` is unchanged. */
BoardCpStatus board_cp_restore(DuelSessionState *s, DuelSessionState *scratch, const uint8_t *data,
                               size_t length);

#endif
