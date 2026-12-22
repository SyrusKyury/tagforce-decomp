# TF1Effects 5G10.60 — Audit e validazione di 5G10.59

## Esito e perimetro

**Audit HOST: PASS, con 2 difetti riproducibili corretti.** Prima di iniziare è stata verificata l'integrità del binario originale europeo `libduel_eng.prx` (SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`), estratto dal progetto originale. Il verificatore 5G10.59 ha riscontrato le 14 firme native del produttore Standby e validato i cinque Eroi nelle sei lingue di gioco. Non sono stati cambiati indirizzi di hook, opcode originali, trampoline assembly, G1 callback, TOML, né la logica `on` ad OR.

**Non eseguiti:** compilazione del PRX finale con PSPDEV, avvio PPSSPP, validazione del gate nativo Standby `record+0x38`. Il test host chiama le callback con contesti simulati, NON rappresenta il passaggio reale del produttore Standby durante il duello. La baseline runtime resta 5G10.56, con Normal/Flip/Special confermati dall'utente.

## Difetto 1 — Disponibilità del broker legata a hook senza sottoscrizioni

In 5G10.59, `src/main.c` richiedeva `ftp_install==0 && ntp_install==0 && flp_install==0` per chiamare `tf1_mtp_set_ready(1)`. Ciascun hook ritorna **1 quando non esistono candidati e la sua installazione viene legittimamente omessa**. Perciò un profilo Standby-only oppure Normal-only poteva disabilitare *tutte* le callback del broker, anche se il proprio produttore era stato installato correttamente. Era inoltre possibile pubblicare la disponibilità del broker *prima* di conoscere l'esito dell'hook Standby.

Correzione in `include/tf1_trigger_readiness.h` e `src/main.c`: un produttore è pronto solo se `(count > 0 && install_status == 0)` oppure `(count == 0 && install_status == 1)`. Qualsiasi errore negativo fa fallire chiuso il broker. La disponibilità viene pubblicata **una volta sola, dopo** la verifica di Special, Normal, Flip e Standby. I log mostrano l'esito di ciascuna famiglia. `tests/test_5g10_60_audit.py` controlla entrambe le regole, inclusi il profilo Standby-only, i fail e l'ordine nel sorgente. La funzione inline è stata compilata da Clang per MIPS32r2.

**Limite:** il test di installazione è una verifica contrattuale host e del sorgente, non un hook eseguito in PPSSPP. Gli hook nativi non sono stati cambiati.

## Difetto 2 — EVENT era modificabile nonostante il metatable protetto

In 5G10.59 `EVENT.NORMAL_SUMMON` era una chiave presente nella tabella; impostare `__metatable` non rende una tabella immutabile e Lua non invoca `__newindex` quando una chiave esiste già. Uno script poteva riscrivere un simbolo, rischiando una sottoscrizione diversa da quella intesa. `EVENT.UNKNOWN = 6` poteva anche creare una chiave falsa, aggirando la diagnostica sui nomi sconosciuti.

Correzione in `src/tf1_lua_engine.c`: `EVENT` è un proxy vuoto locale allo script; `__index` risolve esclusivamente `STANDBY_PHASE`, `NORMAL_SUMMON`, `FLIP_SUMMON` e `SPECIAL_SUMMON`; `__newindex` rifiuta qualsiasi assegnazione con errore esplicito; `__metatable` resta protetto. La semantica e i valori delle costanti non cambiano. Tre casi di mutazione vengono rifiutati dal vero Lua 5.4 nel nuovo test, e il batch di cinque Eroi continua a caricarsi.

## Validazioni eseguite

| Ambito | Risultato |
|---|---|
| 5G10.59: cinque Eroi, 40 scenari condizione/evento, una G1 per carta | PASS host C + vero Lua 5.4 |
| Regole esatte di sottoscrizione, `on` vecchio e simbolico | PASS host |
| Simboli `EVENT` protetti e nomi ignoti rifiutati | PASS host |
| Installazione richiesta / installazione saltata / fallimento, quattro famiglie | PASS host (helper e controllo sorgente) |
| Compilazione helper per target MIPS32r2 | PASS Clang, oggetto ELF MIPS |
| PRX EU originale, hash, 14 firme Standby | PASS statico |
| CardInfo EU di tutte le sei lingue, livelli 3-4 | PASS statico |
| `make stage-cards`, cinque hero con solo TOML/Lua e due custom storiche | PASS host |
| `make -n all`, Docker per PRX e Python su Fedora per staging | PASS sintattico/dry-run |
| 12 suite di regressione 5G10.50–5G10.59 | PASS, eseguite in sequenza |
| Build PSPDEV reale + PRX runtime | **NON ESEGUITA** |
| Attivazione effettiva evento Standby durante il duello | **NON VERIFICATA** |

Suite di regressione eseguite in sequenza: test_5g10_50_multi, test_5g10_51_subscriptions, test_5g10_52_flip, test_5g10_53_manifest, test_5g10_53_vanilla_heroes, test_5g10_54_default_build, test_5g10_55_release, test_5g10_56_host_packaging, test_5g10_57_standby, test_5g10_58_multi, test_5g10_58_reject_on, test_5g10_59_reject_on. Un invio monolitico è stato interrotto dal limite di esecuzione del terminale dopo l'output del test 5G10.57; il suo log conteneva PASS. I tre test rimanenti (.58 multi, .58 reject, .59 reject) sono stati eseguiti separatamente e sono passati. Nessuna suite è stata dichiarata superata senza un risultato registrato.

## Riproduzione

In Fedora, nella radice del progetto estratto:

```bash
python3 tests/test_5g10_60_audit.py
python3 tests/test_5g10_59_symbolic.py
python3 tests/test_5g10_59_reject_on.py
make stage-cards
make all
```

`make all` richiede ancora l'ambiente PSPDEV Docker dell'utente e NON è stato eseguito qui. Conservare un backup della build 5G10.56 prima di provare la 5G10.60 in PPSSPP. Per i test futuri osservare `[TF1MULTI] native_hooks_ready=...` e `[TF1STANDBY] ...`: un `0` in `standby` indica installazione omessa/negata secondo il conteggio, mentre `native_hooks_ready=0` significa che il broker rimane inattivo per sicurezza.
