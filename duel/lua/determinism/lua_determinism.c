#include "lua_determinism.h"

#include <stddef.h>

#include "lauxlib.h"
#include "lua.h"
#include "lualib.h"

#include "../../core/execution/rng-cursor/duel_rngrec.h"

#define REGISTRY_KEY "tf1.determinism"
#define RANDOM_MAX 2147483647

typedef struct DetHost {
    DuelRng *rng;
    Journal *journal;
} DetHost;

/* Runs once at install time: captures the original `next` and `type` and returns the ordered `pairs`. */
static const char ORDERED_PAIRS[] =
    "local next, type, error, sort, mtype = next, type, error, table.sort, math.type\n"
    "local function rank(k)\n"
    "  local t = type(k)\n"
    "  if t == 'number' then\n"
    "    if mtype(k) == 'integer' then return 1 end\n"
    "    error('pairs: float keys are not allowed', 3)\n"
    "  elseif t == 'string' then return 2 end\n"
    "  error('pairs: unsupported key type ' .. t, 3)\n"
    "end\n"
    "local function before(a, b)\n"
    "  local ra, rb = rank(a), rank(b)\n"
    "  if ra ~= rb then return ra < rb end\n"
    "  return a < b\n"
    "end\n"
    "return function(t)\n"
    "  if type(t) ~= 'table' then error('bad argument #1 to pairs (table expected)', 2) end\n"
    "  local keys, n = {}, 0\n"
    "  for k in next, t do n = n + 1; keys[n] = k; rank(k) end\n"
    "  sort(keys, before)\n"
    "  local i = 0\n"
    "  return function()\n"
    "    i = i + 1\n"
    "    local k = keys[i]\n"
    "    if k ~= nil then return k, t[k] end\n"
    "  end, t, nil\n"
    "end\n";

static int duel_random(lua_State *L)
{
    lua_Integer n = luaL_checkinteger(L, 1);
    if (n < 1 || n > RANDOM_MAX) {
        return luaL_argerror(L, 1, "must be in 1..2147483647");
    }
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_KEY);
    DetHost *host = (DetHost *)lua_touserdata(L, -1);
    lua_pop(L, 1);
    if (host == NULL) {
        return luaL_error(L, "duel.random is not available");
    }
    uint32_t value = 0u;
    RngRecStatus st = rngrec_draw_below(host->rng, host->journal, (uint32_t)n, &value);
    if (st != RNGREC_OK) {
        return luaL_error(L, "duel.random: the draw could not be recorded (no open transaction, journal full or generator exhausted)");
    }
    lua_pushinteger(L, (lua_Integer)value + 1);
    return 1;
}

static int install(lua_State *L)
{
    DetHost *host = (DetHost *)lua_touserdata(L, 1);
    DetHost *stored = (DetHost *)lua_newuserdatauv(L, sizeof *stored, 0);
    *stored = *host;
    lua_setfield(L, LUA_REGISTRYINDEX, REGISTRY_KEY);

    if (luaL_loadbuffer(L, ORDERED_PAIRS, sizeof ORDERED_PAIRS - 1u, "=determinism") != LUA_OK) {
        return lua_error(L);
    }
    lua_call(L, 0, 1);
    lua_setglobal(L, "pairs");

    lua_pushnil(L);
    lua_setglobal(L, "next");

    lua_newtable(L);
    lua_pushcfunction(L, duel_random);
    lua_setfield(L, -2, "random");
    lua_setglobal(L, "duel");
    return 0;
}

DetStatus det_install(LuaSandbox *sandbox, DuelRng *rng, Journal *journal)
{
    if (sandbox == NULL || rng == NULL || journal == NULL) {
        return DET_INVALID_ARGUMENT;
    }
    lua_State *L = luasb_host_state(sandbox);
    DetHost host = {rng, journal};
    lua_pushcfunction(L, install);
    lua_pushlightuserdata(L, &host);
    if (lua_pcall(L, 1, 0, 0) != LUA_OK) {
        lua_pop(L, 1);
        return DET_INSTALL_FAILED;
    }
    return DET_OK;
}
