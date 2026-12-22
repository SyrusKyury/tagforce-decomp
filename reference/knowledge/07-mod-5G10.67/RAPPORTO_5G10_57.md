# Rapporto tecnico — 5G10.57 Standby Native Subscriptions

**Data:** 11 novembre 2026 · **Stato:** HOST VERIFIED, PSPDEV/PPSSPP da eseguire da parte dell'utente · **Baseline PPSSPP:** 5G10.56.

## Risultato e delimitazione

È stata implementata una *sottoscrizione native G1* per `standby_phase` su una carta vanilla Effect-only, **Elemental HERO Neos (6653)**. Il PRX originale ha uno scanner di candidati Standby con un percorso originale di richiesta dell'evento `0x02`. Abbiamo riutilizzato la sua pipeline; **non** abbiamo dimostrato che la sottoscrizione custom soddisfi già la condizione sul record `+0x38` in PPSSPP. Nessuna affermazione `RUNTIME PROVEN` per Standby.

### Prova MIPS (EU originale)

- `libduel_eng.prx` SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
- Produttore `0x3FD9C`, selettore finale native `0x3FE30..0x3FE3C`; ramo nonmatch `0x3FE3C = 0x10000025`, slot `0x3FE40 = NOP` verso `0x3FED4`.
- Match originale `0x3FE44`: calcolo slot nativo, `0x3FE54 lhu $v1,0x38($a2)`, `0x3FE58 beqz $v1,0x3FED4`.
- Preparazione del pacchetto evento G1 `0x02` e `0x3FEB0 jal 0x49E40`. Il gate `+0x38` viene preservato.
- Il verificatore autonomo confronta **14 istruzioni MIPS** con gli opcode originali e verifica la destinazione del branch/JAL, incluso un test negativo di alterazione dell'hash.

### Implementazione

1. `src/tf1_standby_trigger_probe.c/.S` fa controllo di appartenenza dell'ID tramite tabella delle sottoscrizioni in C, non esegue Lua nel producer; il trampoline riproduce il ramo originale se l'ID non è abilitato. Hook RAM protetto da check firme e IRQ.
2. `tf1_mtp_has_event()` separa sottoscrizioni all'evento2 da quelle di summon6/7/8. Un solo record G1 per carta; slot0=resolve condiviso, slot2=check condiviso. Neos non accede ai producer Normal, Flip e Special.
3. Il compilatore di effetti (`tf1_lua_engine.c`, `tf1_lua_native.c`) espone `on="standby_phase"`, `EVENT.STANDBY_PHASE`, e limita gli eventi possibili, senza cambiare le semantiche già funzionanti.
4. `main.c` installa un hook addizionale per il solo Standby; i tre hook della baseline sono invariati. Log `[TF1SUB]` mostra `events=2` per Neos e `6,7,8` per le carte dell'altro gruppo.
5. `tools/stage_cards.py` include il quinto esempio; `make all` compila il PRX nel container e copia gli asset sul Fedora host, senza Python nel container PSPDEV.

### Matrice e verifiche effettive

- Host: **5 Eroi x 4 eventi = 20 casi** su vero interprete Lua 5.4, registri G1 del plugin, risoluzioni LP positive/negative, `on_kind` esatti.
- Identità: Neos ID 6653 è Normal vanilla in **tutti e sei** i `cardinfo_*.ehp` UE. Nessun GIM, password o nuova carta; Card ID una sola volta nel TOML.
- Regressioni host eseguite in sequenza e PASS: 5G10.51, 5G10.52, 5G10.53, 5G10.54, 5G10.55, 5G10.56. Il bridge .S è stato assemblato per target MIPS32r2 da Clang.
- **NON** è stata effettuata la compilazione PSP con PSPDEV né un test PPSSPP su questa versione. Le verifiche host dei contesti `0x02` simulano l'input callback, **non** provano che lo scanner nativo conceda un evento a Neos durante un duello.

### Punto aperto determinante

Il campo `+0x38` nello scanner nativo, letto come `u16`, è un requisito di ammissione a monte di `0x49E40`. Per carte native selezionate può essere uno stato/flag specifico: prima di trasformare la Standby in un evento generale occorre verificarne il significato e le transizioni nel gioco reale. Nell'attuale versione l'invariante nativa è conservata (fail-closed). Un test di Neos che non guadagna LP non basta da solo per dichiarare rotto il broker G1; sono necessarie le righe log `seen/matched`, `check2/resolve2`.

### Comando di prova futura

`make all`; installare la release dopo aver salvato la 5G10.56. Controllare Neos scoperto sul terreno durante la successiva Standby del controllore. Gli altri quattro Eroi devono continuare a mantenere i comportamenti **già confermati in PPSSPP**.
