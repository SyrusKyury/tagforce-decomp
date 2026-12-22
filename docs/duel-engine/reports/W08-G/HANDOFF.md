# Handoff W08-G

- **Work ID and status:** W08-G, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#195.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W08-G`, starting SHA `c6cc4aee`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/core/summon/destinations/{duel_destinations.h,duel_destinations.c,test_duel_destinations.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** destinations_apply: per-slot consume mode, owner's pile, deck top, KEEP stays, override only when permitted, atomic on a table copy
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 duel/core/summon/destinations/run_tests.py: 5 tests pass, map (2,7)
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: override without permission, full graveyard, unplaced card, duplicates, wrong count, bad owner/override
- **Tests not run and reasons:** sanitizers, wasm, static analysis; replacement effects and events for each departure not here (journal wiring later); card ownership supplied by the caller, not read from the control table; not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W08-I history
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
