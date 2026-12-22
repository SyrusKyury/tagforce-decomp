# Feature title

## Product intent
Request issue, design lead, user journey, examples, goals and non-goals.

## Requirements
Stable requirement IDs (R01, R02…), observable acceptance criteria and relevant quality constraints.

## Existing system and evidence
Paths, symbols, current behavior, dependencies and observed/inferred/unknown claims.
Identify reusable components and historical evidence. State the tested revision.

## Strategy and architectural decisions
Alternatives, tradeoffs, selected architecture, component responsibilities, dependencies,
integration boundaries and rationale. Record open questions and how to resolve them.

## Data model and compatibility
Schema, invariants, ownership, lifecycle, migration, resource limits and portability.
Use explicit versioning when a format or public ABI changes.

## Function and interface contracts
For each interface: identifier, signature, responsibilities, inputs, outputs, preconditions,
postconditions, failure recovery, memory/lifetime, side effects, threading, deterministic behavior,
caller/consumer and associated test IDs. Explain which existing contracts remain unchanged.

## Error handling and logging
Recoverable input errors, diagnostics, stable codes, severity, context, fallback and atomicity.
Avoid exposing private data. Define resource limits and behavior when reached.

## Test and acceptance plan
Map requirements and functions to named tests and counterexamples. Include module integration,
platform builds, regression, runtime evidence where relevant and explicit untested cases.

## Work packages
Link WORKPACKAGES.csv; describe critical path, independent jobs, shared contracts and final
integration task. Identify the owner of cross-cutting changes.

## Delivery and rollback
Deployment or migration steps, compatibility, rollback and criteria for maintainer acceptance.

## Revision impact (when amending a merged design)

Explain what changed and why; identify affected existing contracts and coordinate
with their owners. Increase the task revision for every directly changed contract, including changes
only described in this document or linked design documents. Do not change published task IDs.
Record the output of the impact command and justify any other semantic changes.
The maintainer reviews the impact report before merging the amended plan.
