# TF1Effects — Censimento registri nativi, verifica supplementare

**Data:** 8 novembre 2026  
**Versione sorgente:** TF1Effects 5G10.10 SummonRouteProbe  
**Obiettivo:** individuare e distinguere tutti i registri conosciuti che possono partecipare a lookup di effetti, selezione di candidate e politiche autonome; definire cosa manca per certificarne l'esaustività.

## Esito verificato adesso

L'audit di sola lettura del sorgente e del file `research/registration_records_tf1_eu.csv` dà **2.551 registrazioni in 12 tabelle**: 1.610 principali (quattro) e 941 secondarie (otto). I gruppi principali sono ordinati per Card ID e privi di ID duplicati all'interno dello stesso gruppo. Nei gruppi secondari l'ordine è nativo e alcuni Card ID sono ripetuti. I 12 intervalli indirizzo sono privi di sovrapposizioni e l'ordine degli indici e degli offset nel CSV è continuo. I 12 gruppi sono catalogati, ma i gruppi **non sono sinonimi di 12 eventi**.

**Tredicesimo registro distinto:** `CandidateEnumeratorRegistry` a `libduel_eng+0x10B018`, **364 righe × 8 byte** (`u32 card_id, u32 callback`). È documentato in `docs/TF1_EFFECT_ABI.md` e verificabile con `tools/audit_offfield_probe.py`. Non appartiene ai 2.551 record, né è automaticamente un registro di trigger; serve a costruire elenchi di candidati, con lookup `0xB8C28` e tabella ordinata.

### Registri effetti principali: record `(u32 card_id, 5 × u32 callback)`

| Gruppo | VA iniziale | VA finale esclusivo | Righe | Callback non nulle |
|---:|---:|---:|---:|---:|
| 0 | `0x100644` | `0x104DFC` | 765 | 2050 |
| 1 | `0x104DFC` | `0x1078A4` | 455 | 1024 |
| 2 | `0x1078A4` | `0x108924` | 176 | 361 |
| 3 | `0x108924` | `0x109D34` | 214 | 796 |
| **Totale** | | | **1610** | **4231** |

Lookup: `0x48D74`. La chiave normale è `(card_id, gruppo effettivo)`; il gruppo deriva dai bit 4–5 di `context[3]`. In alcune condizioni del gruppo 2, il codice evento `0x23` reindirizza al gruppo 0 (`docs/TF1_EFFECT_ABI.md`). Una singola riga contiene cinque possibili slot; più effetti nello stesso gruppo possono essere implementati tramite branch *dentro* la callback, non come più righe dello stesso ID/gruppo. Non è stato dimostrato un mapping 1:1 `gruppo ↔ evento`.

### Registri secondari: record `(u32 card_id, u32 policy_handler)`

| Gruppo | VA iniziale | VA finale esclusivo | Righe | ID distinti |
|---:|---:|---:|---:|---:|
| 0 | `0xFE1C0` | `0xFE9C8` | 257 | 255 |
| 1 | `0xFE9C8` | `0xFEC78` | 86 | 86 |
| 2 | `0xFEC78` | `0xFEE60` | 61 | 60 |
| 3 | `0xFEE60` | `0xFF410` | 182 | 181 |
| 4 | `0xFF410` | `0xFF430` | 4 | 4 |
| 5 | `0xFF430` | `0xFF458` | 5 | 5 |
| 6 | `0xFF458` | `0xFFC70` | 259 | 258 |
| 7 | `0xFFC70` | `0xFFF28` | 87 | 86 |
| **Totale** | | | **941** | |

Sono registri ordinati di policy native; l'ordine delle alternative ripetute conta. `0x10C20` e `0x1BF60` sono helper di consultazione già disassemblati, ma ciò non dimostra né timing di trigger né la semantica completa dei gruppi. Il contesto secondario è distinto dal contesto degli effetti principali (vedi `docs/TF1_SECONDARY_REGISTRY.md`, `research/secondary_context_abi.json`).

## Altre tabelle o famiglie da NON confondere con i trigger

| Struttura | Indirizzo | Dimensione documentata | Significato |
|---|---:|---:|---|
| Candidate enumerator | `0x10B018` | 364 × 8 B | Card ID → callback per generare candidati; **13° registro di callback distinto** |
| Ricette di Fusione | `0x10ACB4` | 94 × 8 B | ID e materiali di Fusione, nessun callback effetto |
| Ricette Rituale | `0x10AFAC` | 26 × 4 B + terminatore | Mostro, Magia Rituale, livello; non trigger |
| Dispatch classi di record | `0x10A578` | 14 voci riportate nella ricerca | Indice per classe di record; da distinguere da lookup di carte |
| Classificatori di archetipi | collegati a stub di import del gioco | 25 predicati catalogati | Membership su Card ID; non sono necessariamente 25 tabelle di callback e non identificano eventi |

