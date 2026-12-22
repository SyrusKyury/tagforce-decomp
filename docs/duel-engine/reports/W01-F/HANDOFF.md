# Handoff W01-F

- **Work ID and status:** W01-F (U07), report submitted for review. Static source mapping is complete. Runtime
  evidence is **not run**.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned yet. This handoff is **not an independent
  review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#11 (accepted by the
  `Claims` workflow).
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W01-F`. Starting SHA
  `f4971c16`. The final SHA is the head of the pull request.
- **Claimed paths and actual changes:** claimed scope `docs/duel/baseline/callers`. Files added:
  `docs/duel-engine/reports/W01-F/callers.md` and this handoff. No source, contract, CSV or `AGENTS.md` change.
- **Requirement IDs, test IDs and decision records:** U07 (INTEGRATION-AUDIT.md). T02 are listed for W01-F and
  were **not run**. No decision record was made.
- **Evidence with revision, symbol, fixture and confidence:** evidence rows in `callers.md`, read at the starting SHA. No
  fixture and no game data were used. Each row carries its mark; nothing is marked observed-US.
- **Behavioral change or preserved invariant:** none (observation only).
- **Alternatives considered and failed hypotheses:** I first expected the three callers of resolve to share a declaration. They each see a different one, and one of them (`effects_088A1904.c:24`) is unprototyped and void. I also expected the pick-an-effect path (called CPU evaluation by the audit) to be a dry run; the source does not mark it as one and the handlers it calls mutate duel state.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13.13. No seeds.
  - `python3 tools/collab.py start W01-F --issue 11` → exit 0
  - `cd docs/duel-engine && python3 verify_spec.py` → pass; `python3 verify_design.py` → pass
  - `cd docs/duel-engine/quality && python3 -B -m unittest test_mapping` → 4 tests OK
  - line numbers were confirmed with `grep -n` and `awk` against the working tree
  - `python3 tools/collab.py check --base origin/main` → result in the pull request description
- **Expected and observed results, first divergence and reproduction steps:** the audit expects "reconcile prototypes and actual uses before adding a callback; test CPU evaluation for unintended writes". Source result: three call sites, three declarations, one dropped step result and one `(int)` cast (C1-C3 in the report); isolation of the evaluation path is not shown (G1). To reproduce, check out the starting SHA and read `src/libduel_eng/chain_resolve.c:100-120,340-370`, `ai_08832B54.c:605-633` and `effects_088A1904.c:185-190`.
- **Tests not run and reasons:** T02 not run (no disc, no build, the game was not started).
- **Dependencies, conflicts and blockers:** none. Builds on W01-E (the descriptor lookup); W01-K merges the W01 reports.
- **Compatibility impact and rollback steps:** documentation only. Roll back by reverting the commit.
- **Next safe action:** an independent reviewer decides whether `duel_08834234` (the pick-an-effect path) can run for a card whose handler writes state, by finding the producers of `duel_ev_flags.b6` (`grep -rn "ev_flags.b6" src/libduel_eng`) and recording whether any caller treats the call as a simulation (gap G1). Prerequisite: an accepted W01-F claim. Intended owner: the reviewer or the W01-K owner.
- **Acceptance decision and evidence link:** pending review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

Not applicable: W01-F adds no C code. QA-01 to QA-10, function inventory and test mapping do not apply. No diagnostic
codes, host mode or C API changed.
