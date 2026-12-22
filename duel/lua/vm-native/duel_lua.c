#include "duel_lua.h"

#include <stdlib.h>
#include <string.h>

#include "lauxlib.h"
#include "lua.h"
#include "lualib.h"

#define SLICE 1000

struct LuaSandbox {
    lua_State *L;
    size_t used;
    size_t limit;
    int64_t slices_left;
    int budget_hit;
};

static void *counting_alloc(void *ud, void *ptr, size_t osize, size_t nsize)
{
    LuaSandbox *sb = (LuaSandbox *)ud;
    if (ptr == NULL) {
        osize = 0;      /* for a new block osize carries a type tag, not a size */
    }
    if (nsize == 0) {
        free(ptr);
        sb->used -= osize;
        return NULL;
    }
    if (nsize > osize && sb->used + (nsize - osize) > sb->limit) {
        return NULL;
    }
    void *p = realloc(ptr, nsize);
    if (p != NULL) {
        sb->used = sb->used - osize + nsize;
    }
    return p;
}

static void budget_hook(lua_State *L, lua_Debug *ar)
{
    (void)ar;
    void *ud = NULL;
    lua_getallocf(L, &ud);
    LuaSandbox *sb = (LuaSandbox *)ud;
    if (--sb->slices_left < 0) {
        sb->budget_hit = 1;
        luaL_error(L, "instruction budget exceeded");
    }
}

static int unset_global(lua_State *L, const char *name)
{
    lua_pushnil(L);
    lua_setglobal(L, name);
    return 0;
}

static void remove_field(lua_State *L, const char *table, const char *field)
{
    lua_getglobal(L, table);
    if (lua_istable(L, -1)) {
        lua_pushnil(L);
        lua_setfield(L, -2, field);
    }
    lua_pop(L, 1);
}

static int open_surface(lua_State *L)
{
    static const luaL_Reg libs[] = {{LUA_GNAME, luaopen_base}, {LUA_STRLIBNAME, luaopen_string},
                                    {LUA_TABLIBNAME, luaopen_table}, {LUA_MATHLIBNAME, luaopen_math},
                                    {LUA_UTF8LIBNAME, luaopen_utf8}, {NULL, NULL}};
    for (const luaL_Reg *lib = libs; lib->func != NULL; lib++) {
        luaL_requiref(L, lib->name, lib->func, 1);
        lua_pop(L, 1);
    }
    static const char *const base_removed[] = {"dofile", "loadfile", "load", "print", "collectgarbage", "require"};
    for (size_t i = 0; i < sizeof base_removed / sizeof base_removed[0]; i++) {
        unset_global(L, base_removed[i]);
    }
    static const char *const math_removed[] = {"random", "randomseed", "sin", "cos", "tan", "asin", "acos", "atan", "exp",
                                               "log", "sqrt", "pow", "pi", "ldexp", "frexp", "cosh", "sinh", "tanh", "deg", "rad"};
    for (size_t i = 0; i < sizeof math_removed / sizeof math_removed[0]; i++) {
        remove_field(L, "math", math_removed[i]);
    }
    remove_field(L, "string", "dump");
    return 0;
}

LuaSandbox *luasb_open(size_t memory_limit)
{
    if (memory_limit == 0u) {
        return NULL;
    }
    LuaSandbox *sb = (LuaSandbox *)calloc(1u, sizeof *sb);
    if (sb == NULL) {
        return NULL;
    }
    sb->limit = memory_limit;
    sb->L = lua_newstate(counting_alloc, sb);
    if (sb->L == NULL) {
        free(sb);
        return NULL;
    }
    lua_pushcfunction(sb->L, open_surface);
    if (lua_pcall(sb->L, 0, 0, 0) != LUA_OK) {
        lua_close(sb->L);
        free(sb);
        return NULL;
    }
    return sb;
}

void luasb_close(LuaSandbox *sandbox)
{
    if (sandbox == NULL) {
        return;
    }
    lua_close(sandbox->L);
    free(sandbox);
}

size_t luasb_memory_used(const LuaSandbox *sandbox)
{
    return sandbox == NULL ? 0u : sandbox->used;
}

static void copy_error(lua_State *L, char *error, size_t error_size)
{
    if (error == NULL || error_size == 0u) {
        return;
    }
    const char *msg = lua_tostring(L, -1);
    if (msg == NULL) {
        msg = "error object is not a string";
    }
    size_t n = strlen(msg);
    if (n >= error_size) {
        n = error_size - 1u;
    }
    memcpy(error, msg, n);
    error[n] = '\0';
}

LuaSbStatus luasb_run_with(LuaSandbox *sandbox, const char *chunk, size_t length, const char *chunk_name,
                           uint32_t instruction_budget, LuaSbInspect inspect, void *inspect_ctx, int64_t *result,
                           char *error, size_t error_size)
{
    if (error != NULL && error_size > 0u) {
        error[0] = '\0';
    }
    if (sandbox == NULL || chunk == NULL || chunk_name == NULL || (inspect == NULL && result == NULL) || instruction_budget == 0u ||
        (error == NULL && error_size != 0u)) {
        return LUASB_INVALID_ARGUMENT;
    }
    lua_State *L = sandbox->L;
    if (length > 0u && chunk[0] == LUA_SIGNATURE[0]) {
        return LUASB_BINARY_CHUNK;
    }
    int top = lua_gettop(L);
    sandbox->budget_hit = 0;
    sandbox->slices_left = (int64_t)(instruction_budget / SLICE) + 1;
    LuaSbStatus status = LUASB_OK;
    int rc = luaL_loadbufferx(L, chunk, length, chunk_name, "t");
    if (rc == LUA_OK) {
        lua_sethook(L, budget_hook, LUA_MASKCOUNT, SLICE);
        rc = lua_pcall(L, 0, 1, 0);
        lua_sethook(L, NULL, 0, 0);
    }
    if (rc == LUA_ERRMEM) {
        status = LUASB_OUT_OF_MEMORY;
    } else if (rc != LUA_OK) {
        status = sandbox->budget_hit ? LUASB_BUDGET_EXCEEDED : LUASB_SCRIPT_ERROR;
        copy_error(L, error, error_size);
    } else if (inspect != NULL) {
        if (inspect(L, inspect_ctx) != 0) {
            status = LUASB_BAD_RESULT;
        }
    } else if (!lua_isinteger(L, -1)) {
        status = LUASB_BAD_RESULT;
    } else {
        *result = (int64_t)lua_tointeger(L, -1);
    }
    lua_settop(L, top);
    return status;
}

LuaSbStatus luasb_run(LuaSandbox *sandbox, const char *chunk, size_t length, const char *chunk_name,
                      uint32_t instruction_budget, int64_t *result, char *error, size_t error_size)
{
    return luasb_run_with(sandbox, chunk, length, chunk_name, instruction_budget, NULL, NULL, result, error, error_size);
}

int luasb_has_global(LuaSandbox *sandbox, const char *name)
{
    if (sandbox == NULL || name == NULL) {
        return 0;
    }
    int type = lua_getglobal(sandbox->L, name);
    lua_pop(sandbox->L, 1);
    return type != LUA_TNIL;
}

lua_State *luasb_host_state(LuaSandbox *sandbox)
{
    return sandbox == NULL ? NULL : sandbox->L;
}
