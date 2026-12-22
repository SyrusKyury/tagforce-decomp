/* In-process C boundary of the duel engine, version 1.1 (docs/duel-engine/DUEL-C-API.md).
 *
 * What may cross: fixed-width integers, size_t lengths, opaque handles, and structures whose first field is their own size
 * so a newer caller can talk to an older library and the other way round. What may NOT cross: bitfields (their layout is
 * compiler defined), raw game addresses, structure layouts of the engine, floating point, and `bool` in a structure.
 * Every structure here is plain data with explicit widths, checked by _Static_assert below.
 *
 * Ownership: DuelSession is opaque and has exactly one owner on the simulation thread. A call made while another call on
 * the same session is running returns DUEL_BUSY. Output parameters are written only on DUEL_OK, except where a function
 * says otherwise (view reports the required size even when the buffer is too small, and writes nothing else then).
 *
 * Versioning: DUEL_API_VERSION_MAJOR changes when anything here is removed or changes meaning; MINOR changes only by
 * adding. See ../negotiation/ for the compatibility rules and capability bits.
 */
#ifndef DUEL_API_H
#define DUEL_API_H

#include <stddef.h>
#include <stdint.h>

#define DUEL_API_VERSION_MAJOR 1u
#define DUEL_API_VERSION_MINOR 1u /* 1: decks, the view format and the choices */

/* Capability bits offered by an engine (see negotiation). */
#define DUEL_CAP_CHECKPOINT (1u << 0)
#define DUEL_CAP_LUA_EXTENSIONS (1u << 1)
#define DUEL_CAP_CPU_ASSIST (1u << 2)

typedef struct DuelSession DuelSession;     /* opaque */

typedef enum DuelStatus {
    DUEL_OK = 0,
    DUEL_INVALID_ARGUMENT = 1,   /* null pointer, wrong struct_size, unknown tag */
    DUEL_UNSUPPORTED_VERSION = 2,
    DUEL_BUSY = 3,               /* a nested or concurrent call on the same session */
    DUEL_STALE = 4,              /* revision, request id or chooser does not match the open decision */
    DUEL_BUFFER_TOO_SMALL = 5,
    DUEL_FAULT = 6,              /* the session is in a controlled fault; destroy it */
    DUEL_IO_ERROR = 7,           /* the host writer refused */
    DUEL_NOT_IMPLEMENTED = 8
} DuelStatus;

typedef enum DuelStepKind {
    DUEL_STEP_DECISION = 0,      /* waiting for an answer */
    DUEL_STEP_YIELD = 1,         /* work budget used; call step again */
    DUEL_STEP_FINISHED = 2,
    DUEL_STEP_FAULT = 3
} DuelStepKind;

/* A host service that receives bytes, for checkpoints. `write` returns DUEL_OK or an error status. */
typedef struct DuelWriter {
    uint32_t struct_size;
    uint32_t reserved;           /* must be 0 */
    void *user;
    DuelStatus (*write)(void *user, const void *data, size_t length);
} DuelWriter;

/* The cards of one seat, by the id of card.toml. Only read during the call. */
typedef struct DuelDeckList {
    const char *const *main;
    const char *const *extra;    /* fusion monsters; may be NULL with extra_count 0 */
    uint32_t main_count;
    uint32_t extra_count;
} DuelDeckList;

typedef struct DuelCreateParams {
    uint32_t struct_size;        /* sizeof(DuelCreateParams) as the caller knows it */
    uint32_t api_major;          /* the version the caller was built against */
    uint32_t api_minor;
    uint32_t player_count;       /* 2 or 4 */
    uint64_t seed;
    const void *catalog;         /* frozen catalog handle from the catalog loader; opaque to the caller */
    const void *bindings;        /* binding manifest handle; opaque */
    uint32_t capabilities;       /* capability bits the caller can use */
    uint32_t reserved;           /* must be 0 */
    const DuelDeckList *decks;   /* `player_count` entries, by seat; since 1.1 and required */
    int32_t life_points;         /* 0 = 8000 */
    uint32_t first_side;         /* 0 or 1 */
    uint32_t max_turns;          /* 0 = 200 */
    uint32_t reserved3;          /* must be 0 */
} DuelCreateParams;

typedef struct DuelStepResult {
    uint32_t struct_size;
    uint32_t kind;               /* DuelStepKind */
    uint64_t revision;           /* state revision after this step */
    uint64_t request_id;         /* the open decision, when kind is DUEL_STEP_DECISION; 0 otherwise */
    uint32_t chooser;            /* player id of the chooser, when a decision is open */
    uint32_t event_count;        /* committed events produced by this step */
} DuelStepResult;

typedef struct DuelAnswer {
    uint32_t struct_size;
    uint32_t chooser;
    uint64_t revision;           /* the revision the player saw */
    uint64_t request_id;
    const uint32_t *choices;     /* ordered legal-choice tokens; `choice_count` entries */
    uint32_t choice_count;
    uint32_t reserved;
} DuelAnswer;

