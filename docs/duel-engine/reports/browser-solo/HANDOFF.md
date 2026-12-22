# Handoff browser-solo

- **Work ID and status:** browser-solo, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#294.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/browser-solo`, starting SHA `70a1c7ed`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/release/browser-solo/* (solo_web.c/.h, wasm/solo_main.c, test_solo_web.c, check_solo.py, index.html, expected_output.txt, run_tests.py copy, deps.txt, csvs)
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** A complete synthetic solo duel (duel/bridge/solo, two baseline AIs) runs in wasm in node and in a browser and gives the same bytes as native for the same seed; the page has a seed input and a Play button.
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. cd duel/release/browser-solo && python3 run_tests.py -> 5 tests, map (1,5); python3 check_solo.py --keep DIR -> native equals expected_output.txt, node (wasm) byte-identical to native, headless Firefox screenshot shows 'duel completed' with the transcript (emsdk from ~/opt/emsdk).
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: Bad or small buffer refused; same seed same text, other seeds differ; 30 seeds with no hidden-information or role error; golden compare.
- **Tests not run and reasons:** Sanitizers; Windows/macOS comparison of this transcript (the CI matrix only runs the C suite); the page was looked at once through a screenshot, not tested interactively; rules are the synthetic subset U-W12K-1; the Tag duel and the custom-card loading are not wired in.
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Wire duel/bridge/tag the same way, then load cards from a content root into a wasm duel.
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
