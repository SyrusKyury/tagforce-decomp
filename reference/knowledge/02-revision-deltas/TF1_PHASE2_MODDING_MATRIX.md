# Yu-Gi-Oh! GX Tag Force 1 EU — Phase 2 Modding Matrix

Status: static reverse-engineering working specification, oriented to adding new cards rather than reproducing every internal rule.

## Principle

For a new card, separate four independent layers:

1. **Static card data** — `CARD_IntID`, `CARD_Prop`, text, genre metadata, artwork.
2. **Play / summon capability** — generic core rules and, where necessary, summon-procedure registries/dispatchers.
3. **Native effect registration** — main 24-byte records and optional secondary registrations.
4. **New MIPS code** — required only when the desired behavior cannot be expressed by reusing an existing native procedure/effect callback package.

## Common core already reusable

- Monster Normal Summon: action mask `0x10`.
- Monster Set: action mask `0x40`.
- Self Special Summon from hand: action mask `0x04`.
- Spell/Trap Activate: action mask `0x08`, action code `3`, converging on the normal effect lifecycle.
- Spell/Trap Set: action mask `0x80`, action code `7`, generic placement through the `CMD 0x50` family.
- Monster live placement/instantiation: `CMD 0x4F` family.
- Summon events: Normal `0x1F`, Flip `0x20`, Special `0x21`, Set `0x09`.
- Effect lifecycle: activation feasibility (`slot2`, optionally `slot1`) then preparation/context/resolution (`slot3 -> slot4 -> slot0`).
- Valid proper-summon / revival-history marker: persistent descriptor bit `0x4000`, set by the common valid-summon continuation and checked by revival legality for relevant classes.

## Card-type matrix

| New card type | Static data | Additional Phase-2 patching | Native effect registration | New MIPS for summon/play? | New MIPS for card effect? | Modding status |
|---|---|---|---|---|---|---|
| Normal Monster | New DB/internal record, `kind=0`, Attribute/Type/Level/ATK/DEF, text/artwork | None for standard Normal/Tribute Summon/Set | None | **No** | None | Ready |
| Ordinary Effect Monster | `kind=1` + monster properties | None if normally summonable | Main/secondary package according to effect | **No** for summon | **Usually yes**, unless reusing an existing exact callback package | Ready for Phase 3 |
| Self-Special Monster using existing procedure family | `kind=1`, normal metadata; Genre 32/33 for catalog consistency when appropriate | Add Card ID to Normal/Set restriction classifier; self-special availability classification; execution dispatch; optional `Card ID -> predicate/enumerator` registry entry | Only for its non-summon effects | **No** if existing procedure/predicate is reusable | Only for additional effects | Ready for supported families |
| Self-Special Monster with new material predicate but existing procedure flow | Same as above | Same dispatch additions + new registry callback | Only for non-summon effects | **Small new MIPS predicate** | As required | Architecture ready |
| Completely new self-Special procedure | Same as above | New availability logic and/or new procedure coroutine plus dispatch entries | Only for non-summon effects | **Yes**, but placement/event/history core remains reusable | As required | Advanced |
| Standard non-effect Fusion | `kind=2` | Add one 8-byte Fusion recipe record | None | **No** | None | Ready |
| Standard effect Fusion | `kind=3` | Add Fusion recipe | Effect main/secondary records as needed | **No** | **Yes/reuse** for effect | Ready for Phase 3 |
| Contact Fusion / 4+ material / exceptional Fusion | `kind=2/3` | Standard recipe table is insufficient; dedicated procedure path needed | As applicable | **Likely yes** | As applicable | Advanced / deferred |
| Standard non-effect Ritual Monster + Ritual Spell | Monster `kind=4`; Spell `kind=13`, `icon=6` | Add packed Ritual recipe; give Ritual Spell generic Ritual effect registration | Generic Ritual Spell package | **No** | None for monster; no new MIPS for standard Ritual Spell | Ready |
| Standard Ritual Effect Monster + Ritual Spell | Monster `kind=5`; Spell `kind=13`, `icon=6` | Same Ritual recipe setup | Ritual Spell generic package + monster effect records | **No** | **Yes/reuse** for monster effect | Ready for Phase 3 |
| Custom Ritual Spell with nonstandard selection rule | `kind=13`, `icon=6` | May require additional generic-rule extension | Main/secondary | Possibly | Yes if rule/effect is novel | Advanced |
| Normal Spell | `kind=13`, `icon=0` | None for basic play/set/cleanup | Main record; secondary only if event windows require it | **No** | **Yes/reuse** | Ready for Phase 3 |
| Quick-Play Spell | `kind=13`, `icon=5` | Core already handles subtype timing/set-turn restrictions | Main + secondary as required | **No** | **Yes/reuse** | Ready for Phase 3 |
| Continuous Spell | `kind=13`, `icon=4` | Core persistence is generic | Main/secondary for ongoing effect | **No** | **Usually yes/reuse** | Ready for Phase 3 |
| Equip Spell | `kind=13`, `icon=3` | Core persistent/equip lifecycle and relation primitives available | Main record with target/context; secondary if needed | **No** | **Usually yes/reuse** | Ready for Phase 3 |
| Field Spell | `kind=13`, `icon=2` | Core recognizes Field lifecycle | Main/secondary for continuous behavior | **No** | **Usually yes/reuse** | Ready for Phase 3 |
| Ritual Spell | `kind=13`, `icon=6` | Ritual recipe + generic Ritual package | `slot0=0xAC4A8`, `slot2=0xAC410`; normal family uses `secondary.g3=0x15B3C` | **No** for standard Ritual | No, if standard Ritual behavior | Ready |
| Normal Trap | `kind=14`, `icon=0` | Core handles Set and normal set-turn activation restriction | Main + secondary registration for activation window/effect | **No** | **Yes/reuse** | Ready for Phase 3 |
| Continuous Trap | `kind=14`, `icon=4` | Core persistence generic | Main/secondary according to continuous/trigger behavior | **No** | **Usually yes/reuse** | Ready for Phase 3 |
| Counter Trap | `kind=14`, `icon=1` | Core recognizes Counter timing class in response machinery | Main + appropriate secondary/event registration | **No** | **Yes/reuse** | Ready for Phase 3 |

