# Handoff W03-J

- **Work ID and status:** W03-J, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#114.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W03-J`, starting SHA `961d1f3c`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/core/state/stale/{duel_stale.h,duel_stale.c,test_duel_stale.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** Removing a card and returning it to the SAME slot gives a new incarnation; a reference held before is refused (STALE_REFERENCE_OLD) while slot, instance and definition are unchanged; moving to another zone does the same; failures restore registry and zones exactly (copies compared with memcmp)
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. run_tests.py: 7 tests PASS, map (2,8), gcc strict only
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: same slot, other zone, wrong slot, unknown instance, zero/null, taken slot, unplaced card
- **Tests not run and reasons:** Integration with decision validation (W03-I) beyond the shared ids; delayed-effect resolution in the rules layer; sanitizers; the restore copies are large (about 300 KB of tables) and acceptable for a demonstration but not for a hot path
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W03-G/H snapshots and views build on the incarnation idea
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
