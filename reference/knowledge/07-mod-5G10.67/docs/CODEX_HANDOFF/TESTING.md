# Testing and validation — minimal PPSSPP work

## Environment requirements
- Fedora/Linux with `make`, Python 3, C compiler, shell and Docker + daemon; PSPDEV via `pspdev/pspdev:latest`, Linux/AMD64. Host C/Lua suites require Lua 5.4 shared library, development headers and linker (some test scripts probe `/usr/include/lua5.4`).
- Original binary supplied locally at `originals/gmodule/libduel_eng.prx`, extracted from the user's uploaded selection. The file's sha256 is enforced by the tests.
- The user **will place an EU game ISO in the root next to `Makefile`**. The ISO is NOT included in the handoff, and its actual filename must be discovered at runtime. Do not download or redistribute an ISO.

## Lightweight self-check (no Docker required)
```bash
python3 scripts/codex/verify_handoff.py
make stage-cards
make -n all
```
Verify that staging includes these five `vanilla_effect` HERO folders plus two old custom folders; no new hero GIM needed.

## Host tests (run sequentially; may need Lua5.4-dev)
```bash
python3 tests/test_5g10_67_scoped.py --original originals/gmodule/libduel_eng.prx
python3 tests/test_5g10_67_reject_observe.py
python3 tests/test_5g10_66_runtime_relocation.py --original originals/gmodule/libduel_eng.prx
python3 tests/test_5g10_64_battle.py --original originals/gmodule/libduel_eng.prx
python3 tests/test_5g10_63_end_phase.py --original originals/gmodule/libduel_eng.prx
python3 tests/test_5g10_61_release_contract.py
python3 tests/test_5g10_60_audit.py
```
Or run `bash scripts/codex/run_checks.sh` (lightweight) or `bash scripts/codex/run_checks.sh --full` (above tests, sequential). Host coverage is a simulation and does not prove live native admission.

## Build and installation (actual host, not validated by prior assistant)
```bash
make all
# results: build/TF1Effects.prx + release/PSP/PLUGINS/TF1Effects/
```
Back up old plugin, copy entire release plugin directory to the user's PPSSPP plugin location, restart PPSSPP completely, then perform **only 3 quick checks** in `TEST_RAPIDI_PPSSPP_5G10_67.md`:
1. Avian own Normal Summon → +100 LP.
2. Clayman face-up, another monster manually Flip Summoned → Clayman +300 LP.
3. Burstinatrix face-up, Special Summon another monster (prefer revival route with Premature Burial) → +200 LP **only if that producer path is reached**.

Logs expected at setup include native broker ready, `[TF1OTHER] flip_install=0` and `special_install=0` for hooked observers. `[TF1OBS] code=7/8 seen/request/queued` helps distinguish a missing producer event from G1 admission or Lua callback failure. A failure on test 3 alone is NOT proof that the DSL is wrong: the adapter covers one proven queue callsite, not every Special route.

## Autonomous PPSSPP execution (explicitly authorized by the user)
- **Do not simply delegate these tests to the user.** When the local ISO is present, locate it safely (e.g. list root ISO candidates, check actual identity/region), verify the PPSSPP/Flatpak installation, protect saves and existing plugin installation, then build using `make all` and run PPSSPP directly with the local ISO.
- Automate gameplay/setup where your environment supports it (desktop GUI tools, disposable test profiles, prepared decks or savestates, repeatable actions and log collection). Verify any PPSSPP launch options against the actual installed version. Observe LP deltas and native hooks/checks/resolves rather than relying only on process exit or boot.
- Use this emulator loop for every milestone when possible: **build → install complete plugin → restart PPSSPP → run minimal positive and negative duel cases → inspect `ppsspp-debug.log` → patch → repeat**. The user prefers 2–3 tests per milestone, but Codex should perform further tests autonomously when practical.
- If the ISO isn't there yet, the graphical environment is unavailable, or emulation cannot be scripted, record which prerequisite is missing and continue with independent reverse-engineering and host tests. Never label an unobserved game test PASS.
- Keep user-supplied game images private; do not commit, transmit, bundle, or mutate the original ISO in place.

## Required evidence for any new milestone
Record actual `make all` stdout/stderr, PRX SHA/hash, original game PRX SHA/hash, PPSSPP version, whether installed entire plugin tree, logs around hook install and duel, exactly which 2–3 actions were tested, LP before/after, plus a PASS/FAIL/UNKNOWN status. Never present simulated host execution as confirmed PSP gameplay.