## Standard Fusion recipe format

Table base observed: `libduel_eng` VA `0x10ACB4`.

Vanilla: 94 records × 8 bytes.

```c
typedef struct FusionRecipe {
    uint16_t fusion_monster_id;
    uint16_t material_1;
    uint16_t material_2;
    uint16_t material_3;
} FusionRecipe;
```

Material specification rule observed in the validator:

- `material_spec < 21`: match Monster Type selector.
- otherwise: exact/specific card material path.
- `0` is unused material slot.

The vanilla standard table covers two- and three-material recipes. Exceptional Fusion families such as Contact Fusion and recipes requiring more than three material specifications use other machinery.

### Expansion strategy

Do not insert into the original data region. Copy the table to appended PRX space, append new recipes, patch the lookup base and record count, and preserve old virtual addresses.

## Standard Ritual recipe format

Table base observed: `libduel_eng` VA `0x10AFAC`.

Vanilla: 26 nonzero recipes + zero terminator.

```c
uint32_t ritual_recipe;

ritual_monster_id =  ritual_recipe        & 0x1FFF;
ritual_spell_id   = (ritual_recipe >> 13) & 0x1FFF;
required_level    = (ritual_recipe >> 26) & 0x3F;
```

All 26 vanilla packed levels match the corresponding Ritual Monster's `CARD_Prop.level`.

The standard Ritual Spell family uses the shared main package:

```text
slot0 = 0xAC4A8
slot1 = 0
slot2 = 0xAC410
slot3 = 0
slot4 = 0
```

and normally `secondary.g3 = 0x15B3C` (with card-specific exceptions such as Black Illusion Ritual).

### Expansion strategy

The original table is immediately followed by another data region, so relocate/copy it to appended PRX space, append recipes and a zero terminator, and patch the small set of base references.

## Existing self-Special procedure framework

A central sorted registry at VA `0x10B018` is accessed through binary lookup `0xB8B58`; wrappers `0xB8BC8` and `0xB8C28` call the selected callback. The registry is more general than summon materials alone: it is best treated as a `Card ID -> candidate/resource enumerator/predicate` registry.

For the Aqua Spirit / elemental family, callback `0xAF634` is parameterized by the summoned card's Attribute. This allows the same native callback to serve multiple cards.

A practical clone-family self-Special addition therefore needs, at minimum:

1. static DB/card resources;
2. Normal/Set restriction classifier entry;
3. self-Special availability dispatch entry;
4. procedure classification entry;
5. execution dispatch entry;
6. registry entry when the procedure uses the candidate/resource registry;
7. no custom placement implementation: the generic summon continuation handles the live-card placement and valid-summon history marker.

## Spell/Trap lifecycle contract

- **Set** is an engine operation; no effect callback is needed merely to place a Spell/Trap.
- **Activate** goes through generic timing/legality checks and then the per-card effect package (`slot2`, optional candidate `slot1`, then `slot3/slot4/slot0`).
- `icon` is gameplay metadata, not cosmetic: Counter, Field, Equip, Continuous, Quick-Play and Ritual are branched on by core code.
- Post-resolution persistence is generic for Field/Equip/Continuous; Normal-like cards normally enter cleanup. A small set of vanilla cards with unusual persistent behavior is hardcoded as exceptions.
- A new ordinary Spell/Trap should not implement its own physical Set/activation/cleanup machinery.

## Proper-summon / revival-history contract

The persistent packed card descriptor uses the low 13 bits for Card ID and stores runtime history in high bits. Bit `0x4000` is propagated from the valid-summon context and is checked by revival legality for relevant Fusion/Ritual/summon-restricted cards.

For modding, treat:

```c
#define CARD_HISTORY_REVIVAL_ELIGIBLE 0x4000
```

as the operational contract. The exact original Konami symbolic name is unknown. If a new special procedure returns through the same valid-summon continuation as existing proper self-Special/Fusion/Ritual paths, the core should set/preserve the marker automatically.

## What Phase 2 does NOT need to solve before Phase 3

The following can be deferred until a requested custom card needs them:

- every unused/static enum value;
- every summon-history bit other than the revival contract needed for standard proper summons;
- every Contact Fusion and 4+ material Fusion variant;
- every unusual self-Special procedure family;
- exact semantics of all Toon/Spirit/Union hardcoded lifecycle exceptions;
- every unusual Normal Spell/Trap that remains on the field despite a nonpersistent icon;
- internal names of the engine functions.

## Phase-2 completion criterion for PSP Modding Studio

Phase 2 is sufficient for a first card-creation patcher when it can generate/patch these independently:

- static card database/resources;
- standard Normal/Tribute Summon and Set;
- reuse of an existing self-Special procedure family;
- standard Fusion recipes (2-3 material specs, including Monster Type selector);
- standard Ritual recipes + generic Ritual Spell registration;
- generic Spell/Trap Set and subtype lifecycle;
- native effect registration hooks to be filled by Phase 3;
- proper-summon/revival-history contract through the common continuation.

At that point, the main remaining obstacle to arbitrary new cards is no longer how the card is played or summoned. It is how to create and register **new effect logic**, which is Phase 3.
