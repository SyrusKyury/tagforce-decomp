TF1 V5 — REGISTRY ID12 NATIVE LOAD / INERT SIDECAR

Start from the original ISO.
1. Replace PSP_GAME/SYSDIR/EBOOT.BIN.
2. Copy PSP_GAME/USRDIR/gmodule/tf exactly as provided (NO extension).
3. Leave all vanilla gmodule files untouched.

This uses TF1's own module registry and load-by-ID function. ID12 points to filename "tf" by reusing vanilla bytes already present in EBOOT; no path/string bytes are overwritten.
The tf sidecar is INERT: it returns immediately from module_start and does not patch Dian Keto.

Test: first try a third-page/tertiary NPC. Expected: duel starts normally.
