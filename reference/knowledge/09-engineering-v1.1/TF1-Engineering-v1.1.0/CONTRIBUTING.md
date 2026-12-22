# Working with other contributors and their LLMs

## Before starting

Read [the product](PRODUCT.md), [local instructions](AGENTS.md), [the audit](INTEGRATION-AUDIT.md) and the [work ledger](BACKLOG.csv). Follow the repository's current instructions and the maintainer's explicit scope. Use English for project artifacts. Work from a known branch and SHA. A chat summary or another model's claim is a lead to verify.

The checked-in ledger is the initial dependency plan. Until the maintainer designates a shared issue tracker or another live ledger, coordinate claims through one maintainer-owned copy. Never treat a local CSV edit as a reservation. One coordinator records claims and acceptance. If a collision appears, preserve both diffs and reconcile with the owners before integrating.

## Copyable task prompt

```text
Work on TF1 duel item <W ID>, subtask <specific observation>.
Base repository, branch and SHA <values>. Claim and owner <reference>.
Allowed paths <paths>. Shared files owned elsewhere <paths>.
Read docs/duel-engine/AGENTS.md and CONTRIBUTING.md and the linked contracts.
Confirm dependency status and inspect the current sources before editing.
Identify the relevant P, U, C, DE and test IDs. State one falsifiable expectation.
Preserve existing behavior outside the claim. Use synthetic public fixtures.
Implement the smallest reviewable change. Map each production function to tests.
Report exact commands, results, unreached branches and missing dependencies.
Return the diff summary and a completed HANDOFF.md copy with the next safe step.
Publish only within the authorization granted for this task.
```

## Splitting the first investigation

W01 is the only initial item without dependencies. The coordinator can assign these independent read-only investigations under W01. Use separate report files under the W01 scope. One owner integrates the evidence.

| Subtask | Output | Required counterexample |
|---|---|---|
| W01-A · U01–U03 | catalog.md with load sequence, widths, scale, readers and reload lifetime | Unknown stat queried as a visible number |
| W01-B · U04, H4 | identity.md with one reached movement and its before/after identity | Two copies of one definition exchange positions |
| W01-C · U05–U09 | dispatch.md with one handler, presence query, CPU caller and bypass inventory | UI event suppressed while gameplay still changes |
| W01-D · U10, H1–H6 | decisions.md with chooser, answer writer, view filtering and result consumers | A stale answer arrives after the chooser changes |

Use one evidence row per assertion. Record edition, SHA, path, symbol, inputs, readers, writes, fixture, expected result, observation, confidence and open question. Mark static-only, synthetic, observed-US or unresolved. Keep private traces local. A contributor without game data can complete source mapping and synthetic checks while explicitly leaving runtime evidence open.

## Review and handoff

The reviewer reruns the named tests from a clean checkout, tries an independent counterexample and compares the diff with the claim. Require clear names, bounded operations, documented ownership and current function-to-test evidence. Shared contracts require consumer review. A failed build, skipped target or unreachable path stays visible. Never convert a missing result to a pass.

Copy [the handoff template](HANDOFF.md) into the claimed report directory. Include the last accepted evidence, unexpected differences and exact starting point for the next person. The coordinator alone advances shared status. See section 11 of the [main specification](TF1-Duel-Engine-Specification.md) for states and conflicts.
