# 5G.8.4 — R5 Lua Target Bridge (Dian Keto 4348 only)

PPSSPP confirmed 5G.8.3: native `slot4` returns 0 then 1; `slot0` runs. This is the first follow-up proving Lua filtering **inside slot1** while keeping native selection unchanged.

## Scope and risks

- Dian Keto group 0 with only `target(ctx)` and `resolve(ctx)`, **no `condition()` or `cost()` for this test**, receives `slot2=NULL`, `slot3=NULL`, dynamic `slot1` and native `slot4` wrapper. `slot0` is normal Lua resolve. All other cards remain in 5G.8.1 codepath.
- On **each** candidate query, slot1 captures native duel snapshot, sends a bounded request to the Lua worker, checks typed target candidates with physical serial, and returns only that candidate's eligibility. An empty Lua-filtered candidate set is a nonfatal rejection (silent for the repeated native candidate scan), not a permanent callback failure. This intentionally has no global selection request to be cleared by slot2; it is a correctness probe, **not yet an optimized final backend**. Evaluate PSP latency and watch logs; do not use in long duels if laggy.
- Native slot4 fully controls prompt, wait and CardRef storage; no pre-check of operand counters. `slot0` calls Lua resolve, which can use `ctx.targets[1]`/`ctx:destroy`.
- Only face-up enemy monsters with ATK >= 2000 are eligible in the example. It is *intentional* that face-down cards are ineligible here. For facedown targeting later, remove face_up/atk predicates.
- This bridge is NOT yet proven on PPSSPP. The 5G.8.0 release remains recovery baseline.

## Run

```sh
mkdir -p cards/4348 && cp examples/5G8_4_4348/effect.lua cards/4348/effect.lua && make all
```

After installing the whole release folder and restarting PPSSPP, summon enemy face-up monsters with ATK <2000 and >=2000. Dian Keto should activate only with a >=2000 face-up enemy monster, present only those as candidates, destroy selected monster, then go to GY.

To save a bounded diagnostic:

```sh
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -a '5G8.4' "$LOG" | tail -n 90 > r5_lua_bridge.txt
```

For host verification, run `python3 tests/test_5g8_4_r5_lua_bridge.py`.
