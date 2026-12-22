# Handoff macos-evidence

- **Work ID and status:** macos-evidence, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#331.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/macos-evidence`, starting SHA `eb61af1a`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/release/macos/README.md (documentation only).
- **Requirement IDs, test IDs and decision records:** follow-up of W14-C and W14-H; no decision record.
- **Evidence with revision, symbol, fixture and confidence:** observed: workflow run 51156201146 on main at a2fe1ca, jobs macos-15, windows-latest, ubuntu-latest and compare all success; 136 suites, 1148 tests, 0 failed on each; slice hash 4fc6a5179e8bc42c on each; compare prints "No divergence between platforms".
- **Behavioral change or preserved invariant:** none (documentation).
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** gh workflow run "Duel engine platform matrix" --ref main; gh run view 51156201146 --log. No code run locally.
- **Expected and observed results, first divergence and reproduction steps:** as in the evidence above.
- **Tests not run and reasons:** the game rebuilt in wasm is not part of the matrix; sanitizers; other macOS versions.
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** None required.
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
