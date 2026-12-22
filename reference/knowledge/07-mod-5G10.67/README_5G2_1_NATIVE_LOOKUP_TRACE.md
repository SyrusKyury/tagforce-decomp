# 5G.2.1 — Dian Keto native lookup trace (diagnostic build, not a fix)

This branch starts from **5G.2**, retaining its Lua script, card 4348 override and game integration unchanged. It only adds instrumentation to isolate why the game displays vanilla +1000 despite a READY Lua +1500 plan. The prior hang was avoided by removing the custom Fusion card folder; **do not restore that folder during this test**. Keep 5F.1 backed up.

## What is measured

The existing main MIPS lookup hook increments counters (no new hooks):

- `lookup total`: number of calls entering the installed main-effect lookup.
- `card4348 groups`: attempts to look up 4348 in effective groups 0,1,2,3.
- `matched`: an override entry was returned by the custom search. Only one registered custom effect (4348) is enabled in this build.
- `resolve`: the custom Dian Keto resolve callback was entered.
- `badctx`: the callback was entered with a null or non-4348 context.
- `lprc`: return code from native `effect_gain_lifepoints`, default -999 means never called.

Counter writes are volatile with no allocation, printfs or Lua calls in any duel callback. The worker prints a snapshot about once per second. No field/LP polling or changes to game-state data. Instrumentation changes the lookup hook instruction count and PRX layout: use for diagnosis only. Host tests do **not** validate actual PSP runtime behavior.

## Build

From this folder, use the exact same flags as the previous 5G.2 build:

```sh
make LUA_ENGINE=1 LUA_MINIMAL_TEST=1 CARD_DIR=src/cards_lua ACTIVE_CARD_IDS=4348 ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 RENTAL_PERSIST=1 NATIVE_ARCHETYPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

Keep only `cards/4348/effect.lua` for this test. Restart PPSSPP, initiate **one duel**, activate original Dian Keto. Its effect may still be vanilla; the purpose is to report WHY. Collect:

```sh
grep -inE '5G2|registry groups|hook install|duel LOADED' "$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log" | tail -100
```

## Interpreting the counters

- `lookup total=0`: hook may not be reached in current game state.
- `total>0`, `card4348 groups=0,0,0,0`: no main-effect lookup for 4348 observed; inspect other native effect paths or card identity.
- `card4348 groups` increments in **group != 0**, `matched=0`: group/context routing mismatch (our registration is in group 0).
- `card4348 groups[0]` increments, `matched=0`: registry compare or table pointer issue.
- `matched>0`, `resolve=0`: the scheduler does not call the custom slot0 (inspect the original slot4=0xA4934 and callback lifecycle, and whether other records are used).
- `resolve>0`, `badctx>0`: incorrect context at callback, guard causes no action.
- `resolve>0`, `lprc != 0`: native gain LP API reported a failure.

Only promote a fix after a confirmed result; do not change Lua syntax or invent a new native selector path.
