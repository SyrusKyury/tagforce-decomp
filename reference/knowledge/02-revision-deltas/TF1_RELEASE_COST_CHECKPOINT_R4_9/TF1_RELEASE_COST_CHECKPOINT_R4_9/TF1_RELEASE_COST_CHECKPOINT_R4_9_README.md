# TF1 R4.9 — Generic Release Cost Checkpoint

Use only `TF1_DIAN_KETO_RELEASE_COST_BANISH_PROBE.prx` for this checkpoint.

Setup:

- You control at least one ordinary monster that can legally be Released.
- The opponent controls at least one ordinary monster that can be selected by the already-proven banish effect.
- Activate Dian Keto.

Expected sequence:

1. TF1 asks you to choose exactly one legal monster to Release as the activation cost.
2. That monster leaves the field through the native Release/Tribute-cost path.
3. TF1 then asks you to select one opponent monster.
4. The selected opponent monster is banished.
5. Dian Keto gives no LP.
6. No crash/freeze.

This test is intentionally focused. `send hand -> GY as cost` and fixed LP payment are not given separate runtime probes because their native adapter ABIs are already statically direct and strongly anchored by vanilla cards.
