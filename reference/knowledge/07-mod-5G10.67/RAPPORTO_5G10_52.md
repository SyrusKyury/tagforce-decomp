# TF1Effects 5G10.52 — Report tecnico

## Sintesi

Sulla baseline 5G10.51 **già confermata dall'utente in PPSSPP** è stato aggiunto un terzo adattatore nativo G1 **Flip Summon self / code 0x07**, senza duplicare il record G1 e senza introdurre una nuova DSL Lua. La carta diagnostica 6839 ha condizione che ammette solo codice 7 e risoluzione +700 LP. Nuova funzione opt-in, 5G10.51 disattivando `NATIVE_FLIP_TRIGGER_PROBE`.

## Traccia nativa

Su `libduel_eng.prx` originale con SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`: `0x1F1A8` confronto ultimo Card ID `0x1005`, `0x1F1AC` ramo `beql`, `0x1F1B4` fallback branch (`0x10000018`), delay `0x1F1B8` (`0x8E020000`), arrivo nativo G1 `0x1F1C8`, callsite `0x1F20C jal 0x49E40`. Un trampoline con salvataggio registri indirizza SOLO i candidati custom alla destinazione whitelist 0x1F1C8; tutti gli altri proseguono nel ramo nativo ripristinando il delay slot. Le 14 firme MIPS sono fissate nel test `test_5g10_52_flip.py` e il PRX originale è controllato via hash prima dell'uso.

## Proprietà del broker

Una sola entry G1 per card ID. Le tre sottoscrizioni di test (6834,6836,6839) usano `tf1_mtp_check / tf1_mtp_resolve`. Valido soltanto gruppo 1, codice evento 6 o 7 o 8, `cardref_count == 0`, programma Lua validato al caricamento. `condition(ctx,event)` filtra il codice: 6834 ammette 6/8, 6836 ammette 8, 6839 ammette 7. Condizione e resolve invocati dal ciclo Group1 originale, mai dai produttori. Lista bounded a `TF1_DYNAMIC_MAX_CARDS`.

## Prove host eseguite

- `make test-flip-trigger-subscriptions ORIGINAL_DUEL_PRX=...` — PASS: codice C/registro vero, 3 Effect Monster e 1 Fusion Monster, univocità G1, gruppi errati e cardref respinti, bridge candidate matching e Lua 5.4 reale con LP indipendenti, originale SHA/signature/branch e controllo alterazione.
- Clang `-target mipsel-unknown-linux-gnu -march=mips32r2 -mabi=32 -c src/tf1_flip_trigger_probe_bridge.S` — oggetto ELF32 MIPS creato. Warning PIC `.cprestore`, come nel precedente bridge, NON una validazione del linking PSP.
- `make test-trigger-subscriptions ORIGINAL_DUEL_PRX=...` — PASS 5G10.51.
- `make test-multi-trigger ORIGINAL_DUEL_PRX=...` — PASS 5G10.50.
- `make test-normal-trigger test-explicit-on` — PASS baseline storica.

## Caveat

**Nessun test PPSSPP in questa milestone** e **nessun PRX finale compilato** nell'ambiente attuale. In particolare non abbiamo ancora evidenza che `0x07` arrivi con `cardref_count==0` su 6839 o che la finestra sia disponibile in tutte le situazioni di Flip Summon: è il punto che l'utente deve validare in PPSSPP. Nessuna asserzione di regressioni runtime assenti. Nessuna modifica della Lua DSL, dei registri nativi fuori dai due opcode in RAM, dei file originali del gioco.
