# Handoff W01-E

- **Work ID and status:** W01-E (U05, U06), report submitted for review. Static source mapping is complete. Runtime
  evidence is **not run**.
- **Author, coordinator and independent reviewer:** author an LLM agent (Claude Code) supervised by the maintainer
  SyrusKyury; coordinator the maintainer; independent reviewer not assigned yet. This handoff is **not an independent
  review**.
- **UTC timestamp and authoritative claim reference:** 2026-12-22; claim SyrusKyury/tagforce-decomp#10 (accepted by the
  `Claims` workflow).
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W01-E`. Starting SHA
  `f4971c16`. The final SHA is the head of the pull request.
- **Claimed paths and actual changes:** claimed scope `docs/duel/baseline/descriptors`. Files added:
  `docs/duel-engine/reports/W01-E/descriptors.md` and this handoff. No source, contract, CSV or `AGENTS.md` change.
- **Requirement IDs, test IDs and decision records:** U05, U06 (INTEGRATION-AUDIT.md). T01 and T02 are listed for W01-E and
  were **not run**. No decision record was made.
- **Evidence with revision, symbol, fixture and confidence:** evidence rows in `descriptors.md`, read at the starting SHA. No
  fixture and no game data were used. Each row carries its mark; nothing is marked observed-US.
- **Behavioral change or preserved invariant:** none (observation only).
- **Alternatives considered and failed hypotheses:** I first expected the presence queries to share the early special case of resolve. They do not (`duel_0884ECD4` has no equivalent of the `0x1975` step). I also expected a fallback from the main table to table 2 for kind 0x23; there is none.
- **Exact commands, tool versions, platform, seeds and exit codes:** Linux (Fedora), Python 3.13.13. No seeds.
  - `python3 tools/collab.py start W01-E --issue 10` → exit 0
  - `cd docs/duel-engine && python3 verify_spec.py` → pass; `python3 verify_design.py` → pass
  - `cd docs/duel-engine/quality && python3 -B -m unittest test_mapping` → 4 tests OK
  - line numbers were confirmed with `grep -n` and `awk` against the working tree
  - `python3 tools/collab.py check --base origin/main` → result in the pull request description
- **Expected and observed results, first divergence and reproduction steps:** the audit expects "table, action, callback presence and observed return meaning". Source result: the table is chosen by `b3_4`, with a kind 0x23 redirect only in table 2 and no fallback, and the presence query for resolve misses the early special case (C1, C2 in the report). To reproduce, check out the starting SHA and read `src/libduel_eng/card_desc.c:43-86`, `369-392` and `394-497`.
- **Tests not run and reasons:** T01 and T02 not run (no disc, no build, the game was not started).
- **Dependencies, conflicts and blockers:** none. W01-F (callers) reads the same functions and the prototype mismatches; W01-K merges the W01 reports.
- **Compatibility impact and rollback steps:** documentation only. Roll back by reverting the commit.
- **Next safe action:** an independent reviewer, with the local converted module, checks that each of the four tables is sorted by ascending id and records what the slot after each table holds (gap G1), without copying values into the repository. Then traces what `duel_088327F8` does (gap in U06). Prerequisite: an accepted W01-E claim and a local disc. Intended owner: the reviewer or the W01-K owner.
- **Acceptance decision and evidence link:** pending review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

Not applicable: W01-E adds no C code. QA-01 to QA-10, function inventory and test mapping do not apply. No diagnostic
codes, host mode or C API changed.
