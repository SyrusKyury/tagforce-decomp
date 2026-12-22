# W01-C · Card id, uid and capacity of the duel list through take/put/build (U04)

- Claim: SyrusKyury/tagforce-decomp#6 · branch `agent/W01-C` · base SHA `9aeef82fe0385079a09f72e447cd90db93aa0484`
- Edition: US (ULUS-10136), decompiled C source in this repository. No EU offsets were used.
- Method: **static source reading only**. No game data was opened, no build was made and the game was not run. Every
  row is marked `static-only`, `synthetic` or `unresolved`. Nothing is marked `observed-US`.
- Line numbers refer to the base SHA.

## Summary

1. A card reference (`DuelCard`, 4 bytes) has a 13-bit `id`, a 1-bit `owner` and an 8-bit `uid_hi`. The **uid** (the
   index of the card in `duel.list[512]`) is `owner + (uid_hi << 1)`, so it has 9 bits and the list is exactly full at
   `uid_hi = 255`. Id 0 is the "no card" value. `uid_hi = 0` is never given to a deck card, so uids 0 and 1 are not
   used by the deck builders.
2. **Two different things are called "the card" and they are stored in two places.** The *definition* of a uid is
   `duel.list[uid].id`. The *reference* is a `DuelCard` copied around the zones (hand, deck, zone C, graveyard,
   zone F, field slots). The zones hold their own copy of `id`, `owner` and `uid_hi`; `duel.list[uid]` is only read back
   when a pile is restored (`duel_piles_swap`) and by code that looks a card up by uid.
3. Three functions build the identity, one per life-cycle step:
   - `duel_deck_load` (first duel setup) writes the references **and** `duel.list[uid].id`.
   - `duel_deck_build_uids` (a saved recipe block, used for Tag rotation) writes **only** `duel.list[uid].id` and the
     list of uids of the save block. The references are produced later by `duel_piles_swap`.
   - `duel_card_take` / `duel_card_put` move an existing reference between zones. They never create or change an id
     or a uid.
4. **Capacity.** The deck builders cannot overflow the 512-entry list from a valid recipe: a recipe has at most 80 main
   and 30 side cards (`card_db.c:96-112`, `139-143`), so one player uses uid_hi 1…110. Cards created during the duel
   (tokens and similar) draw `uid_hi` from a per-player counter that **wraps past 0xFF** and restarts at
   `unk8 + 2` (`card_place.c:145-157`). After the wrap a new card can get the same uid as a live card created earlier in
   the same duel. This is the only path where two live cards of one player can share a uid that this report found.
5. **Destination filters.** The hand, grave and zone F helpers reject ID zero and
   `card_is_attribute9(id)`. The latter reads the low nibble of property word 1, corresponding to
   **kind 9 (Token)**. A Trap has attribute 9 but kind 14. See the [field map](../../CARD-DATABASE.md).
   A missing destination record alone does not establish a lost ordinary card.
6. **Counterexample (required by the part).** A zero ID or a Token taken from a zone and put into
   the hand, the graveyard or zone F, is removed from the first zone and never appears in the second
   (`deck_setup.c:196-276`, `hand.c:120-138`, `grave.c:129-151`). Separately, a deck of 80 + 30 cards uses
   `uid_hi` 1…110 and fills 220 of the 512 list entries for the two players, so the 512-entry limit is not reached by
   decks. It is reached only by uid_hi arithmetic: 255 is the last value, and the counter wraps back into live uids.

**Terminology correction.** In this report, side and extra in recipe counts refer to the
legacy C field names. The 30-card `side_ids` array feeds zone 0xC, described as the extra deck
in `leave_field.c` near line 1002. The 15-card `extra_ids` array is checked conditionally
with `with_side` in `deck_validate`. Do not export those labels directly as player-facing names.

## Where the identity is written

