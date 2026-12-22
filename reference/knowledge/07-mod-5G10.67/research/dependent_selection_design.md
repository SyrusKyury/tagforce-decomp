# Pozione Rossa: selezione dipendente — 20 ottobre 2026

## Correzione della pianificazione

L'utente ricorda che il cambio Tipo è già stato verificato con Drago e chiede di
non ripeterlo con Guerriero. È una sola capability con parametro Tipo diverso.
Il setter generico esistente resta implementato, senza inventare una conferma
live di quel backend; non occupa più uno slot di test. Il catalogo continua a
contare50 contratti, non un contratto per Tipo e non uno per nuovo probe.

Si sostituisce SOLO4345 nel bundle capability_gaps. Gli altri12 sorgenti sono
identici al pacchetto precedente, inclusi i tre non provati e Dian/Anima.
Nuovo profilo capability_gaps_relational_probe; precedente artifact preservato.

## Lacuna specifica

La vecchia Tf1FieldRolePlan controlla i ruoli indipendentemente. Non prova che
esista una coppia completa, né consente al secondo predicato di dipendere dal
primo bersaglio. Il catalogo select_cards elenca esplicitamente i vincoli
relazionali fra le lacune. Il nuovo adapter tratta una COPPIA FIELD ordinata:

- preflight su coppie complete; non due singole liste non vuote;
- prima lista con esclusione delle scelte senza un secondo candidato valido;
- seconda lista ricalcolata usando la prima identità fisica selezionata;
- esclusione della stessa istanza in due ruoli;
- due CardRefs nativi, conservati tra selezioni, niente indici di zona salvati;
- rivalidazione della relazione e di ENTRAMBE le identità prima di restituire
  la coppia alla risoluzione. Un vincolo diventato falso impedisce entrambe le
  operazioni del probe; non si promette atomicità dopo il dispatch dei comandi.

L'API riceve un predicato puro su(ctx,ruolo,prefisso,candidato). Per ruolo0 il
prefisso non contiene elementi; per ruolo1 contiene la prima identità accettata.
Non conserva puntatori borrowed né stato globale/per-CardID. Ricerca limitata
ai22 posti FIELD, profondità2, al massimo506 valutazioni. Non è un solver
arbitrario per N carte, scelte avversarie, zone miste o costi con CardRefs.

Usa il selettore FIELD esistente A4330 e resetta il suo stato10CF98 solo tra
le due scelte, come i ruoli ordinati. NON aggiunge hook, cambia ID sorgente o
indebolisce validatori ID/gruppo. A3174 risolve i riferimenti nativi: A3260..D4
verifica esistenza, seriale e generazione della carta; non richiamare il gate
registrato tramite get_revalidated_target perché si creerebbe ricorsione.
A coppia completa l'accept ammette solo i membri, dopo la verifica congiunta.

## Payload diagnostico, non nuove operazioni di movimento

4345 sceglie A proprio scoperto, poi B avversario scoperto con ATK corrente
<= DEF corrente di A. Nessuna soglia fissa scritta dall'autore: buff e scelte
diverse cambiano la seconda lista. A torna in Mano, B va in fondo al Deck.
Questi due movimenti sono già coperti: servono a rendere visibili entrambi i
riferimenti; non vengono ricontati o richiesti come primitive nuove.
Esempio A DEF1500: B ATK1000 sì, B ATK2000 no. Un A DEF500 non è selezionabile
se tutti i nemici hanno almeno1000 ATK. Un A DEF2500 abilita entrambi.

Se una risposta fa salire l'ATK di B oltre la DEF di A, copre/rimuove un
bersaglio o invalida il riferimento, il probe non invia nessun comando di
movimento. Se una sostituzione impedisce un movimento DOPO il dispatch, può
riuscire soltanto l'altro: non è una transazione all-or-none.

## Verifica

Test host del vero adapter e della vera carta, con motore simulato: nessuna
coppia, prima scelta senza completamento, secondo insieme dipendente dalla
prima scelta, nessun doppio uso della stessa istanza, reset tra selezioni,
riferimenti invalidi/sostituzioni omonime, relazione mutata in catena,
negazione, output invariato su errore, nessuna operazione su coppia invalida.
Audit dei reader/selector EU esistenti e build PSP. Tutto resta LIVE PENDING
sul nuovo PRX; non si deduce la correttezza del menu/UI dai test host.
