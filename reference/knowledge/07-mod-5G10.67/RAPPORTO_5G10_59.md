# Rapporto 5G10.59 — Sottoscrizioni simboliche per singolo evento nativo

## Obiettivo

Implementata la sintassi `on = {EVENT.NORMAL_SUMMON, EVENT.STANDBY_PHASE}` richiesta dall'utente, con semantica **OR tra singoli codici nativi**. Non sono state aggiunte nuove famiglie di eventi e non si è introdotto un event bus parallelo.

## Implementazione

- `include/tf1_lua_native.h`: maschera `event_mask` (bit corrispondente al codice nativo 2,6,7,8) aggiunta a `Tf1LuaNativeProgram`. `on_kind` rimane un riassunto delle famiglie usato per la registrazione. Una funzione inline condivisa centralizza il predicato esatto, con fallback per vecchi test C che creano programmi senza maschera.
- `src/tf1_lua_engine.c`: `on` accetta un array da 1 a 4 codici simbolici `EVENT.*` distinti. Gli elenchi legacy di stringhe e le singole stringhe continuano a funzionare. Rifiuta tabelle sparse, chiavi aggiuntive, eventi ignoti, duplicati, liste miste e liste vuote. Un simbolo `EVENT` inesistente genera un errore Lua esplicito. Non è necessario definire `condition` quando l'appartenenza all'evento è l'unico criterio.
- `src/tf1_multi_trigger_probe.c` e `src/tf1_lua_native.c`: la stessa funzione verifica l'appartenenza esatta nel selettore e in `slot2`; Normal-only non è Special, Flip-only non è Normal.
- `src/tf1_fusion_trigger_probe.c`, `src/tf1_flip_trigger_probe.c`: la discovery Special e il conteggio delle candidate Flip riflettono soltanto le carte realmente iscritte a quelle finestre.
- **Correzione architetturale necessaria** in `src/tf1_registry.c`: una carta G1 non deve dipendere dall'essere presente nel catalogo Special per ottenere la sua registrazione. Ora il broker crea una sola riga G1 per ciascuna carta iscritta, indipendentemente dalle famiglie scelte; i cataloghi dei produttori aggiungono soltanto le righe non già possedute dal broker. Le precedenti modalità senza sottoscrizioni dinamiche restano separate.
- `Makefile`, `tools/stage_cards.py`: il profilo predefinito `make all` distribuisce cinque Eroi vanilla con cartelle semantiche. L'archivio degli esempi 5G10.58 rimane disponibile per test di regressione. Nessun Python nel container PSPDEV.

## Batch nuovo (5 carte di LV3–4)

| Eroe | Card ID | on | LP ed eventuale condizione |
|---|---:|---|---|
| Avian | 6310 | Normal, Standby | +100, nessuna condizione |
| Burstinatrix | 6311 | Special, Standby | +200, Standby solo sotto 4000 LP |
| Clayman | 6312 | Flip, Standby | +300, Standby solo sotto 4000 LP e mostro avversario |
| Sparkman | 6313 | Normal, Flip, Special, Standby | +400, senza `condition` |
| Wildheart | 6478 | Special, Standby | +500, Standby solo se esiste un mostro avversario |

Non si modifica il database di carte, non si creano GIM e non si perdono intenzionalmente gli effetti originali. Wildheart mantiene le altre registrazioni originali; immunità alle Trappole da controllare nel gioco.

## Verifiche effettuate

- **PASS** — interprete Lua 5.4 reale + compilatore C del plugin + broker e G1: 5 carte, 20 confronti evento/carta e 20 casi Standby con LP/terreno diversi = **40 casi**.
- **PASS** — una sola registrazione G1 per carta anche quando una carta non è iscritta a Special; validazione dei conteggi dei cataloghi Normal, Flip, Special, Standby.
- **PASS** — 20 casi negativi `on`: liste duplicate, miste, malformate, codici non previsti e simboli inesistenti.
- **PASS** — PRX EU originale SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`: 14 firme MIPS Standby e controllo del branch originale.
- **PASS** — livelli 3/4 e tipo delle cinque carte in tutti e sei gli archivi CardInfo EU.
- **PASS** — `make stage-cards` produce nella release le cinque cartelle `hero-*` con `card.toml` ed `effect.lua`, oltre agli asset custom storici; Neos non è incluso.
- **PASS** — `make -n all` preserva build PSPDEV e staging host con nuovo batch attivo.
- **PASS** — regressioni host 5G10.51, .52, .53, .54, .55, .56, .57 e .58, eseguite in sequenza e con le aspettative di discovery aggiornate dove necessario.

**NON VERIFICATO QUI**: compilazione effettiva del PRX con PSPDEV e test PPSSPP. La baseline runtime confermata resta **5G10.56** (Normal, Flip e Special). Standby e la maschera per singolo evento richiedono un futuro batch nel gioco. Il gate originale `record+0x38` è stato preservato, non aggirato.

## Riproduzione

```bash
make all
python3 tests/test_5g10_59_symbolic.py
python3 tests/test_5g10_59_reject_on.py
```

Per audit binario originale aggiungere `--original` e `--archive` a `test_5g10_59_symbolic.py` come documentato nella README.
