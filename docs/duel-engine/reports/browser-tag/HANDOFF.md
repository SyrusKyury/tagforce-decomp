# Handoff browser-tag

- **Work ID and status:** browser-tag, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#296.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/browser-tag`, starting SHA `b66dc2fa`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/release/browser-solo: solo_web.c/.h (solo_web_run_tag, shared format_result), wasm/solo_main.c (tf1_tag_run), test_solo_web.c, check_solo.py, index.html (mode selector), expected_tag.txt, regenerated expected_output.txt (two extra lines), deps.txt (+bridge/tag), csvs
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** The Tag duel (4 seats, partner rotation) runs in wasm and matches native for the same seed; transcripts add rotations and partner_attacks.
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. run_tests.py in duel/release/browser-solo -> 7 tests, map (3,9); check_solo.py -> native equals both golden files, node wasm byte-identical to native for solo and Tag, headless Firefox rendered the default (solo) page.
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: 20 Tag seeds clean with rotations; same seed same bytes; bad buffers refused.
- **Tests not run and reasons:** The Tag mode of the page was not clicked in a browser (only the solo default was rendered); sanitizers; Tag rules sharing unverified (U-W12L-1); custom cards still not loaded into the wasm duel.
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Load cards from a content root into the wasm duel (catalog from duel/content scan).
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
