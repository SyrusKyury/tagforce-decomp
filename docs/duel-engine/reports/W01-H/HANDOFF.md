# Handoff W01-H

- **Work ID and status:** W01-H (U09), report submitted for review. Static source mapping is complete. Runtime
  evidence is **not run**.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned yet. This handoff is **not an independent
  review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#15 (accepted by the
  `Claims` workflow).
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W01-H`. Starting SHA
  `81f162ad`. The final SHA is the head of the pull request.
- **Claimed paths and actual changes:** claimed scope `docs/duel/baseline/events`. Files added:
  `docs/duel-engine/reports/W01-H/events.md` and this handoff. No source, contract, CSV or `AGENTS.md` change.
- **Requirement IDs, test IDs and decision records:** U09 (INTEGRATION-AUDIT.md). T01 and T02 are listed for W01-H and
  were **not run**. No decision record was made.
- **Evidence with revision, symbol, fixture and confidence:** evidence rows in `events.md`, read at the starting SHA. No
  fixture and no game data were used. Each row carries its mark; nothing is marked observed-US.
- **Behavioral change or preserved invariant:** none (observation only).
- **Alternatives considered and failed hypotheses:** I first expected `duel_ev_flush` to show something on screen. It only arms a single global record and, in a two-console duel, sends it to the other console; the record is also the input of a decision step machine (`duel_ev_run`). I also expected a queue of events; there is one slot that the next setter overwrites.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13.13. No seeds.
  - `python3 tools/collab.py start W01-H --issue 15` → exit 0
  - `cd docs/duel-engine && python3 verify_spec.py` → pass; `python3 verify_design.py` → pass
  - `cd docs/duel-engine/quality && python3 -B -m unittest test_mapping` → 4 tests OK
  - line numbers were confirmed with `grep -n` and `awk` against the working tree
  - `python3 tools/collab.py check --base origin/main` → result in the pull request description
- **Expected and observed results, first divergence and reproduction steps:** the audit expects "find the authoritative mutation separately; suppressed presentation must never suppress a gameplay trigger". Source result: `duel_event.c` never mutates the duel, so suppressing the event cannot change gameplay state, but it can drop the question the mutation was waiting for (single slot, overwrite, unknown kind that stalls the loop). To reproduce, check out the starting SHA and read `src/libduel_eng/duel_event.c:26-61,162-168`, `ai_08830E94.c:565-646`, `msg.c:257-262` and `duel_end.c:244-262`.
- **Tests not run and reasons:** T01 and T02 not run (no disc, no build, the game was not started).
- **Dependencies, conflicts and blockers:** none. Resolves the open question of W01-E about `duel_088327F8`; W01-I (chooser) owns the answer block at `0x0891968C`; W01-K merges the W01 reports.
- **Compatibility impact and rollback steps:** documentation only. Roll back by reverting the commit.
- **Next safe action:** an independent reviewer lists the callers of each setter in `duel_event.c` (`grep -rn "duel_08832[0-9A-F]*(\|duel_088[0-9A-F]*(" src/libduel_eng` against the setter list in the report) and records, for each, whether the mutation precedes the call and whether two setters can run in one frame (gaps G1, G2). Prerequisite: an accepted W01-H claim. Intended owner: the reviewer or the W01-K owner.
- **Acceptance decision and evidence link:** pending review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

Not applicable: W01-H adds no C code. QA-01 to QA-10, function inventory and test mapping do not apply. No diagnostic
codes, host mode or C API changed.
