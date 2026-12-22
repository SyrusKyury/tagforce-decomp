# W01-G · Derived stats, source-linked cleanup and queued writes (U08)

- Claim: SyrusKyury/tagforce-decomp#14 · branch `agent/W01-G` · base SHA `d419a017`
- Edition: US (ULUS-10136), decompiled C source in this repository. No EU offsets were used.
- Method: **static source reading only**. No game data was opened, no build was made and the game was not run. Every
  row is `static-only`, `inferred` or `unresolved`. Nothing is `observed-US`. This is not an independent review.
- Files: `src/libduel_eng/field_stats.c`, `effect_mod.c`, `effect_scan.c`, `req_effect.c`, `req_088D28F8.c`,
  `deck_setup.c`; the pool is `duel.effects[513]` (`include/duel.h:242`, entry 0 unused).

## Summary

1. **Stats are derived on demand, not stored.** `duel_field_stats` (`field_stats.c`) rebuilds the type, level, ATK and
   DEF of one monster each call: base value from the card, then field spells (`field_stats.c:500-513`, read from the
   *current* card in field slot 10 of each player), then the entries on the slot's own effect list
   (`field_stats.c:518-`, `for (e = SLOT.effects; ...)`). So a bonus that comes from a card standing on the field
   disappears the moment that card is gone; a bonus that comes from an **entry** survives until the entry is freed.
2. **Entries come in two families, keyed differently.** Kinds 1-5 are "changes by card": `src` is a **card id**
   (`field_stats.c:531-535`, `switch (src)` over ids such as `0x1482`). Kinds >= 6 are "placed by a zone": `src` is
   `player | zone << 8`, a **slot address**, not a uid. `duel_effect_set` converts one into the other when a kind changes
   (`effect_scan.c:166-176`). `static-only`.
3. **Cleanup is by slot address, so it depends on being called.** Entries of kind >= 6 are freed by
   `duel_effects_clear_src(p, z)` (`effect_mod.c:61-76`, from `deck_setup.c:224` and `req_088D28F8.c:1717`) and by
   `duel_slot_effects_reset(p, z)` (`effect_scan.c:128-155`), whose only callers are the two **flip face-down** paths in
   `req_effect.c:521,612`. Entries of kinds 1-5 are freed by card id (`duel_effects_free_card`, `duel_effects_drop_card`
   `effect_mod.c:198-`) only for a fixed list of 15 ids (`0x13A6 ... 0x1A9F`) and for `0x1368`. `static-only`.
4. **Counterexample (required by the part): the source leaves play while a bonus is active.** Take a card whose kind-6+
   entry sits on another monster, with `src = p | z << 8`. If the source leaves its zone through a path that calls neither
   `duel_effects_clear_src` nor `duel_slot_effects_reset`, the entry stays and still names that zone. `duel_effects_move_src`
   (`effect_scan.c:183-`) then re-points it, but only for the swap/move callers (`req_effect.c:371,437-440`,
   `req_088D28F8.c:503,512`); a different card placed in the same zone later **inherits the entry**, because the entry
   names a place, not a uid. In `duel_field_stats` the bonus then applies with the new card's identity. `static-only`:
   no path was shown to skip both cleanup calls; the leave paths of `duel_req_send` and banish were not traced to the end
   (see W01-D `movement.md`). `unresolved`.
5. **The pool has no bound.** `duel_effect_alloc` (`effect_mod.c:20-28`) scans from 1 until it finds `kind == 0` with no
   limit, while the array has 513 entries. A full pool makes the scan read past `duel.effects`. `duel_effects_tick`
   loops `i = 1 .. 0x1FF` (`effect_scan.c:56-`), so entry 0x200 would never be counted down or freed. `static-only`,
   not reached by any known caller; the count of live entries was not bounded.
6. **Timed entries and the turn.** Kinds 1 and 2 count down in `duel_effects_tick`; kind 7 is freed when
   `ef->arg < duel.turn` for card `0x175D` at its source slot, which reads `field[src].card.id`: if the zone now holds
   another card the check is made against the wrong card. `duel_effects_end_turn` frees kind 4 and the kinds >= 6 placed
   by `0x1561` / `0x1852`. `inferred` from `effect_scan.c`; no timing test was run.
7. **Walks are unguarded.** Every list walk (`field_stats.c:518`, `effect_mod.c:206-`, `effect_scan.c`) reads
   `next` before acting and stops only at 0. A cycle in a list (an entry linked twice) would loop forever. No code that
   creates a cycle was found: `duel_slot_effect_add` appends at the tail of one list. `inferred`.

## Queued writes

`req_effect.c` applies card moves in steps (`duel_req_step`) with a host call between them (for example
`duel_host_call(0x1A, ...)` and `duel_req_flag(0x1A)` at `req_effect.c:505-521`). Between step 1 (animation request)
and step 2 (state write) the slot still holds the old card and the old effect list; the cleanup runs at step 2, after the
write of `faceup`. So for one or more frames the stats are derived from the old state. Nothing in the file reads stats in
that window; whether another caller does is `unresolved` (gap G2).

## Gaps

| # | Gap | Status |
|---|---|---|
| G1 | Which leave-play paths call neither `duel_effects_clear_src` nor `duel_slot_effects_reset`? Needs W01-D movement paths to be followed to the zone write | unresolved |
| G2 | Does any caller of `duel_field_stats` run between a queued write's animation step and its state step? | unresolved |
| G3 | Is the live count of effect entries bounded under normal play (pool of 512)? | unresolved |
| G4 | The kinds 8, 10, 11 are read in `field_stats.c` (`kind == 0xB` at 1069-1097) but their creators and cleanup were not traced | unresolved |

## Not run

Build, tests, any duel, any comparison with the EU `reference/TF1Effects` source. All statements are from reading the
decompiled C at the base SHA, which is reconstructed code and may differ from the original in places not checked.
