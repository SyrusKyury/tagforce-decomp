# TF1Effects 5D.1 — HERO JAL relocation fix (sulla 5D.0)

**Base:** 5D.0, a sua volta derivata dalla 5C.0 funzionante. **Stato:** verifiche statiche e test host superati; il bridge 5D.1 deve ancora essere convalidato in PPSSPP.

## Diagnosi dal log

L'utente ha riscontrato `5D0 HERO bridge status=-2 custom=2`: le carte sono caricate, ma il controllo sulle istruzioni di `libduel_eng` ha rifiutato il bridge. Il codice 5D.0 confrontava la chiamata MIPS `jal` a `+0xB70CC` con la parola **sul file non ricollocato** `0x0C03F0B4`. In memoria, il loader PSP deve risolvere quella chiamata verso lo stub a `module_text_base + 0xFC2D0`, perciò il valore nel campo di destinazione della `jal` cambia con la base reale. Il codice precedente poteva rifiutare il modulo corretto.

## Modifica circoscritta

`src/tf1_archetypes.c` calcola la `jal` originale attesa in RAM:

```c
original_jal = 0x0c000000u | (((base + HERO_IMPORT_STUB) >> 2) & 0x03ffffffu);
```

Usa `original_jal` sia per la validazione iniziale, sia per la rivalidazione durante il patching, sia per il rollback. Restano invariati i controlli del delay slot, del prologo, dello stub risolto e del segmento di salto. **Non** aggira le guardie: se il pattern continua a non corrispondere, non installa nulla.

La 5D.1 aggiunge questi log nel caso il check fallisca ancora:

```text
[TF1M] 5D1 HERO guard actual=XXXXXXXX expected=XXXXXXXX delay=XXXXXXXX
[TF1M] 5D1 HERO guard prologue=XXXXXXXX base=XXXXXXXX
```

Se tutto passa, aggiunge:

```text
[TF1M] 5D1 HERO installed site=XXXXXXXX vanilla=XXXXXXXX hook=XXXXXXXX
[TF1M] 5D0 HERO bridge status=0 custom=2
```

La seconda riga mantiene il prefisso 5D0 nel codice main per compatibilità dei grep precedenti. `custom=2` indica due carte custom con `archetypes=[9]` e **non** è un errore.

## Build e test

Nella root del progetto, mantenendo tutti i flag della 5C.0, incluso `NATIVE_ARCHETYPES=1`:

```sh
make clean && make ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 RENTAL_PERSIST=1 NATIVE_ARCHETYPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

Non cambiare il `card.toml` della carta 6831: `archetypes = [9]` è valido. Mantieni le directory custom e `custom_unlocks.dat` dell'installazione attuale. Installa soltanto la nuova PRX e riavvia PPSSPP completamente, non da save state.

Nel duello, con la 6831 nel **Main Deck**, usa **E - Emergency Call (6672)**. Il bridge copre solo questo callsite nella 5D.1, non tutti gli effetti HERO.

Per raccogliere i log:

```sh
grep -inE '5D1 HERO|5D0 HERO bridge|5A1 card id=6831|5A1 discovery' "$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log" | tail -100
```

L'installazione `status=0` non dimostra automaticamente il funzionamento dell'effetto: prova a selezionare davvero 6831 e ad aggiungerla alla mano.

## Verifiche eseguite

- Controllata nel PRX EU la parola JAL `0x0C03F0B4` all'offset virtuale `0xB70CC` (file offset `0xB712C`), con delay `0x30441FFF` e prologo `0x27BDFFF0` a `0xB7088`.
- Test statico della trasformazione della JAL per tre basi di caricamento simulate: PASS.
- Compilazione host del blocco C con `TF1_NATIVE_ARCHETYPES=1`: PASS.
- Suite `run_archetypes_5d0.sh`: PASS.
- Suite `run_native_recipes.sh` contro il PRX EU originale: PASS.
- Suite `run_rental_persist.sh`: PASS.
- `run_dynamic_5a1.sh` e `run_dynamic_5a2.sh`: PASS.
- `bash tests/run_host_tests.sh`: PASS.
- **Non** è stata compilata una nuova PRX PSP né verificato l'effetto in PPSSPP in questo ambiente.
