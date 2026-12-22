# Censimento degli eventi nativi

## Stato 5G10.813

La [matrice dei produttori](NATIVE_EVENT_COVERAGE.csv)
conta **622 siti** nel PRX EU verificato. Include 457
istruzioni J/JAL dirette su 69 ingressi, sessantasette
istruzioni J/JAL selezionate nei percorsi di pescata, posa Token, Tributo, punti vita e riordini di zona,
78 ulteriori JAL del dispatcher comandi locale e 20 voci
di due tabelle di callback via JALR.

| Ingresso | Siti |
| --- | ---: |
| Publisher `0xA9E94` | 43 |
| Richiesta G1 `0x49E40` | 148 |
| Inserimento G1 `0x49BB0` | 10 |
| Helper G1 con evento `0x49ECC` | 3 |
| Helper G1 con evento e seconda sorgente `0x4A16C` | 3 |
| Piazzamento Magia/Trappola `0xDE84C` | 3 |
| Dispatcher attivazione fuori campo `0x31D18` | 4 |
| Rimozione da zona `0xE0650` | 12 |
| Inserimento in zona `0xE07F8` | 10 |
| Trasferimento pescata `0xDFAD0` | 1 |
| Append Cimitero, bando e Mano `0xE8EFC / 0xE8FA0 / 0xE9E0C` | 6 |
| Remover Mano, Deck, Cimitero, Deck Fusione e bando `0xE9ED8 / 0xDF9F4 / 0xE9118 / 0xDFB10 / 0xE96C0` | 6 |
| Inserimenti Deck Fusione e Deck `0xDF730 / 0xDF624 / 0xDF6CC` | 8 |
| Dispatch e commit LP `0xCD500 / 0xCD508 / 0xCCEF4` | 4 |
| Richieste pagamento LP `0xBD2E8` | 18 |
| Richieste sottrazione LP `0xBD338` | 2 |
| Richieste danno da effetto `0xBD4B4` | 24 |
| Richieste recupero LP `0xBE1CC` | 21 |
| Scheduler di fase `0x10AC80` | 6 |
| Scheduler di battaglia `0x10AB3C` | 14 |
| Richiesta rimozione relazioni `0xC15C4` | 7 |
| Scansione relazioni di battaglia `0xC1B94` | 1 |
| Consumer CMD 0x37 `0xD1660` | 1 |
| Walker rimozione `0xD8ED4` | 3 |
| Richieste segnalini `0xC4F70 / 0xC51A0 / 0xC5280` | 32 |
| Consumer segnalini e faccia `0xD1914 / 0xD9730 / 0xD11FC` | 4 |
| Richieste pescata `0xBE2B8 / 0xBEBFC` | 37 |
| Consumer pescata ed estrazione `0xD4CBC / 0xDF934` | 2 |
| JAL CMD 0x55 selezionate verso `0xCD700` | 5 |
| Selezione e risoluzione di catena `0x4AC60 / 0x49744` | 5 |
| Ricezione e lettura frame `0xEFB1C / 0xF69F8` | 2 |
| Resolver di negazione `0x79DC8` | 4 |
| Rimozione dal terreno e materiali Fusione `0xD203C / 0xCBCB4` | 2 |
| JAL di posa Token selezionata verso `0xF7588` | 1 |
| Conferma Magia/Trappola `0x2FA20` | 3 |
| Commit di scambio, visibilità, reveal e mescolamento Mano | 5 |
| Cambio turno, azzeramento del salto e avvio fase | 8 |
| JAL selezionate di origine, ammissione e promozione Tributo | 8 |
| Consumer negazione, record di battaglia, flag e penalità ATK | 5 |
| Consumer aggiuntivi della tabella comandi locale | 78 |
| Richieste LP assoluti e enqueue selezionati dei CMD 26/27 | 12 |
| Richiesta, copia e notifica selezionate del CMD 49 | 3 |
| Richieste e chiamate di riordino selezionate dei CMD 28/29 | 6 |
| Richiesta e due commit di inversione Deck del CMD 59 | 3 |
| Accesso al descrittore per sostituzione ID del CMD 44 | 1 |
| Producer di ricostruzione dello scenario CMD 44 | 1 |
| Frame e richieste selezionate dei risultati moneta e dado | 4 |
| Richiesta e pubblicazione selezionate di reveal in Mano | 2 |
| Caller, accodamento e setter diretti selezionati dei flag di battaglia | 7 |
| Richieste del ciclo UI Mano CMD 53 | 4 |
| Richiesta del messaggio di apertura CMD 66 | 1 |
| Richieste UI con flag 64 del CMD 5E | 2 |
| Richieste di riscrittura record relazione CMD 38 | 2 |
| Pubblicazione UI del descrittore CMD 43 | 1 |
| Richiesta post-posa CMD 45 | 1 |
| Richieste del record tipo 3 con chiave 4400 CMD 47 | 3 |
| Richiesta a scadenza del record 4400 | 1 |
| Richieste di presentazione carta CMD 30 | 2 |
| Richiesta di preparazione della Battle Phase CMD 18 | 1 |
| Richiesta di presentazione della catena CMD 12 | 1 |
| Richiesta di cambio ambiente di terreno CMD 14 | 1 |
| Richieste del contatore locale CMD 3B | 2 |
| Richieste a soglia del contatore locale CMD 3B | 2 |

| Unità | Completi | Parziali | Mancanti accertati | Sconosciuti | Esclusi |
| --- | ---: | ---: | ---: | ---: | ---: |
| Totale matrice | 99 | 462 | 0 | 19 | 42 |
| Siti diretti, inclusi i siti selezionati | 97 | 444 | 0 | 19 | 42 |
| Tutti i consumer della tabella comandi locale, anche già censiti | 24 | 41 | 0 | 10 | 28 |
| Callback dalle due tabelle | 2 | 18 | 0 | 0 | 0 |
| Solo publisher | 24 | 18 | 0 | 0 | 1 |
| Solo richieste a `0x49E40` | 6 | 142 | 0 | 0 | 0 |
| Solo inserimenti a `0x49BB0` | 0 | 8 | 0 | 0 | 2 |
| Catalogo Lua | 0 | 123 | 0 | 0 | 0 |

