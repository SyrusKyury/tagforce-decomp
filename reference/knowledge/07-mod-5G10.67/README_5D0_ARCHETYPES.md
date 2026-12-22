# TF1Effects 5D.0 — Archetypes (prima milestone, PoC HERO)

**Base:** 5C.0 confermata dall'utente (Fusioni 5B.1, Rituali 5B.2 e Affitto persistente).
**Stato:** test HOST e assembly MIPS superati; **nessuna PRX PSP compilata qui; non verificata in PPSSPP**.

## Formato TOML

La chiave radice **`archetypes` è completamente opzionale**:

- Chiave assente: nessun archetipo aggiuntivo.
- `archetypes = []`: nessun archetipo aggiuntivo.
- `archetypes = [9, 1001]`: appartenenza contemporanea a Elemental HERO nativo e a un nuovo archetipo custom `1001`.

Solo **interi**, senza stringhe e senza inferenza dai nomi. Massimo 8 ID distinti per carta. ID `1..25` riservati al catalogo nativo, `26..999` riservati (errore), `1000..65535` per nuovi archetipi. Non è necessario un file di definizione: il primo TOML che dichiara `1001` lo introduce, altri TOML che usano `1001` condividono l'appartenenza. Il registry è già in RAM tramite i record TOML posseduti dalla scan, non viene riletto durante il duello, non viene salvato su disco e non interferisce con il sidecar `custom_unlocks.dat`.

Se l'ID è nativo, il registro lo riconosce; il collegamento agli effetti Konami viene installato **per singolo classificatore, solo dopo verifica tecnica**. In questa 5D.0 **solo Elemental HERO (9) nel percorso di E - Emergency Call 6672** ha un bridge runtime sperimentale. L'appartenenza alle altre 24 categorie può già essere dichiarata e interrogata via C, ma NON influenza ancora i loro effetti vanilla. I nuovi ID 1000+ sono accessibili via API C del plugin; senza nuovi effetti appositi non producono nuove meccaniche vanilla.

### Esempi

```toml
# Carta senza archetipi (nessuna chiave archetypes)
tags = []
```

```toml
# Carta appartenente a due archetipi
archetypes = [9, 1001]
```

La chiave dev'essere nella **radice** del documento, prima di `[properties]`, non dentro una sezione di ricetta.

## ID nativi pubblici (manifest iniziale)

| ID | Classificatore | ID | Classificatore |
|---:|---|---:|---|
| 1 | Toon | 2 | Archfiend |
| 3 | Gravekeeper | 4 | Guardian |
| 5 | Dark Scorpion | 6 | Amazoness |
| 7 | Ninja | 8 | LV monsters (membership, non evoluzioni) |
| 9 | Elemental HERO | 10 | Elemental HERO subset |
| 11 | Destiny HERO | 12 | Ojama |
| 13 | Batteryman | 14 | Dark World |
| 15 | B.E.S. | 16 | Ancient Gear |
| 17 | Sphinx | 18 | Machina |
| 19 | Harpie | 20 | Roid |
| 21 | Vehicroid | 22 | Chrysalis |
| 23 | Neo-Spacian | 24 | White Knight |
| 25 | Phantom Beast | | |

Gli ID interni del manifest sono stabili e diversi dagli ID delle carte. Le classificazioni speciali (LV relationship `0x48FAC`, Fusioni eccezionali, token, segnalini) **non** sono archetipi e non sono hookate.

## Componenti C

- `include/tf1_new_card.h`, `include/tf1_dynamic_cards.h`, `src/tf1_dynamic_cards.c`: parser strict della chiave opzionale e storage immutabile per carta, senza duplicare tutte le whitelist vanilla.
- `include/tf1_archetypes.h`, `src/tf1_archetypes.c`: manifest 25 classificatori, validazione ID e API `tf1_archetypes_has(card, archetype)`, `tf1_archetypes_custom_candidates(archetype, output, capacity)`.
- `src/tf1_archetypes_bridge.S`: bridge assembly per **un solo call-site** di 6672; chiama **prima lo stub originale** `0xFC2D0` e preserva il risultato vanilla; se è falso, consulta la membership custom 9.
- `src/tf1_archetypes.c`: installer con controlli delle parole MIPS previste (`libduel_eng+0xB70CC`, delay slot, prologo). Non modifica direttamente la funzione EBOOT e non altera nessuno dei 25 classificatori nativi. Se il modulo o lo stub non corrispondono, fallisce senza patchare.

