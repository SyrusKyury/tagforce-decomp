# Coherence review of the duel modules

Base `7bff4c77`, branch `fix/duel-coherence`, 22 December 2026. Author: an LLM agent (Claude) at the maintainer's request.
**This is not an independent review**, and it changes no task status. No game data was used. Evidence about the original game is
static, from the C in this repository.

Every suite passed before this change. The defects appear only when modules meet, or when the original code is consulted.

## Defects corrected

| Defect | Cause | Correction and regression test |
|---|---|---|
| A summon broke the replay of random draws | `SUMMON_EVENT_KIND` and `RNGREC_KIND` were both 2; `TURN_EVENT_PHASE` used 3, the code of a hash record | One registry, `journal/duel_event_kinds.h`. A duplicated code does not compile |
| A monster in the graveyard still destroyed its target | `battle_begin_damage` rechecked the target only | The attacker is rechecked; `battle_confirm` repeats both checks before the calculation |
| 0 ATK against 0 ATK destroyed both monsters | Generic tie rule | Nobody is destroyed, as in `battle_calc.c`, `duel_088482F8` (`av > 0`) |
| The shadow comparison reported different values as equal | Values of 1278 and 1279 characters were cut before comparing | Values are compared in full |
| A duel saved right after an answer could not be restored | `duel_submit` left the id of the closed decision, which `checkpoint_restore` refuses | Found independently and fixed on `main` by #266; this change adds a write-and-restore regression test |
| `lua/register` failed under AddressSanitizer | The test did not close a sandbox | Closed. The library was not at fault |
| Modules could not be used together | Two `duel_history.h` with one guard; `DecisionRequest` and `StatusId` defined twice | `rules/history/duel_rule_history.h`, `CapturedRequest`, `StatusHandleId` |

## Added

- `duel/core/board`: the one state of a duel, a minimal duel on it, and a checkpoint of the whole state. A Tag duel restored at every
  decision ends in the same bytes as one that was never interrupted.
- Tag model: two sides share field, graveyard and life points; each of the four seats has its own hand, deck and extra deck. Evidence:
  `Duel.players[2]`, `duel_piles_swap`, `duel_tag_slot`. The rules modules that accept players 0 and 1 take sides.
- `tools/duel_check.py` and the `Duel engine` workflow: all headers in one translation unit, then every suite with sanitizers.

## Second pass: the local duels (W12-K, W12-L)

The solo and Tag duels had been merged with their own life points, turns, positions and event codes, so three versions of the same
duel existed. Now `duel/core/board` is the only one:

- `duel/bridge/local` drives a duel with the baseline AI for two or four seats. It asks `board_action_legal` what is allowed and
  holds no rules. `solo_play` and `tag_play` are its two entries.
- Partners share one field and one graveyard, as `Duel.players[2]` and `duel_piles_swap` show. W12-L gave each player a field of
  its own and marked that as unverified (U-W12L-1). The board now treats a card in a partner's own field as a broken invariant.
- The board gained the defense position (summon, DEF in battle, no attack), an event for every partner change, and a turn limit
  decided by life points. Its checkpoint format is version 2; version 1 files are refused.
- Private event codes 30 to 47 are gone. `tools/duel_check.py` refuses a numeric event code outside the registry.

- Battle damage is applied before the destroyed monsters go to the graveyard, as the Phase 7 closure of the EU module states
  (event 0x0F, then 0x16). The first version of the board did the opposite.

Behavior changes against W12-K and W12-L: the first player draws on turn 1, there is a second main phase, digests differ,
and the handoffs of both tasks describe the earlier code.

## Corrections against the knowledge base and the US code

Static evidence only (EU study in `reference/knowledge`, reconstructed US C in `src/`); nothing was observed in the running game.

| Module | Before | Now | Evidence |
|---|---|---|---|
| `summon/history` | A proper summon was forgotten when the card left the field, so revival was always refused | Looked up across incarnations | KB: runtime identity and summon history are separate |
| `rules/targets` | 4 targets at most | 31 | `duel_0884C718` in `duel_pick.c` |
| `rules/targets` | A pile target was lost when its index shifted | Found again by identity | `duel_grave_find_uid` |
| `rules/cost` | All life points could be paid | The payer must keep at least 1 | `duel_can_pay` in `rules_check.c` |
| `core/board` | Equal life points at the turn limit: draw | The duel goes on until they differ | `duel_0884D050`, `duel_08833DC0` |

