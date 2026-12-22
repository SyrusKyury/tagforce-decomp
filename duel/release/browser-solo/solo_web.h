/* A complete synthetic solo or Tag duel, as one call for a page or a test: it plays duel/bridge/solo from the shuffle to a result with both
 * sides chosen by the baseline AI and writes a text transcript of the result. The text depends only on the seed: the same seed gives
 * the same bytes on every platform (native, wasm under node, wasm in a browser).
 *
 * The rules are the synthetic subset of U-W12K-1; a finished duel here is evidence that the engine runs in wasm, not about the
 * original game. No game data.
 *
 * Threading: one duel at a time; static storage inside, so not reentrant. No allocation.
 */
#ifndef SOLO_WEB_H
#define SOLO_WEB_H

#include <stddef.h>

typedef enum SoloWebStatus {
    SOLO_WEB_OK = 0,
    SOLO_WEB_INVALID_ARGUMENT, /* null buffer or one smaller than SOLO_WEB_MIN_OUTPUT */
    SOLO_WEB_DUEL_FAILED,      /* the duel stopped on an engine error; the transcript says which */
    SOLO_WEB_BAD_TABLE,        /* the card table text is malformed (custom runs only) */
    SOLO_WEB_BAD_CATALOG,      /* the catalog file cannot be read or holds no usable card */
    SOLO_WEB_BAD_DECK,         /* a line of the deck names no card that can be in a main deck */
    SOLO_WEB_OUTPUT_FULL       /* the list of cards does not fit: the buffer holds the first whole lines */
} SoloWebStatus;

#define SOLO_WEB_MIN_OUTPUT 512u
#define SOLO_WEB_MIN_LIST 64u /* solo_web_check_catalog */

/* A duel with the cards of a compiled catalog file (duel/content/compile): real scripts, real effects. The deck of every seat is the
 * usable cards (no fusion monster) in the order of their ids, cycling for LOCAL_DECK_SIZE cards. Bad bytes give SOLO_WEB_BAD_CATALOG.
 * The transcript starts with "catalog" and adds the number of usable cards, effects whose script failed, and the catalog identity.
 * When a script failed, a last line "script_error" gives its message. */
SoloWebStatus solo_web_run_catalog(unsigned long long seed, const void *data, size_t length, unsigned seats, char *out, size_t capacity);

/* The same duel with a deck the caller chooses: `deck_text` has one card id per line, 1 to LOCAL_DECK_SIZE lines, repeated in turn
 * until the deck is full. An unknown id, a fusion monster, a card whose scripts do not load, an empty line or too many lines give
 * SOLO_WEB_BAD_DECK and the text names the line. "usable_cards" counts the lines. */
SoloWebStatus solo_web_run_deck(unsigned long long seed, const void *data, size_t length, unsigned seats, const char *deck_text, char *out,
                                size_t capacity);

/* Loads every script and writes one line per card, in the order of the ids: "deck ID" (can be in a main deck), "extra ID" (a fusion
 * monster) or "problem ID MESSAGE" (the card cannot be played; the message names the script and the line). No duel is played. */
SoloWebStatus solo_web_check_catalog(const void *data, size_t length, char *out, size_t capacity);

/* A duel (2 seats solo, 4 Tag) with the cards of a card table (see duel/bridge/custom: numbers only, no effects). Bad table text
 * gives SOLO_WEB_BAD_TABLE and the transcript names the line. The transcript starts with "custom" instead of "solo"/"tag". */
SoloWebStatus solo_web_run_custom(unsigned long long seed, const char *table_text, unsigned seats, char *out, size_t capacity);

/* Tag duel (four seats, two sides, partner rotation) with the same transcript shape plus the rotation counts. */
SoloWebStatus solo_web_run_tag(unsigned long long seed, char *out, size_t capacity);

/* Plays one duel for `seed` (the AI seeds are derived from it) and writes the transcript, newline separated and terminated. */
SoloWebStatus solo_web_run(unsigned long long seed, char *out, size_t capacity);

#endif
