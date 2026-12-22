# Handoff validation — 2026-12-15

- Both original inventory archives were unpacked successfully. The KB's own `SHA256SUMS` passed; `tf1kb.py stats` returned 2,488 records, 88 reviewed contracts, 9,424 evidence links. A sample compact function query succeeded.
- Private archive original member `originals/gmodule/libduel_eng.prx` was read and SHA-256 verified against the inventory. The extraction helper was also exercised into a temporary directory, deleted after testing. No PRX in this handoff.
- All six reference batch ZIPs passed ZIP CRC tests.
- `tools/test_handoff.py` passed its synthetic offline test (exact intersection, credit, absence, direct/range/wildcard claim filters). Each helper's `--help` executed. Live network fetch from this container was unavailable (DNS); the live upstream state was retrieved through authenticated GitHub tooling. The planner must fetch fresh data on Codex's machine, and the official claim client must recheck actual issues.
- The archived context-actions host harness was freshly rerun with the original EU PRX, in isolation, using its C++17 strict-warning build: **30,720 comparisons, 220/220 native instructions reached, 0 differences**. See `context_actions_host_rerun.txt`. This is a bounded host comparison, NOT a full Recomp build, upstream scanner run or vanilla replay. Other archived validation logs were not freshly rerun.
- Exact private coverage was calculated from live `all.json` done/review function IDs at 18:22:45 UTC; see `private_progress_verified.json` and `private_done_review_ids.csv`. Global author credit is a different metric.
- Evidence selection intentionally excludes raw standalone objdump listings, game binaries and large archived artifacts; selection and exact member hashes are documented in `evidence/`. Retained historical source excerpts and code remain private.
- No new claim, PR, push or upstream merge performed during this packaging task.
