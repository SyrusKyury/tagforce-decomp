# W01-H · Presentation flush versus the authoritative mutation (U09)

- Claim: SyrusKyury/tagforce-decomp#15 · branch `agent/W01-H` · base SHA `81f162ad`
- Edition: US (ULUS-10136), decompiled C source in this repository. No EU offsets were used.
- Method: **static source reading only**. No game data was opened, no build was made and the game was not run. Every
  row is marked `static-only`, `inferred` or `unresolved`. Nothing is marked `observed-US`.
- Line numbers refer to the base SHA. Files: `src/libduel_eng/duel_event.c` (the setters), `ai_08830E94.c` (the runner),
  `msg.c` (the remote side), `duel_end.c` (the caller).

## Summary

1. **The "event" is not only a presentation record.** `duel_event.c` keeps **one** global record: the player
   (`duel_w_08919670`), a kind (`duel_ev_kind`) and up to eight halfwords (`duel_ev_data[8]`). The file header calls it
   presentation. But the same record is the **input of a decision step machine**: `duel_ev_run` (`ai_08830E94.c:565-646`)
   switches on the kind and runs the question that the event asks ("pick zones", "pick tributes" …). Its answer is
   written to `duel_w_0891968C`. So the record carries a *question to a player*, and the mutation that raised it has
   already happened when the question is asked.
2. **`duel_ev_flush` does not show anything on screen.** It sets `pending = 1`, resets the step `duel_ev_unk = 0` and
   `sent = 0`, and **only if** the event's player is the *other* seat (`duel_view_player ^ 1`) **and** the duel is against
   another console (`duel_w_089195EC != 0`) it sends message `0x1E` with the kind and 16 bytes of data
   (`duel_event.c:26-40`). In a one-console duel the flush is just "arm the record".
3. The remote console receives `0x1E` (`msg.c:257-258`), calls `duel_ev_set_list(view_player, kind, data, 8)` and sets
   `sent = 1`. In `duel_ev_run` a record that was `sent` for the other seat does **not** run the question: it waits for
   `duel_ev_flags.b1`, which message `0x1F` sets (`msg.c:260-262`), copying 16 bytes of answer into `duel_w_0891968C`.
   When the local seat answers, `duel_ev_run` sends `0x1F` (`ai_08830E94.c:640-642`) and clears `pending`.
4. **The record is a single slot, not a queue.** Every `duel_ev_set*` overwrites the player, kind and data and calls the
   flush again. The only merge is `duel_088327F8` (kind 3, see below). If a second event is set before
   `duel_ev_run` finishes the first, the first question is **never asked** and no error is raised.
5. **Counterexample (required by the part):** an event whose raising mutation has already been applied, then
   overwritten. Two `duel_ev_set` calls in the same frame (`duel_event.c:42-49` writes the slot with no check of
   `pending`): the second replaces kind and data, the first question is dropped, and the first mutation stays applied.
   The same loss occurs whenever the flush does not send (`duel_w_089195EC == 0`, or the player is the view player): the
   gameplay change and the question are decoupled, and nothing links "this record was dropped" to "that card moved".
   `static-only`: the call order of two setters in one frame was not shown to occur.
6. This also answers the open question of W01-E: `duel_088327F8`, called in the early special case of
   `duel_0884EC10` (`card_desc.c:373-378`), is the **kind 3 event setter**, not a gameplay mutation. The gameplay part of
   that special case is the single write `a->b4_3 = 1`. `static-only`.

## The record and who writes it

| Piece | Where | Mark |
|---|---|---|
| `duel_w_08919670` player, `duel_ev_kind`, `duel_ev_data[8]`, `duel_ev_unk` (step), `duel_ev_pending`, `duel_ev_sent` | `duel_event.c:13-19` | static-only |
| `duel_ev_set(p, kind, a, b)` writes the player, kind, `data[0]`, `data[1]` and flushes. **Words 2-7 keep their previous value** | `duel_event.c:42-49` | static-only |
| `duel_ev_set_list(p, kind, list, n)` clamps `n` to 8, copies `n * 2` bytes into `data`, flushes. Words `n..7` keep their previous value | `duel_event.c:51-61` | static-only |
| `duel_ev_flush` | `duel_event.c:26-40` | static-only |
| Merge: `duel_088327F8(p, id, n)` adds `n` to `data[1]` when a kind-3 event of the same player is pending, **without** flushing | `duel_event.c:162-168` | static-only |

A merged event is not re-sent: in a two-console duel the remote's record keeps the old count while the local one has the
sum. `static-only`.

## Event kinds and their step machines

Setters in `duel_event.c` (the function name is its address; none is named for its meaning in the source) and the
question that `duel_ev_run` runs for the kind (`ai_08830E94.c:575-633`):

