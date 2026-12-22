# Follow-up to W13-B and W05-C

Base e85b1bc. Independent synthetic counterexamples to PRs #65 and #69. No task status changes.

## W13-B · T07 and T08

The mapper used every active record even when the reader rejected its external ID. Swapping the two fixture links previously published original.4007 despite an empty verified index. Require a nonzero row and an exact match against the original index. An absent mapping is never permission to trust a row. Keep unrelated valid records and record each rejected link separately. Synthetic callers constructing RawDatabase directly must supply id_to_index.

CLI status 0 permits ordinary skips such as inactive rows and unsupported Tokens. Status 1 reports reader problems or inconsistent active links. Status 2 indicates incorrect invocation, unreadable input or an invalid pack. No file is written. Regenerate previously mapped output from validated input.

## W05-C · T01

Seed 1 at cursor UINT32_MAX minus one with bound 0x80000001 rejects the last available raw draw. The next attempt returns RNG_EXHAUSTED. The failed call formerly advanced the cursor to UINT32_MAX. Restore the initial cursor and leave the output unchanged. A retry with bound 8 can use the final draw. Successful draws and the separate RNG_REJECTED contract retain their previous behavior.

## Reproduction from the repository root

```sh
(cd duel/import/map && python3 -B -m unittest -v)
python3 -B duel/core/execution/rng/run_tests.py
```

Local Linux checks passed with ASAN_OPTIONS=detect_leaks=0 because LeakSanitizer cannot run under ptrace here. Address and undefined behavior checks remained enabled for the RNG. No disc or WASM runtime was exercised.

Next safe action: rerun on an unrestricted host with leak detection enabled and compare a clean local US map before and after the change.
