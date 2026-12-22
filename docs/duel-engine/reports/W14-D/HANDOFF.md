# Handoff W14-D

- **Work ID and status:** W14-D, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#148.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W14-D`, starting SHA `7e72b738`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/release/browser/{slice.h,slice.c,wasm/slice_main.c,test_slice.c,check_browser.py,index.html,expected_output.txt,run_tests.py,deps.txt,inventory.csv,function-tests.csv} and the screenshot docs/duel-engine/reports/W14-D/slice_browser.png
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** One scripted scenario runs registration from Lua, the library guards, typed operations with cost-then-resolve, queries over a masked view, the AI observation and seeded decision through the accept-once path, a bounded chunked advance with recorded draws and a checkpoint state hash; the transcript is identical natively, in wasm under node and in Firefox
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 duel/release/browser/run_tests.py: 4 tests pass, map (5,10); python3 duel/release/browser/check_browser.py --keep DIR: native equals expected_output.txt, node (emcc wasm) byte-identical to native, headless Firefox rendered index.html to a PNG whose status line reads 'scenario completed' with state_hash 545bb699fc3b7354fd2a787c4916891ad6343d6333f6e2bdd17697fdfcb5b865 (looked at by the author, not machine-checked)
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: bad buffer, same seed twice, another seed, leftover state; build failures and missing tools reported as NOT RUN (exit 2)
- **Tests not run and reasons:** sanitizers, a second browser (only Firefox was available; Chrome and Safari not tried), a threaded or multi-tab run, wasm size and memory peak, cross-origin isolation, any game data; the page screenshot is not machine-compared; the trigger match, stored resolve body and decision request are glue because the rules layer does not exist; not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Finding for the integrators: reg_install must run BEFORE det_install (after it, registration fails with REG_INSTALL_FAILED because next is gone); install order is registration, guards, determinism, operations. Next: W12 capture parts and W14-A/B/C entries reuse this slice; replace the glue with real rules when they exist
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
