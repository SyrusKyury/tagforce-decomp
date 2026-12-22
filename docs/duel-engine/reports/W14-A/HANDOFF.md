# Handoff W14-A

- **Work ID and status:** W14-A, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#154.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W14-A`, starting SHA `2ce58a62`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/release/linux/{matrix.py,test_matrix.py}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** matrix.py discovers every duel suite (C17 suites with the function-to-test map and Python unittest suites), runs each in a temporary directory, treats a suite with no tests or no map line as FAIL, prints the toolchain, and exits 0 only when all pass
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 -m unittest discover -s duel/release/linux: 9 tests pass; python3 duel/release/linux/matrix.py --json OUT: 61 suites, 541 tests, 0 failed in 24 s on Fedora 42, Linux 6.19, Python 3.13.13, gcc 15.2.1, revision 2ce58a62; every C suite printed 'gcc strict only (sanitizer runtimes not available on this host)'
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: failing Python suite marked FAIL with a tail, suites that run nothing, no-match filter, parse of missing lines
- **Tests not run and reasons:** sanitizers and a second compiler (not available on this host: the summary prints the evidence line each suite gives, never more); the Linux distributions other than this one; the matrix is not wired to CI; not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W14-B and W14-C run the same suites on Windows and macOS hosts (not available here); W14-G turns the JSON into the acceptance report
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
