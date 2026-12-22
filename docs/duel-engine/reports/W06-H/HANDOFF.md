# Handoff W06-H

- **Work ID and status:** W06-H, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#130.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W06-H`, starting SHA `c8f46dc4`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/lua/queries/{lua_queries.h,lua_queries.c,test_lua_queries.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** Global View (count, cards, at, locate) reads a sandbox-owned copy of a masked view; hidden cards are counted but never named (at returns 0, cards omits, locate cannot find); queries are pure and repeatable; the host's view array is untouched; reinstall replaces the copy
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 duel/lua/queries/run_tests.py: 6 tests pass, map (10,17)
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: bad player, zone name, argument type, null/oversize install, tiny memory
- **Tests not run and reasons:** sanitizers, wasm, static analysis; guards (W06-K) and determinism are not installed together with queries in one test; not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Install a fresh view per script run at integration, with malg_install, det_install and register
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