`src/tf1_archetypes.c` conserva i 25 classificatori originali e i relativi import stub. Le ricette sono descritte in `README_5B0_NATIVE_RECIPES.md`. Il dispatch delle classi è descritto in `research/source_bound_record_abi.json`. Le loro semantiche non dimostrano l'esistenza di ulteriori registri di trigger.

## Controlli indipendenti aggiuntivi effettuati

1. Il SHA-256 del CSV è `c64223a51ccc4b9cd5f41be2af1381ae2a8fa7dad3abc97121d2dced2e49eddc`, identico alla digest documentata in `docs/TF1_SECONDARY_REGISTRY.md`.
2. Verificati 2.551 indici consecutivi, gruppi attesi, stride di 24 B (principali) e 8 B (secondari), assenza di overlap fra i 12 gruppi e le quattro strutture ausiliarie esplicitate.
3. Ricontate le callback non nulle dei gruppi principali: 4.231, pari al totale delle rilocazioni di callback principali riportate dall'audit binario storico (`research/primary_binary_audit.json`). Le 941 callback secondarie corrispondono alle 941 rilocazioni documentate nel suo audit storico (`research/secondary_binary_audit.json`). **Il riscontro sul CSV non ripete da solo la verifica delle rilocazioni nel binario.**
4. Confrontati gli inventari `coverage/native_registration_review.csv` (2.551 righe) e `research/effect_map_tf1_eu.csv` (1.660 righe, di cui 1.610 principali e 50 carte senza gruppo principale). La proiezione in una riga per carta/gruppo può perdere le alternative secondarie: per il reverse usare il CSV lossless da 2.551 record.
5. Creato `TF1_Registry_Census_Audit.py`, scanner read-only. In presenza del modulo EU originale verifica *nuovamente* byte e rilocazioni dei 2.551 record, legge il registro candidati e cerca possibili nuove sequenze `u32 Card ID → callback`, `u16 Card ID + flags → callback` e vettori di puntatori. Test sintetico dello scanner: PASS, riconosce una lista aggiuntiva di sei righe.

## Limite di certezza: l'esaustività NON è ancora provata

**Il progetto ZIP non contiene l'originale `libduel_eng.prx`**. Le prove binarie archiviate documentano uno SHA-256 originale EU pari a `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`, ma questa sessione non ha riletto il binario originale. Il nuovo scanner non è stato eseguito su di esso.

Anche con una scansione completa delle rilocazioni, resterebbero da esaminare i dispatch che usano jump table, intervalli di ID, callback immediati o strutture non rilocate, e tabelle in moduli diversi (`EBOOT` e altri PRX). Per certificare che siano **tutte le tabelle che il gioco può usare come trigger** è indispensabile disassemblare i chiamanti, identificare produttori di eventi e scansioni e risolvere le tabelle non indicizzate per Card ID.

## Prossimo passaggio consigliato

1. Procurare una copia *della propria versione originale EU* di `gmodule/libduel_eng.prx` in formato ELF32, eventualmente anche il proprio EBOOT. Non servono ISO complete, salvataggi o file delle carte personali.
2. Eseguire lo scanner con la SHA-256 stretta: `python3 TF1_Registry_Census_Audit.py --csv research/registration_records_tf1_eu.csv --module /percorso/libduel_eng.prx --json-out registry_deep_scan.json`.
3. Ispezionare tutti i candidati nuovi, le sezioni e gli intervalli non coperti da gruppi noti. Non considerare un candidato euristico una tabella di trigger senza trovare chi la consulta.
4. Per ogni registro nuovo (o noto ma non mappato), documentare `(base, stride, conteggio/terminatore, chiavi, callbacks, scansioni e callsite, periodo di vita, duplicati, condizione/evento nativo, prova statica, prova PPSSPP)`.
5. Solo dopo costruire la matrice `evento → chiamante nativo → registro → card ID candidato → callback → ctx/event`, applicando il meccanismo di estensione già provato per le tabelle di Fusione quando appropriato.

**Stato conclusivo:** 12 registri di effetti/policy storici **censiti e verificati sui dati**, un 13° registro di callback per le liste candidate **identificato e distinto**, strutture ausiliarie classificate; **nessuna certificazione di completezza binaria** finché non viene analizzato l'originale con scansione di tutti i riferimenti e chiamanti.
