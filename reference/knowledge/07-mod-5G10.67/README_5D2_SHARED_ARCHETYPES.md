# TF1Effects 5D.2 — Shared Native Archetype Bridge

**Base:** 5D.1, confermata in PPSSPP dall'utente per E - Emergency Call (ID 6672) con custom HERO ID 6831; eredita 5C.0 Rental Persistence, 5B.2 Rituali e 5B.1 Fusioni. **5D.2 è sperimentale finché non verrà provata in PPSSPP.** Tutte le modifiche sono additive al sorgente; non modificare gli archivi di gioco originali.

## Cambiamento architetturale

**Non esiste più la patch puntuale `0xB70CC` di E - Emergency Call.** Invece `src/tf1_archetypes.c` implementa un *unico installer e dispatcher generico*, con 25 piccoli entrypoint C tipizzati `int fn(uint32_t card_id)`, uno per ciascun classificatore. L'installer intercetta **lo stub importato nel modulo `libduel_eng`** corrispondente a ciascun archetipo dichiarato in una carta custom. Tutti gli effetti e gli enumeratori che passano da **quello stesso stub** beneficiano dell'estensione, non solo E - Emergency Call. Altri PRX e chiamate dirette all'EBOOT restano fuori dallo scope; l'installazione di 25 stub non è equivalente a patchare l'intero EBOOT.

1. Scansiona i `cards/*/card.toml` già supportati; chiave `archetypes` **facoltativa** (`assente` oppure `[]` => nessuna appartenenza aggiuntiva); massimo 8 interi distinti per carta.
2. Interi `1..25` = manifest dei classificatori nativi; `26..999` riservati (errore); `1000..65535` = archetipi creati automaticamente nel registro TF1Effects, **senza hook vanilla**.
3. Nel momento dell'installazione, verifica per tutti i 25 stub la corrispondenza `NID → import stub` sulla build EU esatta. Per ogni archetipo effettivamente richiesto verifica anche che lo stub sia già risolto in un `J` MIPS diretto con delay `NOP`, e conserva il target nativo **prima** di scrivere.
4. Verifica **tutti** gli hook richiesti prima di patchare il primo: se uno è mancante, irrisolto, di versione diversa o non raggiungibile come `J`, nessuno viene installato e il comportamento Konami resta invariato. La scrittura dei soli stub coinvolti avviene con interruzioni sospese e invalidazione della D/I cache, con rollback in caso di incoerenza.
5. Ogni entrypoint chiama direttamente il predicato nativo salvato, senza passare attraverso lo stub appena patchato (niente ricorsione). Se il risultato originale è diverso da zero, lo conserva **senza normalizzarlo a 1**. Se il risultato è zero, aggiunge `true` **soltanto se la carta custom valida** dichiara esplicitamente quel preciso archetipo.
6. All'unload del modulo abbandona gli indirizzi del modulo precedente; non scrive in memoria scaricata. Gli archetipi nativi non dichiarati da nessuna carta custom non vengono patchati.

### API

- `tf1_archetypes_has(card_id, archetype_id)`: **solo** appartenenze delle carte custom, sicura prima del caricamento del motore.
- `tf1_archetypes_matches(card_id, archetype_id)`: query unificata, **predicato Konami originale quando collegato** oppure appartenenza custom. Se il modulo non è collegato, non può determinare la membership delle carte vanilla e restituisce soltanto i dati custom. Gli effetti futuri dovranno gestire questa condizione, non interpretarla come un risultato vanilla completo.
- `tf1_archetypes_custom_candidates(archetype_id, out, capacity)`: elenca **solo carte custom registrate**, non attraversa zone del duello.
- `tf1_archetypes_bridge_installed()`: quanti hook import sono stati installati nella sessione.

Nessun ponte a `0x48FAC`: le relazioni LV/Chrysalis sono una meccanica separata, come indicato nell'handoff. Le 19 altre funzioni id-based non sono archetipi e restano intatte.

## Manifest completo degli archetipi

