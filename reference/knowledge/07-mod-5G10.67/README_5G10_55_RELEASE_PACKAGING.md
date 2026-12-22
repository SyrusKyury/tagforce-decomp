# TF1Effects 5G10.55 — `make all` con release Eroi completa

Versione correttiva per la 5G10.54. Non richiede nuovi argomenti di compilazione.

```sh
make all
```

Dopo la compilazione PSP riuscita, devono essere presenti:

```text
release/PSP/PLUGINS/TF1Effects/
├── TF1Effects.prx
├── plugin.ini
└── cards/
    ├── 4661/           # esempi custom già nel repository
    ├── 4665/
    ├── hero-avian/
    │   ├── card.toml
    │   └── effect.lua
    ├── hero-burstinatrix/
    │   ├── card.toml
    │   └── effect.lua
    ├── hero-clayman/
    │   ├── card.toml
    │   └── effect.lua
    └── hero-sparkman/
        ├── card.toml
        └── effect.lua
```

I quattro Eroi non richiedono nuove immagini GIM: sono carte originali.
`card.toml` è l'unica fonte di `id`; Lua usa i simboli
`EVENT.NORMAL_SUMMON`, `EVENT.FLIP_SUMMON`, `EVENT.SPECIAL_SUMMON`.

## Test automatici disponibili (senza Docker)

```sh
python3 tests/test_5g10_55_release.py
python3 tests/test_5g10_54_default_build.py
python3 tests/test_5g10_53_manifest.py
python3 tests/test_5g10_53_vanilla_heroes.py
python3 tests/test_5g10_51_subscriptions.py
python3 tests/test_5g10_52_flip.py
```

**Esegui i test in sequenza**: alcune suite rigenerano fixture condivise
dentro `build/` e possono interferire l'una con l'altra se avviate in parallelo.

## Quando puoi verificare in PPSSPP

- Avian: +100 LP solo Normal Summon.
- Burstinatrix: +200 LP solo Special Summon.
- Clayman: +300 LP solo Flip Summon manuale.
- Sparkman: +400 LP su Normal, Flip e Special.

Il batch resta *non verificato su PPSSPP*; salva la precedente PRX 5G10.51.
Questa correzione agisce soltanto sul packaging della release, non
modifica l'architettura dei trigger.
