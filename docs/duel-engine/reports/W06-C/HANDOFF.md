# Handoff W06-C

- **Work ID and status:** W06-C, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#91.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W06-C`, starting SHA `d43089dd`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/lua/vm-wasm/{scripts_main.c,check_wasm.py,expected_output.txt}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** The same pinned Lua 5.4.9 sources and sandbox build for wasm32 with emsdk and give byte-identical results to the native run; both exception models work
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. check_wasm.py: native equals the golden file; emscripten (default setjmp/longjmp) output IDENTICAL; wasm exceptions (-fwasm-exceptions) output IDENTICAL; 18 scripts: integer arithmetic and wraparound, strings, utf8, sort, recursion, pcall, syntax and runtime errors, budget, memory ceiling, float refusal, absent load/os
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: budget exceeded, memory exhausted, syntax/runtime errors, float result, removed globals
- **Tests not run and reasons:** Ran under node, NOT in a browser; threaded web build not tested; wasm size not measured; sanitizers; clang-format
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Integrating the VM into the browser build of the port; then W06 later parts
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
