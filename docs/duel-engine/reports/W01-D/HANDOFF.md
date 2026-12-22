# Handoff W01-D

- **Work ID and status:** W01-D (U04, H4), report submitted for review. Static source mapping is complete. Runtime
  evidence is **not run**, and the movement is "reached" in the sense of one named call path in the source, not a trace
  of a running duel.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned yet. This handoff is **not an independent
  review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#7 (accepted by the
  `Claims` workflow).
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W01-D`. Starting SHA
  `f59dbd7d` (main after W01-C). The final SHA is the head of the pull request.
- **Claimed paths and actual changes:** claimed scope `docs/duel/baseline/movement`. Files added:
  `docs/duel-engine/reports/W01-D/movement.md` and this handoff. No source, contract, CSV or `AGENTS.md` change.
- **Requirement IDs, test IDs and decision records:** U04 and H4 (INTEGRATION-AUDIT.md, DUEL-HOST-INTERFACE.md). T01 and
  T02 are listed for W01-D and were **not run**. No decision record was made.
- **Evidence with revision, symbol, fixture and confidence:** evidence rows in `movement.md`, read at the starting SHA.
  No fixture and no game data were used. Each row carries its mark; nothing is marked observed-US.
- **Behavioral change or preserved invariant:** none (observation only).
- **Alternatives considered and failed hypotheses:** I first expected the host message to carry the index of the card in
  its destination. In the send path `to.idx` is a 0/1 flag (`req_step.c:194`); in the banish path it is a real index
  (`req_step.c:293`). I also expected the consumer to read the card before it moves. It reads it after (the source slot
  is already zeroed).
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13.13. No seeds.
  - `python3 tools/collab.py start W01-D --issue 7` → exit 0
  - `cd docs/duel-engine && python3 verify_spec.py` → pass; `python3 verify_design.py` → pass
  - `cd docs/duel-engine/quality && python3 -B -m unittest test_mapping` → 4 tests OK
  - line numbers were confirmed with `grep -n` and `awk` against the working tree
  - `python3 tools/collab.py check --base origin/main` → result in the pull request description
- **Expected and observed results, first divergence and reproduction steps:** the audit expects "follow two copies through
  movement". Source result: the request's uid is used only for the index, the zone comes from the request, and no check
  compares the uid that moves with the uid that was asked for (counterexample in the report). To reproduce, check out
  the starting SHA and read `src/libduel_eng/req_step.c:123-206` and `src/libduel_mgr/dmgr_event.c:873-940`.
- **Tests not run and reasons:** T01 and T02 not run (no disc, no build, the game was not started).
- **Dependencies, conflicts and blockers:** none. W01-D relies on the take/put analysis of W01-C (merged). W01-K merges
  the W01 reports.
- **Compatibility impact and rollback steps:** documentation only. Roll back by reverting the commit.
- **Next safe action:** an independent reviewer finds the producers of `duel_req.arg` and `duel_req.w` for
  `duel_req_send` (`grep -rn "duel_req\.\(arg\|w\)" src/libduel_eng`) and records whether a request can name a uid that is
  in another zone than the one requested (gap G1). Prerequisite: an accepted W01-D claim. Intended owner: the reviewer
  or the W01-K owner.
- **Acceptance decision and evidence link:** pending review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

Not applicable: W01-D adds no C code. QA-01 to QA-10, function inventory and test mapping do not apply. No diagnostic
codes, host mode or C API changed.
