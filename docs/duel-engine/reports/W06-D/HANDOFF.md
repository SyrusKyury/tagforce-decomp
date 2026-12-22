# Handoff W06-D

- **Work ID and status:** W06-D, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#105.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W06-D`, starting SHA `1efe3f70`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/lua/deny/{lua_deny.h,lua_deny.c,test_lua_deny.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** A deny contract written as data (20 names with reason) and checked against the live sandbox; 15 escape routes (os, io, require, package.loadlib, debug, load, dofile, loadfile, string.dump, _G/_ENV, string metatable, setmetatable to _G, print, math.random) all fail; allowed libraries still work
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. run_tests.py: 5 tests PASS, map (3,7), gcc strict only, Lua built as C99 apart
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: each denied name, each escape route, allowed surface
- **Tests not run and reasons:** network: no Lua library offers sockets so there is nothing to deny (stated, not tested beyond package/io absence); native module loading beyond package.loadlib; sanitizers; clang-format
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W06-E proves the limits; W06-F onward add the card API
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
