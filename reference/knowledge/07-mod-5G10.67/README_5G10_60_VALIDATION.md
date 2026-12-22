# TF1Effects 5G10.60 — Aggiornamento correttivo della 5G10.59

Questa versione include soltanto due correzioni emerse nell'audit del codice:

1. **Broker G1**: gli hook senza candidati (ritorno `1`) sono considerati saltati correttamente, non falliti; la disponibilità è stabilita dopo i quattro produttori, compresa la Standby. Un fallimento di hook richiesto disattiva il broker.
2. **Lua `EVENT`**: le quattro costanti simboliche sono ora *read-only*; `on = {EVENT.NORMAL_SUMMON, EVENT.STANDBY_PHASE}` continua a significare OR. Le dichiarazioni `on` legacy restano supportate.

Nessun cambiamento al batch, ai Card ID o agli hook MIPS. Sono ancora inclusi Avian, Burstinatrix, Clayman, Sparkman e Wildheart (solo LV3–4). Il Card ID resta nel TOML. I tre trigger Normal/Flip/Special sono stati confermati nel gioco con la versione 5G10.56; Standby e le nuove sottoscrizioni esatte NON hanno ancora una conferma PPSSPP.

Compilazione su Fedora con Docker PSPDEV:

```bash
make all
```

Verifiche host aggiuntive:

```bash
python3 tests/test_5g10_60_audit.py
python3 tests/test_5g10_59_symbolic.py
python3 tests/test_5g10_59_reject_on.py
```

Le suite di regressione 5G10.50–5G10.59 e lo staging delle cinque cartelle sono state eseguite con successo. Per dettagli e limiti vedere `RAPPORTO_5G10_60.md`.
