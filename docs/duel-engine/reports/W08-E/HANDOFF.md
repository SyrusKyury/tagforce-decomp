# Handoff W08-E

- **Work ID and status:** W08-E, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#191.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W08-E`, starting SHA `92a1f4e5`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/core/summon/materials/{duel_materials.h,duel_materials.c,test_duel_materials.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** material_accepts: slot matcher, location mask, level range, race, ownership; group_check: same race, level sum, distinct definitions; same physical card twice rejected; invalid input is an error not a silent no
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 duel/core/summon/materials/run_tests.py: 6 tests pass, map (4,8)
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: wrong zone, bounds, empty mask, inverted range, same instance twice, group size, bad rule kind
- **Tests not run and reasons:** sanitizers, wasm, static analysis; substitutes, zone space freed by materials, hidden information and replacement rules are not here (solver W08-F, destinations W08-G); not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W08-F solver
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
