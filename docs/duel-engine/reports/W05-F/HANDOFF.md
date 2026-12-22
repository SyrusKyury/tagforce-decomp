# Handoff W05-F

- **Work ID and status:** W05-F, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#152.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W05-F`, starting SHA `6b1a20c8`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/core/execution/checkpoint-restore/{duel_restore.h,duel_restore.c,test_duel_restore.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** checkpoint_restore verifies the state hash, then the schema major (other than 1: refused before anything is parsed), then a strict parse of the documented structure, then invariants (event ids 1..n, pending fields coherent), and replaces the caller's core in one assignment only when all pass; round trip re-encodes to identical bytes and the restored duel accepts the pending decision and issues the next event id
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 duel/core/execution/checkpoint-restore/run_tests.py: 9 tests pass, map (7,19)
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: damaged and truncated files, major 0/2/3, 16 malformed texts (spacing, key order, leading zero, overflow, sign, short event, range, trailing text), 4097 events, 9 inconsistent states, missing file, null and undersized arguments; after each failure the target core is compared unchanged
- **Tests not run and reasons:** sanitizers, wasm, static analysis; fuzzing; the checkpoint has no RNG cursor, receipts or zone state yet so a restored duel is only journal, pending decision and revision; the call uses about 100 KB of stack; not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Add RNG cursor, receipts and zones to both writer and restorer together, bumping the schema minor only if compatible
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
