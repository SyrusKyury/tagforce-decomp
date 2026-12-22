# Handoff browser-upload

- **Work ID and status:** browser-upload, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#304.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/browser-upload`, starting SHA `45429059`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/release/browser-solo/cdp_check.py, test_cdp_check.py
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** The page's file-picker path works in a real browser engine (Chromium via the DevTools protocol): a catalog picked by the user gives the same bytes as the native run, and a damaged file is reported.
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. unittest test_cdp_check 6 OK (frame masking, short/long/split frames, call/error, chrome lookup, NOT RUN paths); python3 cdp_check.py with Chromium from the Playwright cache and emcc 7.0.5: picked sample.tfcards -> 'duel completed' and text equal to the native golden block; picked a one-byte-damaged file -> 'duel failed' with 'FAILED catalog'; no file -> embedded sample equal to the golden; custom cards in Tag -> 'custom duel', seats 4. All passed.
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: Damaged file; cleared input falls back to the embedded sample.
- **Tests not run and reasons:** Not part of the CI matrix (needs Chromium and emcc; reports NOT RUN with exit 2 otherwise); only Chromium was driven, not Firefox or Safari; the file chooser dialog itself is bypassed (DOM.setFileInputFiles); uses a fixed debugging port derived from the pid.
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Run it in CI where Chromium is installed, or keep it as a local check before changing the page.
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
