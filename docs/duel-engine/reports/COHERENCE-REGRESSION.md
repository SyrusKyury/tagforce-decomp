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

## Compatibility

- Journal codes for summons (2 to 17) and phases (3 to 16) changed. Checkpoints written by earlier development builds that hold them
  must be discarded; no released format exists.
- `duel/release/browser/expected_output.txt` was regenerated: only the checkpoint size and the state hash differ.

## Not run and still open

- wasm32 and browser builds: emsdk not available. The new golden text was compared with a native build only.
- No TF1 reference trace exists, so nothing here proves parity with the game.
- `duel_session_*` still answers `DUEL_NOT_IMPLEMENTED`. The board is the state it can own.
- The board has no face-down sets, position changes after the summon, Spell or Trap cards, chains, special summons or hand limit. Cost payment (`CostPool`) and
  Lua life-point operations (`ops_apply`) still take life points as arguments: their callers must pass the board's values.
- Unknowns U-BOARD-3, U-BOARD-4, U-BOARD-7, U-W08I-2 and U-W09I-2 are listed in the headers.
- Older files do not follow the clang-format profile. They were not reformatted, to avoid conflicts with work in progress.

## Reproduce

```sh
python3 tools/duel_check.py
```
