# Vendored stb_image

| Field | Value |
|---|---|
| Version | 2.34 |
| Origin | https://github.com/nothings/stb, commit `21866938dc8288aec83f31bb02e655a0d3847cd7` |
| SHA-256 of `stb_image.h` | `dfc2aadda6295f67f677587773f25e5bf8c8ad427ed0db7c518525c91e72e020` |
| Licence | public domain or MIT, see `LICENSE` |
| Patches | none |

`platform/pc/clip.c` is its only user and turns on JPEG alone. To upgrade: replace both files, update this table, run `python3 -m unittest discover -s tests/game-clips/player`.
