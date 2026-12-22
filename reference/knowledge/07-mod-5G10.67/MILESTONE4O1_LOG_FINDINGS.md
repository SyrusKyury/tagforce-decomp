# Analysis of received PPSSPP trace (29 October 2026)

- `graphics RAM index alias install=0`: original donor alias installed.
- `decode trace install=0 site=4DE58`: diagnostic call site installed.
- `modselect_card` and `moddeck` reported `install=0`, and after ~75–105 ms `install=-2` (signature check mismatch on later polling). Since the user confirmed visuals work, preserve code and investigate module lifecycle if needed.
- `native decode trace` occurred at 03:42:580 with ID=0xFA7 (4007), type=0x4D ('M', medium/CPM). The third native argument appeared as `0x0A3DA290`; not enough evidence to classify it as subindex.
- `UNIMPL fmt` is caused by using `%c`, which PPSSPP's sceKernelPrintf does not support. The 7 diagnostic specifiers also exceed its limited argument handling.
- This is proof that at least one 4007 medium-resource request reached the 4O hook, not proof the H path or the intended Custom Dragon request was uniquely identified. The donor 4007 and vanilla 4007 remain indistinguishable downstream.

The corrected logging code remains observe-only and does not display external GIM files.
