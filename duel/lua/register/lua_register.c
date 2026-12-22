#include "lua_register.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "lauxlib.h"
#include "lua.h"

/* The Lua side: constructors that check their table and return a fresh, tagged copy. Written so that unknown keys are
 * reported in sorted order (the first one by byte order), never in table order. */
static const char PRELUDE[] =
    "local type, error, next, sort, concat, rawset, setmetatable = type, error, next, table.sort, table.concat, rawset, setmetatable\n"
    "local EVENTS = {normal_summon=1, flip_summon=1, special_summon=1, destroyed=1, sent_to_graveyard=1, attack_declared=1,\n"
    "                phase_start=1, phase_end=1}\n"
    "local SUBJECTLESS = {phase_start=1, phase_end=1}\n"
    "local SCOPES = {self=1, other=1, any=1}\n"
    "local ZONES = {field=1, hand=1, graveyard=1}\n"
    "local function check_keys(t, allowed, what)\n"
    "  if type(t) ~= 'table' then error(what .. ': expected a table', 3) end\n"
    "  local bad = {}\n"
    "  for k in next, t do\n"
    "    if type(k) ~= 'string' or not allowed[k] then bad[#bad + 1] = type(k) == 'string' and k or ('<' .. type(k) .. ' key>') end\n"
    "  end\n"
    "  if #bad > 0 then sort(bad) error(what .. ': unknown field ' .. bad[1], 3) end\n"
    "end\n"
    "local function member(t, key, set, what, default)\n"
    "  local v = t[key]\n"
    "  if v == nil then return default end\n"
    "  if type(v) ~= 'string' or not set[v] then error(what .. ': bad ' .. key, 3) end\n"
    "  return v\n"
    "end\n"
    "local function fn(t, key, what, required)\n"
    "  local v = t[key]\n"
    "  if v == nil then if required then error(what .. ': missing ' .. key, 3) end return nil end\n"
    "  if type(v) ~= 'function' then error(what .. ': ' .. key .. ' must be a function', 3) end\n"
    "  return v\n"
    "end\n"
    "Event = setmetatable({}, {__index = function(_, k) error('Event: unknown event ' .. tostring(k), 2) end,\n"
    "                          __newindex = function() error('Event is read only', 2) end})\n"
    "for name in next, EVENTS do rawset(Event, name, name) end\n"
    "local function unsupported(family)\n"
    "  return function() error('Effect.' .. family .. ': unsupported family', 2) end\n"
    "end\n"
    "Effect = {\n"
    "  trigger = function(t)\n"
    "    check_keys(t, {on=1, observe=1, zone=1, condition=1, resolve=1}, 'Effect.trigger')\n"
    "    local on = member(t, 'on', EVENTS, 'Effect.trigger', nil)\n"
    "    if on == nil then error('Effect.trigger: missing on', 2) end\n"
    "    local observe = member(t, 'observe', SCOPES, 'Effect.trigger', 'self')\n"
    "    if SUBJECTLESS[on] and t.observe ~= nil then error('Effect.trigger: observe is not allowed on ' .. on, 2) end\n"
    "    if SUBJECTLESS[on] then observe = nil end\n"
    "    local zone = member(t, 'zone', ZONES, 'Effect.trigger', 'field')\n"
    "    return {family = 'trigger', on = on, observe = observe, zone = zone,\n"
    "            condition = fn(t, 'condition', 'Effect.trigger', false), resolve = fn(t, 'resolve', 'Effect.trigger', true)}\n"
    "  end,\n"
    "  ignition = function(t)\n"
    "    check_keys(t, {zone=1, condition=1, resolve=1}, 'Effect.ignition')\n"
    "    local zone = member(t, 'zone', ZONES, 'Effect.ignition', 'field')\n"
    "    return {family = 'ignition', zone = zone,\n"
    "            condition = fn(t, 'condition', 'Effect.ignition', false), resolve = fn(t, 'resolve', 'Effect.ignition', true)}\n"
    "  end,\n"
    "  continuous = unsupported('continuous'), quick = unsupported('quick'), activate = unsupported('activate'),\n"
    "  replacement = unsupported('replacement'), restriction = unsupported('restriction'), rule = unsupported('rule'),\n"
    "}\n";

