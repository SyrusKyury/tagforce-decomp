# Phase 6D Focused Runtime Plan — R6.33

Artifact: TF1_R633_FIX_NATIVE_CALLER_RA_IMMUNITY_SPLIT_PROBE.prx
SHA-256: 16851787849ad653615b63f78a974b9666025149931515a3dd48c07deb7bc0e3

Run in this order. If test 1 fails, stop and report the exact behavior; do not spend time on tests 2-3.

## Test 1 — activation legality + resolution
1. Normal Summon Elfo Mistico.
2. It must be the only monster on the field.
3. Activate Dark Hole / Buco Nero.
Expected:
- Dark Hole is activatable.
- It resolves normally.
- Elfo Mistico remains on the field.

## Test 2 — Spell relation/source-bound stat path
1. Normal Summon Elfo Mistico.
2. Apply/equip Stim-Pack to Elfo.
Expected:
- no ATK increase from Stim-Pack;
- no later ATK decrease from Stim-Pack recomputation.
The exact UI may still allow targeting/equipping; what matters is no effect application.

## Test 3 — Trap persistent/deferred stat path
1. Normal Summon Abisso Splendente.
2. Apply Broken Axe / Ascia Frantumata to it.
Expected:
- no immediate ATK increase;
- no later Standby ATK decrease.

## Promotion rule
If all three pass:
- composite Spell/Trap source-class immunity becomes RUNTIME_PROVEN across representative activation-attempt, resolution, relation/source-bound modifier, and deferred recomputation paths;
- do not claim mathematical universality for every unknown TF1 subsystem, but the public v1 semantic is justified for the compiler's proven rule surfaces.
