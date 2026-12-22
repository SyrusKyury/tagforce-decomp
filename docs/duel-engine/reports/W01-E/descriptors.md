# W01-E · The four descriptor tables, the kind 0x23 exception and the presence query (U05, U06)

- Claim: SyrusKyury/tagforce-decomp#10 · branch `agent/W01-E` · base SHA `f4971c16`
- Edition: US (ULUS-10136), decompiled C source in this repository. No EU offsets were used.
- Method: **static source reading only**. No game data was opened, no build was made and the game was not run. Every
  row is marked `static-only`, `inferred` or `unresolved`. Nothing is marked `observed-US`. The table *contents* live in
  the game's data and are not in this repository, so nothing below says what any card's descriptor does.
- Line numbers refer to the base SHA, all in `src/libduel_eng/card_desc.c` unless another file is named.

## Summary

1. A card descriptor (`DuelCardDesc`, 0x18 bytes, `card_desc.c:8-15`) is an id plus five optional handlers: `resolve`,
   `target`, `cond`, `fn10` and `fn14`. The meaning of `fn10` and `fn14` is not named in the source and is
   **unresolved**.
2. There are four tables, chosen by the 2-bit field `DuelAct.b3_4` (`duel.h`):

   | `b3_4` | Table | Symbol address | Entries |
   |---|---|---|---|
   | 0 | `duel_desc_main` | `0x08907FB4` | `0x2FC` (764) |
   | 1 | `duel_desc_1` | `0x0890C76C` | `0x1C6` (454) |
   | 2 | `duel_desc_2` | `0x0890F214` | `0xAF` (175) |
   | 3 | `duel_desc_3` | `0x08910294` | `0xD5` (213) |

   1606 entries in all. The counts are literals in `duel_card_desc` (`card_desc.c:50-72`); the source does not tie them to
   the data, so a table in a custom build that has a different length must change the literals.
3. **The kind 0x23 exception:** only inside `case 2` (`card_desc.c:59-66`), an action whose `kind` is `0x23` is looked up in
   the **main** table instead of table 2. There is **no fallback** in either direction: an id of table 2 is invisible
   to a kind-0x23 action, and a missing id in the main table does not retry table 2.
4. **Every query goes through the same lookup** (`duel_card_desc`), so the exception applies to the handlers, the
   presence queries and the target counters alike. There is one exception to that: `duel_0884E340(id)` fixes `b3_4 = 3`
   and zeroes the rest, so it looks in table 3 only and never meets the exception (`card_desc.c:88-95`).
5. **The presence query and the behaviour disagree for resolve.** `duel_0884EC10` (resolve) has an early special case
   that runs **before** the lookup. `duel_0884ECD4` (the presence query) has not. See "U06" below.
6. **Counterexample (required by the part):** an action with `b3_4 == 2` and `kind == 0x23` for a card that has a
   descriptor in table 2 but none in the main table. Presence of `cond`, `target`, `fn10`, `fn14` and `resolve` all read
   *absent*, every default is taken, and the card's table-2 handlers are never called. A custom engine that replaces
   only "the handler found in the table the action names" would mis-handle it. `static-only` (the table contents are not
   in the repository, so the existence of such a card is not shown).

## Lookup (`duel_card_desc`, `card_desc.c:43-86`)

| Point | Source | Mark |
|---|---|---|
| Table by `b3_4`: 0, 1, 2, 3 | `card_desc.c:50-72` | static-only |
| The `switch` has no `default`. `b3_4` is 2 bits wide, so all four values are covered; `t` and `n` are never read uninitialized | `card_desc.c:50-72`, `duel.h` | inferred |
| Binary search for the first entry whose `id` is not below the requested id | `card_desc.c:73-80` | static-only |
| Match test reads `t[lo]` **after** the loop | `card_desc.c:82` | static-only |
| Returns the entry, or 0 | `card_desc.c:83-85` | static-only |

Two remarks, both about what the source cannot show:

- **Sortedness.** The search is only correct if every table is sorted by ascending `id`. The tables are data, so the
  source cannot prove it. `unresolved`; a reviewer with the local binary can check it.
- **One entry past the end.** When the requested id is larger than every id in a table, the loop ends with `lo == n` and
  `t[lo]` reads the element at index `n`, one entry beyond the counted size. The symbol addresses in `symbols/libduel_eng.txt`
  show that each of the first three tables is followed by exactly one 0x18-byte slot before the next table
  (`main` ends at `0x0890C754` and `duel_desc_1` starts at `0x0890C76C`; `1` ends at `0x0890F1FC`, `2` at `0x0891027C` and
  `3` starts at `0x08910294`). `inferred`: that slot is a terminator or padding, so the read does not leave the data.
  `unresolved`: its contents, and what follows table 3 (ends at `0x0891168C`).

