# TF1Effects 5G10.52 — Native Flip Summon subscriptions (opt-in)

**Stato: HOST VERIFIED, PPSSPP DA TESTARE.** Baseline conservata: 5G10.51 RUNTIME PROVEN dall'utente per 6834 e 6836 (Normal/Special).

## Obiettivo e modifica

Si aggiunge il **terzo produttore nativo** di richieste G1: Flip Summon self (`event.native_code == 7`). L'architettura resta quella nativa, **un'unica riga G1 per carta custom**, con `tf1_mtp_check`/`tf1_mtp_resolve` condivisi e normale verifica Lua di `condition(ctx,event)`.

Nuovo flag sperimentale `NATIVE_FLIP_TRIGGER_PROBE=1`, **spento per default** e ammissibile solo con `NATIVE_TRIGGER_SUBSCRIPTIONS=1`. Se è spento, 5G10.51 è identico: 6834 reagisce Normal e Special, 6836 solo Special, nessun Flip custom.

Nuovo adapter: `src/tf1_flip_trigger_probe.c`, `src/tf1_flip_trigger_probe_bridge.S`, `include/tf1_flip_trigger_probe.h`.

### Punto nativo verificato

`libduel_eng.prx` EU non modificato SHA-256:
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.

Nel producer Flip self (`0x1E9EC`), **dopo tutti i confronti ID originali**, l'uscita dei candidati non riconosciuti è:

```asm
0x1F1A8  addiu v1,zero,0x1005       # ultimo caso speciale nativo
0x1F1AC  beql  v0,v1,0x1F1BC       # non intercettato
0x1F1B0  lui   v1,0x11             # delay slot del branch-likely
0x1F1B4  b     0x1F218             # unica uscita custom non-match intercettata
0x1F1B8  lw    v0,0(s0)            # delay slot da EMULARE sul fallback
0x1F1C8  lbu   a2,0(s0)            # inizio percorso whitelist nativa
...
0x1F20C  jal   0x49E40            # richiesta evento 0x07 G1
```

Il nuovo bridge sostituisce solo le due istruzioni a `0x1F1B4/1F1B8`, con controllo C sulla whitelist delle carte custom già scoperta all'avvio:

- Se ID **non** sottoscritto: ripristina `lw v0,0(s0)` prima di andare a `0x1F218` (fallback originale).
- Se ID sottoscritto: conserva il Card ID in `v0` e va a `0x1F1C8`, riutilizzando la richiesta G1 nativa esistente.
- Tutti gli ID riconosciuti dai confronti precedenti seguono gli stessi rami del gioco originale, senza passare dal bridge.
- I registri e HI/LO sono salvati/ripristinati attorno alla chiamata C; non esiste codice Lua nel produttore.

A duello avviato il broker sarà abilitato **solo se tutti e tre** gli adattatori Normal, Special e Flip sono installati; un errore fa fallire le condizioni del broker (fail-closed).

**Limiti statici:** il codice originale fornisce una finestra di Flip Summon con codice `0x07`, ma non prova che ogni Flip Summon personalizzata arrivi alla stessa whitelist sotto tutte le regole e non dimostra assenza di regressioni dinamiche. Il comportamento andrà testato in PPSSPP; non dichiariamo runtime proven.

## Compilazione PSPDEV/Docker

Salvare PRX, savegame e cartelle custom della 5G10.51. Eseguire dal progetto estratto:

```bash
make probe NATIVE_TRIGGER_SUBSCRIPTIONS=1 NATIVE_FLIP_TRIGGER_PROBE=1 NATIVE_MULTI_TRIGGER_PROBE=0 FUSION_TRIGGER_PROBE=1 NATIVE_NORMAL_TRIGGER_PROBE=1 FUSION_AB_VARIANT=1 FUSION_OBSERVER=0 SUMMON_ROUTE_PROBE=0 SUMMON_EVENT_TRACE=0 LUA_COST_V1=1
```

Installare `build/TF1Effects_UNIFIED_PROBE.prx` come `TF1Effects.prx` nell'installazione PPSSPP, poi **riavviare completamente PPSSPP**. Nessun PRX PSP già compilato è fornito: non disponiamo di PSPDEV in questa sessione.

## Carta di prova 6839 (INCLUSA senza immagini)

Copiare `examples/5G10_52_6839/card.toml` e `effect.lua` in `PSP/PLUGINS/TF1Effects/cards/6839/`. Copiare in tale cartella i tre GIM diagnostici (ad esempio da 6834): `cardh.gim`, `cardm.gim`, `thumbnail.gim`. Verificare che ID 6839 sia libero nella propria installazione (in caso contrario cambiare cartella, TOML e Lua coerentemente).

Mostro con Effetto LUCE, Guerriero, Liv. 4, ATK 1500 / DEF 1200.

```lua
return effect {
    card_id=6839,
    on="monster_summoned",
    condition=function(ctx,event)
        return event.native_code==7
    end,
    resolve=function(ctx)
        ctx:gain_lp(700)
    end
}
```

Nessuna modifica alla sintassi pubblica `on`; il filtro 7 è in `condition(ctx,event)` come per 6836 che filtra 8.

## Test PPSSPP (da registrare, non presunti)

1. **Flip Summon manuale 6839:** Posizionarla coperta in Difesa, passare al turno successivo e selezionare volontariamente Evocazione per Scoperta. Atteso **+700 LP una sola volta**.
2. **Evocazione Normale 6839:** atteso **0 LP** per questo script.
3. **Evocazione Speciale 6839:** ad esempio Cybergiara o Sepoltura Prematura, atteso **0 LP**.
4. **Controllo 6834:** Normal e Special ancora **+1000 LP** ciascuna (condizione specifica di 6834); Flip non deve causare l'effetto 6834 se Lua rifiuta codice7.
5. **Controllo 6836:** Normal nessun effetto, Special **+300 LP**, Flip nessun effetto.
6. Verificare attivazioni manuali assenti, duplicati, crash, comportamento carte native e log.

Non confondere **Flip Summon** manuale di un mostro Set con un mostro semplicemente scoperto perché attaccato o da effetto. Nel primo caso ci aspettiamo `native_code=7`; gli altri casi sono test separati.

Log PPSSPP: `[TF1FLIP] install=0 site=1F1B4`, `[TF1MULTI] all_three_installed=1`, `[TF1MULTI] check7=... resolve7=...`; contatori non equivalgono automaticamente a esecuzioni Lua confermate.

**Rollback:** ricopiare il PRX 5G10.51 funzionante e riavviare completamente l'emulatore. Oppure ricompilare con `NATIVE_FLIP_TRIGGER_PROBE=0` per tornare alla topologia 5G10.51. Nessun file nativo del gioco viene distribuito o modificato.

## Test host

```bash
make test-flip-trigger-subscriptions ORIGINAL_DUEL_PRX=/path/libduel_eng.prx
make test-trigger-subscriptions ORIGINAL_DUEL_PRX=/path/libduel_eng.prx
make test-multi-trigger ORIGINAL_DUEL_PRX=/path/libduel_eng.prx
make test-normal-trigger test-explicit-on
```

Il primo testa le firme native, le registrazioni reali G1, le callback C su 6/7/8 e **Lua 5.4 reale** per tre carte diverse. Il bridge è stato assemblato per MIPS32r2 con Clang (warning PIC `.cprestore` ereditato dalla topologia degli altri bridge). Non equivale alla build PSP né al test runtime.
