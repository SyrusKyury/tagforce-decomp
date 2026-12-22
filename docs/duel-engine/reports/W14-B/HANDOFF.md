# Handoff W14-B

- **Work ID and status:** W14-B, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#284.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W14-B`, starting SHA `7bff4c77`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** .github/workflows/duel-matrix.yml, duel/release/windows/README.md; portability fixes in duel/core/state/validate/test_duel_validate.c, duel/release/browser/test_slice.c and expected_output.txt, duel/release/linux/matrix.py and test_matrix.py
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** The same matrix runner executes every duel suite on windows-latest; the browser golden transcript was stale on main (state_hash changed by the duel_submit pending-zero fix, PR 266) and is regenerated; the golden is read ignoring CR.
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. First windows-latest run (https://github.com/SyrusKyury/tagforce-decomp/actions/runs/51065478534): 121 suites, 973 tests, 3 failed (struct memcmp with padding, backslash paths in __FILE__ and matrix filter). After fixes run https://github.com/SyrusKyury/tagforce-decomp/actions/runs/51067442545: 122 suites, 989 tests, 0 failed (Windows Server 2025, python 3.12, gcc 15.2 MinGW). Locally: browser, validate suites pass; unittest discover duel/release/linux 9 OK.
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: Failures are printed with the output tail and fail the job; the three portability failures were real.
- **Tests not run and reasons:** No local Windows host, no sanitizer, no installer, no desktop session, no game data.
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Run W14-C: add macos-latest to the same matrix and report honestly.
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
