# TF1Effects — 5G10.27 — Native Normal Summon selector (experimental)

**Base:** 5G10.20 A/B source. **Target:** TF1 EU native `libduel_eng.prx` with SHA-256
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.

## Technical finding

`0x20530` uses a procedure selector to call `0x1D910` in one branch (selector value 1).
`0x1D910`, after checking native state and a field-position predicate via `0xE0B38`,
compares the operation's Card ID to an inlined catalog. Breaker (5655) is compared
at `0x1E684`, Hannibal (4750) at `0x1E720`. Both branch to `0x1E84C`.
`0x1E854` constructs the original base request `0x0C200000`, containing **event 6,
group 1**, and `0x1E890` calls `0x49E40`.

**This is a native candidate path, not an unconditional guarantee that a Normal
Summon always causes an accepted activation.** Earlier state checks, the native
feasibility chain and callback predicates can reject the request. The operation
selector label Normal Summon comes from the native Breaker/Hannibal behavior;
full reachability for every operation remains an empirical question.

## Opt-in custom test

This sample uses a *separate* disposable Card ID **6834**, never the known Fusion
Effect **6830**. Do not try to Normal Summon 6830: it is a Fusion Monster. Confirm
6834 is unused in **your own** card folders/decks. The EU original registry does
not contain Card ID 6834, but that cannot guarantee your local custom namespace.

To run the optional experiment:

1. Back up PPSSPP saves and the known-good TF1Effects PRX.
2. Copy `examples/5G10_27_6834/card.toml` and `effect.lua` to `cards/6834/`.
   Add suitable external GIM images as required by your current custom-card
   installation; the example does not contain artwork. Add 6834 to a test deck.
3. Run the host checks with `make test-normal-trigger`. If you have the original
   `libduel_eng.prx`, use the stronger version:

   `make test-normal-trigger ORIGINAL_DUEL_PRX=/path/to/original/libduel_eng.prx`

4. Compile using PSPDEV/Docker on your machine:

   `make probe NATIVE_NORMAL_TRIGGER_PROBE=1 NORMAL_PROBE_CARD_ID=6834 FUSION_AB_VARIANT=1 FUSION_OBSERVER=0 SUMMON_ROUTE_PROBE=0`

5. Install `build/TF1Effects_UNIFIED_PROBE.prx` as the PPSSPP plugin, using the
   installed name `TF1Effects.prx`, then fully restart PPSSPP.
6. The startup console should show `[TF1NORMAL] prepared=1 card=6834` and
   `[TF1NORMAL] install=0 site=1E684`. If not, do not draw conclusions from the
   duel test. In the log, the native comparator match increments `matched`,
   callback `slot2` increments `checks`, and callback `slot0` increments `resolves`.
7. In a controlled duel, Normal Summon 6834 and note whether +1000 LP occurs.
   Send it to the Graveyard and Special Summon it via Monster Reborn. The same
   effect should **not** resolve for code 8 via this normal-only registration.
   Test native Breaker after Normal vs Special Summon as an additional control.
8. Capture logs with `bash tools/snapshot_5g10_27_normal.sh N_before`,
   `... N_normal`, `... N_reborn` and optionally `... N_breaker`.

**Runtime result NOT claimed:** only static MIPS, host C and cross-assembler checks
have been completed in the current environment. PSPDEV and PPSSPP are not
available here; do not treat this package as runtime-validated.

### What changes, and what does not

- Compile-time **default off**: `NATIVE_NORMAL_TRIGGER_PROBE=0`, `NORMAL_PROBE_CARD_ID=0`.
- Only one explicit custom ordinary Effect Monster (`kind="effect"`, on
  `monster_summoned`, Group 3 runtime plan without cost/target) may be admitted.
- The trampoline recreates the native `$v1` assignment (not `$a0`); the original
  Breaker ID 5655 still follows its exact native branch; all other
  original IDs continue to the original comparison list at `0x1E690`.
- The code does **not** add an event to the engine or globally redefine
  `on = "monster_summoned"`. This is a diagnostic, not the final trigger DSL.
- Original native group 1 is populated with one matching custom `slot0`/`slot2`
  pair. `slot2` requires event6; `slot0` requires event6 and no selected native
  card refs; neither allows costs/target selection.
- The prior 5G10.20 Fusion/Special path remains unchanged; `FUSION_AB_VARIANT=1`
  selects the PPSSPP-tested positive predicate for eligible Fusion cards.

### Limits and next reverse targets

If the Normal Summon candidate is logged but slot2 is never reached, inspect
`0x1E84C -> 0x1E890 -> 0x49E40`, the context formation and original feasibility.
If slot2 is reached but rejected, inspect native context mapping, group and plan.
If resolved only after a Special Summon, inspect other general event producers;
the normal hook does not necessarily explain every producer.

The next evidence should discriminate native `0x06`, `0x07` (Flip), `0x08`
(Special) and manual Group 3 activations, using the same ID/registration-level
controls. This milestone does **not** establish the complete semantics of all
summon methods, timings or chain resolution.
