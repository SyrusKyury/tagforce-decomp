# Decision record: the embedded Lua VM (W06-A)

Status: proposed by the agent that wrote it, accepted by maintainer delegation (see the handoff). Date: 2026-12-22.
Scope: which Lua is embedded, under which licence, how its source is vendored, and where the boundary between the VM and
the duel core lies. It does NOT build or run anything; W06-B (native) and W06-C (wasm32) do that and may amend this
record with evidence.

## 1. Decision

| Question | Decision |
|---|---|
| Language version | **Lua 5.4**, the latest 5.4 patch release at the time of vendoring. The specification fixes the family (`LUA-API-SPECIFICATION.md`: "Evaluate embedded Lua 5.4"). Lua 5.5 and LuaJIT are out of scope: LuaJIT cannot target wasm32 in the browser, and 5.5 has no test evidence here. |
| Source | The official tarball from lua.org, **unmodified**, pinned by version AND SHA-256 recorded in `third_party/lua/PIN.md` when W06-B vendors it. A hash is written only after the file was downloaded and checked; none is written here. |
| Licence | MIT. Compatible with this repository's GPL-3.0 (the combined work is GPL-3.0; the Lua files keep their own notice). The licence text ships with the vendored source and in the release notice. |
| Which files | The core and the libraries we allow (section 3). `lua.c` and `luac.c` (the stand-alone interpreter and compiler) are NOT vendored. |
| Patches | None by default. If a patch is ever needed it is a separate numbered file under `third_party/lua/patches/`, applied at build time, with the reason and the upstream status. The vendored files are never edited in place, so an upgrade is a diff of two tarballs. |
| One VM per duel | One `lua_State` per duel, created and destroyed with it. No state is shared across duels or threads. Threaded web builds therefore need no locking inside the VM. |

## 2. Why embed instead of writing a language

The effects of cards need a small, well known, sandboxable language that is easy to read for card authors. Lua 5.4 is
~30 KLOC of portable C, has a stable C API, a permissive licence and a decade of embedding practice. Writing our own
interpreter would cost more than it saves and would invent a language nobody knows.

## 3. The boundary: what a script may touch

Determinism and safety decide this table. A library function is allowed only if its result depends on the arguments and
on the VM state alone.

| Area | Allowed | Not loaded or removed | Reason |
|---|---|---|---|
| base | `assert error ipairs next pairs pcall xpcall select tonumber tostring type rawequal rawget rawset rawlen setmetatable getmetatable` | `dofile loadfile load loadstring print collectgarbage require` | no file access; no code loading from strings or bytecode; no host output; collection must not be script-controlled |
| `string` | `byte char find format len lower match rep sub upper gmatch gsub reverse` | `string.dump`, `%a` in `format` | bytecode dump; hex floats |
| `table` | `concat insert move remove sort unpack pack` | none | `sort` with an inconsistent comparator must not crash: the C code of 5.4 raises "invalid order function", which is an ordinary script error |
| `math` | integer functions, `abs max min floor ceil fmod tointeger type huge maxinteger mininteger` | `random randomseed` and the floating functions (`sin cos exp log sqrt pi`) | randomness comes only from the duel RNG through a host function (W05); floating point may differ between platforms |
| `utf8` | all | none | pure |
| `io os package debug coroutine` | none | all | host access, clocks, loaders, introspection; coroutines are excluded until a part needs them and proves the yield rules |

Further rules, enforced by the host and tested in W06 parts:

1. **No bytecode.** The loader uses text mode only (`luaL_loadbufferx(..., "t")`); precompiled chunks are refused.
2. **Instruction budget.** `lua_sethook` with a count hook raises an error when a script call exceeds its budget. A
   runaway loop becomes a diagnostic, not a hang.
3. **Memory ceiling.** The state is created with `lua_newstate` and a custom allocator that counts bytes and refuses
   past a limit. The VM never calls `malloc` itself. Allocation failure becomes a Lua error, never an abort.
4. **Numbers across the boundary.** Only 64-bit integers and strings cross into the duel core. A float result from a
   script is a script error. This keeps traces canonical (`trace/values`: no floating point).
5. **Table iteration order.** `pairs` over a table with non-integer keys is not ordered by contract. Descriptors use
   array tables or sorted-key helpers supplied by the host; the Lua API specification names them.
6. **Errors.** `pcall` stays available inside scripts; the host calls scripts only through `lua_pcall` with a message
   handler, and converts every error into a `Diagnostic` (`content/errors`). A script error never longjmps through C
   code of the core.
7. **No `lua_State` outside `duel/lua`.** The duel core, the bridge and the trace layer never see a `lua_State*`. The C API
   header (W12-B) has no Lua types.

## 4. Build notes and known risks (to be settled by W06-B and W06-C)

- **C standard.** Lua 5.4 builds as C99 (it also builds as C11). The core of this project is C17; the VM is a separate
  translation unit compiled with its own flags, and the strict warning set (`-Werror` etc.) does NOT apply to
  vendored files, only to our code.
- **Error handling.** Lua uses `setjmp`/`longjmp` by default. For wasm32 under Emscripten this needs the matching
  exception model (`-fwasm-exceptions` or Emscripten's SJLJ support). **Risk: not tested.** W06-C must run the same
  script natively and in the browser and compare the trace hash; it records which model worked.
- **Threads.** The threaded web build shares memory. Because each duel owns its own state and allocator, no VM data is
  shared; W06-C confirms with a two-duel run.
- **Size.** The core plus the allowed libraries is on the order of a few hundred KB of wasm; W06-C records the real
  number. An unmeasured size is not a requirement.
- **Locale.** `os.setlocale` is absent, but `string.format` and `tonumber` call `strtod`/`snprintf`; builds define
  `lua_getlocaledecpoint()` as `'.'` so a host locale cannot change number parsing.

## 5. Alternatives considered

| Option | Why not |
|---|---|
| Lua 5.1 or LuaJIT | LuaJIT does not run on wasm32; 5.1 lacks 64-bit integers, which the duel needs for exact values |
| A smaller VM (Wren, mruby, QuickJS) | Not specified; fewer card-authoring examples; no reason to deviate from the specification |
| Own expression language | Cost and an unfamiliar language; effects need loops and tables |
| Lua 5.5 | No evidence in this project; revisit after W06 closes |

## 6. What this record does not decide

- The Lua API surface for cards (`LUA-API-SPECIFICATION.md` owns it).
- The exact patch version and hash (W06-B, after a verified download).
- Coroutines for multi-step effects (W06 later parts).
- Whether to ship a precompiled form of scripts: not planned; bytecode is refused (rule 1).

## 7. Evidence status

Observed: the specification text fixing Lua 5.4 and the rule that Lua is only a validated-command producer.
Inferred: the build risks in section 4 from the known behavior of Lua 5.4 and Emscripten; none was run here.
Unknown: the final patch version, wasm size, and which SJLJ model works.
