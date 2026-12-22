# Dian Keto +2000 LP — prova PPSSPP

Target: Yu-Gi-Oh! GX Tag Force 1 EU, ULES00600.
La build usa `ACTIVE_CARD_IDS=4348`: soltanto Dian Keto viene riscritto.
Le altre sei carte restano fixture per i test host.

Compilazione: `make probe`, quindi `make package`.
Installare `release/PSP/PLUGINS/TF1Effects` sotto `PSP/PLUGINS/`
della memoria emulata. Disabilitare eventuali vecchie copie del plugin,
abilitare quello nuovo per ULES00600 e riavviare il gioco.
Conservare una copia dei salvataggi prima della prova.

1. Annotare i LP prima di attivare Dian Keto.
2. Atteso: aumento di **2000 LP esattamente una volta**.
3. Verificare normale risoluzione e trasferimento della Magia al Cimitero.
4. Aprire liberamente entrambi i Cimiteri e verificare che mostrino le carte.
5. Provare un'altra Magia originale: deve mantenere il proprio effetto.
6. Verificare anche l'avvio di un duello con un NPC della terza pagina.

La descrizione della carta resta originale e può indicare +1000 LP.
Con il plugin disattivato il controllo atteso è +1000 LP.
Se con il plugin attivo ottieni +1000, conservare il log PPSSPP con le righe
`TF1M`: può indicare caricamento o fallback vanilla.
Per la build isolata il registro atteso è `registry groups=1,0,0,0`
e il backend candidati, se pronto, riporta `custom=0`.

Registrare versione PPSSPP, hash del PRX, LP iniziali/finali, risultato
dei controlli e log. I test host superati non attestano il comportamento live.
