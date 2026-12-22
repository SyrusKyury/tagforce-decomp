# Handoff W10-H

- **Work ID and status:** W10-H, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#227.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W10-H`, starting SHA `81dcf152`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/ai/permute/{ai_permute.h,ai_permute.c,test_ai_permute.c,deps.txt,run_tests.py,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** ai_permute_check builds observations for k permutations of the opponent hand through a caller builder, runs ai_decide and the hidden-card questions on each, reports the first permutation that differs from 0 and whether the decision or a probe answer differed
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 run_tests.py in duel/ai/permute: 7 tests PASS, mapping (2,9), gcc strict only
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: no leak (3 rotations, with and without hints); decision leak at k=2; probe leak at k=1; first difference wins; builder failure; bad args
- **Tests not run and reasons:** sanitizers; only rotations of one hand tested, not all permutations or hidden decks/face-down cards; no seeded generator involved because ai_decide draws nothing (seeded baseline chooser not covered)
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Extend the builder in the integration slice to permute decks and face-down cards when those are wired
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
