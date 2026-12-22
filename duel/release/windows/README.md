# Windows entry of the platform matrix (W14-B)

There is no Windows machine in the maintainer's environment. The Windows entry is therefore the GitHub-hosted `windows-latest`
runner: `.github/workflows/duel-matrix.yml` runs `duel/release/linux/matrix.py` (the same discovery and runner as the Linux entry)
there and uploads `matrix-Windows.json` as an artifact. What a run shows is exactly what the job printed: the suites that passed,
the suites that failed with their output tail, the Python and gcc versions of the runner. Nothing else is claimed: no sanitizer,
no second compiler, no installer, no game data and no run of a real Windows desktop session.

Reproduce locally on a Windows host with Python 3.11+ and gcc on the PATH:

    python duel/release/linux/matrix.py --json matrix-Windows.json

The result of the first run is recorded in `docs/duel-engine/reports/W14-B/HANDOFF.md` with the run link.
