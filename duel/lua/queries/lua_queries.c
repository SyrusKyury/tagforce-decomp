#include "lua_queries.h"

#include <stdint.h>
#include <string.h>

#include "lauxlib.h"
#include "lua.h"
#include "lualib.h"

#define REGISTRY_KEY "tf1.queries"

static const char *const ZONE_NAMES[ZONE_KIND_COUNT] = {"deck", "hand", "monster", "spelltrap", "field", "graveyard", "banished", "extra"};

typedef struct QryData {
    size_t count;
    /* `count` ViewEntry values follow */
} QryData;

static const ViewEntry *entries_of(const QryData *d)
{
    return (const ViewEntry *)(const void *)(d + 1);
}

static const QryData *data_of(lua_State *L)
{
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_KEY);
    const QryData *d = (const QryData *)lua_touserdata(L, -1);
    lua_pop(L, 1);
    if (d == NULL) {
        luaL_error(L, "View is not available");
    }
    return d;
}

static int check_player(lua_State *L, int arg)
{
    if (!lua_isinteger(L, arg)) {
        return luaL_argerror(L, arg, "player must be an integer");
    }
    lua_Integer p = lua_tointeger(L, arg);
    if (p < 0 || p >= (lua_Integer)ZONES_MAX_PLAYERS) {
        return luaL_argerror(L, arg, "no such player");
    }
    return (int)p;
}

static int check_zone(lua_State *L, int arg)
{
    /* Lua strings may contain NUL bytes. Match the entire zone name. */
    size_t length = 0u;
    const char *name = luaL_checklstring(L, arg, &length);
    for (int k = 0; k < (int)ZONE_KIND_COUNT; k++) {
        if (length == strlen(ZONE_NAMES[k]) && memcmp(name, ZONE_NAMES[k], length) == 0) {
            return k;
        }
    }
    return luaL_argerror(L, arg, "unknown zone name");
}

static int q_count(lua_State *L)
{
    const QryData *d = data_of(L);
    int player = check_player(L, 1);
    int zone = check_zone(L, 2);
    lua_Integer n = 0;
    for (size_t i = 0u; i < d->count; i++) {
        const ViewEntry *e = &entries_of(d)[i];
        n += (e->player == player && e->kind == zone);
    }
    lua_pushinteger(L, n);
    return 1;
}

static int q_cards(lua_State *L)
{
    const QryData *d = data_of(L);
    int player = check_player(L, 1);
    int zone = check_zone(L, 2);
    lua_newtable(L);
    lua_Integer n = 0;
    for (size_t i = 0u; i < d->count; i++) {
        const ViewEntry *e = &entries_of(d)[i];
        if (e->player == player && e->kind == zone && e->instance != 0u) {
            n++;
            lua_pushinteger(L, (lua_Integer)e->instance);
            lua_rawseti(L, -2, n);
        }
    }
    return 1;
}

static int q_at(lua_State *L)
{
    const QryData *d = data_of(L);
    int player = check_player(L, 1);
    int zone = check_zone(L, 2);
    lua_Integer pos = luaL_checkinteger(L, 3);
    for (size_t i = 0u; i < d->count; i++) {
        const ViewEntry *e = &entries_of(d)[i];
        if (e->player == player && e->kind == zone && (lua_Integer)e->position == pos) {
            lua_pushinteger(L, (lua_Integer)e->instance);
            return 1;
        }
    }
    lua_pushnil(L);
    return 1;
}

static int q_locate(lua_State *L)
{
    const QryData *d = data_of(L);
    lua_Integer id = luaL_checkinteger(L, 1);
    for (size_t i = 0u; id > 0 && i < d->count; i++) {
        const ViewEntry *e = &entries_of(d)[i];
        if ((lua_Integer)e->instance == id) {
            lua_pushinteger(L, e->player);
            lua_pushstring(L, ZONE_NAMES[e->kind]);
            lua_pushinteger(L, e->position);
            return 3;
        }
    }
    lua_pushnil(L);
    return 1;
}

static int install(lua_State *L)
{
    const ViewEntry *src = (const ViewEntry *)lua_touserdata(L, 1);
    size_t count = (size_t)lua_tointeger(L, 2);
    QryData *d = (QryData *)lua_newuserdatauv(L, sizeof *d + count * sizeof(ViewEntry), 0);
    d->count = count;
    if (count > 0u) {
        memcpy(d + 1, src, count * sizeof(ViewEntry));
    }
    lua_setfield(L, LUA_REGISTRYINDEX, REGISTRY_KEY);

    lua_getglobal(L, "View");
    if (!lua_istable(L, -1)) {
        lua_pop(L, 1);
        lua_newtable(L);
        lua_pushcfunction(L, q_count);
        lua_setfield(L, -2, "count");
        lua_pushcfunction(L, q_cards);
        lua_setfield(L, -2, "cards");
        lua_pushcfunction(L, q_at);
        lua_setfield(L, -2, "at");
        lua_pushcfunction(L, q_locate);
        lua_setfield(L, -2, "locate");
        lua_setglobal(L, "View");
    }
    return 0;
}

QryStatus qry_install(LuaSandbox *sandbox, const ViewEntry *entries, size_t count)
{
    if (sandbox == NULL || (entries == NULL && count > 0u) || count > QRY_MAX_ENTRIES) {
        return QRY_INVALID_ARGUMENT;
    }
    lua_State *L = luasb_host_state(sandbox);
    lua_pushcfunction(L, install);
    lua_pushlightuserdata(L, (void *)(uintptr_t)entries);
    lua_pushinteger(L, (lua_Integer)count);
    if (lua_pcall(L, 2, 0, 0) != LUA_OK) {
        lua_pop(L, 1);
        return QRY_INSTALL_FAILED;
    }
    return QRY_OK;
}
