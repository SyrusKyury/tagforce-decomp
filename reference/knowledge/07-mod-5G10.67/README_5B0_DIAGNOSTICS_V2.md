# TF1Effects 5B.0 – corrected logging (diagnostic v2)

Based on the 5B0 diagnostic source; **not a Fusion gameplay fix**.

The first diagnostic incorrectly used 4–6 substitutions in `sceKernelPrintf`, triggering PPSSPP `UNIMPL fmt` and truncating the displayed runtime arguments. This patch splits those logs into separate messages with at most three substitutions; it does not change the native Fusion lookup, tables, game state, or original-card behavior.

**Observed in the uploaded log**: `preflight OK fusion=1 ritual=0`, `TOML id=6830 kind=2 fusion_count=1`, `materials=6105,6106,0`, native install status `0`, native lookups `id=6830 custom=1 count=1`. This means the custom lookup is reached. It does **not** confirm the subsequent material-selection checks pass.

Rebuild using your previously working PSPDEV flags plus `NATIVE_RECIPES=1`; keep the working PRX and savedata in a separate backup. Close/restart PPSSPP, reproduce the issue, collect the lines:

```sh
grep -inE '5Bdiag|native Fusion/Ritual recipes install' "$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log" > fusion_debug_v2.txt
```

This is diagnostics only. After extracting reliable material values, further tracing of the game's material eligibility and Polymerization activation paths will be required if the symptom persists. Avoid blind binary patches.