Il totale di 123 simboli deriva dal [catalogo Lua](EFFECT_SYSTEM_COVERAGE.md#events-exposed-to-lua).
La riga del catalogo misura l'avanzamento della riconciliazione
con i produttori. Un collegamento accertato resta parziale finché il censimento è aperto. I test
host del catalogo verificano l'iscrizione di tutti i
simboli. Il denominatore degli eventi effettivi del
gioco resta da stabilire: uno stesso codice può avere
più semantiche e lo stesso evento può traversare diversi ingressi.

- **Completo** per un sito significa percorso e payload
  verificati nel perimetro statico e host documentato.
- **Parziale** significa percorso o payload supportato
  con rami ancora da classificare.
- **Mancante** richiede semantica nativa provata e assenza
  di supporto Lua equivalente.
- **Sconosciuto** significa riconciliazione ancora aperta.
- **Escluso** richiede evidenza che il sito non realizza
  il comportamento attribuito a quell'evento.

Tutti i siti diretti agli ingressi censiti hanno evidenza iniziale.
Per 10 consumer locali resta da accertare la semantica.
La scansione seguente dovrà includere scritture dirette
al buffer, ingressi indiretti, transizioni di stato e
confini di commit esterni a questi ingressi.
La matrice conserva le istruzioni J separate dalle JAL
e lascia vuoti i valori numerici che l'analisi di blocco
non riesce a provare. PPSSPP escluso.

Generazione e verifica locale

```sh
python3 scripts/codex/inventory_event_coverage.py --original originals/gmodule/libduel_eng.prx > /tmp/tf1-native-event-coverage.csv
diff -u docs/CODEX_HANDOFF/NATIVE_EVENT_COVERAGE.csv /tmp/tf1-native-event-coverage.csv
python3 tests/test_native_event_inventory.py
python3 tests/test_native_notification_inventory.py
python3 tests/test_multi_effect_runtime.py
```

## Risultato della passata sul publisher

Quattro siti di trasferimento emettono
raw 0x24 con payload zero: 0xBF520 dopo CMD 0x33,
0xBF6F8 dopo un loop di CMD 0x33 e 0xC30F0/0xC31A8
dopo CMD 0x3F. Il sito 0x8392C, ora parzialmente riconciliato, emette raw 0x08
quando il confronto della chiave a 0x838B8 fallisce.
La baseline 5G10.723 indicava erroneamente raw 0x09
per questo sito nel testo del rapporto. Il CSV aveva già
registrato 0x08. I valori risolti oltre il blocco locale
sono nella colonna traced_codes (in decimale).

Il replay di tutti e cinque i raw 0x24 verifica payload
zero e salto della tabella di eleggibilità a 0xAA0F4/F8.
Solo 0x8AAB8 segue il costruttore di shuffle 0xC05F8
ed è ricondotto al commit Lua di CMD 0x54. Gli altri quattro sono collegati ai commit di trasferimento
come descritto sotto. REA publisher e filtro:
ev_4626c798b7bde8c12284bc13cfac147e6057273b1cd6c840a368d47af8322546,
ev_abb9ed5938d485fe9303355fedb4e8477a3dcfa8c90f2b1bd6616932e0ffe64b.

Anche 0xBEF9C è ora legato al CMD 0x56 di mill
(0xBEC84/0xBEC90). 0xC23A8 segue il cambio a faccia coperta
di un mostro tramite CMD 0x35; 0xC3AF4 segue CMD
0x33 da Mano alla zona bandita. I rispettivi commit
hanno già supporto Lua.

REA verifica che 0xCAED4 accoda CMD 0x31 prima di
pubblicare a 0xCAF04 e che 0xCB3A8 accoda CMD 0x46
prima di pubblicare a 0xCB3D8. Entrambi possono saltare
la notifica secondo il ritorno di 0xFC160. I consumer
hanno copertura sul commit condiviso, mentre il wrapper
Lua della richiesta raw 0x1B intercetta 0xC9D1C.
Evidenza REA
ev_be9eff8cb3aa0fa6f6370dc111c5b4031df36ace083c8d978432b42daea913aa.

## Il publisher 0x8392C nel resolver 4962

La coppia ID 4962 / puntatore 0x83430 è nel record PRX
a 0x101934/0x101938. Nel resolver, lo stadio 123
passa a 0x219D8 per le richieste di evocazione.
Lo stadio 120 attraversa 0x83788 e visita in ordine
i tre slot indicati dal contesto. A 0x838B8 compara
la chiave fisica letta dallo slot con quella salvata
a contesto +16; in caso di differenza 0x8392C
pubblica raw 0x08 con la chiave e il lato correnti.

Otto replay del resolver verificano il payload e
l'ordine su entrambi i lati, invertendo gli slot
e variando la corrispondenza della prima chiave.
Il ramo pubblica leggendo il terreno già popolato.
La fixture controlla apertura/chiusura del batch
e shuffle finale. La correlazione con le richieste
a monte e l'eventuale duplicato rispetto al broker
rimangono da verificare prima di agganciare il sito.

REA: prologo
ev_c964c6133ec2bdb40791a432763410e0a6230c01960acc4792cdc239bf833dd9,
dispatcher
ev_6d0334bba3d0e81633862969fc1c52138ef861b0c43cd201e6d01770ea6456fd,
resolver
ev_ece9649ddb7ec191fa8e38c850df004cc9d1737c0c5a1891ebe7a7a9ae77a154.

Riproduzione: python3 tests/test_native_special_result_resolver_mips.py.

## Consumo di raw 0x24 e matcher con seconda sorgente

REA mostra che i matcher 0x49ECC e 0x4A16C leggono
la notifica a 0x49FCC e 0x4A274. La fattibilità a
0x4A004/0x4A2AC precede l'inserimento, che conserva
il payload della prima notifica ammessa. Il filtro
di menu 0xAA0C0 esclude raw 0x24 dal proprio switch,
mentre i matcher possono comunque usarlo.

Nel confronto con 5799, gruppo 0, raw 0x24 viene
respinto e lascia passare la successiva dichiarazione
d'attacco valida. Con 6206, gruppo 2, raw 0x24
non trova la riga di registro. La fattibilità
originale ammette questa via generica. Il replay
osserva la richiesta raw 0x24 e payload zero al
confine di inserimento 0x49BB0, controllato dalla
fixture. Se precede raw 0x23, può impedirgli di
raggiungere il callback specifico 0x73240. Se
raw 0x23 precede ed è respinto, raw 0x24 resta
utilizzabile. La via generica del matcher rimane da seguire oltre
il confine 0x49BB0.

Il censimento include tutte e tre le JAL a 0x4A16C
(0x2FAF8, 0x2FC24, 0x2FD70) e riconcilia quelle
già censite a 0x49ECC. I sei siti hanno supporto
Lua per gli eventi di richiesta ammessa. Le singole
notifiche native instradate da quei matcher restano
da riconciliare. Evidenza REA
ev_861668f3d0c2a737fd26db0469b4d3b09236b3a65f58867590a4ba12ea60750f.

## Richieste dirette a 0x49E40

La prima passata collega 17 dei 148 siti a percorsi
documentati. Fra i siti Flip, 0x1F20C è il producer
self e 0x1EE20 è un ramo che scandisce una carta
specifica. A 0x1ED90, la query 0xE0A38 riceve
l'ID 6326. Solo con esito positivo viene accodata
la richiesta raw 7. L'intestazione e la chiave
riguardano la carta scandita e il payload vale zero.

Nel ramo Standby a 0x3F0A0, a0 porta ID 6782
e codice 2. Il ramo prepara il seriale dal record
dello slot e azzera il payload. Il frammento a
0x3F030–0x3F048 rifiuta il bit 5 o il bit 1 quando
il valore iniziale in v1 è 1. Sedici replay coprono
entrambi i lati, due slot, esito positivo e negativo.
La query e l'inserimento sono controllati.

I due siti conservano i loro percorsi originali.
La matrice li riconcilia con FLIP_SUMMON e
STANDBY_PHASE come parziali. La prova non estende
i gate specifici del motore alle carte custom.

Evidenze REA

- Flip ev_9d63e039bd51b3aa44fd5d9bb5a1178903a1665f8455c68fcd01c2138883578e.
- Standby ev_bdd68db553fa9211dd150e69479d4282a42db0b0411b28f7164899b32fd38fb7.

Riproduzione con python3 tests/test_native_g1_card_specific_sites_mips.py.

## Salti diretti e confine di inserimento

REA verifica che 0x317E0 e 0x31808 costruiscono
intestazioni raw 0, gruppo 2, rispettivamente per
le posizioni native 16 e 14. Entrambi azzerano il
payload. Il secondo inoltra il seriale a 16 bit,
il primo passa zero. Le otto righe di registro
con puntatori 0x317C0 e 0x317E8 si trovano fra
0x10014C e 0x100208. Questi percorsi restano
parziali finché non è provata la semantica dei
chiamanti indiretti e dei rispettivi ingressi.
REA ev_e0ac9ae5e89f49e736efeb694d0a56504c8e18c6de0292b02e313a8428977466.

La passata a 0x49BB0 riconcilia tutti i dieci siti
del perimetro diretto. Quattro appartengono ai
matcher con o senza record pendente. Il salto
0x4A424 serve tre chiamanti, incluso 0x8BB20
coperto da FORCED_ACTIVATION_REQUESTED. Tre
append dello stadio 11 producono le risposte
native dell'ID 6001. I commit delle negazioni
sono coperti da CHAIN_LINK_NEGATED. Due siti
sono relay di un record già costruito.

Il decoder legge ora l'header di 0x49BB0 da a1,
il seriale da a2 e il payload da a3. La matrice
precedente interpretava il modo d'inserimento
in a0 come intestazione e indicava erroneamente
codice e gruppo zero su diversi siti. Il test di
regressione verifica che gli header dinamici
restino sconosciuti al decoder di blocco.

## Richiesta di attivazione fuori campo mancante in Lua

Il dispatcher 0x31D18 percorre 23 righe da 16 byte
a partire da 0x10012C. A 0x31DA0 chiama la routine
di richiesta della riga con lato, ID e seriale
selezionato. I chiamanti 0x1C61C, 0x1CB1C e
0x1CBC8 passano rispettivamente le zone native
12, 13 e 14. L'ingresso 0x2FF14 ricava ID e seriale dal
descrittore restituito da 0x47334 e inoltra la
zona da s1. La provenienza di s1 resta da
verificare per questo ingresso. Il ramo di
proxy 0x31D60 è distinto ed è già agganciato.

Nel registro, 0x31620 cerca dal fondo del Cimitero
tramite 0xE93F0 e manda a fattibilità il seriale
dell'ultima copia corrispondente. 0x317E8 inoltra
invece il seriale selezionato al momento della
richiesta. La coppia 0x315F8/0x317C0 passa zero
al motore per la normalizzazione, anche se il
dispatcher ha ricevuto il seriale dalla selezione.

Sono riprodotti 12 casi di fattibilità, 12
di dispatch e quattro fino al pool pendente.
Con fattibilità controllata aperta, il pool reale
conserva gruppo 2, raw 0, lato, posizione 14 e
seriale esplicito. Con gate chiuso resta vuoto.
Il confronto DB a 0xFC148 è controllato nel test
della scelta fra copie. Il catalogo Lua ha hook
dedicati alle richieste da Mano e al proxy, ma
manca l'osservazione della richiesta generica
da zona fuori campo sul dispatcher 0x31D18.

Evidenze REA

- Fattibilità ev_de66cfb30d93ef9adeb3f189c319af40def3238a48da38c429df2e4508971ee7.
- Ricerca in Cimitero ev_32c6fa1eb6bf59a876df199d737e2faf369e696a5cf9478593c80eb593ece0b0.
- Dispatcher ev_176d09968e7ca7ae8ba87ed33c9d9110c598b56d01bc6a46bf5ce05c4d333a57.
- Selettore alternativo ev_f8ab25ba222414f0b86061e205ff041acc7517102cf33dcba4c83fe5ba1f3738.
- Chiamanti ev_8d1042eedf7e41f6aa693113ff784fd9462c949222f0c141413ee6119a2ec3d3 ed ev_322bfbe1667f21a6b95218a76fb0b87b862df57466c97a3b2045a6efa20a51e9.

Riproduzione con python3 tests/test_native_queue_tail_requests_mips.py.

## Supporto Lua aggiunto in 5G10.730

OFF_FIELD_EFFECT_REQUEST_ADMITTED (0x6D) usa
il tag 0xFF080000 sul wire 0x3F. Quattro hook
opzionali conservano i delay slot a 0x1C61C,
0x1CB1C, 0x1CBC8 e 0x2FF14. Il wrapper richiede
che il dispatcher originale accodi esattamente
un record, con gruppo 2, raw 0 e identità
corrispondente. Lua riceve lato e zona. Il
contratto conserva la riservatezza dell'ID e del
seriale anche nella coda degli osservatori.

I quattro ingressi aggiunti alla matrice e i
due salti di coda restano parziali. Il percorso
con posizione 16 può normalizzare il seriale
verso una copia diversa. Il dispatcher può
inoltre selezionare altri rami e il significato
della zona dinamica a 0x2FF14 resta da completare.

REA dispatcher ev_0fa18d9d757aab58d4d110e5463049d400fc23ca338d22286bf29d0019055c19.

## Richieste native di fine turno e danno da battaglia

Tre producer raw 5 partono da una ricerca in Mano
(zona 11) via 0xDB098. A 0x3B5B4 il seriale è il
risultato della ricerca e la richiesta precede
0xC16C8. A 0x3B840 (5560) e 0x3B8EC (5817),
0xC16C8 precede la richiesta e il risultato
della ricerca è inoltrato nel payload. Il primo
passa seriale zero, il secondo estrae i bit 3–18
del risultato per a1. Diciotto replay controllano
gli argomenti, l'ordine e l'assenza di richieste
quando la ricerca fallisce. La ricerca e i due
endpoint sono controllati. END_PHASE copre la
finestra, mentre HAND_EFFECT_REQUEST_ADMITTED
ha ancora un confine diverso per queste richieste
automatiche.

Dieci richieste raw 0x0F condividono il payload LP
da sp+44 prima del publisher 0xBE19C. La richiesta
a 0xBDCAC non fa una ricerca in Mano. Il gate 0xDAF0C
scorre i record agganciati allo slot di battaglia
e richiede chiave 5393 e valore coerente con il
payload. Quattro replay eseguono il gate originale
con record corrispondente e con chiave diversa. Il
wrapper Lua BATTLE_DAMAGE osserva il commit LP,
quindi la matrice mantiene parziali questi ingressi
delle risposte native.

Evidenze REA

- Fine turno ev_3cf5376f96ef2cde198a5935c4b90b89f7b0bb7453057e088ed402c8c1968c41.
- Danno ev_99ddf3224fbc5a673bec536c22369683237968b76175df6e175969980c1fd167.
- Gate record ev_91bb3e0fd426a97571a635e73db53ea0cf5954fb067614a7d43f5fef0d1774a7.

## Richieste raw zero da record di battaglia e catena

Undici siti passano a parziali. La parola raw zero
compare sia nelle risposte da record del terreno
sia nelle richieste specifiche di fine battaglia,
Normal Summon e catena. Quando la semantica
Lua resta da attribuire, la colonna lua_event
rimane vuota anche per i siti con ABI confermata.

A 0x4DA10 il motore richiede 6410, legge il
seriale da Mano e prende il payload dal record
precedente in s1. A 0x4DB1C richiede 6696 con
payload zero. La query di presenza usa 6696,
mentre le due query per l'indice usano 6410.
Otto replay verificano questo scarto su entrambi
i lati con gate positivo e negativo. Le query
delegate sono controllate e la fixture osserva
l'ingresso 0x49E40. Rimane aperto il significato
esatto della selezione del seriale nel secondo
ramo. Entrambi i siti restano senza simbolo Lua
dedicato.

Nel frame di battaglia, 0x3A180 segue la ricerca
di 5141 in zona 11. 0x3A28C porta invece ID 6805
e la chiave dello slot, poi chiama 0xC16C8.
La classificazione distingue i due percorsi
senza attribuire al secondo la semantica di Mano.

- REA, catena ev_c377af6a4138a99ee0e29623898b2571f3ba8bf79a5667681bb5fa4e457e838e.
- REA, battaglia ev_171a84fcb8543e77c01a1c4600f9a13473477e091bba832df3100a9c3616fa22.

## Ultimi raw zero già risolti dal decoder di blocco

Le quattro righe rimaste senza classificazione
con codice numerico zero sono ora parziali.
Il conteggio riguarda i siti con raw zero già
risolto, mentre altri rami restano dinamici.

| Sito | Provenienza fisica e gate |
| --- | --- |
| 0x1E2C4 | Lista del tributo nel percorso Normal. Per 5363, il seriale proviene dal record e il lato/slot da 0xDEA14. Il bit 24 misura la differenza dal lato dell'azione. Il ramo 5306 richiede anche il confronto della classificazione. |
| 0x34F14 | Difensore 6185. Lato e slot da 0x10C5A4/0x10C5C0, seriale dal terreno e payload da s6. |
| 0x35DE8 | Difensore 4762. Il frammento richiede il campo del record a +8 nullo e lati distinti, poi inoltra il seriale dello slot difensore con payload zero. |
| 0xC513C | Carta 5854 e passaggio previsto da meno di quattro contatori ad almeno quattro. Il gate segue la richiesta CMD 0x3B a 0xC5030. |

Il replay del quarto sito trova la richiesta G1
anche quando l'accodamento CMD 0x3B è controllato
a zero. La soglia è valutata sul conteggio letto
da 0xDF2F8 più la quantità richiesta, prima
del commit. COUNTERS_CHANGED copre la modifica
effettiva. Rimane aperta la copertura della
richiesta di soglia specifica del motore.

REA locale

- Normal ev_74ede4c036a9adf27a34dcd4aecf5f0bb18437d152eef0822d3393690e282ae8.
- Battle ev_eb1f8f0ea0c4025cc18215dd5bb826d64f8d4116059e25b541d3ed37bce6ff92.
- Damage ev_cba0b909debb1774a81c3f8a629d0b90c3cc2e02a27f3d74050e56be8480bbc1.
- Contatori ev_b9e8d7c557462819fe287b898a28674194a3b0dbecf2054a8f929d77c288d7af.

La riga G1 di 5854 a 0x1064F4 punta a 0x96A44.
Il resolver esegue 0xDB098, chiama 0xCA12C e,
se il risultato salvato della ricerca è non
negativo, richiede 3000 danni a 0x96AA0 tramite
0xBD388. Questo tratto è verificato staticamente.
REA ev_418855b40a970ab5fa9282287a7f13410d8b647cbdf85af0298bf867ee73bdb3.

## Otto richieste dal risultato di evocazione

Gli otto ingressi 0x209E0, 0x20B2C, 0x20CB8,
0x20DE0, 0x20EF4, 0x20FF4, 0x210E8 e 0x211CC
usano il selettore di risultato raw 6–9. I gate
specifici restringono i codici di ciascuna via.
Il sito 0x20EF4 forma l'header e il seriale
dal soggetto stesso. Gli altri costruiscono
le richieste da carte osservatrici. A 0x209E0,
un batch già aperto devia il ramo di 5123 a
0xC4E64. A 0x20DE0, il ramo di 6207 richiede
raw 6 o 8 e la classificazione del soggetto.

Venti replay dei due rami finali confermano che
0x210E8 visita il lato opposto al soggetto e
inoltra la chiave della copia 4999 con il payload
originale del soggetto. 0x211CC visita lo stesso
lato per 6565 ma richiede raw 6. Il codice raw 8
salta entrambe le scansioni finali. Copie con lo
stesso ID occupano due slot per ciascun lato.
La query e l'inserimento sono controllati. I siti
restano parziali rispetto alla consegna Lua e
all'eventuale sovrapposizione con i collector.

- REA, primi rami ev_670d27cc62ecc931f6556ca6103be2a3d826bb7a50d5ea1419952d9e120b0402.
- REA, rami finali ev_8fe2ef203ac5e6e3165952da6058f7b653dce321ae45a3ec84c489b0bfef4943.

## Richieste G1 associate a pescata e mill

Sei siti del produttore di pescata e uno del
produttore di mill sono ora parziali. I rami
0xBE708 e 0xBE788 usano la chiave del descrittore
selezionato e raw 0x19. 0xBE8B8 ordina la richiesta
per una carta dell'altro lato e conserva un
payload distinto da sp+72. 0xBEA04 usa ancora
raw 0x19, con carta 6417. 0xBEAB8 usa raw zero
per la carta sul terreno 5837.

0xBEB68 scandisce il Cimitero del lato interessato
in cerca di 6753. Quattro replay verificano che
due copie con chiave diversa producano richieste
separate. Una carta con ID diverso o con bit 21
del descrittore impostato viene saltata. Il
predicato 0x63F88, controllato nei replay, può
sopprimere una sola delle due copie. Le richieste
portano posizione 14, gruppo 2, raw zero e
payload zero. Questo percorso automatico bypassa
0x31D18 e resta fuori dall'hook Lua della richiesta
di attivazione fuori campo.

0xBEF28 appartiene al producer di mill, con raw
0x1C prima del commit accodato da CMD 0x56.

REA, routine di pescata
ev_ce8b91fc6e577d338229aa62d491ecc014a3379d1ba352850b5b537c4469652d.

## Richieste raw 0x16 e provenienza del seriale

0x38220 deriva il seriale dal puntatore in s7 e
il payload da sp+148. 0x38A14 deriva il seriale
dal puntatore salvato in sp+72 e il payload da
sp+120. 0x38794 legge invece il seriale a
record+12 e l'ID a record+16 dal record di
battaglia in s3, con payload da sp+120.

Il helper 0xC5510 a 0xC55C4 usa raw 0x16
con gruppo 2 e posizione 14. Richiede tag 10,
lato opposto e carta 6353 nello slot riferito.
Il seriale viene dallo slot fisico. Il payload
viene integralmente dal secondo argomento.
Il sito resta senza simbolo finché non è
riconciliata la semantica dei chiamanti.

Otto replay confrontano il record salvato e il
record del terreno, con seriale diverso e
negativi per gate inattivo o tag errato.
L'inserimento resta controllato. In tali
contrasti, il seriale dell'osservatore rimane
distinto dal seriale nel payload.

- REA, terreno ev_acbf026d244bc12c6125d29f07d531895c03eafd7eb387a5248cb5ef3a739056.
- REA, record ev_90ea4250544e0323abbcb213e68a302112061de74a348d2a19cd279f917ef628.
- REA, helper ev_969b210f75eb8fea7568b30a972b6b0fcad9f11c6466c4dfd38f2d98b5e56fa7.

## Richieste del notificatore interno di movimento

Dodici siti di 0xC55DC sono ora parziali. Il
costruttore legge raw 0x16 oppure 0x1B da sp+112.
La distinzione fra i gruppi 1 e 2 resta nel
singolo header. A 0xC6580 il ramo richiede la
halfword del record a +8 non nulla e destinazione
13. Sedici replay controllano entrambi i lati,
i due raw code, record attivo/inattivo e
destinazione 12/13. Solo il Deck soddisfa il gate.
Il seriale in a1 e il payload completo in a2
arrivano all'inserimento controllato. I rami
terminali 0xC7768 e 0xC77BC usano rispettivamente
stato 1 e stato 3. La matrice associa la famiglia
FIELD_DEPARTURE senza attribuire una causa
specifica a tutti i rami raw 0x16.

Per 0xC5510 la scansione del PRX EU non trova
destinazioni dirette né un puntatore letterale
all'ingresso. Un indirizzo composto o un ramo
indiretto rimangono possibili. Il simbolo Lua
del sito 0xC55C4 resta aperto.

- REA, rami di destinazione ev_03345ef227267d8745100682283cd279e999d8d961e6aca7fdaabd488a2801a6.
- REA, rami terminali ev_02dc5577ae7ac208e254dc8b244e01f5b671695cc0e97698a4e0e05e93bee76a.

## Richieste per relazioni e ritorni in Mano

0xC3DF0 usa raw 0x1A per ogni copia di 6736
sul terreno che passa il filtro. Il seriale
proviene dallo slot del titolare. Il payload
da sp+44 appartiene al trasferimento. Il gate
0xFC348 può saltare tutte le richieste, mentre
la notifica raw 0x1A a 0xC3E0C viene comunque
emessa nel frammento riprodotto. Otto replay
distinguono le due copie e i due gate. Le query,
la coda e il publisher sono controllati.

0xC43C4 usa raw 0x1A ma richiede il descrittore
selezionato 6092, con seriale da s3 e posizione
16 nell'header. Il commit Lua ADDED_TO_HAND
osserva l'inserimento originale e quindi resta
separato dai filtri delle due richieste G1.

0xC1A6C forma raw 0x18 con seriale letto dal
descrittore e payload di relazione a due
operandi. 0xC2E20 usa raw zero nel helper di
relazione durante il cambio di controllo.
La matrice collega quest'ultimo alla famiglia
CONTROL_CHANGED per contesto. Il hook Lua
osserva il trasferimento fisico a valle.

- REA, recupero ev_5d11f6c394d3c9b445e5fd65b85544f1c943e0bf7464f8dcdc9b7da5ce832292.
- REA, ricerca ev_c0de0c0812645432ecb365f6e69bc3891e00eb223915e650fe3ab696df6ec487.
- REA, relazione ev_236a9a6fd3321e84c16c907c2aa2aa90bba45de14b5f3634fadd9fe58fb0c321.

## Richieste di scarto e movimento tra zone

| Sito verso `0x49E40` | Evidenza statica |
| --- | --- |
| `0xBA624` | Raw `0x1D` impostato a monte a `0xBA564`. |
| `0xC3628` | Raw `0x1D` o `0x1E` da `s7`, selezionato dal chiamante `0xC3210`. Gate `s2` a `0xC35C8`, seriale del descrittore selezionato e payload da `sp+60`. |
| `0xBFCD0` | Raw `0x1E`, gruppo 2, posizione 16. Il lookup `0xDF81C` cerca 5189. Il delay slot `0x00002821` azzera il secondo argomento. |
| `0xBFD94`, `0xBFE58` | Raw `0x1E`, gruppo 1, osservatori 5791 e 6271. Chiave fisica del titolare e differenza di lato nel bit 24 dell'header. |

Otto replay MIPS attraversano `0xC3628` sui due lati con entrambi
i codici e con gate aperto o chiuso. L'associazione con gli eventi
Lua di movimento dipende dalla zona di destinazione al commit.
Il codice `0x1E` da solo lascia aperta la causa.

- REA, percorso movimento `ev_00461a772974c3caa674b11ae60489ad1d3fa3dff130f69d46b3e41c831e2d8b`.
- REA, selezione `ev_75dc0226e94aca907eebe3c1ef2889ed9360aa1ff4d260215578c55db9a226a8`.
- REA, gate `ev_fe4416c7bf21704abfa307061d72ccb1c4e786cf2d7f76a596a21c4426276906`.
- REA, scrittura `0xBA564` `ev_32652c11ff85046b98e1027539d0a006783335b6fb47f21888c39d9ef58f829e`.

### Richiesta terminale per il Cimitero

A `0xBF980` il motore azzera `s7`. I cinque delay slot da
`0xBFBBC` a `0xBFC34` che lo impostano a uno passano tutti
dal controllo `s4 == 0`, destinazione 14 secondo la selezione
a `0xBFA24`. Alcuni sottorami impongono anche il codice sorgente,
un flag del chiamante o l'uguaglianza dei lati. La richiesta
`0xC014C` usa raw `0x1E`, gruppo 2, posizione 14, ID del
descrittore, seriale nel delay slot `0x3045FFFF` e payload
da `sp+60`. La pubblicazione `0xC0158` resta comune ai due
esiti del gate e riceve raw `0x1E` anche per destinazione 15.

Otto replay confrontano la carta 4485 con 6092 su entrambi i lati
e per le due destinazioni. Il replay parte dopo la costruzione
del pacchetto e osserva le chiamate ai confini G1 e publisher.

- REA, selezione `ev_ad0536b3e77b01bf1b064eee10e677cd9d228e40eee437c9f29e8a6dc8d9eb9c`.
- REA, richiesta e pubblicazione `ev_8432db08c1627057fc60eb068e8ece451d4d1ac8086fbbb7433198402d2b8699`.

## Trasferimenti che pubblicano raw 0x24

| Publisher | Comando precedente | Percorso |
| --- | --- | --- |
| `0xBF520` | `0xBF514 → 0xCD700`, CMD `0x33` | Bando di una chiave selezionata dalle zone 12/13. |
| `0xBF6F8` | `0xBF630` e `0xBF6D0`, CMD `0x33` | Bando in gruppo dalle zone 13 e 12. Il publisher esegue un'unica chiamata dopo il loop se `s1 != 0`. |
| `0xC30F0` | `0xC30E4 → 0xCD700`, CMD `0x3F` | Mano (11) → Deck (13). La metà sorgente contiene il seriale letto dal descrittore. |
| `0xC31A8` | `0xC319C → 0xCD700`, CMD `0x3F` | Cimitero (14) → Deck o Deck Fusione (13/12). Il lookup fallito a `0xC3130` salta comando e notifica. |

I quattro delay slot `0x00002821` azzerano il payload. Le
associazioni Lua della matrice si riferiscono agli eventi di uscita
e di ingresso ai commit delle zone. Per i ritorni selezionati,
il replay verifica costruzione e ordine delle chiamate con foglie
controllate per tutti i 512 seriali sui due lati, inclusi
destinazione alternativa e lookup fallito. L'ammissione completa
del matcher raw 0x24 rimane aperta.

- REA, CMD 0x33 `ev_948d566eb0c2dfb6d1c5f29894e5d969422c3dca77ee38683fbd4598e9e47497`.
- REA, CMD 0x3F `ev_ef56581a7cecc486e963c98a0d9c4550c7e25b2583d4f2a8053693f11be01d1a`.

## Richieste G1 specifiche delle fasi

- `0x3AC78` usa raw 1, gruppo 2, con esito della ricerca
  in Mano `0xDB14C` per 5373 come secondo argomento.
  L'esito negativo salta la richiesta.
- `0x3BA1C` usa raw 5 nell'header costruito a `0x3B984`.
  La richiesta legge ID e seriale del descrittore in zona 15
  e passa solo dopo il filtro di visibilità `0xD7C70`.
- `0x3BAF4`, `0x3BD80`, `0x3C048`, `0x3C8C8`,
  `0x3CC64`, `0x3CDE8` e `0x3CFA8` usano raw 5.
  `0x3C048` conserva il payload da `s3` oltre al seriale
  fisico. `0x3C8C8` e `0x3CFA8` azzerano il seriale.
  `0x3CC64` legge il risultato di `0xDEA14` e
  richiede zona 14 a `0x3CC40`.

Sei replay riproducono il confronto di zona a `0x3CC40`
su entrambi i lati. Solo zona 14 produce l'header
`0x0A4E13A6` con il lato nel bit 31, il seriale separato
e il payload zero. L'associazione alla fase nella matrice
lascia aperta la raggiungibilità del callback Lua da
ciascun ramo. Le richieste raw 0 adiacenti restano da
riconciliare.

- REA, intervallo `0x3AC20–0x3D768`
  `ev_d9fe4d7393b19ed4684d833dfa425c131c519243db9d88c6042e6a56a71adc77`.

## Richieste G1 specifiche di Standby Phase

Dieci siti aggiuntivi usano raw 2. `0x3EDC4` e
`0x3EF00` passano da due scansioni degli slot con chiamata
a `0xE0A38`. `0x3F5D0` e `0x40324` risolvono l'ID
via `0xDF3F0` e leggono il seriale dal descrittore.
`0x3F45C`, `0x3FA18` e `0x3FBFC` scandiscono il
Cimitero. Per `0x3FBFC` il ramo della carta 6005
passa prima da `0x66ED0`.

I siti Mano `0x3F18C` e `0x3F208` usano l'header
base `0x04500000` con ID 5132 o 6658, seriale G1
zero nel delay slot e valore del lookup in `a2`.
Il ramo `0x3FF94` inverte la disposizione di questi
argomenti, con seriale da lookup e payload zero.
Il replay esegue otto costruzioni delle prime due
richieste con due valori di lookup su entrambi i lati.
Il confine G1 è controllato dal test.

- REA, intervallo `0x3ECF0–0x40850`
  `ev_336669f7b8da1b85c82f5a0f2f8a2e64c6f96a968f408dfa3f0a93cf220f7cc8`.

## Richieste G1 in battaglia

| Siti | Contratto osservato |
| --- | --- |
| `0x34758` | Raw 0x12, difensore 6776, slot/seriale fisico e flag invertito nel delay slot. Il publisher comune alimenta ATTACK_TARGETED. |
| `0x34E30`, `0x3570C` | Raw 0x14, gruppo 1, con payload in `s6`. |
| `0x36800`, `0x3687C` | Raw 0x0F, gruppo 1, con payload zero. La seconda richiesta dipende anche dal ramo dopo `0x36808`. |
| `0x36BAC`, `0x36D30`, `0x36F6C` | Raw 0x15, seriale dal record e payload zero. Tutti e tre hanno l'adattatore Lua documentato in 5G10.311. |
| `0x36464`, `0x370A8` | Raw 0x15 con payload rispettivamente da `sp+36` e `s1`. Il secondo passa da fattibilità e CMD 0x61. L'equivalenza con i tre rami Lua agganciati resta da provare. |

Quattro replay di `0x3643C–0x3646C` verificano due lati
e due slot con seriale e terzo argomento distinti. La
fixture controlla il contesto iniziale e il confine G1.
Le classificazioni complete riguardano il perimetro
statico e host documentato per i tre hook.

- REA, intervallo `0x34680–0x37140`
  `ev_56527a260a4a3ebf9bcb945f310f2a371a468d0cd412dd440d71392c3bffdffc`.

## Richieste dopo la distruzione in battaglia

- `0x37FEC` usa il codice 0x16. Il record `s2`
  fornisce la richiesta G1 e il record `s3` la chiave
  della carta distrutta nel payload da `sp+148`.
  La sostituzione di destinazione mantiene distinti
  chiave e causa nel replay 5G10.236.
- `0x39280` e `0x398EC` usano raw zero e gruppo 1.
  Le richieste speculari leggono il record del titolare
  a `+12` (seriale) e `+16` (ID). Nel delay slot
  `0x3046FFFF` il terzo argomento conserva slot opposto
  nel byte alto e lato opposto nel byte basso. Quattro
  replay verificano i due costruttori sui due lati;
  le chiamate G1 sono controllate.
- `0x39364`, `0x393F0`, `0x394B4`, `0x399D0` e
  `0x39A60` usano raw zero e gruppo 1 con payload zero.
  `0x394B4` segue il controllo per 6721 in Mano a
  `0x3946C`. Gli altri quattro costruiscono le richieste
  nei rami speculari alternando le coordinate disponibili
  dai record e dal lookup. Questi sette siti raw zero
  hanno contratto nativo parzialmente riconciliato
  e la colonna Lua rimane vuota. La semantica dei
  resolver va ancora verificata.

- REA, intervallo `0x37ED0–0x3A6A0`
  `ev_ac07250d83dffcc8f221b3791dda43e14ca6e124a3f827f5cd8c621a8b83295a`.

## Richieste di Evocazione, posizione e trasferimento

| Sito | Dato verificato |
| --- | --- |
| `0x1EF1C` | Raw 7, osservatore 6640 restituito da `0xE0A38`. La scansione esclude le coordinate fisiche del soggetto. Il seriale è dell'osservatore. |
| `0x1F2D8` | Raw 7 conservato in `s2`. La fattibilità e il CMD 0x61 precedono la richiesta. |
| `0xB98D4` | Raw zero per 4172 dal collector condiviso Normal/Flip. L'associazione alla famiglia deriva dal chiamante. Il seriale appartiene al destinatario. |
| `0xBACCC` | Raw 8, intestazione derivata da `0xBABF0`, payload da `sp+60`. Il metodo di Evocazione resta aperto. |
| `0xBF20C` | Raw 0x1C prima del publisher `0xBF270`. Il commit Lua richiede l'append effettivo. |
| `0xC291C` | Raw 0x0B, gruppo 1, con seriale e payload da `sp+60`. Il test della posizione confronta carte ammesse e altre carte che arrivano comunque al publisher. |
| `0xC6B64` | Raw 0x16/0x1B da `sp+112`, payload da `sp+216` e seriale G1 zero. Richiede esito non negativo del lookup 5189. |

Otto replay attraversano il lookup e il costruttore
`0xC6B20–0xC6B6C` sui due lati, con entrambi i codici
e lookup positivo o negativo. Il risultato del lookup
e il consumo G1 sono controllati. I file REA e i comandi
di verifica sono in `build/evidence/5g10_746/`.

## Richieste residue nei percorsi di fase

- `0x3AD84` e `0x3AE00` scansionano gli slot
  di terreno per 5316 e 6807. `0x3AE7C` legge il
  descrittore 6532 in Cimitero. Sono richieste raw
  zero costruite prima del publisher di Draw Phase.
- `0x3B10C`, `0x3B258`, `0x3B390` e `0x3B4E0`
  usano raw 5, gruppo 1, con slot e seriale
  fisico. I due rami alternativi compongono lato
  e slot dopo la scansione a indice diviso.
- `0x32A54` usa raw 5, gruppo 2, per 6778 in Mano.
  Il delay slot azzera il seriale G1 e `a2`
  conserva l'esito del lookup da `s1`.
- `0x3E770` usa raw zero per 6484. Una richiesta
  ammessa ritarda la pubblicazione raw 4 a
  `0x3E79C`. Il collegamento alla chiusura di Main
  Phase si basa sulla sequenza, con consegna Lua
  dal publisher.
- `0x3A5F8` cerca 5489 nel Cimitero del lato
  opposto. Usa raw zero, gruppo 2, seriale
  dal descrittore e payload zero. Il resolver
  resta da tracciare prima dell'attribuzione Lua.

Otto replay di `0x3AD24` verificano due slot e due lati,
con esito positivo e negativo di `0xE0A38`. Il replay
controlla la query e il confine G1. Disassemblato REA del
blocco Draw/End in `build/evidence/5g10_742/end.json`.
Prove Main e richieste isolate in `build/evidence/5g10_747/`.

## Richieste residue del censimento diretto

| Sito | Dato verificato |
| --- | --- |
| `0x4D654` | Raw zero, gruppo 1, destinatario 5819. Il bit 24 confronta lato fisico e lato dal record. |
| `0x4D6A4` | Raw zero dal prefisso a `sp+60`, scritto a `0x4D360`. Condivide il costruttore tra 6711, 6694 e 6690. |
| `0x999E8` | Raw zero, gruppo 1, ID dal record `s5`, seriale dallo slot fisico e payload zero. |
| `0xBBFFC` | Raw zero, gruppo 1, query 5531 nello slot e controllo del bit 4 della word a `+64`. |
| `0xBC708` | Gruppo 2, destinatario 6089, seriale zero. L'indice da `[s1]` seleziona codice in `0x10CFB8+indice` e payload in `0x10CFD8+4*indice`. |

Quattro replay di `0xBC6C0–0xBC710` confrontano due
indici e due lati. La fixture alimenta con valori
distinti le due righe del buffer e cattura la richiesta
G1. La prova verifica il trasferimento del codice e
del payload, con insieme dei codici raggiungibili
e comportamento del resolver ancora aperti. Tutti e
cinque i siti mantengono vuota la colonna Lua.

- REA, percorso 0x4D654/0x4D6A4 `ev_a8fa55d7384ba2f62745f441f79c9da65388b0aa663ffa46bdadae49a6c21314`, `ev_d5ade94351dc5a049376661da45f8d12aabafac2682ab90c4d19567569c6bd20`.
- REA, 0x999E8 `ev_63c53f0100e4332fc589c10b9c126f5046e6d23f543391b6a1f7a536d6b3992d`.
- REA, 0xBBFFC `ev_5cdd6c41a5b8e86e11e0e68b7874d6468670b34d96dd4785d90984bbf10401d0`.
- REA, 0xBC708 `ev_ea1baa0215e895f90ac700d977072142fe5c68c19ced0fb447b828592e28aef5`.

## Confini di commit di trasferimento

La matrice aggiunge 23 siti JAL, confrontati con le
liste indipendenti in `tests/test_native_notification_inventory.py`.
REA mostra che `0xE0650` riceve lato, zona e indice e
seleziona il remover per le zone 11–15. Il ramo campo
chiama `0xE0620` a `0xE07A8`. Il ramo dei record di
battaglia usa invece `0xE0764`, con un puntatore al
record virtuale. L'associazione Lua per `0xD2F90`
rimane aperta.

Il placement `0xE07F8` distingue le zone 11–16 con
il jump table a `0x10A418`. La Mano entra a `0xE089C`,
il Deck Fusione a `0xE0840`, il Deck a `0xE0858` o
`0xE0868`, il Cimitero a `0xE0878` e il bando a
`0xE088C`. Il trasferimento dedicato di pescata entra
a `0xD4E1C → 0xDFAD0`. La matrice collega i siti
alle famiglie osservate negli specifici rami di commit.

- REA, rimozione e placement
  `ev_f83adc09a07786f37baeb5689c039d63da3460f14230dd3a688ec2d42bd74970`.

## Commit finali e inserimenti diretti

Gli 11 nuovi ingressi raccolgono 20 JAL dirette. Il
test statico confronta i siti con l'inventario
indipendente per ogni destinazione. Dei 20 siti,
16 corrispondono a hook Lua già verificati in
statico e host, tre restano parziali e uno è escluso
dalla semantica di trasferimento.

A `0xD4C68` il CMD 0x44 costruisce un descrittore in
Cimitero senza zona sorgente. Questo sito resta
escluso da SENT_TO_GRAVEYARD. A `0xD4C78` il
descrittore costruito passa all'append bandito e
l'hook esistente osserva l'ingresso nella zona.
I rami `0xD4C48` e `0xD4C58` usano rispettivamente
le destinazioni 12 e 13 e passano al commit un
descrittore da `sp+40` nel delay slot.

Il remover Deck a `0xD5754` appartiene al riordino.
L'evento deriva dalla reinserzione a `0xD5768` o
`0xD5778`. Il reindirizzamento da Mano a Deck
Fusione attraversa `0xE9E9C`; l'attribuzione a una
pescata richiede il contesto del consumer.

- REA, CMD 0x44 `ev_ab43ece2aa27c39b0080cbfe0314410869fddfd2e0ce06ec0df0a96dd349ce4b`.
- REA, trasferimento condiviso `ev_f83adc09a07786f37baeb5689c039d63da3460f14230dd3a688ec2d42bd74970`.

## Commit dei punti vita

La scansione aggiunge 22 JAL e due tail jump.
`0xCDB3C` e `0xCDB4C` raggiungono gli adattatori
`0xCD500` e `0xCD508`, che entrano in `0xCCEF4`
con `a0=1` e `a0=0` nel delay slot. Il gate busy
a `0xCD39C` precede entrambi gli store. Il ramo
di perdita limita il totale a zero e scrive a
`0xCD3E8`. Il ramo di recupero richiede LP
nonzero e scrive a `0xCD414`.

Lua usa comando, modo e delta al commit.
CMD 0x25 nei modi 0–3 distingue danno da effetto,
danno da battaglia, pagamento e sottrazione.
CMD 0x24 con modo 4 identifica il recupero.
Diciotto JAL al costruttore `0xBD2E8` e due
al costruttore `0xBD338` restano parziali.
La chiamata al costruttore precede lo store
e può essere seguita da attesa o mancato commit.

- REA, store e adattatori
  `ev_4dcc0836682ef1c2d273729cd1b154eb56679b40768412c931fe86d4411478f1`.

## Richieste di danno da effetto e recupero

La scansione aggiunge 24 JAL verso `0xBD4B4` e 21
verso `0xBE1CC`. Una richiesta e il commit che può
seguirla sono due siti nella matrice. I 45 nuovi
siti sono parziali perché il costruttore può
deviare o uscire prima del commit.

`0xBE1CC` scarta l'importo zero. Se il controllo
sul lato opposto a `0xBE1FC → 0xE0C90` per
4694 riesce, il ramo chiama `0xBD4B4` a
`0xBE224` con lato e importo originali,
`a2=1` e `a3=4694`. Il percorso ordinario
limita l'importo a 65535, accoda CMD 0x24 con
modo 4 e pubblica raw 0x11. Il percorso convertito
salta entrambe queste chiamate del ramo di cura.

Dodici replay coprono entrambi i lati, controllo
positivo e negativo e importi 0, 500 e 65536.
Le chiamate ai confini sono controllate e i replay
di commit separati verificano la modifica del saldo.

- REA, recupero `ev_d8e00d2fc335cecef3c2c19a1f4459b9bc15ae0d2835c8c7eb45e66a39cef6a7`.
- REA, danno `ev_21326dd8276a1e5fb345d5184d93c368db2e2b499c91faa48ff9f843ae8e1c2f`.

## Tabelle dei callback di fase e battaglia

`0x48220` legge l'indice fase a `0x111C8C` e
`0x48240` esegue il JALR della voce in `0x10AC80`.
`0x3A76C` legge invece lo stadio di battaglia a
`0x111C9C` e `0x3A78C` chiama la voce in
`0x10AB3C`. Il valore di ritorno governa
l'avanzamento dello scheduler. Le sei e quattordici
voci della matrice sono le sequenze contigue di
rilocazioni `R_MIPS_32` prima delle rispettive
sentinelle zero. Il test confronta indirizzi,
destinazioni, rilocazioni e sentinelle.

Il legame con la tabella consente di ricondurre
le famiglie di inizio, fine e salto di fase
ai rispettivi callback. Il callback di pulizia
`0x10AB68 → 0x38D6C` ha il proprio hook Lua.
Otto voci avevano la destinazione verificata e
riconciliazione semantica ancora aperta al termine della 5G10.753.

- REA, scheduler fase `ev_67ff98956cd97dddc72ae0c04c41b9aaed58a5c16a38a88c8c595a2de279a598`.
- REA, scheduler battaglia `ev_1b5f66675ae9329c2347be0b843b3d622f99376b012c78c4bb442e5b39e942eb`.

## Completamento della prima passata sugli scheduler

| Voce e destinazione | Percorso verificato |
| --- | --- |
| `0x10AC80 → 0x3E094` | L'ingresso di turno può richiedere CMD 0x22 per 4950; l'evento osserva il commit del comando. |
| `0x10AC94 → 0x2F334` | CMD 0x03 per countdown dei record. Il ramo del confronto LP alimenta anche il callback `on_duel_result`, esterno ai simboli EVENT. |
| `0x10AB40 → 0x32A7C` | Selezione dell'attaccante, CMD 0x15 e scritture dello slot. |
| `0x10AB44 → 0x33114` | Selezione del difensore e coordinate dei due combattenti nel CMD 0x19. |
| `0x10AB48 → 0x33B38` | Pre-dichiarazione con CMD 0x1B e sottofasi 100–102 e 200–201. |
| `0x10AB4C → 0x33EF0` | Condizioni prima della dichiarazione, ramo mill e pagamento di 500 LP a `0x33FB8`. |
| `0x10AB50 → 0x33FF0` | Dichiarazione e percorsi di selezione ripresa. |
| `0x10AB70 → 0x3A6BC` | Scansione finale di 5113 negli slot 5–9. Per ogni corrispondenza richiama `0xC1B94`, che tenta la rimozione per ciascuno dei dieci slot mostro dei due giocatori. |

Dodici replay del cleanup confrontano entrambi i lati,
le estremità della scansione e lo slot 10, con ID
corrispondente o diverso. Verificano richieste e
coordinate, con `0xC15C4` controllato. Le otto voci
restano parziali: per le fasi di selezione, i comandi
e gli slot intermedi non stabiliscono un trigger Lua
dedicato.

- REA, selezione `ev_f25f45013f466bbae8e873e927b9ac927aaf602177f8e98455db83d12b9e5755`.
- REA, cleanup `ev_521f1245ddd89cb9d3832b6105b0cd84897afe78260c4b1aae0b740dfafb0856`, `ev_f23a5a8a711d6481ff11c89b871d489618b305924dbffa383ad1d793fd2fdebe`.

## Dal cleanup di battaglia al commit RELATION_REMOVED

Dodici nuovi siti censiti seguono la scansione
`0x3A71C → 0xC1B94`, i chiamanti del producer
`0xC15C4`, l'ingresso `0xCDC6C → 0xD1660`
e i tre ingressi al walker `0xD8ED4`.
`0xC1628` accoda CMD 0x37 con lato bersaglio
nell'header, `0x0A00 | slot` nel selettore e
la chiave delle coordinate sorgente separata.
Il consumer chiama il walker a `0xD1724`.

Otto replay attraversano scansione, producer e
consumer con unlink originale. Alle estremità
degli slot 5–9 su entrambi i lati, 5113 produce
una richiesta che rimuove le classi 10 e 11
anche se la sorgente viene svuotata prima del
consumo. Il record di altra chiave resta collegato.
L'ID di controllo 6093 lascia invariata la lista.
Il test cattura il pacchetto al confine FIFO e
lo consegna al consumer. Il wrapper Lua
esistente autentica il decremento per classe e
conserva le coordinate sorgente. Questo percorso
riusa quell'hook.

- REA, producer `ev_d5025cdf4d72d3bc992fad086879c97fdc8327db9a2324dbc32485dd56ef4655`.
- REA, consumer `ev_d7d0b2f22ddde56d36f675b9ca58f08ed8db56b40d8f0de8e74308ed3de65544`.

## Richieste e commit dei segnalini

La matrice conta 15 JAL al producer `0xC4F70` per
canale 0, dieci a `0xC51A0` per canale 1 e sette a
`0xC5280` per canale esplicito. A `0xC52DC` il
producer accoda CMD 0x3C con lato, slot, delta
firmato e canale a 16 bit. Otto replay verificano
due lati, segni opposti e canali 1 e 513.

`0xCDCBC → 0xD1914` separa la fase di modifica
dall'attesa UI. I primi due canali scrivono
il contatore diretto a `0xD19FC` o `0xD1A74`.
Nel percorso a record, `0xD1A94` aggiunge tipo 3
e `0xD1B10` rimuove un record corrispondente al
canale. Il payload Lua corrente rappresenta
l'esatto delta dei canali diretti e le singole
variazioni a record. Per variazioni da 2 a 64 record nei canali 2–1023,
5G10.757 aggiunge il delta con segno. Per gli altri
casi multipli conserva il canale integrale e la direzione.

I due ingressi di pulizia faccia coperta chiamano
`0xD9730`, che azzera il contatore a `0xD989C`.
Il consumer `0xCDC4C → 0xD11FC` riguarda invece
il cambio di faccia Magia/Trappola.

- REA, producer `ev_2705a68435f203e94a19c987012fa8ce57dd83fc1071d1ffe21aecd29691ba60`.
- REA, consumer `ev_82a148fccd1097374fa137350f68e123c96f6cc092295fdf645ce4c5e80d1361`.
- REA, pulizia `ev_aea52c1f5af9759af12f22009cd6f9551a609046381b270f62c8bac854d5fa3d`.

### Delta dei cambi multipli a record

REA verifica che il CMD 0x3C ripete le operazioni
a record e che il numero di iterazioni della
richiesta non identifica sempre il delta effettivo.
Il broker continua a usare la differenza tra i
conteggi dopo aver verificato lato e seriale
del soggetto.

Il nuovo formato interno `0x98000000` mantiene lato,
seriale e segno nelle posizioni già in uso.
Nei 16 bit bassi usa dieci bit di canale e sei
bit per il valore assoluto meno uno. Il formato
accetta solo canali 2–1023 e magnitudini 2–64.
I formati precedenti rimangono decodificabili.
Fuori da tale intervallo il formato precedente
di cambio multiplo conserva il canale completo.
Il replay C/Lua verifica un aumento e una
diminuzione di due record nel canale 513 e
il rifiuto di tag con canale o magnitudine invalidi.

- REA, percorso a record `ev_12789ad4da7ef502cbbd02e82c2dc79d236b563c88d5161fe1672bc48dd3c6e0`.

### Canale 6800 e delta di due record

REA segue `0xF5FD8` attraverso entrambi i lati e
gli slot 0–4. Il gate `0x48F78` precede la
richiesta `0xF601C → 0xC5280` con delta +2
e canale 6800 nel delay slot. Tre replay, con
gate controllato, verificano il pacchetto da
entrambi i lati e il percorso senza bersagli.
I replay del consumer includono ora il canale
6800 insieme ai canali 2 e 513.

Il formato interno `0x90000000` riserva la
magnitudine due e conserva tutti i 16 bit
del canale. Il test C/Lua verifica +2 e −2
sul canale 6800. Il formato compatto resta
disponibile per magnitudini 3–64 nei canali
2–1023. Gli altri casi multipli conservano
il canale e la direzione.

- REA, chiamanti del canale 6800
  `ev_f821345da36d2a8c92b8555686505d620d19f3766f620c8143d15f414afe4329`.

## Richiesta, estrazione e fine lotto di pescata

La scansione trova 34 JAL al wrapper `0xBEBFC`,
due JAL al costruttore `0xBE2B8` e il tail
jump `0xBEBFC → 0xBE2B8` con delay
`0x24060001`. I cinque siti CMD 0x55 verso
`0xCD700` sono il sottoinsieme già verificato
e agganciato, con hook indipendenti. Il totale
non include gli altri comandi del FIFO.

`0x7CD78` passa quantità 3 nel delay slot.
Sei replay del costruttore comune verificano
due lati e tre livelli di occupazione FIFO.
Quando c'è spazio per due richieste, entrano
due pacchetti da una carta ciascuno.

`0xCDE4C → 0xD4CBC` osserva due esiti
distinti. Il completamento decrementa il residuo
a `0xD4FA4` e libera il comando a `0xD4FE4`.
Lo shortfall libera il comando prima di consumare
tutto il residuo. `0xDFAE4 → 0xDF934` rappresenta
l'estrazione effettiva, prima dell'eventuale append
in Mano.

- REA, costruttore `ev_e2144b025b115c7d2699e9f3289e95fb7cbf95975eccaa8aa15f78998fbbd7bf`.
- REA, richiesta di tre carte `ev_c058335e61d3a3d1cc1032b84a041e2c1f924f3661165800a18df2465b19812f`.
- REA, completamento `ev_0896809cf06ead55b20c60a0fb713d5287d88318cea4f69b71da9b569d19135c`.

## Selezione e risoluzione degli anelli

L'inventario aggiunge undici JAL. I selettori
`0x4E0B8` e `0x4E230` chiamano `0x4AC60`
e coprono l'ammissione in due finestre. Per
`0x49744` si distinguono tre chiamanti. `0x4D200`
fa parte del frame ordinario e il suo ritorno zero
avanza da stadio 6 a 7. Lo stadio 5 può saltare
il resolver. `0x2F84C` gestisce il replay del
mittente e scrive il puntatore in `0x10CE6C`
nel delay slot. `0x9BFEC` sostituisce l'ID del
contesto prima di risolvere la Magia copiata.

Sul percorso remoto, `0x48400 → 0xEFB1C` e
`0xEFB4C → 0xF69F8` cooperano per autenticare
il frame 0x19 con dimensione 26 o 50. La
classificazione resta parziale per le route
differite. Le quattro chiamate a `0x79DC8`
rimangono parziali perché l'emissione Lua
richiede la transizione verificata dei flag
sull'anello precedente.

- REA, selezione `ev_2f31695a7f35dbc4dd8229f250141856f950010082e48799bc01ed8ef409367b`.
- REA, risoluzione `ev_4149dbf38906225d1b9eb9e1ce797bab715429d2765d8b80b678efbb7cc94948`.
- REA, replay `ev_8851cbc583064cca686c774214cb8767a3b5d02c9af526e7d1dab0e7629b7ec3`.
- REA, ricezione `ev_d843fa540f510b661d6564273ff509ea117c1afc2e8611b23cfec5f3a6700205`.

## Commit di Token e registrazione dei materiali

- `0xCCB7C → 0xF7588` osserva la posa Token del
  CMD 0x48. Il delay slot `0x00623821` ricompone
  il seriale confrontato con la carta sul terreno.
  La scansione include questa JAL selezionata del
  notificatore condiviso.
- `0xCDC0C → 0xD203C` è il consumer CMD 0x31.
  L'hook cattura il Token prima della rimozione e
  verifica lo svuotamento dello slot al ritorno.
  Il sito è parziale rispetto alla famiglia di
  rimozione perché le vie alternative richiedono
  una riconciliazione propria.
- `0xCDDCC → 0xCBCB4` osserva la transizione
  1→2 del CMD 0x4D, con pacchetto invariato. Lua
  riceve lato e conteggio dei materiali registrati.
  Questo è il confine di registrazione, antecedente
  all'esito dell'Evocazione.

- REA, posa Token `ev_83d81394009f86204f35d1ec7f961ca90c3d2b9f8e701d62ee371e0c81992b20`.
- REA, rimozione `ev_59ffc8f9174d54c4a1ba5a3a8ac73391817d11846c55c0c993932923088bfe4e`.
- REA, materiali `ev_b52fb354342cc30f26f813bdfb05786945d137857ae0d630a5f4f9e5a1f8815f`.

## Conferma e attivazione di Magie e Trappole

Tre JAL con delay NOP entrano in `0x2FA20` da
`0x48CB8`, `0x4AC1C` e `0xAB1B8`. La conferma
distingue la carta ancora da attivare dalla carta
già attiva tramite il campo a record+8. La richiesta
risultante usa rispettivamente gruppo 0 o gruppo 3.
Queste chiamate restano precursori parziali.

Nel commit del selettore a `0x4E0B8` e `0x4E230`,
il broker usa la profondità e il cursore prima e
dopo la chiamata e verifica l'identità fisica e
la categoria della sorgente. I due simboli di
attivazione sono ora espliciti in entrambe le
righe. Il gruppo 2 rimane distinto.

- REA, conferma `ev_c757201b58d11120a21c3e1c04bbabec3da8412fed7a6c0a439898c57301a40e`.
- REA, chiamanti in `build/evidence/5g10_762/`.

## Scambio, visibilità e mescolamento

| JAL nativa | Destinazione | Evento Lua |
| --- | --- | --- |
| `0xCDCDC` | `0xD09D8` | CONTROL_EXCHANGED, con verifica delle due istanze dopo CMD 0x3E |
| `0xCDEAC` | `0xD6A40` | DECK_GRAVEYARD_EXCHANGED |
| `0xCDE1C` | `0xD6D74` | HAND_VISIBILITY_CHANGED |
| `0xCDBAC` | `0xD6580` | CARD_REVEAL_REQUESTED, semantica di richiesta |
| `0xD6B5C` | `0xEA5B0` | HAND_SHUFFLED |

L'inventario rileva una sola JAL per ingresso. I
quattro ingressi del dispatcher usano delay NOP.
Il mescolamento usa `0x02002021` per passare il
lato. I replay e i test C/Lua verificano i confini
coperti. La richiesta di reveal e il cambio effettivo
di visibilità sono due osservazioni distinte.

- REA, dispatcher `ev_fdc4275bb4009b349a8bbae464e4ef786ebae605752172181b1ee93f8809a6d0`.

## Commit di turno e ingresso nelle fasi

Otto JAL con delay NOP entrano nei consumer di
turno e fase. `0xCD93C → 0xD5974` alimenta
TURN_CHANGED quando il lato cambia e il contatore
avanza. `0xCD92C → 0xD5B54` alimenta
TURN_SKIP_CLEARED al cambio del flag.

Le JAL da `0xCD9BC` a `0xCDA0C` osservano,
nell'ordine, Draw, Standby, Main 1, Battle, Main 2
ed End. Il wrapper richiede la transizione
alla fase attesa con lato stabile. Draw e Standby
controllano anche indice e sottostadio prima
dell'avanzamento. Le notifiche di salto usano
percorsi separati.

- REA, dispatcher `ev_18bcfc2265249f99bda18f7c365b31b0cfadfce89d44b3878d2fd93329e89d85`.

## Provenienza, ammissione e commit del Tributo

Le richieste da terreno e Mano attraversano rispettivamente
`0xC9AC0` e `0xC3350` verso il FIFO `0xCD700`. Il
delay comune `0x304701FF` conserva la chiave a nove bit.
La promozione `0xCE124 → 0xF7650` copia il pacchetto di
otto byte. Il commit osservato da Lua richiede anche il
successivo confine `0xD35D4 → 0xE0650`, con provenienza
associata e rimozione verificata.

Le cinque JAL di provenienza circoscrivono i percorsi
Normal (`0x1DBCC`), Rituale (`0xACBAC`, `0xACBCC`)
e Valkyrion (`0x28504`, `0x28530`). L'attribuzione
riguarda il rilascio del materiale. L'esito
dell'Evocazione ha un contratto separato.

- REA, terreno `ev_b3cceb3d239fdf80df2363c2c256af8672bffa1c46f1dd62ea0a66a0d4c4e48d`.
- REA, Mano `ev_d561a43d795d738bab4c76c81278034c24de8464f30cf558ed29ef7e1f782582`.
- REA, promozione `ev_5793beaf508f36b792c98d5f5be41fd95220aa39650d07540897921e066afb6b`.

## Commit di battaglia e penalità ATK

| Sito | Dato verificato |
| --- | --- |
| `0xCDAFC → 0xCEE7C` | Negazione dell'attacco al commit |
| `0xCDB0C → 0xCEF30` | Trasferimento del partecipante nel record temporaneo |
| `0xCDBCC → 0xCC428` | Ritorno del partecipante, con riconciliazione dell'identità |
| `0xCDB1C → 0xD5D50` | Flag giocatore. Il flag 23 identifica la protezione di battaglia verificata |
| `0xCDC5C → 0xD1568` | Commit CMD 0x36. Gli eventi ATK usano le chiavi 5067, 5646, 5452 o 5245 e il record effettivamente aggiunto |

Tutti i 109 simboli Lua correnti hanno almeno
un collegamento nella matrice. Questo conteggio
misura la riconciliazione del catalogo, mentre
la copertura dei percorsi nativi e la ricerca
di semantiche ancora prive di simbolo restano aperte.

- REA, dispatcher `ev_bfa9df27614e28edb8ebcd3d430997dc875ca24cf1c59e566faddfc8cd5415a9`.

## Tabella completa dei comandi locali

Il dispatcher legge il comando a `0xCD8DC`, lo maschera con
`0xFFF` a `0xCD8E0` e applica il limite esclusivo `0x68`
a `0xCD8E4`. La tabella a `0x10A21C` viene indicizzata
con stride 4 e il salto avviene a `0xCD904` con delay slot
nullo. La voce zero punta a `0xCDF7C`, come il ramo fuori
intervallo, e azzera lo stato del comando. Le altre 103
voci raggiungono 103 JAL distinti. Di questi, 25 erano già
nella matrice e mantengono la categoria originaria.

Tre percorsi aggiuntivi hanno una relazione verificata con
commit già tracciati. CMD `0x32` passa da `0xCDC1C → 0xD28F4`
e piazza in Mano a `0xD2FB8`. CMD `0x46` passa da
`0xCDD5C → 0xD3124`, con rimozione a `0xD35D4` e
piazzamento a `0xD360C`. CMD `0x5A` passa da
`0xCDE9C → 0xD680C`, con uscita dal Cimitero a `0xD69B4`
e rientro nel Deck o Deck Fusione a `0xD69DC`.
Il censimento conserva questi percorsi come parziali.
I 75 siti senza semantica accertata sono la prossima coda
di analisi, a partire dai consumer che scrivono stato di
duello o invocano un secondo dispatcher.

REA in locale, con PSPDEV in sola lettura e rete disattivata,
ha verificato `0xCD800..0xCE090`. Evidenza
`ev_55c37ef25632edca5c912a171aa6944def942c6fe006a1bd37b490b9de1c1c3a`
in `build/evidence/5g10_767/command-dispatch.json`. La verifica
automatica rilegge l'intera tabella dal PRX EU.

## Classificazione dei consumer locali già riproducibili

In 5G10.768 sono stati classificati dodici ingressi già enumerati.
La matrice usa i simboli `EVENT` per le sottoscrizioni G1.
I due casi terminali riportano `on_duel_result` nella colonna
dell'evidenza, dato che usano il callback di ciclo del duello.

| CMD | Consumer | Confine verificato |
| --- | --- | --- |
| `01` | `D583C` | `D5860` invia UI 1. `D5880` attende UI e `D5894` libera il comando. Escluso come produttore di stato di duello. |
| `05` | `D58A4` | `D5904` scrive l'esito. `D5918/D5924` scrivono i motivi per lato. Callback osservato dopo la pubblicazione terminale. |
| `1A` | `CE6A4` | `CE718` imposta lo slot difensore a 5. Il frame raggiunge il publisher di dichiarazione `34870`. |
| `23` | `CCDC4` | `CCE90` azzera i LP. `CCEB4/CCED4` scrivono motivo ed esito. Il ramo busy con motivo diverso da 11 rinvia il commit. |
| `33` | `D3710` | Ramo fase 2 tra Cimitero e bando. Il commit di destinazione usa `D3BFC → E07F8`. |
| `34` | `D0E88` | Il wrapper a `CDC3C` cattura la posizione precedente e quella effettiva. |
| `3D` | `D05EC` | Cambio di controllo singolo. Lo scambio fisico passa dal consumer distinto di CMD `3E`. |
| `42` | `D4534` | `D4630 → D8D2C` crea la relazione. Lua ammette classi 10/11 con operandi visibili e identità fisiche valide. |
| `4E` | `D6AE8` | `D6B5C → EA5B0` mescola la Mano con seed nativo sul lato del pacchetto. |
| `54` | `D5568` | Il consumer mescola il Deck tramite `DF794` dopo la guardia UI. |
| `56` | `D4FFC` | `D5470` rimuove la cima del Deck. `D54A4 → E07F8` piazza. Il mill richiede l'identità attesa nel Cimitero. |
| `57` | `D56EC` | Reinserimento in testa o in coda, dopo rimozione validata a `D5754`. |

REA locale con PSPDEV ha riesaminato `0xD583C..0xD6580`
in `build/evidence/5g10_768/consumers.json`
(`ev_f8f6c1cffb9467b1e770b1b2a54c87f91d63446282f76c1fd0c85842bcff85fd`).
Per gli altri ingressi la classificazione riusa le prove MIPS
già documentate nell'audit delle richieste. CMD `02`
resta sconosciuto. Dopo l'attesa UI chiama `0x48574`
con `a0=10, a1=0`, quindi richiede la verifica del callee.
CMD `2E` resta sconosciuto. Il reveal off-field verificato
appartiene a CMD `2B`.

## Presentazione, attese e statistiche di danno

| CMD | Consumer | Effetto osservato |
| --- | --- | --- |
| `02` | `D5B1C` | La UI 5 deve rispondere pronta prima di `D5B38 → 48574(10,0)`. |
| `06` | `D61FC` | Invia UI `0x3A`, aggiorna la fase del comando e attende. |
| `08` | `D648C` | Invia UI `0x3C` con il lato letto dal pacchetto e attende. |
| `0A` | `D5C98` | Incrementa il contatore di attesa a `0x10D8D0` e libera il comando alla soglia del pacchetto. |
| `13` | `D5FF4` | Invia UI `0x2F` con lato e due halfword e attende. |
| `2F` | `D4058` | Invia UI `0x43` e `0x20`, quindi libera il comando dopo le attese. |
| `5F` | `D6304` | Invia UI `0x3B`, aggiorna la fase del comando e attende. |
| `62` | `D5EE8` | Invia UI `0x42` con lato e parametro del pacchetto e attende. |

`0x48594` scrive la word a `0x10C2AC + 4*indice`.
L'indice 10 identifica un accumulatore di danno aggiornato
da `0xCCFF4` e `0xCD1E0`, usando la stessa quantità
positiva su due rami del consumer LP. La rilettura a
`0xCCFFC` o `0xCD1E8` alimenta il massimo all'indice 9.
CMD `02` azzera la statistica all'indirizzo `0x10C2D4`.
Gli otto ingressi sono esclusi dal perimetro dei trigger di
duello per gli effetti custom.

CMD `2E` resta aperto. Oltre a risolvere la chiave fisica
tramite `0xDEA14` e inviare le operazioni UI, al termine
imposta il bit 20 della word giocatore a
`0x10E608 + lato*0xFAC` quando la fase di duello vale 2.
Il controesempio CMD `2F` esegue le attese senza raggiungere
questo store. Il significato di quel bit richiede i suoi reader.

REA in `build/evidence/5g10_769/` ha tracciato il writer
`0x48574` (`ev_0d166adf9e0161eceda8bfb9e4fc17be2e61004f258aa63d879fd415be4ccd5e`),
i due rami LP (`ev_f40effc96ce96372b8eecd10302423c70890580fdc9249e87eab6cdaf5d36da0`)
e CMD `2E/2F` (`ev_888cfea5ebfe49af840b2827479111074f836daee2b3a9e4721d991aedaf92b0`).

## Predicato 5127 e trasferimenti dalla Mano

REA ha trovato il reader del bit 20. Il predicato
a `0x6BAEC` ritorna zero fuori dalla fase 2. In fase 2
legge il lato dal byte a `a0+2` e ritorna 1 quando
`ext v0,v0,0x14,0x1` a `0x6BB2C` legge il bit a zero.
La riga nativa da `0x101CF4` associa il predicato
all'ID 5127 e il resolver a `0x878F8`.

Il replay di CMD `2E` attraversa il dispatcher e l'ultimo
stadio del consumer. In 16 contrasti, la scrittura a
`0xD402C` avviene soltanto in fase 2 dopo che la UI
risponde pronta. Usa il lato di turno `0x111C60`,
indipendentemente dal lato nel pacchetto. Il predicato
dell'altro lato continua ad ammettere l'effetto. La
risoluzione della chiave e la risposta UI sono controllate
dalla fixture. Il test esegue consumer e predicato originali.

Gli stessi indirizzamento e maschera compaiono anche
a `0xCC828`, `0xD1188`, `0xD71BC` e `0xD753C`.
La scrittura segnala una condizione condivisa da più
azioni, quindi CMD `2E` resta nella coda di classificazione
finché i producer e il ciclo del bit non definiscono
un contratto Lua. L'evidenza REA completa della
disassemblazione locale è
`ev_3b054ff9dea2b80ea3b51afd5610926adb4047658f421edca13c046a9f4312a7`.

| CMD | Consumer | Commit collegati |
| --- | --- | --- |
| `40` | `0xCF91C` | Append in Mano a `0xD0030`. |
| `41` | `0xD0138` | Placement comune a `0xD051C` per arrivo in Mano o Set Magia/Trappola. |
| `4F` | `0xD6E50` | Uscita dalla Mano via `0xD7084`. |
| `50` | `0xD7260` | Uscita dalla Mano via `0xD7474` e Set coperto via `0xD748C`. |

Riproduzione con `python3 tests/test_native_player_action_latch_mips.py`
e `python3 tests/test_native_battle_descriptor_transfer_mips.py`.

## Aggiornamento esplicito del bit 20 e comandi di servizio

`CMD 22 → D5D50` accetta un indice di bit a `packet+2`
e un valore a `packet+4`. Con indice 20, `D5DB0` imposta
e `D5DE0` cancella la condizione letta dal predicato 5127.
Il lato proviene dal bit 15 del pacchetto. Il consumer
`2E` seleziona invece il lato di turno. Quattro replay
attraversano il dispatcher per set e clear di entrambi i
lati, con turno opposto al lato del pacchetto. Verificano
l'altro record, la conservazione dei bit adiacenti e il
risultato del predicato originale. Il callee controllato
è la notifica UI. Il chiamante naturale che cancella
il bit nel ciclo di gioco resta da trovare.

| CMD | Consumer | Motivo dell'esclusione |
| --- | --- | --- |
| `63` | `0xD65B4` | Azzera soltanto il comando attivo nel delay slot del ritorno. |
| `64` | `0xD65C0` | Cerca il tag 99 con parametro corrispondente in una lista ausiliaria a record di 8 byte. I quattro helper in `0xF74D4..0xF7534` leggono indice, record e limite oppure aggiornano l'indice a `0x112808`. |
| `65` | `0xD6658` | Confronta `0x111CB4` con `packet+4`, esegue se coincide la ricerca del CMD 64 e ritira il comando. |
| `67` | `0xD6788` | Invia UI `0x3E`, impacchetta due halfword in a3, attende la risposta UI e ritira il comando. |

REA `ev_9a2d275aa09ba9849901e5f9d223c0590b893e6a3f3081d766826fa2f9f80023`
in `build/evidence/5g10_771/flag-consumers.json`.
Riproduzione `python3 tests/test_native_player_action_latch_mips.py`.

## Presentazione, calcolo preliminare e commit di battaglia

| CMD | Consumer | Classificazione |
| --- | --- | --- |
| `15` | `0xCE2D4` | Invia UI 9 con il lato del pacchetto da `0xCE2F4`, poi UI `0x24` da `0xCE308`. Escluso dal censimento dei commit. |
| `16`, `17` | `0xCEC70`, `0xCE840` | Il wrapper `0x45894` passa `(0,0)` al calcolatore `0x42DFC`. Esclusi come produttori del calcolo definitivo. Il frame allo stadio 4 entra da `0x36024` e passa `(1,0)`. |
| `19` | `0xCE324` | Scrive lati e slot dei combattenti a `0xCE394..0xCE3AC` e prepara il percorso del publisher di dichiarazione. `ATTACK_TARGETED` resta parziale. |
| `3F` | `0xCF23C` | Rimozione da `0xCF7B8` e inserimento da `0xCF800` riusano i commit di movimento già censiti. La notifica `HAND_DISCARD` è emessa a monte dal producer. |
| `48` | `0xCC958` | Il percorso Token scrive il descrittore via `0xCCAD4 → 0xDE6CC`, poi pubblica il seriale a `0xCCB7C`. Il collegamento a `TOKEN_PLACED` copre questo ramo, a monte dell'Evocazione Speciale. |

Due nuovi replay attraversano CMD `15` per entrambi i lati
e verificano le due notifiche UI e il rilascio del comando.
I replay di CMD `16/17` intercettano il calcolatore per
confrontare gli argomenti e coprono anche l'attesa nel
secondo comando. CMD `1B` resta da classificare come
produttore di eventi. Il writer `0xE7400` è condiviso
con CMD `20`, quindi chiamarlo non implica negazione
dell'attacco. I consumer `1C..1F` restano aperti.

REA `ev_6ad30868e65f468008bcaccbf1564d0e5e1ae7917a762cea7064be13f624f2a7`
in `build/evidence/5g10_772/battle.json`.
Riproduzione `python3 tests/test_native_battle_damage_completion_mips.py`.

## Due eventi senza equivalente Lua verificato

| CMD | Producer | Commit |
| --- | --- | --- |
| `26` | Dieci JAL diretti a `0xBD2B0`. La routine limita il valore superiore a 65535 e usa il salto a `0xBD2E0 → 0xCD700`. | Il dispatcher a `0xCDB5C → 0xCD510` aspetta la UI. `0xCD5C0` assegna i LP del lato del pacchetto da una halfword assoluta. |
| `27` | Il record nativo di ID 4064 contiene il resolver `0x7AEF0`, che accoda a `0x7AF1C → 0xCD700`. | `0xCDB6C → 0xCD678` cerca il destinatario nei due record da 20 byte a `0x10C63C` e `0x10C650`. `0xCD6C8` azzera il primo importo corrispondente e ritira il comando. |

L'assegnazione assoluta attraversa un commit distinto
da CMD `24/25`. Sedici replay controllano entrambi i lati,
valore zero, incremento, riduzione, assegnazione invariata
e assenza di scritture negli stadi che attendono la UI.
Il replay di CMD `27` controlla entrambi i destinatari,
l'ordine dei record e la conservazione dei LP. Le prove
dei producer controllano i pacchetti in ingresso alla FIFO.

La matrice conta **due semantiche native mancanti** su 14
siti. Il primo contratto candidato è un commit con lato,
LP prima e dopo, e consegna soltanto su variazione.
Il secondo osserva il passaggio da importo positivo a
zero nel record pendente, con destinatario e importo
precedente. La stabilità dei payload attraverso G1
e il timing dell'ammissione richiedono ancora verifica.

REA consumer
`ev_93cbec86bd7dd8833796ae696dce190a73d577afd3922aa3f40d814620af2216`
in `build/evidence/5g10_773/lp.json`. I producer sono
nel disassemblato REA della 5G10.770. Riproduzione con
`python3 tests/test_native_absolute_lp_command_mips.py`.

## Annullamento del danno pendente esposto a Lua

`EVENT.BATTLE_DAMAGE_CANCELLED` espone `event.player` e
`event.amount`, rispettivamente destinatario e importo
precedente del record pendente. L'hook opzionale verifica
la JAL rilocata `0xCDB6C → 0xCD678` e il delay NOP
a `0xCDB70`. Con CMD `27` attivo acquisisce il primo
record destinato al lato del pacchetto, chiama il
consumer originale una volta e pubblica soltanto se
il record è stato azzerato e il comando ritirato.
L'importo deve rientrare tra 1 e 65535. L'evento usa
il codice logico `0x6E`, wire G1 `0x3F` e tag
`0xD1000000`, senza soggetto carta.

REA `ev_99daf3525a2bbfc4b71ce337ec15c6cb94b4f164996b2166a1c4b1ff7ef7d53d`
in `build/evidence/5g10_774/dispatch.json`. Il replay MIPS
verifica il commit originale. Il test host verifica
il rifiuto dell’installazione con il delay slot errato
o con indirizzi fuori segmento sul processo host, il payload consegnato a due
osservatori G1, il record già a zero e il comando
errato. Il percorso resta parziale per i limiti del
payload e la consegna nel gioco non osservata.

CMD `26` rimane il solo evento mancante accertato,
distribuito su 12 siti. Per conservare lato e due
valori LP a 16 bit, oltre al tag, serve un formato
che superi la word G1 corrente o che sfrutti un altro
campo nativo senza perdere l'identità dell'osservatore.

## Assegnazione assoluta dei LP esposta a Lua

`EVENT.LP_ASSIGNED` fornisce `event.player`,
`event.previous_lp` ed `event.lp`. L'hook a
`0xCDB5C → 0xCD510` verifica la JAL relocata e il delay
NOP. Osserva CMD `26` attivo allo stadio 1. Chiama
una volta il consumer originale e pubblica quando
viene ritirato il comando e il valore LP coincide
con il pacchetto, se differisce dallo snapshot iniziale.

Il percorso G1 trasporta il tag `0xD3000000` e un token
a 24 bit nella word esistente. Il codice logico è
`0x6F` e quello nativo è `0x3F`. Il token identifica
uno snapshot condiviso dagli osservatori dello stesso
commit, con LP precedente a 32 bit, LP assegnato a
16 bit e lato. Il record è immutabile a prescindere
dall'ordine delle callback. Il plugin copia gli scalari
nello snapshot Lua sul thread della callback.
La tabella cresce su heap, viene liberata quando si
abbandona il modulo di duello e non riemette token.
Un token scaduto, un fallimento di allocazione o
l'esaurimento del namespace non producono una callback.
I record restano allocati fino al rilascio del modulo,
perché ammissione e promozione possono differire nel tempo.

REA ha verificato l'ingresso di ammissione
`0x65AE0`, in particolare la copia del payload completo
a `0x65B14` e l'uso del seriale dell'osservatore a
`0x65BC0`. Evidenza
`ev_242d0c78a271d34dcd663d09bf4a0322675f7b1c05e7bf7f525a6abe026e40b7`
in `build/evidence/5g10_775/admission.json`.
Il test host porta `65535 → 0` a due osservatori,
controlla l'attesa e il valore invariato, verifica
l'integrità di un token dopo 40 inserimenti e il rifiuto
del token dopo il rilascio. I replay MIPS verificano
separatamente i consumer LP e la promozione G1.

## Permutazione dei mostri coperti e comandi di presentazione

Il producer `0xC46BC` rimuove dalla maschera gli slot vuoti,
scoperti o fuori posizione di difesa. A `0xC477C` accoda
CMD `49` con lato, seed in due halfword e maschera a
`packet+6`. Il consumer `0xCDD8C → 0xCBECC` conta
gli slot 0–4 e richiede almeno due bit. In fase zero
esegue il generatore nativo `0x478B8`, usa copie
da 20 byte a `0xCC06C/0xCC0C0` e rimappa le relazioni
tramite `0xD9994`. La notifica `0xCC164` avviene
dopo tutte le copie e le richieste di rimappatura.
Le chiamate successive attendono la UI senza ripetere
la permutazione.

Il replay controlla entrambi i lati, due copie con lo
stesso ID e seriali diversi, maschera sparsa, semi per
scambio e ordine invariato, slot singolo e tick busy.
Le copie e il calcolo del seed usano il consumer
originale. Le chiamate di rimappatura e UI sono
controllate. La transizione riguarda l'ordine degli
slot sul terreno e non genera un cambio di controllo.
Manca un evento Lua equivalente. Il contratto candidato
espone il lato e gli slot coinvolti, senza rivelare
ID o seriali dei mostri coperti.

CMD `4C` è parziale. Il suo ramo già riprodotto rilascia
a `0xCBC5C` gli argomenti del CMD `2D` di ritorno dal
buffer di battaglia. CMD `4A` legge una chiave fisica
per UI `0x28`. CMD `4B` copia un descrittore nella
lista ausiliaria per UI `0x2B`. CMD `60` emette le UI
`0x40` e 8, CMD `61` emette UI `0x45`.
Questi quattro ingressi sono esclusi dal censimento
dei commit di gioco.

REA `ev_86c8ea53340ff3dc46f9617b7a232cad91058c5dbdc840030d2d2bb13da0c629`
in `build/evidence/5g10_776/zone-commands.json`.
Il producer e il generatore sono visibili anche nella
disassemblazione REA 5G10.770. Riproduzione con
`python3 tests/test_native_field_shuffle_mips.py`.

## Mescolamento sul terreno esposto a Lua

`EVENT.FIELD_MONSTERS_SHUFFLED` espone `event.player`
e `event.slot_mask`. I bit 0–4 corrispondono agli
slot mostro 0–4 di quel lato. Il payload non include
descrittori, ID, seriali, permutazione o seed. L'evento
indica il commit dell'operazione, anche quando il seed
produce una permutazione identità.

L'hook opzionale verifica la JAL rilocata `0xCC164 → 0xF7588`
e il delay NOP a `0xCC168`, dopo le copie e le chiamate
di rimappatura. Il codice UI è `0x27`, con lato e
maschera coincidenti con CMD `0x49` attivo allo stadio
zero. La maschera deve contenere almeno due slot validi.
L'hook conserva la chiamata UI e pubblica con ID logico
`0x70`, wire G1 `0x3F` e tag `0xD4000000`.

REA `ev_a8707287f49cfd78bd1a88d82b7fb6cb4a826d912638a05f3259fb76c6a817b1`
in `build/evidence/5g10_777/commit.json`.
Il replay MIPS verifica lato, maschera e argomento finale
al confine nativo. Il test host verifica due osservatori
Lua, l'assenza di oggetti carta e i negativi per stadio,
maschera e comando diversi. PPSSPP escluso.

## Riordino nel Cimitero e tra le carte bandite

CMD `28` passa da `0xCDB7C → 0xD1BB8` e CMD `29`
da `0xCDB8C → 0xD1D80`. I producer con chiave fisica
sopra la coda sono `0x4ADE4` e `0xC45E8`.
In stadio zero, i due consumer raggiungono
`0xE91C0` per zona 14 (Cimitero) e `0xE92B4` per
zona 15 (bando). Il primo sposta il descrittore in
coda alla zona. Il secondo sposta anche il metadato
parallelo. Il conteggio resta invariato. Il ramo
CMD `29` dopo la selezione di 6550 è già riprodotto
dalla FIFO originale per più ranghi.

I dodici replay di CMD `28` attraversano il dispatcher,
le due zone e i due lati con chiave prima, ultima o
assente. L'ultima chiave evita il riordino. Una chiave
assente può emettere UI `0x16` senza mutare l'array.
Perciò un trigger Lua deve osservare la variazione
dell'indice fisico. Il destinatario, la zona e gli
indici prima e dopo sono sufficienti. Un ID coperto
non è necessario al contratto. Otto siti rappresentano
questa semantica mancante nel catalogo corrente.

CMD `39` chiude il wait dell'effetto nativo in fase 100
e CMD `58` emette la UI `0x15` e attende il completamento.
Entrambi sono esclusi. CMD `3A` resta aperto. Il writer
del record a `+12` serve sia assegnazioni di valori
eterogenei sia accumuli. Nel percorso Criosfinge verificato
i due byte contano i ritorni in Mano per lato, ma gli altri
producer non si possono interpretare con lo stesso schema.

REA riordino
`ev_dbfe52f656fe594606f6195accfa68a6ceec7f1588ae40784bb607c146502f83`
e record
`ev_2335387ef4d90ce8e4693dd0fb566fd16678336d7a4543f6aa743a65c2e3826c`
in `build/evidence/5g10_778/`.
Riproduzione `python3 tests/test_native_g1_command29_consumer_mips.py`
e `python3 tests/test_native_g1_command29_fifo_selection_mips.py`.

## Riordino di zona esposto a Lua

`EVENT.SOURCE_ZONE_REORDERED` espone `event.player`,
`event.source_zone` (14 o 15), `event.previous_index`
ed `event.index`. Gli indici partono da zero. Il
payload G1 usa ID logico `0x71`, wire `0x3F` e tag
`0xD5000000`. La chiave fisica è utilizzata dal
controllo nativo del plugin e rimane fuori dal payload.

Gli hook opzionali su `0xCDB7C → 0xD1BB8` e
`0xCDB8C → 0xD1D80` verificano le JAL rilocate e
i due delay NOP. In stadio zero, con comando attivo,
lo snapshot cattura il descrittore cercato dalla
chiave. Dopo l'unica chiamata al consumer originale,
la consegna richiede transizione a stadio uno,
conteggio invariato, descrittore in coda e uscita
dall'indice precedente. Chiave assente, ultima
posizione e tick successivi non producono l'evento.

REA `ev_d6900d39a71f3efa6121cc7523e4e29e43004f57c42aba9e80b133e95460e566`.
Verifica con `tests/test_native_g1_command29_consumer_mips.py`,
`tests/test_native_g1_command29_fifo_selection_mips.py`
e `tests/test_multi_effect_runtime.py`. Il test Lua
attraversa due osservatori per ciascuna zona con
due copie dello stesso ID. PPSSPP escluso.

## Inversione dei due Deck

Il producer `0xC0658` inoltra CMD `59` con tail jump
da `0xC0664`. Il consumer `0xCDE8C → 0xD5670` opera
allo stadio zero. `0xD5698 → 0xD7F84` imposta o
cancella il bit 2 di `0x110444` in base a `packet+2`.
I due JAL `0xD56A0/0xD56A8` chiamano `0xDFE38`
per i lati 0 e 1. La funzione scambia coppie simmetriche
nella zona Deck da `player+0x3A0`, conservando il
conteggio a `player+0x10`. Le due notifiche UI seguono
l'intera operazione.

Il replay esegue producer, dispatcher, inversione e
setter originali. Copre fasci da 0, 1, 2 e 5 carte,
entrambi i valori del bit e lo stadio non ammesso.
Lo stesso comando ripetuto a parità di bit inverte
di nuovo gli array. Il futuro evento deve quindi
osservare il commit, senza dipendere da un cambio
del flag. Il payload può riportare entrambi i conteggi
e il valore del flag senza seriali o ordine del Deck.

CMD `07` inoltra UI `0x3B` e gestisce l'attesa.
CMD `2C` inoltra UI `0x33/34` e aggiorna solo
lo stato del comando. Entrambi sono esclusi.
La matrice registra una semantica mancante su quattro
siti, con 26 consumer ancora da classificare.

Evidenze REA in `build/evidence/5g10_780/`.
Consumer `ev_0aeebd8bd015626c2507f56d0cf75b5228470058e26c7ad05a8e421aa226f52e`.
Inversione `ev_02d4e7631f4844ff7fed9c98adf68b17e930965251b22bd49ac37d0003c6e91a`.
Riproduzione con `python3 tests/test_native_deck_reverse_mips.py`.

## Inversione dei Deck esposta a Lua

`EVENT.DECKS_REVERSED` consegna una notifica globale
dopo CMD `59`. `event.deck_counts[1]` e
`event.deck_counts[2]` corrispondono ai lati nativi
0 e 1. `event.reverse_flag` è il valore booleano del
bit 2 globale al commit. Il payload conserva i conteggi
dei due Deck e il flag, senza identità di carta.

Il wrapper opzionale verifica JAL rilocata
`0xCDE8C → 0xD5670` e delay NOP. Chiama il
consumer una volta e pubblica con comando ritirato,
conteggi invariati e flag coerente. L'operazione
può produrre un evento anche con Deck di zero o una
carta e quando il bit aveva già il valore richiesto.
Il trasporto usa ID logico `0x72`, wire G1 `0x3F`
e tag `0xD6000000`.

REA `ev_318f90c55643ccbefd7fa9beda5d24ef16c7d1e32af4badb2ed97986095190dc`
in `build/evidence/5g10_781/dispatch.json`.
Il test host controlla due osservatori, flag impostato
e cancellato, due comandi con lo stesso flag e
mancata consegna negli stadi che non committano.

## Sostituzione dell'ID sullo stesso descrittore

CMD `44` entra a `0xCDD3C → 0xD487C`. Il ramo
positivo a `0xD49A4` risolve il descrittore esistente
a `0xD49B8 → 0xD761C`. Lo store a `0xD49D8`
sostituisce i 13 bit dell'ID e conserva gli altri
bit del descrittore. A `0xD4A40` la stessa sostituzione
aggiorna la voce a `0x110458 + chiave*4`. Il ramo
di costruzione dopo `0xD4A44` è distinto. Le
sottoscrizioni esistenti di arrivo coprono alcune
destinazioni di quel ramo.

Otto replay attraversano il dispatcher per i due lati,
chiavi 258 e 511, ID uguale o valore diverso. Verificano
che i campi del descrittore oltre l'ID e la seconda copia
restino intatti e che la tabella fisica riceva l'ID
richiesto. Il confronto verifica la sostituzione del
record, con predicato di presenza controllato. Un ID
uguale conferma che il solo store non prova una variazione.

La semantica di cambio ID della stessa istanza rimane
mancante nel catalogo. Il producer a `0x46DEC` è un
controesempio alla classificazione per solo opcode:
prepara CMD `44` dopo aver azzerato l'ID nel proprio
record a `0x46DB0`. La provenienza del ramo che cambia
l'ID di un'istanza già presente resta da verificare nei
caller. Il futuro payload non deve esporre ID coperti.

REA `ev_1588710f40751bcc77e234a79594162d77d97b8e72fcf27f3750fef171e5ecf6`
in `build/evidence/5g10_782/field-transform.json`.
Riproduzione con `python3 tests/test_native_after_st_place_mips.py`.

## Controprova del producer CMD 44 durante lo scenario

Le chiamate `0x45FD0` e `0x46084` entrano nella
routine `0x46CA8`, che inizializza i LP, legge
lo scenario e scorre gli slot dei due giocatori.
Quando trova un descrittore, lo store a `0x46DB0`
ne azzera l'ID. Il JAL `0x46DEC → 0xCD700`
accoda CMD `44` con l'ID salvato dalla lettura
precedente, più lato, slot e orientamento.

Quattro replay attraversano questo producer per
entrambi i lati e gli slot 5 e 9. Il parser dello
scenario e l'ingresso FIFO sono controllati. Dopo
la cattura del pacchetto, il dispatcher esegue il
consumer originale con la query di occupazione
derivata dal descrittore già azzerato. Il percorso
raggiunge il setter di costruzione `0xD4BB0`
e ripristina l'ID nel terreno. Il ramo di sostituzione
`0xD49D8` resta fuori da questi quattro casi.
La matrice esclude questo producer dalla semantica
del cambio ID. La prova del consumer con pacchetto
controllato resta valida e la provenienza di un
cambio ID in duello rimane da dimostrare.

REA `ev_7dfe0b3939a0006b22565276b37ec1cf2f8f4db0f7cb1a79c3ad54bf987bc1f8`
in `build/evidence/5g10_783/scenario-rebuild.json`.
Riproduzione con `python3 tests/test_native_cmd44_rebuild_mips.py`.

## Risultati di moneta e dado

Il frame chiama `0x2D3BC` da `0x2DA94` per la moneta.
Allo stadio zero, ogni iterazione chiama il generatore
`0x478B8(2)`. Il risultato in ordine di estrazione
è accumulato a sinistra nella halfword a `0x111D1C`.
La halfword a `0x111D1E` conta gli esiti uguali a
quello richiesto. `0x2D4B4` accoda CMD `5C` con
lato, parametro di presentazione, conteggio, esito
richiesto e bit degli esiti.

Il ramo dado `0x2DAA4 → 0x2D63C` chiama
`0x478B8(6)`, aggiunge 1 e salva l'esito a
`0x111D1C + 2*i`. Il JAL `0x2D6E0` accoda un
CMD `5D` per ciascun lancio con valore da 1 a 6.

I consumer a `0xD6070` e `0xD6154` inoltrano
gli esiti già presenti nel pacchetto tramite UI
`0x37` e `0x38`. All'ingresso avanzano il seed
una volta senza sostituire i risultati. I tick
busy e di ritiro non avanzano il seed. Sedici
replay controllano entrambi i lati, due seed,
richieste singole e multiple, halfword memorizzate,
pacchetti e argomenti UI. Il test esegue producer,
generatore e consumer originali. La FIFO e la UI
sono controllate.

Le due semantiche mancano in Lua su sei siti.
Il risultato di moneta richiede un contratto di
lotto e una verifica del limite per la halfword
degli esiti. Il dado emette un risultato per pacchetto.
Il commit dell'esito va distinto dalla fine della UI.

REA producer
`ev_b9c4646e446b523038ba148e4bfc9529b01057e18518c060a40b05d35c45577f`
e chiamanti
`ev_9cd85f74bc6915149e6c6a955fe88001bfa6943a6a61bdeb5c5331e87ca813f3`
in `build/evidence/5g10_784/`.
Riproduzione `python3 tests/test_native_random_commands_mips.py`.

## Esiti casuali esposti a Lua

`EVENT.COINS_TOSSED` porta `event.player`,
`event.requested_result` (0 o 1) e `event.results`
con gli esiti 0/1 nell'ordine di estrazione.
`EVENT.DIE_ROLLED` espone `event.player` e
`event.result` da 1 a 6 per pacchetto. Il limite
del lotto Lua è 16 monete, pari alla halfword del
protocollo. Un numero maggiore viene rifiutato dal
broker per evitare sequenze troncate. Il limite dei
caller naturali resta da accertare.

Gli hook opzionali su `0xCDEBC → 0xD6070` e
`0xCDECC → 0xD6154` verificano JAL rilocate e delay NOP.
Copiano il pacchetto prima del consumer e consegnano
quando il comando passa da stadio zero a uno.
I tick di attesa non ripetono la consegna. G1 usa
wire `0x3F`, ID logici `0x73/0x74` e tag
`0xD7000000/0xD8000000`.

REA `ev_768086943eb265fbc1c5db779fbf48e42251e60b4a66bf58c6d139a34ff22d80`
in `build/evidence/5g10_785/dispatch.json`.
Il replay MIPS include 20 contrasti con lotti da 16.
Il test host controlla due osservatori, ordine di tre
monete, dado a 6, tick ripetuto e payload errati.

## Reveal di una singola carta in Mano

`0xC0504` accoda dal tail jump `0xC0520` CMD
`51` con lato e chiave. Il consumer a
`0xCDE0C → 0xD6C8C` risolve l'indice corrente
tramite `0xDF088`. In stadio 1 con chiave trovata,
`0xD6D04` inoltra UI `0x11` con lato e indice.
Il consumer imposta anche il bit 2 della word a
`0x10E608 + lato*0xFAC`. Il percorso di cleanup
`0xBD06C–0xBD080` legge il bit e può richiedere
mescolamento Mano via `0xC0628`. La permutazione di
CMD `4E` lo cancella a `0xD6BB0`.

Sei replay attraversano producer, dispatcher e
lookup originali. Verificano entrambi i lati,
le chiavi 258/511 di due copie omonime, la chiave
assente e i tick di attesa. Il consumer conserva
array e conteggi. Il caso assente avanza lo stadio
senza inoltrare UI o impostare il bit.
Il reveal individuale è distinto dalla visibilità
dell'intera Mano di CMD `52`. Da 5G10.787 Lua riceve
`EVENT.HAND_CARD_REVEAL_REQUESTED` con `event.player` e
`event.source_zone = 11`. Chiave, indice e ID restano privati.
Il patch opzionale verifica il JAL rilocato da `0xD6D04` a
`0xF7588` e il delay slot `0x00003821` (azzera `a3`).
La funzione originale riceve tutti gli argomenti ed è chiamata
anche quando il filtro del plugin esclude la pubblicazione.
REA `ev_73c5d02813e2c80b200f1f8cb5b7787bd79497b14d2dc02da113d2865bf57636`.

CMD `2A` resta aperto. Il producer `0xC0B88`
può scrivere la word di stato già prima di accodare
il pacchetto. Il consumer `0xD5E0C` la aggiorna per
coordinate e non porta un seriale di sorgente. Un
osservatore di puro commit nel consumer perderebbe
il cambiamento locale e confonderebbe bit con
semantiche diverse.

REA `ev_b06fcd95b8b4063cc4b73945eee541b167d61bf41e934657758683e101c3adfe`
in `build/evidence/5g10_786/hand-visibility.json`.
Riproduzione `python3 tests/test_native_hand_card_reveal_mips.py`.

## 5G10.788 — Controprova del secondo candidato CMD 44

Nella sezione .text EU, la scansione di tutti i 222 J/JAL a
`0xCD700` cerca gli immediati `0x44/0x8044` entro le 24
istruzioni precedenti e nel delay slot. Restituisce
`0x46DEC` e `0x46E20`. REA conferma che il secondo
riassegna `a0` da `ori v0,v0,0x3A` a `0x46E10`,
seguito da `andi a0,v0,0xFFFF` a `0x46E14`.
Il primo usa l'OR effettivo con `0x44` a `0x46DC4`,
dopo l'azzeramento dell'ID a `0x46DB0`.
L'unico J/JAL diretto a `0xD487C` è il dispatcher
`0xCDD3C`. La scansione è limitata agli immediati vicini.
Comandi dinamici, ingressi indiretti o pacchetti ricevuti
rimangono aperti. Il conteggio della copertura resta invariato.

REA `ev_12e198d4f899c379a6d75243ff55b69470ed711683373b52bbe25a9d374fe935`
in `build/evidence/5g10_788/cmd44-producer.json`.
Riproduzione con `python3 tests/test_native_cmd44_rebuild_mips.py`.

Il percorso alternativo `0xCD7D8` ha due ingressi diretti.
A `0x481A0` il loop copia quattro halfword dal puntatore
restituito da `0xF74D4`. La prima, caricata nel delay
slot `0x481A4`, è il comando intero ricevuto. A
`0xF6ABC` un tail jump inoltra gli argomenti e non ha
caller diretti nella .text. Il percorso `0xF03E8 → 0xCD870`
invece legge quattro halfword da `0x10C6D2`, le scrive
a `0x10C9D4` e passa il puntatore a `0xF7468`.
Questi ingressi ammettono argomenti dinamici. L'evidenza
non attribuisce loro un pacchetto naturale CMD 44 con
slot già occupato.

REA `ev_0f9304e4139f5e7977f7e73a0341d96f49b538420dd0d77e9ea848c4841f742b`,
`ev_53993fc292f1984d6f23985cff7d791d8c323a43ab88115453cea8034d319fbf`,
`ev_902dd8adf89a8d27c61ba3fc5a24be6f479ec0f84a67114f41e735fd6a154e39`
e `ev_cf06958ae4a497688a31d54c3a7512a00ead4d15805e1ba559bf76d63a13b9d2`.

Nel dispatcher del buffer `0x10C6D2`, i JAL a
`0xF7650` da `0xF037C` e `0xF03B0` leggono il
buffer (`a1`) e copiano rispettivamente 48 e 24 byte in
un'altra area (`a0`). Sono lettori, come il ramo a
`0xF03CC`. REA
`ev_30446e8c51d686e183a5fa178359ab1187e7ff7fe70d602b9657792a75ad64db`.

## 5G10.789 — Riscrittura CMD 44 attraverso la ricezione

Quattro replay consegnano un frame controllato di otto byte a
`0x48178`, su entrambi i lati con ID uguale o differente.
Il loop originale lo passa a `0xCD7D8`, dove `0xCD7FC`
scrive il primo halfword e `0xCD864` incrementa il conteggio.
Un secondo passaggio con ricezione vuota lascia un solo
pacchetto nella coda. La pompa originale `0xCE07C` lo
promuove e il dispatcher raggiunge i commit `0xD49D8` e
`0xD4A40`. Il ramo di costruzione `0xD4BB0` rimane fuori
dal replay. Il nuovo ID coincide sia nel descrittore sia
nella voce associata alla chiave fisica.

REA `ev_3a12875add15dbb932bfb26bf89df358d05037ba7981565166dd660f7160477c`
verifica anche che `0xD48B0/0xD48B4` separano i byte
della coordinata, che `0xD48C0–0xD48D8` li normalizza
per il campo e che da `0xD4978` i predicati di esistenza
sono distinti per zona. Il replay prova che la ricezione
può consegnare una riscrittura effettiva. Il trasporto
esterno è controllato e l'origine naturale del frame
resta aperta. I siti di trasporto generico non duplicano
il record del ramo di riscrittura nella matrice.

Riproduzione con `python3 tests/test_native_cmd44_rebuild_mips.py`.

## 5G10.790 — Cambio ID sul terreno in Lua

`EVENT.FIELD_CARD_ID_CHANGED` (`0x76`) osserva una
sostituzione dell'ID sul terreno. L'hook opzionale verifica
il JAL rilocato `0xCDD3C → 0xD487C` e il delay slot NOP.
Esegue il consumer originale una volta. Richiede CMD `0x44`
attivo, coordinata normalizzata 0–10, ID precedente e
richiesto non nulli e diversi, word del descrittore invariata
oltre i 13 bit dell'ID e voce della mappa fisica concordante.
La costruzione da slot vuoto, l'assegnazione idempotente
e il cambio senza mappa concordante non pubblicano il trigger.

Il G1 trasporta il tag `0xDA000000 | slot<<1 | lato`.
Lua espone `event.player` (0/1) ed `event.position` (0–10).
ID e seriale restano privati. Il sito `0xD49B8` resta parziale
per le coordinate fuori campo e per l'origine naturale dei
frame ricevuti. REA
`ev_1f0a082260aec6b2079b2da4317c202e5a49e13ac3c777973f9ab3e6b166dc8e`
in `build/evidence/5g10_790/dispatch.json`.

Verifiche con `python3 tests/test_multi_effect_runtime.py`,
`python3 tests/test_native_cmd44_rebuild_mips.py` e
`python3 tests/test_native_after_st_place_mips.py`.

## 5G10.791 — Cambio ID fuori campo e record virtuali

Il CMD `0x44` raggiunge il commit di riscrittura in Mano
(11), Fusion Deck (12), Deck (13), Cimitero (14) e
bandite (15). Per la Mano `0xD499C → 0xD77A8` legge l'ID
dell'elemento. Per le zone 12–15 la chiamata
`0xD4984 → 0x478E8` legge il conteggio della zona. Il
lookup `0xD761C` legge l'array all'indice del byte alto
della coordinata. Venti replay eseguono questi lookup
originali e i commit su entrambi i lati con ID uguale o
diverso, preservando il conteggio, il descrittore adiacente
e i bit non-ID. Il plugin inoltre limita l'indice al
conteggio attivo e il conteggio alla capacità del blocco.

`EVENT.OFF_FIELD_CARD_ID_CHANGED` (`0x77`) usa lo stesso
hook sul dispatcher e il wire G1 `0x3F` con tag
`0xDB000000 | zona<<1 | lato`. Lua riceve
`event.player` e `event.source_zone`. Indice, ID e
chiave fisica restano privati in tutte e cinque le zone.

Quattro replay aggiuntivi con byte basso 7 e byte alto 4
raggiungono il fallback `0xD7728`. Con somma almeno 11
il lookup può usare `0x10C664` o `0x10C678`. La scelta
dipende dal confronto con lato e slot dell'attaccante
memorizzati a `0x10C5A0` e `0x10C5BC`. Questi
record virtuali possono subire una riscrittura distinta.
Restano fuori dai due contratti Lua già esposti.

REA `ev_0d8139c50cf24e5a53ab3baba42cc3bd740677dfaecbe5eeb29fef8ecbc49f99`,
`ev_d0cec75ccdd280833ef68abbbe2344fefd849e8ead53a51810048828a2456b46`
e `ev_d22a8812570266051705e72d160bbe4749a1acf334a94e7ae7495ec463f7f49f`.
Riproduzione con `python3 tests/test_native_cmd44_rebuild_mips.py`
e `python3 tests/test_multi_effect_runtime.py`.

## 5G10.792 — Cambio ID nei buffer di battaglia

`EVENT.BATTLE_BUFFER_CARD_ID_CHANGED` (`0x78`) osserva
la riscrittura da un ID non nullo a un altro nei record
virtuali del CMD `0x44`. Con byte basso inferiore a 11
e somma dei due byte almeno 11, `0xD7728` esce dal lookup
degli slot. Se lato e byte basso coincidono con
`0x10C5A0` e `0x10C5BC`, `0xD775C` sceglie
`0x10C664`. In entrambi i casi di mancata coincidenza,
`0xD7764` sceglie `0x10C678`.

L'hook del dispatcher conserva gli stessi controlli sui
13 bit dell'ID, sugli altri bit del descrittore e sulla
mappa del seriale. Il G1 usa il tag `0xDC000000` con
lato della richiesta nel bit 0 e scelta del buffer nel
bit 1. Lua riceve `event.request_player` e
`event.buffer` con valore `"attacker"` o `"defender"`.
Il lato deriva dal pacchetto. Il fallback può puntare
al secondo buffer anche quando il lato del pacchetto
coincide con quello dell'attaccante.

I sei replay originali percorrono entrambi i lati,
il match esatto, il lato diverso e lo slot diverso.
Due replay aggiuntivi con ID richiesto zero confermano
che i due store azzerano i campi ID e lasciano gli altri
bit del descrittore e della mappa. Il motore in quel ramo
non chiama il percorso generico di rimozione `0xE0650`.
Il significato della cancellazione e la sua provenienza
restano da accertare prima di esporla come evento.

REA `ev_557feb7a7e8f130b210b46e00a72b40fb876d6aa6e08b28181d63aae1304d48f`
in `build/evidence/5g10_792/buffer.json`.
Riproduzione con `python3 tests/test_native_cmd44_rebuild_mips.py`
e `python3 tests/test_multi_effect_runtime.py`.

## 5G10.793 — Azzeramento dell'ID del descrittore

`EVENT.CARD_DESCRIPTOR_ID_CLEARED` (`0x79`) osserva il
passaggio da ID non nullo a zero nel ramo di riscrittura
del CMD `0x44`. Il JAL a `0xD49B8` risolve il descrittore.
Lo store a `0xD49D8` conserva i tre bit superiori del
primo halfword. Lo store a `0xD4A40` applica la stessa
maschera alla voce indicizzata dalla chiave fisica.
L'hook verifica che il descrittore e la mappa concordino
prima e dopo l'azzeramento. Chiamate ripetute con ID già
zero e record fuori dal conteggio attivo non pubblicano.

Lua riceve `event.request_player` più un campo a seconda
del record: `event.position` per il terreno,
`event.source_zone` per le cinque zone contate oppure
`event.buffer` per i due record virtuali. ID, seriale e
indice fuori campo restano privati. Il wire G1 usa
`0xDD000000 | posizione_codificata<<1 | lato`, con
coordinate 0–10, zone 11–15 e buffer 16–17. Il percorso
non implica spostamento o distruzione.

I replay dell'ID zero coprono 2 slot di terreno,
10 casi fuori campo e 6 casi di buffer. La posizione
di commit di `0xD49B8` passa a completa nel perimetro di
record attivi documentato. Il consumer generale
`0xCDD3C` resta parziale per i suoi rami di costruzione
e la provenienza dei frame naturali resta aperta.

REA `ev_12a1079a004a5b89a6df39650af0bdc57fb00e389ef3910df6d621ac756c5fe0`
in `build/evidence/5g10_793/zero.json`.
Riproduzione con `python3 tests/test_native_cmd44_rebuild_mips.py`
e `python3 tests/test_multi_effect_runtime.py`.

Il primo consumer ancora sconosciuto, CMD locale `0x09` a
`0xCD98C → 0xD5CCC`, legge indice e valore da
`0x10D0C2/0x10D0C4`. Imposta o cancella il bit scelto
della word `0x110444` a `0xD5D08/0xD5D24`,
invia UI `0x24` a `0xD5D34` e azzera il latch
attivo a `0xD5D40`. La semantica dei singoli bit
richiede il confronto dei producer e dei lettori
prima di definire un trigger.
REA `ev_01f681e942994f2133ac278a3e3e288f77769a8a5e510206903ae626bf22e5b2`.

## 5G10.794 — Flag di battaglia del CMD locale 09

I quattro JAL a `0xC0A94` passano bit e valore
`(1,1)` da `0x343C8`, `(0,1)` da `0x349D8` e
`0x3A810`, e `(1,0)` da `0x8A2E8`. Il wrapper
compara il valore precedente a `0xC0AB4–0xC0ABC`.
In caso di delta, aggiorna subito la word `0x110444`
via `0xC0AC4 → 0xD7F84`, poi accoda CMD 09 da
`0xC0AD8`. Con FIFO piena rimane il commit locale.
Il consumer `0xCD98C → 0xD5CCC` replica la scrittura
e notifica UI `0x24` anche per un comando idempotente.
Il bit 0 è letto anche dal controllo degli slot
riservati dai record di battaglia. Il bit 1 entra
nelle condizioni dei resolver di negazione.

`EVENT.BATTLE_STATE_FLAG_CHANGED` (`0x7A`) osserva
i bit 0 e 1 su questi due ingressi. I due hook opzionali
verificano JAL e delay slot, preservano la chiamata
nativa e condividono il tag G1
`0xDE000000 | bit<<1 | valore`. Lua riceve
`event.flag_bit` ed `event.enabled`. La consegna
locale avviene dopo il tentativo di accodamento. Il
consumer pubblica soltanto se osserva il delta, quindi
la replica idempotente non consegna un secondo evento.

REA `ev_20b267a5a6816889bd01217cd80ce45931860ef8370f245f7522032e220aac81`
e `ev_db6fd5df90b690debbc917cf2ce260cae0ee2581767293912b70e3c3f313c622`.
I quattro caller e il setter sono documentati in
`build/evidence/5g10_794/`. Il JAL `0xCE628 → 0xD7F84`
imposta direttamente il bit 1 fuori dal CMD 09,
con un secondo JAL diretto a `0xCE7D4` nel censimento
dei caller del setter. Restano da riconciliare il loro
contesto e le altre scritture della word.
REA `ev_05028e79f14777a58df6168a9478717c217ef9d2a78c00d7dfe69102a311164a`.

Riproduzione con `python3 tests/test_native_duel_flag_command_mips.py`
e `python3 tests/test_multi_effect_runtime.py`.

## 5G10.795 — Due setter diretti del bit 1

CMD `0x19` e `0x1A` raggiungono rispettivamente
`0xCE628` e `0xCE7D4`. Entrambi chiamano `0xD7F84`
con `a0=1` e delay slot `0x00802821` che copia
`a0` in `a1`. I quattro replay dei blocchi finali
eseguono il setter originale con bit iniziale 0 o 1
e confermano che la FIFO resta invariata.
I due hook opzionali consegnano al G1 il trigger
`BATTLE_STATE_FLAG_CHANGED` sul solo cambio da 0 a 1.
I consumer completi CMD 19/1A restano parziali nella
matrice, che distingue il setter dalle altre loro azioni.
REA `ev_bca96b1af3d8c37db979b1bc498e8f44936e9df0e39ef7b754ef15b0626cc888`.

Il CMD locale `0x0B` a `0xCD9AC → 0xD64FC` invia UI
`0x3D`. Solo a stadio zero con argomento zero, `0xD6530`
copia il turno corrente da `0x111C64` a `0x111C68`.
Quest'ultimo è un riferimento per i confronti del risultato
per LP. Tre replay verificano argomento zero, uno e
`0xFFFF`, attesa UI e rilascio del latch.
Il producer e il significato della richiesta restano aperti.
REA `ev_b564086729551c92f4ca1510a36e7fefbe02970c36b136b922bf6476b4bb6202`.

Riproduzione con `python3 tests/test_native_duel_flag_command_mips.py`
e `python3 tests/test_native_duel_result_commands_mips.py`.

## 5G10.796 — Ciclo UI della Mano CMD 53

I JAL `0x2E778`, `0x2E980`, `0x2ED2C` e
`0x83FB0` accodano `0x53 | lato<<15` con argomenti zero.
Il dispatcher `0xCDE2C → 0xD6BF0` chiude subito il
comando con meno di due carte. Altrimenti `0xD6C6C`
inoltra UI `0x07` con zona 11 e indice
`(stadio >> 1) % conteggio`. Il comando avanza per
33 tick e cancella il latch a `0xD6C7C`.

Otto replay attraversano il dispatcher per entrambi i lati
e conteggi 0, 1, 2 e 5. Ogni tick conserva conteggio e array
dei descrittori e riproduce gli argomenti UI previsti.
I cinque siti sono esclusi dagli eventi di stato della
Mano. Il reveal individuale CMD 51 e il mescolamento
effettivo CMD 4E sono percorsi distinti.

REA `ev_8f36bf88d6c3f45dcfaeb994e63f7b1b91ad96ea026a87958810a159afeb96da`
e `ev_2be51fa942aebdfa4e4a044c02fb14b16e2fa28ec38daa6014ca6db78bd16115`.
Riproduzione con `python3 tests/test_native_hand_card_reveal_mips.py`.

## 5G10.797 — Messaggi e attesa UI CMD 66

Nell'apertura in modalità 3, `0x46FF8 → 0xCD700`
accoda `(0x66, 0, 5, 0)`. Il consumer
`0xCDF5C → 0xD6694` legge il selettore a
`0x10D0C4` e avanza lo stadio una volta. Con
selettore 140 usa `0x45938` e modalità UI 1.
Con selettori 169–203 usa `0x4594C` e modalità UI 2.
Entrambi inoltrano UI `0x31`. Per gli altri
selettori usa `0x4589C`, che inoltra modalità 0
quando il controllo del lato lo consente. L'attesa
`0x45BFC` termina con rilascio del latch a `0xD6774`.

I replay originali coprono l'apertura sui due lati,
il caso 140 e i limiti 169, 203 e 204, con attesa
e completamento. Turno e fase restano invariati.
I formattatori e il sistema UI sono controllati.
Il comando non fornisce un commit di turno o fase.
La matrice esclude il consumer e il produttore di apertura.

REA `ev_a0fc242c2a2db9786e82b02114357ae2e9884acddca49bc4aa72ac952cca192c`
e `ev_21350eeb0df4b29f8d2364f81d64b63cbfe71b4e80e59b630afc396cf99bbdbd`.
Riproduzione con `python3 tests/test_native_command_queue_lifecycle_mips.py`.

## 5G10.798 — Flag di battaglia nei CMD 1C, 1D e 1E

Il CMD `0x1C` a `0xCDABC → 0xCEC9C` cancella i bit
0 e 1 di `0x110444` nel delay slot `0xCED54`.
Il CMD `0x1D` a `0xCDACC → 0xCED80` imposta il bit 0
nel delay slot del ritorno a `0xCEDC4`.
Il CMD `0x1E` a `0xCDADC → 0xCEDC8` cancella il bit 0
a `0xCEE2C`. Il percorso di quest'ultimo può anche
invocare `0xD8FE4` prima della cancellazione.
I tre hook verificano i JAL rilocati e i delay slot NOP
del dispatcher. Confrontano il valore dei bit interessati
dopo il consumer e pubblicano il trigger Lua già definito
`BATTLE_STATE_FLAG_CHANGED` una volta per bit cambiato.
I consumer restano parziali per le loro altre azioni
sullo stato e sui record di battaglia.

REA `ev_a8c3c8dccbedf79e4331f582e0d5c1964ae4a039fbda2505dd80421998be5021`.
Dodici replay con quattro configurazioni iniziali
verificano i bit e la conservazione dei bit adiacenti.
Le query, gli aggiornamenti ausiliari e la UI sono
controllati. Il test host verifica anche che la
cancellazione simultanea produca due eventi per osservatore.
Riproduzione con `python3 tests/test_native_duel_flag_command_mips.py`
e `python3 tests/test_multi_effect_runtime.py`.

Il CMD `0x1B` usa invece flag locali dello slot e, in
alcuni rami, helper che operano sulla Mano. La selezione
si basa sulle coordinate del pacchetto, con il rischio
di raggiungere una copia diversa dopo l'accodamento.
Il sito resta aperto per l'associazione a istanza ed
evento. REA
`ev_7dfd3f158ae1de68d156e13f6dc710e324dd94aeb27e58fe76a4c8d056c31656`.

## 5G10.799 — Preparazione battaglia CMD 1F e flag del CMD 5E

Due replay del CMD `0x1F` attraversano
`0xCDAEC → 0xCEE44 → 0x42BCC`. Il tail jump
`0x42BCC → 0x41910` passa `(0,0)` al callee.
Al ritorno il consumer imposta 9 a `0x111C9C`,
azzera `0x111CA0` e libera il comando. Il callee
è controllato nei replay. Il calcolatore
`0x42DFC` è un ingresso distinto, già verificato
per CMD 16/17 e per lo stadio 4 di battaglia.
La semantica di commit nel callee di CMD 1F resta aperta.
REA `ev_4812fbd8dcf6964c34ab81318595d5ef04200ab7f1de5cf9faa1c5aebcfeb0f0`
e `ev_f6c56c314a05fee95f068ffaef6f58579083c5d7eded0f4aa948d4d3213d7e3b`.

CMD `0x5E` presenta UI `0x39` una volta con lato
e argomento del pacchetto. Dopo il rilascio del
busy, per argomento nonzero chiama il setter
`0xD62E4 → 0x48574(64,1)`. Sei replay passano
attraverso il setter e il lettore nativi per entrambi
i lati con argomenti 0, 1 e `0xFFFF`.
I producer `0x94C68` e `0x94D88` accodano
argomenti 0 e 1 rispettivamente. Il lettore a
`0xF9140 → 0x48508(64)` seleziona il valore 5
nel ramo positivo. Il significato di quel risultato
resta da attribuire prima di definire un trigger Lua.
REA `ev_f40d2f4493cfed4eb68dcb10675fc80ffdaeab4fbb585e3babee1a726a892d93`,
`ev_08a257073f635303c82ae2299b72b628481e8874e46c91d582f7b3b2613762a5`,
`ev_7048f05106bbede6ca11e7ae7b5afce513ad4614c881fe7d7c3fc7291d0bd646`
e `ev_e34733ef7353c6359ea03218488fcadc567fa9a8c1dacefc32c1419f424736d8`.

Riproduzione con `python3 tests/test_native_battle_damage_completion_mips.py`
e `python3 tests/test_native_duel_flag_command_mips.py`.

## 5G10.800 — Riscrittura di record relazione CMD 38

Il dispatcher `0xCDC7C → 0xD15FC` passa a
`0xD1630 → 0xD98D8` indice, tipo e valore del
pacchetto. Il writer individua il record con stride 8
a `0x110C58 + indice*8`. Lo store `0xD9988`
scrive il nibble di tipo e `0xD9990` scrive la
semiparola a offset 4. Il tipo richiesto zero azzera
l'operando e normalizza il tipo a 1. Nel passaggio
da tipo almeno 6 a tipo inferiore a 6, il writer
può sostituire le coordinate precedenti con l'ID
letto dallo slot. La semiparola di collegamento
a offset 6 resta invariata nei replay, quindi il
clear non dimostra uno scollegamento dalla lista.

I JAL `0xC182C` e tail jump `0xC1874` accodano
il comando. Il primo usa il lookup `0xDAE78` e
salta la FIFO se riceve zero. Il secondo accetta
indice e tipo dal chiamante. Il primo è raggiunto
anche dal percorso nativo Diamond Dude dopo
ammissione G1, da `0x318D4`. La scansione diretta
trova 11 caller di `0xC17DC` e uno di `0xC1848`
a `0xC1E0C`. Tipi e soggetto fisico devono ancora
essere collegati ai rispettivi caller.

Dieci replay attraversano i costruttori del pacchetto,
il dispatcher e il writer, con lookup e FIFO
controllati. Il test copre anche il lookup assente.
REA `ev_c728682001ef7b3e48e018adf0d0d6c64a9f6ee8c20be7be2a0ced75d61a3811`,
`ev_65184e836851d6aa7ec5589ef19f51a0afe700e4f13fdd1665af9e3e58dba980`
ed `ev_9c0001872ddd0e9e102271701c9fd0531e9272d3d708160bc7925c9c77deb78a`.
Riproduzione con `python3 tests/test_native_g1_bonus_unlink_mips.py`.

## 5G10.801 — Pubblicazione CMD 43 e flag in Cimitero

Il consumer `0xCDD2C → 0xD4388` pubblica l'operazione
UI `0x21` da `0xD44E0`, prima del writer di copia
censito per `BATTLE_PARTICIPANT_BUFFERED`. Il percorso
ammette sia il match di chiave e coordinate sia uno
slot occupato di ripiego, che usa ruolo zero.
Per zona 14, se l'ID associato alla chiave è 5489,
`0xD44B0 → 0xDF158` restituisce un descrittore e
`0xD44D0` cancella il bit 1 del suo byte a offset 2.
Il cambiamento è distinto dalla copia del record
virtuale. Il significato del bit resta aperto.

Quattro replay attraverso il dispatcher confrontano
l'ID 5489 e un controllo su entrambi i lati, con i
lookup controllati. Verificano la conservazione
degli altri bit, la pubblicazione, l'attesa e il
rilascio senza una seconda scrittura. Il sito
opzionale della pubblicazione e il suo consumer
sono parziali. La consegna Lua esistente resta
legata alla copia effettiva del record.

REA `ev_a59113ed00754f437b3e7b8ea522aa63fe98bfe8f165e106a2201ba4e3cbffd9`.
Riproduzione con `python3 tests/test_native_spell_trap_activation_promotion_mips.py`.

## 5G10.802 — Contabilità post-posa CMD 45

Dopo la posa del Token, `0x1F914 → 0xCD700`
accoda CMD `0x45`. Il percorso verificato di
Valkyrion usa lo stesso comando dopo la posa
dalla Mano. Il dispatcher `0xCDD4C → 0xCB5D4`
opera sul descrittore già presente. Con modalità 5
scrive a `0xCB6E8` e `0xCB784/0xCB78C`, poi
può chiamare gli incrementi 25, 28 e 23.
Con modalità zero, il byte alto dell'ultimo
halfword sceglie i bit `0x10000/0x20000` e
i contatori 21/22. Il writer `0xD8044` e la
notifica UI `0x24` precedono il rilascio del comando.

Sei replay del dispatcher verificano le tre forme
sui due lati. Le foglie contatore, aggiornamento
slot e UI sono controllate e verificate negli
argomenti. L'ID e i bit della chiave del descrittore
restano invariati. I replay precedenti seguono
l'identità del Token e di Valkyrion fino alla
pubblicazione Special a `0x211E8`. Il trigger Lua
resta associato al risultato, mentre la matrice
collega il consumer e il producer di Token come
percorsi a monte. Le altre forme di contabilità
restano aperte per il loro significato di gioco.

REA `ev_34606ad3198c21653ffea89cae4e61782e038d85206e867bbf6e9e7ff21a1064`
ed `ev_d30c1c81c80040b9571666b3136e27ec8dabd636de694b176069ac8647b07791`.
Riproduzione con `python3 tests/test_native_battle_damage_completion_mips.py`.

## 5G10.803 — Record tipo 3 del CMD 47

Il consumer `0xCDD6C → 0xCCC68` legge il lato e lo
slot dal pacchetto. Il lookup `0xCCC98 → 0xDF2C8`
restituisce un valore candidato. Se è positivo e
inferiore al limite del pacchetto, il consumer usa
il candidato. Altrimenti usa il limite. Con slot
occupato e stadio zero, `0xCCD48 → 0xD8F5C` cerca
il record precedente con chiave 4400. Il JAL
`0xCCD60 → 0xD8D2C` scrive un record tipo 3 con
la stessa chiave e il valore calcolato. Segue UI
`0x26`; il completamento non ripete la scrittura.

I JAL `0x36CCC` e `0x36E78` accodano il comando
con limite 5 per lo slot difensore e 3 per quello
attaccante. Il terzo producer `0x3DE24` usa il
risultato precedente meno uno e una guardia di
positività. I replay del writer coprono entrambi
i lati e tre valori del lookup, con la rimozione
precedente controllata. Il ramo del lettore
statistiche usato per il bonus 6550 lascia
invariati ATK e DEF sul record 4400. Il lettore
che attribuisce la semantica di gioco al record
4400 resta da identificare.

REA `ev_798554e783fe6e20dc2d66c6e38cebc038b38faff8d1e91120eef211f31c5b51`,
`ev_d16b1c5442c0bf4c88bb094b432da566de9d273931485495d59f56fff6fe3c7e`,
`ev_e3f32e081b7464e1f5293a44a4b8655825a65bf0ba43a32a8ed006f4fe167f3a`,
`ev_4d60bc29472f09eaa169b9b93fab76726956abfce1e4e0c0a9406977b1986b8c`
ed `ev_1a7dfb9710b6c67d395478284ae32ae6e4c3d6d70368e82d4602130ea0aee1d8`.
Riproduzione con `python3 tests/test_native_g1_bonus_reader_mips.py`.

## 5G10.804 — Il record 4400 è letto come conteggio minimo

`0xDF2C8` chiama il walker `0xDB2D4` con callback
`0xDF294`. La callback confronta la chiave 4400,
legge il valore a offset 4 e conserva il minimo.
Il valore iniziale `0x10000` diventa zero nel ritorno
a 16 bit quando non esistono corrispondenze.
Dieci replay con la lista nativa verificano ordine
invertito, lista vuota, chiave diversa, zero e 65535.
Il callback stesso non filtra il nibble di tipo.

La scansione dei J/JAL a `0xDF2C8` trova due siti:
`0xCCC98` nel consumer CMD 47 e `0x3DDF4` nel
percorso End Phase. Il secondo sceglie il ramo
positivo a `0x3DDFC` e accoda il valore decrementato
di uno a `0x3DE24`. Nel frame di battaglia il
confronto con 4400 a `0x36DC8` seleziona un ramo
con due predicati prima di accodare il limite 3.
L'effetto sul combattimento e l'evento Lua equivalente
restano da attribuire.

REA `ev_9d1666f9ad17a53e25210fa42eb8434ee189c741b11500fed69c5eb7301a0d38`,
`ev_55d14c4f470cdbeb8e7d1a1b62959b13d3011fdb458bf1cb80f54ab14edc21c5`,
`ev_84d7977c391aac3fc344e9a51189cc9f01f2bcc27d2010b166abf555f7205990`
ed `ev_a8f1b91025c285c83ec40f33998f072fca18f07c721cda1896003279448c0d27`.
Riproduzione con `python3 tests/test_native_g1_bonus_reader_mips.py`.

## 5G10.805 — Scadenza del record 4400 a fine turno

Sedici replay attraversano il lettore nativo e
il blocco `0x3DDF0–0x3DE68` per entrambi i lati,
valori 0, 1, 2, 5 e i due esiti del controllo in
`s1`. Il valore zero non accoda il CMD 47.
I valori positivi accodano il valore meno uno.
Solo il passaggio 1→0 con `s1 == 0` raggiunge
`0x3DE48 → 0xCA12C`. Il wrapper costruisce la
maschera fisica `1 << (lato*16 + slot)`, seleziona
il lato opposto nel contesto e chiama
`0xC9D80(context, mask, 14, 2)`. Il test
intercetta quest'ultimo confine. La successiva
ammissione nativa e il commit della carta in
Cimitero restano da verificare su questa route.

REA `ev_9cf6afe875e9ac15899c64a48acfae38ecdc23f031e64cd7df268d0dc72f9857`,
`ev_330b0346fe1ec31600d813687412040c8e0bf3a5f3970a3bfcd3cb822444a0cd`
ed `ev_dd3d2bee366fd3080996c9d31650e71508038063e7ae937fc92fb5aaaef46cf8`.
Riproduzione con `python3 tests/test_native_g1_bonus_reader_mips.py`.

## 5G10.806 — Commit al Cimitero dopo scadenza 4400

Quattro replay riprendono gli argomenti di scadenza
verificati nella 5G10.805 ed eseguono
`0xCA12C → 0xCA0CC → 0xC9D80 → 0xC9564`.
Con la preparazione ammessa, `0xC9D1C` pubblica
raw `0x1B` con bit 15 impostato e chiave fisica
nel payload. Il mover accoda CMD `0x31` con
lato, slot, destinazione `0x10E` e stessa chiave.
La pompa FIFO originale svuota lo slot e appende
in Cimitero la carta con ID e chiave corrispondenti.

I replay coprono entrambi i lati e gli slot 0 e 4.
La preparazione `0xC7B2C`, la callback del
publisher e altre foglie sono controllate.
Il sito di scadenza passa a completo nel perimetro di
commit verificato e si riconcilia con gli eventi già
esposti `FIELD_DEPARTURE`, `DESTRUCTION_REQUESTED`
e `SENT_TO_GRAVEYARD`. Le altre cause e i lettori
del CMD 47 restano in analisi.

REA `ev_dcf3f6b8103b2ac7b4d6750436949e9a9bd4d5db52de3dc75394789bc45f74f3`.
Riproduzione con `python3 tests/test_native_sakuretsu_masked_movement_mips.py`.

## 5G10.807 — Presentazione carta CMD 30

`0xBD228` e `0xBD254` accodano il CMD `0x30`,
rispettivamente con scansione dei due lati e del lato
richiesto. Il consumer `0xCDBFC → 0xD4148` pubblica
UI `0x43` allo stadio zero. Dopo il rilascio, esamina
gli slot 0–4 oppure 5–10 secondo il classificatore
`0xFC150`. Il percorso confronta l'ID e applica le
maschere di disponibilità a `0xD4284–0xD4298`.
La UI `0x20` riceve coordinate e chiave per ogni
copia ammessa, oppure il fallback a `0xD4320`.
L'ultimo stadio libera il CMD dopo l'attesa UI.

Sedici replay verificano entrambi i lati, le due copie
omonime, la scansione singola o doppia e la maschera
di indisponibilità. I record del terreno restano
identici. Il classificatore e la UI sono controllati.
I due producer e il consumer sono esclusi dagli
eventi di stato. REA
`ev_c08106265e0d90e1a364660fc136e7e138801e193f0b1a0ab67ce457dce37a63`.
Riproduzione con `python3 tests/test_native_spell_trap_activation_promotion_mips.py`.

## 5G10.808 — Preparazione Battle Phase CMD 18

`0x329C8` accoda CMD `0x18` e `0x329EC` accoda
subito dopo CMD `0x0F` per lo stesso lato. I replay
del blocco originale confermano ordine e payload
per entrambi i lati. CMD `0xCDA7C → 0xCE900`
cancella i bit 22 e 23 nei cinque slot Mostri del
lato indicato e può cancellare record associati
a quattro ID tramite `0xCE9D8 → 0xD8F5C`.

Il ramo facoltativo imposta temporaneamente la fase
a 3, interroga gli slot e scrive un indicatore per
i risultati idonei. Ripristina la fase a `0xCEAC8`.
Quattro replay su entrambi i lati verificano le
scritture, il ripristino e l'isolamento dell'altro
campo con gli helper ausiliari controllati.
Il CMD 18 è preparazione a monte di
`BATTLE_PHASE_STARTED`; il commit già coperto
avviene nel CMD 0F. Rimangono da attribuire i
flag e i record specifici del ramo di pulizia.

REA `ev_64dc4a992666bd137ec4e43f74ea5e78abd71ea58c6e06c24ba1fb508a65a207`
ed `ev_f8d60cb3987e197a9f810e7258f27a8b331169818df2de5b2a800bcd10edd5c3`.
Riproduzione con `python3 tests/test_native_duel_flag_command_mips.py`.

## 5G10.809 — Presentazione e massimo della catena CMD 12

`0x4B604 → 0xCD700` accoda lato, posizione estratta
dal record e indice corrente più uno. Il consumer
`0xCDA1C → 0xD5F60` pubblica UI `0x2E`, poi
`0xD5FAC → 0x48640(37, indice)` aggiorna la
statistica se il valore precedente è inferiore.
L'helper usa il lettore `0x48508` e scrive tramite
`0x48574`. A stadio successivo il consumer attende
la UI e libera il comando. Un lettore separato usa
la soglia 5 a `0xF9634` e passa al ramo comune
`0xF9D4C`. Il percorso di presentazione con massimo
storico è distinto dai commit di ammissione e
risoluzione della catena già esposti in Lua.

Sei replay attraversano gli argomenti del producer,
la pubblicazione, il getter e il setter per entrambi
i lati con massimo inferiore, uguale o superiore,
oltre all'attesa e al rilascio. Il producer e il
consumer sono esclusi dagli eventi di catena.
REA `ev_66b479477a4abc5fa8173d97123bddb5592f2010c47ea5e276f841f90c3853fa`,
`ev_05e7993238f3eeb7c7f67835cdee724df0a640371da616abaa81d073213e6564`,
`ev_37bb5934232c75bb80a77debd83db13af3381b1c8e898b32d7b8b0096cc99be8`
ed `ev_9ce076d6ce280c9603bdc5385cb9a65f119e52ed642a9803894e8b858d77f462`.
Riproduzione con `python3 tests/test_native_duel_flag_command_mips.py`.

## 5G10.810 — Cambio dell'ambiente di terreno CMD 14

`0xB8E4C → 0xC53FC` invia una nuova richiesta
quando il candidato differisce dal valore di
`0x110450`. `0xC5424` accoda CMD `0x14` con
l'ID effettivo. Il consumer `0xCDA3C → 0xD5E68`
scrive il registro a `0xD5E88` prima della
pubblicazione UI `0x06`. Il predicato `0xE411C`
interroga lo stesso registro. La richiesta per ID
4340 (Umi) è soddisfatta anche da ID 5387 (Un Oceano
Leggendario). Il valore zero svuota il registro.

`EVENT.FIELD_ENVIRONMENT_CHANGED` (`0x7B`) osserva
il delta allo stadio iniziale, dopo il consumer.
L'hook opzionale verifica il JAL rilocato e il
delay slot NOP. G1 trasporta il tag
`0xDF000000 | ID`. Lua riceve
`event.environment_id`, con zero per il clear.
Il registro descrive l'ambiente effettivo globale
e non autentica una carta fisica o un proprietario.
Il test host controlla due osservatori, sostituzione,
clear, stesso ID e tick successivo.

REA `ev_b299cec8d522673c3c9f3cee994876ccf6cab51b7751a22cdfc851d267b9b596`,
`ev_d0d1809446a680785915474f06fa6af6e2b6961aa34b3b80d2891bced928d715`,
`ev_899c4d5c60d11e74824650c1f2d43546bfe482992c705fedee690ad8bec97b3c`
ed `ev_46d417f89c23c3423405544d082985319d0409669bee3a998c4231f2ad3230d0`.
Riproduzione con `python3 tests/test_native_duel_flag_command_mips.py`
e `python3 tests/test_multi_effect_runtime.py`.

## 5G10.811 — Contatore locale e presentazione del CMD 3B

Il consumer `0xCDCAC → 0xD466C` distingue il quarto
halfword. Con valore positivo usa `0xDEDA4` e
inoltra UI `0x23` con `0x1000 | lato` e valore
di lookup. Con quarto halfword zero richiede un
ID presente e il predicato `0xFC1F0`. Un terzo
halfword nonzero incrementa il word a offset 12
dello slot a `0xD47A4`; il valore zero lo azzera
a `0xD4840`. Il getter `0xDF1D4` legge il
halfword della stessa posizione e per Viser Des
applica ulteriori guardie su slot e lookup.

`0xC4F14` accoda la variante incrementale e
`0xC4F50` accoda l'azzeramento dopo avere letto
un valore nonzero tramite `0xDF1D4`. Sei replay
verificano tre rami sui due lati, senza modificare
la copia omonima adiacente. I predicati, il lookup
off-field e la UI sono controllati. L'uso di questa
word nei singoli effetti e la provenienza delle
altre richieste restano aperti. Il comando rimane
distinto dai segnalini gestiti dal CMD `0x3C`.

REA `ev_2b5324c36e6eef17a75fa81bdb8e102dfb649bb29f06c13f77aef09adfb16d20`,
`ev_d101fd9ed7a0fb961560190c5c4812941eaf1bc2ec062bd154eca14716194e21`
ed `ev_5c5ddaea1414b5c04d724c2160b65ac83b468a120f703cb135fa54d29f498477`.
Riproduzione con `python3 tests/test_native_duel_flag_command_mips.py`.

## 5G10.812 — Soglie End Phase del contatore CMD 3B

I due blocchi da `0x3DB14` e `0x3DB78` chiamano
`0xC4EBC` con incremento 1. Se `s1` è zero
leggono il contatore precedente via `0xDF1D4`.
Le soglie sono rispettivamente 3 e 2 sul valore
precedente più uno. Solo l'uguaglianza raggiunge
`0x3DB54` o `0x3DBB4 → 0xCA12C` con lato,
slot e due argomenti zero. Il mover resta
controllato nei replay, perciò i siti sono
parziali per gli eventi di distruzione e Cimitero.

Dodici replay per lato, soglia e valore iniziale
confermano il pacchetto di incremento e la guardia.
Dopo l'accodamento, la fixture sostituisce la carta
con una copia con stesso ID e chiave 511 invece di
258. Il consumer incrementa il contatore della
copia che occupa lo slot. Il pacchetto non
autentica quindi la carta all'origine della
richiesta. La futura sottoscrizione del contatore
dovrà distinguere il soggetto al commit dall'origine.

REA `ev_82b4f5c76d4e0c493086e38b3ba412a6222ed507d0edaf5ff966f89fddcb3a3b`
ed `ev_a79dfb0571962b534b2b899e132e66a8d48c565d105e5de053103408daa9921f`.
Riproduzione con `python3 tests/test_native_duel_flag_command_mips.py`.

## 5G10.813 — Commit di distruzione alle soglie 2 e 3

Otto replay attraversano i blocchi di End Phase
`0x3DB14` e `0x3DB78` sui due lati, alla soglia
e un tick prima. Il percorso alla soglia accoda
CMD 3B e poi CMD 31, con destinazione 14 e chiave
fisica. Il publisher raw `0x1B` porta bit 15 e la
stessa chiave. La pompa originale esegue entrambi i
pacchetti, svuota lo slot e appende il descrittore
in Cimitero mantenendo ID e chiave. Un tick prima
della soglia viene accodato solo l'incremento.

Le preparazioni di ammissione e gli endpoint UI
sono controllati come nei replay del mover condiviso.
I siti `0x3DB54` e `0x3DBB4` passano a completi
nel perimetro di commit verificato. Il consumer
3B resta aperto per l'osservazione dell'incremento
in Lua e per l'identità della carta all'origine.

REA `ev_001b2beb7d5bc46ab1aa5405f3658cf8d36483c6065c813f75b44fcc785c84da`.
Riproduzione con `python3 tests/test_native_sakuretsu_masked_movement_mips.py`.