| Kind | Setters | Runner (`duel_ev_run`) |
|---|---|---|
| 1 | `duel_08832624`, `duel_08832670`, `duel_088326E8` | `duel_08832D14` |
| 2 | `duel_08832710`, `duel_08832734`, `duel_08832788`, `duel_088327C0` | `duel_08832D14` |
| 3 | `duel_088327F8` | `duel_088330E8` |
| 4, 5 | `duel_08832870`, `duel_08832880` | `duel_088332E0`, `duel_08833638` |
| 6 | `duel_08832894`, `duel_088328A4` | `duel_08833A88` |
| 7 | `duel_088328FC` (only if the opponent's deck is not empty) | `duel_08830DC0` |
| 8 | `duel_088328B8`, `duel_088328C8` | `duel_08830030` (pick tributes) |
| 9, 10, 11, 12 | `duel_088328E8`, `duel_088329AC`, `duel_08832988`, `duel_088329D0`, `duel_088329E4` (list) | `duel_0883078C`, `duel_08830B7C`, `duel_08830CDC`, `duel_08830E94` |
| 13 (0xD) | **none in this file** | `duel_0883136C` |
| 14, 15, 16 | `duel_088329BC`, `duel_08832950`, `duel_08832960`, `duel_08832974` | `duel_088309F8`, `duel_08831590`, `duel_08831C2C` |
| 17 (0x11) | `duel_08832ADC` (uses the turn player) | `duel_0883F1DC` |
| 18, 19, 20 | `duel_08832AF4`, `duel_08832B18`, `duel_08832B28`, `duel_08832B40` | `duel_08831D68`, `duel_08831FE8`, `duel_08831374` |

Kind 13 has a runner and no setter here, so it is set elsewhere or never. `unresolved`.

## What can go wrong (static-only unless stated)

| # | Observation | Source |
|---|---|---|
| E1 | **Unknown kind stalls the duel loop.** `duel_ev_run` returns 1 for kind 0 and for any kind above 20 **without clearing `pending`** (`case 0: default: return 1`, `ai_08830E94.c:634-636`). The caller runs the runner in a priority chain and stops at the first nonzero result (`duel_end.c:245-262`), so a stuck record blocks every later stage every frame | inferred: reachable if a kind outside 1..20 is set |
| E2 | **The remote chooses the kind.** `0x1E` passes `duel_msg_buf[1]` (16 bits, from the other console) as the kind and takes up to 8 halfwords of data without a check (`msg.c:257-258`). A bad peer can send kind 0 or 99 and trigger E1 | inferred; no peer was run |
| E3 | **Answer block overlap.** `0x1F` copies 16 bytes into `&duel_w_0891968C` (`msg.c:261`). That symbol is declared as one halfword elsewhere (`ai_0882FF4C.c:13-14`) and a neighbour, `duel_h_0891968E[2]`, sits inside the 16 bytes. The block is the answer area, not one value | static-only; the full layout is unresolved |
| E4 | **Stale data words.** `duel_ev_set` writes two words only; a handler that reads `data[2..7]` (the tribute count is in `data[3]`, `ai_0882FF4C.c:93`) reads whatever the previous event left, unless the handler initialises it as `duel_08830030` does | static-only |
| E5 | **Latent overflow in the list setter.** `duel_088329E4` copies `n` entries into `unsigned short buf[8]` as `buf[i + 1]` **before** the clamp in `duel_ev_set_list` (`duel_event.c:248-258`). For `n >= 8` it writes past `buf`. The two callers pass 5 and 3 (`effects_x.c:228`, `effects_za.c:208`), so it is not reached | static-only |
| E6 | **Merge without flush** (see above) | `duel_event.c:162-168` |

## Authoritative mutation versus presentation

For the cards read in this report the sequence is the same: the handler of the card mutates the duel (move, counter,
flag) **and then** calls a setter, so the setter describes something that already happened. Example from W01-E: the
`0x1975` special case writes `a->b4_3 = 1` and emits kind 3 in the same call. Nothing in `duel_event.c` reads or writes
a card zone or a stat: it never mutates the duel. So **suppressing the event cannot change the gameplay state**, but it
**can drop a question** that the gameplay was waiting for (E1, item 4). `static-only`. Whether *every* setter is called
after its mutation was not checked for the callers of the 30-odd setters; the two read (`card_desc.c:373-378` and the list
callers above) follow the pattern.

## Gaps

- **G1:** the callers of each setter, and for each, whether the mutation comes before the call. `unresolved`.
- **G2:** whether two setters can run in one frame (item 4 and 5 of the summary). `unresolved`.
- **G3:** the layout of the answer block at `0x0891968C` (E3). `unresolved`; it belongs to W01-I.
- Nothing was run. T01 and T02 are not run.
