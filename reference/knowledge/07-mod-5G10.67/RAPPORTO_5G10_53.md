# Rapporto tecnico TF1Effects 5G10.53 — Event subscriptions per carte vanilla

**11 novembre 2026 — HOST VERIFIED, PPSSPP NON ANCORA ESEGUITO**

## Richiesta e criterio di successo

Quattro Elemental HERO vanilla, nessuna nuova registrazione CardInfo/immagine, quattro diversi contratti di trigger, **identificativo dell'autore contenuto solo in `card.toml`**. Una sola registrazione native G1 per ciascuno dei quattro ID, senza toccare eventuali registrazioni native già esistenti.

## Architettura della modifica

- `src/tf1_card_manifest.c`, `include/tf1_card_manifest.h`: catalogo deterministico dei `cards/<alias>/card.toml`, ID ricavato dalla chiave `id`, ordinamento per ID, rifiuto di duplicati/incongruenze, nomi di path controllati, limite di capacità.
- `src/tf1_dynamic_cards.c`: con `TF1_VANILLA_HERO_BATCH`, usa questo catalogo per i nuovi custom reali, ma **non** inserisce i manifest con `mode="vanilla_effect"` nell'elenco delle nuove carte. Gli eroi rimangono completamente vanilla nel database.
- `src/tf1_lua_engine.c` e `src/tf1_lua_native.c`: caricamento Lua associato all'ID già risolto; accettazione di script `on="monster_summoned"` senza `card_id` per i manifest; nuova scansione dei soli manifest vanilla.
- `src/tf1_multi_trigger_probe.c`: il broker G1 permette i quattro Mostri Normali vanilla ammessi soltanto se `get_card_kind(id)==0` e il card ID **non** compare nelle 455 righe native originali G1; genera una voce G1 per ciascuna carta, condividendo le callback tra i codici 6, 7 e 8.
- `src/tf1_fusion_trigger_probe.c`: percorso Special che ammette l'ID sottoscritto anche per i normali vanilla; non altera i predicati delle carte native.
- `src/main.c` e `src/tf1_graphics.c`: caricamento e risoluzione dei file tramite alias semantici; nessuna aggiunta di grafica per i vanilla.
- `Makefile`, `Makefile.psp`, `tools/generate_original_g1_ids.py`, validatori Python: opt-in e guardia contro collisioni originali.

Ogni nuovo comportamento è protetto dal flag **`VANILLA_HERO_BATCH=1`**; in assenza del flag rimane il comportamento precedente. Il fallback per directory numeriche legacy è conservato e le loro chiavi `id` vengono controllate quando la modalità è attiva. Non è stata ampliata la DSL Lua: stessi `on`, `condition(ctx,event)` e `resolve(ctx)`.

## Matrice attesa

| ID (solo TOML) | Mostro | Evento 6 | Evento 7 | Evento 8 |
|---:|---|---:|---:|---:|
| 6310 | Elemental HERO Avian | +100 | 0 | 0 |
| 6311 | Elemental HERO Burstinatrix | 0 | 0 | +200 |
| 6312 | Elemental HERO Clayman | 0 | +300 | 0 |
| 6313 | Elemental HERO Sparkman | +400 | +400 | +400 |

Si tratta di un **test degli hook nativi**, non di una modifica permanente alle regole delle quattro carte. È intenzionale che ai mostri originali venga applicato un effetto diagnostico esterno al loro testo.

## Evidenze verificate

- Database EHP vanilla italiano: ID 6310, 6311, 6312, 6313 presenti e tutti `kind=0`; verifica incrociata allineata in **sei lingue europee**.
- Nessuno dei quattro ID è presente nelle 455 registrazioni G1 vanilla censite; la nuova guardia `s_original_g1` rifiuta ogni ID nativo esistente.
- PRX EU originale SHA256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`: 13 parole MIPS ai siti Normal/Special e 14 al sito Flip corrispondono; prova negativa su hash alterato riuscita.
- Compilatore C e **vero Lua 5.4** del progetto: quattro manifest senza `card_id` nei Lua, quattro programmi distinti, **una voce G1 per ciascuno**, nessun duplicato, 12 combinazioni evento/carta coerenti e test di rifiuto per contesti errati.
- Controlli negativi del parser TOML: duplicazione di ID in cartelle diverse, ID non coincidente con directory numerica, mancanza del campo ID, schema non valido, path traversal, mode invalido — tutti respinti.
- Regressioni host del broker 5G10.51 e dell'adattatore Flip 5G10.52: PASS (vedi test Python nel progetto).

## Non ancora dimostrato

- **Compilazione PRX finale con PSPDEV** (toolchain non installata in questo ambiente).
- **PPSSPP runtime per 5G10.53**, inclusa l'ammissione di Mostri Normali vanilla attraverso tutti i tre produttori.
- **Flip Summon runtime** in generale, già HOST VERIFIED in 5G10.52 ma non ancora testata dal giocatore.
- Assenza di regressioni universali tra tutte le carte originali; le guardie si basano sul registro G1 originale e sulla verifica runtime del tipo carta.

## Distribuzione

1. ZIP progetto completo basato direttamente sulla 5G10.52.
2. ZIP patch incrementale rispetto alla 5G10.52.
3. ZIP *solo carte di test* installabili senza GIM.

Il file `README_5G10_53_VANILLA_HERO_BATCH.md` contiene esattamente procedura, comando build e matrice dei test differiti.
