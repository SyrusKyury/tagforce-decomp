# TF1Effects 5G.9 — Generic Lua Effect Registry (2026-11-03)

## Stato

- **Baseline confermata nel gioco:** 5G.8.6 per Dian Keto 4348
  (`condition`, `cost`, `select_target`, `resolve` e casi negativi).
- **5G.9:** test host passati; il multi-card e le nuove carte richiedono
  ancora conferma in PPSSPP. PSPDEV non disponibile in questo ambiente.
- Restano disponibili gli audit console 5H.0. Nessun popup e nessun nuovo flag.

## Cosa è cambiato

1. Rimossi i gate gameplay `card_id==4348` dal bridge R5: ogni
   `Tf1LuaNativeProgram` con `runtime_mode` e `dynamic_target` usa
   `slot1=Lua`, `slot4=selettore nativo A4330` e `slot0=Lua`.
   Se una carta ha `condition/cost`, `slot2/slot3` sono collegati ai callback
   nativi già collaudati; senza, restano nulli (percorso 5G.8.4).
2. Due o più script di carte originali con **gruppo native univoco** vengono
   caricati e registrati indipendentemente. La mappa attuale ha 1.322 ID,
   ma non tutti i gruppi/eventi sono stati provati con targeting R5.
3. Anche le carte *nuove* con `card.toml` accettato possono compilare il
   proprio `effect.lua` in un programma nativo. Per i nuovi Spell/Trap
   scegliamo il gruppo primario 0; per Effect/Fusion Effect/Ritual Effect
   il gruppo manuale 3, soltanto come primo profilo di attivazione.
   Non assumiamo la compatibilità con trigger, ignition da altre zone,
   effetti continui e multi-effect. Altri `kind` sono rifiutati per i
   callback gameplay finché non esiste un percorso nativo validato.
4. Il piano del costo dinamico non è più una variabile globale unica:
   fino a `TF1_LUA_MAX_CARDS` piani sono associati al contesto sorgente
   (`card_id`, evento, controller, seriale nativo, generazione del duello).
   `slot3` consuma prima di pagare e un `slot2` di un'altra carta non
   cancella i pagamenti in sospeso. Se l'identità non coincide, fallisce
   senza trasferire costi ad altre carte.
5. La cache `slot1` include `card_id` nello snapshot e verifica anche
   seriale della sorgente e payload dell'evento. Ogni target resta
   in `EffectContext` nativo; non esiste una lista globale di bersagli.
6. Originali e nuove carte **non** richiedono C specifico per ID.
   L'API Lua non è cambiata.

## Come collaudare due originali

Da questa cartella:

```sh
mkdir -p cards/4348 cards/4349 && cp examples/5G8_5_4348/effect.lua cards/4348/effect.lua && cp examples/5G9_4349/effect.lua cards/4349/effect.lua && make all
```

*Prova A:* Dian Keto 4348, come in 5G.8.6; con più di 4000 LP
scegli un mostro avversario scoperto con ATK almeno 2000,
paga il costo dinamico e lo distrugge.

*Prova B:* Scintille 4349 è un override **intenzionale**: con più di
1000 LP e un mostro avversario scoperto ATK almeno 2000 deve far scegliere
un bersaglio, pagare **100 LP** e distruggerlo.

*Prova C:* Mantieni entrambe le cartelle nello stesso avvio. Attiva
le carte in due occasioni diverse (assicurati di avere bersagli validi)
per controllare che l'una non usi il costo o lo script dell'altra.
La console `5H` deve mostrare due override originali realmente registrati.

## Nuove carte TOML

Il bootstrap scansiona `cards/<ID>/card.toml` e il worker carica
`cards/<ID>/effect.lua`; entrambi devono esistere e l'ID deve coincidere.
Il codice del gruppo non va scritto nel Lua. Per un esempio copia e
adatta `examples/5G9_4349/effect.lua` con `card_id` della tua nuova carta
Spell/Trap già validata.

**Nota:** il nuovo profilo per monster-effect è ancora un'ipotesi
compatibile con il modello native group3 e richiede conferma nel gioco;
non equivale a supportare tutti i trigger e tutte le finestre di Yu-Gi-Oh!.

## Verifiche eseguite

- `make batch-check`: PASS (test precedenti, 5H.0 e 5G.9).
- `tests/test_5g9_generic_engine.py`: 4 ID isolati (4348, 4349, 6830
  Spell TOML, 6831 Effect Monster TOML); `slot1`, `slot4`, `slot0`,
  CardRef, quattro costi intercalati e consumati una sola volta.
- Un Normal Monster 6832 con un callback `resolve` è rifiutato.
- Il pacchetto NON contiene un PRX compilato, perché non c'è PSPDEV/Docker.

## Limiti espliciti

- Al momento: un solo target sul terreno per attivazione.
- `select_cost()` e `select_card()` restano non implementati.
- Nessun trigger nuovo, nessun effetto continuo o multi-gruppo automatico.
- Il caricatore originale seleziona soltanto ID con gruppo nativo univoco.
- Un massimo di 24 manifest Lua per sessione in questa release.
- I test host provano il protocollo e le registrazioni, non l'ordine dei
  callback né i dialoghi reali di PPSSPP. Conserva un backup della 5G.8.6.
