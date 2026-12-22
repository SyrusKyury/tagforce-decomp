# 5G.2 host validation — 2026-11-01

**Passed**: `make lua-minimal-host-test`: actual Lua 5.4 bridge compiled and executed, accepts `gain_lp(1500)` and `gain_lp(2000)` without rebuilding C, rejects unsupported/invalid steps, survives 3 simulated duel generations, and resets cleanly. Compiled real `src/tf1_registry.c` and opt-in `src/cards_lua/card_4348.c`; verified no override if plan missing, one override if ready, and native `effect_gain_lifepoints` callback invocation using a stubbed engine operation.

**Passed**: `python3 tests/test_5f1_bridge.py` and `python3 tests/test_5f0_lua.py`: prior Lua host regressions.

**Passed**: original EU registration validation for card 4348 and host C syntax checks.

**Not available**: PSPDEV native MIPS build in this environment. No PPSSPP runtime verification of this revision.

**Other legacy check**: `make coverage-check` cannot complete from the 5F.1 source archive because `release/common_api_live_probe/BUILD.json` is absent. This is not a new code regression; no missing manifest was synthesized. The packaging/build target is independent of that host check.

All runtime tests in PPSSPP must be performed by the user. If the first duel fails, restore the working 5F.1 PRX and provide the current-session log.
