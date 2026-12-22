TF1 V4 NATIVE REGISTRY EXTENSION DIAGNOSTIC

Start from a clean/original ISO.
Keep ALL original gmodule files, especially libduel_eng.prx and libduel_draw.prx.

1. Replace PSP_GAME/SYSDIR/EBOOT.BIN with COMMON/PSP_GAME/SYSDIR/EBOOT.BIN.
2. TEST A: copy TEST_A_INERT/PSP_GAME/USRDIR/gmodule/tf to PSP_GAME/USRDIR/gmodule/tf. IMPORTANT: filename is exactly `tf`, no extension.
3. Test one tertiary/third-page NPC. Expected: duel starts normally. Dian remains vanilla.
4. Only if A passes, replace `tf` with TEST_B_ACTIVE/.../tf. Test tertiary again; then Dian should give +1000 LP plus draw exactly 1.

Architecture: no ID replacement, no code cave, no hardcoded filesystem loader. Adds ID12 to the vanilla registry and calls TF1's own load-by-ID routine 0x52E28 once.
