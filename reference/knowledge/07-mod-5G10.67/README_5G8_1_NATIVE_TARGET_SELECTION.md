# TF1Effects 5G.8.1 — Native Field Target Selection (first native-backed slice)

## Status

Derived from the PPSSPP-confirmed 5G.8.0 Dynamic Conditions baseline. **Host-validated source release; PSPDEV/PPSSPP not yet tested.** Retain a backup copy of the known-good 5G.8.0 PRX and card scripts before replacing anything.

This is a deliberate **first slice** of the agreed three-kind selection architecture. We implemented real native field targeting through `target(ctx)` and `ctx:select_target(cards, 1)` with a native `slot1` candidate gate and `slot4` selection. `ctx.targets` in `resolve(ctx)` is assembled from native selected CardRef operands for the *current effect context* (not from a cross-card global table). `ctx:destroy(ctx.targets[1])` is now backed by the existing native `effect_destroy` adapter, validated again before execution.

`ctx:select_cost` and `ctx:select_card` have distinct reserved function names and explicit intent types in the bridge. **They are intentionally rejected with a Lua error if invoked.** This release does NOT claim selection-based payment, selection during `resolve`, or Lua coroutine suspension/resumption. Those require their own native phase handling and tests. No silent conversion into targeting occurs.

## Compile

The established one-command build stays unchanged:

```sh
make all
```

This now enables `LUA_NATIVE_SELECTION=1` by default in the unified Makefile, which requires `LUA_FIELD_QUERY=1`, `LUA_RUNTIME_CTX=1`, `LUA_COST_V1=1`. Do not pass these flags manually. `make batch-check` runs the host tests including the 5G8.1 selection suite. The host tests cannot validate PSP input UI or real chain timing.

## First PPSSPP smoke test (Dian Keto 4348)

```sh
mkdir -p cards/4348 && cp examples/5G8_1_4348/effect.lua cards/4348/effect.lua && make all
```

The test script is deliberately simple: it allows activation only if an opponent's face-up monster with >=2000 effective ATK exists; `target(ctx)` records that filtered collection using `ctx:select_target(eligible, 1)`; the native UI should prompt for **one** legal monster. On resolution, `ctx.targets[1]` is obtained from the original CardRef and `ctx:destroy(target)` calls the native destroy operation.

Expected scenarios:

| Scenario | Expected |
|---|---|
| No qualifying opponent monster | Activation unavailable |
| Opponent controls one qualifying monster | Native selection UI, that monster destroyed at resolve |
| Multiple qualifying monsters | Native UI restricted to qualifying ones |
| Candidate changes/replaced between scan and selection | Reject stale reference; no arbitrary replacement |
| Selected target leaves field before resolution | No destruction of replacement occupant |
| Activation with `cost(ctx)` too | `slot2` feasibility, `slot3` cost, then `slot4` selection; host contract tested but PSP behavior unconfirmed |

Useful PPSSPP log command:

```sh
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -aE '\[TF1M\].*(5G8.1|5G5 runtime READY|runtime failure|registry groups|hook install)' "$LOG" | tail -n 70
```

## Architecture and limits

- `target(ctx)` runs on the Lua worker after the native feasibility gate; returns an *explicit tagged selection request*, not an immediate selected card.
- The request contains exactly one `TF1_LUA_SELECT_TARGET` kind, cardinality 1 and a list of up to 10 validated field candidates.
- Lua sees simple snapshots. Private native serial/physical identity is never exported into editable Lua objects.
- `slot1` admits candidates only if their player/zone and physical serial still match the frozen request, and the existing native targeting eligibility check succeeds.
- `slot4` delegates actual selection to the original game (`select_target`), which owns CardRef storage.
- `resolve(ctx)` rebuilds `ctx.targets` from this effect's native CardRef operands. No global `targets` is shared between chain links.
- `ctx:destroy(target)` accepts only an object from `ctx.targets`, then the C callback rechecks that native operand before calling `effect_destroy`. It does not trust user-supplied Lua coordinates.
- Only **one** field target is supported in this release. Deck, hand, graveyard, multiple targets, selection-as-cost and selection during resolution remain unavailable.
- Error handling fails closed; this is a **native selection experiment**, not a new confirmed baseline until the PPSSPP test above succeeds.

## Host verification

```sh
make batch-check
```

The dedicated `tests/test_5g8_1_selection.py` tests candidate filtering, correct native slot1/slot4 hookup, a stale serial, invalid native target, resolved native destruction, refusal of unsupported select kinds, the exact on-disk example, and coexistence with dynamic LP cost. All previously shipped host regressions remain in the batch. No real PSPDEV compilation or PPSSPP UI validation was possible here.

## Next work

1. Verify `slot4` can display the native UI and preserve CardRefs in PPSSPP, including chain interruption.
2. Extend to `select_cost(cards,n)` with cost-phase native choice and payment semantics, not a targeted effect.
3. Extend to `select_card(cards,n)` using an actual resolution-time suspension and restart protocol.
4. Support multiple operands and card zones when the first native selection is confirmed.
