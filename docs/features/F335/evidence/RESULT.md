# Result of the acceptance (F335-W07-B), 2026-12-24

The maintainer played the browser build with the mouse and closed the feature. He reported that it works, and asked for three changes in the rooms (#430).
He gave no report for each line of [ROUTES.md](ROUTES.md), so which of its lines were tried is not known.

| Part of the acceptance | State |
|---|---|
| Browser build with the mouse | played by the maintainer; "it works" |
| Each journey of ROUTES.md, line by line | no record |
| Window sizes and densities | no record on the running game; the conversion of coordinates is tested without it |
| Desktop app | no record |
| Native Linux build | no record |
| macOS | no record |
| Mouse off gives the frames of the base revision | not run on the game; fifteen screens are compared without it (`tests/pointer/integration/pads_test.py`) |
| `make verify` of the touched modules | not run; `tools/port_guard.py` shows that the original compiler reads the same text |

The maintainer closes the feature with these points open. A problem found later is a new issue. ROUTES.md stays as the list for whoever tries the other platforms.
