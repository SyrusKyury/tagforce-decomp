# Handoff W01-B

- **Work ID and status:** W01-B (U02, U03), report submitted for review. Static source mapping and a synthetic
  arithmetic check are complete. Runtime evidence is **not run**.
- **Author, coordinator and independent reviewer:** author SLADJANDROO (an LLM agent supervised by them); coordinator
  the maintainer; independent reviewer not assigned yet.
- **UTC timestamp and authoritative claim reference:** 2026-12-21; claim SyrusKyury/tagforce-decomp#1 (accepted by the
  `Claims` workflow).
- **Repository, branch, starting SHA and final SHA:** SyrusKyury/tagforce-decomp, branch `agent/W01-B` from the fork
  SLADJANDROO/tagforce-decomp-syrus. Starting SHA `0ff9bb82c984ef2f465740b33b8499d2dd9351ee`. The final SHA is the head
  of the pull request.
- **Claimed paths and actual changes:** claimed scope `docs/duel/baseline/widths`. Files actually added are
  `docs/duel-engine/reports/W01-B/widths.md` (the report) and this handoff. No source, contract, CSV or `AGENTS.md`
  change.
- **Requirement IDs, test IDs and decision records:** U02, U03 (INTEGRATION-AUDIT.md); contracts C07 and C08 are
  consumers (CONTRACTS.md); tests T01, T02 are listed for W01-B, but neither was run. No decision record was made.
- **Evidence with revision, symbol, fixture and confidence:** see the evidence rows in `widths.md`. All of it was read at
  the starting SHA. The only fixture is synthetic (raw values 0, 1, 0x1FE, 0x1FF). No game data was used. Confidence is
  given per row, and nothing is marked observed-US.
- **Behavioral change or preserved invariant:** none (observation only). Invariant recorded: the unknown stat (`0x1FF`)
  is 0 for base stats and fails every constant threshold. It is never shown as a number.
- **Alternatives considered and failed hypotheses:** I first expected one getter to be used for both battle and display.
  The source shows two getters with distinct uses, and the `duel_draws.c` pair (row 4) is where they diverge for a single
  card.
- **Exact commands, tool versions, platform, seeds and exit codes:** Windows 11 host (not the project container),
  Python 3.14.7, git from devkitPro msys2. No seeds.
  - `python3 tools/collab.py list` → exit 0
  - `python3 tools/collab.py start W01-B --issue 1` → exit 0, worktree created
  - `cd docs/duel-engine && python3 verify_spec.py` → exit 0, "16 requirements, 26 tests, 14 work items. Traceability,
    dependency order, TOML and JSON passed."
  - `cd docs/duel-engine && python3 verify_design.py` → **exit 1, environment failure, run before and after the change.**
    The script first prints "10 product journeys, 10 US sites, 21 contracts and both example files checked". It then
    compiles `quality/phase_example.c` with `cc`, but on this host `cc` is a devkitPro cross-compiler with no standard
    headers ("no include path in which to search for stdbool.h"). This is not caused by this change. It needs the
    project container.
  - `cd docs/duel-engine/quality && python3 -B -m unittest -v test_mapping` → exit 0, 4 tests OK
  - Synthetic check: `python3 -I -c` recomputing `raw*10` and the `0x1FF` cases of both getters → the table in
    `widths.md` (0/0, 10/10, 5100/5100, 0/65535)
  - Source searches: `grep -rlw card_get_atk|card_get_def|card_get_atk_q|card_get_def_q src`, and the line reads cited
    in the report
  - `python3 tools/collab.py check` → result in the pull request description
- **Expected and observed results, first divergence and reproduction steps:** static expectations matched the source.
  To reproduce, check out the starting SHA and read `src/BOOT/card_db.c:445-611`, `include/card_db.h:12-25` and
  `src/libduel_eng/duel_draws.c:338-343`. There is no runtime divergence, because nothing was run.
- **Tests not run and reasons:** T01 and T02 were not run (no disc used, no build, the game was not started).
  `verify_design.py` did not complete (no host C compiler, see above). No runtime branch was reached.
- **Dependencies, conflicts and blockers:** none. W01-B has no prerequisites. W01-K (merge of the W01 reports) consumes
  this report.
- **Compatibility impact and rollback steps:** documentation only. Roll back by reverting the commit.
- **Next safe action:** an independent reviewer re-reads rows 2–4 of `widths.md` at the starting SHA. Then, inside the
  container with their own disc, run `python3 tools/wasm_drive.py` to view a known `?`-ATK card in the card list (expected:
  shown as `?`, never 65535). Next, trace who passes the parameter `c` to `duel_088BCFE0` and `duel_088BDA90`
  (`effects_088BC9E0.c:184,326`, row 7, unresolved). Prerequisite: an accepted W01-B claim and a local disc. Intended owner: the reviewer or the W01-K
  owner.
- **Acceptance decision and evidence link:** pending maintainer review.

Use “not run” for missing execution evidence and “unknown” for unresolved semantics.

## C quality evidence

Not applicable: W01-B adds no C code. QA-01 to QA-10, function inventory and test mapping do not apply. No diagnostic
codes, host mode or C API changed.
