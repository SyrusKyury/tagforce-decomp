# Card folders · proposed schema 1

## One folder per card

Under `duel-engine/cards/` every direct child represents one card. The folder name is a human label. The stable ID in card.toml determines identity. Never require a mode flag, a list of scripts, a second manifest, a numeric alias or a separate folder hierarchy for imported cards.

On first import, extract supported definitions from the player's authorized local copy. Give each a visible folder with editable card.toml and available art. Preserve original resources outside discovery for reset. Use a private importer index for edition, source ID, local hashes, generated file versions and unresolved fields. The game must work with a rebuilt index. Store no user edits exclusively in that index.

The browser presents this same logical tree through import, inspect and export. Desktop exposes its effective directory and supports opening it. Importing a folder must never execute scripts with filesystem privileges.

## From folders to the engine

`duel/content/compile/compile_catalog.py` turns the valid folders into one catalog file and lists the refused ones. `duel/catalog` reads that file
at run time and runs the scripts. See [CARD-AUTHORING](CARD-AUTHORING.md).

## Author workflow

1. Copy the [example definition](examples/sky-dragon/card.toml) and [continuous effect](examples/sky-dragon/effect-dragon-power.lua) into a single child folder. Choose a unique ID when cloning. The example uses a synthetic pack. Without it only the distribution link produces a warning.
2. Edit the card in place. Drop in optional media. Request validation from the catalog screen. Report the exact file and actionable correction before activation.
3. Inspect the resulting card, its pack membership and behavior sources. Activate the validated generation between duels. Ownership and deck legality still apply.
4. To change an imported card, edit its existing folder. Preserve its ID. Changing art or ATK keeps its existing C effects. An additional listener must pass the binding checks. An imported rule that cannot safely change is read-only with a reason.
5. To remove an authored card, remove its folder and reload. Keep unresolved deck references visible and repairable. To restore an imported card, choose Reset, preview changed files and back up edits before regeneration. A missing imported folder falls back to the local original with a warning. Never silently overwrite existing edits on a language change, update or reimport.

## Files and identity

| Name | Interpretation |
|---|---|
| card.toml | Required complete definition. See section 7 of the [specification](TF1-Duel-Engine-Specification.md) |
| artwork.* | One optional image. Animated formats require a verified decoder |
| summon.* and attack.* | One optional video per cue. The summon video is independent of summon rules |
| effect-KEY.lua | One behavior per file. KEY is the stable local effect name |
| summon-KEY.lua | One summon recipe or procedure per file |
| ai.lua | Optional decision hints |

Use lowercase ASCII letters, digits and hyphens for KEY, starting with a letter. Treat a renamed key as a migration. Warn about unknown files and unsupported media. Reject ambiguous script keys. Detect duplicates after case folding and normalization before opening files. Reject links escaping a folder. Ignore scan order for priority.

An imported ID belongs to an edition-specific reserved namespace. One valid edited definition replaces its own generated data in memory. An unauthenticated reserved ID never creates a new card. Reject all conflicting definitions for one ID. Retain the trusted original if available and report affected decks. Never infer identity from display name, scan order or a reused slot.

## Optional behavior replacement

An ordinary script adds a behavior only at a verified free capability. A reviewed replacement requires one explicit declaration in the same card.toml. The following example associates effect-welcome.lua with a synthetic existing capability.

```toml
[replace.welcome]
binding = "original.100/summon-recovery"
revision = "fixture-v1"
```

Without a matching script, target, revision and complete interception evidence, reject this edit before play. An occupied capability never changes automatically. An incompatible required binding blocks the affected replay or deck. See [promotion rules](MIGRATION-STRATEGY.md).

## Importing prior work

An offline converter can translate a verified TF1Effects vanilla_effect entry into a proposed change to the matching card folder. Confirm edition and semantics first. Present a diff, keep source files untouched and translate effect.lua explicitly. Never execute old scripts while inspecting them. There is no automatic conversion from a matching number alone.
