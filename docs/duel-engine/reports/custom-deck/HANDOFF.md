# Handoff custom-deck

- **Work ID and status:** custom-deck, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#298.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/custom-deck`, starting SHA `67f038d2`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/bridge/local (LocalConfig.catalog/deck + test), duel/bridge/custom (duel_custom.c/.h, export_table.py, tests, csvs), duel/release/browser-solo (custom run in wasm, page with custom modes, custom_table.txt, expected_custom.txt)
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** Cards of a content root (via the scan, stats only) can be played in a solo or Tag duel natively and in wasm, from a text table; a deck/catalog can be injected into the local driver without changing the default behavior.
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. bridge/local run_tests (19,22); solo and tag run_tests pass; bridge/custom run_tests (6,13) and unittest export_table 6 OK; browser-solo run_tests (4,11); check_solo.py: native equals the golden files, node wasm byte-identical to native for solo, Tag, custom 2 seats and custom 4 seats; headless Firefox rendered '#custom4' with 'duel completed' and the same digest as native (string passed through ccall).
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: Malformed table (junk, ranges, overflow, too many, empty) names the line; custom catalog identity follows the numbers; bad arguments refused; high-level (tribute) deck ends by turn limit; deck without catalog refused.
- **Tests not run and reasons:** Card effects/scripts are NOT run (no effect layer in the board driver); levels above 4 are never summoned (no tribute offered); spells/traps of custom cards unsupported; sanitizers; Windows/macOS comparison of this transcript; the whole content root is not read in wasm (the table is exported by Python and pasted).
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Run card effects: bind a card's Lua effect to the board's effect hooks (CardCatalog.hooks), starting with one trigger effect; and let the page read a card folder directly.
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
