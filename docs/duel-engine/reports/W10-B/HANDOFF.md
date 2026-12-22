# Handoff W10-B

- **Work ID and status:** W10-B, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#142.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W10-B`, starting SHA `53321ac8`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/ai/baseline/{ai_baseline.h,ai_baseline.c,test_ai_baseline.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** ai_choose_first and ai_choose_seeded return only an index of the given LegalList, never the decline unless it is the only action; the seeded variant uses the AI's own generator (the duel generator is untouched), is reproducible, and takes no draw for a single option; a generator failure chooses nothing
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 duel/ai/baseline/run_tests.py: 5 tests pass, map (3,8)
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: decline only, single action, 300 seeded picks cover every action, exhausted generator, empty/oversized list, null arguments
- **Tests not run and reasons:** sanitizers, wasm, static analysis; not yet wired to duel_submit (needs real rules); not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W10-D: build the AI observation from the viewer's view and run this chooser on it
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
