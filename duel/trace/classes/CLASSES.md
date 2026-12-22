# Classes of a comparison finding

Version 1. A comparison (trace report, replay against the original, candidate against reference) ends each examined path in
exactly one class. The classes keep "we saw no difference" apart from "we saw the same behavior" and keep a gap in the
engine apart from a wrong result (spec section 9: "Distinguish unvisited paths, unsupported mechanics, execution faults and
confirmed divergences"; section 10: "A green build or an unvisited function is insufficient").

| Class | Meaning | Candidate failed? | May support a compatibility claim? |
|---|---|---|---|
| `match` | The reference reached the path, the candidate reached it, nothing was unsupported, no fault, and at least one field was compared with no difference | no | yes, for this path only |
| `unvisited-path` | The reference trace never reached the path (or the candidate did not reach what the reference did), so nothing was compared | no | no |
| `unsupported-mechanic` | The candidate declares that it does not implement a mechanic the path needs | it is a known gap | no |
| `execution-fault` | The candidate stopped with a fault (controlled fault, budget, crash) before producing the compared output | yes | no |
| `confirmed-divergence` | Both sides reached the same point, the mechanic is supported, no fault happened, and a first difference exists | yes | no |

Precedence when several facts hold, highest first: `execution-fault`, `unsupported-mechanic`, `unvisited-path`,
`confirmed-divergence`, `match`. A fault hides everything after it; an unsupported mechanic explains a missing output
better than a divergence would; a difference without reference evidence cannot be confirmed.

A run is `compatible` only when it has at least one finding and every finding is `match`. An empty run is `inconclusive`,
never compatible. Any `execution-fault` or `confirmed-divergence` makes the run `incompatible`; otherwise a run with
`unvisited-path` or `unsupported-mechanic` findings is `incomplete`.
