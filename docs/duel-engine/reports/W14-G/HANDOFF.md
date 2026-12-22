# Handoff W14-G

- **Work ID and status:** W14-G, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#156.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W14-G`, starting SHA `5c55235c`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/release/report-generator/{report.py,test_report.py}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** report.py reads the matrix JSON, SUBTASKS.csv and the spec's T01..T26 table and prints toolchain, revision, the evidence lines the suites printed (so the missing sanitizers are visible), per-scenario coverage class (never 'passed'), accepted parts that have no suite named as such, failing suites and a Not-run list; output has no timestamp or host path
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 -m unittest discover -s duel/release/report-generator: 12 tests pass; python3 duel/release/report-generator/report.py --matrix <matrix.json> --slice duel/release/browser/expected_output.txt rendered the report for the real run (61 suites, 541 tests, 0 failed; parts ACCEPTED 74 of 140; scenario classes NOT STARTED 11, PARTIAL 15, none PARTS ACCEPTED)
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: scenario ids matched as whole tokens, every class, accepted part with failing suite, accepted part with no suite, many parts abbreviated, empty failures, slice hash absent or malformed
- **Tests not run and reasons:** a run on Windows or macOS; wiring into CI; signed or archived reports; not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W14-H (if planned) can compare two reports; the report keeps the class names stable so a diff shows progress
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
