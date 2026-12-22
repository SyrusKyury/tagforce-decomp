# TF1Effects 5C.0 — Persistenza degli sblocchi Affitto (sperimentale)

## Problema riprodotto nel sorgente

La milestone 5B.2 usa `g_tf1_custom_card_states[]` (record da 8 byte per carta) e inizializza il campo `status` in RAM tramite `tf1_custom_states_initialize()`. Il bit 0 viene impostato dalla procedura originale di password, poi letto da `modselect_card` per elencare le carte noleggiabili. Non viene scritto nell'area SAVEDATA originale. A ogni riavvio a freddo il bit torna a zero: le carte continuano a comparire nel Deck e nelle ricette, ma sono filtrate dall'Affitto.

## Modifica (opzionale)

Attivare `RENTAL_PERSIST=1` con la configurazione 5B.2 già funzionante. Una routine nell'unico worker del plugin:

- Ripristina soltanto il **bit 0** per gli ID custom già presenti nei TOML, **prima** di installare l'hook originale di inventario.
- Osserva gli sblocchi effettuati con la normale password del gioco e li salva in `ms0:/PSP/PLUGINS/TF1Effects/custom_unlocks.dat` (112 byte, formato con firma/versione/checksum).
- Scrive prima un file temporaneo, mantiene una copia `.bak` e recupera da essa se il file primario è danneggiato. Ritenta dopo un errore I/O; non fa accessi al filesystem da hook MIPS o callback del duello.
- Preserva la disponibilità dei Rituali e delle Fusioni perché **non modifica** tabelle native, TOML, grafiche, password o salvataggi originali.

**Limite intenzionale della prima versione**: questa è una lista di sblocchi **globale all'installazione del plugin**, non associata a uno specifico slot di salvataggio; se usi più profili di gioco sotto lo stesso PPSSPP, condivideranno gli sblocchi dei custom ID. Lo stato di noleggio effettivo e gli altri bit nativi restano gestiti dal gioco. Non sono migrati gli sblocchi che erano solo in RAM nelle build precedenti: occorre reinserire la password una volta per registrarli nel sidecar. Se non esiste il sidecar, il comportamento è quello della 5B.2.

## Build

Conserva una copia della tua 5B.2 e dei SAVEDATA. Quindi dalla root del progetto, con Docker/PSPDEV come prima:

```sh
make clean && make ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 RENTAL_PERSIST=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

Non sovrascrivere i tuoi TOML/GIM funzionanti con gli esempi del pacchetto. Copia soltanto la PRX compilata nel percorso esistente. Se la tua 5B.2 aveva ulteriori flag, mantienili.

## Prova PPSSPP

1. Avvia PPSSPP **da zero**, non un savestate, con le carte 6830 e 6832 presenti in `cards/` e il nuovo plugin.
2. Cerca `[TF1M] custom rental unlocks restored=0 (plugin-global)` (sul primo avvio senza archivio).
3. Entra una sola volta la password della carta custom che manca dall'Affitto, completa la conferma. Aspetta che compaia `[TF1M] custom rental unlocks persisted`.
4. Salva dal menu originale, chiudi completamente PPSSPP, riavvia e carica il normale salvataggio. La carta dovrebbe comparire nella lista Affitto senza inserire di nuovo la password.
5. Controlla che la Fusione 6830 con 6105+6106 e il Rituale 6832 con la Magia 6617 continuino a funzionare.

Per estrarre il log:

```sh
grep -inE 'custom rental unlocks|custom card (6830|6832) rental state|rental index hook' "$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log" | tail -100 > rental_persist_test.txt
```

Se il sidecar è corrotto, il plugin prova il backup. Se vuoi ripartire senza **sblocchi custom memorizzati**, a PPSSPP chiuso rinomina **entrambi** i file `custom_unlocks.dat` e `custom_unlocks.bak` nella cartella del plugin. Non toccare la SAVEDATA.

## Verifiche completate

- Test host della serializzazione, salvataggio, riavvio simulato, caricamento, preservazione dei bit di restrizione, backup e recupero: PASS.
- Test host di tutte le strutture Fusione e Rituale contro `libduel_eng.prx` originale: PASS.
- Verifica statica dell'hook di Affitto contro `libselect_card.prx` originale: PASS.
- `tests/run_host_tests.sh` e suite del DB: PASS.
- `make host-test` top-level **non completa** il preliminary coverage-check: la distribuzione 5B.2 originale non contiene `release/common_api_live_probe/BUILD.json`; la suite sottostante è stata eseguita direttamente ed è passata.
- Non è stata generata una PRX in questo ambiente (toolchain PSPDEV/Docker non disponibile), né verificato un test runtime con PPSSPP della nuova persistenza.
