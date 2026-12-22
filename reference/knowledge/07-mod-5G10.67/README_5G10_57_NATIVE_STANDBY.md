# TF1Effects 5G10.57 — Standby Phase (sperimentale)

**Stato:** verificato sul computer host e sul PRX europeo originale (audit statico); **NON ancora verificato in PPSSPP**. L'ultima baseline confermata in gioco è **5G10.56** (Normal, Flip e Special, quattro Eroi vanilla).

## Obiettivo

Aggiungere un quarto momento di attivazione agli effetti custom usando il normale registro G1, senza introdurre un event bus parallelo. La nuova sottoscrizione `on = "standby_phase"` riguarda una finestra di Standby del motore originale, **non** tutte le fasi o tutti gli eventi dell'altro giocatore. Questa prima prova è *self*, non *other*.

## Compilazione

Da Fedora, nella cartella principale del progetto:

```sh
make all
```

Il flusso di build utilizza PSPDEV/Docker soltanto per il PRX e **Python 3 sul sistema host** per lo staging dei manifest, secondo la correzione 5G10.56. Non occorre passare flag. Salva il PRX 5G10.56 funzionante prima di installare il nuovo.

Il packaging finale deve contenere, oltre alle precedenti carte:

```text
release/PSP/PLUGINS/TF1Effects/cards/hero-neos/card.toml
release/PSP/PLUGINS/TF1Effects/cards/hero-neos/effect.lua
```

Per Neos non sono necessari GIM né modifiche alle statistiche o al database vanilla. Tutti e cinque gli Eroi sono già nel gioco originale.

## Il quinto esempio: Elemental HERO Neos, ID 6653

`card.toml` (unica dichiarazione dell'ID):

```toml
schema_version = 2
id = 6653
mode = "vanilla_effect"
```

`effect.lua`:

```lua
return effect {
    on = "standby_phase",
    condition = function(ctx, event)
        return event.native_code == EVENT.STANDBY_PHASE
    end,
    resolve = function(ctx)
        ctx:gain_lp(500)
    end
}
```

La cartella si chiama `hero-neos`; nessun `card_id` in Lua. `EVENT.STANDBY_PHASE` vale internamente `2`; Normal=6, Flip=7, Special=8 restano invariati.

## Matrice di test (5 carte x 4 eventi)

| Carta / evento | Standby (2) | Normal (6) | Flip (7) | Special (8) |
|---|---:|---:|---:|---:|
| Avian 6310 | – | +100 LP | – | – |
| Burstinatrix 6311 | – | – | – | +200 LP |
| Clayman 6312 | – | – | +300 LP | – |
| Sparkman 6313 | – | +400 LP | +400 LP | +400 LP |
| **Neos 6653** | **+500 LP (da confermare)** | – | – | – |

I 20 casi sono passati **nei test host (Lua reale, registro G1 e contesti simulati)**; non equivalgono ai 20 casi realmente osservati in PPSSPP.

### Prova PPSSPP quando disponibile

1. Installa la release, conferma l'avvio del duello e controlla nel log `[TF1STANDBY] subscribed=1` e `[TF1STANDBY] install=0 site=3FE3C`. `install=1` significa **nessuna sottoscrizione attiva**; valori negativi indicano un errore di installazione.
2. Evoca **Neos** e lascialo scoperto sul terreno attraverso l'inizio di una tua Standby Phase successiva. Verifica se i LP crescono di 500. Non dedurre dal test host che l'effetto si attiverà: il percorso nativo impone ancora un controllo sul record della carta.
3. Prova Normal, Flip e Special di Neos: non devono causare guadagni diagnostici. Ripeti un test per ciascuno dei quattro Eroi della baseline.
4. In caso di mancata attivazione, salva le righe `[TF1STANDBY]` e `[TF1SUB]` dal log. `matched>0` con `check2=0` può indicare che il filtro **nativo** di `record+0x38` ha respinto la richiesta; non aggirarlo arbitrariamente.
5. In caso di regressione, ripristina PRX e cartelle della 5G10.56; non sovrascrivere il plugin funzionante prima di fare la copia.

## Prova nativa, confini e caveat

PRX UE SHA-256: `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.

- Produttore/scan nativo: `0x3FD9C`.
- Ramo originale *nessun ID della whitelist corrispondente*: `0x3FE3C (b 0x3FED4)` e delay slot NOP `0x3FE40`.
- L'adattatore intercetta **solo** quel ramo. Un ID sottoscritto passa al corpo originale a `0x3FE44`; le carte native conservano i confronti originali.
- A `0x3FE54` il motore legge `lhu 0x38($a2)` e a `0x3FE58` scarta la richiesta se zero. Non ne è ancora dimostrato il significato completo né se Neos lo soddisfi. **Questo controllo non è bypassato**.
- A `0x3FEB0` il gioco chiama `0x49E40`, come gli altri produttori già studiati. Il gruppo è G1 e l'evento è `0x02` **per questo percorso nativo**.
- Non è una prova che qualsiasi Mostro sul terreno debba attivarsi a ogni Standby. Se il controllo è specifico di un sottoinsieme di carte native, il prossimo passo sarà chiarirne la semantica prima di cambiare hook.
- Nessuna modifica agli effetti originali o al PRX su disco; il bridge opera solo in RAM in fase di test, con verifica delle due istruzioni originali prima dell'hook.
- Nessuna modifica all'attuale modello Lua per `on="monster_summoned"`. La nuova chiave `on="standby_phase"` è distinta e compilata solo nella modalità sperimentale.

## Verifiche host riproducibili

Da una copia che contenga il PRX originale per il controllo hash:

```sh
python3 tests/test_5g10_57_standby.py --original /percorso/legale/libduel_eng.prx
```

Il test viene eseguito anche senza `--original`, ma allora **non** verifica le 14 firme MIPS; nel report non si deve confondere il solo test Lua con l'audit binario.

Le regressioni legacy condividono file temporanei in `build/`: lanciarle **in sequenza**, mai in parallelo.
