# Handoff W12-D

- **Work ID and status:** W12-D, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#233.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W12-D`, starting SHA `c2420c9e`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/bridge/capture-decision/{duel_deccap.h,duel_deccap.c,test_duel_deccap.c,run_tests.py,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** deccap_ask: chooser called once with the request unchanged; legal answer (unique, non-empty, subset of legal tokens) recorded and returned unchanged; illegal answer or chooser failure not recorded; bounded buffer; deccap_format emits a trace decision line
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 run_tests.py in duel/bridge/capture-decision: 8 tests PASS, mapping (6,15), gcc strict only
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: same with capture on/off, illegal answers (outside, duplicate, empty, too many), chooser failure, full buffer, formatter bounds, malformed requests never reach the chooser
- **Tests not run and reasons:** sanitizers; the emitted line was not run through check_envelope.py; U-W12D-1: whether the original accepts an empty answer for an optional decision is unknown; no real TF1 chooser is hooked up (T19 Tag chooser ids need real evidence)
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W12-F: translate captures into the full trace schema
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
