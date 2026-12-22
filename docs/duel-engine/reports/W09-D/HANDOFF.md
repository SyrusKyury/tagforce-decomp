# Handoff W09-D

- **Work ID and status:** W09-D, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#207.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W09-D`, starting SHA `2569be20`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/core/rules/windows/{duel_windows.h,duel_windows.c,test_duel_windows.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** trig_event queues matching triggers once per event by kind and cause set (all/none); trig_open_window hands out the queue in arrival order with groups and empties it; later work waits for the next window; T11 cost vs effect discard
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 duel/core/rules/windows/run_tests.py: 6 tests pass, map (5,12)
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: cost vs effect discard, two-cause trigger, new work after open, groups, full queue, small buffer, invalid definitions/events
- **Tests not run and reasons:** sanitizers, wasm, static analysis; which windows TF1 opens after which events is unverified (U-W09D-1), the caller decides when to open; ordering choices per side are W09-E; destination-specific payment rejection belongs with replacements (W09-G); not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W09-E order choice per side
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