**Nota API:** `tf1_archetypes_has` enumera **soltanto le membership dichiarate dalle carte custom**. Quando il gioco usa la propria funzione nativa, il bridge unisce il risultato vanilla con quello custom. Per gli effetti personalizzati futuri che vogliono interrogare anche la membership vanilla occorrerà una API aggregata con fallback nativo validato per ogni classificatore; non usare `tf1_archetypes_has` come sostituto universale delle whitelist vanilla.

## Build Fedora + Docker PSPDEV

Dalla root, preservando gli stessi flag della 5C.0 e abilitando `NATIVE_ARCHETYPES=1`:

```sh
make clean && make ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 RENTAL_PERSIST=1 NATIVE_ARCHETYPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

Conserva una copia della PRX 5C.0 e dei salvataggi. **Non sovrascrivere le tue cartelle `cards/6830`, `cards/6832` o `custom_unlocks.dat`** con gli asset del pacchetto. I TOML già funzionanti possono rimanere senza `archetypes`.

## Test PPSSPP iniziale

1. Copia **solo** `examples/5D0_hero_6833/` come `PSP/PLUGINS/TF1Effects/cards/6833/`. Il TOML indica `archetypes = [9]`; i GIM inclusi sono provvisori. La carta 6833 è un mostro normale adatto al Main Deck, non una Fusione.
2. Verifica ID e password `28316833` (controllati: liberi nelle sei lingue EU originali). Rendila disponibile tramite la password e aggiungila al Main Deck insieme a un Elemental HERO originale e a una carta non-HERO.
3. Avvia un duello, attiva **E - Emergency Call (6672)**. Atteso: 6833 e gli HERO originali sono candidati; la carta non-HERO no. Seleziona 6833, verifica il trasferimento dal Deck alla mano.
4. Ripeti con `archetypes = []` o con la chiave omessa: E - Emergency Call non deve elencare 6833 (restano soltanto gli HERO originali). Ripeti con `archetypes=[1001]`: custom registry sì, E - Emergency Call no.
5. Verifica che la Fusione 6830, il Rituale 6832, le immagini e l'Affitto con riavvio continuino a funzionare.

Cerca nel log (PPSSPP Flatpak):

```sh
grep -inE '5D0 HERO bridge|5A1 card id=6833|5A1 discovery|native Fusion/Ritual|custom rental unlocks|hook install' "$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log" | tail -100 > archetypes_5d0_log.txt
```

Interpretazione di `5D0 HERO bridge status`: `0` = installato, `1` = nessuna carta custom con HERO dichiarato, negativo = bridge disattivato perché non ha superato una guardia; ad es. `-3` = import stub ancora non risolto. Nessuno di questi messaggi dimostra automaticamente che il gameplay sia riuscito: serve il test in gioco.

**Attenzione:** il hook a `+0xB70CC` è limitato a E - Emergency Call. Anche se la PoC passa, non si può ancora considerare universale il supporto a HERO o agli altri 24 archetipi: il prossimo passo sarà la copertura del classifier stub su tutti i chiamanti, una volta dimostrata la correttezza dell'ABI.

## Test eseguiti su questa sorgente

- `tests/run_archetypes_5d0.sh`: PASS (chiave assente, array vuoto, vari ID, duplicati, riservati, overflow, stringhe, API registry, guardie hook).
- `tests/run_dynamic_5a1.sh`, `tests/run_dynamic_5a2.sh`: PASS.
- `tests/run_native_recipes.sh ORIGINAL_LIBDUEL`: PASS (Fusioni e Rituali nativi in dry-run).
- `tests/run_rental_persist.sh`: PASS.
- `tests/run_host_tests.sh`: PASS.
- Originale `libduel_eng.prx` EU: bytes a `0xB7088`, `0xB70CC`, `0xB70D0` uguali al pattern atteso: PASS.
- Assembly MIPS con `clang --target=mipsel-unknown-elf`: PASS (assemble-only, non link PSP).
- Occupazione del nuovo ID 6833 e password `28316833` nelle sei lingue EU: liberi.
- **PSP PRX non compilata e hook non testato a runtime: NON VERIFICATI.**
