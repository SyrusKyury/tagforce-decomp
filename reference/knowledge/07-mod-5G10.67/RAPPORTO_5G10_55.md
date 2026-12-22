# TF1Effects 5G10.55 — Release Packaging Correctness Audit

Data: 2026-11-11  
Baseline: TF1Effects 5G10.54 (non modifica gli hook o la semantica Lua).

## Problema concreto identificato

Nel `Makefile.psp` originale della 5G10.54 il target `package` copiava
esclusivamente cartelle corrispondenti a `cards/[0-9]*`, filtrandole ulteriormente
per un nome interamente numerico. Il nuovo manifest loader, invece, permette
cartelle semantiche, per esempio `cards/hero-avian/`.

Inoltre i quattro test Eroi erano salvati soltanto in
`examples/5G10_53_vanilla_heroes/cards/`; `make all` non li copiava
automaticamente nella cartella `release/`.

**Impatto:** il test host di caricamento Lua poteva passare senza che i quattro
script di prova fossero installati nella release generata dal comando quotidiano.

## Correzione

`Makefile.psp`, target `package`, ora richiama:

```sh
python3 tools/stage_cards.py --project . \
  --output release/PSP/PLUGINS/TF1Effects/cards \
  --include-heroes $(VANILLA_HERO_BATCH) --lua-engine $(LUA_ENGINE)
```

Il Makefile principale 5G10.54 imposta già `VANILLA_HERO_BATCH=1` e chiama
`make -f Makefile.psp ... package`; **il comando utente resta `make all`**.
Non sono state aggiunte nuove opzioni obbligatorie.

Il nuovo tool standalone:
- legge `id` esclusivamente dal root di ogni `card.toml` per i manifest;
- conserva la compatibilità con directory numeriche `effect.lua` senza TOML;
- accetta cartelle semantiche sicure `[A-Za-z0-9_-]+`;
- include i quattro esempi Eroi se il profilo è attivo;
- copia soltanto `card.toml`, `effect.lua` (con Lua abilitato),
  `cardh.gim`, `cardm.gim`, `thumbnail.gim`;
- rifiuta ID duplicati tra cartelle sorgenti, conflitti di nome,
  mismatch tra directory numerica e `id`, manifest mancanti o script
  mancanti nel batch Eroi;
- ignora righe somiglianti a `id = ...` dentro descrizioni TOML multilinea;
- valida i file prima di sostituire la directory di release, evitando di
  cancellare una copia precedente in caso di configurazione errata.

**Non** modifica il PRX, il motore nativo, il database delle carte o i GIM
originali. Per la carta vanilla, la release include solo il manifest e Lua.

## Test automatici reali (host)

Comando principale:

```sh
/usr/bin/python3 tests/test_5g10_55_release.py
```

Esito:
- PASS: release costruita con quattro cartelle `hero-*` e due cartelle
  numeriche custom preesistenti.
- PASS: le cartelle vanilla contengono solo `card.toml` ed `effect.lua`,
  senza GIM custom o duplicazioni di Card ID in Lua.
- PASS: gli asset GIM dei due esempi custom vengono preservati;
  README e metadati non distribuibili esclusi.
- PASS: profilo disattivato esclude il batch Eroi.
- PASS: doppio ID, cartella numerica incoerente e Lua mancante respinti.
- PASS: in caso di errore, la precedente release resta disponibile.
- PASS: multilinea con riga `id = ...` è trattata come descrizione.
- PASS: CLI reale `tools/stage_cards.py` senza Docker.
- PASS: `tests/test_5g10_54_default_build.py` (profilo `make all`, EVENT).
- PASS: `tests/test_5g10_53_manifest.py` (scansione manifest).
- PASS: `tests/test_5g10_53_vanilla_heroes.py` (quattro HERO, C/Lua 5.4,
  12 casi Normal/Flip/Special).
- PASS: `tests/test_5g10_51_subscriptions.py` (2 carte, runtime Lua host).
- PASS: `tests/test_5g10_52_flip.py` in esecuzione **sequenziale**.

Nota: un tentativo di eseguire alcune suite in parallelo ha prodotto
un falso negativo nel test Flip perché le suite condividono file di
fixture sotto `build/`. Ripetendo il test isolatamente è risultato PASS.
I test sono quindi documentati come *non parallelizzabili* nella
stessa directory di lavoro.

## Limitazioni

- Nessun PSPDEV o Docker utilizzabile in questo ambiente:
  **non è stato compilato un PRX PSP**.
- Nessuna prova di Flip Summon o batch vanilla in PPSSPP:
  stato **HOST VERIFIED**, non **RUNTIME PROVEN**.
- Il controllo sulla presenza dei file di release non sostituisce
  la verifica del funzionamento del gioco.
- I test legacy Normal/Special della baseline 5G10.51 restano
  l'ultimo riferimento confermato dall'utente in PPSSPP.

## Azione futura

Usare il sorgente integrale 5G10.55; dalla directory estratta eseguire
`make all`. Controllare
`release/PSP/PLUGINS/TF1Effects/cards/hero-avian/` (e gli altri tre),
installare la release, e completare il batch dei 12 casi quando possibile.
