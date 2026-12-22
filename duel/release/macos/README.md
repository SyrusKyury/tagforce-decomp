# macOS entry of the platform matrix (W14-C)

There is no Mac in the maintainer's environment. The macOS entry is the GitHub-hosted `macos-15` runner: the same workflow
(`.github/workflows/duel-matrix.yml`) and the same runner (`duel/release/linux/matrix.py`) as the Windows entry, with the artifact
`matrix-macOS.json`. On macOS `gcc` is normally Apple clang under that name; the job prints `gcc --version` so the run shows which
compiler really built the suites. Nothing is claimed beyond what the job printed: no sanitizer, no installer, no desktop session,
no game data. The result of the first run is recorded in `docs/duel-engine/reports/W14-C/HANDOFF.md` with the run link.

## Latest full run

Run https://github.com/SyrusKyury/tagforce-decomp/actions/runs/51156201146 (2026-12-22, revision `a2fe1ca`, runner image
`macos-15-arm64` 20261215.0602): macOS 136 suites, 1148 tests, 0 failed; Linux and Windows the same numbers. The slice transcript
hash is `4fc6a5179e8bc42c` on all three and `compare.py` reports "No divergence between platforms". Earlier runs of the matrix on `main`
were cancelled because the hosted macOS runner was not assigned ("not acquired by Runner of type hosted"): that depends on the
availability of GitHub, not on the code. This evidence covers the duel suites and the slice transcript only; the game rebuilt in
wasm is not run in CI.
