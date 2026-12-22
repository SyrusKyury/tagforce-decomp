/* Read-only queries for scripts, over a copy of one viewer's masked view (../../core/state/views).
 *
 * qry_install copies the view into the sandbox (its memory counts against the ceiling) and defines the global table `View`:
 *   View.count(player, zone)            number of cards in the zone, hidden ones included
 *   View.cards(player, zone)            new array of the instance ids the viewer may see, in position order (hidden omitted)
 *   View.at(player, zone, position)     instance id; 0 when a card is there but hidden; nil when the position is empty
 *   View.locate(instance)               player, zone name, position; nil when the instance is not in the view
 * `player` is an integer, `zone` one of: deck hand monster spelltrap field graveyard banished extra. Positions are the
 * engine's: 0-based. A bad player or zone name raises an error. Nothing here writes to the duel: the functions only read the
 * copy, so repeating a query gives the same answer, and a script cannot reach the host's view array.
 *
 * Installing again replaces the copy (a new view after the duel changed); results already returned stay valid Lua values.
 * Threading: one sandbox, one thread; no global state.
 */
#ifndef LUA_QUERIES_H
#define LUA_QUERIES_H

#include <stddef.h>

#include "duel_lua.h"
#include "../../core/state/views/duel_views.h"

#define QRY_MAX_ENTRIES 1024u

typedef enum QryStatus {
    QRY_OK = 0,
    QRY_INVALID_ARGUMENT,   /* null pointer, or more than QRY_MAX_ENTRIES entries */
    QRY_INSTALL_FAILED      /* out of memory in the sandbox */
} QryStatus;

QryStatus qry_install(LuaSandbox *sandbox, const ViewEntry *entries, size_t count);

#endif
