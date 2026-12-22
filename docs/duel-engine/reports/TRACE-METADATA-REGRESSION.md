# Capture and trace metadata consistency

Follow-up to W12-D, W12-E and W12-F. The trace envelope defines revision as the
state revision after the record, cause as an earlier causal record (or zero),
and rng_cursor as the generator cursor after the draw.

## Contracts

- HostDraw reports the actual raw generator cursor on success and failure.
  Capture must not increment its own cursor by one per bounded call. An
  unrecordable cursor change marks the capture lossy without changing the
  host result. A failed draw that consumes no samples records no draw.
- Each Timeline entry contains the observed cause, revision and cursor.
  The host must supply these at the time of capture. The translator checks
  ordering, causal references, monotonic metadata and agreement with RNG
  captures. No revision or causal edge is synthesized from stream counts.
- Decision formatting accepts an explicit cause, including zero for roots.
- Timeline capacity covers all three capture buffers.
- Callers must rebuild against the revised C interfaces. No persisted
  trace schema version change is necessary.

## Evidence and limits

A synthetic host using the actual core RNG with seed 3 and bound 0x80000001
consumes two raw samples for its first bounded result. The old capture and
trace each reported cursor 1. The updated trace reports cursor 2. Tests also
exercise nonconsecutive revisions, causes referring to prior events, invalid
metadata and failed calls that consume samples.

Run from the repository root:

```sh
ASAN_OPTIONS=detect_leaks=0 python3 -B duel/release/linux/matrix.py --jobs 4
TRANSLATE_DUMP=/tmp/trace.jsonl ASAN_OPTIONS=detect_leaks=0 python3 -B duel/bridge/translate/run_tests.py
python3 -B duel/trace/envelope/check_envelope.py /tmp/trace.jsonl
python3 -B duel/trace/kinds/check_kinds.py /tmp/trace.jsonl
```

LeakSanitizer is disabled under ptrace. State hashes and non-RNG metadata in
the fixture are supplied by test callbacks. The original host capture
instrumentation and a real paired replay remain unverified. Correct
translation does not prove that the host provides correct observations.

Next safe action: W12-G should obtain the actual revision, causal record
and raw cursor at each capture point and compare both providers with the
same metadata and canonical state hash contract.
