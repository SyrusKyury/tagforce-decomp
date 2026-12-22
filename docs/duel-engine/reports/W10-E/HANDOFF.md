# Handoff W10-E

- **Work ID and status:** W10-E, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#223.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W10-E`, starting SHA `20546912`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/ai/hint/{ai_hint.h,ai_hint.c,test_ai_hint.c,deps.txt,run_tests.py,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** Hints (public action index + bounded integer delta) added to the heuristic scores; only listed actions can move; whole set rejected on any bad hint; script doubles converted by ai_hint_number (no NaN/inf/fraction)
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 run_tests.py in duel/ai/hint: 8 tests PASS, mapping (4,12), gcc strict only
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: unknown/duplicate index, delta out of range, too many, NaN/inf/fraction, hidden swap, ties, NULL, refused observation
- **Tests not run and reasons:** sanitizers; the Lua side that produces the hints (ai.lua calling ai_hint_number) is not wired here; fallback to plain ranking on rejection is W10-F
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W10-F: caller falls back to ai_rank on HINT_BAD_HINT and logs it
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
