# Handoff W09-A

- **Work ID and status:** W09-A, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#160.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W09-A`, starting SHA `9582e8a2`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/core/rules/chain-model/{duel_chain.h,duel_chain.c,test_duel_chain.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** Chain model: IDLE/BUILDING/RESOLVING state machine; links carry id (ids2 chain-link sequence), source, controller, spell speed 1..3 and effect key; a response needs speed >= 2 and >= the top link, a speed 3 link is answered only by speed 3; no link can be added while resolving; links resolve last in first out and the chain returns to idle after the last; a refused link changes nothing and consumes no id; ids keep increasing across chains
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 duel/core/rules/chain-model/run_tests.py: 7 tests pass, map (6,19)
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: slow response, speed 1 answering, counter answered by non-counter, add while resolving, resolve while building, empty resolution, full chain (32), exhausted id sequence, null and invalid arguments
- **Tests not run and reasons:** sanitizers, wasm, static analysis; the spell speed rules are the general Yu-Gi-Oh ones and are NOT checked against TF1 captured history (W09-J compares with captured history); the 32-link bound is an engineering limit (U-W09A-1); priority windows, cost, targets and negation are later W09 parts; not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W09-B resolution order and one activation per link on top of this model
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
