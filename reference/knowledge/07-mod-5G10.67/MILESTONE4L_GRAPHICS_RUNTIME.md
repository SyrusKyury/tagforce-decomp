# Milestone 4L — Native graphics RAM index alias (opt-in test)

## Goal

Make native **cardh/cardm CIP/CPM** index record for custom card 4661 mirror the donor card 4007 **in RAM**, leaving `CARD_IntID`, card metadata and the original game resources untouched. The original EBOOT's `0x4E2E0` function computes the native index base (`ctx + 0xAC + *(ctx+0xC8)`), making it a concrete interception point prior to a normal index lookup. This is a *new runtime behavior*, unlike the previous pure graphics-IO foundation.

## Guardrails

- `PADDING_SIZE=0x400000` unchanged.
- No on-disk EBOOT/PRX/CIP/GIM/ISO modifications.
- No newlib malloc; no PSP IO in render hooks.
- Original MIPS getter semantics preserved, including the delay slot.
- Checks original EBOOT's 4-instruction signature (installer checks the first 2).
- Checks native CIP/CPM magic, readiness flag, exact EU bounds, source validity and empty target; idempotent on repeated calls.
- Only `4661` -> `4007`, and only graphics index records; generalization will follow proof in PPSSPP.
- Image `thumbnail.gim` remains a separate renderer integration; outside this test.
- The `cardh.gim/cardm.gim/thumbnail.gim` external reader remains available with `GRAPHICS_IO=1`; it is **not yet connected to the native renderer**.

## How to build a behavioral test

```sh
make ACTIVE_NEW_CARD_IDS=4661 CARD_DB_ENABLE=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 PADDING_SIZE=0x400000 package
```

This build is *not* proven to work in PPSSPP yet: run it only on a disposable copy of your existing setup. It is an opt-in experimental hook, not the stable default. Look for `[TF1M] graphics RAM index alias install=0`, then for `RAM cardh donor record ...` and `RAM cardm donor record ...` when the corresponding graphical resources are used. An install error means no RAM alias; do not infer success merely from compilation. Capture the logs and screenshot in Deck Editor, rental, and duel scenes.

## Static testing

```sh
make graphics-test EBOOT_ORIGINAL=/path/to/TF1_EBOOT_ORIGINAL_VERIFIED.elf CIP_ORIGINAL_ZIP=/path/to/psp_resources.zip
make host-test
```

The link and runtime behavior cannot be asserted without PSPDEV and PPSSPP. In particular, whether every sidebar uses the `0x4E2E0` getter or a direct cache remains a runtime question. A missing name/description is not automatically explained by the image record and must be addressed separately.

## Tested here (29 October 2026)

- `make graphics-test EBOOT_ORIGINAL=... CIP_ORIGINAL_ZIP=...`: PASS, using verified source assets and ten original card archives.
- `bash tests/run_host_tests.sh`: PASS including all existing new-card overlay tests.
- `clang -target mipsel-unknown-linux-gnu` assembly verification: PASS (cross-assembler only, **not** PSP linking).
- Full `make host-test` wrapper: blocked by pre-existing missing `release/common_api_live_probe/BUILD.json`; the actual test script passes.
- PSPDEV PRX link and PPSSPP runtime: **not available in this environment**.

Only screenshot and PPSSPP logs can tell us whether this getter is in the sidebar path. If `graphics RAM index alias install=0` appears without a `RAM cardh` / `RAM cardm` message after visiting menus, the index getter may not be exercised for those views. Do not attribute empty sidebar text to graphic index failure without an additional trace.
