# W01-F · Callers of the descriptor resolution and their prototype mismatches (U07)

- Claim: SyrusKyury/tagforce-decomp#11 · branch `agent/W01-F` · base SHA `f4971c16`
- Edition: US (ULUS-10136), decompiled C source in this repository. No EU offsets were used.
- Method: **static source reading only**. No game data was opened, no build was made and the game was not run. Every row
  is marked `static-only`, `inferred` or `unresolved`. Nothing is marked `observed-US`.
- Line numbers refer to the base SHA. Read [W01-E `descriptors.md`](../W01-E/descriptors.md) first: it defines the
  lookup and the defaults of each query.

## Summary

1. `duel_0884EC10(a, b)` is the **resolve** entry of the descriptor lookup (`src/libduel_eng/card_desc.c:369`). Its
   definition is `int duel_0884EC10(DuelAct *a, int b)`. It has **three call sites** in the source, and each one sees a
   different declaration:

   | Call site | Line | Declaration the file sees | What the caller does with the result |
   |---|---|---|---|
   | chain resolution, `duel_08850F44` state 6 | `chain_resolve.c:360` (declared `:21`) | `int (DuelAct *a, DuelAct *prev)` | stores it in `duel_chain.card_step` |
   | pick-an-effect step machine, `duel_08834234` | `ai_08832B54.c:623` (declared `:89`) | `int (DuelAct *a, DuelAct *b)` | stores it in `duel_step` |
   | "borrow another card's effect", `duel_088A1D64` | `effects_088A1904.c:188` (declared `:24`) | `void duel_0884EC10();` (**unprototyped and void**) | **drops it** |

2. The second parameter is `DuelAct *` in the callers and `int` in the definition. On the PSP and on wasm32 both are 32
   bits, so the generated call is the same. The disagreement is in the *meaning*, not in the machine code: the
   definition's `int b` is what the handlers receive through the `resolve` pointer
   (`DuelCardDesc.resolve` is `int (*)(DuelAct *a, int b)`, `card_desc.c:9`), and the source mixes both spellings for
   handlers (see "Handler signatures").
3. **The result of resolve is a step number, not a success flag.** The handlers `switch (duel_step)` and return the next
   step (for example `return 0x7F`, `effects_088A1904.c:102`), or 0 when done. `duel_chain.card_step` is the same word
   as `duel_step` (the comment at `duel.h:184` says so). So a caller that drops the result (the third row) discards the
   handler's request for another step.
4. **Counterexample (required by the part):** `duel_088A1D64` (and `duel_088AF0DC`, the same pattern for the `fn14` test)
   temporarily writes `a->id = b->id`, calls the descriptor function, and writes the **constant** `a->id = 0x183E` back.
   The original id of `a` is not saved. The call has no declaration that would let the compiler warn about a dropped
   `int`, and the step number it returns is lost. A callback added in the middle (a hook around `resolve`) would see
   an action whose id is `b`'s for the duration of the call, and the id after the call would be `0x183E` whatever it was
   before. `static-only`.

## The three call sites in detail

**Chain resolution** (`chain_resolve.c:100-120` and `340-370`). `a` is the link being resolved
(`duel_chain.acts[duel_chain.unk480 - 1]`) and `prev` is the link before it, or 0 when it is the first
(`:113-117`). In state 5 the engine sets `duel_chain.resolving = a`, `card_step = 0x80` and clears the target and counter
words. In state 6 it calls `resolve` **every frame** until it returns 0, skipping the call when `duel_0884F038(a) != 0`
(an unnamed test). So the handler's state is the global `duel_step`, not an argument. `static-only`.

