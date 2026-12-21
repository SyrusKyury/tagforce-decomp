# Handoff W01-C

- **Work ID and status:** W01-C (U04), report submitted for review. Static source mapping is complete. Runtime
  evidence is **not run**.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned yet. The maintainer approved running claims
  and merges through the agent, but **this handoff is not an independent review** and must not be counted as one.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#6 (accepted by the
  `Claims` workflow).
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W01-C`. Starting SHA
  `9aeef82fe0385079a09f72e447cd90db93aa0484`. The final SHA is the head of the pull request.
- **Claimed paths and actual changes:** claimed scope `docs/duel/baseline/ids`. Files added:
  `docs/duel-engine/reports/W01-C/ids.md` (the report) and this handoff. No source, contract, CSV or `AGENTS.md` change.
- **Requirement IDs, test IDs and decision records:** U04 (INTEGRATION-AUDIT.md). Test T01 is listed for W01-C and was
  **not run**. No decision record was made.
- **Evidence with revision, symbol, fixture and confidence:** the evidence rows are in `ids.md`, all read at the starting
  SHA. No fixture and no game data were used; the only synthetic value is `n_main = 4` (row C4). Each row carries its
  mark; nothing is marked observed-US.
- **Behavioral change or preserved invariant:** none (observation only).
- **Alternatives considered and failed hypotheses:** I first expected `duel_deck_build_uids` to write the card
  references. It writes only `duel.list[uid].id` and the uid array of the save block; the references come from
  `duel_piles_swap`. I also expected the 512-entry list to be reachable from a valid recipe. It is not (at most 110 uids
  per player); only the per-player `uid_hi` counter in `duel_uid_next` can wrap into live uids.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13.13, GCC 15.2.1. No seeds.
  - `python3 tools/collab.py start W01-C --issue 6` → exit 0, worktree created
  - `cd docs/duel-engine && python3 verify_spec.py` → exit 0, "16 requirements, 26 tests, 14 work items…"
  - `cd docs/duel-engine && python3 verify_design.py` → exit 0, "…C17 fixture passed"
  - `cd docs/duel-engine/quality && python3 -B -m unittest test_mapping` → exit 0, 4 tests OK
  - Source reads cited with line numbers in `ids.md`; `grep -n` was used to confirm each line number
  - `python3 tools/collab.py check` → result in the pull request description
- **Expected and observed results, first divergence and reproduction steps:** the audit expects "check reserved ids and
  capacity separately". Source result: reserved ids are dropped silently by three `put` targets (C1) and capacity is
  unchecked in every container (table in `ids.md`). To reproduce, check out the starting SHA and read
  `src/libduel_eng/deck_setup.c:61-276`, `hand.c:120-138`, `grave.c:129-151`, `card_place.c:139-157`.
- **Tests not run and reasons:** T01 was not run (no disc used, no build, the game was not started). No runtime branch
  was reached. The callers of `duel_deck_load` were not traced, so whether every recipe passes `deck_validate` is
  unknown.
- **Dependencies, conflicts and blockers:** none. W01-K merges the W01 reports; W01-D (movement) needs row C2 of this
  report.
- **Compatibility impact and rollback steps:** documentation only. Roll back by reverting the commit.
- **Next safe action:** an independent reviewer re-reads rows C1 and C2 of `ids.md` at the starting SHA. Then, inside the
  container with their own disc, find the callers of `duel_deck_load` (`grep -rn duel_deck_load src`) and record whether
  each passes a recipe that went through `deck_validate`. Prerequisite: an accepted W01-C claim. Intended owner: the
  reviewer or the W01-K owner.
- **Acceptance decision and evidence link:** pending review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

Not applicable: W01-C adds no C code. QA-01 to QA-10, function inventory and test mapping do not apply. No diagnostic
codes, host mode or C API changed.