typedef struct Reader {
    RegDescriptor *out;
    char problem[96];
} Reader;

static int field_string(lua_State *L, const char *key, char *buf, size_t size)
{
    lua_getfield(L, -1, key);
    int ok = lua_type(L, -1) == LUA_TSTRING;
    if (ok) {
        /* Lua strings carry a length. Never compare a truncated prefix as a complete enum name. */
        size_t length = 0u;
        const char *value = lua_tolstring(L, -1, &length);
        ok = length < size && memchr(value, '\0', length) == NULL;
        if (ok) {
            memcpy(buf, value, length + 1u);
        }
    }
    lua_pop(L, 1);
    return ok;
}

static int has_function(lua_State *L, const char *key)
{
    lua_getfield(L, -1, key);
    int is = lua_isfunction(L, -1);
    lua_pop(L, 1);
    return is;
}

static int refuse(Reader *r, const char *why)
{
    snprintf(r->problem, sizeof r->problem, "%s", why);
    return 1;
}

static const struct { const char *name; RegEvent value; } EVENT_NAMES[] = {
    {"normal_summon", REG_EVENT_NORMAL_SUMMON}, {"flip_summon", REG_EVENT_FLIP_SUMMON},
    {"special_summon", REG_EVENT_SPECIAL_SUMMON}, {"destroyed", REG_EVENT_DESTROYED},
    {"sent_to_graveyard", REG_EVENT_SENT_TO_GRAVEYARD}, {"attack_declared", REG_EVENT_ATTACK_DECLARED},
    {"phase_start", REG_EVENT_PHASE_START}, {"phase_end", REG_EVENT_PHASE_END}};

static int read_descriptor(lua_State *L, void *context)
{
    Reader *r = (Reader *)context;
    char text[40];
    if (!lua_istable(L, -1)) {
        return refuse(r, "the file must return a descriptor table");
    }
    if (!field_string(L, "family", text, sizeof text)) {
        return refuse(r, "the descriptor has no family (build it with Effect.*)");
    }
    if (strcmp(text, "trigger") == 0) {
        r->out->family = REG_FAMILY_TRIGGER;
    } else if (strcmp(text, "ignition") == 0) {
        r->out->family = REG_FAMILY_IGNITION;
    } else {
        return refuse(r, "unknown family in descriptor");
    }
    r->out->event = REG_EVENT_NONE;
    if (r->out->family == REG_FAMILY_TRIGGER) {
        if (!field_string(L, "on", text, sizeof text)) {
            return refuse(r, "trigger without an event");
        }
        for (size_t i = 0; i < sizeof EVENT_NAMES / sizeof EVENT_NAMES[0]; i++) {
            if (strcmp(text, EVENT_NAMES[i].name) == 0) {
                r->out->event = EVENT_NAMES[i].value;
            }
        }
        if (r->out->event == REG_EVENT_NONE) {
            return refuse(r, "unknown event in descriptor");
        }
        char scope[16];
        r->out->scope = REG_SCOPE_SELF;
        lua_getfield(L, -1, "observe");
        int has_observe = !lua_isnil(L, -1);
        lua_pop(L, 1);
        if (has_observe) {
            if (r->out->event == REG_EVENT_PHASE_START || r->out->event == REG_EVENT_PHASE_END) {
                return refuse(r, "observe is not allowed on an event without a subject");
            }
            if (!field_string(L, "observe", scope, sizeof scope)) {
                return refuse(r, "observe must be text");
            }
            if (strcmp(scope, "self") == 0) {
                r->out->scope = REG_SCOPE_SELF;
            } else if (strcmp(scope, "other") == 0) {
                r->out->scope = REG_SCOPE_OTHER;
            } else if (strcmp(scope, "any") == 0) {
                r->out->scope = REG_SCOPE_ANY;
            } else {
                return refuse(r, "unknown observe scope");
            }
        }
    } else {
        r->out->scope = REG_SCOPE_SELF;
    }
    char zone[16];
    r->out->zone = REG_ZONE_FIELD;
    lua_getfield(L, -1, "zone");
    int has_zone = !lua_isnil(L, -1);
    lua_pop(L, 1);
    if (has_zone) {
        if (!field_string(L, "zone", zone, sizeof zone)) {
            return refuse(r, "zone must be text");
        }
        if (strcmp(zone, "field") == 0) {
            r->out->zone = REG_ZONE_FIELD;
        } else if (strcmp(zone, "hand") == 0) {
            r->out->zone = REG_ZONE_HAND;
        } else if (strcmp(zone, "graveyard") == 0) {
            r->out->zone = REG_ZONE_GRAVEYARD;
        } else {
            return refuse(r, "unknown zone");
        }
    }
    r->out->has_condition = (uint8_t)has_function(L, "condition");
    r->out->has_resolve = (uint8_t)has_function(L, "resolve");
    if (!r->out->has_resolve) {
        return refuse(r, "the descriptor has no resolve function");
    }
    return 0;
}

