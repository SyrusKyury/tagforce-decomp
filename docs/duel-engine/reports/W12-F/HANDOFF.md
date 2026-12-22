# Handoff W12-F

- **Work ID and status:** W12-F, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#237.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W12-F`, starting SHA `bad6f442`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/bridge/translate/{duel_translate.h,duel_translate.c,test_duel_translate.c,deps.txt,run_tests.py,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** A Timeline orders the records of the rng, move and decision captures; trans_build writes one line per entry with seq, cause (latest decision), revision (1 + decisions and moves so far), rng_cursor and a state hash from a caller callback; trans_header writes the header; every record used exactly once in order
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 run_tests.py in duel/bridge/translate: 8 tests PASS, mapping (8,25), gcc strict only. Also: TRANSLATE_DUMP=<file> python3 run_tests.py wrote a 7-line trace (header + 6 records); python3 duel/trace/envelope/check_envelope.py on it: '6 records, 0 errors'; python3 duel/trace/kinds/check_kinds.py: '0 problems'
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: skipped/repeated/reordered/unknown-stream timeline entries, lossy captures (dropped records), failing or malformed hash callback, too small output (no partial text), empty timeline, bad header fields, bounds, NULL
- **Tests not run and reasons:** sanitizers; first_difference.py not run on a pair built by this module; the cause/revision rules are engineering choices (U-W12F-1), not compared to the original game; the state hash is a stand-in function in tests, not the canonical state hash of trace/hash
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W12-G: shadow comparison run: build the engine trace and the captured trace with this module and feed both to first_difference
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
