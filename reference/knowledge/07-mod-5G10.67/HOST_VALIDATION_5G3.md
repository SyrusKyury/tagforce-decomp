# 5G.3 host validation — 2026-11-01

Executed successfully in this environment:

- `python3 tests/test_5g3_native.py`: compiles real Lua 5.4 bridge, native registry, shared resolver; tests two existing IDs, Lua validation, multiple simple operations, automatic discovery, unsupported syntax, vanilla fallback, 3 duel lifecycles, clean reinitialization.
- `python3 tests/test_5f1_bridge.py`: original worker-only Lua bridge regression.
- `python3 tests/test_5g2_minimal.py`: regression of unchanged 5G.2 legacy opt-in path.

**NOT performed**: PSPDEV cross-compile or PPSSPP gameplay. This machine has neither Docker nor PSPDEV. No compiled PRX is included. Please test one duel with only `cards/4348/effect.lua` after compiling on Fedora, keeping 5G.2.2 as the rollback.

Boundary: 1322 original-card IDs are uniquely routed according to an EU research table, but the mapping is not proof of universal effect compatibility; only basic no-cost/no-selection LP or draw plans are accepted. In-game proof is currently limited to the 5G.2.2 (ID 4348) with +1500/+1900 LP.
