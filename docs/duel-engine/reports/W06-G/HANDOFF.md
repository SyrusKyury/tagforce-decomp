# Handoff W06-G

- **Work ID and status:** W06-G, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#121.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W06-G`, starting SHA `fd678644`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/lua/register/{lua_register.h,lua_register.c,test_lua_register.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}; duel/lua/vm-native/{duel_lua.h,duel_lua.c,test_duel_lua.c,function-tests.csv,inventory.csv} (additive: luasb_run_with)
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** Effect.trigger and Effect.ignition (Lua prelude) build and validate a descriptor, Event has the fixed event names; the host reads the returned table into a RegDescriptor and re-validates it so a hand-made table cannot skip checks; stems unique per card with the file-name grammar; table limit 16; other families refused as unsupported; keys reported in sorted order; no registration by side effect; instruction budget applies
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. register run_tests.py: 10 tests PASS, map (10,20); vm-native (13,25), budget (5,14), determinism (3,10), deny (3,7), fault (2,12) all still pass after merging main; gcc strict only
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: 20 invalid descriptors with the first problem, 9 hand-made tables, duplicates, limits, stems, endless file, nulls, tiny sandbox
- **Tests not run and reasons:** Only trigger and ignition exist; continuous/quick/activate/replacement/restriction/rule are refused; condition/resolve are recorded as present but not yet bound to a callable handle (later parts); the sandbox is shared by the files of a card so a script could reassign the Effect global for later files (use one fresh sandbox per file at integration); event-time instance vs incarnation checks belong to execution; wasm run; sanitizers
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W06-H queries and W06-I operations extend the descriptor
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
