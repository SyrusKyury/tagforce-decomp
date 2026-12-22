# Rapporto tecnico — TF1Effects 5G10.58 / Level-4 HERO Multi-Event Batch

Data: 11 novembre 2026. Fonte: codice 5G10.57 (ultima Standby sperimentale) + PRX originale UE SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. Analisi statica, compilazione C/Lua 5.4 host e prove packaging. **Non è stato prodotto un PRX PSPDEV né eseguito PPSSPP qui.** La 5G10.56 rimane la baseline con Normal/Flip/Special confermati runtime.

## 1. Esigenza e correzione dei dati

L'utente richiede solo Elemental HERO vanilla piccoli di **livello 4**, con più nuovi test in batch. Rileggendo `duelsys/cardinfo_*.ehp` in tutte e 6 le lingue:

- Avian ID6310: **livello 3**, escluso.
- Burstinatrix ID6311: **livello 3**, esclusa.
- Neos ID6653: **livello 7**, escluso.
- Clayman ID6312: **livello 4**, Mostro Normale, nessuna G1 originale.
- Sparkman ID6313: **livello 4**, Mostro Normale, nessuna G1 originale.
- Wildheart ID6478: **livello 4**, Mostro con Effetto, nessuna G1 originale (sottoscrizione aggiunta senza sostituire G1 esistente).
- Bubbleman ID6393 e Neo Bubbleman ID6566: livello 4, Mostri con Effetto ma **possiedono G1 originale**, esclusi dal batch. Il validator rifiuta Bubbleman come `vanilla_effect`.

Tre directory attive: `hero-clayman`, `hero-sparkman`, `hero-wildheart`; nessun nuovo GIM o metadata della carta. `card.toml` è l'unica fonte di Card ID, `effect.lua` non ripete l'ID. Le altre directory esempi storici rimangono nel sorgente ma `make all` non le installa in questo profilo.

## 2. Implementazione

La nuova espressione Lua

```lua
on = {"monster_summoned", "standby_phase"}
```

indica **due famiglie native nello stesso programma**, mantenendo una sola riga `(card_id,G1)` nel registro. Codifica interna `TF1_LUA_ON_MONSTER_SUMMONED=1`, `TF1_LUA_ON_STANDBY_PHASE=2`, maschera combinata `3`.

I comparatori `event.native_code` usano nomi simbolici `EVENT.NORMAL_SUMMON`, `EVENT.FLIP_SUMMON`, `EVENT.SPECIAL_SUMMON` ed `EVENT.STANDBY_PHASE`. Il compilatore continua ad accettare le stringhe precedenti `on="monster_summoned"` e `on="standby_phase"`. Liste con elementi duplicati, eventi sconosciuti, elementi non-stringa, tabelle con proprietà estranee o arità non supportata vengono rifiutate.

Il broker C discrimina evento effettivo (2/6/7/8) e famiglia iscritta. Il payload runtime Lua espone `event.type="standby_phase"` se il codice è 2, altrimenti `event.type="monster_summoned"`. Condizioni e resolve girano tramite il bridge worker già esistente; il produttore PSP nativo non esegue Lua.

Il filtro vanilla autorizza Mostri Normali ed Effetto originali **soltanto in assenza di G1 nativa** e non genera record CardInfo custom per loro. La tabella originale di 455 ID G1 viene generata dal registro original. Si preservano tutte le altre registrazioni e i dati vanilla; la preservazione *funzionale* dell'effetto trap-immunity di Wildheart resta da confermare in gioco.

`tools/stage_cards.py` seleziona un unico profilo attivo (5G10.58); non tenta di copiare contemporaneamente gli esempi 5G10.53 e Neos 5G10.57 con ID ripetuti. `make all` continua a eseguire lo staging Python **sul Fedora host** dopo PSPDEV Docker. La precedente sintassi della CLI e il test 5G10.56 rimangono compatibili con `HERO_MULTI_EVENT_BATCH=0` per il fixture storico.

## 3. Nuovi test diagnostici

| Carta | Normal | Flip | Special | Standby a 5000 LP, mostro avversario presente |
|---|---:|---:|---:|---:|
| Clayman 6312 | 0 | +300 | 0 | 0 |
| Sparkman 6313 | +400 | +400 | +400 | +400 (se ammesso) |
| Wildheart 6478 | 0 | 0 | +500 | +500 (se ammesso) |

