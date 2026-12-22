# Handoff W14-F

- **Work ID and status:** W14-F, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#288.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W14-F`, starting SHA `5097c730`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/release/malformed/exercise.py, test_exercise.py
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** Hostile card folders (12 kinds: broken/binary/NUL/bad UTF-8/empty/3 MiB TOML, 5000-deep array, wrong types, bidi/huge/traversal ids, no card file, duplicate ids, outside link) never stop the pipeline, never remove a valid neighbor, are never accepted; the root is not modified.
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. cd duel/release/malformed && python3 -B -m unittest -> 7 tests OK; python3 exercise.py -> 4 valid cards kept, 11 rejected, 17 diagnostics, 6 malicious-script tests passed (runs duel/lua/malicious/run_tests.py)
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: Every hostile case asserted rejected with diagnostics; repeat run identical; outside link not followed.
- **Tests not run and reasons:** Sandbox, sanitizer, real-world malformed packs and malicious Lua beyond the existing fixtures were not run; the Lua side only re-runs W-lua-malicious.
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Run W14-H (first reproducible acceptance run) once W14-C is accepted.
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
