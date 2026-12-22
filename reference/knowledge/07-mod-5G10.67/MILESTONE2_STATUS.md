# TF1Effects New Cards — Milestone 2A (2026-10-28)

**Delivered:** real, guarded EBOOT image-routing *proof source* plus host test.
**Not delivered:** custom-image replacement, new-card activation, PPSSPP-proven
runtime behavior, or native PRX build (PSPDEV/Docker unavailable here).

## Changes

- `include/tf1_image_probe.h`: exact EU EBOOT positions, gate and hook plan.
- `src/tf1_image_probe.c`: donor-ID resolver and bounded debug sampling.
- `src/tf1_image_probe_bridge.S`: MIPS ABI-preserving assembly trampolines.
- `src/main.c`: separate optional image hooks; dual guard and rollback.
- `Makefile`, `Makefile.psp`: opt-in `IMAGE_PROBE`, `IMAGE_SWAP_TEST` flags.
- `tests/test_image_probe.c`: host tests of IDs, fallbacks, guards and jumps.
- `tools/audit_image_probe.py`: EU-original SHA/byte and CIP donor validator.
- `vendor/pspmodbase`: recovered four original required vendor sources that
  were unintentionally missing from Milestone 1 distribution.

## Static verification performed

- Original EU EBOOT SHA verified; exact first 8 bytes at both patch sites match.
- Vanilla Italian `cardh_i.cip` and `cardm_i.cip`: 4348 and 4349 both have
  existing index entries (not invented).
- MIPS `.S` assembled successfully with `clang -target mipsel-unknown-linux-gnu`
  (checks assembly syntax only; it is not a PSP SDK build).
- `make host-test`: PASS, existing suite plus image probe tests.

## How to use

See `docs/IMAGE_PROBE_MILESTONE2.md` for build commands, two-stage PPSSPP test
(compatible no-op observation first, donor swap second), and limitations.

By default `IMAGE_PROBE=0`; no new EBOOT hook is installed. Card ID 4661 is
still an authoring fixture and cannot yet be used in the game.
