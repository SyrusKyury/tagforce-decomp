# TF1Effects 5G10.63 — End Phase native G1, batch di cinque HERO vanilla

**Base di partenza:** 5G10.61, confermata preliminarmente in PPSSPP anche su Standby. Questa versione NON è ancora stata compilata con PSPDEV o provata in PPSSPP.

## Compilazione

Dalla directory che contiene `Makefile`, su Fedora con PSPDEV/Docker configurato:

```bash
make all
```

Il packaging viene eseguito da Python sul sistema host, **non** nel container PSPDEV. La release finale si trova in `release/PSP/PLUGINS/TF1Effects/`, con `TF1Effects.prx`, `plugin.ini` e `cards/hero-*` già pronti. Backup del PRX funzionante prima dell'installazione. Non servono GIM: le cinque carte sono vanilla.

**Nuovo evento sperimentale:** `EVENT.END_PHASE` (codice nativo `0x05`). Si combina con `EVENT.NORMAL_SUMMON`, `EVENT.FLIP_SUMMON`, `EVENT.SPECIAL_SUMMON`, `EVENT.STANDBY_PHASE` usando una lista OR, sempre una sola registrazione G1 per carta. ID soltanto in `card.toml`, non in `effect.lua` o nella directory.

L'adattatore patcha il solo salto di **non-correspondence** del catalogo End Phase originale a `0x3B6DC`, lasciando intatti il ramo originale, il controllo field `record+0x38` e `0x3B76C → 0x49E40`. Non esegue Lua nel produttore; il motore nativo decide la finestra e ammette la richiesta, il broker G1 verifica poi la condizione Lua e risolve.

## Controlli rapidi (prima di fare tutte le combinazioni)

1. Compilazione e apertura duello: nessun crash, log `[TF1MULTI] native_hooks_ready=1` e `[TF1END] install=0` se ci sono sottoscrittori.
2. Con **solo Sparkman (6313)** scoperto sul tuo terreno, termina il turno: atteso **+400 LP** durante l'End Phase, non due volte per la stessa finestra. Ripeti al turno successivo. Controlla anche il turno avversario e registra l'eventuale attivazione (non presumere a priori la finestra precisa).
3. Con **solo Avian (6310)** scoperto, attendi End Phase: **+100 LP**. La sua Normal e la sua Standby devono ancora dare +100 LP.
4. Con **solo Burstinatrix (6311)** sul terreno, verifica End con LP **5000** (+200) e **3500** (0); la sua Standby fa l'opposto (0 con 5000; +200 con 3500).
5. Con **solo Clayman (6312)**, End con terreno avversario **vuoto** (+300) / **occupato** (0); la sua Flip Summon deve rimanere +300.
6. Con **solo Wildheart (6478)**, End con LP 3500 e mostro avversario (+500), mentre con 5000 LP o terreno avversario vuoto non deve attivarsi. Verifica che la sua immunità vanilla alle Trappole sia conservata.

Le attese End si riferiscono a quando l'evento nativo viene effettivamente emesso per la carta scoperta. Se il gate nativo `record+0x38` lo impedisce, la prova in PPSSPP è un **FAIL informativo**, non un motivo per bypassare subito la regola originale.

## Matrice degli eventi base (LP 5000; avversario con 1 mostro)

| Eroe, ID | Standby `0x02` | End `0x05` | Normal `0x06` | Flip `0x07` | Special `0x08` |
|---|---:|---:|---:|---:|---:|
| Avian 6310 | +100 | +100 | +100 | 0 | 0 |
| Burstinatrix 6311 | 0 | +200 | 0 | 0 | +200 |
| Clayman 6312 | 0 | 0 | 0 | +300 | 0 |
| Sparkman 6313 | +400 | +400 | +400 | +400 | +400 |
| Wildheart 6478 | +500 | 0 | 0 | 0 | +500 |

**25 prove base.** Evocazione per Scoperta = Flip Summon volontaria di un mostro precedentemente Posizionato, non semplice scoperta in battaglia.

## Matrice delle condizioni di End Phase

| LP prima dell'End | Campo avversario | Avian | Burstinatrix | Clayman | Sparkman | Wildheart |
|---|---|---:|---:|---:|---:|---:|
| 5000 | con mostro | +100 | +200 | 0 | +400 | 0 |
| 3500 | con mostro | +100 | 0 | 0 | +400 | +500 |
| 5000 | vuoto | +100 | +200 | +300 | +400 | 0 |
| 3500 | vuoto | +100 | 0 | +300 | +400 | 0 |

**20 prove di contesto End** (alcune ripetono intenzionalmente la matrice base).

## Matrice delle condizioni di Standby (controllo di regressione)

| LP prima della Standby | Campo avversario | Avian | Burstinatrix | Clayman | Sparkman | Wildheart |
|---|---|---:|---:|---:|---:|---:|
| 5000 | con mostro | +100 | 0 | 0 | +400 | +500 |
| 3500 | con mostro | +100 | +200 | +300 | +400 | +500 |
| 5000 | vuoto | +100 | 0 | 0 | +400 | 0 |
| 3500 | vuoto | +100 | +200 | 0 | +400 | 0 |

**20 prove Standby**, per **65 verifiche** complessive contando 25+20+20. Testa un Eroe alla volta per evitare guadagni che fanno cambiare la soglia LP di un altro effetto. Testa anche l'End Phase dell'avversario e gli End successivi, segnando gli esiti anziché supporre in anticipo se le finestre siano per entrambi i partecipanti.

## Diagnostica

Log PPSSPP: `$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log`.

- `[TF1SUB]` — sottoscrizioni per singolo ID (campo `E` = End)
- `[TF1END] subscribed=...` — numero di iscrizioni End
- `[TF1END] install=... site=3B6DC` — hook End installato; 0 = successo, 1 = saltato perché senza iscritti, negativo = errore
- `[TF1END] seen=... matched=...` — carte passate dal ramo non-match e riconosciute dal broker
- `[TF1END] check5=... resolve5=...` — callbacks G1 End ricevute/eseguite
- `[TF1MULTI] native_hooks_ready=1` — broker operativo

Se `[TF1END] matched` cresce ma `check5` no, indagare il gate native `+0x38` e il filtro 0x65AE0. Se `check5` cresce ma `resolve5` no, studiare condition Lua/chain. Se `resolve5` cresce ma LP non cambia, osservare mailbox ed esito del backend LP.

## Perché battaglia e distruzione non sono ancora attivate

Il PRX originale mostra `0x34868 a0=0x12 → 0x34870 jal 0xA9E94` e `0x348C0 a0=0x13 → 0x348C4 jal 0xA9E94`: sono indizi concreti dei produttori di eventi attacco e Battle Step, **ma non dimostrano ancora un produttore G1 per ogni carta custom**. Analogamente, la distruzione richiede corretta distinzione fra combattimento, effetto, uscita dal terreno e invio al Cimitero. Non aggiungere prematuramente `EVENT.ATTACK_DECLARED` o `EVENT.DESTROYED` alla DSL: il loro percorso di ammissione verrà prima reverse-ingegnerizzato e validato.

## Evidenze e limiti

La verifica host usa il vero Lua 5.4 e il registro G1 del plugin (65 casi) e l'originale PRX UE SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`. Il bridge è stato assemblato con Clang/MIPS32r2. **Non** sono stati eseguiti `make all` con PSPDEV né un nuovo duello PPSSPP su questa build.
