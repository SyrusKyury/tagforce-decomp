# Capability gaps — 20 ottobre 2026

> Snapshot storico. Il probe4345 Guerriero è stato ritirato come duplicato
> del cambio Tipo già verificato con Drago. Bundle corrente e sostituzione
> descritti in dependent_selection_design.md; non richiedere il vecchio test.

## Evidenza precedente e scelta degli slot

Utente sul bundle authoring_protocols: Dian posiziona il secondo mostro;
Cura/Pomodoro/Kozaky vuoti NON TESTATI; Pozione ok; Anima permette entrambi gli
attuali effetti e ha testi errati; Curry/Scintille/Mangia/Bianco/Nero/Sega funzionano;
Hinotama «quelli dell'avversario». Quest'ultima conferma solo i destinatari:
non attribuire automaticamente un test negativo di pagamento. Per Anima non
sono stati forniti i risultati numerici dei due ordini; accettata l'esecuzione
multipla, non dimostrata ogni precedenza. Hash installato non indipendentemente
verificato: il riferimento è il precedente artifact consegnato f190c61d.

Il nuovo bundle usa13 carrier. Mantiene invariati4346/4930/6420 (NON TESTATI),
corregge4348 e sostituisce4347 con un test modale singolo, risorse native coerenti
con i verbi, cardinalità per ramo e rilascio in risoluzione. Otto altri slot
cambiano percorso. Non si contano tredici nuove primitive:11 contratti distinti,
3 nuovi consumatori e5 altre estensioni, oltre al nuovo ramo di Anima.

## Correzione Normal/Set

L'interpretazione precedente26528.a2 normal0/set1 era invertita. La sequenza
nativa80B14 identifica action4 con a0=1, action6 con a0=0;267A0 inoltra a0 in a2.
Il costruttore26528 configura i bit di faccia/posizione rispettivamente nelle
branche266C4 e26710. L'API pubblica set0/1 resta invariata, il backend passa !set.
Il filtro235E8 conserva mask10 Normal,40 Set e identità seriale. Primo live:
secondo Normal a basso Livello dopo aver già usato la normale del turno.
Non dichiarati provati Tributi, ogni divieto o ogni trigger di evocazione.

## Nuovi consumatori

Tre hook entrano solo in seam originali auditati. Bind preflight completo,
verifica ripetuta sotto interrupt, J26 nella stessa regione, restore con proprietà
di TUTTE le coppie. Nessun hook permanente nei selettori condivisi. Forget su
unload, come gli altri backend. Sorgenti/ID/gruppi restano reali.

- EEC40: solo fallback sconosciuto del calcolo Livello, key2006 classe2.
  Valore1..12 sostituisce accumulatore s1, riprende EEDA8. Un solo grant custom
  di Livello per destinatario: nuova applicazione contemporanea rifiutata.
  Le politiche successive del motore, inclusi modificatori Terreno, restano
  autorevoli. Non modifica Livello stampato né Mano, non risolve ogni precedenza.
- EF16C: fallback del calcolo Tipo. Keys2101..2115 corrispondono ai Tipi1..21;
  valore è lo stamp111C5C, confrontato con s2 come D. Tribe. Aggiorna stamp e
  Tipo se più recente, non se uguale/vecchio. Warrior=15 verificato sul predicato
  di4659 a50B90..98. Non è un nuovo test del setter fisso Drago. Fallback ignoto
  immutato. Attributo/statistiche/database invariati.
-43198: dopo l'ammissione player-wide5618, replica branch-likely e suo load
  ritardato. Nel solo caso non già ammesso interroga DADC0 sul vero attaccante
  e key2008. Hit aggiunge perforazione a QUESTO destinatario. Riprende431A8
  senza saltare le politiche di prevenzione/danno originali. Salva/ripristina
  tutti i GPR volatili,FPU,FCR,HI/LO,ra,gp; s0 cambia solo su hit. L'applicazione
  C14E4 controlla il gate di effetto iniziale; non promessa immunità dinamica.

Private keys non riconosciute dal backend statistiche additivo vengono ignorate
nel suo fallback; nessun payload maschera un guadagno LP. Audit122 parole EU.
Test esegue i bridge REALMENTE assemblati, non una replica Python del contratto.

## Estensioni riutilizzabili

- tf1_get_equipment_target: espone discovery classe10 della fonte scelta,
  anziché il precedente finder che rifiutava più Equip. Revalida identità,
  faccia, kindSpell e classe relazione prima di restituire target. Il probe
  usa ruoli FIELD ordinati per scegliere fonte e destinatario; predicato ed
  esecuzione restano soggetti alle limitazioni originali dell'Equip.
- tf1_choose_payment_alternative: prima alternativa interamente fattibile,
  priorità esplicita, nessun mix di risorse e nessun dispatch in discovery.
  Il piano è rivalidato e pagato una volta in prepare_cost. Nessun rollback.
  Hinotama:2counter oppure2DeckMill; la quantità non è una nuova primitiva.
- Ricevute FIELD con giocatore atteso ESPLICITO; non confondere controller
  attuale con proprietario. receipt_set: fino8 seriali distinti e destinazioni
  indipendenti, maschera dei riscontri anche parziali. OK solo se tutti arrivati.
  Invalid/unavailable non modifica output. Sono osservazioni, non prova causale.
  Sega verifica congiunzione fra FIELD e Hand; con Token/redirect niente pesca.
- Anima: menu nativo1BE/1BF, scelta in attivazione, ruoli diversi1vs2.
  Ramo posizione su proprio mostro; ramo release durante RISOLUZIONE, poi
  controllo solo dopo riscontro GY. Non è un costo di attivazione, non richiama
  il resolver Enemy Controller e non cambia la sorgente in un falso contesto.
  Le stringhe custom arbitrarie RESTANO mancanti; la correttezza effettiva
  della presentazione è da riferire live, non certificata da un test C.

## Contributi dipendenti dalla fonte

Bianco ora registra provider UNION, classe11,450ATK. Nero CONTINUOUS,650DEF.
Ordine provider immutabile per(id,kind), almeno unContinuous nel piano, come
richiede il backend esistente. Entrambi conservano la secondaria originale
contro fonte reale/costo1counter, solo queste due secondarie override.
Bianco resta Mostro: nessuna trasformazione completa in Union/Equip dichiarata.
Nero salva identità fonte nell'arena, rimuove suoi record dipendenti sui target,
yield, poi applica la nuova classe7. Fonti fisiche differenti non vanno rimosse.
Il live di riassegnamento è nuovo; non riapre il vecchio stat grant isolato.

## Limiti del bundle

Pomo/Koza richiedono recipient fresco e niente altri multiattacchi. Anima/Sega:
per il positivo usare carte proprie, non mostri rubati; Token e redirect non
soddisfano arrivo GY. Nero non prova ogni conflitto fra politiche di controllo
né uno scheduler universale. Nessun nuovo carrier/registrazione/admissione
fittizia, nessun effetto originale contato come capability universale distinta.