**The pick-an-effect machine** (`ai_08832B54.c:605-633`). `a` is `&duel_chain.acts[duel_chain.len]`, **the slot after the
last link**, not a link that is on the chain. `prev` is the link before it, with the extra rule that `prev` is 0 when its
id is 0 (`duel_08834120`, `:572-578`, applies it; `duel_08834234` does not). It sets `duel_w_089147DC = a`, calls
resolve and stores the result in `duel_step`. It is reached through `duel_0883432C` when `duel_ev_flags.b6` is set
(`:654-656`); the same dispatcher runs the `fn10` and `fn14` tests (`:558`, `:592`) and the choosing steps. The file header calls it the step machine that lets "the player or the computer choose"; the audit calls this
path *CPU evaluation*. `inferred`: the name. `unresolved`: whether it is a **dry run**. The source does not mark it so,
and the handlers it calls mutate the duel (they call functions such as `duel_088C4604` and `duel_088C87A8` with the
action's player and zone), so there is **no evidence of isolation from real writes**. This is the point the audit
asks to test for "unintended writes". `static-only`.

**Borrowing** (`effects_088A1904.c:185-190`, `effects_088A8B94.c:2601-2606`). Two helpers run another card's descriptor
under the borrowing card's action: `a->id = b->id; <call>; a->id = 0x183E`. The second one calls
`duel_0884EB90(a, (int)b)`, **with a cast** (`effects_088A8B94.c:2604`): its file declares `duel_0884EB90` with an `int`
second parameter (`:2440`), while `ai_08832B54.c:88` declares it with a `DuelAct *`. This is the cast the audit warns
not to add.

## Prototype disagreements for the descriptor functions

The definitions are in `card_desc.c`. "Others" are the number of files that declare the same prototype as the
definition (`(DuelAct *a, int b)`).

| Function | Definition | Declared differently in | Notes |
|---|---|---|---|
| `duel_0884EC10` (resolve) | `(DuelAct *a, int b)` → `int` | `chain_resolve.c:21`, `ai_08832B54.c:89` (`DuelAct *`); `effects_088A1904.c:24` (`void …()`) | the three call sites above |
| `duel_0884EB10` (fn10) | `(DuelAct *a, int b)` | `ai_08832B54.c:87` (`DuelAct *`) | the call is at `:558` (in `duel_08834020`), with `prev` |
| `duel_0884EB90` (fn14) | `(DuelAct *a, int b)` | `ai_08832B54.c:88` (`DuelAct *`); `effects_088A8B94.c:2440` agrees; its call at `:2604` casts | |
| `duel_0884E398` (cond) | `(DuelAct *a, int b)` | `effects_088A3430.c:50` (`int duel_0884E398();`, unprototyped) | caller `:269` passes `(a, b)` |
| `duel_0884E9E8` (combined test) | `(DuelAct *a, int b)` | `effects_0886AAB4.c:13` (`DuelAct *b`); 19 other files agree with the definition | the caller at `:107` returns it directly |
| `duel_0884ECD4`, `duel_0884EB5C`, `duel_0884EBDC` (presence) | `(DuelAct *a)` | none | declared once each |

`unresolved`: whether a **handler** that receives `b` uses it as a pointer or as an integer. The source has 31 files that
declare a handler as `(DuelAct *a, DuelAct *b)` and 636 declarations with `(DuelAct *a, int b)`; this report did not
check which uses belong to descriptor handlers and which to other helpers.

## Handler signatures

The table in `card_desc.c` stores the five handlers as function pointers of **different types**: `resolve`, `cond`,
`fn10`, `fn14` take `(DuelAct *, int)`, `target` takes `(DuelAct *, unsigned int, int)`. A handler written with the
other spelling of its second parameter is accepted in a C89 build because both are 32 bits. In a **strict C17** build
(the standard of the new module, `C-ENGINEERING-STANDARD.md`), assigning `int (*)(DuelAct *, DuelAct *)` to
`int (*)(DuelAct *, int)` is a constraint violation. `inferred`: no strict build of this code exists.

## Conclusions for a hook

1. **Do not call the descriptor function through the file's own declaration.** Use the definition's prototype, and do not
   add a cast.
2. **Intercept below the early special case.** The resolve function has one (`a[1].id == 0x1975`, W01-E), so a hook placed
   on the handler pointer is skipped for that action.
3. **Carry the step result.** The third call site discards it. A wrapper that returns the step must not be used there
   without changing that caller. An evaluation-only mode cannot be assumed isolated from writes.
4. **Do not use the borrowing helpers as a model.** They overwrite `a->id` with a constant.

## Counterexamples and gaps

- **C1:** `a->id = 0x183E` restore after a borrowed call (summary item 4). `static-only`.
- **C2:** dropped step number at `effects_088A1904.c:188`. `static-only`.
- **C3:** the cast at `effects_088A8B94.c:2604`. `static-only`.
- **G1:** whether the pick-an-effect path is isolated from real writes (`duel_08834234`). `unresolved`.
- **G2:** whether the first-link case `prev == 0` is valid for every handler that reads `b`. `unresolved`.
- **G3:** the real callers of the presence queries (`duel_0884EB5C`, `duel_0884EBDC` are used in `ai_08850164.c`;
  `duel_0884ECD4` in `effects_0886AAB4.c`). `unresolved`: not read.
- Nothing was run. T02 is not run.