## What each query does when something is missing

| Function (line) | Handler used | If no descriptor, or no handler | Mark |
|---|---|---|---|
| `duel_0884E398` (`:97`) | `cond` | returns **1** | static-only |
| `duel_0884E3E4` (`:107`) | `target`, one `(player, zone)` | returns 1; sets `duel_targeting_off = 0` before the call | static-only |
| `duel_0884E440` (`:120`) | `target` | returns 1; sets `duel_targeting_off = 1` during the call and **0 after** | static-only |
| `duel_0884E4A0` (`:137`) | `target` over all `(p, z)` | returns `-1` (all bits) | static-only |
| `duel_0884E4E4` (`:147`) | same, with targeting off | returns `-1` | static-only |
| `duel_0884E5E0`, `duel_act_0884E7E8`, `duel_act_0884E898`, `duel_0884E948` | `target` counted over all zones, monster zones 0-4, spell zones 5-10, or one player | returns 0 | static-only |
| `duel_0884E9E8` (`:293`) | `cond`, then "is there a legal target" | returns 1 | static-only |
| `duel_0884EB10` / `duel_0884EB90` | `fn10` / `fn14` | returns **1** | static-only |
| `duel_0884EC10` | `resolve` | returns **0** | static-only |

Defaults are not symmetric: a missing `cond`, `fn10` or `fn14` answers 1 ("allowed"), a missing `resolve` answers 0 ("did
nothing"). `inferred`: an unknown card is therefore *activatable* but its effect *does nothing*. A custom card that
registers only some handlers gets these defaults silently.

`duel_0884E9E8` (`:293-333`) is the combined test. It sets the global `duel_w_089147DC` to the action around each handler
call and restores it afterwards on every path read. It returns 0 if `cond` returns 0, returns 1 if `cond` returns more
than 1, and otherwise returns 1 when `target` accepts any of the 22 `(p, z)` pairs, 0 when it accepts none, and 1 when
there is no `target`. `static-only`.

The target counters pass `p` in `0..1` and `z` in `0..10`; the mask functions pack a hit as `1 << (z + p * 16)`
(`duel_0884E538`, `:162-176`). The skip argument of `duel_0884E698` is `(unsigned short)(p | z << 8)`, compared with
`-1` meaning none.

## U06: the early special case and the presence query

`duel_0884EC10(a, b)` (`:369-385`):

1. if `a->b4_5` is set and the **next** action in memory, `a[1]`, has id `0x1975`: when `a->b4_2` is clear it calls
   `duel_088327F8(1 - a->player, 1, 1)`, sets `a->b4_3 = 1` and returns 0 — **without** looking up a descriptor;
2. otherwise looks up the descriptor and calls `resolve(a, b)` if present, else returns 0.

`duel_0884ECD4(a)` (`:387-392`) answers only `d != 0 && d->resolve != 0`. So for an action that meets the condition of
step 1, resolve **does something** (it writes `b4_3` and may call `duel_088327F8`) while the presence query can say
**absent**. A hook that replaces only `resolve`, or a check that uses the presence query to decide whether to run resolve,
would skip step 1. `static-only`.

Two things are unresolved: what `a[1]` is (the code reads the element after `a`, so `a` is assumed to be an element of an
array; whether every caller passes such an element is a W01-F question) and what `duel_088327F8` does.

## The `fn10` identity test (`duel_0884ED08`, `:394-497`)

For `b3_4` equal to 0 or 3 the function returns **0 at once**. For 1 and 2 it looks up the descriptor and returns 1 if
`fn10` is one of eight named handlers (`duel_088619FC`, `…D44`, `…3060`, `…47E8`, `…57D8`, `…6A3C`, `…81A8`, `…6608`
by address) or if the card id is one of about 30 listed ids, some only for a given `kind` or `idx`. This compares
**function pointers by identity**. A custom handler is never equal to one of them, and a wrapper around an original
handler is not either. `static-only`. What the predicate means is `unresolved`: the source has no name for it.

## Counterexamples and gaps

- **C1:** `kind 0x23` in table 2 (summary item 6). `static-only`.
- **C2:** `resolve` presence versus behaviour for the `0x1975` case (U06). `static-only`.
- **C3:** a pointer-identity predicate (`duel_0884ED08`) that a wrapper or a replacement handler defeats.
- **G1:** sortedness and the entry after each table. Needs the local binary. Command for a reviewer:
  with the local converted module (`build/elf/libduel_eng.elf`), read the ids of each table from its symbol address
  and compare them; do not copy the values into the repository.
- **G2:** the meaning of `fn10`, `fn14` and `target`'s `p`/`z` contract beyond what the callers pass.
- Nothing was run. T01 and T02 are not run.
