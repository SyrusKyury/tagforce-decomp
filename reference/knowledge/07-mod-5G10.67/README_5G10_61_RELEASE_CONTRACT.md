# TF1Effects 5G10.61 — Validazione del contratto di distribuzione

Questo aggiornamento della 5G10.60 corregge esclusivamente il packaging dei manifest e il parsing del `card.toml` in C. Non cambia né il comportamento atteso degli effetti né gli hook nativi.

Da Fedora, con il consueto Docker PSPDEV:

```bash
make all
```

Verifiche host indipendenti:

```bash
python3 tests/test_5g10_61_release_contract.py
python3 tests/test_5g10_55_release.py
python3 tests/test_5g10_59_symbolic.py
make stage-cards
```

Lo staging rifiuta più di 24 script Lua, più di 24 nuove carte custom database, override vanilla senza `effect.lua`, schema non uguale a 2 o `mode` sconosciuto. Descrizioni multilinea TOML con triplette di apici singoli o doppi vengono lette in maniera coerente dal parser Fedora e dal lettore manifest PSP.

**Batch attivo invariato:** Avian, Burstinatrix, Clayman, Sparkman e Wildheart (tutti vanilla LV3–4), Card ID soltanto nel TOML, `on = {EVENT.*}` come OR. Nessun nuovo test PPSSPP eseguito qui; la Standby resta da validare in gioco. Baseline runtime confermata: 5G10.56.
