# Handoff pad-before-runtime

- **Work ID and status:** pad-before-runtime, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#325.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/pad-before-runtime`, starting SHA `eb61af1a`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** platform/web/ui/core.js, platform/web/ui/features/10-speed.js, 12-loading.js, 20-text.js (page only; no game or duel code).
- **Requirement IDs, test IDs and decision records:** none; web page robustness, no decision record.
- **Evidence with revision, symbol, fixture and confidence:** observed: headless Chromium with the maintainer's ISO, keys sent by the DevTools protocol while the game loaded: the page log showed `Aborted(Assertion failed: native function web_set_pad called before runtime initialized)` at the first poll, twice (65 and 130 s). The call is core.js send(); the three settings call the same kind of function.
- **Behavioral change or preserved invariant:** A key or a setting touched before onRuntimeInitialized no longer calls the native functions (TF.runtimeUp); when the runtime is up the pad state and the settings are sent again (the settings already were, on the running event; the pad is now resent too).
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** node --check on the four files; tests/game-cards/page_check.py: all checks passed (Chromium from the Playwright cache, emsdk 7.0.5). Linux.
- **Expected and observed results, first divergence and reproduction steps:** Reproduction before: open the page, choose the ISO, press a key while the game loads: the console shows the Aborted line and the game stops. After: not observed. The headless runs after the change could not read the page (the main thread stayed busy, DevTools evaluations timed out at 180 s), so the absence of the abort is not proven.
- **Tests not run and reasons:** a run that shows the game alive after early key presses; no automated test (needs the ISO).
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Press keys while the ISO loads in a normal browser and check the console shows no Aborted line.
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
