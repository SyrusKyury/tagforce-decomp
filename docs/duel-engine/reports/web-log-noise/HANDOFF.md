# Handoff web-log-noise

- **Work ID and status:** web-log-noise, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#309.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/web-log-noise`, starting SHA `eabcb623`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** platform/web/pre.js, platform/pc/io.c (web build only; no duel code).
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the build output above; log excerpt supplied by the maintainer. No game data committed.
- **Behavioral change or preserved invariant:** IDBFS syncs (populate and 5 s flush) run through one queue and never overlap; consecutive identical `io: open` log lines collapse into one with a repeat count. File handle semantics unchanged.
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** make host-check: 0 files fail. tools/wasm_link.py -j 8 with emcc 7.0.5: 0 undefined, 0 duplicate; make wasm-web copies it to build/web; the queue is present in tagforce.js.
- **Expected and observed results, first divergence and reproduction steps:** Reload http://127.0.0.1:8000/ and watch the console: the "2 FS.syncfs operations in flight at once" warning should be gone and card opens collapse to "(xN more)". Not yet observed.
- **Tests not run and reasons:** Browser run with the game ISO: not run. The absence of the warning is unconfirmed.
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Reload the served page with the ISO and confirm in the console that the syncfs warning is gone.
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
