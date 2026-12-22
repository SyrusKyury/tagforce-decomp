# Handoff W08-H

- **Work ID and status:** W08-H, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#203.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W08-H`, starting SHA `e4fb2011`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/core/summon/denied/{duel_denied.h,duel_denied.c,test_duel_denied.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** SummonAttempt: NEW -> PREVENTED before payment (SW_PRE) or ATTEMPTING -> DENIED (SW_ATTEMPT, payment stays spent) or COMPLETED (SW_DONE, proper); one terminal transition; route window kept
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 duel/core/summon/denied/run_tests.py: 5 tests pass, map (7,14)
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: prevent after pay, deny after completion, double terminal, deny before payment, bad arguments
- **Tests not run and reasons:** sanitizers, wasm, static analysis; whether TF1 offers the same windows to every route is unverified (U-W08H-1); the cards' actual movement on denial (destroy the summoned monster) is not done here; not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W08-I history
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
