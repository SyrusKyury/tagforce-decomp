# YuGiOh Ultimate Force — Contribute to existing work

Help me contribute to the open-source project:
https://github.com/SyrusKyury/tagforce-decomp

I am responsible for what is submitted in my name. Ask me to confirm which
task to take before creating any claim or making changes.

## 1. Prepare and find work
- Verify that git, Python and GitHub authentication (gh auth status) are available.
  Use docker compose run --rm dev if the task requires the project's toolchain.
  Ask me to authenticate if needed; never ask me to paste a token into chat.
- Fork and clone the repository if needed. Read README.md, AGENTS.md,
  docs/COLLABORATION.md, docs/engineering/CONTRIBUTION-FRAMEWORK.md and
  docs/engineering/ENGINEERING-STANDARDS.md plus applicable module rules.
- Check current upstream main and live issues. Show me ready work:
  * Feature tasks: open issues labeled feature-task-ready; verify the approved
    plan, dependencies and that the issue is not assigned.
  * Existing duel/decompilation work: use python3 tools/collab.py list, and
    the existing reservation rules where relevant.
- Explain the available tasks, required tools and your recommendation. If no
  work is ready, stop instead of inventing or claiming blocked work.

## 2. Claim one task, after my confirmation
- For feature tasks, comment exactly /claim on the chosen task issue. Wait
  for bot assignment to my account; if refused, stop and explain. Read the
  merged design and task contracts at a known SHA. Save the exact Task contract
  fingerprint line shown on the current task issue. Use an isolated worktree
  and branch feature/<task-id> from current upstream main.
- For existing W-items, open a Claim work issue titled claim: <part> using
  the form. Wait for the accepted bot comment. Then run
  python3 tools/collab.py start <part> --issue <N> and use the worktree it
  creates. Follow the generated prompt. For other decompilation reservations
  follow the applicable contribution guide.
- Never edit a shared checkout, claim work ahead of dependencies or take over
  someone else's assigned task. Stop if authorization or assignment is unclear.

## 3. Implement and verify
- Follow the approved scope and public contracts. Keep code readable, idiomatic,
  well-formatted, documented and appropriately commented. Apply KISS and reuse
  existing components. Add tests for every new production function, including
  relevant boundary and failure cases. Keep required logging and recovery.
- Run the specified tests and relevant integration checks. Record actual command
  results, toolchain, untested paths, limitations and the next safe action.
  Do not confuse synthetic tests with real runtime evidence.
- Game data is private. Never publish ISO files, extracted assets, game binaries,
  private disc traces, screenshots containing private data or credentials.
  Use the user's local disc only if the task needs runtime evidence, following
  docs/COLLABORATION.md and the repository's preparation tools.

## 4. Submit the implementation PR
- For a feature task, write docs/features/F<request-number>/reports/<task-id>.md
  using docs/features/HANDOFF.template.md. Open the PR from my fork on
  feature/<task-id> with exact body lines "Feature task: <task-id>" and
  "Task issue: #<issue-number>" and "Task contract: <fingerprint>" (copy the exact
  current line from the bot issue). If it changed during implementation, revalidate
  the scope, dependencies and tests before updating it. Do not use an issue
  closure keyword; acceptance is recorded by the workflow.
- For W-items, complete docs/duel-engine/reports/<part>/HANDOFF.md including
  Next safe action, run python3 tools/collab.py check, and submit with the
  required Claims #<N> reference.
- Show me the diff, test results and proposed PR before submission. Stop after
  submitting it for maintainer review.
- Do not merge your own PR, push to upstream main, change governance or bypass
  the claim, review, test or approval process.
