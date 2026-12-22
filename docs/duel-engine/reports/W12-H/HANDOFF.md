# Handoff W12-H

- **Work ID and status:** W12-H, implemented, submitted for acceptance by the maintainer.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned. This is **not an independent review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#229.
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W12-H`, starting SHA `269ad81d`;
  the final SHA is the head of the pull request.
- **Claimed paths and actual changes:** duel/bridge/provider/{duel_provider.h,duel_provider.c,test_duel_provider.c,run_tests.py,inventory.csv,function-tests.csv}
- **Requirement IDs, test IDs and decision records:** see the part's row in `docs/duel-engine/SUBTASKS.csv`. No decision record.
- **Evidence with revision, symbol, fixture and confidence:** the synthetic fixtures and tests in the changed paths. No game data.
- **Behavioral change or preserved invariant:** Manifest per binding key (original/script, revision); prov_resolve order independent, rejects every claimant of a conflict, keeps base on rejection; session freezes the manifest, only the active provider commits an occurrence once, rebind requests wait for next duel and are resolved against the frozen revision
- **Alternatives considered and failed hypotheses:** none beyond the choices named in the files.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13, gcc 15.2. python3 run_tests.py in duel/bridge/provider: 9 tests PASS, mapping (12,29), gcc strict only
- **Expected and observed results, first divergence and reproduction steps:** the commands above pass on the PR head.
  Negative cases covered: competing claims, occupied slot, missing target, wrong/stale revision, malformed claims, claim order permuted, bounds, NULL
- **Tests not run and reasons:** sanitizers; no real TF1 binding keys or catalog handles are used (keys are plain numbers); M5/M6 scenarios (equivalent replacement trace comparison, restore after failed cost) need W12-F/G and the rules layer; the DuelSession C API is not wired to this module
- **Dependencies, conflicts and blockers:** none.
- **Compatibility impact and rollback steps:** new files only under the claimed path; roll back by reverting the commit.
- **Next safe action:** Wire prov_resolve into session creation and the manifest hash once the catalog (W04) and bindings exist
- **Acceptance decision and evidence link:** the maintainer's blanket delegation (2026-12-22); not an independent review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

C code and function mapping: see the files above; where a part adds no C code this section does not apply.