typedef struct DuelReceipt {
    uint32_t struct_size;
    uint32_t reserved;
    uint64_t receipt_id;         /* session-scoped, increasing; a retry of the same answer returns the same receipt */
    uint64_t revision;           /* state revision after the answer */
} DuelReceipt;

typedef struct DuelRestoreParams {
    uint32_t struct_size;
    uint32_t api_major;
    uint32_t api_minor;
    uint32_t reserved;
    const void *manifest;        /* verified manifest handle; opaque */
    const void *input;           /* checkpoint bytes */
    size_t input_length;
    uint32_t capabilities;
    uint32_t reserved2;
} DuelRestoreParams;

/* ---- what duel_session_view writes (since 1.1) ----
 * One DuelViewHeader, then `card_count` DuelViewCard, then `choice_count` DuelViewChoice. A card the viewer may not know keeps its
 * place and has definition 0. The choices are there only for the seat that has to decide; anybody else sees choice_count 0. */
#define DUEL_VIEW_FORMAT 1u
#define DUEL_VIEW_SPECTATOR 0xFFu
#define DUEL_NO_SIDE 2u

typedef struct DuelViewHeader {
    uint32_t format;             /* DUEL_VIEW_FORMAT */
    uint32_t viewer;
    uint64_t revision;
    uint64_t request_id;         /* the open decision; 0 when none */
    uint32_t turn;
    uint32_t turn_side;
    uint32_t phase;              /* 0 draw, 1 standby, 2 main 1, 3 battle, 4 main 2, 5 end */
    uint32_t question;           /* a BoardQuestion (core/board): what the open decision asks */
    uint32_t chooser;            /* seat that decides; DUEL_VIEW_SPECTATOR when no decision is open */
    uint32_t winner;             /* side, DUEL_NO_SIDE while the duel runs or for a draw */
    uint32_t finish;             /* 0 while the duel runs, otherwise a BoardFinish */
    int32_t life_points[2];
    uint32_t card_count;
    uint32_t choice_count;
    uint32_t reserved;
} DuelViewHeader;

#define DUEL_CARD_FACE_DOWN 1u
#define DUEL_CARD_DEFENSE 2u
#define DUEL_CARD_IS_MONSTER 4u

typedef struct DuelViewCard {
    uint32_t token;              /* names the place of the card; valid for this revision only */
    uint32_t definition;         /* number in the catalog, 0 = hidden */
    uint32_t seat;               /* whose hand or deck, or the side of a field zone, graveyard or banished pile */
    uint32_t zone;               /* 0 deck, 1 hand, 2 monster, 3 spell and trap, 4 field, 5 graveyard, 6 banished, 7 extra deck */
    uint32_t position;           /* from the bottom of a pile, or the slot */
    uint32_t flags;              /* DUEL_CARD_* */
    int32_t atk;                 /* current values; 0 for a hidden card and for a card that is no monster */
    int32_t def;
    uint32_t equipped_to;        /* token of the monster an equip card is attached to, or 0 */
    uint32_t reserved;
} DuelViewCard;

typedef struct DuelViewChoice {
    uint32_t token;              /* what DuelAnswer.choices names; valid for this revision only */
    uint32_t kind;               /* a BoardActionKind (core/board) */
    uint32_t card;               /* token of the card the action is about, 0 when none */
    uint32_t target;             /* attack: token of the attacked monster, 0 = direct */
    uint32_t amount;             /* activation: index of the effect; summon: bit mask of the tributed slots */
    uint32_t reserved;
} DuelViewChoice;

/* No padding surprises and the same size on 32-bit and 64-bit hosts: only fixed-width members, ordered widest first
 * where it matters. These asserts are the contract; a change to a structure must change them on purpose. */
_Static_assert(sizeof(DuelStatus) == sizeof(int), "enums are int sized");
_Static_assert(sizeof(DuelViewHeader) == 72u && sizeof(DuelViewCard) == 40u && sizeof(DuelViewChoice) == 24u, "the view format is fixed");
_Static_assert(sizeof(DuelWriter) % sizeof(void *) == 0, "DuelWriter is pointer aligned");

DuelStatus duel_session_create(const DuelCreateParams *params, DuelSession **out_session);
DuelStatus duel_session_step(DuelSession *session, uint64_t expected_revision, DuelStepResult *out);
/* Copies a masked snapshot for `viewer` into `destination`. `required` always receives the size needed. */
DuelStatus duel_session_view(const DuelSession *session, uint32_t viewer, void *destination, size_t capacity,
                             size_t *required);
/* Accepts one token of the open decision. The order of simultaneous triggers (question BOARD_ASK_ORDER) is answered with all the
 * tokens, in the wanted order. The same answer sent again gives the same receipt. */
DuelStatus duel_session_answer(DuelSession *session, const DuelAnswer *answer, DuelReceipt *out);
DuelStatus duel_session_checkpoint(DuelSession *session, const DuelWriter *writer);
DuelStatus duel_session_restore(const DuelRestoreParams *params, DuelSession **out_session);
/* Destroys the session behind `*session` and sets `*session` to NULL. A NULL or already empty handle is safe. */
DuelStatus duel_session_destroy(DuelSession **session);

#endif
