# TF1Effects 5G10.65 — Normal Summon self / other / any

Data: 14 novembre 2026. Sorgente completo derivato da 5G10.64.

## Compilazione

Da questa directory (contiene `Makefile`):

    make all

Usare `release/PSP/PLUGINS/TF1Effects/` per l'installazione su PPSSPP dopo **compilazione PSPDEV riuscita**. Conservare il vecchio PRX come fallback.

Gli esempi attivi si trovano in `examples/5G10_65_identity_hero_batch/cards/` e sono copiati automaticamente da `make all` in `release/PSP/PLUGINS/TF1Effects/cards/` insieme alle due carte storiche 4661/4665. Le vanilla HERO non richiedono immagini GIM.

## Nuova sintassi (solo NORMAL_SUMMON)

L'ambito `observe` è opzionale e si applica **soltanto a EVENT.NORMAL_SUMMON**, senza cambiare gli altri eventi della stessa sottoscrizione.

    return effect {
        on = { EVENT.NORMAL_SUMMON },
        observe = "other", -- oppure "self" o "any"
        condition = function(ctx, event)
            return event.card ~= nil and event.card ~= ctx.self
        end,
        resolve = function(ctx)
            ctx:gain_lp(200)
        end
    }

- `observe` omesso oppure `"self"`: solo l'Evocazione Normale del titolare dell'effetto; è il default storico.
- `"other"`: solo un **altro mostro fisico**, incluso un altro esemplare della stessa carta.
- `"any"`: entrambi, con una sola registrazione Group-1 per la carta.
- `event.card` e `ctx.self` sono riferimenti opachi; `==` confronta identità fisica (generazione duello, controller, ID, serial di 9 bit). L'ID stampato **non basta**.
- Il selettore NON estende `other` agli eventi Flip, Special, Standby, End e Battle; queste finestre restano come nella 5G10.64.

## Producer originale e nuovo bridge

Nel PRX EU originale, la Normal Summon arriva al collector nativo per i mostri osservatori attraverso `0x1E45C -> 0xB97F4`, mentre la Flip usa il distinto sito `0x1ED68` verso lo stesso collector. La 5G10.65 sostituisce **solo** la chiamata Normal `0x1E45C` con un adattatore che esegue prima il collector originale (gli effetti nativi non vengono bypassati), poi scandisce gli osservatori vanilla iscritti `other`/`any` sul terreno, scoperti, escludendo la carta evocata. Per ognuno invia una richiesta codice6 alla queue G1 originale `0x49E40`, con l'identità della carta evocata codificata nel terzo argomento `event_payload`. Nessuna variabile globale “ultima carta evocata”.

Il tag del payload è privato del bridge e viene controllato nei callback C; gli script non accedono a seriali o puntatori PSP. In caso di errore degli hook, la readiness G1 viene negata (fail closed).

**Stato:** verifica statica delle istruzioni MIPS originali, regressioni host Lua5.4, test C con identity reali simulate e modulo MIPS32r2 compilato; l'ammissione dei nuovi osservatori `other` dalla queue **non è ancora stata validata in PPSSPP**. Non interpretare test host come prove di gameplay.

## Batch vanilla (LV3/LV4)

| Carta | ID | Normal propria | Normal di un altro mostro | Testo del filtro |
|---|---:|---:|---:|---|
| Elemental HERO Avian | 6310 | +100 LP | 0 | default self |
| Elemental HERO Burstinatrix | 6311 | 0 | +200 LP | observe other |
| Elemental HERO Clayman | 6312 | 0 | +300 LP | observe other |
| Elemental HERO Sparkman | 6313 | +400 LP | +400 LP | observe any |
| Elemental HERO Wildheart | 6478 | 0 | +500 LP | observe other |

La matrice `MATRICE_TEST_5G10_65_PPSSPP.csv` include prove sequenziali e regressioni, non solo LP dei singoli script. Per testare più osservatori contemporaneamente attenzione agli effetti preesistenti di Standby e End Phase.

## Diagnostica

- `[TF1MULTI] native_hooks_ready=1`: bootstrap del broker; cercare anche `other=1`.
- `[TF1OTHER] install=0 site=1E45C observers=4`: hook normale attivo e quattro profili con osservazione di altre carte.
- `[TF1OTHER] normal=... request=... queued=... skipped=...`: attività del producer e risultati della queue. `queued` significa che la funzione di accodamento nativa ha restituito successo; non prova da solo che Lua sia stato eseguito.
- `[TF1MULTI]` counters `checks/resolves` per evento6: verificare l'avvenuta esecuzione.

Se `normal` cresce ma `queued` resta zero, l'ammissione nativa della queue potrebbe rifiutare la richiesta e sarà necessaria un'analisi del contesto. Se `normal` non cresce, verificare il producer/hook o la condizione originale che raggiunge `0x1E45C`. Se Lua non si attiva a fronte di `queued`, acquisire log e test della specifica carta; non alterare arbitrariamente il codice originale.
