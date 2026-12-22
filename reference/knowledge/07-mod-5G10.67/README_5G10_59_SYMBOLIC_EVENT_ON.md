# TF1Effects — 5G10.59: exact symbolic `on` subscriptions

This is the default experiment when running **`make all`**. No feature flags required.
It extends the PPSSPP-proven 5G10.56 summon-trigger baseline; Standby is still an **unverified PSP runtime experiment**.

## Authoring: choose the exact native events

```lua
return effect {
    on = {EVENT.NORMAL_SUMMON, EVENT.STANDBY_PHASE},
    resolve = function(ctx) ctx:gain_lp(100) end
}
```

The array means **OR**: either listed native event can propose the effect. The engine checks actual event membership before calling `condition`/`resolve`. Event codes have distinct subscription bits. A card with `EVENT.FLIP_SUMMON` alone is NOT admitted during Normal or Special Summons.

Supported symbols:
- `EVENT.NORMAL_SUMMON` = native `0x06`
- `EVENT.FLIP_SUMMON` = native `0x07`
- `EVENT.SPECIAL_SUMMON` = native `0x08` (not a Fusion-only predicate)
- `EVENT.STANDBY_PHASE` = native `0x02` (the native Standby scanner retains its original eligibility gate)

Lists must contain 1–4 **distinct** supported event codes; extra keys, gaps, duplicates, mixed numeric/string forms and unknown symbols fail closed. `EVENT.UNKNOWN` raises a Lua error. Lua evaluates these constants to integers: literals like `6` are technically equivalent, but use symbolic names in authoring.

**Backward compatibility:** `on = "monster_summoned"` remains a *family* subscription for native Normal, Flip, Special; `on = "standby_phase"` subscribes to Standby; and the old `on = {"monster_summoned", "standby_phase"}` combines the two families. Other Lua plans with no `on` retain their previous handling. **Do not mix** these legacy strings with numeric `EVENT.*` list entries.

`condition(ctx,event)` is OPTIONAL. Use it only for extra rules, e.g. low LP, a monster on the opponent field or event-dependent constraints; `on` performs exact event selection. Every card still has **one native Group-1 registration**, not a record per subscribed event.

## Active vanilla batch: Elemental HERO only (levels 3 and 4)

All five are already in the vanilla EU game. No GIM or new cardinfo records; ID only in each `card.toml`, not the directory or Lua script.

| ID | HERO | LV | Exact events | Effect |
|---|---|---:|---|---|
| 6310 | Avian | 3 | Normal, Standby | +100 LP on either |
| 6311 | Burstinatrix | 3 | Special, Standby | +200 LP (Standby only if own LP < 4000) |
| 6312 | Clayman | 4 | Flip, Standby | +300 LP (Standby only if own LP < 4000 AND opponent controls a monster) |
| 6313 | Sparkman | 4 | Normal, Flip, Special, Standby | +400 LP; demonstrates no redundant condition |
| 6478 | Wildheart | 4 | Special, Standby | +500 LP (Standby requires an opponent monster); **verify original trap immunity in PPSSPP** |

See `examples/5G10_59_symbolic_hero_batch/BATCH_TEST_MATRIX.csv` for 40 host-verifiable cases (20 event/card pairs + 20 Standby state cases). These are diagnostic effects, not balanced card text. This build deliberately omits high-level Neos and avoids vanilla cards with original Group-1 registrations such as Bubbleman. The native G1 exclusion guard is preserved.

## Build and test (Fedora)

```bash
make all
```

The build uses PSPDEV in Docker but runs `tools/stage_cards.py` on the Fedora host, after PSP packaging; no Python 3 is required in PSPDEV. The active batch is staged at `release/PSP/PLUGINS/TF1Effects/cards/hero-*/` with five TOML/Lua pairs. Preserve your working 5G10.56 PRX before installing the 5G10.59 experiment.

Host tests, run **sequentially** (they share generated `build/` files):

```bash
python3 tests/test_5g10_59_symbolic.py
python3 tests/test_5g10_59_reject_on.py
python3 tests/test_5g10_58_multi.py
```

`test_5g10_59_symbolic.py` optionally accepts `--original /path/to/libduel_eng.prx --archive /path/to/original-project.zip` to verify the SHA-256, Standby branch signatures and card level/kind across all EU language archives. `make stage-cards` can complete packaging without recompiling the PRX.

## Experimental limitations

- Host C/Lua 5.4 tests PASS; PSPDEV PRX compilation and PPSSPP runtime have **not** been executed for 5G10.59 here.
- Normal, Flip, Special worked in PPSSPP in 5G10.56; exact symbolic `on` logic is new and needs runtime confirmation.
- Standby (`0x02`) is **not** yet PPSSPP-confirmed. The native `record+0x38` gate remains intact; an LP gain at Standby is not guaranteed until tested in game.
- This is **self-card** trigger coverage only. These event codes are NOT universal "any monster" observer events.
- A Special Summon by a Spell, monster effect or other source is still Special `0x08`; `EVENT.SPECIAL_SUMMON` does not identify Fusion-only/Ritual-only provenance.

Preserve all logs in console; no overlays.
