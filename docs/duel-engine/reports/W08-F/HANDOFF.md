# Handoff W08-F

- **Work ID and status:** W08-F, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#193.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W08-F`, starting SHA `c0b7bb47`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/core/summon/solver/{duel_solver.h,duel_solver.c,test_duel_solver.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** solver_solve: bounded DFS, flexible slot backtracks for constrained, distinct instances, combinations within a slot, group rules on the whole set, SOLVED/NO_SOLUTION/BUDGET_EXHAUSTED, prefix check
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 duel/core/summon/solver/run_tests.py: 6 tests pass, map (4,12)
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: T09 steal case, single card for two slots, combination with level sum, complete vs cut search, prefix dead end, determinism, bad args, >8 positions
- **Tests not run and reasons:** sanitizers, wasm, static analysis; worst-case search time not benchmarked (bounded by node budget only); substitutes and zone space freed not modelled; revalidation at commitment is a later part; not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W08-G destinations
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
