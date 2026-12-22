# Baseline report: the US duel engine as the source shows it

Merged from the W01 reports (A to J) at revision `c1b800a0`. Edition US (ULUS-10136), decompiled C in this repository.
Everything below is `static-only` or `inferred`; **no part of it was run or compared with the game**. The author of
reports C to J also wrote this merge; A and B were written by another contributor. Two observations (the stat getters of W01-B and the catalog load of W01-A) were re-read in the source by the agent that
wrote C to J, who is not the author of A and B; the results are comments on claims #1 and #3. That is a reproduction
by a non-author of those two reports, but not by an independent reviewer of this merge, so the baseline stays
`static-only`.

The field-by-field table is in [field-ledger.md](field-ledger.md). Reports: [A](../../duel-engine/reports/W01-A/catalog-load.md),
[B](../../duel-engine/reports/W01-B/widths.md), [C](../../duel-engine/reports/W01-C/ids.md),
[D](../../duel-engine/reports/W01-D/movement.md), [E](../../duel-engine/reports/W01-E/descriptors.md),
[F](../../duel-engine/reports/W01-F/callers.md), [G](../../duel-engine/reports/W01-G/stats.md),
[H](../../duel-engine/reports/W01-H/events.md), [I](../../duel-engine/reports/W01-I/chooser.md),
[J](../../duel-engine/reports/W01-J/views.md).

## What the new engine must preserve or reject

| # | Observation | Consequence for the new engine | Report |
|---|---|---|---|
| 1 | The card catalog is one language pack read into one static buffer; the table pointers are not cleared on reload | A catalog reload needs an explicit generation; a reader must not keep a pointer across a reload | A |
| 2 | Base stats are 9 bits of value/10; 511 means unknown; two getters disagree on it (0 or 65535) | One representation of "unknown"; reject 1801 and 5110, never round or coerce | B |
| 3 | `card_index_from_id` reads an index with no upper bound | Every id lookup is bounds-checked | B |
| 4 | Hand, grave and zone F skip ID zero and kind 9 (Token). The UID counter can wrap. Check capacities | Distinguish intentional Token removal from a failed move. Never reuse live instances | C |
| 5 | A send uses the requested zone and a uid-derived index with no uid check | Moves are by instance id and verified | D |
| 6 | Four descriptor tables, kind `0x23` goes to the main table with no fallback; defaults are asymmetric | Resolution tables are explicit data with documented defaults | E |
| 7 | `duel_0884EC10` has three callers and three declarations; the step result is shared and dropped by two helpers | One signature and a typed step result | F |
| 8 | Stats are derived per call; kind >= 6 entries name a slot, not an instance; the pool has no bound | Statuses link to instances; bounded pool; cleanup tied to the source | G |
| 9 | The event record is one global slot; an unknown kind stalls the chain; the remote chooses the kind | Events are typed and queued; unknown kinds are rejected | H |
| 10 | The answer block is the tail of the duel state, shared with chain scratch and dice; the remote reply has no event number | Decisions carry an id and the actor; stale replies are rejected | I |
| 11 | The view layer does not hide cards; `duel_finish` has no repeat guard | Immutable views filtered by viewer; completion is idempotent | J |

## Open questions (all unresolved in the sources)

1. Can a language reload happen while a reader holds a card-name pointer? (A)
2. Which producers send two copies of one definition so that they exchange roles? (D)
3. Which leave-play paths call neither `duel_effects_clear_src` nor `duel_slot_effects_reset`? (G)
4. Which function writes the answer block for the human player's choice? (I)
5. Does `dd_popup` mask a face-down id in event command 33? (J)
6. What do command `0x23` with argument `0xB` and the flags `0x31` and `0x32` mean? (I)
7. Is the live count of effect entries bounded in normal play? (G)

## What remains for acceptance

- A reviewer who wrote none of the reports reproduces at least one observation from the source at `c1b800a0` (for
  example the `card_get_atk` / `card_get_atk_q` pair in `duel_draws.c:338-341`) and records it.
- Runtime evidence for any row of the ledger is `not run`.
