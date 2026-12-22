# Handoff W01-J

- **Work ID and status:** W01-J (U10), report submitted for review. Static source mapping is complete. Runtime
  evidence is **not run**.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned yet. This handoff is **not an independent
  review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#19 (accepted by the
  `Claims` workflow).
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W01-J`. Starting SHA
  `397ce636`. The final SHA is the head of the pull request.
- **Claimed paths and actual changes:** claimed scope `docs/duel/baseline/views`. Files added:
  `docs/duel-engine/reports/W01-J/views.md` and this handoff. No source, contract, CSV or `AGENTS.md` change.
- **Requirement IDs, test IDs and decision records:** U10 (INTEGRATION-AUDIT.md). T01 and T02 are listed for W01-J and
  were **not run**. No decision record was made.
- **Evidence with revision, symbol, fixture and confidence:** evidence rows in `views.md`, read at the starting SHA. No
  fixture and no game data were used. Each row carries its mark; nothing is marked observed-US.
- **Behavioral change or preserved invariant:** none (observation only).
- **Alternatives considered and failed hypotheses:** I first expected the view layer to hide unknown cards. It is a plain translation from draw sides to engine players; each caller filters (or not). I also expected `duel_finish` to guard against a second run; the only guard is the manager state.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13.13. No seeds.
  - `python3 tools/collab.py start W01-J --issue 19` → exit 0
  - `cd docs/duel-engine && python3 verify_spec.py` → pass; `python3 verify_design.py` → pass
  - `cd docs/duel-engine/quality && python3 -B -m unittest test_mapping` → 4 tests OK
  - line numbers were confirmed with `grep -n` and `awk` against the working tree
  - `python3 tools/collab.py check --base origin/main` → result in the pull request description
- **Expected and observed results, first divergence and reproduction steps:** the audit expects a hidden-field counterexample. Source result: `dd_ev_33` passes the real id of a zone card to a popup with no visibility test, while two other readers filter. Whether the popup masks it is unresolved. To reproduce, check out the starting SHA and read `src/libduel_draw/dd_duel_view.c:349-372`, `dd_event_cmd.c:620-625`, `dd_scene_mode.c:530-536`, `src/libduel_mgr/dmgr_event.c:893-920` and `duel_finish.c:463-500`.
- **Tests not run and reasons:** T01 and T02 not run (no disc, no build, the game was not started).
- **Dependencies, conflicts and blockers:** none. Builds on W01-I (answer writer); W01-K merges the W01 reports.
- **Compatibility impact and rollback steps:** documentation only. Roll back by reverting the commit.
- **Next safe action:** an independent reviewer lists the raisers of event command 33 and reads `dd_popup` to decide whether a face-down id is masked (gap G1). Prerequisite: an accepted W01-J claim. Intended owner: the reviewer or the W01-K owner.
- **Acceptance decision and evidence link:** pending review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

Not applicable: W01-J adds no C code. QA-01 to QA-10, function inventory and test mapping do not apply. No diagnostic
codes, host mode or C API changed.
