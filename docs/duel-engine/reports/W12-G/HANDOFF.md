# Handoff W12-G

- **Work ID and status:** W12-G, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#239.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W12-G`, starting SHA `f42c24be`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/bridge/shadow/{duel_shadow.h,duel_shadow.c,test_duel_shadow.c,run_tests.py,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** shadow_compare reports only the first difference: lines in order, fields in sorted key order depth first, objects as a.b and arrays as c[i], <absent> for one-sided keys, missing/extra record at the first absent line; whitespace outside strings ignored; blank lines skipped; bad JSON refused with line and side
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 run_tests.py in duel/bridge/shadow: 10 tests PASS, mapping (17,41), gcc strict only. Parity: python3 duel/trace/diff/first_difference.py on the repository fixture pair prints 'line 4 (seq 3), field rng_cursor: expected 1, got 2', the same text the C shadow_describe test asserts; Python on a nested array case and a missing record gives the same path/absent/missing wording as the C tests
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: equal, fixture pair, first of several, nested/array paths, one-sided fields, missing/extra record, formatting only, blank lines, malformed lines, depth and length limits, NULL
- **Tests not run and reasons:** sanitizers; numbers are compared as text (1 vs 1.0 differ) unlike Python which compares typed values; the Python core also canonicalises through values/canonical.py, this does not (inputs must come from canonical writers); no automated cross-run of C versus Python on a large corpus; never compared against a real TF1 capture (none exists)
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Feed shadow_compare with a trace built by W12-F trans_build and a stored expected trace once a real capture exists
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
