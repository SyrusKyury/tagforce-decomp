# W01-D · One reached card movement with before/after identity (U04, H4)

- Claim: SyrusKyury/tagforce-decomp#7 · branch `agent/W01-D` · base SHA `f59dbd7d` (main after W01-C)
- Edition: US (ULUS-10136), decompiled C source in this repository. No EU offsets were used.
- Method: **static source reading only**. No game data was opened, no build was made and the game was not run. "Reached"
  here means *reachable in the source by one named call path*, not *seen in a running duel*: the part asks for a
  movement with before/after identity and no trace exists yet. Every row is marked `static-only` or `unresolved`.
  Nothing is marked `observed-US`.
- Line numbers refer to the base SHA. Read [W01-C `ids.md`](../W01-C/ids.md) first: it defines the uid and the take/put
  functions that this report follows.

## Summary

1. The movement followed is `duel_req_send` (`src/libduel_eng/req_step.c:123-206`, the step that sends the card with
   uid `w` from zone `z` of player `p` to the deck, graveyard or banished zone). The banish variant
   (`req_step.c:264-312`) is read alongside it because its host message differs in one field.
2. **The identity that is requested is never compared with the identity that moves.** The request carries a uid
   (`duel_req.w`) and a zone (`duel_req.arg`). The index comes from `duel_card_locate(w)` (line 138); the zone comes from
   the request (line 135). Step 3 then reads the card at `(p, z, t)` (line 157). If `w` is in another zone than `z`,
   that call reads *whatever sits at the requested zone and the located index*. Nothing checks `CARD_UID(*c) == w`.
3. **Counterexample (required by the part):** two copies of one definition, A (uid `a`) in monster zone 1 and B (uid `b`)
   in monster zone 3, same `id`, different `uid_hi`. A request `{zone = 1, uid = b}` locates `b` in zone 3 but reads the
   card at zone 1 (index 0 on the field, because `duel_card_locate` returns an index only for piles). The engine moves A,
   and the host message carries `CARD_UID(duel_card_tmp)` = `a`, not the requested `b`. The two copies **exchange roles**
   without any error. `static-only`: whether any producer builds such a request is `unresolved` (no producer of
   `duel_req` was traced).
4. The movement changes the reference in three ways: it clears bits `b17`…`b20` of the card **in place before** it is
   copied (so the card that arrives has different flag bits than the card that left), it zeroes the whole field slot
   (`duel_slot_clear`), and it sends the card to the **owner's** pile, not the controller's.
5. The host consumer of this movement (`dmgr_ev_effect`, `src/libduel_mgr/dmgr_event.c`, from line 873) reads the card **after**
   the move, by uid, and ignores this particular message (see H4 below).

## The movement, step by step (`duel_req_send`, step 3)

| # | Line | What happens to the identity | Mark |
|---|---|---|---|
| 1 | `req_step.c:135-138` | `z` = requested zone, `to_zone` = requested destination, `w` = requested uid, `t` = index half of `duel_card_locate(w)` (zero for field cards; `0x1000 >> 16` = 0 when the uid is nowhere) | static-only |
| 2 | `157` | `c = duel_field_card_deb2c(p, z, t)`: a pointer into the zone array. No uid check | static-only |
| 3 | `158-161` | `c->b20 = b17 = b19 = b18 = 0` **on the source card**, before any copy | static-only |
| 4 | `162-184` | counters and flags are added for graveyard and banish moves; they read `c->id` and `c->owner` | static-only |
| 5 | `186` | `duel_card_copy(&duel_card_tmp, c)`: the identity is now a global temporary | static-only |
| 6 | `187-194` | `from` = `(p, z, t)` with position and face captured **before** the take (`duel_zone_pos`, `duel_zone_faceup`); `to.player = duel_card_tmp.owner`; `to.idx = (to_zone != 0xD)` | static-only |
| 7 | `195` | `duel_card_take(p, z, t)`: removes by searching for an equal word (W01-C), field slots are zeroed | static-only |
| 8 | `196` | `duel_card_put(owner, to_zone, to_zone == 0xF ? 0 : to.idx, &duel_card_tmp)`: for the deck `arg = to.idx = 0`, which means **top of the deck** (`deck_setup.c:234-276`); for the graveyard the argument is ignored | static-only |
| 9 | `197-198` | `to.b15`, `to.b14` are read **after** the put | static-only |
| 10 | `199` | `duel_host_call(0x18, CARD_UID(duel_card_tmp) \| 0x80000, from, to)`: the uid in the message is the uid of the card that actually moved | static-only |

