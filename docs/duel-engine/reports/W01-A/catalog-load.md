# W01-A · Catalog load sequence and reload lifetime of the borrowed table (U01)

- Claim: SyrusKyury/tagforce-decomp#3 · branch `agent/W01-A` · base SHA `0ff9bb82c984ef2f465740b33b8499d2dd9351ee`
- Edition: US (ULUS-10136), decompiled C source and `symbols/*.txt` in this repository. No EU offsets were used.
- Method: **static source reading only**. No game data was opened, no build was made and the game was not run.
  Rows are marked `static-only` or `unresolved`. Nothing is marked `observed-US`.
- Line numbers refer to the base SHA.

## Summary

1. The card catalog is one language-specific pack, `cardinfo_<lang>.ehp`. It is read asynchronously into **one static
   buffer**, `card_db_buffer` (BOOT `0x08AC8E84`). It is never freed and never double-buffered.
2. A load takes two steps:
   - `card_db_request_load` clears `card_db_ready` and starts the read.
   - `card_db_load` is polled every frame. It returns 0 until the read's callback sets `card_db_ready`. Then it relocates
     the pack and rewrites the 14 table pointers of `card_db`.
3. The **table pointers are not cleared when a reload starts**. Between the request and the completed `card_db_load`, every
   card lookup (`card_get_name`, `card_prop`, …) follows the old pointers into a buffer that the read is overwriting with
   the new language's pack.
4. After the reload, the old pointers still point inside the same buffer, now at new content. A reader that kept a pointer
   from before the reload is not left with freed memory. It is left with **valid memory that holds unrelated data**.
   No version number, generation counter or "load in progress" flag exists that a reader could check.
   `card_db_ready` is the only flag, and only the title code reads it, through `card_db_load`.
5. Counterexample (required by the part): `libtitle/t_freeduel.c:94` keeps `s->card_name = card_get_name(...)` in the
   free-duel seat list, and `t_fddraw.c:184` draws it later. If a language reload ran while that list was alive, the
   stored pointer would then show text from the new pack at the old offset. In the original game the language screen and
   the free-duel screen are separate title states. Statically, I found no path that reloads while the list is in use, but
   I did not prove it (row 9).
6. The original avoids the problem only by **order**: every reload happens in a title state that, statically, reads no
   card text until `card_db_load` returns 1. A new engine needs an explicit rule instead (see the last section).

## Load sequence

| Step | Where | What happens | Mark |
|---|---|---|---|
| 1 | `src/BOOT/card_db.c:365-377` · `card_db_request_load` (`0x0884D404`) | builds `cardinfo_` + `lang_codes[cfg_get_language()]` + `.ehp`, asks its size from directory 5, sets `card_db_pack = card_db_buffer`, `card_db_ready = 0`, starts `ehfile_read_async_alias` into `card_db_buffer` with callback `card_db_loaded` | static-only |
| 2 | `card_db.c:433-437` · `card_db_loaded` (`0x0884D77C`) | read callback: sets `card_db_ready = 1` and ignores the size argument | static-only |
| 3 | `card_db.c:391-431` · `card_db_load` (`0x0884D4F8`) | returns 0 while `card_db_ready == 0`. Otherwise calls `ehp_mount(0, card_db_pack)`, then `ehp_find` for 14 tables. Eight names get the language letter from `card_db_lang_suffix` (`:380-388`), which calls `cfg_get_language()` again. Returns 1 | static-only |
| 4 | `src/BOOT/ehp.c:181-188` · `ehp_mount`, `:237-263` · `ehp_loaded` | `ehp_mount` refuses (returns 0) while another pack load is pending. Otherwise it relocates the pack once (version 2+ packs are stamped `BIND`) | static-only |

Facts about the buffer:

- **Size:** the next BOOT symbol after `card_db_buffer` is `card_db_ready` at `0x08BE8E84`. The gap is `0x120000` bytes
  (1,179,648). This size is inferred from the symbol map only.
- **No size check:** `card_db_request_load` passes the size from `ehfile_get_size` straight to the read. Nothing compares
  it with that gap. A pack larger than the gap would overwrite `card_db_ready`, `card_db_pack` and `card_db`
  (inferred; no real pack sizes were measured).

## Who starts a load, and when the language changes

All four callers are in `libtitle`. A source search of `src/` finds no other call to `card_db_request_load`. The other
modules' symbol files list it as an import, but none of their C code calls it.

| Caller | Request · completion | Context | Mark |
|---|---|---|---|
| `t_update.c:142,147` · `title_boot_update` | after `msd_open(1)` / `msd_update` | boot | static-only |
| `t_state.c:372,377` · `title_load_data` | after `msd_open(2)` | state 36, reading the save | static-only |
| `t_screen2.c:129,138` | after `msd_update() == 2` | another memory-stick step; shows the loading overlay | static-only |
| `t_lang.c:117-130` · `tlang_update` | sub 5 → 6, then polled in sub 7 | **language change** from the title menu | static-only |

The language value (`cfg_get()->lang`, `src/BOOT/deck.c:356-359`) is written in three places:

- `lang_apply` (`deck.c:361-384`), from the console region at boot (`main.c:333`)
- `save.c:45`, which keeps the language across a cleared new-game state
- `title_lang_load(1)` (`libtitle/t_gfx.c:67-75`)

In the language screen, `title_lang_load(1)` writes the new language **before** `card_db_request_load` runs
(`t_lang.c:118-119`). So the pack name and the table suffixes agree, unless the language changes again between the
request and the completed `card_db_load`. Statically, no code path does that.

