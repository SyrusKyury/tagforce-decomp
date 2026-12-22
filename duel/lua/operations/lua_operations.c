#include "lua_operations.h"

#include <string.h>

#include "lauxlib.h"
#include "lua.h"
#include "lualib.h"

#define REGISTRY_KEY "tf1.operations"

typedef struct OpState {
    OpContext context;
    OpList list;
} OpState;

static OpState *state_of(lua_State *L)
{
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_KEY);
    OpState *st = (OpState *)lua_touserdata(L, -1);
    lua_pop(L, 1);
    if (st == NULL) {
        luaL_error(L, "ctx is not available");
    }
    return st;
}

static int propose(lua_State *L, OpKind kind)
{
    OpState *st = state_of(L);
    luaL_checktype(L, 1, LUA_TTABLE);       /* called as ctx:method(...) */
    /* luaL_checkinteger also converts numeric strings and integral floats. */
    if (!lua_isinteger(L, 2)) {
        return luaL_argerror(L, 2, "player must be an integer");
    }
    if (!lua_isinteger(L, 3)) {
        return luaL_argerror(L, 3, "amount must be an integer");
    }
    lua_Integer player = lua_tointeger(L, 2);
    lua_Integer amount = lua_tointeger(L, 3);
    if ((st->context.capabilities & OPCAP_LIFE_POINTS) == 0u) {
        return luaL_error(L, "this effect has no life point capability");
    }
    if (player < 0 || player >= (lua_Integer)st->context.player_count) {
        return luaL_argerror(L, 2, "no such player");
    }
    if (amount < 1 || amount > OPS_AMOUNT_MAX) {
        return luaL_argerror(L, 3, "amount must be an integer in 1..1000000");
    }
    if (st->list.count >= OPS_MAX) {
        return luaL_error(L, "too many proposed operations");
    }
    Op *op = &st->list.op[st->list.count];
    op->kind = kind;
    op->player = (uint8_t)player;
    op->amount = (int32_t)amount;
    st->list.count += 1u;
    return 0;
}

static int gain_lp(lua_State *L)
{
    return propose(L, OP_GAIN_LP);
}

static int lose_lp(lua_State *L)
{
    return propose(L, OP_LOSE_LP);
}

static int install(lua_State *L)
{
    OpState *st = (OpState *)lua_newuserdatauv(L, sizeof *st, 0);
    memset(st, 0, sizeof *st);
    lua_setfield(L, LUA_REGISTRYINDEX, REGISTRY_KEY);
    lua_newtable(L);
    lua_pushcfunction(L, gain_lp);
    lua_setfield(L, -2, "gain_lp");
    lua_pushcfunction(L, lose_lp);
    lua_setfield(L, -2, "lose_lp");
    lua_setglobal(L, "ctx");
    return 0;
}

OpsStatus ops_install(LuaSandbox *sandbox)
{
    if (sandbox == NULL) {
        return OPS_INVALID_ARGUMENT;
    }
    lua_State *L = luasb_host_state(sandbox);
    lua_pushcfunction(L, install);
    if (lua_pcall(L, 0, 0, 0) != LUA_OK) {
        lua_pop(L, 1);
        return OPS_INSTALL_FAILED;
    }
    return OPS_OK;
}

static int accept_any(struct lua_State *state, void *context)
{
    (void)state;
    (void)context;
    return 0;
}

static int bind(lua_State *L)
{
    OpState *st = state_of(L);
    const OpContext *c = (const OpContext *)lua_touserdata(L, 1);
    st->context = *c;
    st->list.count = 0u;
    lua_getglobal(L, "ctx");
    if (lua_istable(L, -1)) {
        lua_pushinteger(L, c->controller);
        lua_setfield(L, -2, "controller");
    }
    lua_pop(L, 1);
    return 0;
}

OpsStatus ops_resolve(LuaSandbox *sandbox, const OpContext *context, const char *text, size_t length,
                      uint32_t instruction_budget, OpList *out, LuaSbStatus *script_status, char *error, size_t error_size)
{
    if (script_status != NULL) {
        *script_status = LUASB_OK;
    }
    if (out != NULL) {
        out->count = 0u;
    }
    if (sandbox == NULL || context == NULL || text == NULL || out == NULL ||
        (context->player_count != 2u && context->player_count != 4u) || context->controller >= context->player_count) {
        return OPS_INVALID_ARGUMENT;
    }
    lua_State *L = luasb_host_state(sandbox);
    lua_pushcfunction(L, bind);
    lua_pushlightuserdata(L, (void *)(uintptr_t)context);
    if (lua_pcall(L, 1, 0, 0) != LUA_OK) {
        lua_pop(L, 1);
        return OPS_INSTALL_FAILED;
    }
    LuaSbStatus st = luasb_run_with(sandbox, text, length, "resolve", instruction_budget, accept_any, NULL, NULL, error, error_size);
    if (script_status != NULL) {
        *script_status = st;
    }
    if (st != LUASB_OK) {
        return OPS_SCRIPT_FAILED;
    }
    lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_KEY);
    const OpState *state = (const OpState *)lua_touserdata(L, -1);
    lua_pop(L, 1);
    if (state == NULL) {
        return OPS_INSTALL_FAILED;
    }
    *out = state->list;
    return OPS_OK;
}

OpsStatus ops_apply(const OpList *list, Journal *journal, int32_t *lp, uint8_t player_count)
{
    if (list == NULL || journal == NULL || lp == NULL || list->count > OPS_MAX || player_count == 0u || player_count > OPS_PLAYERS_MAX) {
        return OPS_INVALID_ARGUMENT;
    }
    int32_t work[OPS_PLAYERS_MAX];
    for (uint8_t p = 0u; p < player_count; p++) {
        work[p] = lp[p];
    }
    for (uint32_t i = 0u; i < list->count; i++) {
        const Op *op = &list->op[i];
        if (op->player >= player_count || op->amount < 1 || op->amount > OPS_AMOUNT_MAX ||
            (op->kind != OP_GAIN_LP && op->kind != OP_LOSE_LP)) {
            return OPS_INVALID_ARGUMENT;
        }
        if (op->kind == OP_GAIN_LP) {
            if (work[op->player] > OPS_LP_MAX - op->amount) {
                return OPS_INVALID_ARGUMENT;
            }
            work[op->player] += op->amount;
        } else {
            work[op->player] = work[op->player] > op->amount ? work[op->player] - op->amount : 0;
        }
    }
    if (journal_begin(journal) != JOURNAL_OK) {
        return OPS_JOURNAL_ERROR;
    }
    for (uint32_t i = 0u; i < list->count; i++) {
        const Op *op = &list->op[i];
        if (journal_append(journal, OPS_EVENT_KIND, op->player, (uint32_t)op->kind, (uint32_t)op->amount, NULL) != JOURNAL_OK) {
            (void)journal_discard(journal);
            return OPS_JOURNAL_ERROR;
        }
    }
    if (journal_commit(journal) != JOURNAL_OK) {
        (void)journal_discard(journal);
        return OPS_JOURNAL_ERROR;
    }
    for (uint8_t p = 0u; p < player_count; p++) {
        lp[p] = work[p];
    }
    return OPS_OK;
}
