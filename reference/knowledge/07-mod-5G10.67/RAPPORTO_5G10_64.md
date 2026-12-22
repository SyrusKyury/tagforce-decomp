# Rapporto tecnico — 5G10.64

## Modifiche

- Mask sottoscrizioni esatte: da 16 a 32 bit; tre codici nativi aggiuntivi `0x12`, `0x14`, `0x16` e famiglia bitmask `TF1_LUA_ON_BATTLE` senza rompere le stringhe e le maschere precedenti.
- Le `EVENT.*` sono immutabili; 8 eventi esatti in un'unica `on = {...}`; `ctx.event_code` ora disponibile in `resolve`, `event.type` specifico in `condition`.
- Registro G1 mantiene una riga per carta e i filtri native per codice; telemetria `[TF1BATTLE]` registra ingressi, rifiuti, check e resolve. Nessun nuovo hook MIPS sui producer battaglia, né sovrascrittura degli originali.
- `summon_type` riconosce categorie dimostrate `normal`, `flip`, `special`; evita falsi positivi `fusion` e `ritual`. Telemetria code8 `[TF1SUM]` limitata a 31 record pendenti, con contatore perdite.
- Nuovo batch dei cinque Eroi originali LV3–4, con un solo `id` in `card.toml`, 8 eventi (3 nuovi) e cinque script di prova; un solo `make all`, staging su host.

## Convalide

La prova host C + vero Lua5.4 esegue 80 casi: 40 (5 carte x 8 codici) + 20 Standby + 20 End. Il PRX EU originale SHA256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91` contiene le tre famiglie e chiamate a `0x49E40`, verificate da test di firma. Nessun test PPSSPP o build PSPDEV completa è stato eseguito: gli eventi battaglia sono `HOST VERIFIED / RUNTIME UNCONFIRMED`. Standby è stato osservato in PPSSPP sulla 5G10.61; End Phase della 5G10.63 non ancora confermata.

**Non dichiarare che Fusion e Rituale siano rilevati.** Il codice8 indica Evocazione Speciale generica; per la classificazione di origine servono prove indipendenti sul percorso nativo e sulla identità della summon. Lo script di confronto fornisce solo dati grezzi per un medesimo ID iscritto a G1. Non confondere il tipo del mostro con la causa dell'ultima Evocazione.
