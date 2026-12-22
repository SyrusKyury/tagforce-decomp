# macOS entry of the platform matrix (W14-C)

There is no Mac in the maintainer's environment. The macOS entry is the GitHub-hosted `macos-latest` runner: the same workflow
(`.github/workflows/duel-matrix.yml`) and the same runner (`duel/release/linux/matrix.py`) as the Windows entry, with the artifact
`matrix-macOS.json`. On macOS `gcc` is normally Apple clang under that name; the job prints `gcc --version` so the run shows which
compiler really built the suites. Nothing is claimed beyond what the job printed: no sanitizer, no installer, no desktop session,
no game data. The result of the first run is recorded in `docs/duel-engine/reports/W14-C/HANDOFF.md` with the run link.
