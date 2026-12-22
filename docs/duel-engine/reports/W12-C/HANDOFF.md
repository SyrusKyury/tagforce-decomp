# Handoff W12-C

- **Work ID and status:** W12-C, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#235.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W12-C`, starting SHA `330bf6aa`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/bridge/capture-move/{duel_movecap.h,duel_movecap.c,test_duel_movecap.c,run_tests.py,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** movecap_run calls the host move once unchanged and records kind/card/source/destination only after success; failure counted not recorded; capture off identical; bounded buffer; movecap_format emits trace event lines (card_drawn/card_moved/card_summoned)
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 run_tests.py in duel/bridge/capture-move: 7 tests PASS, mapping (4,11), gcc strict only
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: same host result with capture on/off, failed op, full buffer with equal host state, per-kind formatting, formatter bounds, bad moves never reach host
- **Tests not run and reasons:** sanitizers; emitted lines not run through check_envelope.py; zone/position numbers are opaque host numbers, not tied to the zones model; no real TF1 move hook (W01 baseline evidence missing); the part title says no change to decisions: this module has no access to decisions, which is the structural guarantee
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W12-F: translate captures (move, decision, rng) into one ordered trace with state hashes
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
