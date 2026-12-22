# Known regressions, guardrails and pitfalls

## P0 — proven failure of 5G10.65 and fix in 5G10.66
PPSSPP logs from user showed:
```text
[TF1HERO] original effect-only loaded=5
[TF1NORMAL] install=0 site=1E684
[TF1OTHER] install=-3 site=1E45C observers=4
[TF1MULTI] native_hooks_ready=0
[TF1NORMAL] seen=1 matched=1
[TF1NORMAL] checks=0 resolves=0
```
Reason diagnosed in source: the observer installer compared live RAM JAL against original **disk** bytes, ignoring PSP `R_MIPS_26` relocation. `src/tf1_normal_observe.c` now computes the expected runtime JAL from `text_base + original_target`, checks the original delay slot and handles rollback. The readiness broker no longer requires optional observer success; self triggers survive other hook failures. Test: `tests/test_5g10_66_runtime_relocation.py`.

## Other known implementation contracts
- 5G10.60: a skipped non-subscribed hook (positive skip status) used to disable the whole broker; corrected per-needed-hook readiness. `EVENT` table was mutable; corrected with a read-only Lua proxy. See tests/test_5g10_60_audit.py.
- 5G10.61: packaging allowed 25 scripts while max runtime Lua count is 24, missing vanilla effect.lua and schema/mode mismatches; staging now fail-fast. C TOML parser and Python staging support both triple-quote multiline forms consistently.
- Existing `sceKernelPrintf` has an emulator `UNIMPL fmt` failure on long format lists; use short log calls (one or two arguments), repeat as necessary.
- Running many host suites *concurrently* can produce false regressions (they share `build/`). Run sequentially.
- PSPDEV Docker image doesn't guarantee Python; stage the cards on host (Makefile intentionally arranges this). Do not declare `make -n all` equal to a real PSP build.
- Default game card overrides vanilla HERO, no GIM required, but the staged `release/` tree MUST accompany updated `TF1Effects.prx` when installed. Do not treat sources `cards/4661`/`4665` as active HERO overrides.
- `script scan discovered=2 loaded=0 missing=2` on historical custom assets may coexist with `[TF1HERO] original effect-only loaded=5`; distinguish the two counters before diagnosing missing hero scripts.
- Original `libduel_eng.prx` is reference only: never overwrite it with TF1Effects.prx. Keep region/version-specific binary hashes.
- Do not blanket-enable trigger behavior for all other monster types without validating original G1 callback admission and scope. The Special adapter at `+0x200A0` may miss some methods.
- Always distinguish **own summon**, **another physical copy with the same printed ID**, opponent's summon, **Flip** vs **Normal**, and **generic Special** vs the real method used.

## Diagnostic command (Fedora PPSSPP Flatpak)
```bash
L="$HOME/.var/app/org.ppsspp.PPSSPP/ppsspp-debug.log"; grep -aE '\[TF1(OBS|OTHER|MULTI|FLIP|NORMAL|SUM|HERO|SUB|BATTLE)\]' "$L" | tail -150
```
If host suites pass but no LP is gained, collect install status, `native_hooks_ready`, producer `seen`, `request/queued`, `checks/resolves`, and distinguish admission vs callback.
