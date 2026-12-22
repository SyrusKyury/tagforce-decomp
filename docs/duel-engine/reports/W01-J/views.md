# W01-J · View filtering and the consumers of a decision result (U10, H4-H6)

- Claim: SyrusKyury/tagforce-decomp#19 · branch `agent/W01-J` · base SHA `397ce636`
- Edition: US (ULUS-10136), decompiled C source in this repository. No EU offsets were used.
- Method: **static source reading only**. No game data was opened, no build was made and the game was not run. Every
  row is `static-only`, `inferred` or `unresolved`. Nothing is `observed-US`. This is not an independent review.
- Files: `src/libduel_mgr/dmgr_event.c` (H4), `dmgr_main.c` (H6), `src/libduel_eng/card_find.c`, `duel_api.c`,
  `duel_finish.c`, `duel_result.c`, `src/libduel_draw/dd_duel_view.c`, `dd_event_cmd.c`, `dd_scene_mode.c`,
  `dd_card_fx2.c`, `include/duel_setup.h`.

## Summary

1. **The view layer does not filter.** `dd_duel_view.c` is a translation layer from draw "sides" to engine players
   (`P(side)` = `dv_side_player[side]`, `dd_duel_view.c:83`). `dv_zone_card_id` returns the real card id of any zone
   and index (`:349-352`), `dv_zone_faceup` and `dv_zone_card_uid` expose the face and the uid (`:359-372`). There is no
   hidden/known switch in the accessor. **Hiding is the job of every caller.** `static-only`.
2. **Callers filter in different ways.** `dd_scene_mode.c:530-536` reads the id and then keeps it only if
   `dd_loc_visible(l2)`; `dd_card_fx2.c:150,183,193` asks `dv_zone_faceup` and passes `-1` for an unknown card;
   `dd_ev_33` (`dd_event_cmd.c:620-625`) reads the id and opens a popup of type `0x21` **with no visibility test in that
   function**. `static-only`.
3. **Counterexample (required by the part): a hidden field visible in a view.** Event command 33 for a face-down card
   of the other side: `dd_ev_33(player, zone, idx)` gets the real id from `dv_zone_card_id` and gives it to `dd_popup`
   unchanged. If the popup shows the card, the hidden id appears. `inferred`: whether `dd_popup` or the code that
   raises command 33 masks unknown cards was not traced, and no raiser of command 33 was listed. `unresolved`.
4. **H4 reads the engine through unchecked ids.** `dmgr_event.c:893-901`: `uid = args[1] & 0xFFFF`, then
   `duel_list_id(uid)` reads `duel.list[uid].id` with no bound (`duel_api.c:262-265`; the list has 512 entries, so a uid of
   512 or more reads outside it) and `duel_card_by_uid(uid)` returns **0 when the card is not located**
   (`card_find.c:181-189`). The next lines of the handler dereference `card->b18` in the cases for acts 0 and 5
   (`dmgr_event.c:910-920`) with no null check. `p = uid & 1` is used as the owner. `static-only`; the args come from the
   engine event, so a missing card needs an event for a uid that is no longer in any zone (for example after a move).
5. **What H4 actually reads** (the open question of `DUEL-HOST-INTERFACE.md` H4): the uid, `act`, two packed locations
   (`from` and `to`; the low bit is the player, the zone is compared with 15), the card's `b18` flag and the card id from
   `duel.list`. It does not copy the card: it keeps the pointer `card` for the length of the call only. `static-only`.
6. **H6, finish and series result.** At manager state 6 the code calls `duel_finish()` once and branches on its result
   (`dmgr_main.c:290-300`). `duel_finish` (`duel_finish.c:463-`) fills `DuelResults` from the engine, **appends the result to
   `r->duels[r->n_duels++]` when the game is a series (`g[0x119] == 2`)** and, for a one-player game with `g[0x118] == 1`,
   adds a record (`duel_record_add`), computes the day and updates titles, records and bonus. `duels` has 3 entries
   (`include/duel_setup.h:29`); there is no bound on `n_duels`. `duel_series_result` (`duel_result.c:26-`) then reads the
   first `n_duels` entries. `static-only`.
7. **Repeat completion.** Nothing in `duel_finish` records that it already ran for this duel: the guard is the manager
   state (state 6 is left to 7 or 18 in the same call, `dmgr_main.c:290-301`), which is in memory. A second call (a
   re-entered state 6) would add a second series entry and a second record. The `duel_save_once_*` calls suggest the
   reward saves are idempotent; `duel_record_add` and `duel_records_update` were not shown to be. `inferred`; the restart
   behaviour of H6 was not traced (gap G2).
8. **The exit decision.** After the loop, the rematch scene is chosen from `gs->rematch == 1` and
   `duel_series_result() == 2` (`dmgr_main.c:383-387`); otherwise the manager pops to scene 6. A series result of 2 with a
   lost network (`dmgr_net_lost`) goes through state 18 first. `static-only`.

## Unresolved

| # | Gap | Status |
|---|---|---|
| G1 | Raisers of event command 33 and whether `dd_popup` masks an unknown id | unresolved |
| G2 | `duel_record_add` and `duel_records_update` under a repeated `duel_finish`, and the value of `n_duels` bound | unresolved |
| G3 | Whether the event uid in H4 can name a card that has already left every zone | unresolved |
| G4 | The remaining readers of `dv_zone_card_id` in `libduel_draw` (only five callers were opened) | unresolved |

## Not run

Build, tests, any duel, any save or restart, any comparison with the EU `reference/TF1Effects` source. This is
reconstructed code and may differ from the original in places not checked.
