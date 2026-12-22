# TF1Effects — 5D.3: TOML v2 symbolic metadata (experimental)

Based on **5D.2 Shared Native Archetypes**. This release changes the authoring schema,
**not** the packed Konami CARD_Prop representation, the existing Fusion/Ritual tables,
Rental persistence or the shared native archetype bridge. It has **no v1 TOML
compatibility**. **PPSSPP runtime testing remains required**; host tests have been run.

## Copy/paste example

```toml
schema_version = 2
id = 6831
name = "Bastian Swa"
description = "A \"legendary\" dragon.\nIts power is infinite."
password = "33333333"
restriction = "unlimited"
archetypes = ["elemental_hero", "shadow_dragon"]
tags = ["fusion_material"]

[properties]
kind = "normal"
attribute = "fire"
type = "dragon"
level = 4
icon = "normal"
rarity = 0
atk = 1000
def = 1200
```

The `archetypes` key is optional: omit it or set `archetypes = []` for
**no additional archetype memberships**. Each custom archetype uses a canonical
lowercase snake_case name (ASCII, <=63 characters) and a deterministic,
domain-separated FNV-1a 64-bit key. Native names are resolved by a fixed
25-entry catalog; the runtime hook for a native archetype is installed only if
at least one loaded custom card declares it. Unknown valid names are accepted
as custom archetypes, and hash collisions are rejected when publishing cards.
Key values are internal, not manually assigned in the TOML or saved on disk.

`description` supports TOML basic-string escapes `\"`, `\\`, `\n`, `\t`,
`\r`, `\b`, `\f` and actual multiline content:

```toml
description = """
This monster says "Hello!"
First line of ability.
Second line of ability.
"""
```

Sample for the currently tested custom card 6831: `examples/5D3_symbolic_6831/card.toml` (metadata only; keep your existing GIM assets).

The initial newline directly after `"""` is removed as in TOML. Descriptions
are decoded exactly once during load; their UTF-8 bytes are converted to
UTF-16LE by the existing CardInfo overlay. Maximum decoded description size
is 2047 bytes, name 127 bytes, and each `card.toml` file 8192 bytes. This is a
strict **supported TOML subset**, not a general TOML parser (e.g. TOML Unicode
`\uXXXX` escapes and multiline backslash folding are not currently supported).
An invalid escape rejects the whole card instead of silently corrupting text.

## Symbolic fields: exact canonical values

`[properties].kind`:

| Native value | TOML | Native value | TOML |
|---:|---|---:|---|
| 0 | `normal` | 1 | `effect` |
| 2 | `fusion` | 3 | `fusion_effect` |
| 4 | `ritual` | 5 | `ritual_effect` |
| 6 | `toon` | 7 | `spirit` |
| 8 | `union` | 9 | `token` |
| 13 | `spell` | 14 | `trap` |

`attribute` (monsters): `none`, `light`, `dark`, `water`, `fire`, `earth`,
`wind`, `divine`. Internal `spell`/`trap` sentinels also have names but
attribute should not be set in Spell/Trap TOMLs.

`type` (monsters): `none`, `dragon`, `zombie`, `fiend`, `pyro`,
`sea_serpent`, `rock`, `machine`, `fish`, `dinosaur`, `insect`, `beast`,
`beast_warrior`, `plant`, `aqua`, `warrior`, `winged_beast`, `fairy`,
`spellcaster`, `thunder`, `reptile`, `divine_beast`.
Internal `spell`, `trap`, `ticket` sentinels are mapped, but should not be
used as monster types for ordinary cards.

`icon`: `normal`, `counter`, `field`, `equip`, `continuous`, `quick_play`,
`ritual`. Spell/Trap icons affect native game rules and timing; not just looks.

`restriction`: `unlimited`, `limited`, `semi_limited`, `forbidden` (already
symbolic in 5D.2). `tags`: unchanged string array. Numeric quantities (`id`,
`level`, `atk`, `def`, `rarity`, `required_level`, ritual `spell`) remain numeric.
The original binary values are listed here for diagnostic reference only:
**numeric kind/attribute/type/icon values are not accepted** in TOML v2.

## Native archetype catalog (canonical slugs)

| ID internal | Canonical TOML name | ID internal | Canonical TOML name |
|---:|---|---:|---|
| 1 | `toon` | 2 | `archfiend` |
| 3 | `gravekeeper` | 4 | `guardian` |
| 5 | `dark_scorpion` | 6 | `amazoness` |
| 7 | `ninja` | 8 | `lv` |
| 9 | `elemental_hero` | 10 | `elemental_hero_subset` |
| 11 | `destiny_hero` | 12 | `ojama` |
| 13 | `batteryman` | 14 | `dark_world` |
| 15 | `b_e_s` | 16 | `ancient_gear` |
| 17 | `sphinx` | 18 | `machina` |
| 19 | `harpie` | 20 | `roid` |
| 21 | `vehicroid` | 22 | `chrysalis` |
| 23 | `neo_spacian` | 24 | `white_knight` |
| 25 | `phantom_beast` | — | — |

The numeric IDs above are **private internal classifier indices**, not TOML
input. The 5D.2 shared PRX stub bridge is retained. Effects in other modules
may require independent hooks; do not assume unlimited runtime coverage.

## Fusion material syntax in THIS release

Numeric materials remain **specific card IDs** (>=21), e.g. `[6105,6106]`.
A native monster Type selector can now be written as a string, e.g.:

```toml
[[fusion.recipes]]
materials = [6105, "type:warrior"]
```

`"type:<monster_type>"` currently supports original vanilla selectors 1..20
(`dragon`..`reptile`). It compiles into the same native 16-bit table already
supported by 5B.1, without any change to the Fusion engine.

**Important: `"archetype:elemental_hero"` and custom archetype fusion
materials are NOT implemented by this release.** They are deliberately
rejected until the Fusion eligibility/selection hooks are verified in-game.
An archetype declared on the card itself (`archetypes = [...]`) works as metadata
and uses the existing 5D.2 bridge; it does *not* automatically become a fusion
material selector.

## Installation and tests

- Update ALL `cards/<id>/card.toml` files manually to `schema_version = 2`.
  This package intentionally does not parse or migrate v1 at runtime.
- Keep custom `cardh.gim`, `cardm.gim`, `thumbnail.gim`, and
  `custom_unlocks.dat` in place.
- Recompile with the 5D.2 build flags: `DYNAMIC_CARDS=1`,
  `NATIVE_RECIPES=1`, `RENTAL_PERSIST=1`, `NATIVE_ARCHETYPES=1`, etc.
  See `README_5D2_SHARED_ARCHETYPES.md` for the full prior build recipe.
- Test host parser: `./tests/run_toml_v2.sh`.
- Test shared native bridge: `./tests/run_archetypes_5d2.sh`.
- Test dynamic overlay: `./tests/run_dynamic_5a2.sh`.

This release retains the previous PSP PRX build workflow, but no PPSSPP
runtime test or full PSPDEV PRX build is claimed here. Keep the confirmed
5D.1 (and 5C.0) as fallback until the 5D.2/5D.3 changes are tested on PSP.