Open: whether the summon fact is cleared when a card returns to the hand or deck (U-W08I-2).

## Effects and chains on the board

The rule modules that existed but were used by nothing now run inside the duel. `core/board` has three source files: `duel_board.c`
(turn, summons, attacks), `duel_board_moves.c` (life points, movement of cards, events) and `duel_board_chain.c` (activations and chain).
An effect is data (`duel_effect.h`), supplied by the catalog together with the printed facts. No code of a single card is in the engine.

| Module | What the board uses it for |
|---|---|
| `rules/chain-model`, `rules/chain-order` | spell speeds, links, resolution from the newest link |
| `rules/cost` | life points and discards, checked before the activation and paid once |
| `rules/targets` | targets held at activation and checked again at resolution |
| `rules/windows`, `rules/simultaneous` | trigger effects and their order |
| `rules/replacements` | a monster that sends cards elsewhere than to the graveyard |
| `summon/denied`, `summon/history` | special summon by an effect, revival |
| `status/model`, `status/time` | a change of ATK until the end of the turn |
| `rules/battle` | the attack stops for responses between declaration and damage |

New actions: `SET`, `ACTIVATE`, `PASS`, `CHOOSE`, `ORDER`. New journal codes 24 to 27. A tribute is now recorded as `MOVED`, not as
`DESTROYED`: the knowledge base keeps the two apart. The checkpoint format is version 4 by now; older files are refused.
The CPU duels of `bridge/solo` and `bridge/tag` play Spell and Trap cards and answer each other.

Defect found on the way: `status/checkpoint` refused to restore any state in which a deadline had already fired, so a duel saved after
the first "until the end of the turn" effect could not be loaded. Fixed, with a test.

Evidence: 15 scenario tests and random duels in which one copy is saved and restored before every decision and must end in the same bytes.
Damaged files that pass the hash are restored and played on under the sanitizers.

### More rules (second step)

- A card has up to 4 effects and 2 continuous effects. An effect may pick cards while it resolves.
- Set monsters, flip summon, position changes; continuous, equip and field cards; effects from the hand and the graveyard; tributes and
  the card itself as a cost; phase, flip and attack triggers.
- Passive rules: cannot attack, cannot change position, not targeted, not destroyed (by battle, by effects), unaffected by Spell or Trap
  cards, direct attack, two attacks, piercing, no battle damage.
- Fusion, ritual and direct special summons through `summon/solver`, `summon/materials`, `summon/special`.
- `CardCatalog.hooks`: conditions, operations and continuous values may come from a script. The board checks what a script proposes.
- Removed: the face-up summon in defense position (it was U-BOARD-4); a monster is set face down instead.

### From a card folder to a duel (third step)

- `duel/lua/effects`: the authoring interface (`Effect`, `Target`, `Cost`, `Status`, `Summon`). Data becomes plans, functions stay in Lua.
- `duel/content/compile`: valid card folders to one catalog file; the same cards always give the same bytes.
- `duel/catalog`: loads that file, runs the scripts and serves the board. A broken card is kept out without stopping the others.
- `duel/catalog/check`: one command for authors; it also plays random duels.
- `duel/bridge/session`: `duel_session_*` works: create with decks by card id, step, masked view with the legal choices, answer with receipts,
  checkpoint and restore. The stub in `bridge/header` stays as the reference of the argument checks.

Still open: nothing in the decompiled game or in a host calls `duel_session_*` yet; the importer does not produce effects for the original
cards; no trace of the original game exists to compare with; `status/grants`, `status/suspend`, `status/copy` and `state/control` are not used.

## Compatibility

- Journal codes for summons (2 to 17) and phases (3 to 16) changed. Checkpoints written by earlier development builds that hold them
  must be discarded; no released format exists.
- `duel/release/browser/expected_output.txt` was regenerated: only the checkpoint size and the state hash differ.

## Not run and still open

- wasm32 and browser builds: emsdk not available. The new golden text was compared with a native build only.
- No TF1 reference trace exists, so nothing here proves parity with the game.
- What the board does not model is listed in `duel_board.h` and `duel_effect.h`.
- Unknowns U-BOARD-3, U-BOARD-7 to U-BOARD-12, U-W08I-2 and U-W09I-2 are listed in the headers.
- Older files do not follow the clang-format profile. They were not reformatted, to avoid conflicts with work in progress.

## Reproduce

```sh
python3 tools/duel_check.py
```
