# Stato del progetto — 26 ottobre 2026

**Risultati congelati; sviluppo e prove in pausa su richiesta dell’utente.**
Questa pulizia aggiorna organizzazione e documentazione, senza modificare gli
effetti o ricompilare il plugin.

Il riferimento corrente è `capability_gaps_relational_probe`, commit sorgenti
`819be24`, PRX SHA256
`decdb6945c94442061e01054c173e8cda4ed02621d11610c25bdbf2ceec11649`.

- [Tabella corrente: risultati e punti aperti](docs/CURRENT_TEST_BATCH.md).
- [Resoconto congelato del26 ottobre](docs/RESULTS_FREEZE_2026-10-26.md).
- [Risultati attesi del bundle](release/capability_gaps_relational_live_probe/TEST.md).
- [Pacchetto conservato](release/TF1Effects_CAPABILITY_GAPS_RELATIONAL_LIVE_PROBE.zip).

## Punto raggiunto

| Stato | Carte |
|---|---|
| Confermate nel percorso riportato | Dian Keto, Curry, Pozione Rossa, Scintille, Hinotama, Abile Mago Bianco |
| Parziali | Anima del Puro, Abile Mago Nero |
| Non testate | Cura Segreta, Pomodoro Mistico, Kozaky Gigante, Insetto Mangia-Uomini, Insetto Sega Elettrica |

Anima cambia posizione e sacrifica, ma non acquisisce il mostro avversario.
Il Nero applica DEF sugli altri; auto-selezione e riassegnazione completa restano
da chiarire. Il payload previsto era DEF, non ATK. Il Bianco esclude se stesso
intenzionalmente. I campi vuoti non sono fallimenti.

## Libreria e criteri

Il catalogo operativo conta50 contratti: [primitive universali](docs/UNIVERSAL_PRIMITIVES.md)
e [lacune](docs/MISSING_PRIMITIVES.md). Non costituisce una promessa di copertura
completa di ogni meccanismo nativo. Le righe del registro, i parametri e i probe
non aumentano il numero delle primitive. Il cambio Tipo è già coperto con Drago:
non chiedere una nuova prova solo perché il Tipo di destinazione cambia.

Alla ripresa, partire dai due casi parziali e dai cinque non testati; mantenere
le conferme già ottenute. Nessuna correzione è stata applicata dopo il resoconto.

## Orientarsi nel repository

- `src/`, `include/`: libreria comune; `probes/`: sorgenti dei diversi esperimenti.
- `coverage/registry.json`: evidenze e risultati; `coverage/primitives.json`: contratti.
- `docs/CURRENT_TEST_BATCH.md`: tabella generata con `make coverage`.
- `release/`: artifact verificati e relativi log; conservare lo storico.
- `build/`, file `.o` e cache Python: output rigenerabili, non fonte dello stato live.
- [Diario storico precedente](docs/history/PROJECT_STATUS_LEGACY.md): evidenze datate;
  eventuali vecchi PENDING non prevalgono sul registro corrente.

Verifica della documentazione: `make coverage-check`. Questa verifica non compila
né modifica il PRX.

## New Cards groundwork (2026-10-28; not a playable new-card release)

Added optional `Tf1NewCard` descriptor, new-card registry and validators,
Fusion/Ritual packers, full 34-bit persistent Genre names, three GIM pointers,
asset embedding tool, opt-in compilation, and effectless card registration.
`make host-test` passed with new regressions. Native Deck Editor/CIP atlas/
EBOOT hook and save tests remain open. `src/new_cards/generated/card_4661_images.h`
currently contains one user-supplied GIM repeated in all three slots solely
as a **compilation placeholder**, not correct high/medium/thumbnail art.
