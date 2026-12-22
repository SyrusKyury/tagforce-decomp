# Handoff W14-C

- **Work ID and status:** W14-C, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#286.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W14-C`, starting SHA `f0e99ff2`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** .github/workflows/duel-matrix.yml (macos-15 added to the matrix), duel/release/macos/README.md
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** The same suites that pass on Linux and Windows pass with Apple clang under the name gcc.
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. CI run https://github.com/SyrusKyury/tagforce-decomp/actions/runs/51077242853: macos-15 (arm64, Apple clang 17.0.0, python 3.12.10): 125 suites, 1019 tests, 0 failed; windows-latest same run 125/1019/0. macos-latest never got a runner (15 min, cancelled) and macos-14 is unsupported, hence macos-15 pinned.
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: A job without a runner is cancelled and not counted as a pass; failures print their output tail.
- **Tests not run and reasons:** No sanitizer, no installer, no desktop session, no game data; x86_64 macOS not run; the pinned image will age out.
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Run W14-H (first reproducible acceptance run on every platform), then W14-I.
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
