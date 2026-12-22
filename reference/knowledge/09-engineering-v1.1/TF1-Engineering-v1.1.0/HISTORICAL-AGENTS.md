# Duel module contributor instructions

Read PRODUCT.md and CONTRIBUTING.md first. Use INTEGRATION-AUDIT.md and CONTRACTS.md to match a claim to existing code. Never require prior chat history.

Apply within the proposed duel module. Keep documentation, diagnostics, comments and identifiers in English. Then read TF1-Duel-Engine-Specification.md sections 9–12, C-ENGINEERING-STANDARD.md and LOGGING-AND-HOST.md. For integration work read DUEL-HOST-INTERFACE.md, DUEL-STATE-MODEL.md and DUEL-C-API.md.

1. Select an unclaimed work item with completed dependencies. Record owner, revision, intended files and tests in the designated shared ledger. The bundled CSV is an initial plan. Without a shared ledger report a local draft and avoid concurrent edits to shared contracts.
2. Distinguish observed US behavior, synthetic requirements and hypotheses. Cite revision, symbol, reached path and fixture. Do not import EU offsets or modern rules. Record unresolved reads and unvisited branches.
3. Write a failing behavioral example first. Map every new production function, including private helpers, to executable tests with explicit assertions. Document indirect coverage. Use domain names and small typed operations. Explain timing, ownership and invariants where code alone cannot convey them.
4. Keep OS calls in adapters. Never serialize pointers, leak hidden cards through logs or silently substitute an unsupported rule. Change a shared contract only with a documented decision, compatibility analysis and consumer review.
5. From the documentation root run python3 verify_spec.py and python3 verify_design.py. In quality run python3 -B -m unittest -v test_mapping. Apply TESTING-STANDARD.md. Record unavailable tools separately.
6. Complete HANDOFF.md with changed paths, test outputs, negative cases, missing evidence and next action. Review the diff for unrelated work. Never count an unreached trace as parity. Preserve accepted fixtures and the original behavior.

First assignment is W01. Trace H3 and H4, locate the H5 answer writer, then compare one actual movement and one decision. W01 is observation only. Read MIGRATION-STRATEGY.md before changing any binding.
