# TF1Effects 5G10.56 — packaging Python dal sistema host

## Diagnosi

Il build 5G10.55 ha completato `psp-fixup-imports` e `psp-prxgen` creando `build/TF1Effects.prx`, poi `make -f Makefile.psp package` ha fallito con `make: python3: No such file or directory` (Errore 127). Il Python di Fedora è disponibile, perché `make all` ha già eseguito `prepare-metadata` sul sistema host. Il container PSPDEV è sprovvisto di `python3`. Non si tratta di un errore di compilazione C, dei trigger o di Lua.

## Correzione

- `Makefile.psp` produce PRX e copia `plugin.ini`, non invoca più `python3` nella image PSPDEV.
- `Makefile` host chiama `make stage-cards` **dopo** il sub-make PSPDEV sia per `all` sia per `probe`.
- `stage-cards` usa lo stesso `tools/stage_cards.py` della 5G10.55, mantiene validazione del `card.toml`, duplicati, profilo vanilla e copia delle immagini.
- `make all` resta l'unico comando per build completo, senza flag.
- `make stage-cards` permette di completare una build PRX già riuscita senza ricompilare.

## Validazione host eseguita

- `python3 tests/test_5g10_56_host_packaging.py` — PASS, esegue **il vero** target `make stage-cards` in una directory temporanea e verifica i quattro Eroi.
- `python3 tests/test_5g10_55_release.py` — PASS, verifica manifest validi e fail-closed con duplicati, mismatch, script mancanti e TOML multilinea.
- `python3 tests/test_5g10_54_default_build.py` — PASS, preset `make all` e nomi simbolici EVENT.
- `python3 tests/test_5g10_53_manifest.py` — PASS, directory semantiche e single source TOML.
- `python3 tests/test_5g10_53_vanilla_heroes.py` — PASS, 4 carte vanilla, 12 casi C/Lua su host.

Nessun Docker PSPDEV disponibile in questo ambiente di verifica; nessun nuovo PRX PSP compilato e nessun test PPSSPP. La baseline runtime-provata resta 5G10.51; Flip e i quattro Eroi sono da verificare nel gioco.

## Recupero immediato senza patch

Sulla vecchia 5G10.55 già compilata, dalla radice del progetto su Fedora:

```sh
python3 tools/stage_cards.py --project . --output release/PSP/PLUGINS/TF1Effects/cards --include-heroes 1 --lua-engine 1
```

Nella 5G10.56 è sufficiente:

```sh
make stage-cards
```

Se invece vuoi ricompilare dall'inizio, sempre e soltanto:

```sh
make all
```
