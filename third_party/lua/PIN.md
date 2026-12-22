# Vendored Lua

| Field | Value |
|---|---|
| Version | 5.4.9 |
| Origin | https://www.lua.org/ftp/lua-5.4.9.tar.gz |
| Tarball size | 373429 bytes |
| Tarball SHA-256 | `2335b6c582a52654f94612bf10d2f4672805d05329aa6568b1d8cd9e5c6fb8e6` (computed after download; equals the value printed on https://www.lua.org/ftp/ on the day of vendoring) |
| Licence | MIT, see `LICENSE` |
| Patches | none: the files under `src/` are byte for byte those of the tarball |
| Left out | `lua.c`, `luac.c` (stand-alone programs), `lua.hpp`, `Makefile` |

To verify: download the tarball, check the hash above, and `diff` each file of `src/` against `lua-5.4.9/src/`.
To upgrade: replace the files from a new tarball, update this table, rerun `duel/lua/vm-native/run_tests.py`.
The decision record is `duel/lua/vm-decision/DECISION.md`. Only the libraries it allows are opened by the host wrapper;
the other library files are compiled but never registered (`loslib`, `liolib`, `loadlib`, `ldblib`, `lcorolib`).
