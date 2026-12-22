# 5B.0 – Diagnostic version for Fusion popup "Select 0 monsters"

This package is based on the 5B.0 experimental source, not a proven fix. It does NOT modify the underlying recipe implementation or 5A.2.1 card handling. It ONLY adds bounded PSP logging. Do not overwrite your working PRX: backup it first.

## Reproduce

Keep cards/6830/card.toml with kind = 2 and `[[fusion.recipes]] materials = [6105, 6106]`. Rebuild with the same 5B.0 flags and **NATIVE_RECIPES=1**, and deploy the resulting PRX. Full example:

```sh
make clean && make ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

Boot from cold start, open duel, attempt Polymerization, collect log lines `5Bdiag` and `native Fusion/Ritual recipes install`.

## Interpret

- No `native Fusion/Ritual recipes install` line -> NATIVE_RECIPES=1 was not in the installed build or the duel hook was not attempted.
- `install=-N` with N>0 -> native table preflight failed, no successful recipe installation. Read `5Bdiag preflight FAILED`.
- `install=0` and `preflight OK fusion=0` -> no recipes were registered from TOML, even though the base card may be loaded.
- `install=0` and `preflight OK fusion=1` -> table installation was attempted; check `5Bdiag lookup id=6830 custom=1 count=1 materials=6105,6106,0` when using Polymerization.
- If preflight says `fusion=1` but no lookup for 6830 occurs in the duel, an additional native code path needs hooking; **do not alter 5A.2.1**.
- If lookup succeeds and popup still says 0, the subsequent native selection/eligibility path must be traced; not a TOML material-ID error.

All messages are bounded to avoid spamming the log during a duel. Static/Linux host tests are not an in-game verification.
