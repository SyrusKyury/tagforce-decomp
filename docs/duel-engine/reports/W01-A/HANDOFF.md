# Handoff W01-A

- **Work ID and status:** W01-A (U01), report submitted for review. Static source mapping is complete. Runtime evidence
  is **not run**.
- **Author, coordinator and independent reviewer:** author SLADJANDROO (an LLM agent supervised by them); coordinator
  the maintainer; independent reviewer not assigned yet.
- **UTC timestamp and authoritative claim reference:** 2026-12-21; claim SyrusKyury/tagforce-decomp#3 (accepted by the
  `Claims` workflow).
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W01-A` from the fork
  SLADJANDROO/tagforce-decomp-syrus. Starting SHA `0ff9bb82c984ef2f465740b33b8499d2dd9351ee`. The final SHA is the head
  of the pull request.
- **Claimed paths and actual changes:** claimed scope `docs/duel/baseline/catalog-load`. Files actually added are
  `docs/duel-engine/reports/W01-A/catalog-load.md` (the report) and this handoff. No source, contract, CSV or
  `AGENTS.md` change.
- **Requirement IDs, test IDs and decision records:** U01 (INTEGRATION-AUDIT.md); contracts C07 and C08 and the audit's
  "staged reload in one tree" (ADAPT of the EU manifest scan) are consumers; tests T01, T02 are listed for W01-A, but
  neither was run. No decision record was made.
- **Evidence with revision, symbol, fixture and confidence:** see the evidence rows in `catalog-load.md`. All of it was
  read at the starting SHA. Addresses come from `symbols/BOOT.txt`. No fixture and no game data were used. Nothing is
  marked observed-US.
- **Behavioral change or preserved invariant:** none (observation only). Invariant recorded: the original game reloads
  the catalog in place into one static buffer. It is safe only because no title state reads card text between
  `card_db_request_load` and a completed `card_db_load`.
- **Alternatives considered and failed hypotheses:**
  - I first read `ehp_mount(0, …)` as "slot 0". The definition in `ehp.c` shows the first argument is a callback, so `0`
    means none (row 5).
  - I expected sub 6 → 7 of the language screen to wait for the card pack. It actually waits for the title-menu pack
    (`title_pack_loaded`). The card pack is then polled in sub 7.
- **Exact commands, tool versions, platform, seeds and exit codes:** Windows 11 host (not the project container),
  Python 3.14.7, git from devkitPro msys2. No seeds.
  - `python3 tools/collab.py list` → exit 0, W01-A listed as ready
  - `python3 tools/collab.py start W01-A --issue 3` → exit 0, worktree created
  - `cd docs/duel-engine && python3 verify_spec.py` → see the pull request description
  - `cd docs/duel-engine && python3 verify_design.py` → see the pull request description. On this host its C example
    step fails before and after the change, because `cc` is a devkitPro cross-compiler without standard headers. It
    needs the project container.
  - `cd docs/duel-engine/quality && python3 -B -m unittest -v test_mapping` → see the pull request description
  - `python3 tools/collab.py check` → see the pull request description
  - Source searches over `src/`, `include/` and `symbols/` for `card_db_request_load`, `card_db_load`,
    `cfg_set_byte0_bits0_2`, `card_get_name` in `libtitle`, and `ehp_mount`, plus the line reads cited in the report
- **Expected and observed results, first divergence and reproduction steps:** static expectations matched the source
  except the two corrected hypotheses above. To reproduce, check out the starting SHA and read
  `src/BOOT/card_db.c:365-437`, `src/BOOT/ehp.c:181-188,237-263` and `src/libtitle/t_lang.c:110-130`. There is no
  runtime divergence, because nothing was run.
- **Tests not run and reasons:** T01 and T02 were not run (no disc used, no build, the game was not started). Real pack
  sizes per language were not measured. Whether `ehp_find` works on an unrelocated pack was not checked.
- **Dependencies, conflicts and blockers:** none. W01-A has no prerequisites. W01-K consumes this report. It touches
  the same file (`card_db.c`) as W01-B (claim #1, PR #2), but only to read it. There is no overlap in the written files.
- **Compatibility impact and rollback steps:** documentation only. Roll back by reverting the commit.
- **Next safe action:** inside the container with your own disc, run `python3 tools/prepare_disc.py <disc>.iso`, then
  `python3 tools/wasm_drive.py`. Change the language from the title menu and confirm three things:
  1. `card_db_load` completes before any card text is drawn (row 7).
  2. The size of each `cardinfo_<lang>.ehp` is below `0x120000` (row 6). Record sizes only, never the files.
  3. Whether `tfd_clear` rebuilds the free-duel seat list on every entry (row 9, unresolved).
  Prerequisite: an accepted W01-A claim and a local disc. Intended owner: the reviewer or the W01-K owner.
- **Acceptance decision and evidence link:** pending maintainer review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

Not applicable: W01-A adds no C code. QA-01 to QA-10, function inventory and test mapping do not apply. No diagnostic
codes, host mode or C API changed.
