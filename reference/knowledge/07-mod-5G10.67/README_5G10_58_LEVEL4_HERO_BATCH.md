# TF1Effects 5G10.58 — Batch multi-evento con soli Elemental HERO livello 4

**Stato:** host-verificato (C, Lua 5.4, registro G1, audit binario, staging). **Da testare in PPSSPP.** Baseline runtime sicura: 5G10.56. Standby `EVENT.STANDBY_PHASE` continua a essere sperimentale.

## Modifiche richieste

- **Solo Eroi Elementali vanilla di livello 4 attivi nel batch:** Clayman 6312 (Normale), Sparkman 6313 (Normale), Wildheart 6478 (Effetto).
- Avian 6310 e Burstinatrix 6311 sono **livello 3**; Neos 6653 è **livello 7**. Non vengono installati da `make all` nella 5G10.58.
- Bubbleman 6393 e Neo Bubbleman 6566 sono di livello 4, ma possiedono già G1 originale e sono **esclusi** per non sostituire callback native.
- Tre manifest `mode="vanilla_effect"`, nessuna modifica ai dati CardInfo, alle immagini, alle ricette o al PRX originale; un ID numerico solo nel TOML di ciascuna carta.
- Nuova sintassi opzionale `on = {"monster_summoned", "standby_phase"}`. Le vecchie stringhe `on="monster_summoned"` e `on="standby_phase"` rimangono valide. Lista arbitraria, duplicati e famiglie sconosciute rifiutati dal compilatore.
- Una sola voce G1 per carta, anche quando sottoscrive entrambe le famiglie.
- `make all` avvia la build PSPDEV come prima e **solo sul Fedora host** prepara la release con i nuovi tre script; nessun flag da digitare.

## Matrice di risultati per singolo evento (in condizioni normali: 5000 LP; avversario ha almeno un mostro)

| Carta | Normal | Flip | Special | Standby |
|---|---:|---:|---:|---:|
| Clayman (6312) | 0 | +300 | 0 | 0 (LP non sotto 4000) |
| Sparkman (6313) | +400 | +400 | +400 | +400 |
| Wildheart (6478) | 0 | 0 | +500 | +500 (avversario con mostro) |

## Casi aggiuntivi (oltre al primo Standby)

1. **Standby condizionale sui LP**: con Clayman scoperto, i propri LP devono essere **inferiori a 4000** e deve esserci almeno un mostro avversario per attivare +300; a 4000 o 5000 LP, non si attiva per questa condizione.
2. **Standby condizionale al terreno**: Wildheart +500 LP se almeno un mostro avversario è presente; nessun bonus quando il terreno avversario è vuoto.
3. **Condizioni combinate**: Clayman ha LP sotto 4000 ma senza mostri avversari: niente +300.
4. **Più carte pronte insieme**: Clayman, Sparkman, Wildheart scoperti sul terreno nella propria Standby, LP sotto 4000 e mostro avversario presente: **attesa diagnostica +1200 LP complessivi**, se il motore ammette ciascuna richiesta e la risolve esattamente una volta.
5. **Standby ripetuta**: lascia un Eroe sul terreno nelle Standby successive per controllare riattivazione, assenza di doppie esecuzioni nella stessa finestra e nessuna attivazione in fasi diverse.
6. **Mantenimento della baseline Evocazione**: Flip manuale Clayman +300; Normal/Flip/Special Sparkman +400; Special Wildheart +500. Questi eventi hanno condizioni separate da Standby ma usano la **stessa registrazione G1 della carta**.
7. **Effetto originale di Wildheart**: prova che le Trappole mantengano il comportamento vanilla atteso. Questa verifica funzionale non è stata effettuata sul computer host: sappiamo solo che non ha una voce G1 originale in collisione.
8. **Controlli negativi**: attivazione manuale in fase principale, eventi di evocazione non sottoscritti dalla condizione, carta assente dal terreno e fase avversaria non devono generare un guadagno attribuibile a questo test (eventuale comportamento avversario da verificare).

L'assenza del bonus Standby **non** prova un guasto nel Lua: la routine originale `0x3FD9C` controlla `+0x38` prima di chiamare `0x49E40`. La 5G10.58 mantiene questo gate e non modifica i valori vanilla. Il test PPSSPP deve confermare che la finestra raggiunga davvero le carte; non è garantito dalla sola prova C/Lua.

## Installazione e test

1. Salva una copia del PRX e delle cartelle della 5G10.56 già funzionante.
2. Dalla radice del progetto esegui `make all` su Fedora con il tuo Docker/PSPDEV configurato.
3. La cartella `release/PSP/PLUGINS/TF1Effects/cards/` deve contenere `hero-clayman/`, `hero-sparkman/`, `hero-wildheart/`. Deve **non** contenere `hero-neos`, `hero-avian`, `hero-burstinatrix` (salvo cartelle esterne aggiunte manualmente e che causano errore di ID duplicato).
4. Installa `release/PSP/PLUGINS/TF1Effects/` nell'istanza PPSSPP di prova. I file vanilla non richiedono GIM.
5. Esegui prima un test Normal/Flip/Special noto; poi i casi Standby in tabella, annotando le condizioni di LP e campo. Se un effetto non scatta, acquisisci righe `[TF1SUB]`, `[TF1STANDBY]`, `[TF1MULTI]` del debug log.

Le vecchie sottocartelle `examples/5G10_53_*` e `examples/5G10_57_*` sono conservate nel **progetto sorgente** per eseguire le regressioni storiche, ma **NON** sono incluse in `release` quando il profilo 5G10.58 è attivo.

## Comandi host di verifica (opzionali)

```
python3 tests/test_5g10_58_multi.py
make stage-cards
```

Se possiedi legalmente il PRX e il ZIP di gioco originali, il test accetta `--original <file.prx> --archive <original.zip>` per ripetere le firme MIPS e le proprietà dei tre Eroi. Questi materiali originali non sono inclusi nei pacchetti.

**Non dichiarare RUNTIME PROVEN per la Standby né per le sottoscrizioni multi-famiglia prima del test PPSSPP.**
