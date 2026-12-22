# TF1Effects 5G10.64 — Tre eventi battaglia + analisi delle Evocazioni Speciali

**Base:** 5G10.63 End Phase. **Compilazione:** `make all` dalla directory che contiene `Makefile`; non sono necessari flag. Staging su Fedora, `release/PSP/PLUGINS/TF1Effects/` con i cinque Eroi vanilla e le due carte custom precedenti. **Non includere nello stesso profilo altre cartelle dei cinque Eroi**. Conservare la build 5G10.61 osservata funzionante in PPSSPP.

## Implementato: tre ulteriori eventi nativi sperimentali

Il `libduel_eng.prx` EU originale (SHA256 6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91) contiene producer per i codici `0x12`, `0x14`, `0x16`, tutti con un percorso verso la routine nativa `0x49E40`. Il broker G1 riconosce questi tre codici, li sottoscrive in `event_mask` a 32 bit, e lascia decidere al gioco quando presentare una candidatura.

| Nuovo simbolo | Codice | Significato osservato nel PRX | Stato |
|---|---:|---|---|
| `EVENT.ATTACK_DECLARED` | `0x12` | dichiarazione di attacco | implementato; G1 PPSSPP da provare |
| `EVENT.DAMAGE_STEP_STARTED` | `0x14` | Damage Step | implementato; G1 PPSSPP da provare |
| `EVENT.BATTLE_DESTROYED` | `0x16` | mostro distrutto e inviato in battaglia (non distruzione per effetto) | implementato; G1 PPSSPP da provare |

Le cinque sottoscrizioni precedenti Normal/Flip/Special/Standby/End rimangono attive. Non sono stati inseriti nuovi hook MIPS. Una sola registrazione G1 per carta. Questi tre eventi hanno *origine nel producer originale* ma il fatto che `0x49E40` venga chiamata **non prova ancora che ogni carta del broker venga ammessa**: per questo il log distingue callback vista, candidatura rifiutata, check positivo e resolve.

In Lua, una dichiarazione di esempio è:

```lua
return effect {
    on = { EVENT.NORMAL_SUMMON, EVENT.ATTACK_DECLARED, EVENT.DAMAGE_STEP_STARTED },
    condition = function(ctx, event)
        return event.native_code == EVENT.ATTACK_DECLARED
            or event.native_code == EVENT.DAMAGE_STEP_STARTED
            or summon_type(event, "normal")
    end,
    resolve = function(ctx) ctx:gain_lp(100) end
}
```

`ctx.event_code` è disponibile anche durante `resolve(ctx)` per distinguere quale evento nativo sta risolvendo. I nuovi `event.type` sono rispettivamente `attack_declared`, `damage_step_started`, `battle_destroyed`. Non viene inventato un bersaglio di attacco, un attaccante o la causa della distruzione.

## Evocazioni Speciali — classificazione corretta

La sottoscrizione `EVENT.SPECIAL_SUMMON` (`0x08`) copre le Evocazioni Speciali ammesse dal broker. **Non** codifica automaticamente il metodo. In questa versione `summon_type(event,"normal")`, `"flip"` e `"special"` funzionano come *categorie* sulla base del codice nativo verificato. `summon_type(event,"fusion")` e `"ritual"` restano **false** finché non si ricostruisce una provenienza nativa affidabile; nessuna carta viene falsamente classificata per il suo tipo (es. Mostro Fusione rianimato != Evocazione per Fusione). I simboli `EVENT.FUSION_SUMMON` e `EVENT.RITUAL_SUMMON` non sono attualmente disponibili; la VM li rifiuta esplicitamente anziché attivare un evento sbagliato. NON considerarli implementati.

Per preparare la ricerca dei metodi, il broker registra una coda **limitata di dati grezzi** per gli eventi code8 delle carte con G1 custom: `[TF1SUM] id=... source=... flags=... payload=... op0=...` e `[TF1SUM] lost=...`. Nessuno di questi valori è, da solo, un metodo di Evocazione. `tools/compare_5g10_64_summon.py primo.log secondo.log` confronta solo osservazioni dello **stesso ID** e NON deduce metodologie. La traccia *non registra automaticamente* mostri Fusione/Rituale non iscritti al nostro broker: per confrontare una vera Fusione o un Rituale servirà un successivo probe nativo read-only dedicato ai loro percorsi.

## Test PPSSPP rapidi (un Eroe alla volta)

1. Verifica `make all`, apertura duello, log `[TF1MULTI] native_hooks_ready=1` e `install=0` per End/Standby; backup del PRX confermato 5G10.61.
2. **Avian 6310** scoperto: dichiara un attacco; nuovo evento `0x12` atteso **+100 LP** se il candidato G1 viene ammesso.
3. **Burstinatrix 6311** scoperta: entra in Damage Step; nuovo evento `0x14` atteso **+200 LP** se la finestra viene consegnata.
4. **Clayman 6312**: fai avvenire una distruzione in battaglia e osserva il log prima di inferire a quale carta viene notificato `0x16`; se il gioco rimuove il mostro prima della callback, il broker può non ricevere una candidatura.
5. **Sparkman 6313**: sottoscritto a tutti gli otto eventi; verifica anche le cinque finestre precedenti, e che ogni evento aggiunga +400 senza ripetizioni arbitrarie. **Wildheart 6478** conserva la sua immunità alle Trappole.
6. Per confrontare due fonti di Evocazione Speciale sullo **stesso Sparkman**, prova Evocazione tramite effetto dal Deck (Cyber Jar) e rianimazione dal Cimitero (Premature Burial). Salva due ritagli del log con `[TF1SUM]`, confronta con lo script. Questo è *solo* uno studio dei dati nativi, non una prova Fusione/Rituale.
7. Per Fusione/Rituale: annota come controllo futuro una Fusione genuina con Polymerization, un Rituale originale con carta Rituale 6617 e la rianimazione degli stessi mostri. **La 5G10.64 non classifica ancora questi metodi**: la prossima fase richiederà un osservatore nativo specifico su questi percorsi.

### Diagnostica

```bash
L="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; grep -aE '\[TF1(BATTLE|SUM|END|STANDBY|MULTI|SUB)\]' "$L" | tail -100
```

`[TF1BATTLE] seen=a,b,c rejected=d,e,f` distingue un ingresso G1 da un rifiuto di contesto. `[TF1BATTLE] checks=a,b,c resolves=d,e,f` indica candidati superati ed effetti effettivamente invocati; ordine dei tre campi: **18/20/22**. Se `seen=0` dopo il test, NON supporre automaticamente che manchi il producer: può mancare l'ammissione della carta in G1 o la finestra scelta.

## Verifiche host e limite runtime

- `python3 tests/test_5g10_64_battle.py --original /percorso/libduel_eng.prx` (opzionale PRX originale) controlla le tre famiglie, le firme G1 e 80 esecuzioni di callback C/Lua5.4; non riproduce il vero duello PPSSPP.
- `python3 tests/test_5g10_64_summon_compare.py` verifica la comparazione senza attribuzioni metodologiche inventate.
- `make stage-cards` prepara sette directory, `make -n all` verifica il percorso di compilazione; la PRX finale PSPDEV NON è stata compilata nell'ambiente dell'assistente.
- `MATRICE_TEST_5G10_64_80.csv` registra 40 prove evento base, 20 di contesto Standby e 20 End. Le prove battaglia sono **aspettative condizionate alla conferma della consegna nativa**, non successi PPSSPP già documentati.
