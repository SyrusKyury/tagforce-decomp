# TF1 duel engine · Engineering design 1.1.0

21 December 2026 · Proposed design for the US edition at [1a3c270](https://github.com/SyrusKyury/tagforce-decomp/tree/1a3c270e60c0268a7ae7d4e3fd0f3f3a49f5311f). This package describes future work. It changes no game behavior.

The editor should show every card. Each imported or authored card has one editable folder. A designer can add a trigger without rewriting an unrelated immunity. The C scheduler owns the duel. A frozen catalog maps each supported behavior to one implementation.

## Start here

Read the [product and release criteria](PRODUCT.md), then the [current integration audit](INTEGRATION-AUDIT.md). Contributors using any LLM can start with the [shared workflow and task prompt](CONTRIBUTING.md). The [function contracts](CONTRACTS.md) define the initial implementation boundary.

For W13-B and related reviews, start with the [card field map](CARD-DATABASE.md),
[historical research and limitations](RESEARCH-R627.md) and [prior contribution audit](PR-AUDIT-R627.md).

Read the [target and immunity evidence](TARGETS-AND-IMMUNITY.md) for the placement counterexample and the R6.28–R6.33 experiments.

## Reading guide

| Question | Contract |
|---|---|
| What changed since 0.5.0 and what did TF1Effects teach us? | [Decision, evidence and promotion gates](MIGRATION-STRATEGY.md) |
| What must the module do? | [Requirements, examples, acceptance and open questions](TF1-Duel-Engine-Specification.md) |
| How do I add or change a card? | [Packages](CONTENT-PACKAGE-SPECIFICATION.md) and [Lua](LUA-API-SPECIFICATION.md) |
| How is it integrated? | [Deployment](WASM-ARCHITECTURE.md), [host inventory](DUEL-HOST-INTERFACE.md), [C calls](DUEL-C-API.md) |
| What survives a transition? | [State](DUEL-STATE-MODEL.md), [memory](MEMORY-MANAGEMENT.md), [diagnostics](LOGGING-AND-HOST.md) |
| What proves correctness? | [Engineering gates](C-ENGINEERING-STANDARD.md), [verification](TESTING-STANDARD.md), [worked example](quality/README.md) |
| Where does an agent start? | [Instructions](AGENTS.md), [ledger](BACKLOG.csv), [handoff](HANDOFF.md) |

Begin with W01. Preserve the existing build as the control. Measure one original decision and one movement before introducing a provider. All W items remain planned. Run `python3 -B verify_design.py` from this directory with Python 3.11+ and a C17 compiler.
