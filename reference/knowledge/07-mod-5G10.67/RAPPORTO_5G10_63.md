# TF1Effects — 5G10.63 Native End Phase G1

**Data:** 12 novembre 2026. **Base:** 5G10.61, provata preliminarmente in PPSSPP anche per Standby. **Stato:** End Phase HOST VERIFIED, **non** PPSSPP-confirmed.

## Prova nativa diretta

`libduel_eng.prx` (EU; SHA-256 `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`) ha un produttore di evento `0x05` (codice G1 in `a0` come `0x0A200000`) all'interno della routine iniziata a `0x3B664`:

- `0x3B698 jal 0xDF3F0` risolve il Card ID originale;
- `0x3B6A0..0x3B6D4` confronta cinque ID nativi (whitelist);
- `0x3B6DC b 0x3B790` è il ramo senza corrispondenze, con delay slot NOP a `0x3B6E0`;
- `0x3B6E4` avvia il percorso corrispondente originale;
- `0x3B710 lhu +0x38($a2)`, `0x3B714 beqz` preservano il gate dell'istanza;
- `0x3B728 lui ...,0x0A20` prepara la richiesta del codice evento `0x05` con G1;
- `0x3B76C jal 0x49E40` raggiunge filtro e creazione della richiesta nativa.

**Nuovo adattatore opt-in** `tf1_end_phase_trigger_probe.c` / `_bridge.S`: modifica soltanto `0x3B6DC/0x3B6E0`, con verifica delle due istruzioni originali, pubblicazione IRQ-safe e flush cache, preserva contesto del processore e la delay slot. Le carte originali della whitelist non attraversano il branch modificato. I custom ID che non sottoscrivono End proseguono verso `0x3B790`; quelli iscritti proseguono da `0x3B6E4` attraverso i controlli nativi. Il trampolino non esegue Lua, né inventa la risoluzione.

## DSL e registrazione

- Aggiunta costante di sola lettura `EVENT.END_PHASE = 5`, in `on={EVENT.END_PHASE,...}` con OR di eventi esatti.
- `TF1_LUA_EVENT_MASK_END` separata; `TF1_LUA_EVENT_MASK_ALL` **mantiene** i precedenti quattro codici per la compatibilità; la nuova maschera combinata è `TF1_LUA_EVENT_MASK_ALL_WITH_END`.
- Unica voce G1 per carta, anche con più eventi; callback condivise invarianti. Stato `on_kind` ora accetta il flag End `4` fino al massimo combinato `7`. I vecchi script con `on="monster_summoned"`/`on="standby_phase"` non cambiano semantica.
- `event.type` per codice 5 è `"end_phase"`; `event.native_code` è 5. Nessuna inferenza sul metodo Fusion/Ritual o su altre carte coinvolte.
- Nuovo status `[TF1END]` (iscritti, hook, match, callback/resolve) e disponibilità del broker anche per End.

## Batch Eroi (livelli 3–4)

Avian 6310 (Normal+Standby+End), Burstinatrix 6311 (Special+Standby+End), Clayman 6312 (Flip+Standby+End), Sparkman 6313 (tutti e cinque gli eventi), Wildheart 6478 (Special+Standby+End), con condizioni End non ridondanti sui LP e sul terreno avversario. `card.toml` unica fonte dell'ID, directory semantiche, nessun GIM, `make all` senza flag. Test G1+Lua: 65 scenari, inclusi 20 End condizionati.

## Risultati

- Nuovo test C + Lua 5.4 `tests/test_5g10_63_end_phase.py`: PASS 65 casi, un G1 per carta, 5 End subscribers, fallback match conservato.
- Verifica statica su PRX originale: 11 opcode esatti, branch/target/callsite, tamper hash: PASS.
- Isolamento `on={EVENT.END_PHASE}` senza sottoscrivere summon o Standby: PASS (test C standalone).
- Assemblaggio bridge con Clang `-target mipsel-unknown-linux-gnu -march=mips32r2`: PASS (warning PIC `.cprestore` già noto dai bridge precedenti).
- Regressioni host 5G10.50–61: PASS dopo aver preservato la vecchia macro MASK_ALL e aggiornato la fixture di packaging 5G10.56 per disabilitare il nuovo batch in quel suo progetto minimale. I test si eseguono in sequenza: la suite Standby ha superato il test ma l'esecuzione cumulativa è scaduta prima di terminare l'intera serie; le restanti sono state rilanciate individualmente e sono passate.
- `make stage-cards`: PASS 5 directory HERO + 2 custom storiche; `make -n all`: PASS; **non equivalgono** a build PRX PSPDEV.

## Prossima famiglia: battle/destroy

Un altro percorso nativo espone a `0x34868..0x34874` `a0=0x12` e `jal 0xA9E94`; e a `0x348C0..0x348C8`, `a0=0x13` e stesso produttore di eventi. Questo prova emissione in un buffer generale, non il routing alle callback G1 di qualsiasi carta. `0x49ECC` ha soltanto tre `jal` diretti (`0x2FB60`, `0x2FC5C`, `0x2FDB8`); quindi non usare la presenza del buffer come prova sufficiente per generare direttamente un trigger battle/destroy custom. Serve individuare l'ammissione nativa appropriata e la corretta semantica self/other.

## Limiti

La End Phase non è stata testata nel duello PSP/PPSSPP. La selezione native comprende il gate `record+0x38` che deve essere rispettato, non bypassato arbitrariamente. Le chiamate event0x12/event0x13 non sono ancora supportate come subscription Lua.
