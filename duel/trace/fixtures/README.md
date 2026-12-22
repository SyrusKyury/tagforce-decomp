# Synthetic trace pair

`expected.trace.jsonl` and `actual.trace.jsonl` are two valid traces (W02-A envelope) that differ in **exactly one field**:
record `seq` 3 (line 4, kind `rng`) has `rng_cursor` 1 in the expected trace and 2 in the actual one. Nothing else differs,
including the state hashes, which are synthetic digests and not recomputed. `expected-difference.json` is what the
first-difference core (W02-E) must report. The traces describe no real duel.