Before and after, for the card that moved:

| Field | Before (zone slot) | After (destination) |
|---|---|---|
| `id`, `owner`, `uid_hi` | unchanged | unchanged. `duel.list[uid].id` is never written |
| `b17`, `b18`, `b19`, `b20` | any | **0** (step 3) |
| `b14`, `b15`/`b16` (as `DuelCardB15`), `b21`, `f30` | any | copied unchanged. The banish variant also writes `b15` and clears `b21` (`req_step.c:269-277`) |
| field slot data (`unk4` order counter, `pos`, `faceup`, `effects`, `link`, `flags`) | in the `DuelSlot` | **gone**: the slot is zeroed (`duel_slot_clear`) and effects are freed. Only the 4-byte card word survives |
| `duel.list[uid].placed` | incremented by `duel_place_monster/st` | not decremented anywhere on this path (`card_place.c:170,188`) |

The last row is a finding for the bookkeeping, not for identity: `placed` counts placements and `take` never lowers it.
`unresolved`: whether any reader needs it to fall.

## to.idx is not an index (a trap for the host message)

In `duel_req_send` the destination `idx` is `to_zone != 0xD` (a 0/1 flag, line 194). In the banish variant it is
`n_f` before the put (a real index, line 293). Both end up in the same 16-bit `DuelLoc` (`player:1`, `zone:5`, `idx:8`,
`b14`, `b15`). A consumer that treats `idx` as an index of the destination pile is correct for banish and wrong for
send. `static-only`.

## H4: the consumer (`dmgr_ev_effect`)

| Point | Source | Mark |
|---|---|---|
| Entry: host code `0x18` | `dmgr_event.c:1482-1483` | static-only |
| `uid = args[1] & 0xFFFF`, `act = args[1] >> 16` | `dmgr_event.c:892-893` | static-only. For this movement `act = 8` (`0x80000`); for banish `act = 0` |
| `id = duel_list_id(uid)` | `dmgr_event.c:894`; `duel_api.c:262-265` returns `duel.list[i].id` with **no bound** on `i` (16-bit uid, list has 512) | static-only; not reached with a uid above 511 |
| `p = uid & 1`, `k = duel_tag_slot(p)` | `dmgr_event.c:895-896` | static-only. `p` is the **owner** bit of the uid |
| `card = duel_card_by_uid(uid)` | `dmgr_event.c:900`; `card_find.c:181-188`: returns 0 when the uid is nowhere (`0x1000`) | static-only |
| `card->b18` read | `dmgr_event.c:914` (act 0) and `924` (act 5) with **no null check** | static-only: a uid that is nowhere at the time of the call would be dereferenced. Not reached |
| `switch (act)` cases 7 and 8 | `dmgr_event.c:936-937` | `return` with no event: the `0x80000` message of `duel_req_send` is **ignored** by this consumer |
| Banish (`act = 0`) | `dmgr_event.c:908-922` | reads `to.zone != 15` and `card->b18` of the card **after** the move. The banish step writes `b18 = show` on the card before it moves (`req_step.c:269`), so the value read is the one `show` chose |

So the lifetime of the data is: the engine writes the movement and calls the host synchronously; the consumer resolves the
uid **again** in the destination and reads two flag bits. No data is kept past the call. A bounded copy (the H4
question) would have to carry `id`, `owner`, `b18` and the two locations, because the source slot is already zeroed
when the consumer runs. `static-only`.

## Hypotheses and gaps

- **G1:** which producers write `duel_req.arg` and `duel_req.w` for `duel_req_send`, and whether they can disagree.
  `unresolved`. This decides whether the counterexample in summary item 3 is reachable.
- **G2:** `duel_zone_pos` and `duel_zone_faceup` for pile zones (the `to.b15`/`to.b14` values in the host message).
  `unresolved`: not read.
- **G3:** the second copy of a definition in the same pile. `duel_card_same` compares the whole word, so two copies are
  distinguished by `uid_hi`. They are **not** distinguished by name- or id-based searches (`duel_d_find_name`,
  `duel_list_find_id`, which returns the first uid, `card_find.c:68-84`; the only caller read is
  `duel_checks.c:272`). `static-only`.
- Nothing was run. T01 and T02 are not run.
