# TF1Effects 5A.1 — runtime card.toml discovery

First implementation of the dynamic metadata architecture on top of the user-confirmed 4V sources. **NOT** a stable multi-card PSP release yet.

Read `docs/MILESTONE5A1_IMPLEMENTATION.md` for the exact compile/test instructions, supported TOML syntax, scope and open native blockers. The original 4V documentation and hooks remain available. The live `cards/4661` directory is the only default candidate; six category examples are in `tests/fixtures/cards/`.

No `effect.prx` is loaded. All runtime behavior remains the existing 4V framework.
