# TF1Effects 5G10.54 — `make all` + eventi simbolici Lua

Questa versione aggiorna la 5G10.53. Per generare il PRX e la struttura di rilascio, dalla cartella del progetto eseguire **solo**:

```bash
make all
```

Il Makefile principale ha già le impostazioni per il batch vanilla: `VANILLA_HERO_BATCH=1`, `NATIVE_TRIGGER_SUBSCRIPTIONS=1`, `NATIVE_FLIP_TRIGGER_PROBE=1`, `NATIVE_NORMAL_TRIGGER_PROBE=1`, `FUSION_TRIGGER_PROBE=1`, `FUSION_AB_VARIANT=1`, `LUA_COST_V1=1`. I diagnostici che alterano la configurazione del probe precedente sono disattivati (`FUSION_OBSERVER=0`, `SUMMON_ROUTE_PROBE=0`, `SUMMON_EVENT_TRACE=0`); il vecchio broker con ID hardcoded è disattivato (`NATIVE_MULTI_TRIGGER_PROBE=0`). Queste sono **impostazioni interne**: non serve copiarle nel comando. Le opzioni rimangono disponibili per test o rollback, senza incidere sulla semplicità della compilazione quotidiana.

`make all` usa Docker/PSPDEV come già previsto dal progetto. Crea `build/TF1Effects.prx` e `release/PSP/PLUGINS/TF1Effects/` quando la compilazione PSP riesce. Non è stato generato un PRX in questo ambiente, perché Docker/PSPDEV non è disponibile.

## Costanti Lua

Per le condizioni su eventi nativi di Evocazione usa:

```lua
return effect {
    on = "monster_summoned",
    condition = function(ctx, event)
        return event.native_code == EVENT.NORMAL_SUMMON
    end,
    resolve = function(ctx)
        ctx:gain_lp(100)
    end
}
```

Le costanti disponibili sono:

| Nome | Codice nativo | Significato |
| --- | --- | --- |
| `EVENT.NORMAL_SUMMON` | `0x06` | Evocazione Normale |
| `EVENT.FLIP_SUMMON` | `0x07` | Evocazione per Scoperta *manuale* |
| `EVENT.SPECIAL_SUMMON` | `0x08` | Evocazione Speciale |

`EVENT` è creato nell'ambiente **isolato di ogni script Lua**. I codici numerici preesistenti funzionano ancora, ma i nuovi esempi usano i nomi. `EVENT.SPECIAL_SUMMON` **non** permette di distinguere automaticamente Fusione, Rituale o rianimazione: tutti appartengono potenzialmente all'evento Special. Non viene aggiunta alcuna nuova categoria di evento né modificato l'algoritmo nativo di attivazione.

## Batch pronto, senza immagini custom

Quattro cartelle non numeriche in `examples/5G10_53_vanilla_heroes/cards/` sono pronte per la copia in `PSP/PLUGINS/TF1Effects/cards/`. Nel solo `card.toml` è presente il Card ID; `effect.lua` non lo ripete:

| Mostro vanilla | Condizione Lua | Effetto atteso |
| --- | --- | --- |
| Avian, ID 6310 | `EVENT.NORMAL_SUMMON` | +100 LP solo Normal |
| Burstinatrix, ID 6311 | `EVENT.SPECIAL_SUMMON` | +200 LP solo Special |
| Clayman, ID 6312 | `EVENT.FLIP_SUMMON` | +300 LP solo Flip |
| Sparkman, ID 6313 | `return true` | +400 LP su Normal, Flip e Special |

È voluto che Sparkman usi `true`: consente tutti e tre gli eventi forniti dal broker senza una clausola ridondante. Il banco test resta formato da 12 casi (quattro carte × tre eventi), inclusi i controlli negativi.

Questi quattro Mostri Normali vanilla conservano database e immagini originali; non creare GIM. Evitare di mescolare esempi custom precedenti con gli stessi ID. Salvare una copia della 5G10.51, già validata in PPSSPP, prima di installare un PRX sperimentale.

**Flip Summon:** posizionare il mostro coperto e scoprirlo volontariamente in un turno successivo; scoprirlo con attacco/effetto non è il test equivalente.

## Validazione riproducibile sul computer host

```bash
python3 tests/test_5g10_54_default_build.py
python3 tests/test_5g10_53_manifest.py
python3 tests/test_5g10_53_vanilla_heroes.py
python3 tests/test_5g10_51_subscriptions.py
python3 tests/test_5g10_52_flip.py
```

I test host eseguono davvero Lua 5.4 e il codice C, ma **non certificano** la compilazione PSP o il comportamento in PPSSPP. La 5G10.51 è confermata runtime per Normal/Special; il Flip della 5G10.52 e il batch vanilla della 5G10.53/54 restano da provare in gioco.
