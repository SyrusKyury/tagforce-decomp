# Handoff W06-B

- **Work ID and status:** W06-B, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#89.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W06-B`, starting SHA `49f6f7b6`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** third_party/lua/{LICENSE,PIN.md,src/* (59 files, unmodified)}; duel/lua/vm-native/{duel_lua.h,duel_lua.c,test_duel_lua.c,run_tests.py,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** Lua 5.4.9 pinned by sha256 2335b6c5...b8e6 (equals lua.org listing); sandbox: counting allocator with ceiling, instruction budget by count hook, base/string/table/math(integer)/utf8 only, text chunks only, integer-only results, errors to statuses, no state shared between sandboxes
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. run_tests.py: 11 tests PASS, map (11,23), our code strict (-Werror), Lua compiled as C99 separately, no sanitizers on this host
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: memory exhaustion, runaway loop, binary chunk, load/os/io/debug absent, float result, bad args, error truncation
- **Tests not run and reasons:** wasm32 build (W06-C), sanitizers, clang-format, static analysis; pcall inside a script can catch the budget error once but the hook keeps firing; coroutine library absent on purpose; files of unused libraries (os, io, package, debug, coroutine) are compiled but never opened
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W06-C builds the same files for wasm32 and compares the result
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
