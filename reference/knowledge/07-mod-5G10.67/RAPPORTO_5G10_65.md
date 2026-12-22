# TF1Effects 5G10.65 — Audit self / other Normal Summon

**Data:** 14/11/2026. **Baseline:** TF1Effects 5G10.64. **Tipo:** implementazione sperimentale con bridge nativo aggiuntivo, non ancora collaudata su console/emulatore.

## Evidenze RE

- Verificato hash del `libduel_eng.prx` EU originale: `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
- `0x1E45C`: `jal 0xB97F4`, delay slot `srl a1,v0,28`. È il sito Normal modificato.
- `0x1ED68`: `jal 0xB97F4` nello stesso collector, **non modificato**: la Flip non viene introdotta come Normal-other.
- `0xB97F4`: scandisce i mostri sul terreno e salta l'evento sorgente per giocatore + posizione; usa ID nativo 4172 (Burattinaio Misterioso) e `jal 0x49E40` a `0xB98D4`.
- `0x49E40`: verifica request e argomenti (`0x65AE0`), ritorna `1` quando passa al percorso di accodamento e `0` quando rifiuta; terzo argomento prosegue alla struttura contesto con campo a offset `+0x14`.
- Il bridge nativo invia request codice6 `0x0C200000` e tag privato di identità fisica, conservando la convenzione della singola registrazione G1. **L'ammissibilità effettiva di tale nuova combinazione è un'ipotesi da verificare in PPSSPP**.

## File principali modificati/aggiunti

- `src/tf1_normal_observe.c`, `include/tf1_normal_observe.h`: producer e tag dell'attore.
- `src/tf1_lua_engine.c`: `observe`, oggetti card con uguaglianza fisica, `event.card` dalla richiesta G1 tagged.
- `src/tf1_multi_trigger_probe.c`, `src/tf1_lua_native.c`, `include/tf1_lua_native.h`: controllo ambito e snapshot immutabile.
- `src/main.c`, `Makefile`, `Makefile.psp`, `tools/stage_cards.py`: installazione/packaging senza flag extra.
- `tests/test_5g10_65_identity.py`, `tests/test_5g10_65_identity_lua.c`: mock nativo, due copie stesso ID, caso self/other/any, 80 scenari preesistenti.
- `tests/test_5g10_65_reject_observe.py` e relativo C: 10 forme errate/contrattualmente illecite rifiutate dal vero compilatore Lua 5.4.

## Test completati in questo ambiente

- 5G10.65 host native/real Lua 5.4: **PASS** — 80 scenari preesistenti, callback other attraverso queue simulata, stesso ID serial diverso e filtro di autocorrispondenza, staging cinque HERO vanilla + due storiche.
- Test negativi `observe`: **10/10 PASS**.
- Regressioni standalone 5G10.59 simboli e rejection, 5G10.60, 5G10.61, 5G10.63, 5G10.64 e diagnostica summon: **tutte le 8 suite chiamate PASS**.
- `make stage-cards`: **PASS**, sette directory.
- `make -n all`: **PASS**, flag `NATIVE_NORMAL_OTHER=1` nel comando PSPDEV e staging sul host Fedora.
- Il nuovo file C `src/tf1_normal_observe.c` compila con clang target **mipsel-unknown-elf -march=mips32r2**, usando stub solo per le dichiarazioni API SDK PSP. **Non equivale a una compilazione integrale PSPDEV**.

## Limiti non verificati

- **Non eseguito** `make all` con container PSPDEV (Docker/SDK non presenti qui), PRX 5G10.65 **non generato**.
- **Non eseguiti** avvio/duello PPSSPP su 5G10.65. Il corretto accesso al producer Normal e l'ammissione del broker G1 per gli osservatori sono ancora **runtime-unproven**.
- `EVENT.END_PHASE` e i tre eventi Battle restano sperimentali dalla 5G10.63/64; questa milestone non li promuove a runtime-proven.
- `observe` riguarda il solo evento Normal Summon, **non** distingue Fusione/Rituale, che sono una problematica indipendente.

## Criteri di test PPSSPP

1. Il duello parte, le carte originali non sono alterate, il log riporta `native_hooks_ready=1`, `other=1`, `observers=4`.
2. Avian +100 solo sulla Normal propria; Burstinatrix +200, Clayman +300, Wildheart +500 solo per un'altra Normal; Sparkman +400 sia propria sia altra.
3. Un'altra copia della **stessa carta** conta come `other` per la copia scoperta preesistente. Flip di altro mostro **non** deve attivare `observe="other"` di Normal.
4. Testare monster dell'avversario; due o quattro osservatori contemporanei; preservare originale Burattinaio Misterioso e immunità Wildheart.
5. In caso di fallimento, acquisire `ppsspp-debug.log` con `[TF1OTHER]`, `[TF1MULTI]`, `[TF1NORMAL]` e gli esiti attesi/effettivi; distinguere richiesta negata dalla queue da condizione Lua negata.
