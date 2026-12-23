/* Included before card_script.c for the page: an error of a script leaves Lua through an exception of JavaScript (lab.js), wasm has no longjmp. */
#ifndef LUA_WASM_H
#define LUA_WASM_H
#define rand system_rand            /* as card_script.c does */
#define srand system_srand
#include <stdlib.h>
#undef rand
#undef srand
double lab_strtod(const char *s, char **end);
#define strtold lab_strtod
struct lua_State;
__attribute__((import_module("lab"), import_name("protect"))) int lab_protect(void (*f)(struct lua_State *, void *), struct lua_State *L, void *ud);
__attribute__((import_module("lab"), import_name("throw"))) void lab_throw(void);
#define LUAI_THROW(L, c) lab_throw()
#define LUAI_TRY(L, c, a) lab_protect(f, L, ud);    /* `a` is (*f)(L, ud), the one use in ldo.c; lab_call below does it */
#define luai_jmpbuf int
#endif
