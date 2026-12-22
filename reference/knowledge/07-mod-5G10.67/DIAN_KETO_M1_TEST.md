# M1 — Dian Keto: scarta 1, distruggi un mostro

Target: TF1 EU ULES00600. Solo la carta 4348 è modificata.
Questo plugin sostituisce la precedente prova +2000 LP: non deve guadagnare LP.
La descrizione originale della carta non viene aggiornata.

Installare TF1Effects.prx con plugin.ini nella cartella del plugin PPSSPP,
disabilitare altre copie e riavviare completamente il gioco.
La baseline precedente è conservata in baseline_dian_2000lp e nello ZIP +2000 LP.

## Prova principale

1. Avere Dian Keto e almeno un'altra carta scartabile in Mano e un mostro
   legalmente selezionabile e distruttibile sul Terreno.
2. Attivare Dian Keto: scegliere esattamente una carta da scartare come costo.
3. Scegliere un mostro: atteso distruzione del mostro scelto una sola volta.
4. Verificare: uno scarto, zero guadagno LP, normale cleanup della Magia.

## Controlli negativi e regressioni

- Con Dian Keto come unica carta in Mano, l'attivazione deve essere impedita
  perché non si può pagare lo scarto. Non contarla come proprio costo.
- Senza mostri legalmente selezionabili, l'attivazione deve essere impedita.
- Aprire entrambi i Cimiteri e verificare le liste; provare una Magia vanilla.
- Se facilmente riproducibile, rimuovere il bersaglio con una risposta:
  non deve essere distrutto un altro mostro che occupi successivamente lo slot.
- Annotare eventuali possibilità di annullamento e comportamento osservato.

Log atteso: registry groups=1,0,0,0; candidate backend ready custom=0.
Segnalare blocchi, scarti ripetuti, bersagli mancanti, LP modificati o crash,
allegando il nuovo log PPSSPP. Non basta la build per attestare il test live.
