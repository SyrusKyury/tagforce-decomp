# Handoff W14-E

- **Work ID and status:** W14-E, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#158.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W14-E`, starting SHA `73868178`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/release/save-recovery/{save_recovery.h,save_recovery.c,test_save_recovery.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** save_recover removes a stale .tmp, restores the main file or reports NONE or CORRUPT, never half loads; the exercise injects a crash at each of the 3 storage operations of a save with torn writes of 0, 1, 40, 200 and 100000 bytes: recovery always restores the old save (25 cases) and a finished save restores the new one
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 duel/release/save-recovery/run_tests.py: 5 tests pass, map (1,5)
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: crash at write, read-back and replace with torn data, interrupted first save, flipped byte, halved and empty file, undeletable stale file, bad arguments
- **Tests not run and reasons:** sanitizers, wasm, static analysis; the exercise runs on an in-memory disk that models rename as atomic, so it does not prove the behavior of a real file system or of Windows (stdio replace there is remove-then-rename, U-W05E-1); power loss without fsync is not modelled; not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** On a real disk repeat the exercise with a process killed at random points (a small harness around the stdio store)
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
