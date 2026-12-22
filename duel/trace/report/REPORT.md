# Comparison report, version 1

A report answers four questions about two traces: where do they first differ, what is the smallest decision prefix
that reproduces the difference, what may be shown in public, and which header facts matter.

```json
{"version":1,"difference":{...},"prefix":{"decisions":[...],"through_seq":3},"public":{...}}
```

- `difference`: the output of the first-difference core (W02-E): `line`, `seq`, `path`, `expected`, `actual`, `reason`.
- `prefix.decisions`: the `decision` records of the **expected** trace up to and including `through_seq`, each reduced to
  `seq`, `actor`, `decision` and `choices`, in order. Replaying exactly these decisions reproduces the difference; nothing
  later is needed. If the difference is in the header, the prefix is empty.
- `public`: a summary that is safe to paste in a public log. It keeps `line`, `seq`, `path` and `reason`, and keeps
  `expected` and `actual` only when `path` is one of the public fields (`kind`, `seq`, `revision`, `rng_cursor`, `event`,
  `cause`); every other value is replaced by `<masked>`, because hashes, decisions and header digests can reveal private state.
- The classification of the difference (unvisited path, unsupported mechanic, execution fault, confirmed divergence) is
  added by a later part (W02-H) and is not part of version 1.
