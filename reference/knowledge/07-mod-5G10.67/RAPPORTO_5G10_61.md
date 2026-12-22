# TF1Effects — Rapporto di audit 5G10.61

**Data:** 12 novembre 2026  
**Baseline:** 5G10.60  
**Metodo:** reverse engineering statico, controlli host, veri test di staging, verifica di `libduel_eng.prx` originale EU.  
**Nessuna compilazione PSPDEV finale o nuova prova PPSSPP.**

## Problemi riprodotti nella 5G10.60 e corretti

1. **Superamento della capacità di caricamento:** il packaging distribuiva 25 `effect.lua` pur avendo `TF1_LUA_MAX_CARDS=24`. Inoltre poteva distribuire oltre 24 nuovi record custom, limite `TF1_DYNAMIC_MAX_CARDS`. Ora i limiti sono verificati durante il packaging, con contatori separati per script Lua e nuovi record database; le vanilla effect-only non consumano uno slot di nuova carta.
2. **Override vanilla incompleto:** un manifest `mode="vanilla_effect"` in `cards/` poteva essere distribuito senza `effect.lua`. Ora il packaging lo rifiuta anche al di fuori degli esempi, e lo rifiuta se il motore Lua è disattivato.
3. **Disaccordo di parsing TOML:** un campo `description` multilinea con tre apici singoli era accettato dallo stager Fedora, ma respinto dal lettore del manifest C PSP qualora contenesse una riga testuale `id = ...`. Il lettore C gestisce ora anche tale delimitatore, oltre alle triplette di virgolette doppie; il Card ID continua a derivare solo dal campo root reale.
4. **Preflight permissivo:** il packaging accettava `schema_version` mancante, duplicato o diverso da 2 e `mode` sconosciuti, rimandando il fallimento al runtime PSP. Ora li rifiuta prima del confezionamento. Anche i commenti con delimitatori di stringhe multilinea non cambiano il parser Fedora.

La preparazione valida gli input **prima** di rimuovere il contenuto della release esistente. I test di fallimento verificano esplicitamente che il contenuto precedente sia conservato. Non si afferma che la fase finale di sostituzione sia transazionale rispetto a un arresto imprevisto del filesystem.

## Superfici modificate

- `tools/stage_cards.py` — preflight capacità e sintassi manifest.
- `src/tf1_card_manifest.c` — supporto alla descrizione multilinea con apici tripli singoli nel lettore usato dal PSP.
- `tests/test_5g10_61_release_contract.py` — nuovi test host e negativi.

**Non modificati:** i cinque `effect.lua`, il registro G1, il broker, la DSL `on = {EVENT.*}`, gli hook MIPS, il produttore Standby e il suo controllo originale `record+0x38`.

## Esiti verificati

- **15 suite host: PASS**, dalla 5G10.50 alla 5G10.61, eseguite in sequenza. Il batch 5G10.59 è passato su **40 scenari** evento/contesto con Lua 5.4 e registro C reale.
- **Nuovi test 5G10.61: PASS**. Il limite di 24 Lua è accettato e 25 vengono respinti; analogamente 25 carte custom sono respinte. Manifest vanilla senza Lua rifiutato. Schema/mode errati rifiutati. Descrizioni multilinea con entrambe le forme di triple virgolette provate sia nello stager Python che nel lettore C compilato.
- **Originale nativo: PASS**. `libduel_eng.prx` EU SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`, 14 firme MIPS Standby già verificate nella suite 5G10.59. Originali cinque Eroi LV3–4 verificati in tutte e sei le versioni linguistiche EU.
- **Packaging: PASS**. `make stage-cards` crea 7 cartelle: custom 4661 e 4665, vanilla Avian, Burstinatrix, Clayman, Sparkman, Wildheart. `make -n all` mostra il corretto ordine container PSPDEV → staging Fedora. Quest'ultima è una simulazione delle ricette, **non** una compilazione PRX.
- **Lettore manifest C:** test compilato con `-std=c11 -Wall -Wextra -Werror` sul computer host.

## Limiti ancora aperti

La **5G10.56** resta l'ultima baseline confermata in PPSSPP per Normal, Flip e Special. Le sottoscrizioni simboliche esatte e gli effetti Standby delle versioni successive devono ancora essere testati in gioco. In particolare non abbiamo bypassato né reinterpretato arbitrariamente la condizione nativa `record+0x38`.

**Comando di build invariato:** `make all` senza flag aggiuntivi.
