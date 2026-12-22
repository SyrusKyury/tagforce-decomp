# Repository engineering standards

Apply these requirements to new feature code and maintenance changes in their scope.
The existing module-specific standards remain authoritative when more specific
(e.g. [C engineering](../duel-engine/C-ENGINEERING-STANDARD.md),
[testing](../duel-engine/TESTING-STANDARD.md),
[logging and host](../duel-engine/LOGGING-AND-HOST.md),
[memory](../duel-engine/MEMORY-MANAGEMENT.md)). Do not introduce a new dependency
or language just to satisfy a formatting preference.

## Readability and maintainability

- Use established English names, typed interfaces and clear responsibility boundaries.
  Replace obscure magic values with named constants and explain the evidence behind
  format and hardware assumptions. Preserve the proven behavior of legacy code.
- Prefer small cohesive functions and natural control flow. Avoid needless layers,
  duplicate sources of truth, commentary that restates the code, and generated
  decompiler-shaped source in new portable modules.
- Document public contracts, nonobvious invariants and reasons for exceptional behavior.
  Comments should answer why, explain ownership and expose constraints. Keep them
  synchronized with the implementation.
- Follow the formatter and warning configuration of the affected language/module.
  C code uses the existing C17 standard and strict warnings. Python tooling uses
  stdlib, clear names, docstrings for public functions and standard unittest tests.
- Reuse existing utilities and portable APIs. Isolate OS-specific dependencies behind
  the host layer. Test applicable Windows, Linux, macOS and WASM targets where
  available; explicitly report targets not run.

## Tests and verification

Every new production function must be mapped to tests that exercise its contract,
including helpers through public behavior where appropriate. Make the test fail for
a meaningful counterexample, then pass after the change. Test invalid and missing
inputs, boundaries, rollback, state consistency and consumer compatibility as relevant.
Avoid vacuous assertions and hardcoded expected success. Keep test fixtures synthetic
unless the user can supply their own local data.

Do not turn warnings, skipped runs, unvisited paths, test environment errors or
unconfirmed reverse-engineering conclusions into passes. State actual commands,
toolchain, SHA, expected/observed results, test counts and known gaps.

## Error handling and logging

Recoverable invalid user data produces an actionable diagnostic and safe degradation.
Isolate a faulty item where possible. Do not silently drop corrupt data, invent a
default behavior that changes rules, or leave partial authoritative state published.
Define resource limits, clear ownership, failure status and rollback where required.

Use the existing host logging contracts. Diagnostics include a stable code, severity,
component, relevant context (operation, definition or request ID) and recovery action
where useful. Use DEBUG for optional investigation, INFO for lifecycle summaries,
WARN for recoverable degradation and ERROR for failed operations. Do not log secrets,
private game data or unbounded user content. Avoid raw host pointers and timestamps
inside deterministic state or replay evidence. Distinguish application diagnostics
from authoritative duel events. Preserve the existing logging framework.

## Knowledge and review

Mark observations, inferences and unresolved questions. Record the source revision,
scope, evidence and counterexamples for meaningful behavior decisions. Keep reusable
knowledge in repository documents and tests rather than private chat history.
When a contract changes, enumerate affected consumers and test them. Update the design
through review before implementation if the change alters approved public behavior.
