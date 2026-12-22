# Native off-field selection and getter bounds — 2026-11-15

Status: **static verified + host-only**. No new PPSSPP test, native event
family, Lua off-field pipeline or special-summon method is claimed.

## Actual REA observations

Official REA 6.9.0 `inspect-with-objdump`, using local PSPDEV cross-objdump in a
read-only container with `--network none`, produced:

- `ev_79b790d72a8794cd0a36fbc404429fe3611e9e9889cb8d9c5cb5984ab43d8294`,
  saved in `build/evidence/5g10_70/rea-offfield-selection.json`.
- `ev_b0083b75e92e16646b8ddc8a6e3aa248789c7ec82354bb3dad43f946c6cb6934`,
  saved in `build/evidence/5g10_70/rea-offfield-identity.json`.

Both completed with exit0, unchanged original artifact SHA, and no output
truncation. The provider command is caller-selected and its implementation is
unverified by REA. These are disassembly observations, not decompilation or
gameplay observations. The original EU SHA remains
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.

Reproduce the exact-byte audit and independent regression:

```bash
python3 tools/audit_offfield_selection.py originals/gmodule/libduel_eng.prx
python3 tests/test_offfield_operand_bounds.py \
  --original originals/gmodule/libduel_eng.prx
```

PASS: 62 exact instruction anchors, three native registration records, wrong
reference hash rejection and host getter ABI tests. The host test uses private
temporary allocations and two x86-64 functions placed behind disposable ABI
entry stubs; it never executes original PSP instructions.

## Implemented safety fix

The SDK `get_selected_off_field_card()` previously called native `A3118` for
any operand index, without checking that an operand was selected. `A3118`
itself does not read either `ctx+6` (`cardref_count`) or `ctx+7`
(`operand_count`) before accessing storage:

| Module offset | Word | Meaning |
|---|---|---|
| `A3118` | `28A10005` | indices below5 use inline halfwords |
| `A3124` | `00051040` | inline index times2 |
| `A3130` | `24420008` | inline operand array at context+8 |
| `A3134` | `00451021` | overflow base plus caller index |
| `A3138` | `2443FFFB` | subtract five inline slots |
| `A3140` | `3062007F` | 128-entry overflow ring mask |
| `A3164` | `94420000` | read operand without existence check |
| `A3168` / `A3170` | `00021480` / `000215C2` | extract private nine-bit identity |

An absent/stale halfword could therefore be interpreted as a physical identity
and resolve to an unrelated live card. Identity0 cannot safely serve as an
absence sentinel.

The SDK now rejects before either native call when the requested index lies
outside either count, when CardRefs exceed total operands, or when the total
operand count exceeds `5+128=133`. The latter is a defensive unique-addressing
capacity derived from the native layout, not an alleged original card's
selection cardinality. Indices beyond that capacity alias the ring. Legitimate
inline indices0/4 and overflow indices5/132 retain their native resolution.
Null context/output still return `INVALID_ARGUMENT`; absent or malformed
references return `TARGET_UNAVAILABLE`.

The test proves that rejected cases make zero native reader/resolver calls,
and that valid references resolve the **current** zone index after compaction.
Wrong expected zone, failed physical lookup, and engine absence are covered.
Compiling the same regression against a temporary copy with the new guard
removed fails, confirming a concrete pre-fix regression.

## Native selection topology

The SDK has a genuine multi-zone selector, `select_off_field_cards()`, using
`A45F8`. It differs from the field target selector `A4330` and the field
slot1 callback `(ctx,player,position)` used by current Lua `ctx.targets`.

`A45F8` reads selector phase module `10CF98`, computes native parameter with
`A4394(ctx)`, and follows these phases:

1. Phase0 clears context counts at `A4654`/`A4660`, calls
   `B8C28(player,carrierID,parameter)` at `A466C`. With candidates, it requests
   native prompt `4589C(player,0x5E)`, advances to1 and returns0.
2. Phase1 calls `470F0(player,6,carrierID,parameter)` at `A46CC`, advances to2
   and returns0. Mode6 is the original single-card UI.
