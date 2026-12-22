# Handoff W08-C

- **Work ID and status:** W08-C, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#199.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W08-C`, starting SHA `e8bf4ad1`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/core/summon/special/{duel_special.h,duel_special.c,test_duel_special.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** special_check: PROC_SPECIAL and PROC_CONTACT, own turn and main phase, exact material count, contact materials all on own field, zone space with leaving materials, WINDOW_SPECIAL/WINDOW_CONTACT, no per-turn flag
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 duel/core/summon/special/run_tests.py: 5 tests pass, map (1,5)
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: contact with hand material, no space, other methods, wrong count, turn/phase, bad input
- **Tests not run and reasons:** sanitizers, wasm, static analysis; main-phase-only and no cap are engineering defaults (U-W08C-1); card-specific usage limits and responses in the window not modelled; not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W08-D fusion, W08-H denied
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
