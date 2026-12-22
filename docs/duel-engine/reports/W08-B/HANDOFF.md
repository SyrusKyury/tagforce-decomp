# Handoff W08-B

- **Work ID and status:** W08-B, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#197.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W08-B`, starting SHA `a4473228`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/core/summon/ordinary/{duel_ordinary.h,duel_ordinary.c,test_duel_ordinary.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** ordinary_check/commit: turn player, main phase, once per turn, tributes by level 0/1/2 exactly, zone space after tributes; WINDOW_ORDINARY distinct from special/contact/fusion constants
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 duel/core/summon/ordinary/run_tests.py: 5 tests pass, map (4,9)
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: wrong turn, battle/end phase, second summon, wrong tribute counts, full zone, refused commit leaves state, bad input
- **Tests not run and reasons:** sanitizers, wasm, static analysis; tribute bands and once-per-turn are engineering defaults not compared with TF1 captures (U-W08B-1); set/face-down, tribute-set, flip summon and effects that allow extra normal summons are not modelled; not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W08-C special route, W08-H denied
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
