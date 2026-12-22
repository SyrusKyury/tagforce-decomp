# Handoff W06-F

- **Work ID and status:** W06-F, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#118.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W06-F`, starting SHA `88c79e22`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/lua/determinism/{lua_determinism.h,lua_determinism.c,test_lua_determinism.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}; duel/lua/vm-native/{duel_lua.h,duel_lua.c,test_duel_lua.c,function-tests.csv,inventory.csv} (additive: luasb_host_state)
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** pairs replaced by an ordered version (ints ascending, then strings by byte order; float, boolean, table, function keys and __pairs ignored), next removed; duel.random(n) = 1..n through rngrec_draw_below so every draw is journaled; refused outside a journal transaction; math.random stays absent; same seed gives same values; rollback plus seek redraws the same
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. determinism run_tests.py: 9 tests PASS, map (3,10); vm-native run_tests.py: 11 tests PASS, map (12,24); gcc strict only
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: unordered key types, bad bounds, no transaction, tiny memory at install, next/metamethod, replay equality
- **Tests not run and reasons:** String ordering uses Lua's < which relies on the C collation: the host must stay in the C locale (documented, not enforced); sort cost is O(n log n) per pairs call; wasm run; sanitizers
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W06-G registration; W06-K malicious fixtures
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
