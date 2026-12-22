# Handoff wasm-demo

- **Work ID and status:** wasm-demo, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#302.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/wasm-demo`, starting SHA `c8c203a5`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** .github/workflows/pages.yml (emsdk + demo build into _site/demo, optional steps), duel/release/browser-solo/build_demo.py, test_build_demo.py, check_solo.py (WEB_FLAGS shared)
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** The synthetic duel page (no game data) is built in CI and published at /demo/ of the progress site; a build failure leaves the progress site deployed without /demo/.
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. unittest test_build_demo 5 OK; python3 build_demo.py OUT built solo.js (598 KB, wasm embedded) and index.html locally; check_solo.py unchanged behavior. The Pages workflow itself can only run on main: its result is checked after the merge.
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: No emcc: exit 2 and nothing written; failed compile reported; exports match what the page calls.
- **Tests not run and reasons:** The workflow was not run before the merge (push events on main only); emsdk 'latest' is not pinned (local emcc 7.0.5); the page was rendered by headless Firefox from a local file, not from the published URL.
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** After the merge open the Pages run, then look at https://syruskyury.github.io/tagforce-decomp/demo/ ; pin the emsdk version if 'latest' breaks.
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
