# Native random discard and Deck/Graveyard exchange — 2026-11-15

Status: **static verified + host-only**, no new PPSSPP validation. The SDK
already implements both operations in `src/tf1_resolution_inputs.c`; this audit
establishes their contracts before a Lua operation exposes them.

## Local REA evidence

Actual official REA 6.9.0 `inspect-with-objdump` Evidence:
`ev_613d8eb44863218925f1b2bb5293983dc3306a09f7dbda30a77096df0ab34115`.
Saved locally as
`build/evidence/5g10_70/rea-hand-exchange-disassembly-full.json`.
The provider is the local caller-selected PSPDEV `psp-objdump` command, wrapped
by `build/analysis/psp-objdump-hand-exchange`. It uses the project's container
launcher with `--network none --read-only` and a read-only project mount. The
original is never executed or uploaded. REA marks the executable implementation
as unverified; this is not a Ghidra/decompilation result.

Exit status is 0, completion is complete, output is untruncated, and the
artifact hash is unchanged:
`6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
`tools/audit_hand_exchange.py` checks 71 exact instruction/table anchors, two original
registration records, and optionally every objdump instruction against ELF
LOAD-mapped original bytes. Its required REA windows include positive and
negative cases below.

```bash
python3 tools/audit_hand_exchange.py originals/gmodule/libduel_eng.prx \
  --rea-evidence build/evidence/5g10_70/rea-hand-exchange-disassembly-full.json
python3 tests/test_hand_exchange_contract.py \
  --original originals/gmodule/libduel_eng.prx \
  --rea-evidence build/evidence/5g10_70/rea-hand-exchange-disassembly-full.json
```

Both commands PASS. The test without `--original` runs the host contract in an
independent temporary directory, with `-Wall -Wextra -Werror`.

## Random hand discard

`+0x47884` returns 15 random bits: `+0x478B4 = 0x7C627400` extracts bits16..30.
`+0x478B8(n)` calls it at `+0x478C4`, retains `n` in `s0`, multiplies at
`+0x478CC`, and shifts right15 at `+0x478DC = 0x000213C2`.
For a valid small positive hand count this produces an index in `[0,n)`.

An original native caller loads hand count at `+0x2E740`, skips an empty hand
at `+0x2E744`, invokes RNG at `+0x2E74C`, stores the result in `s2` at
`+0x2E758`, and passes it as `a1` at `+0x2E7CC` to `+0xC37E8` at
`+0x2E7D0`. This is direct evidence for random **index selection**, rather than
random card ID or physical serial selection.

`+0xC37E8(player, handIndex, opposingCause)` normalizes the third argument to
boolean at `+0xC3800`, obtains the indexed hand descriptor with
`D761C(player,0x0B,index)` at `+0xC3808`, and invokes the native movement helper
`+0xC31CC` with `a3=0x0E`, `t0=1`, `t1=0` at `+0xC381C..+0xC3828`.

The positive original registration is Morphing Jar, ID4597, whose six words at
**file offset** `0x10515C` are `[4597,0x7CB08,0,0,0,0]`. Within that native
resolver, `+0x7CBA4` discards from the controller with `a2=0`; `+0x7CBEC`
discards from `1-controller` with `a2=1`. Thus the SDK's
`player != get_effect_controller(ctx)` cause routing matches native behavior
for both controllers. This does not import Morphing Jar's complete effect.

Counterexample: this is not generic send-to-Graveyard. In `+0xC31CC`, `t0=1`
selects native event `0x1D` at `+0xC321C`; `t0=0` selects `0x1E` at
`+0xC3220`. Replacement/destination handling and original card-specific
responses remain in that native helper. A successful SDK return means the
native effect was requested, not that a Graveyard destination was observed.

Safe Lua exposure: one effect-time random discard, defaulting to the effect
controller with an explicit optional opponent. Keep the SDK's empty-hand,
player, engine and random-index checks. It is neither an activation cost nor
an arbitrary selected-card send-to-Graveyard operation.

## Both-player Deck/Graveyard exchange

The original Exchange of Spirit registration (ID5360) at **file offset**
`0x1025AC` is `[5360,0x8D684,0,0x70E3C,0x5C3F8,0]`. Its resolve slot calls
`+0xC066C()` at `+0x8D68C` without preparing arguments.

`+0xC066C` first retains native special-card cleanup: the loops at `+0xC0744`
and `+0xC0844` each iterate both players. It queues command `0x5B` at
`+0xC0850..+0xC0860`, then calls the native shuffle routine `+0xC05F8` for the
current player and `1-current` at `+0xC0868` and `+0xC087C`.

Command implementation `+0xD6A40` calls `+0xE9810(0)` at `+0xD6A70` and
`+0xE9810(1)` at `+0xD6A78`. The latter exchanges descriptors at player-state
offsets `+0x3A0` and `+0x710` using `+0xDE650` at `+0xE988C`; count pointers
are module `+0x10E4FC` and `+0x10E500` plus `4012*player`. Stores
`+0xE98A0 = 0xAE910000` and `+0xE98A4 = 0xAE530000` exchange those counts.

The command-to-implementation link is independently checked: dispatcher
`+0xCD8E0` masks the command to 12 bits, `+0xCD8E4` bounds it below104,
and `+0xCD8F0..+0xCD904` indexes module table `+0x10A21C` with `command*4`.
Entry `+0x10A388 = +0x10A21C + 0x5B*4` contains `0x000CDEAC`; instruction
`+0xCDEAC = 0x0C035A90` calls `+0xD6A40`. The dispatcher has separate actual
REA Evidence `ev_a98cf1a8745306659f9ee353116ff8f054f6eb376d31536c81511c8075c34d36`,
saved in `build/evidence/5g10_70/rea-hand-exchange-router.json`, exit0 and
untruncated. The jump-table data word is verified directly from the original.

Counterexample: the **original activation condition** is a distinct slot.
`+0x70E3C` compares ID5360 at `+0x70E4C`, selects 15 at `+0x70E54`, and checks
the **controller's** Graveyard count. It does not implement the SDK's
both-Graveyards-nonempty guard. The original LP preparation is also separate:
slot3 `+0x5C3F8` calls `+0x5B564` and then `+0xBD2E8`. Neither activation
condition nor payment is part of the no-argument `+0xC066C` operation.

Safe Lua exposure: an explicit both-player operation, with no player selector,
no implicit LP payment and no imported 15-card requirement. Retain the SDK's
nonempty Graveyard check for **each** player to avoid an empty replacement
Deck. It must not be described as exchanging only the controller's zones.

## Host coverage and remaining limits

`test_hand_exchange_contract` covers both controllers and both recipients,
RNG index0/last/out-of-range, empty/unavailable hands, invalid players/null
context, engine absence/overflow, independent empty/unavailable Graveyards,
and both Graveyards containing one card. The one-card case confirms that the
SDK does not silently import the original 15-card activation requirement.
The fixture contains no LP payment callback.

Native RNG distribution, event admission/response, destination replacements,
cleanup animation timing, real shuffles and final Deck/Graveyard contents
remain **runtime pending**. No summon-method classification is inferred.