static void put_error(char *error, size_t size, const char *text)
{
    if (error != NULL && size > 0u) {
        snprintf(error, size, "%s", text);
    }
}

void reg_table_init(RegTable *table)
{
    if (table != NULL) {
        table->count = 0u;
    }
}

int reg_stem_valid(const char *stem)
{
    if (stem == NULL || !islower((unsigned char)stem[0])) {
        return 0;
    }
    size_t n = strlen(stem);
    if (n >= REG_STEM_MAX) {
        return 0;
    }
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)stem[i];
        if (!(islower(c) || isdigit(c) || c == '-')) {
            return 0;
        }
    }
    return 1;
}

RegStatus reg_install(LuaSandbox *sandbox)
{
    if (sandbox == NULL) {
        return REG_INVALID_ARGUMENT;
    }
    int64_t ignored = 0;
    char err[128];
    char chunk[sizeof PRELUDE + 16];
    int n = snprintf(chunk, sizeof chunk, "%s\nreturn 0\n", PRELUDE);
    if (n < 0 || (size_t)n >= sizeof chunk) {
        return REG_INSTALL_FAILED;
    }
    LuaSbStatus st = luasb_run(sandbox, chunk, (size_t)n, "=register-prelude", 1000000u, &ignored, err, sizeof err);
    return st == LUASB_OK ? REG_OK : REG_INSTALL_FAILED;
}

const RegDescriptor *reg_find(const RegTable *table, const char *stem)
{
    if (table == NULL || stem == NULL) {
        return NULL;
    }
    for (uint32_t i = 0u; i < table->count; i++) {
        if (strcmp(table->entry[i].stem, stem) == 0) {
            return &table->entry[i];
        }
    }
    return NULL;
}

RegStatus reg_load(LuaSandbox *sandbox, RegTable *table, const char *stem, const char *text, size_t length,
                   uint32_t instruction_budget, char *error, size_t error_size)
{
    put_error(error, error_size, "");
    if (sandbox == NULL || table == NULL || text == NULL || !reg_stem_valid(stem)) {
        put_error(error, error_size, "bad argument or file-name stem");
        return REG_INVALID_ARGUMENT;
    }
    if (reg_find(table, stem) != NULL) {
        put_error(error, error_size, "an effect with this stem is already registered");
        return REG_DUPLICATE_STEM;
    }
    if (table->count >= REG_MAX_EFFECTS) {
        put_error(error, error_size, "too many effects for one card");
        return REG_TABLE_FULL;
    }
    RegDescriptor d;
    memset(&d, 0, sizeof d);
    Reader reader = {&d, ""};
    char lua_error[160] = "";
    LuaSbStatus st = luasb_run_with(sandbox, text, length, stem, instruction_budget, read_descriptor, &reader, NULL, lua_error,
                                    sizeof lua_error);
    if (st != LUASB_OK) {
        put_error(error, error_size, st == LUASB_BAD_RESULT ? reader.problem : lua_error[0] ? lua_error : "the script did not finish");
        return REG_SCRIPT_REJECTED;
    }
    snprintf(d.stem, sizeof d.stem, "%s", stem);
    table->entry[table->count] = d;
    table->count += 1u;
    return REG_OK;
}
