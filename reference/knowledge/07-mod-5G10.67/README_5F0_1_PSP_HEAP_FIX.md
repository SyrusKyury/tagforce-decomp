# 5F.0.1 — PSP newlib heap cap (runtime startup fix)

## Diagnosis from PPSSPP log

The user log repeatedly reports `failed to allocate 12781056 (00c30600) bytes of contiguous memory` and `0x800200d9` while loading an original disc module. The block map contains `heap_block` at `0936e800..0dc2fc00` (0x048c1400 bytes, around 72.8 MiB), allocated directly after `ELF/TF1Effects` before the game can load the next ELF.

The Lua memory budget was capped at 1 MiB, but `bounded_alloc()` was backed by `realloc/free`. On PSP, the default newlib malloc heap can reserve most available user RAM on first allocation, independently of the Lua budget. The previous card database overlay explicitly avoided this behavior with `sceKernelAllocPartitionMemory`.

## Minimal fix

For `TF1_LUA_ENGINE` only, `src/main.c` now declares `PSP_HEAP_SIZE_KB(2048)` using PSPDEV's official macro (`sce_newlib_heap_kb_size`), leaving room for the original game modules. The old 5D.3 build with `LUA_ENGINE=0` has no change. This is a cap on newlib's entire plugin heap (2 MiB), not a cap on other PSP processes, and is distinct from Lua's 1 MiB tracking.

Worker startup logs free/max-contiguous user RAM before and after Lua initialization. Build with the same flags as 5F.0; replace only TF1Effects.prx and keep existing custom card.toml, GIMs, and Lua script. Do not restore effect.prx.

## Important limitation

Host tests don't exercise PSPDEV's newlib allocator or PPSSPP. This source change is grounded in the log and PSPDEV's documented macro, but PSPDEV compilation and a fresh PPSSPP boot still need verification. If `heap_block` remains huge, verify the installed PRX is the new build and inspect newlib initialization. Do not change `PADDING_SIZE` or game memory configuration as a substitute for this fix.
