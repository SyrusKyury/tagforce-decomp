# W01-I · Who chooses and where the answer is written (U10, H1-H3, H5)

- Claim: SyrusKyury/tagforce-decomp#18 · branch `agent/W01-I` · base SHA `397ce636`
- Edition: US (ULUS-10136), decompiled C source in this repository. No EU offsets were used.
- Method: **static source reading only**. No game data was opened, no build was made and the game was not run. Every
  row is `static-only`, `inferred` or `unresolved`. Nothing is `observed-US`. This is not an independent review.
- Files: `src/libduel_mgr/dmgr_main.c` (H1-H3, timers), `src/libduel_eng/rules_check.c` (`duel_must_answer`),
  `ai_08830E94.c`, `ai_0882FF4C.c`, `ai_08832B54.c` (answer writers), `msg.c` (remote answer), `duel_event.c`,
  `duel_pick.c` (timeout), `include/duel.h:256-262`.

## Summary

1. **The answer block lives inside the duel state.** `duel_w_0891968C` is not a separate variable: it is the last
   16 bytes of `Duel` (`include/duel.h:261-262`: `unk3830` at `+0x3830`, count, then `unk3832[7]`). The same bytes are
   the answer of a decision, the scratch list of uids of the chain being resolved (`chain_resolve.c:146` zeroes the count
   at the start of resolution; `effects_088966D8.c:614` reads `unk3832[i]` as grave uids), and the dice results
   (`ai_08830E94.c:524-540`). One storage, three meanings, with no tag saying which one is current. `static-only`.
2. **Writers are many and not exclusive.** Writes to the block were counted by file: `ai_0882FF4C.c` 10,
   `ai_08830E94.c` 22, `ai_08832B54.c` 14, `chain_resolve.c` 3, `effects_0889C150.c` 1, `effects_0889CD38.c` 1, and
   the remote copy in `msg.c:261`. `duel_must_answer` (H5) only reads the state; it is **not** a writer
   (`rules_check.c:430-441`). `static-only`.
3. **Who must answer** (`duel_must_answer(p)`, `rules_check.c:430`): returns 0 while either busy flag is set; for a seat
   of type 1 (the computer) it is true when it is that seat's turn, `duel.unk3798 != 0` and `duel.unk37a0 == 3`; for the
   view player it is true when `duel.unk37d4` or request flag `0x31` or `0x32` is set; for any other seat it is true when
   the message channel is busy and the low message-state bit is clear. So the answer for the remote seat is **inferred
   from channel traffic, not from a pending decision**. `static-only`.
4. **Seat types in H1.** `dmgr_main.c:868-` sets the view player to 2 (none) and then to the local side if a network
   duel (`netsync_local_side()`, `>= 2` falls back to 0) or `dmgr_view_player()` otherwise. For each of the two seats:
   slot type 0 -> player type 2, type 1 -> type 0, otherwise type 1 for the local seat and type 2 for every other seat
   when `sysvar_get_a98() != 0`. In a network duel the opponent is therefore type 2 even if its slot type says human.
   `partner_mode 2` swaps which slots are seat 0 and 1 by `gs->side` (`dmgr_main.c:880-895`), and the recipes are set to
   decks `2,0,1,3` or `0,2,3,1` accordingly. `static-only`.
5. **H3 dispatch.** `dmgr_host_cb` copies four ints with `duel_host_args_get` into a local array, runs the manager
   (`dmgr_event_dispatch`) and then forwards to the draw module **only when `args[0] != 1`** (`dmgr_main.c:957-965`).
   The local copy protects against a nested change of the global record; the order manager-first and the suppression of
   event 1 are in the source. `static-only`.
6. **Counterexample (required by the part): a stale answer after the chooser changes.** In a two-console duel the
   console that asks the remote seat sends `0x1E` and waits for flag `duel_ev_flags.b1`, which is cleared only in
   `duel_ev_flush` (`duel_event.c:37`). The reply `0x1F` copies 16 bytes into the block and sets `b1`
   (`msg.c:260-262`). **The reply carries no event number.** If event N is overwritten by event N+1 (single slot, see
   W01-H) before the reply arrives, the late reply of N arrives after the flush of N+1 cleared `b1`, sets `b1` again, and
   N+1 completes with the answer of N (`ai_08830E94.c:571-573`, `640-645`). Similarly `duel_ev_run` is not told which
   seat answered: it trusts `duel_w_08919670` of the current record. `inferred`: it needs an overwrite and a delayed
   reply; neither was shown to happen in one session.
7. **Dice overflow.** `duel_08831FE8` writes `n = duel_ev_data[1] + 1` values to `(&duel.unk3830)[k]`
   (`ai_08830E94.c:535`) with no clamp to the 8 halfwords left in the block (end of `Duel`). `data[1]` comes from the
   setter; for kind 19 the callers were not listed. `static-only`.
8. **Timeout is not an answer.** `dmgr_answer_time_update` (`dmgr_main.c:1012-`) decrements the timer of a seat only while
   `duel_must_answer` is true, then calls `duel_0884CE44` and `duel_0884CEBC(side)`. Those two issue `duel_cmd` 0xB and
   0x23 and set a one-shot latch (`duel_w_08917DC4`, also set by the end-of-duel code, `duel_end.c:105,150`); they write no
   answer. The timer is `-1` (unlimited) after `n--` for `time_level` 0 or a kind-2 game (`dmgr_main.c:790-820`), so a
   zero is a real expiry. In the non-network branch the loop expires the first of the four timers that is zero (`dmgr_main.c:1058-1073`). `inferred`:
   that the latch means "duel is over" comes from its other writers.

## Unresolved

| # | Gap | Status |
|---|---|---|
| G1 | The human answer path for the view player: which function writes the block when the player picks (the UI side), since the writers found are AI/step machines and the remote copy | unresolved |
| G2 | The callers and the range of `data[1]` for kind 19 (dice) | unresolved |
| G3 | Whether `unk37d4` and flags `0x31/0x32` are set only while a question is open | unresolved |
| G4 | The meaning of command `0x23` with argument `0xB` | unresolved |

## Not run

Build, tests, any duel, any network session, any comparison with the EU `reference/TF1Effects` source. This is
reconstructed code and may differ from the original in places not checked.
