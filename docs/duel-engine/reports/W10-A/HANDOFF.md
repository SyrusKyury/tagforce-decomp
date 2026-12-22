# Handoff W10-A

- **Work ID and status:** W10-A, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#140.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W10-A`, starting SHA `28aa7224`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/ai/legal/{ai_legal.h,ai_legal.c,test_ai_legal.c,run_tests.py,deps.txt,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** legal_build gives only the pending decision's actor a list of the rules layer's choices, sorted by (kind, token, amount) with duplicates removed and a decline action when optional; cards in choices become position tokens (no instance id), visible_instance only when the viewer may see the card; swapping hidden identities or reordering the request gives the same list; legal_to_action maps an index back to a submittable Action
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 duel/ai/legal/run_tests.py: 9 tests pass, map (6,17)
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: partner/other viewer, stale id/revision/inactive/actor mismatch, unknown card, decline kind in a choice, too many choices, empty list, damaged source index, full list, null arguments
- **Tests not run and reasons:** sanitizers, wasm, static analysis; the legal choices come from the rules layer which does not exist yet (the DecisionRequest is hand-built in tests); tokens are position-based so they change when a zone changes (stable within one revision only); not an independent review
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** W10-B baseline chooser picks an index from this list; W10-D/G/H use the same permutation test at scale
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
