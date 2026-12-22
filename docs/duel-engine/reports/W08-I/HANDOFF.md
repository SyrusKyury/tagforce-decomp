# Handoff W08-I

- **Work ID and status:** W08-I, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#205.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W08-I`, starting SHA `0d04a4cb`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/core/summon/history/{duel_history.h,duel_history.c,test_duel_history.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** history_record from a terminal SummonAttempt: route, origin, responsible effect, completed, proper; journal event kind 2 with packed fact; revival only after a proper summon in the same incarnation; prevented attempts record nothing
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 duel/core/summon/history/run_tests.py: 6 tests pass, map (4,12)
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: direct vs effect-driven, negated summon not proper, direct transfer no record, new incarnation, refusals leave history and journal unchanged, no open transaction, full history
- **Tests not run and reasons:** sanitizers, wasm, static analysis; material destinations are not stored in the record (W08-G receipts are separate); journal event kind 2 is an engineering allocation (U-W08I-1); not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** wire route checks, solver, destinations and history into one summon flow
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
