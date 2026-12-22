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

## Compatibility

- Journal codes for summons (2 to 17) and phases (3 to 16) changed. Checkpoints written by earlier development builds that hold them
  must be discarded; no released format exists.
- `duel/release/browser/expected_output.txt` was regenerated: only the checkpoint size and the state hash differ.

## Not run and still open

- wasm32 and browser builds: emsdk not available. The new golden text was compared with a native build only.
- No TF1 reference trace exists, so nothing here proves parity with the game.
- `duel_session_*` still answers `DUEL_NOT_IMPLEMENTED`. The board is the state it can own.
- The board has no sets, position changes, Spell or Trap cards, chains, special summons or hand limit. Cost payment (`CostPool`) and
  Lua life-point operations (`ops_apply`) still take life points as arguments: their callers must pass the board's values.
- Unknowns U-BOARD-1 to U-BOARD-3 and U-W09I-2 are listed in the headers.
- Older files do not follow the clang-format profile. They were not reformatted, to avoid conflicts with work in progress.

## Reproduce

```sh
python3 tools/duel_check.py
```
