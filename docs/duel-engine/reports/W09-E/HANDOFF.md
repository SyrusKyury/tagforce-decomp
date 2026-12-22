# Handoff W09-E

- **Work ID and status:** W09-E, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#209.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W09-E`, starting SHA `310b830d`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/core/rules/simultaneous/{duel_order.h,duel_order.c,test_duel_order.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** OrderPlan: one group split into 4 segments (turn player mandatory, other mandatory, turn player optional, other optional); each side orders its own by a validated permutation; choices logged; order_finish needs all decided; default is explicit arrival order
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 duel/core/rules/simultaneous/run_tests.py: 5 tests pass, map (6,16)
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: T12 two per side, single triggers need no choice, other group ignored, duplicate/out-of-range permutation, decided segment immutable, undecided refused, bounds
- **Tests not run and reasons:** sanitizers, wasm, static analysis; the priority sequence is the modern default and unverified for TF1 (U-W09E-1); sequential events are separate windows, tested in W09-D; comparison with TF1 captures is W09-J; not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W09-G replacements
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
