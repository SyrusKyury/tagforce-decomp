# TF1Effects 5G.8.6 — Negative-path consolidation

**Status:** host tests PASS; positive 5G.8.5 condition + dynamic LP cost + native Lua target selection + destroy was confirmed live in PPSSPP by the user on 2026-11-03. **The negative-path cases in this release are not yet live-tested in PPSSPP.**

This release starts with the full **5H.0 Startup Console** sources (which already include 5G.8.5 gameplay), and retains its console-only diagnostics. No popup, UI hooks, new dependencies or new build switches. Use the same `make all`.

## What changed

1. **Valid empty target sets are now successful Lua query replies.** `ctx:select_target({}, 1)` does not disable the card and does not create a target. Native `slot1` rejects every field candidate. This is no longer reported as a synthetic Lua failure.
2. **Cache empty target results.** The existing 5G.8.5 native snapshot cache can memoize a validated empty selection reply. Repeated slot1 checks against an unchanged duel snapshot do not repeat the Lua worker request. A changed monster, LP snapshot, event, context or duel generation forces a fresh query; every candidate still goes through native CardRef/target-legality validation.
3. **Extended the existing C/Lua host regression suite** with a genuinely empty field, non-eligible ATK, face-down monster, native eligibility rejection despite cached Lua success, new target after absence, stale selected CardRef after physical replacement, non-payable cost after feasibility, false condition clearing an old cost, source-event change, duel boundaries, and no double payment.
4. No changes to `A4330`, `slot4`, selected CardRef persistence, the known-good `slot0` resolver, the cost payer, or source-card registration. No changes to the Lua API.

## What a missing target means

The *native engine* performs activation admission. `slot2` checks `condition(ctx)` and feasibility of `cost(ctx)`; `slot1` checks whether any target described by `target(ctx)` is actually selectable. `slot3` must only be reached after the engine admits the activation. The host tests validate the callbacks and emulate that ordering; they **cannot independently prove PPSSPP's actual callback scheduling in the negative case**. This is the principal live test still needed.

An empty candidate list does not constitute a Lua error. An invalid or missing `select_target` request still does. No duplicate `any(monsters, ...)` is required in `condition(ctx)`.

## Reproduction in PPSSPP

Use the **unchanged** sample `examples/5G8_5_4348/effect.lua` and compile:

```sh
mkdir -p cards/4348 && cp examples/5G8_5_4348/effect.lua cards/4348/effect.lua && make all
```

Install the built PRX and the card script from `release/PSP/PLUGINS/TF1Effects/` and fully restart PPSSPP. Test with Dian Keto (4348). The script's condition is `player.lp > 4000`, cost is 200 LP when starting at >=4700 LP and 100 LP otherwise; target is a face-up opponent monster with at least 2000 effective ATK.

| Scene before activation | Expected PPSSPP behavior |
| --- | --- |
| 5000 LP, opponent face-up 2500 ATK | Can activate; pay 200 LP once; select and destroy monster; Dian Keto goes to GY (already confirmed for the combined positive path) |
| 4300 LP, opponent face-up 2500 ATK | Can activate; pay 100 LP once; select and destroy |
| 4000 LP, opponent face-up 2500 ATK | Cannot activate; LP unchanged |
| 5000 LP, opponent has **no monsters** | Cannot activate; no cost charged |
| 5000 LP, only opponent face-up 1500 ATK | Cannot activate; no cost charged |
| 5000 LP, only opponent face-down monster | Cannot activate; no cost charged |
| 5000 LP, initially no valid target, later opponent places an eligible target | The card should become activatable without reloading Lua or restarting the duel |
| Selected target leaves the field before resolution | No accidental destruction of any replacement card in the same zone; original native CardRef revalidation applies |

The remaining two corner cases (LP changing after the feasibility check, and stale refs while a chain resolves) are covered by *host-only* callback tests rather than a provided deterministic in-game demonstration. In PPSSPP, their correct behavior depends on the game's native scheduling and chain rules; do not infer new gameplay semantics from the host simulation.

For a short log excerpt:

```sh
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -aE '\[TF1M\].*(5G8\.4|5G8\.5|5H\]|runtime failure|load failed)' "$LOG" | tail -n 150 > negative_validation.txt
```

## Host validation

- `TF1_BATCH_METADATA_READY=1 python3 tests/test_5g8_5_combined_pipeline.py` — positive 5G8.5 and negative 5G8.6 integration tests in a shared C/Lua harness.
- `make batch-check` — cumulative host tests including this suite and 5H.0.

`make all` still requires PSPDEV/Docker on the user's development machine; no PSP compilation or PPSSPP runtime validation was performed by the assistant for the negative scenarios.

## Scope boundaries

The combined path remains limited to **Dian Keto 4348, group 0**. `select_cost` and `select_card` are still not implemented as playable native selection backends, and `select_target` is still exact-one/field-only. No automatic generalization to other Card IDs has been asserted. The next separate milestone is 5G.9, replacing the hard-coded Dian Keto dispatch with a card-agnostic registry while retaining this known-good native selector ABI.
