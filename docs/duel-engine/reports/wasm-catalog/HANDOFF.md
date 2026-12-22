# Handoff wasm-catalog

- **Work ID and status:** wasm-catalog, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#300.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/wasm-catalog`, starting SHA `28b09efc`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/release/browser-solo: solo_web_run_catalog (+ wasm/solo_main.c tf1_catalog_run/file mode), tests, sample.tfcards (compiled from duel/catalog/fixtures/cards), expected_catalog.txt, test_sample.py, check_solo.py (Lua, NODERAWFS, catalog runs), index.html (catalog modes, file input, embedded sample), deps.txt (+catalog and its Lua deps), csvs
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** A compiled .tfcards catalog (duel/content/compile output, duel/catalog loader, duel/lua/effects scripts) plays solo and Tag duels in wasm with its real card effects; the page accepts a .tfcards file or uses an embedded synthetic sample.
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. browser-solo run_tests.py (5,15); unittest test_sample 3 OK; check_solo.py: native equals the four golden files, node wasm byte-identical to native for solo, Tag, custom and compiled-catalog duels (real Lua card scripts, 22 usable cards, scripts_failed 0); headless Firefox rendered #catalog4 with 'duel completed' and the same digests.
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: Truncated, one-byte-changed (hash) and tiny catalogs refused; null/zero/bad seats/small buffer refused; same seed same text, other seed differs; 6 seeds x 2 modes with 0 failed scripts and no hidden-information or role error.
- **Tests not run and reasons:** Sanitizers; Windows/macOS comparison of the catalog transcript; the file-input path of the page (the embedded sample was rendered, a user file was not picked in a browser); the deck is the usable cards cycling (no extra deck, fusion monsters left out); the catalog is limited to 64 usable cards and 16 KiB in the page buffer for the native main; real card behavior is still unverified against the original game (U-W12K-1, Q05).
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Let the page compile a card folder itself (a JS or wasm port of compile_catalog), or keep the Python step; add Windows/macOS evidence for this transcript through the matrix compare job.
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
