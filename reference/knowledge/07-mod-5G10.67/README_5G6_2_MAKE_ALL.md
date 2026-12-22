# 5G.6.2 — `make all` unificato

## Comandi

```sh
make all                 # build completo + staging release
make clean && make all   # build pulita (solo se necessario)
make package             # alias esatto di `make all`
make host-test           # test host esistenti
```

Dal repository estratto, con Docker e immagine `pspdev/pspdev:latest`
disponibili, basta `make all`. Nessun flag CLI richiesto.

### Output

- `build/TF1Effects.prx` — PRX compilato.
- `release/PSP/PLUGINS/TF1Effects/` — PRX, `plugin.ini` e asset presenti
  in `cards/<id>/` (GIM, TOML ed eventuale `effect.lua`).

L'operazione non installa automaticamente i file nella directory di PPSSPP.
Se vuoi provare `ctx:monsters`, copia anche
`examples/5G6_1_4348/effect.lua` in `cards/4348/effect.lua` **prima** di
`make all` o nella directory di installazione del plugin dopo la build.
Conserva il PRX della 5G.5.0 gia' funzionante come rollback.

## Profilo predefinito

Include la stessa combinazione raccomandata in
`README_5G6_1_MONSTER_SNAPSHOTS.md`: `LUA_ENGINE=1`, `LUA_MINIMAL_TEST=1`,
`LUA_NATIVE_V2=1`, `LUA_RUNTIME_CTX=1`, `LUA_FIELD_QUERY=1`,
`ACTIVE_CARD_IDS=` e `ACTIVE_NEW_CARD_IDS=`; abilita anche l'overlay TOML,
le tabelle native, gli archetipi, il rendering GIM esterno e il rental
persistence. `PADDING_SIZE=0x400000` viene preservato.

**Restano spenti:** `LUA_COST_V1` (non validato in PPSSPP nella 5G.6.1),
`GRAPHICS_DECODE_TRACE`, test password e image swap, debug hide ID.
"All" significa tutte le funzionalita' della configurazione corrente,
non tutte le modalita' diagnostiche incompatibili tra loro.

Per esigenze di sviluppo e diagnostica si possono ancora sovrascrivere
singoli parametri da riga di comando; le dipendenze fra flag sono
controllate dal Makefile PSP e il cambio configurazione forza la
ricompilazione degli oggetti interessati.

## Dettagli di implementazione

- Il `Makefile` host contiene un solo blocco `PSP_FLAGS`, usato sia da
  `all`, sia da `clean` e `probe`. Non esistono piu' tre copie della lista
  di flag che rischiano di divergere.
- `make all` usa il target `package` del Makefile PSP, che compila il PRX
  e aggiorna l'albero `release` con le risorse presenti.
- `make package` e' un alias; non riesegue la build due volte.
- La fase `lua-setup` continua a verificare il codice Lua 5.4.9 vendorizzato
  prima di invocare il toolchain PSPDEV.

## Verifica

I test strutturali sul Makefile si eseguono con:

```sh
python3 tests/test_5g6_2_make_all.py
```

Il pacchetto e' stato preparato senza Docker/PSPDEV nell'ambiente di
creazione: questa verifica non sostituisce una compilazione reale o un
test PPSSPP. Per validare le nuove letture del terreno, usare i casi di
`README_5G6_1_MONSTER_SNAPSHOTS.md`.
