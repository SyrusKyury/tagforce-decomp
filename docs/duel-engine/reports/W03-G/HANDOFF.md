# Handoff W03-G

- **Work ID and status:** W03-G, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#219.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W03-G`, starting SHA `a89139d4`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/core/state/snapshots/{duel_snapshots.h,duel_snapshots.c,test_duel_snapshots.c,deps.txt,run_tests.py,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** snap_take gives location always, identity and printed/effective data only when the viewer may read (zone rule + face-down owner only); LKI keeps the card as it left with its visibility, exact incarnation, newest record, bounded store
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 run_tests.py in duel/core/state/snapshots: 8 tests PASS, mapping (7,23), gcc strict only
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: face-down opponent, hand, deck, other incarnation, full store, bad args/viewer, unplaced
- **Tests not run and reasons:** sanitizers; LKI retention rule of the original game unverified (U-W03G-1); face_up and effective data supplied by caller, not yet wired to status layer
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Wire snap_take to status_effective once the rules layer owns face-up state
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
