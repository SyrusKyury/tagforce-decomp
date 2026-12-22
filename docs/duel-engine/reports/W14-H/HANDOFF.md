# Handoff W14-H

- **Work ID and status:** W14-H, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#290.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W14-H`, starting SHA `11f9d9c6`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** .github/workflows/duel-matrix.yml (ubuntu added, acceptance evidence step, compare job), duel/release/acceptance/{slice_transcript,compare,test_compare}.py
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** One revision gives the same suites, test counts and slice transcript on each platform that ran; any difference is named (REVISION, FAILED, SUITES, SLICE, COUNT).
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. unittest in duel/release/acceptance: 10 OK. CI run https://github.com/SyrusKyury/tagforce-decomp/actions/runs/51093207243: Linux and Windows 126 suites, 1045 tests, 0 failed, same revision 5f33e12, slice state hash 4fc6a5179e8bc42c identical, compare: No divergence. macOS (macos-15) was cancelled for lack of a hosted runner in 4 attempts of this PR; the compare job printed NOT RUN: macOS. Earlier W14-C run 51077242853 had macOS 125 suites, 1019 tests, 0 failed, but its slice transcript was not compared.
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: Tests cover other revision, failing suite, test count change, transcript change, missing hash, missing suite, one platform only, CRLF, missing directory.
- **Tests not run and reasons:** macOS slice comparison in the same run was NOT obtained (runner never assigned); no sanitizer; no game data.
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Rerun the workflow when a macOS runner is available and record the result; then W14-I (published formats and limits).
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