| Function | File and lines | What it writes | Bounds checked | Mark |
|---|---|---|---|---|
| `duel_deck_load` | `deck_setup.c:61-87` | `DuelCard.{id,owner,uid_hi}` in `zone_d[i]` (main) and `zone_c[i]` (side); `duel.list[CARD_UID].id`; `n_d`, `n_18`, `unk8 = k-1`, `unk4 = k` | none: loops `r->n_main` and `r->n_side` as given. `uid_hi = k` truncates `k` to 8 bits | static-only |
| `duel_deck_build_uids` | `deck_setup.c:94-138` | `duel.list[p + k*2].id` for every main and side card; the uid array of the save block; `unk8`, `unk4` | none. `s->n_d = r->n_main - 5` is an unsigned 16-bit field, so `n_main < 5` wraps to about 65531 | static-only |
| `duel_piles_swap` | `deck_setup.c:140-187` | restores `hand[i]`, `zone_d[i]`, `zone_c[i]` from uids: `id = duel.list[uid].id`, `owner = uid & 1`, `uid_hi = uid >> 1`; then copies the current piles into the save block | none: the temporary `DuelPileSave` has 217 uid slots, the three piles can hold 160 + 160 + 60 | static-only |
| `duel_uid_next` | `card_place.c:145-157` | returns the next `uid_hi` of a player and advances `unk4`; at `0x100` it sets `unk4 = unk8 + 2` | wraps instead of failing | static-only |
| `req_step.c:629-632`, `req_088D28F8.c:704-707` | the two callers of `duel_uid_next` | a new reference with `id`, `owner`, `uid_hi`; the second also writes `duel.list[uid].id` | none | static-only |

`DuelPileSave` is 0x1B8 bytes (`deck_setup.c:8-13`): three u16 counters and 217 u16 uids. 5 hand + (80 − 5) deck + 30
side = 110 uids fit. The save block is therefore safe for a valid recipe. It is **not** safe by construction for a pile
that grew in play (the hand, deck and zone C arrays are 160, 160 and 60 entries).

## Recipe limits upstream of the builders

| Limit | Where | Value | Mark |
|---|---|---|---|
| Recipe parse: main cards | `src/BOOT/card_db.c:97` | `< 0x51`, so at most 80 | static-only |
| Recipe parse: side cards | `card_db.c:101` | `< 0x1F`, so at most 30 | static-only |
| Recipe parse: extra cards | `card_db.c:105` | `< 0x10`, so at most 15 | static-only |
| A recipe outside those limits | `card_db.c:112` | the whole recipe is zeroed (`memset`) | static-only |
| Deck validation: main | `card_db.c:139` | 40 to 80 (`0x28`…`0x50`) | static-only |
| Deck validation: side | `card_db.c:141` | at most 30 | static-only |

The duel builders do not repeat these checks. They trust their caller. **Unresolved:** whether every recipe that reaches
`duel_deck_load` (free duel, story duel, tutorial, network, computer decks) went through `deck_validate` or only
through the parser. This report did not trace the callers of `duel_deck_load`.

## take and put

`duel_card_take(p, zone, i)` (`deck_setup.c:196-231`) finds the card at index `i` of the zone with
`duel_field_card_deb2c` (`rules_check.c:40-60`), then removes it by **searching for an equal card** in that zone, not
by index:

- zones C, D, hand: `duel_c_remove`, `duel_d_remove`, `duel_hand_remove_card` look for `duel_card_same`, which compares
  the **whole 32-bit word** of the reference (`card_place.c:139-142`). Id, owner, uid_hi and every flag bit must match.
  The return value (0 when not found) is **ignored** by `take`.
- zones E and F (`duel_grave_remove_card`, `duel_zone_f_remove_card`) also remove by search, and then call
  `duel_effects_drop_card(c)`.
- field zones: `z = zone + i`; for `z > 10` the special slot is cleared, else the effects of the slot are cleared, the
  slot is zeroed (`duel_slot_clear`, 0x14 bytes) and the bit `1 << (i + (zone + p*16))` is cleared in `zone_off`.

`duel_card_put(p, zone, arg, c)` (`deck_setup.c:234-276`) copies `*c` into the target:

| Zone | Callee | Capacity check | Silent drop |
|---|---|---|---|
| 0xB hand | `duel_hand_add` (`hand.c:120-138`) | none | id 0 and kind 9 are dropped; a Fusion (kind 2 or 3, legacy class 3) is pushed to zone C of its **owner** instead |
| 0xC | `duel_c_push` (`piles.c:93-97`) | none | no |
| 0xD | `duel_d_push` or `duel_d_push_top` (`piles.c:75-91`) | none; `arg != 0` means bottom, `0` means top | no |
| 0xE | `duel_grave_add` (`grave.c:129-139`), goes to the owner's graveyard | none | id 0 and kind 9 |
| 0xF | `duel_zone_f_add` (`grave.c:141-151`), owner's zone F | none | id 0 and kind 9 |
| 0..4 | `duel_place_monster` (`card_place.c:160-`) | the slot is overwritten without a check | no |
| 5..10 | `duel_place_st` | same | no |
| 0x10 | nothing | | the card is lost |

Two consequences that matter for a custom card:

- `put` into the hand, graveyard or zone F uses `c->owner`, not the `p` argument, for the graveyard, zone F and the
  Fusion redirect. A card whose owner differs from `p` (a control-changed monster) lands in its owner's
  graveyard. For the hand, `p` is used for the index and `c->owner` for the redirect.
- After a `put` into zones B, C or D, `duel_088E0890(uid)` frees the effect entries of kind 3 of that uid
  (`effect_scan.c:36-50`). A card that returns to hand, deck or zone C **drops its kind-3 effects**.

## Capacity of each container

| Container | Size | Written by | Checked before write |
|---|---|---|---|
| `duel.list` | 512 `DuelCard` (`duel.h:241`) | the three builders, `req_088D28F8.c:707` | no |
| `hand` | 160 | `duel_hand_add` | no |
| `zone_d` | 160 | `duel_d_push*`, `duel_deck_load` | no |
| `zone_c` | 60 | `duel_c_push`, `duel_deck_load` | no |
| `grave` | 220 | `duel_grave_add` | no |
| `zone_f` and `marks` | 220 and 222 | `duel_zone_f_add` | no |
| `DuelPileSave.uid` | 217 | `duel_deck_build_uids`, `duel_piles_swap` | no |

All of these are protected only by game invariants (a deck has at most 110 cards). A custom-card engine that lets a
card effect create many cards, or a recipe larger than 110, has to add its own bound. `duel_uid_next` is the first
place that gives out of range: 255 uids per player, wrapping.

## Counterexamples and hypotheses

- **C1 (destination filter):** compare a Token (kind 9) and a Trap (kind 14, attribute 9).
  Only the former matches the low-nibble filter. The zero-ID check is separate. Verify actual
  removal and cleanup in a reached duel before declaring a regression. `static-only`.
- **C2 (stale flag bits after Tag rotation):** `duel_piles_swap` restores `id`, `owner` and `uid_hi` but does **not**
  write the other bits of the `DuelCard` word (`b14`…`b21`, `f30`). `duel_card_same` compares all bits
  (`card_place.c:139-142`). A card put in a slot that held another card keeps that card's `b14`. `b14` is set from
  `card_attribute_icon_in_2_3(id)` when a card is created (`req_step.c:631`). If a later `take` searches for the restored
  card with a reference built another way, the compare can fail and `take` ignores the failure. `unresolved`: no reached
  trace, and the source of the references used by the callers was not traced.
- **C3 (uid reuse after the wrap):** after 255 uids of one player, `duel_uid_next` returns values starting at
  `unk8 + 2` again. A token created before the wrap and still in play shares a uid with the new card. `static-only`.
  It needs about 145 cards created in one duel (255 − 110), so it is a long-game or custom-card case.
- **C4 (n_main < 5):** `duel_deck_build_uids` computes `n_d = n_main - 5` in an unsigned 16-bit field. Not reachable from
  a validated deck (minimum 40). `synthetic`: with `n_main = 4` the stored value is 65535.

## Not covered and why

- The callers of `duel_deck_load` and what recipes they pass (unresolved, see above).
- Where `duel.list[uid]` is read for anything but `.id` (the list is also used as `DuelListCard` with a `placed`
  counter, `card_place.c:166`; this report did not follow that use).
- Any runtime evidence: nothing was run.
