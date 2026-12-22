# Handoff W09-G

- **Work ID and status:** W09-G, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#211.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W09-G`, starting SHA `9bc6cf1d`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/core/rules/replacements/{duel_replace.h,duel_replace.c,test_duel_replace.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** repl_resolve: redirect by owner, destination and cause set; each replacement at most once per move (cycles end); several applicable -> owner choice via picks, never by key; repl_payment_possible explores legal pick sequences
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 duel/core/rules/replacements/run_tests.py: 6 tests pass, map (7,14)
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: other owner/destination/cause, round-trip cycle, two candidates, bad pick, impossible and possible payment, invalid definitions, full table
- **Tests not run and reasons:** sanitizers, wasm, static analysis; replacements are mandatory once applicable (no 'may' replacements); ordering between players and instead-versus-also unverified (U-W09G-1); integration with the zone move (W08-G destinations) not wired; not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W09-H damage
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
