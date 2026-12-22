# TF1Effects New Cards — Milestone 3A (2026-10-28)

Password machine custom-first lookup is now implemented as a guarded, opt-in PSPModBase EBOOT hook. The actual card 4661 descriptor uses `.password = 22222222u`.

**Native verified:** `libpassword.prx:0x27C4` calls EBOOT NID `0x184577B1` -> `modehsys:0x475E8` for decimal password to Card ID; vanilla iterates 4007..6957 against `CARD_Pass` using `0x475B4`.

**Safe live test:** `PASSWORD_PROBE=1 PASSWORD_DONOR_TEST=1 ACTIVE_NEW_CARD_IDS=4661` maps custom password `22222222` to the **existing** ID 4348; all other passwords use vanilla lookup. With `PASSWORD_DONOR_TEST=0`, all inputs use vanilla, and recognized custom password is logged. Feature off by default.

**Not complete:** ID 4661 remains unavailable in the game's native card database, inventory, saved decks, Deck Editor and artwork paths. DO NOT interpret the donor test as insertion of a new card. The direct custom response is deliberately compile-time gated until those adapters are ready.

Checks: original EBOOT/libpassword static audit PASS; `make host-test` PASS; MIPS assembler PASS; no PSPDEV/PPSSPP executable/live verification performed; no vanilla archive mutation.

See `docs/PASSWORD_LAB_MILESTONE3.md` for commands and test interpretation.
