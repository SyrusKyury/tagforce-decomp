# TF1Effects 5H.0 — Startup Console & Native Registration Audit

**Console only. No PPSSPP popup, screen overlay, game UI hooks, or external dependencies.**

Starting source: 5G.8.5 Combined Pipeline. The 5G.8.5 combined positive condition/cost/target path was **subsequently confirmed in PPSSPP by the user on 2026-11-03**. Negative scenarios remain to be verified. The 5H.0 changes add diagnostics only and do not modify Lua effects, native callback implementation, duel actions, or graphics decoding.

## Output and timing

The plugin reports three *different* states rather than claiming every discovered item is already patched:

1. **Startup report**, once after the worker starts Lua and scans `cards/` for original-card `effect.lua` and new-card TOML/`effect.lua`. Lists newly parsed TOML entries, Lua scripts successfully loaded, missing scripts (not necessarily errors), original-card effect scripts staged for native registration, and error counts/details.
2. **CardInfo publication**, once after the EBOOT resource root is available and the RAM database overlay is actually attached. `TOML accepted` is not the same as `CardInfo published`.
3. **Duel report**, once per loaded `libduel_eng` after `tf1_registry_bind` and the custom effect lookup hook install have both succeeded. This is the first point when original effect overrides can truthfully be called **patched**. Counts unique original Card IDs rather than registry rows; lists each ID and its main group. It also reports the number of new cards with effect registrations, which differs from the number with TOML metadata.

Illustrative output, NOT actual discovered counts:

```text
[TF1M] ========== 5H.0 STARTUP REPORT ==========
[TF1M] [5H] status=READY (native overrides checked at duel load)
[TF1M] [5H] new cards TOML accepted=3 rejected=0
[TF1M] [5H] NEW id=6830 name=Custom HERO (metadata validated; DB pending)
[TF1M] [5H] ART id=6830 high=direct medium=direct thumb=direct
[TF1M] [5H] Lua VM=ready total_loaded=4 new_loaded=3 new_missing=0 original_effects_prepared=1
[TF1M] [5H] errors TOML=0 original_Lua=0 new_Lua=0
[TF1M] [5H] ORIGINAL id=4348 group=0 Lua ready; native override pending
[TF1M] ========================================
...
[TF1M] [5H] CardInfo DB PUBLISHED new_cards=3
...
[TF1M] =========== 5H.0 DUEL REPORT ===========
[TF1M] [5H] ORIGINAL-PATCH id=4348 group=0 native effect registered
[TF1M] [5H] native effect rows=1 original cards patched=1 new cards with effects=0
[TF1M] [5H] new card DB=published (published=3)
[TF1M] [5H] native hook=installed; status=READY
[TF1M] ========================================
```

Actual numbers and cards are read from runtime. For errors the report includes the Card ID, file path, status, and TOML line number when available. The existing detailed Lua error line (`5F1`) retains the interpreter's diagnostic string. A numeric folder with only `effect.lua` is normal for patched original cards and is **not** a missing-TOML error. Missing `effect.lua` for a TOML-defined card is reported as missing, not as a failed script, since a card can exist without Lua effects.

The artwork counters represent successfully staged **direct** GIM assets, not all possible donor/fallback artwork. `fallback/unavailable` means direct art was not staged; consult the existing `5A2 art id=...` log to distinguish missing and invalid art. Startup reports do not make claims about runtime Lua effect execution.

Error records are bounded to the first 24 per source family to conserve PSP memory, with an aggregate count retained for additional failures. Existing line-by-line discovery and Lua logs remain available. A failed native hook generates an explicit `[5H] ERROR` and does not claim native registration success.

## Build and inspect

The regular build works without any extra flags:

```sh
make all
```

If using the package's test Dian Keto script, keep it as provided by 5G.8.5. Nothing needs to change in Lua for 5H.0.

For the relevant messages only:

```sh
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -aE '\[TF1M\].*(\[5H\]|5H\.0)' "$LOG" | tail -n 150 > startup_report.txt
```

## Validation

- `make batch-check` — PASS (including old 5G.8.x Lua/cost/selection regressions and the 5H.0 console source/discovery test).
- `tests/run_dynamic_5a1.sh` — PASS (dynamic TOML discovery and database overlay host tests).
- `tests/test_5h0_startup_console.py` — PASS, with a deliberately invalid `card.toml` and an otherwise valid Lua-only directory.
- **PSPDEV build and live PPSSPP output were not executed here.** Tests cannot guarantee the game's startup timing or console formatting on the emulator.

The user subsequently confirmed 5G.8.5's positive combined gameplay path in PPSSPP (2026-11-03). The new 5H.0 startup report itself and the combined-path negative cases still require separate live validation.
