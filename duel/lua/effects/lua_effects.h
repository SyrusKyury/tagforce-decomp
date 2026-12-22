/* Card scripts: from the files effect-KEY.lua and summon-KEY.lua of a card folder to the facts the board plays with.
 *
 * lcard_load runs every file of a card once and turns the values they return into effect plans, continuous effects, a
 * replacement and a summon recipe (CardFacts, core/board/duel_board.h). Everything that can be data becomes data. What stays in
 * Lua are the functions of the author: `condition`, `resolve` and the function given to Status.atk or Status.def. The board
 * calls them through the hooks when it needs them. The authoring interface is described in
 * docs/duel-engine/LUA-API-SPECIFICATION.md and lives in lua_effects_prelude.h.
 *
 * What a script cannot do:
 *   - keep state: every call compiles and runs the file again in a fresh environment without globals to write;
 *   - change the duel: `resolve` proposes operations, the board checks and applies them all, or none when the script failed;
 *   - learn what is hidden: ctx:count tells only the number of the cards in the opponent's hand and in a deck;
 *   - be random, slow or large: there is no random source, and instructions and memory are bounded (LCARD_*);
 *   - give another answer in a replay: ordered pairs, no addresses in text, no clock.
 * A continuous effect reads printed ATK and DEF (card.base_atk): reading card.atk there would depend on itself.
 *
 * The text of a file is borrowed: it must live as long as the LuaCards. Continuous effects run in a second sandbox, because the
 * board may need one while the script of another effect is running.
 *
 * Threading: one LuaCards belongs to one duel thread.
 */
#ifndef LUA_EFFECTS_H
#define LUA_EFFECTS_H

#include <stddef.h>
#include <stdint.h>

#include "../../core/board/duel_board.h"

#define LCARD_INSTRUCTIONS 200000u
#define LCARD_MEMORY (8u * 1024u * 1024u)
#define LCARD_FILE_MAX 65536u /* bytes of one file */
#define LCARD_NAME_MAX 64u
#define LCARD_FILES_MAX 8u

typedef enum LCardKind { LCARD_MONSTER = 1, LCARD_SPELL, LCARD_TRAP } LCardKind;
typedef enum LCardSubtype {
    LCARD_NORMAL = 0,
    LCARD_CONTINUOUS,
    LCARD_EQUIP,
    LCARD_FIELD,
    LCARD_QUICK_PLAY,
    LCARD_RITUAL,
    LCARD_COUNTER
} LCardSubtype;

typedef struct LCardFile {
    const char *name; /* the file name without folder, for messages; ends with 0 */
    const char *text;
    size_t length;
} LCardFile;

/* Looks up the names a script may use. Both return 0 for an unknown name. */
typedef struct LCardNames {
    void *user;
    uint32_t (*definition)(void *user, const char *id);
    uint32_t (*archetype)(void *user, const char *name); /* one bit */
} LCardNames;

typedef struct LuaCards LuaCards;

typedef enum LCardStatus {
    LCARD_OK = 0,
    LCARD_INVALID_ARGUMENT,
    LCARD_REJECTED, /* a file or the card as a whole; `error` says which and why */
    LCARD_NO_MEMORY
} LCardStatus;

/* `card_count` definitions, numbered from 1. `names` is copied; its `user` must live as long as the result. */
LCardStatus lcard_open(uint32_t card_count, const LCardNames *names, LuaCards **out);
void lcard_close(LuaCards *cards);

/* Runs the files of one card and completes `facts`, which holds the printed values. Files are taken in the order given. On a
 * status other than LCARD_OK `facts` is unchanged and `error` (if not NULL) holds one line of text. */
LCardStatus lcard_load(LuaCards *cards, uint32_t definition, LCardKind kind, LCardSubtype subtype, const LCardFile *files,
                       uint32_t file_count, CardFacts *facts, char *error, size_t error_size);

/* The hooks of a catalog whose `data` starts with nothing special: call these from the catalog's own hooks. */
int lcard_condition(LuaCards *cards, const DuelSessionState *s, const EffectCall *call);
int lcard_resolve(LuaCards *cards, const DuelSessionState *s, const EffectCall *call, EffectProposal *out);
int lcard_aura(LuaCards *cards, const DuelSessionState *s, const EffectCall *call, int32_t *atk, int32_t *def);

/* The message of the last failed hook, "" when none failed. For the log only, never for the rules. */
const char *lcard_last_error(const LuaCards *cards);

#endif