Altri scenari: LP 3500 con mostro avversario presente (Standby Clayman +300, Sparkman +400, Wildheart +500), campo avversario vuoto (Wildheart e Clayman Standby disabilitati), LP alti (Clayman Standby disabilitato), convivenza di più Eroi con aspettativa diagnostica +1200 LP se ogni effetto è ammesso e risolto una volta, ripetizione su più Standby e test di non-attivazione in fasi diverse. La matrice completa di **24 scenari** è nel CSV `examples/5G10_58_level4_multi_event/BATCH_TEST_MATRIX.csv`.

**Importante:** i 24 casi del test integrato host consistono in 12 combinazioni carta/evento e altri 12 casi Standby con LP/terreno diversi. Il CSV runtime comprende anche scenari complessi (simultaneità, turni multipli, invarianti Wildheart) **non dimostrati dal test host**.

## 4. Risultati verificati

- PASS: integrazione reale C + Lua 5.4, tre manifest, una voce G1 ciascuno, 12 combinazioni base + 12 condizioni Standby, con verifiche LP e contesto.
- PASS: 8 manifest `on={...}` malformati rifiutati in una VM Lua 5.4 autentica (un processo indipendente per caso).
- PASS: source `libduel_eng.prx` originale, hash SHA-256, 14 istruzioni MIPS del ramo Standby e convalida dell'arco `0x3FEB0 → 0x49E40`. Alterazione artificiale rifiutata tramite hash.
- PASS: tutti e tre gli Eroi di livello 4 verificati nelle sei versioni CardInfo del gioco; il catalogo G1 originale contiene 455 ID e nessuna delle tre carte test lo occupa.
- PASS: tool di compatibilità originale `check_vanilla_custom_ids.py` su `release` completa (ID originali, proprietà originali, collisioni native), test negativo Bubbleman G1 rifiutato.
- PASS: packaging reale `make stage-cards` crea 5 cartelle (3 HERO test + 2 custom del progetto) e nessuna cartella `hero-neos`, `hero-avian` o `hero-burstinatrix` nella release.
- PASS: regressioni host 5G10.51, 5G10.52, 5G10.53, 5G10.54, 5G10.55, 5G10.56, 5G10.57 in sequenza; `make -n all` mostra PSPDEV e staging corretto.

## 5. Rischi aperti

1. Il producer Standby originale `0x3FD9C` impone il gate `0x3FE54 lhu 0x38($a2)`/`0x3FE58 beqz`: è preservato, ma **non sappiamo se gli Eroi vanilla lo supereranno**. In tal caso il batch può concludersi con condizioni Lua valide ma nessun evento consegnato. Il primo PPSSPP test deve acquisire `[TF1STANDBY]` e `[TF1MULTI]`.
2. La semantica reale «una volta per finestra», l'ordine degli effetti simultanei e la fase/turno dell'altro giocatore non sono validati dal test host.
3. Wildheart, pur non avendo G1 originale, è un Mostro con Effetto. È necessario il test della sua immunità alle Trappole e delle normali interazioni vanilla in PPSSPP.
4. Non sono ancora implementati trigger generali di battle, destruction o end phase; non sono sostituiti da etichette inventate.
5. Non è stato compilato né testato un PRX PSP nativo in questo ambiente. L'utente compilerà con `make all` e manterrà il backup 5G10.56.

## 6. File

- `README_5G10_58_LEVEL4_HERO_BATCH.md` — istruzioni, matrice, interpretazione log.
- `examples/5G10_58_level4_multi_event/cards/*/{card.toml,effect.lua}` — tre carte vanilla di test senza GIM.
- `examples/5G10_58_level4_multi_event/BATCH_TEST_MATRIX.csv` — 24 scenari per PPSSPP.
- `tests/test_5g10_58_multi.py/.c`, `tests/test_5g10_58_reject_on.py/.c` — verificatori ripetibili.

**Esito della milestone:** 5G10.58 HOST VERIFIED; NON RUNTIME PROVEN per le nuove funzioni Standby e multi-evento. La 5G10.56 rimane la baseline PPSSPP confermata.
