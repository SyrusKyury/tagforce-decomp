# Handoff W01-I

- **Work ID and status:** W01-I (U10), report submitted for review. Static source mapping is complete. Runtime
  evidence is **not run**.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned yet. This handoff is **not an independent
  review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#18 (accepted by the
  `Claims` workflow).
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W01-I`. Starting SHA
  `397ce636`. The final SHA is the head of the pull request.
- **Claimed paths and actual changes:** claimed scope `docs/duel/baseline/chooser`. Files added:
  `docs/duel-engine/reports/W01-I/chooser.md` and this handoff. No source, contract, CSV or `AGENTS.md` change.
- **Requirement IDs, test IDs and decision records:** U10 (INTEGRATION-AUDIT.md). T01 and T02 are listed for W01-I and
  were **not run**. No decision record was made.
- **Evidence with revision, symbol, fixture and confidence:** evidence rows in `chooser.md`, read at the starting SHA. No
  fixture and no game data were used. Each row carries its mark; nothing is marked observed-US.
- **Behavioral change or preserved invariant:** none (observation only).
- **Alternatives considered and failed hypotheses:** I first expected `duel_must_answer` to be the point where an answer is accepted. It only reads state; the answer block is the last 16 bytes of the duel state and is written by several step machines and by the remote message. I also expected a timeout to pick an answer; it issues a command and a latch instead.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13.13. No seeds.
  - `python3 tools/collab.py start W01-I --issue 18` → exit 0
  - `cd docs/duel-engine && python3 verify_spec.py` → pass; `python3 verify_design.py` → pass
  - `cd docs/duel-engine/quality && python3 -B -m unittest test_mapping` → 4 tests OK
  - line numbers were confirmed with `grep -n` and `awk` against the working tree
  - `python3 tools/collab.py check --base origin/main` → result in the pull request description
- **Expected and observed results, first divergence and reproduction steps:** the audit expects a stale-answer counterexample. Source result: the remote reply `0x1F` has no event number, so a late reply can complete a later event with an old answer once the single slot was overwritten. Not shown to happen. To reproduce, check out the starting SHA and read `src/libduel_mgr/dmgr_main.c:868-965,1012-1073`, `rules_check.c:430-441`, `msg.c:257-262`, `duel_event.c:26-40` and `ai_08830E94.c:524-540,565-646`.
- **Tests not run and reasons:** T01 and T02 not run (no disc, no build, the game was not started).
- **Dependencies, conflicts and blockers:** none. Builds on W01-H (single slot event record); W01-J covers the consumers; W01-K merges the W01 reports.
- **Compatibility impact and rollback steps:** documentation only. Roll back by reverting the commit.
- **Next safe action:** an independent reviewer finds the writer of the human choice for the view player (gap G1) by following `duel_req_flag(0x31)` and `duel.unk37d4` writers. Prerequisite: an accepted W01-I claim. Intended owner: the reviewer or the W01-K owner.
- **Acceptance decision and evidence link:** pending review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

Not applicable: W01-I adds no C code. QA-01 to QA-10, function inventory and test mapping do not apply. No diagnostic
codes, host mode or C API changed.
