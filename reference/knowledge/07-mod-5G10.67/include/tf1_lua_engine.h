#ifndef TF1_LUA_ENGINE_H
#define TF1_LUA_ENGINE_H
#include <stdint.h>

/* Lua VM is owned by the plugin worker thread. Native duel callbacks only
 * exchange immutable snapshots and action descriptions through a bounded mailbox.
 * No Lua interpreter calls are permitted from the game thread. */
#define TF1_LUA_BRIDGE_VERSION 1u
#define TF1_LUA_MAX_SCRIPT_BYTES (16u * 1024u)
#define TF1_LUA_MEMORY_BUDGET (1024u * 1024u)
#define TF1_LUA_MAX_CARDS 24u

int tf1_lua_start(void);          /* 1 already active, 0 newly started, negative on failure */
void tf1_lua_duel_begin(uint32_t text_addr);
void tf1_lua_duel_end(void);
/* Testable C -> Lua bridge, observer only; not wired to native summon events.
 * Returns 1 if script requests the (future) optional action, 0 otherwise,
 * negatives for invalid input/script error. No game changes are performed. */
int tf1_lua_observe_fusion(uint16_t card_id, unsigned controller);
int tf1_lua_load_card(uint16_t card_id, const char *path); /* 1 loaded, 0 missing, negative invalid/error */
void tf1_lua_stop(void);
#ifdef TF1_LUA_NATIVE_V2
/* Per-original-card errors during startup scan; duplicates and missing
 * effect.lua are not silently treated as successful overrides. */
typedef struct Tf1LuaOriginalScanError {
    uint16_t card_id;
    int status;
} Tf1LuaOriginalScanError;
unsigned tf1_lua_original_scan_error_count(void);
const Tf1LuaOriginalScanError *tf1_lua_original_scan_error_at(unsigned index);
#include "tf1_lua_native.h"
#endif
unsigned tf1_lua_loaded_count(void);
unsigned tf1_lua_duel_generation(void);
#ifdef TF1_LUA_MINIMAL_TEST
/* Native callback accessors: read-only scalar plan; no Lua VM access. */
int tf1_lua_minimal_ready(void);
unsigned tf1_lua_minimal_lp_amount(void);
#endif
#endif
