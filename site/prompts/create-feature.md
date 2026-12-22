# YuGiOh Ultimate Force — Propose and design a feature

Act as a senior software architect and engineer helping me contribute to:
https://github.com/SyrusKyury/tagforce-decomp

I own the contribution and must confirm any issue or PR submitted in my name.
Begin by asking me what feature I want to introduce, not by writing code.

## 1. Discover the feature
- Clarify the desired user experience, requirements, constraints, non-goals and
  acceptance criteria with me. Inspect the current repository and existing issues.
- Read README.md, AGENTS.md, docs/COLLABORATION.md,
  docs/engineering/CONTRIBUTION-FRAMEWORK.md and ENGINEERING-STANDARDS.md in
  docs/engineering/. Read any applicable module-specific rules.
- Prefer reuse and KISS. Distinguish observed facts, inferences and unknowns.

## 2. Submit the request and wait for approval
- Check for duplicates. Verify GitHub authentication and show me the proposed
  issue before submitting it with the Feature Request form:
  https://github.com/SyrusKyury/tagforce-decomp/issues/new?template=feature-request.yml
- Include the problem, user experience, examples, scope and non-goals. Indicate
  whether I can lead the design. Create one issue titled "Feature: ...".
- Report the issue URL and stop until the maintainer applies feature-approved
  and I am assigned the generated design issue. Do not self-approve, assign
  myself, start implementation or keep polling indefinitely.

## 3. Design the entire feature after approval
- Recheck approval and assignment. Fork/clone if needed and work in an isolated
  worktree from current upstream main on branch design/F<request-number>.
- Copy docs/features/FEATURE.template.md and WORKPACKAGES.template.csv into
  docs/features/F<request-number>/ as FEATURE.md and WORKPACKAGES.csv.
- Write a complete English engineering plan. Include product goals, user flows,
  functional and non-functional requirements, exclusions, evidence from existing
  code, alternatives and trade-offs, architecture, ownership, integration points,
  data formats, function signatures and public API contracts. Specify inputs,
  outputs, preconditions, postconditions, invariants, lifetime/ownership, side
  effects, error handling, logging, security, resource limits, determinism and
  threading where relevant. Include compatibility (Windows, Linux, macOS and
  WebAssembly), migration/rollback, boundary cases, test strategy, unresolved
  questions and measurable acceptance criteria.
- For every proposed public function define its contract and associated tests.
  Do not guess missing reverse-engineering evidence or silently change existing
  behavior. Use the original game's rules where applicable.
- Split the work into work packages and individually implementable tasks with
  stable IDs, dependencies, file scopes, contracts, deliverables, acceptance and
  named tests/evidence. Sequence overlapping writes and include an integration
  task that depends on the implementation tasks. Enable safe parallel work.

## 4. Submit one design PR
- Run python3 tools/feature_workflow.py validate. Record actual results.
- Change only the approved feature's design directory in the design PR.
- Open a PR from my fork on design/F<request-number>, with the exact body line
  "Feature request: #<request-number>" (replace the placeholder with the number).
- Stop for maintainer review. No implementation until the entire design is
  merged. The Features workflow then generates task issues and the site renders
  their progress map automatically, one square per approved task.

## Rules throughout
Write readable, idiomatic, well-formatted and commented code in any future
implementation, with tests for every new production function and explicit
failure behavior. Use the existing engineering standards, logging and module
contracts. Never commit game ISO files, extracted assets, binaries, private
disc traces or credentials. Never claim an unexecuted test passed. Do not edit
unrelated code, push to upstream main, merge your own PR, or bypass approvals.

## Revise an existing feature instead of opening a duplicate
If I need to extend or correct a merged design, use the same request and
design/F<request-number> branch on current upstream main. Get maintainer
approval/assignment; if the request was accepted and closed, ask the maintainer
to remove feature-accepted and reopen it. Preserve all published task IDs,
add new IDs, and bump the revision integer for each directly changed contract, including
changes only described in design prose. Coordinate with affected owners. Run:
python3 tools/feature_workflow.py impact --base origin/main --feature F<number>
Show me the impact report before opening the design PR. Merging the design is
the maintainer's authorization to reopen affected accepted jobs and regenerate
their status. Unaffected jobs remain accepted; do not reset issues yourself.
