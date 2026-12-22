# TF1Effects 5G10.56 — fix Python packaging (PSPDEV Docker)

The PSPDEV Docker image can compile/link the PRX, but it has no `python3`.
The previous 5G10.55 ran `tools/stage_cards.py` *inside* the image after
`psp-prxgen` completed. This caused `make all` to fail with Error 127 despite
having successfully created `build/TF1Effects.prx`.

## Normal build

From the project root on Fedora:

```sh
make all
```

The outer (host) Makefile performs metadata generation with host Python,
then builds the PSP PRX with Docker, and **after Docker returns** invokes
`make stage-cards` on the host. No new compile flags or additional Python
install inside PSPDEV are needed.

## Recover the *already compiled* 5G10.55 release (without rebuilding)

From the extracted 5G10.55 project root on Fedora, use the existing script:

```sh
python3 tools/stage_cards.py --project . --output release/PSP/PLUGINS/TF1Effects/cards --include-heroes 1 --lua-engine 1
```

In 5G10.56, the equivalent shorter recovery command is `make stage-cards`.
Do not overwrite your runtime-confirmed 5G10.51 PRX without keeping a backup.

## Tests (host only)

```sh
python3 tests/test_5g10_56_host_packaging.py
python3 tests/test_5g10_55_release.py
```

The 4 vanilla HERO folders must appear under
`release/PSP/PLUGINS/TF1Effects/cards/`. A completed PRX build does not
validate the new Flip/vanilla-trigger hooks at runtime: PPSSPP tests remain
outstanding.
