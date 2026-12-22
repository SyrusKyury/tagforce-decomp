/* Capture of draw, move and summon boundaries without changing them.
 *
 * The host performs card movements itself (a callback). movecap_run calls it exactly once with the move exactly as given, and only
 * when it reports success writes a record: kind (draw, move, summon), the card's instance id, where it came from and where it went.
 * A failed host operation is not recorded (nothing happened), is counted, and its status is passed on. The record never changes
 * the move, and capture off (cap == NULL) runs the same call. Order of records is the order of successful operations.
 * A move is described by plain numbers: zone and position of source and destination, as the host numbers them; this module does
 * not interpret them (the zone model is another part).
 * The buffer is bounded (MOVECAP_MAX); when full the operation still runs and the record is dropped and counted.
 * movecap_format writes one record as a trace-envelope line (kind "event"): event name "card_drawn", "card_moved" or
 * "card_summoned"; the caller supplies seq, the cause (an earlier seq), revision, rng cursor and state hash.
 *
 * Threading: one duel; not thread safe. No allocation.
 */
#ifndef DUEL_MOVECAP_H
#define DUEL_MOVECAP_H

#include <stddef.h>
#include <stdint.h>

#define MOVECAP_MAX 256u

typedef enum MoveKind {
    MOVE_DRAW = 1,
    MOVE_MOVE = 2,
    MOVE_SUMMON = 3
} MoveKind;

typedef struct MoveDesc {
    uint32_t kind;          /* a MoveKind */
    uint32_t instance;      /* nonzero */
    uint32_t from_zone;
    uint32_t from_pos;
    uint32_t to_zone;
    uint32_t to_pos;
} MoveDesc;

typedef int (*HostMove)(void *user, const MoveDesc *move);     /* 0 = done */

typedef struct MoveCapture {
    uint32_t count;
    uint32_t dropped;
    uint32_t failed;
    MoveDesc rec[MOVECAP_MAX];
} MoveCapture;

typedef enum MovecapStatus {
    MOVECAP_OK = 0,
    MOVECAP_INVALID_ARGUMENT,
    MOVECAP_HOST_FAILED,
    MOVECAP_BUFFER_TOO_SMALL,
    MOVECAP_NO_SUCH_RECORD
} MovecapStatus;

void movecap_init(MoveCapture *cap);

/* `cap` may be NULL: capture off. */
MovecapStatus movecap_run(MoveCapture *cap, HostMove host, void *user, const MoveDesc *move);

MovecapStatus movecap_format(const MoveCapture *cap, uint32_t index, uint32_t seq, uint32_t cause, uint32_t revision,
                             uint32_t rng_cursor, const char *state_hash, char *buf, size_t buf_size);

#endif