Order inside the language change (`t_lang.c`):

1. **Sub 5:** if the language differs, call `title_lang_load(1)` (frees the old title-menu pack, writes the language, starts
   loading the new title-menu pack). Then call `card_db_request_load()`, set sub = 6, and turn on the loading overlay.
2. **Sub 6:** nothing happens in `tlang_update`. The step advances when the title-menu pack finishes loading:
   `title_pack_loaded` (`t_gfx.c:116-124`) does `t->sub++`.
3. **Sub 7:** `card_db_load()` is polled. When it returns 1, the overlay is turned off and the state goes to 9.

`tlang_draw` (`t_lang.c:136-150`) draws only while `sub < 5`. The loading overlay (`main.c:267-…`) was not seen to read
card text. So, statically, **nothing reads the card tables during the reload window** on this path.

## Readers that keep a pointer

Card lookups return pointers into `card_db_buffer` (names and texts) or into the property table. Most callers use the
pointer at once and fetch it again each frame. One example is `BOOT/cardinfo.c:274-287`, which calls `card_get_name` and
`card_get_desc` inside the draw code. Pointers kept across frames found in `libtitle`:

- `t_freeduel.c:94` (`tfd_populate_import`, called from `:327` after the network host list arrives) stores `card_name`
  in `TFdSeat` (`include/libtitle.h:119,184`). `t_fddraw.c:184` draws it later.
- `t_gfx.c:47-60` (`title_text` ids 117/118) does **not** keep the pointer. It formats the name into `msg_buf` at once.

I did not check modules outside `libtitle` and `BOOT` for kept pointers. They are not loaded on the title screen, which
is the only place a reload starts. That last point is inferred from the module layout, not proven.

## Evidence rows

| # | Path · symbol | Inputs | Reader → result | Writes | Expected | Observation | Mark · confidence | Open question |
|---|---|---|---|---|---|---|---|---|
| 1 | `card_db.c:365-377` · `card_db_request_load` | language | — | `card_db_pack`, `card_db_ready = 0`, buffer (async) | one static buffer | as expected | static-only · high | — |
| 2 | `card_db.c:391-431` · `card_db_load` | `card_db_ready` | 0 while pending, 1 after | 14 pointers in `card_db` | pointers rewritten only on completion | as expected | static-only · high | — |
| 3 | `card_db.c:365-377` vs `:391-431` | reload started | old pointers stay set | — | readers in the window see a half-overwritten pack | inferred from the two functions | static-only · high (logic), not reached | Whether any frame in practice reads during the window: not observed |
| 4 | `card_db.c:398` vs `ehp.c:181-188` | another pack pending | `ehp_mount` returns 0 | none | `card_db_load` ignores the result and still calls `ehp_find` | as read | static-only · medium | Whether `ehp_find` works on an unrelocated pack, and whether this overlap can happen (the title-menu pack mounts in its own callback, `t_gfx.c:121`): unresolved |
| 5 | `card_db.c:14` vs `ehp.c:181` | prototype | `card_db.c` declares `ehp_mount(int slot, void *pack)`; the definition is `ehp_mount(void (*cb)(EhpPack *), EhpPack *)` | — | `0` means "no callback", not "slot 0" | prototype mismatch (the same one in `main.c:48`, `msd.c:33`) | static-only · high | Fix only together with the matching build |
| 6 | `card_db.c:373` · `ehfile_get_size` | pack size | passed to the read unchecked | buffer and the next symbols | no bound | as read | static-only · medium (size from the symbol gap) | Real pack sizes per language: not measured |
| 7 | `t_lang.c:117-130`, `t_gfx.c:67-75,116-124` | language change | sub 5 → 6 → 7 | language, title pack, card pack | language written before the request; card text not drawn until done | as read | static-only · medium | Not reached at runtime |
| 8 | `card_db.c:380-388` · `card_db_lang_suffix` | `cfg_get_language()` at completion | table suffix | — | suffix matches the pack if the language did not change mid-load | as read | static-only · medium | — |
| 9 | `t_freeduel.c:94`, `t_fddraw.c:184` | network seat list, then a reload | kept `card_name` points at new-pack text | — | wrong text after a reload | **not reachable statically**: the language screen and free duel are separate title states | **unresolved** | Whether `tfd_clear` rebuilds the list on every entry to free duel |

## Not done, and why

- **Runtime evidence (T01, T02): not run.** No disc was used and the game was not built or started. No reload was
  observed. The window in row 3 and the free-duel case in row 9 were never reached.
- I did not measure the real `cardinfo_<lang>.ehp` sizes against the `0x120000` gap. That needs the disc.
- I did not read `ehp_find`'s behaviour on a pack that was not relocated (row 4).
- I did not audit modules outside `libtitle` and `BOOT` for kept pointers.

## Consequences for the new engine (candidates, not decisions)

These are notes for W03/W04 and contracts C07/C08. They do not change any contract:

- Load into a **new** buffer, validate it, and then publish it in one step (swap). The old table stays valid until every
  reader has let go of it. This matches the audit's "staged reload in one tree".
- Give the catalog a generation number. Any kept name, text or property must store it and must be looked up again when
  the generation changes. A test should hold a name across a reload and expect a re-lookup, not old offsets read into new
  data.
- Check the pack size against the destination before reading. Treat a refused mount as a failed load, not a success.
