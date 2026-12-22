# TF1Effects 5G10.6 — Explicit `on` / Group 1-only event script

## What changed

Starting from the PPSSPP-confirmed **5G10.5 Group1LuaResolve**, this milestone
adds an *explicit* Lua `on` key to the existing, generic per-card runtime engine.
The known Group 1 callback and the original native gate are retained.

For a validated TOML `fusion_effect` card with a **single** runtime Lua effect,
`on = "monster_summoned"` now registers **only in native Group 1**. Its Group 3
manual callback is **not** inserted into the custom registry. The previous
`on`-less script continues to behave as in 5G10.5 (both manual and automatic)
for backward-compatible regression testing.

Example: `examples/6830/effect.lua`:

```lua
return effect {
    card_id = 6830,
    on = "monster_summoned",
    condition = function(ctx, event)
        return event.type == "monster_summoned"
            and event.native_code == 8
            and event.card_id == ctx.card.id
    end,
    resolve = function(ctx)
        ctx:gain_lp(1000)
    end
}
```

A missing `condition` is valid too. The native Group 1 `slot2` checks event code
8 before invoking Lua. If present, `condition(ctx, event)` is a read-only Lua
worker callback performed via the existing bounded mailbox, and must return a
boolean. `resolve(ctx)` continues to use the proven 5G10.5 worker bridge.

### The event object, in this milestone

- `event.type`: `"monster_summoned"` (name of the currently observed native
  Group 1 path, not an independent universal event bus).
- `event.card_id`: card ID of the current native Group 1 effect lookup.
- `event.native_code`: the checked six-bit native code, `8` for this path.
- `event.method`: **not available**. DO NOT write `event.method == "fusion"`.
  The unchanged native branch checks bit `0x01` of transient summon flags,
  but its precise mapping to each summon method has **not** been established.
  This implementation does *not* claim to distinguish Fusion Summons from
  other summoning methods that might reach that gate.

To avoid misrepresenting native semantics, `event:contains(...)` and
`event:was_summoned_by(...)` are **not** implemented yet. The `on` value
`"fusion_summoned"` is intentionally rejected until supported by native
reverse-engineering evidence. No `card_id == 6830` special case was added to
any plugin source.

### Guardrails / limitations

Only `on = "monster_summoned"` on validated **custom Fusion Effect** cards is
accepted for this milestone; unknown `on` values or other card kinds fail
closed at load. The Group 1 path accepts optional `condition` and a `resolve`
function but **rejects `target` and `cost`** (including static/dynamic costs),
because the Group 1 selector/cost callback topology is not yet validated.
Multiple effects per card and mandatory/non-chain semantics are future work.

The separate `on_fusion_summoned` observer from 5F.1 is unrelated and remains
observer-only; it must not be substituted for the native Group 1 effect.

### Build / deployment on Fedora

This ZIP includes **source and example files**, not a compiled PRX and not your
actual `cards/6830/card.toml` or GIM images. Preserve those installed assets.

1. From the extracted source directory: `make test-explicit-on` (host preflight).
2. Build with the project toolchain: `make all` (Docker + PSPDEV).
3. Back up the currently installed `TF1Effects.prx` and
   `PSP/PLUGINS/TF1Effects/cards/6830/effect.lua`.
4. Deploy the new `build/TF1Effects.prx` and copy
   `examples/6830/effect.lua` to the installed `cards/6830/effect.lua`.
5. **Fully restart PPSSPP**, then Fusion Summon 6830 using Polymerization.
   Expect +1000 LP after the native Group 1 effect resolves and **no manually
   activated Group 3 effect** from this Lua script.
6. Attempt to summon the card through other allowed methods to determine
   whether those also reach the observed Group 1 gate. Do not assume the path
   is Fusion-only without this control test.

PPSSPP log diagnostic (single-line command):

```sh
grep -aE '\[TF1TRIG\]|5G5.*6830|5F1 card=6830|registry bind' "$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log" | tail -100
```

### Host validation in this package

`tests/test_5g10_6_explicit_on.py` builds a host C/Lua test. It checks:
- successful parsing of `on` with event-aware `condition(ctx,event)`;
- worker delivery of the native code and effect card ID;
- native Group 1 registration, **no Group 3 registration**;
- Group 1 callback execution (+1000 LP);
- rejection of malformed events, unsupported card kinds and `on` values,
  and cost/target declarations;
- an ordinary Lua target/bounce path still working beside the new trigger.

Earlier host regressions on condition/cost/target/combined pipeline were run
successfully in this environment. **No PSP binary was built or runtime-tested
here** because Docker/PSPDEV is not available; PPSSPP validation is pending.
