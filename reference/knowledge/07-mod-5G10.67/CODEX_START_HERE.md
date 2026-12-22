# TF1Effects — Porting handoff to Codex

**As of 2026-11-14: milestone 5G10.67 source ready; PPSSPP/PSPDEV verification for this milestone pending.** The last *specific* native-runtime confirmation was Normal/Flip/Special and Standby in earlier milestones; 5G10.66 received an informal user smoke-test only. Do not read the new 5G10.67 host tests as PPSSPP confirmation.

## What you have
- Full **5G10.67 source tree** and active HERO vanilla sample scripts, PSP build rules, historical reports, host tests, native MIPS helpers, and included upstream library files.
- All **22 original PRX files** from the user-provided original game extraction, in `originals/gmodule/`, plus the binary `originals/database/` files. The critical EU `libduel_eng.prx` hash is `6867fb17d48479a429cb71b660daa7ebb8e4be90e0a63c2f4c619ceaa54bcf91`.
- In the **PRIVATE COMPLETE** edition: `originals/USER_SUPPLIED_ORIGINAL_SELECTION.zip`, the exact full source upload with `card/`, `database/`, `duel/`, `duelsys/` and `gmodule/`. Extract only if research needs extra original assets.
- Guidance in `AGENTS.md` and `docs/CODEX_HANDOFF/`, plus original milestone reports.

## Immediate commands (Fedora/Linux)
```bash
python3 scripts/codex/verify_handoff.py
make stage-cards
make -n all
# If installed: host C compiler + Lua 5.4 development files
python3 tests/test_5g10_67_scoped.py --original originals/gmodule/libduel_eng.prx
python3 tests/test_5g10_67_reject_observe.py
# PSPDEV/Docker (requires Linux/AMD64 image and running Docker daemon)
make all
```
`make all` must be launched from the root (the directory containing `Makefile`). It builds a PRX and stages five vanilla Elemental HERO scripts and two historical custom card directories. The original PRXs are **research references**, not the output of `make all` and are not copied to the PPSSPP plugin directory.

## PPSSPP on Fedora
Install **the entire** `release/PSP/PLUGINS/TF1Effects/` tree (including `TF1Effects.prx` and `cards/`) into the PPSSPP sandbox's PSP/PLUGINS tree, backing up the previous known-working build. Read `TEST_RAPIDI_PPSSPP_5G10_67.md`: only three initial tests. PPSSPP Flatpak log usually lives at:
`$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log`.

## User-provided ISO and autonomous PPSSPP testing
The user **will manually put their own EU game ISO beside this `Makefile`**, in the project root. That ISO is intentionally **not included** in the handoff. Codex is expressly authorized to locate that local ISO, run PPSSPP (including Fedora Flatpak where applicable), build/install the plugin, run real duels and inspect logs **autonomously**. Preserve existing saves/settings and the prior working PRX; do not fetch a game image online, upload it, alter it in place or add it to release archives or Git.

This changes the validation workflow: **try runtime testing yourself** before asking the user for help. See `AGENTS.md`, `docs/CODEX_HANDOFF/TESTING.md`, and the autonomous-testing section in `docs/CODEX_HANDOFF/CODEX_NEXT_PROMPT.md`.

## Start research here
- `docs/CODEX_HANDOFF/STATUS_AND_ROADMAP.md`: exact validated vs unvalidated functionality.
- `docs/CODEX_HANDOFF/NATIVE_RE_MAP.md`: original PRX hash, offsets, event map, original collectors and pending reverse engineering.
- `docs/CODEX_HANDOFF/KNOWN_BUGS_AND_GUARDS.md`: hard-won failures and architectural invariants.
- `docs/CODEX_HANDOFF/TESTING.md`: tests and next three PPSSPP steps.
- `docs/CODEX_HANDOFF/BINARY_PROVENANCE.md`: inventory, hashes and private-asset handling.
- `docs/CODEX_HANDOFF/CODEX_NEXT_PROMPT.md`: ready-to-paste first task for Codex.

## Missing source material
The user-provided original selection is **not a full game ISO** and contains **no EBOOT.PBP**. The user will separately supply an ISO in the project root at execution time; do not expect it inside this ZIP. PSPDEV toolchain, a running PPSSPP process, the user's emulator installation, runtime logs, saves and any built PRX were not included in the handoff. Do not pretend otherwise.