3. Phase2 obtains the chosen entry through `47334`, its zone through `4736C`,
   derives owner and nine-bit serial from the descriptor, and calls
   `A300C(ctx,owner,zone,serial)` at `A473C`. It then returns1.

Important negative: phase0 with zero candidates returns **1** for ordinary
groups (`A4690`), and **-1** for its group2 case (`A4694`). Therefore positive
selector completion alone does not prove a CardRef exists. A safe one-card
adapter must require exactly one CardRef and one operand before resolution.
The native selector also clears existing references, so appending it after a
field selection is a different contract (`native_append1`), not this pipeline.

`A300C` tracks CardRefs and forwards the selected owner, zone and serial to
native command helper `C45C8`. `A3118` subsequently extracts the identity;
`DEA14` searches live collections and returns `player | zone<<8 | index<<16`.
The Graveyard path returns zone `0x0E` at `DEB14`, Deck returns `0x0D` at
`DEBD4`, Fusion Deck `0x0C` at `DEC34`, and Hand `0x0B` at `DECC4`.
No match returns `0x1000` at `DED98`, outside the SDK's valid zones. The SDK's
zone-specific getter rejects a card that has moved to a different zone; it
does not persist an unstable collection index or compare printed card IDs.

## Original positive and negative examples

Monster Reborn, ID4842, has registration words at **file offset** `10119C`:
`[4842,804F8,0,68F08,0,A45F8]`. Slot1 is absent, slot4 is the native
multi-zone selector. Its separate candidate registry row at **module address**
`10B0B0` is `[4842,ADBCC]`.

`ADBCC` scans both Graveyards, applies its original card-property predicate
at `ADC20` and native Special Summon legality `E9A88` at `ADC38`, then adds
`B88B4(player,0x0E,index)` at `ADC50`. The two-player loop is explicit at
`ADC70..ADC78`. This proves native pool/legality separation; it does not
authorize copying Monster Reborn's complete effect for unrelated actions.

`B88B4` copies the source descriptor and stores the parallel source-zone value:
Graveyard branch `B89CC..B8A14`, Hand branch `B8A8C..B8AD4`. It keeps the
physical descriptor, rather than replacing it with printed ID or list index.

Counterexample: Confiscation, ID4900, has registration at **file offset**
`10161C`: `[4900,8199C,0,68B88,5C3F8,A4958]`. Its different native Hand UI
must not be conflated with `A45F8` merely because both eventually select a
hand card. More generally, an effect can have a native slot4 but no field
slot1, while Lua's existing field target pipeline specifically requires slot1.

## Concrete blocker and minimal next contract

`tf1_candidate_registry.c::custom_enumerator()` currently looks only at
compiled C `Tf1Card` entries. Default `TF1_LUA_NATIVE_V2` supplies no such
card enumerator. Calling the SDK selector directly for a Lua carrier would
therefore consult the original candidate registry by **carrier ID**, producing
that original card's pool or no pool. Wrapping the SDK without adding the Lua
plan-backed enumerator is not a valid implementation.

A narrow implementable first extension is an explicit **static**, single-card
off-field selector, initially own Hand or own Graveyard with an optional
existing native card-kind predicate. It needs:

- A validated plan-backed enumerator routed through the existing scoped
  candidate registry and `candidates_add_from_zone`, independent of carrier ID.
- Group0/3 topology with slot1 absent, slot2 retaining authored condition/cost
  feasibility plus candidate count and returning2 to bypass a field scan,
  and slot4 calling the native multi-zone selector.
- Completion validation requiring one native CardRef/operand; no reconstruction
  of references from worker data or global selected-card state.
- Resolution using the fixed zone-specific SDK getter and explicit selected
  operations. Current field `ctx.targets` userdata must not masquerade as
  off-field cards.

This avoids requiring arbitrary off-field Lua snapshots or exposing hidden
cards to the worker. A general function-based zone filter and off-field
`ctx.targets` need separate typed snapshots/references, visibility rules,
cardinality validation and native revalidation. Such a broader pipeline is
not implemented or claimed by this audit.
