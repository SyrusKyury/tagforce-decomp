# TF1Effects 5B.1 — Native Fusion table test (SPERIMENTALE)

## Perché questa prova

La diagnostica 5B.0 V2 ha confermato che il TOML 6830 viene letto come
`kind=2`, ricetta `[6105,6106,0]`, e che il vecchio hook C della funzione di
ricerca in `libduel_eng.prx` restituisce questa ricetta. Tuttavia in PPSSPP
Polimerizzazione non diventa attivabile, quindi la sola registrazione della
ricetta **non prova** che l'intero percorso di evocazione sia integrato.

Questa build è un esperimento A/B: invece del salto MIPS alla funzione C
(5B.0), la versione 5B.1 crea in memoria una copia della tabella nativa
originale (94 record) con le nuove ricette aggiunte. Poi modifica soltanto tre
istruzioni della funzione di ricerca originale `libduel_eng`:

- `+0xA0454` LUI base della tabella (nuovo indirizzo in RAM)
- `+0xA0460` ADDIU base della tabella (nuovo indirizzo in RAM)
- `+0xA047C` SLTIU limite del loop (94 + numero di nuove ricette)

Il codice MIPS della ricerca, tutte le righe vanilla e il controllo degli ID
sono altrimenti invariati. Restano le verifiche sul binario prima della patch;
le ricette rituali usano ancora l'implementazione 5B.0, senza modifiche.

**Attenzione: questa modifica non è una soluzione validata nel gioco.**
Non modifica né ISO né EBOOT né il save. Mantieni il backup funzionante 5A.2.1.

## Preparazione

Usa il tuo `cards/6830/card.toml` funzionante:

```toml
schema_version = 1
id = 6830
name = "Super Fusione Fusionata"
description = "A dragon added dynamically through TF1Effects."
password = "22222222"
restriction = "unlimited"
tags = ["fusion_material"]

[properties]
kind = 2
attribute = 2
type = 1
level = 6
icon = 0
rarity = 0
atk = 3500
def = 1600

[[fusion.recipes]]
materials = [6105, 6106]
```

Copia i tuoi GIM e TOML nella directory cards/; gli esempi del pacchetto
non sostituiscono i file personalizzati funzionanti.

## Build e test in PPSSPP

Usa gli stessi flag della tua build 5A.2.1, più `NATIVE_RECIPES=1`. Il comando
riportato di seguito è un esempio di configurazione già documentata, ma se la
tua configurazione funzionante differiva mantieni i tuoi flag:

```sh
make clean && make ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

1. Backup della PRX stabile e dei salvataggi; usa una copia di test.
2. Chiudi del tutto PPSSPP, sostituisci la PRX e **avvia il gioco senza caricare
   un save state** (va bene il salvataggio normale dal menu del gioco).
3. Controlla il log che riporti:

```text
[TF1M] 5Bdiag preflight OK fusion=1 ritual=0; no-recipes=0
[TF1M] 5B1 native Fusion table count=95 custom=1 ptr=XXXXXXXX
[TF1M] native Fusion/Ritual recipes install=0 (optional)
```

4. Prova una Fusione originale con Polimerizzazione (controllo negativo di regressione).
5. Metti la 6830 nell'Extra Deck, la 6105 e 6106 in mano/terreno e
   Polimerizzazione in mano: verifica se diventa attivabile e se chiede due materiali.
6. Se fallisce, **non** cambiare materiali o TOML; conserva il log.

## Log minimo

```sh
grep -inE '5B1|5Bdiag|native Fusion/Ritual recipes install|[Ee]rror' "$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log" | tail -150 > fusion_5b1_log.txt
```

## Verifiche eseguite

- Test statico sul PRX originale: copia originale 94 + 1 custom, patch dei tre
  opcode controllata, 12 riferimenti rituali validi, rilevazione di alterazione
  dell'originale e controllo *allowed write set*: PASS.
- Test host 5A.2 dynamic-card (parser/overlay regressioni): PASS.
- **PSPDEV build e prova PPSSPP: non eseguite in questo ambiente.**

Non attribuire un'eventuale risoluzione a una causa specifica finché non viene
riprodotta in-game. Se anche questa variante non abilita Polimerizzazione,
l'indagine deve spostarsi sulla feasibility/action registration e sul percorso
di selezione dei candidati, non sulla lettura TOML.
