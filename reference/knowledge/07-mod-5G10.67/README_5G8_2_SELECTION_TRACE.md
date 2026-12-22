# TF1Effects 5G.8.2 — Native Selection Trace (isolated diagnostic build)

## Why this build exists

In live PPSSPP testing, the 5G.8.1 Dian Keto target-selection example correctly allows activation when a qualifying monster exists, but the native selector does not open. The Spell remains face-up on the field and the duel carries on. **5G.8.1 is not a confirmed functional selection baseline.** The last PPSSPP-confirmed implementation is 5G.8.0 Dynamic Conditions.

The existing host selection test calls slot2, slot1, slot4, slot0 in that order on the SAME zeroed context; it does not simulate PSP's actual input/UI state machine. Source inspection identifies two plausible failure points, not yet proven root causes:

* slot2 clears/rebuilds the shared pending target request every time it is called. If the engine invokes slot2 again between beginning selection and completing it, request state may disappear or be replaced.
* slot4 refuses to call the native selector if the pending request is invalid, `cardref_count > 1`, or `operand_count != cardref_count`. In the actual runtime these counters/context bits may differ from host fixtures; similarly the source-event equality check in slot1 may reject candidates after a location/phase transition.

This release deliberately **does not relax those guards**, change native return codes, force card cleanup, or fabricate a selected target. It logs *where* the observed failure occurs before selecting a fix. All behavioral code paths are unchanged.

## Install and run

Back up the working 5G.8.0 PRX. Compile the diagnostic source with the standard command (no extra flags):

```sh
mkdir -p cards/4348 && cp examples/5G8_1_4348/effect.lua cards/4348/effect.lua && make all
```

Install the resulting `TF1Effects.prx` and external script, restart PPSSPP, summon an opponent face-up monster with >= 2000 ATK, attempt to activate Dian Keto once, and stop that duel. The diagnostic logs apply ONLY to card ID 4348. Each callback is capped to a small number of records so PPSSPP logging remains usable.

Then extract:

```sh
LOG="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; LC_ALL=C grep -aE '\[TF1M\].*(5G8\.2|5G8\.1 native target READY|5G5 card=4348 runtime failure|registry groups|hook install)' "$LOG" | tail -n 130 > selection_trace.txt
```

Share `selection_trace.txt` and indicate if the target-selection UI ever appeared. The file distinguishes the following paths:

- `slot2 target_rc=...` + `TARGET_READY`: Lua produced a typed request and the native snapshot and candidates passed verification.
- `slot1 accepted=0`: candidate check is rejecting the target; the source/context fields will help identify why.
- `slot2 prior_valid=1` followed by a new `slot2`: the engine reentered feasibility and discarded the earlier request.
- `slot4` never logged: native scheduler is not calling the selector at all; further slot wiring/state analysis is needed.
- `slot4 reject PRECHECK`: failed before invoking the original selector (check `refs`, `operands`, request validity).
- `slot4 native_rc=0` with no subsequent `slot4 FINISHED`: the original selector yielded or did not complete; investigate phase/resume semantics.
- `slot4 native_rc=1` followed by `POSTCHECK`: CardRef persistence/count validation rejected the result.
- `slot4 FINISHED`, but no `slot0 RESOLVE`: the engine did not advance to resolution.
- `slot0 RESOLVE refs=0`: native selection operands were not carried forward.

The printf strings each have at most 2 format placeholders to avoid PPSSPP's previous `UNIMPL fmt` problem.

## Validation

- `python3 tests/test_5g8_1_selection.py`: PASS on this source tree (unchanged native behavior; only PSP logging added).
- The PSP-side logging branch was syntax-checked with C compiler and a minimal SDK header stub. This is **not** a true PSPDEV compilation or PPSSPP confirmation.
- `make batch-check` did **not** complete in the available host environment; it stalled during the previous 5G.8.0 conditions test. Its success cannot be claimed for this diagnostic build.

**Do not promote 5G.8.2 to the stable baseline.** After capturing the log, restore the working 5G.8.0 PRX if you want to continue playing normally.
