# TF1Effects 5G10.54 — Make all + eventi Lua simbolici

**Data:** 11 novembre 2026  
**Baseline:** 5G10.53 Vanilla Hero Batch (host verified), 5G10.51 Normal+Special (runtime proven in PPSSPP).  
**Stato 5G10.54:** **HOST VERIFIED**, PSPDEV/Docker e PPSSPP non eseguiti in questa sessione.

## Cambiamenti richiesti

1. Il target `make all`, già presente nel progetto, ora usa automaticamente il profilo attualmente desiderato. Non è più necessario passare flag nella CLI. Il Makefile mantiene gli interruttori interni per rollback e test, ma i default sono coerenti con 5G10.53: `VANILLA_HERO_BATCH=1`, `NATIVE_TRIGGER_SUBSCRIPTIONS=1`, `NATIVE_FLIP_TRIGGER_PROBE=1`, `NATIVE_NORMAL_TRIGGER_PROBE=1`, `FUSION_TRIGGER_PROBE=1`, `FUSION_AB_VARIANT=1`. Diagnostici observer/route/trace a zero, broker diagnostico single-card disattivato.
2. In ogni sandbox Lua viene creato `EVENT` con `NORMAL_SUMMON=6`, `FLIP_SUMMON=7`, `SPECIAL_SUMMON=8`. I numeri sono centralizzati nel codice C (`include/tf1_lua_native.h`) e usati anche dal broker per la verifica del codice evento.
3. Modificati gli esempi 5G10.53 e i vecchi script d'esempio che confrontavano valori numerici. Sparkman usa `return true` volutamente perché deve rispondere a tutti e tre gli eventi.
4. **Nessuna modifica alla sintassi `on="monster_summoned"`**, a `card.toml` come unica fonte di `id`, al registry G1 o all'algoritmo di selezione del motore originale oltre alle opzioni già presenti nella 5G10.53.

## Verifica concreta

- PASS `python3 tests/test_5g10_54_default_build.py`: verifica il comando `make -n all`, la configurazione PSP effettiva e le costanti Lua/manifest.
- PASS `python3 tests/test_5g10_53_manifest.py`: parser TOML con controlli negativi (ID duplicati, directory non coerenti, traversal).
- PASS `python3 tests/test_5g10_53_vanilla_heroes.py --original ... --original-archive ...`: interprete Lua 5.4 REALE, codice C, **12** casi (4 carte × 3 eventi), un registro G1 per carta, presenza delle carte vanilla originali in CardInfo, 13+14 firme MIPS e caso negativo SHA.
- PASS regressioni host 5G10.50, 5G10.51 e 5G10.52.
- **NON ESEGUITO** `make all` effettivo: l'ambiente di analisi non dispone di Docker/PSPDEV. Non è stato prodotto un `.prx`, né sono stati eseguiti duelli PPSSPP.

## Matrice di test

| Vanilla Hero | Normal | Flip | Special |
|---|---:|---:|---:|
| Avian (6310) | +100 | 0 | 0 |
| Burstinatrix (6311) | 0 | 0 | +200 |
| Clayman (6312) | 0 | +300 | 0 |
| Sparkman (6313) | +400 | +400 | +400 |

Numeri in LP derivanti dai soli effetti diagnostici. Ogni carta continua a usare il proprio `card.toml`, con `id` dichiarato una sola volta. Nessun GIM richiesto.

## Limiti

Il fatto che `EVENT.SPECIAL_SUMMON` sia disponibile non dimostra una separazione del metodo Fusion/Ritual: indica solamente il codice evento nativo `0x08`. Per Flip Summon servono test veri in PPSSPP, non soltanto host. Non utilizzare il nuovo pacchetto come prova runtime prima di tali test.

**Comando destinato all'utente:**

```bash
make all
```
