# TF1Effects 5G.9.1 — Pre-Lua CardInfo startup ordering regression probe

## Historical root-cause hypothesis

The working pre-Lua **5D.3** `duel_worker` began its CardInfo polling
immediately. In **5G.9**, `tf1_lua_start()` (with a 2 MiB newlib cap) and
loading original Lua scripts run first, while CardInfo is installed later.
The `src/tf1_card_db_overlay.c` implementation itself is **byte-identical**
in the historical 5D.3 and 5G.9 archives. Thus order/PSP partition memory
layout is a plausible regression, but not yet demonstrated as root cause.

## Targeted change

In `src/main.c`, for **nonempty custom TOML cards only** and when the
ownership guard was installed, `duel_worker` now waits up to 5 seconds for
the EBOOT CardInfo root and tries to publish the custom CardInfo overlay
**before** starting the Lua VM. It reports attachment state and PSP free/max
memory. The normal original-only two-Lua-card path is unmodified. If the
CardInfo root remains unavailable, the prior Lua startup path is retained
and a warning is logged, rather than hanging indefinitely. The CardInfo
builder, R5 selector, effect registry, asset readers and `PADDING_SIZE` are
unchanged. No extra make flags.

This is a **controlled runtime bisect**, not a verified fix. Memory layout,
loader timing and game behavior can only be assessed on the actual PSP
emulator. It deliberately changes one initialization order without
silently disabling either Lua or custom cards.

## Live test

1. Close PPSSPP. Keep backed-up known-good 5G.9 PRX.
2. Put the previously tested minimal variant-B card in the installed
   `cards/6830/card.toml` (`id=6830`, `kind="effect"`, no fusion or archetype),
   **without** `effect.lua` or GIM, so Lua/graphics/fusion cannot confound.
   If the folder was disabled, rename `cards/6830.disabled` to `cards/6830`.
3. In this source directory, `make all`.
4. Install **only the new** `build/TF1Effects.prx` into your real PPSSPP
   `.../PSP/PLUGINS/TF1Effects/TF1Effects.prx` (do not replace card folders
   using a `release/cards` path unless it exists). Completely restart PPSSPP.
5. Start a duel **without 6830 in the deck**, retaining 4348 and 4349 Lua.
6. If this starts successfully, restore the GIMs, then restore the full
   Fusion TOML, finally add a correctly matching 6830 Lua script; test at
   each boundary. Note that Fusion triggers and return-to-hand operations
   are not yet supported in 5G.9.

The log should include (count/address values will vary):

```
[TF1M] 5G9.1 pre-Lua CardInfo first count=1
[TF1M] 5G9.1 pre-Lua CardInfo state=1 attempts=...
[TF1M] 5G9.1 pre-Lua memory free=... max=...
[TF1M] 5F1 mem before Lua free=... max=...
[TF1M] 5F1 vm ready lua=Lua 5.4 ...
```

If `state` is not `1` or the duel still hangs, capture **the full PPSSPP
log including native memory allocation errors** (not only `[TF1M]`), or
paste the following targeted context:

```sh
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -aEi '5G9\.1|TF1M|failed to allocate|out of memory|800200d9|ELF/|heap_block|sceKernelAlloc|modduel_eng' "$LOG" | tail -n 250 > tf1_5g9_1_log.txt
```

## Validation

- `python3 tests/test_5g9_1_prelua_cardinfo.py` validates structure/order.
- `make batch-check` validates existing host regressions.
- PSPDEV build and PPSSPP live gameplay were not run in this environment.

Keep 5G.8.6 and the working original-card-only 5G.9 as rollback options.
