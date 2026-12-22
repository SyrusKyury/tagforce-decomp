# Milestone 4O — native decode call-site verification (instrumentation only)

## State

**No custom GIM is injected by 4O.** The baseline 4M picture/thumbnail donor hooks and 4N external GIM reader remain unchanged. 4O adds a disabled-by-default, bounded trace at the verified original **EBOOT+0x4DE58** call to **EBOOT+0x4E4FC**. The call is reached by the native resource reader `EBOOT+0x4DD24` when preparing some kinds of indexed resources. If this branch is not used for the custom card, the trace will not fire; this is a useful negative result, *not* proof that the hook failed.

Reason: a naive post-read `memcpy(out, staged_cardh, 4096)` is UNSAFE: `out` here is a native output object, not proven to be a 4096-byte byte array, and CIP/CPM may be processed in 2 KiB blocks. Rewriting the donor's backing archive would also affect vanilla ID 4007. We must identify the destination/ownership lifetime before substitution.

## Static findings grounded in exact EU EBOOT

- SHA-256: `3f519d74348a1ec05c66c35624e00d7b2c56ab177cc29282ea4b8da085bb17b5`.
- `+0x4DD50` moves requested resource ID from `a2` to `s4`; `+0x4DE54` places output object in `a0`; `+0x4DE58` invokes `+0x4E4FC`, with `a1=context` in its *unchanged* delay slot and `a2=resource subindex`.
- `+0x4DE58` uses ELF `R_MIPS_26` relocation. Runtime validation checks the relocated JAL, not its on-disk bytes, and checks surrounding instructions. The patched call, if enabled, is installed only once on a verified signature, with restoration on post-write failure.
- The wrapper preserves the caller return address, arguments, caller-saved registers (except that `v0` is used to tail-jump; native callee overwrites `v0`), and HI/LO. It calls an observation-only C helper then tail-jumps to the original EBOOT helper. No archive, output object, file, or CardInfo data are written by it.
- Output logs limited to eight events each for IDs 4007 and 4661: `native decode trace id=... type=H/M/? sub=... dest=... ctx=... ready=... index=...`. The 4L donor ID rewrite may mean only **4007** is observed.

## Build

Use the 4M flags **plus** `GRAPHICS_DECODE_TRACE=1`. Keep `EXTERNAL_GIM_PREFLIGHT=1` only if you also want to check on-disk GIM file reads. `PADDING_SIZE=0x400000` remains mandatory.

```
make ACTIVE_NEW_CARD_IDS=4661 CARD_DB_ENABLE=1 IMAGE_NEW_CARD_DONOR=1 IMAGE_PROBE=1 GRAPHICS_RAM_ALIAS=1 GRAPHICS_IO=1 THUMBNAIL_DONOR=1 EXTERNAL_GIM_PREFLIGHT=1 GRAPHICS_DECODE_TRACE=1 PADDING_SIZE=0x400000 package
```

When tracing is disabled, the new hook is not even linked into the PRX. The updated package target copies any supplied `cards/<numeric-id>/{cardh,cardm,thumbnail}.gim` files alongside the PRX; it does not attempt to render them yet.

## PPSSPP diagnostics (optional: only when ready)

1. Back up the currently verified 4M PRX before swapping it.
2. Open Deck Editor, select 4661, open Details; visit rental and select 4661. Verify donor pictures remain intact.
3. Look for `[TF1M] decode trace install=0 site=4DE58 mode=observe-only` and `native decode trace` messages (type/subindex/dest), together with external-art preflight status.
4. Report whether `native decode trace` shows 4661 or 4007, and H/M; absence is also informative. If installation fails, report the negative error code. No replacement of the donor by external GIM is expected.

## Tests performed in this environment

- Original EBOOT SHA-256, exact seven surrounding opcode checks and native R_MIPS_26 relocation: PASS.
- `tf1_decode_trace_validate` host C guards: PASS.
- MIPS assembler and relocation checks for the wrapper: PASS using Clang/LLVM mipsel target (`-fno-pic -mno-abicalls -G0`), **not a PSPDEV full PRX link**.
- 4M thumbnail checks: PASS.
- 4L graphics/CIP checks: PASS (10 original indices).
- 4N native high/medium payload conversion: PASS.
- PSPDEV full PRX build / PPSSPP test: NOT executed.

## Next engineering gate

Prove the lifetime and layout of the native output object for the high/medium path, and how the caller identifies the original card ID after donor aliasing. Only then substitute external buffers safely, ideally by providing a per-card source independently of donor 4007. A separate solution will be required for `cis_all.gim` thumbnail atlas coordinates.

## 4O.1 — PPSSPP logging compatibility

The 4O PPSSPP log (2026-10-29) confirmed native decoder interception for donor ID 4007 and CPM (M), but `sceKernelPrintf` reported `UNIMPL fmt`: the single diagnostic used unsupported `%c` and too many arguments. 4O.1 changes **only** its logging into two calls using supported `%s` and `%08X`. The previous `sub` field was mislabeled: the observed raw value `0x0A3DA290` is a native `a2` argument, not proven to be a numeric subindex. The logging name is now `arg6`. There are no new texture writes, no GIM injection and no changes to the 4M donor hooks.

To extract the new traces:

```sh
grep -E '\[TF1M\].*(decode trace|thumb atlas donor hook)' ppsspp-debug.log > tf1m_decode_trace.txt
```

The earlier `install=-2` thumbnail messages after successful `install=0` are not explained by the existing filtered log. They indicate a subsequent signature mismatch; do not interpret them as a successful reinstall or as proof of an actual crash. Inspect module lifecycle separately before changing the working thumbnail hooks.
