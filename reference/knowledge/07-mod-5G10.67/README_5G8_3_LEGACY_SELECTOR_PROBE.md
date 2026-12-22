# 5G.8.3 — Legacy Native Selector Isolation (Dian Keto 4348)

## Purpose

5G.8.1/5G.8.2 failed in PPSSPP: even with eligible monster(s), no prompt appeared, the effect did not resolve, and Dian Keto remained face-up as if Continuous. No log was provided for the second test; **the failure location is not yet established**. This build restores the previously runtime-proven R5 field selector topology for ONE card, as an isolation experiment, not as a permanent Lua selection fix.

## Exact callback topology for registered card 4348 (group 0)

- `slot0`: C no-op, immediately returns 0 (not the Lua resolver); the Normal Spell should finish cleanup through the engine.
- `slot1`: C callback accepts **occupied opponent Monster Zones** (positions 0..4) without Lua, and rejects all others. This is the old *minimal probe*, **not** complete targeting legality.
- `slot2`: NULL; the engine performs its own candidate-existence gate. No Lua `condition(ctx)` or cost check is run for 4348 in this build.
- `slot3`: NULL. No cost.
- `slot4`: C forwarding adapter invoking the original engine field target selector at `0xA4330`, without pre/post checks. The engine owns persistence, coroutine and cleanup.

No other card's callback registration is changed. For 4348, external `effect.lua` is loaded only so the Lua registry exposes the card; its `target` and `resolve` functions are **deliberately not invoked** during this specific test. This is not the final public selection API and does NOT test Lua filtering or destruction.

## Single build and test

Save the PPSSPP-confirmed **5G.8.0** PRX. From the unpacked 5G.8.3 project:

```sh
mkdir -p cards/4348 && cp examples/5G8_3_4348/effect.lua cards/4348/effect.lua && make all
```

Install `release/PSP/PLUGINS/TF1Effects/` (including the copied script), fully restart PPSSPP (do not resume a savestate created inside a duel), and test with a normal opponent monster already face-up on the field.

Expected: normal activation available only with an occupied opponent Monster Zone; native field selection appears; after a selection, Dian Keto does **not** gain LP, draw, or destroy; the game completes activation and sends the Normal Spell to GY. Then try with opponent field empty: no activation should be allowed by the native existence gate.

If this succeeds, we have strong evidence that the defect lives in the new `slot2`/Lua request/field checks, not the original selector. If it fails identically, investigate present-day registry registration, effect-group/context, and scheduling BEFORE rewriting the worker. In both cases send the debug log and observable results.

Host checks (no PSP toolchain):

```sh
python3 tests/test_5g8_3_legacy_probe.py
```

These verify pointer wiring and simple native call forwarding, not the engine's real prompt.

**5G.8.0 remains the latest working PPSSPP baseline.** On reverting to 5G.8.0, reinstall its PRX and script together.

Minimal bounded logs (only when callbacks are reached):

```sh
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -aE '\[TF1M\].*(5G8\.3 legacy|5G8\.1 native target READY|registry groups)' "$LOG" | tail -n 80 > legacy_selector_result.txt
```
