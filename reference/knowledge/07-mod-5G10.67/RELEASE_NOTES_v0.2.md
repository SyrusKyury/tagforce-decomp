# TF1Effects — Existing Spell Authoring v0.2

**Base:** `TF1Effects_existing_spells_filters_v0.1_source.zip`.
**Scope:** only existing Yu-Gi-Oh! GX Tag Force 1 EU Spell IDs 4344–4350.

## Added

- `tf1_spells.h/.c`: fixed native-backed activation costs, safe combination
  with custom off-field feasibility, revalidated on-field operations.
- Three declarative C recipes for existing Spell overrides and an optional
  fixed-cost variant.
- `examples/card_4348_discard_cost_variant.c`: opt-in **replacement** for
  original card_4348.c, excluded from the plugin build.
- `tests/test_spell_authoring.c`: host tests for all seven card callback
  layouts and effects, predicate preservation, invalid targets, invalid costs,
  2-valued off-field feasibility and all six supported field actions.

## Migrated in place

`src/cards/card_4344.c` … `card_4350.c` contain shorter source code based on
shared recipes. They still provide seven original-ID primary-group overrides,
not custom card IDs or added effects. `card_4347` and `card_4350` continue to
use `Tf1CardFilter`, preserving their exact previous filters and summon policy.

## Safety/compatibility

`src/main.c`, `src/tf1_api.c`, `src/tf1_candidate_registry.c`,
`src/tf1_registry.c`, both `.S` files and `include/constants.h` are
byte-identical to the v0.1 baseline. `Makefile.psp` only adds
`src/tf1_spells.o`. No persistent candidate hook, new MIPS patch, reworked
native dispatcher, new Card ID or new native effect primitive is introduced.

## Test status

`./tests/run_host_tests.sh`: PASS (existing registry, candidate scoped hooks,
filter unit tests, authoring callback/semantic unit tests and compile-only
modified existing-Spell cost example). Native PSPDEV compilation and PPSSPP
live validation were **not** performed in this environment. Do not promote
the v0.2 packaging to a runtime-proven baseline until these checks complete.

## Next gate

Compile `make` in PSPDEV. In PPSSPP: free Graveyard browsing for both players;
4344 Deck->Hand, 4345 GY->Hand, 4346 Banished->Hand, 4347 STANDARD Special
Summon filtered, 4348 target -> Deck top, 4349 target -> Deck bottom and 4350
Golem Special Summon with conditions ignored. Validate no selector freezes and
normal activation/cleanup. Only then proceed to more Spell templates.
