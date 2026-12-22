# TF1Effects 5G10.53 — Batch Eroi Elementali vanilla e ID autorevole nel TOML

**Stato: HOST VERIFIED; PRX PSP e PPSSPP NON testati.** Baseline del progetto: **5G10.51 RUNTIME PROVEN** (6834 Normal/Special, 6836 solo Special). La 5G10.52 Flip ha superato soltanto i test host; la presente 5G10.53 include il percorso Flip ma non lo promuove a runtime verified.

## Obiettivi

1. Usare quattro mostri del gioco originale, senza aggiungere nuove carte al CardInfo né preparare GIM.
2. Dichiarare il Card ID **solo in `card.toml`**; le directory hanno nomi semantici e `effect.lua` non ripete l'ID.
3. Aggiungere soltanto un effetto diagnostico ai mostri vanilla, senza sostituirne nome, statistiche, artwork, ricette o registrazioni native precedenti.
4. Riprodurre tre famiglie native di eventi G1 tramite il broker condiviso: Normal `0x06`, Flip Summon `0x07`, Special `0x08`.

## Matrice dei test (LP guadagnati)

| Carta vanilla | Card ID (solo TOML) | Normal 0x06 | Flip 0x07 | Special 0x08 |
|---|---:|---:|---:|---:|
| Elemental HERO Avian | 6310 | +100 | 0 | 0 |
| Elemental HERO Burstinatrix | 6311 | 0 | 0 | +200 |
| Elemental HERO Clayman | 6312 | 0 | +300 | 0 |
| Elemental HERO Sparkman | 6313 | +400 | +400 | +400 |

I quattro ID sono **già occupati** nel gioco originale, correttamente: i sei archivi linguistici europei forniti li classificano come Mostri Normali. L'audit del registro PRX mostra che nessuno ha una voce G1 originale da sovrascrivere. In questa modalità i quattro file TOML non richiedono `kind`, `atk`, `def`, password o artwork: il gioco continua a fornirli dal proprio database.

## Cartelle e file

Un esempio installato:

```text
PSP/PLUGINS/TF1Effects/cards/
  hero-avian/
    card.toml
    effect.lua
  hero-burstinatrix/
    card.toml
    effect.lua
  hero-clayman/
    card.toml
    effect.lua
  hero-sparkman/
    card.toml
    effect.lua
```

Esempio `hero-avian/card.toml`:

```toml
schema_version = 2
id = 6310
mode = "vanilla_effect"
```

Esempio `hero-avian/effect.lua`:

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

Il caricatore indicizza i nomi delle cartelle leggendo la chiave `id` **nel solo TOML**, passa l'ID risolto al compilatore Lua e rifiuta un eventuale `card_id` Lua incoerente. Il campo `card_id` rimane *opzionale* negli script legacy per compatibilità; nei quattro esempi non viene usato. Una cartella numerica legacy rimane ammessa soltanto se corrisponde all'ID nel TOML. Non occorre più scrivere l'ID nel nome della directory.

## Installazione e build quando sarà possibile testare

1. Salvare una copia della build 5G10.51 funzionante e dei propri file.
2. Estrarre il progetto completo della 5G10.53; non mescolare sorgenti di milestone diverse. In alternativa applicare la patch completa 5G10.53 alla 5G10.52.
3. Copiare **solo** le quattro cartelle di `examples/5G10_53_vanilla_heroes/cards/` (o lo ZIP carte di test) in `PSP/PLUGINS/TF1Effects/cards/`. **Nessun file GIM richiesto.**
4. Compilare con PSPDEV/Docker mediante il comando sotto; installare il PRX compilato al posto del plugin, poi riavviare completamente PPSSPP.

```bash
make all
```

I default del Makefile principale abilitano `DYNAMIC_CARDS`, `LUA_NATIVE_V2` e le altre dipendenze. **Dal profilo 5G10.54, il batch vanilla e gli adattatori Normal/Special/Flip sono ON per default**: il comando da usare è soltanto `make all`. Le opzioni interne restano disponibili per test e rollback; la versione 5G10.51 già confermata è disponibile nel suo archivio separato. La fonte della 5G10.51 runtime è preservata nel suo archivio precedente, non sovrascritta.

## Procedura di gioco (quando potrai provare)

- **Normal:** evoca dalla mano ogni eroe che desideri verificare (con eventuale tributo se il gioco lo richiede); attendi l'effetto e registra la variazione LP.
- **Special:** usa Cybergiara o Sepoltura Prematura come negli esperimenti confermati, con la carta in una posizione ammessa. L'origine non modifica il valore atteso per un normale evento Special `0x08`.
- **Flip:** posiziona un eroe coperto e nel turno successivo seleziona **manualmente Evocazione per Scoperta**. Un mostro scoperto da attacco o effetto non equivale a una Flip Summon.
- Testare le **12 combinazioni** (4 carte × 3 eventi), incluso il controllo che le attivazioni non previste NON guadagnino LP. Mettere più eroi nello stesso duello è un controllo utile per isolamento delle sottoscrizioni.
- Come regressione, verificare ancora 6834 (Normal/Special) e 6836 (solo Special), se sono installate.

## Vincoli e limiti

- Non è stato creato un nuovo card ID e non è stato modificato l'archivio vanilla EHP, il PRX originale né alcun artwork.
- `mode="vanilla_effect"` è un'opzione sperimentale dedicata alle carte *Mostro Normale* vanilla **senza voce G1 nativa**: non è ancora una licenza generale a sostituire gli effetti delle carte originali.
- Il broker conserva **una sola voce G1 per ID**. Il codice di interpretazione Lua non viene chiamato nei produttori di eventi, ma solo in fase di callback nativa.
- I test con C reale, interprete Lua 5.4 e PRX originale *statico* hanno dato esito PASS; non dimostrano il funzionamento in PPSSPP né la riuscita della compilazione PSP, che richiede PSPDEV.
- Se un passaggio fallisce, tornare al PRX 5G10.51 conservato e allegare log `[TF1HERO]`, `[TF1MULTI]`, `[TF1FLIP]` oltre all'esito della singola matrice.

## Test host eseguibili

```bash
python3 tests/test_5g10_53_manifest.py
python3 tests/test_5g10_53_vanilla_heroes.py --original-archive '/percorso/alla/archivio-originale.zip' --original '/percorso/libduel_eng.prx'
python3 tools/validate_cards.py examples/5G10_53_vanilla_heroes/cards
python3 tools/check_vanilla_custom_ids.py '/percorso/alla/archivio-originale.zip' examples/5G10_53_vanilla_heroes/cards
```

L'archivio originale NON è incluso nel pacchetto (contiene asset di gioco di terze parti).