| ID | Nome | EBOOT entry | NID | PRX stub |
|---:|---|---|---|---|
| 1 | Toon | `0x4824C` | `0x84F43A88` | `0xFC180` |
| 2 | Archfiend | `0x482FC` | `0x58223517` | `0xFC188` |
| 3 | Gravekeeper | `0x48430` | `0xAB8CF7CC` | `0xFC190` |
| 4 | Guardian | `0x484BC` | `0xB86A0894` | `0xFC2D8` |
| 5 | Dark Scorpion | `0x48584` | `0xE65115B6` | `0xFC198` |
| 6 | Amazoness | `0x48604` | `0x4DB996F6` | `0xFC1A0` |
| 7 | Ninja | `0x48690` | `0x6EAF1121` | `0xFC1A8` |
| 8 | LV monsters | `0x486EC` | `0x46F3C6A2` | `0xFC1B0` |
| 9 | Elemental HERO | `0x48808` | `0x93517477` | `0xFC2D0` |
| 10 | Elemental HERO subset | `0x48960` | `0xDCCE7AAA` | `0xFC340` |
| 11 | Destiny HERO | `0x489A4` | `0x914562B0` | `0xFC320` |
| 12 | Ojama | `0x48A30` | `0xC2235BFA` | `0xFC2E0` |
| 13 | Batteryman | `0x48AC8` | `0xA8CD2FB9` | `0xFC2C0` |
| 14 | Dark World | `0x48B00` | `0xE1A3F0EA` | `0xFC2C8` |
| 15 | B.E.S. | `0x48B80` | `0x86A6704D` | `0xFC2B8` |
| 16 | Ancient Gear | `0x48BC4` | `0xFE08B1FC` | `0xFC310` |
| 17 | Sphinx | `0x48C38` | `0xFA8128D9` | `0xFC318` |
| 18 | Machina | `0x48C94` | `0x57E56FD3` | `0xFC330` |
| 19 | Harpie | `0x48CD8` | `0xB1BA3637` | `0xFC328` |
| 20 | Roid | `0x48D64` | `0xE7BEDD6E` | `0xFC348` |
| 21 | Vehicroid | `0x48E50` | `0xCDC79758` | `0xFC350` |
| 22 | Chrysalis | `0x48E7C` | `0x556194E7` | `0xFC360` |
| 23 | Neo-Spacian | `0x48E94` | `0xBB4F3954` | `0xFC368` |
| 24 | White Knight | `0x48F0C` | `0xB06082BC` | `0xFC358` |
| 25 | Phantom Beast | `0x48F50` | `0x51B8DDE5` | `0xFC370` |

Fonte degli indirizzi: `TF1_Archetypes_Handoff_MASTER_2026-10-30.md`. I 25 NID e la posizione degli import stub sono stati ricontrollati sul `libduel_eng.prx` EU originale. Gli offset sono relativi all'immagine caricata, **non indirizzi PSP assoluti**. La numerazione resta stabile come nei README 5D.0/5D.1.

## Build Fedora / Docker PSPDEV

Conserva i flag della 5C.0/5D.1; `NATIVE_ARCHETYPES=1` **è obbligatorio** per installare i bridge:

```sh
make clean && make ACTIVE_NEW_CARD_IDS= CARD_DB_ENABLE=1 DYNAMIC_CARDS=1 NATIVE_RECIPES=1 RENTAL_PERSIST=1 NATIVE_ARCHETYPES=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 THUMB_DIRECT_GIM=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DIRECT_GIM=1 PADDING_SIZE=0x400000 package
```

La patch modifica **la PRX generata**. Non sostituire i TOML, le GIM delle carte custom (`6830`, `6831`, `6832`) né `custom_unlocks.dat`; esegui il backup della PRX 5D.1 confermata.

## Test iniziale PPSSPP

A) Con `cards/6831/card.toml` che contiene `archetypes = [9]`, avvia PPSSPP **da zero**, non da save state, e usa **E - Emergency Call 6672**. La 6831 dovrebbe comparire nell'elenco e andare in mano come nella 5D.1.

B) Prova altri effetti originali che consultano il medesimo classificatore HERO e che hanno le stesse condizioni di gioco. Non ogni effetto HERO garantisce ricerca nel Deck: i chiamanti hanno semantiche diverse.

C) Per la doppia appartenenza puoi usare su una carta custom `archetypes = [9, 11, 1001]`: deve essere riconosciuta dai due classificatori nativi e dal registry custom, senza inclusioni implicite. Verifica prima che le carte effettivamente caricate contengano queste dichiarazioni.

D) Ripeti con chiave assente e con `archetypes = []`: **nessun hook per quell'archetipo** se nessun'altra carta lo dichiara. Controlla che le carte vanilla restino eleggibili, che Fusioni/Rituali funzionino e che Affitto persista dopo riavvio.

Log:

```sh
grep -inE '5D2 native|5D2 NID|5D2 unresolved|native Fusion/Ritual|custom rental unlocks' "$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log" | tail -100
```

Atteso con una sola famiglia HERO custom: `5D2 native archetype bridge installed=1`, `5D2 native id=9 ...`, `5D2 native archetype status=0 hooks=1`. Se status negativo (`-3` NID, `-4` opcode/delay non sicuri, `-5` target non valido, `-6` segmento/indirizzo hook, `-7/-8` modifica o validazione fallita), **il codice lascia i classificatori originali inalterati**. L'installer non considera un codice di successo prova di evocazione/ricerca: serve il test vero nel gioco.

## Test eseguiti

- `tests/run_archetypes_5d2.sh /path/to/original/libduel_eng.prx`: parser facoltativo, classi native+custom, NID 25/25 nel PRX, preflight negativa atomica, due hook attivi, fallback vanilla e prova di matching custom: PASS su Linux.
- `bash tests/run_host_tests.sh`: PASS.
- `tests/run_native_recipes.sh original/libduel_eng.prx`, `tests/run_rental_persist.sh`, `tests/run_dynamic_5a1.sh`, `tests/run_dynamic_5a2.sh`: PASS.
- Compilazione dell'unità `src/tf1_archetypes.c` per MIPS32/ELF con Clang e intestazioni SDK simulate: PASS. **Non equivale al link della PRX PSP.**
- **PSPDEV/PPSSPP non disponibili in questo ambiente**: la PRX completa e il comportamento in gioco **non** sono verificati; utilizzare prima come release sperimentale e conservare la 5D.1.
