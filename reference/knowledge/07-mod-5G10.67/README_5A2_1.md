# TF1Effects 5A.2.1 — Original-ID collision fix

This is a correction to the 5A.2 **example data** and runtime diagnostics. It is **not** a PSP runtime-confirmed release. It keeps the multi-card graphics and CardInfo implementation unchanged, and does not implement effect PRXs.

## Root cause demonstrated from the supplied original TF1 EU resources

The actual `duelsys/cardinfo_eng.ehp` `CARD_IntID.bin` maps `4662 → 655` (an original game card). 4661 maps to zero. Checking `cardinfo_ita/fra/ger/spa/jpn.ehp` yields the **same** mappings. The 5A.2 sample incorrectly reused 4662 as if it were free. The RAM CardInfo overlay fails atomically with `TF1_DB_INVALID` (-1); **neither card** is published, so both password lookups fail. TOML discovery and art preflight already succeeded; they were not the cause. This exact failure appears in the provided runtime log as `card DB waiting reason=801`, `card DB overlay install failed=-1`.

In all six EU resource archives, both 4661 and **4665** have unused (`0`) native mappings. Neither `22222222` nor `22222223` occurs in original `CARD_Pass.bin`. The new sample therefore uses **`cards/4665/card.toml`** with `id = 4665`, `password = "22222223"`. Its other metadata and artwork are otherwise unchanged from the previous 4662 sample.

## Quickest PPSSPP test WITHOUT recompiling

On your existing 5A.2 installation, **fully close PPSSPP**, rename `PSP/PLUGINS/TF1Effects/cards/4662/` to `.../4665/`, and update `id = 4662` to `id = 4665` in its `card.toml`. Keep password `22222223`. The previous 5A.2 core does not depend on a hardcoded 4662 ID; it discovers directory names and uses the dynamic registry. The corrected source also prints an explicit warning for future vanilla ID collisions; **only that new diagnostic requires recompilation**.

Expected CardInfo publication log after restarting the game:

```
[TF1M] 5A1 CardInfo RAM overlay attached count=2
[TF1M] 5A2 CardInfo id=4661 slot=2480 kind=0
[TF1M] 5A2 CardInfo id=4665 slot=2481 kind=0
```

Then verify password machine codes `22222222` and `22222223`, and check the Deck Editor, Rental, Deck Swap, Recipes, images, thumbnails and savestate/deck persistence. Those latter areas are not confirmed by the new host tests. Back up your save and do not overwrite a primary deck save before testing.

## Preventing future mistakes

`tools/check_vanilla_custom_ids.py` audits **every installed sample ID and password** against all six original EU CardInfo archives. Provide your original game resources ZIP (which has `duelsys/cardinfo_*.ehp`); the original resources are not included with the project:

```sh
make check-card-ids ORIGINAL_GAME_ZIP=/path/to/original_game_files.zip
# or
python3 tools/check_vanilla_custom_ids.py /path/to/original_game_files.zip cards
```

The script fails on occupied IDs, passwords matching original cards, folder/TOML mismatches or duplicate custom IDs/passwords. The core also refuses occupied IDs at runtime; the corrected source adds a one-time diagnostic such as:

```
[TF1M] CardInfo REFUSED id=4662: vanilla CARD_IntID already maps to slot=655; choose a free ID
```

The schema-only test fixtures under `tests/fixtures/cards/` deliberately contain *hypothetical* IDs for parser coverage and are **not deployable cards**. They do not validate original-ID availability; only the optional native resource audit can establish that.

## Verification performed

- Original EU archives English, Italian, French, German, Spanish and Japanese: 4661 and 4665 unused; 4662 occupied (655); chosen passwords unused.
- `./tests/run_dynamic_5a2.sh`: 5A.1 scanner, parser, synthetic multi-record tables, old-id collision regression, and independent 4661/4665 assets all pass.
- `tools/check_vanilla_custom_ids.py` on the supplied original-game ZIP passes for 4661+4665.
- Full PSPDEV build, emulator runtime and all scene/save tests **remain to be performed**.

**Note:** Avoid assuming arbitrary consecutive external IDs are free. Also, indices 2480/2481 currently depend on the set of installed cards; stable saved-deck mappings under removal/reordering are still an open architecture issue.
