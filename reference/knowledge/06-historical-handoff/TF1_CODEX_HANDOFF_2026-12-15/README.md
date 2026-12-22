# TF1 — Codex contribution handoff

**Private working package · 15 December 2026 · EU ULES-00600**

Goal: transfer the private TF1Effects reverse-engineering knowledge into the upstream Tag Force Recomp project as readable, maintainable and independently verified C++ swaps. Do not confuse this task with adding Lua cards or porting the old plugin. The real work happens in a local source checkout with the user's own game files.

## Start here

1. Extract this ZIP into a private workspace, outside any public Git repository. Keep `knowledge/`, `evidence/` and `reference_batches/` out of Git. Do not upload them to issues, PRs or a public fork.
2. Use the existing Recomp source checkout if present; otherwise fork/clone the project according to the official agent guide. Do not replace existing work or use a clean checkout over uncommitted changes. Repo: https://github.com/SLADJANDROO/tagforcerecomp-preview ; claims: https://github.com/SLADJANDROO/tagforce-decomp/issues ; account expected: `SyrusKyury`.
3. Run `python3 tools/preflight.py --repo /path/to/TagForceRecomp --prx /path/to/libduel_eng.prx` from this package. The PRX is not included. If your own existing `roba.zip` contains it, `python3 tools/extract_local_prx.py /path/to/roba.zip /private/path/libduel_eng.prx` extracts and verifies exactly the required member. Do not put that output in a public repo.
4. Open Codex CLI in the private workspace or in the existing source checkout. Give it the absolute path to this package and the content of `START_CODEX.md`. The local `AGENTS.md` describes the workflow; do not overwrite the upstream AGENTS.md. On Linux, verify supported build/runtime/replay setup instead of assuming Windows commands work. Official guide: https://sladjandroo.github.io/tagforce-decomp/join.html and https://github.com/SLADJANDROO/tagforce-decomp/blob/main/site/agents.md.
5. The first action is read-only reconciliation: `python3 tools/plan_batch.py --limit 50 --out checkpoint/current_plan.json`. This needs network access to the live GitHub index (or `--all-json` and `--status-json` local inputs). Its output is a shortlist, NOT permission to claim. Use `tfdecomp.py claim` and fresh issues to arbitrate conflicts. Do not claim all 50 at once; take one focused group, up to 10, finish/check/submit, then take the next.

## Map of the package

- `AGENTS.md`, `START_CODEX.md`: durable instructions and prompt for autonomous execution.
- `checkpoint/`: verified upstream snapshot, exact ID intersection (555 done + 10 review), status/claim references, progress measurement notes; historical, not a live reservation.
- `knowledge/inventory/`: original 14 Dec contribution inventory (2,469 records).
- `knowledge/kb/`: expanded v0.2 library (2,488 records, 88 reviewed historical contracts). **Canonical private denominator**; inspect `README.md` and `SUMMARY.json` inside. `python3 knowledge/kb/tf1kb.py function libduel_eng:09e88d4c` retrieves evidence. The inventory and library overlap: do not sum them.
- `evidence/roba/`: curated text/code/test sources from the original private archive, preserving member paths. `evidence/archive_selection.json` and `evidence/source_manifest.csv` record coverage and omissions. Historical code is evidence, not drop-in Recomp code. Some indexed sources refer to omitted/missing archive members; obtain the original archive locally if needed. No binary included.
- `reference_batches/`: six actual local batch ZIPs (24+50+30+30+10+10 functions), including prior hand-written C++, docs and differential harnesses. These are historical examples; compare against current master and actual PR heads. Never bulk apply/re-publish. Logs are historical claims, not a new successful execution.
- `tools/`: read-only local preflight, fresh shortlist/coverage calculation, and optional local extraction of your own original PRX. No GitHub writes by these helpers.
- `templates/`: per-function contract, per-PR checklist and progress ledger.
- `SHA256SUMS`: integrity manifest of all other package files; verify with `sha256sum -c SHA256SUMS` on Linux.

## Important limitations

This handoff is not a new decompilation, build or game replay. The live snapshot is time-stamped and can lag fresh issue activity. Official author totals are not the same as the intersection with our private knowledge. Use the join script to report exact set counts, including functions completed by others, and do not claim a percentage from a simple division of unrelated totals. Historical logs do not prove full Recomp runtime parity; rerun the necessary checks locally. One archived host harness (#228) was freshly reproduced during packaging; see `checkpoint/HANDOFF_VALIDATION.md`. This package deliberately excludes original game binaries, ISO, raw disassembly files, translated `gen/`, executable artifacts and save data. Some text sources contain historical technical analysis; they remain private.
