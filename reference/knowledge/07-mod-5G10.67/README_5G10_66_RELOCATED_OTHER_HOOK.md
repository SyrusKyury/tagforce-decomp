# TF1Effects 5G10.66 — Runtime JAL relocation fix

## Real runtime evidence (PPSSPP 5G10.65)

- `original effect-only loaded=5`: all five vanilla HERO scripts were discovered.
- `[TF1NORMAL] install=0 ... seen=1 matched=1`: old self Normal-Summon interception worked.
- `[TF1OTHER] install=-3 site=1E45C observers=4`: new other-observer hook rejected its site.
- `[TF1MULTI] native_hooks_ready=0`: global G1 broker was disabled, so Avian's valid +100 LP effect was never checked (`checks=0`).

## Verified code defect and repair

The original EU `libduel_eng.prx` contains on-disk `JAL 0x0C02E5FD` at `+0x1E45C`, pointing to the native collector at `+0xB97F4`. The PSP module loader relocates JAL addresses (R_MIPS_26); the 5G10.65 hook incorrectly required the **unrelocated on-disk word** in live RAM, returning `-3` on an otherwise valid installation.

The 5G10.66 installer now calculates the expected live word from `duel->text_addr + 0xB97F4`, preserves the original delay slot and, if a post-install verification fails, restores the **relocated** word rather than the disk word. Unknown instructions continue to fail closed without overwriting them; the hook is not installed blindly.

The new producer is now optional for *global readiness*. If it fails, existing self/Flip/Special/Standby/End effects remain enabled. OTHER-specific subscriptions cannot activate until the new hook installs. PPSSPP debug logging now prints two substitutions per line (the emulator rejected 4+ parameters with `UNIMPL fmt`).

**The Normal self/other Lua scripts, card.toml, G1 queue ABI, source identities, and five HERO test cards were not modified.** No other patch point was changed.

## Build and deploy

From the directory containing `Makefile`:

    make all

Copy all of `release/PSP/PLUGINS/TF1Effects/` (including freshly built `.prx` and `cards/`) to PPSSPP, replacing the previous plugin after backing it up. Fully restart PPSSPP. A real PSPDEV build has **not** been performed in the assistant's environment.

## Focused runtime validation

1. Start a duel with Avian 6310; Normal Summon Avian. Expected **+100 LP**.
2. Check log: `[TF1NORMAL] install=0`; `[TF1OTHER] install=0`; `[TF1MULTI] native_hooks_ready=1 other=1`.
3. With Burstinatrix 6311 face-up, Normal Summon another monster. Expected **+200 LP** from Burstinatrix.
4. Normal Summon Burstinatrix alone. Expected **0 LP** from its own Normal Summon.
5. Two physical copies of Sparkman 6313 (one already face-up): Normal Summon the second; expected **+800 LP** total.
6. Flip Summon another monster in front of Burstinatrix: expected **no +200 LP** from her `observe="other"` subscription.

Log extraction command:

    L="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; grep -aE '\[TF1(OTHER|MULTI|NORMAL|HERO|SUB)\]' "$L" | tail -100

If `install=-3` persists, the updated installer reports `want_jal`, `found_jal`, `want_delay`, `found_delay`: submit those lines before any more changes.

## Host checks actually run

- Real Lua 5.4 / G1 C identity suite with same-card IDs, distinct serials and four simultaneous observers: PASS.
- Invalid Lua `observe` specifications: PASS.
- 5G10.60, 5G10.61, 5G10.63, 5G10.64 targeted regressions: PASS.
- Normal-hook source compiled by Clang for MIPS32r2: PASS.
- `make stage-cards`: 5 HERO + 2 old custom card dirs: PASS.
- `make -n all`: Docker/PSPDev build command inspected: PASS.
- **PSPDEV real build and PPSSPP 5G10.66 execution: NOT RUN.**
