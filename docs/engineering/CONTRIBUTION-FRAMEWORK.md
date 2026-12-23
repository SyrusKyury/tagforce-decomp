# Software engineering and contribution framework

This framework applies to new product capabilities across the project. It complements
the existing [collaboration guide](../COLLABORATION.md) and the [duel engineering
standards](../duel-engine/AGENTS.md). Existing W-items and decompilation reservations
continue to use their existing claims workflow.

## Choose a contribution path

- **Feature:** a new observable capability, public contract or cross-module architectural change.
  Use the feature request and design lifecycle below.
- **Maintenance:** a bounded bug fix, readability improvement, test or internal refactor that
  preserves approved behavior and contracts. Use the existing PR and claim rules where applicable.
  Include a reproduction or motivation, tests and a handoff for nontrivial changes.
  If maintenance changes a public contract, obtain design review for that change.

## Feature lifecycle

| Decision or transition | Owner | Evidence |
| --- | --- | --- |
| Propose a capability | Anyone | Feature request issue (the form accepts nontechnical proposals) |
| Approve for design | Maintainer | Add `feature-approved` to the request |
| Design | Design lead | Design PR containing the complete engineering plan |
| Approve design | Maintainer | Review and merge the design PR; confirm that the proposal is still approved |
| Implement | Assigned contributors | Generated task issues, isolated PRs, tests and handoffs |
| Integrate | Maintainer and contributors | All task acceptance criteria met and dependencies accepted |
| Accept feature | Maintainer | Review product-level evidence, apply `feature-accepted` |

Approval of the proposal authorizes design. It does not authorize implementation until the
design is merged. A maintainer can ask for revision, defer or close a proposal. Closing the
request stops automation for that feature; previously merged code is unaffected. Reopening
requires deliberate maintainer review. No bot merges PRs or declares product acceptance.

## Design contract

The stable feature ID is `F<request issue number>`, for example `F123`.
A contributor who opts in to lead design is assigned the generated design issue when
GitHub permits it. Otherwise a maintainer assigns a willing lead. The design lead makes a branch `design/F123` and copies [FEATURE.md](../features/FEATURE.template.md)
and [WORKPACKAGES.csv](../features/WORKPACKAGES.template.csv) to `docs/features/F123/`.
The issue number is permanent; no centralized ID allocation is needed.
Keep the entire design reviewable in FEATURE.md. Split lengthy sections into linked files in the
same directory when that improves readability. A design PR changes that directory only.
Document decisions in English. Use established project contracts; identify unknowns rather than guessing.

The design must define the desired user experience, verifiable requirements and exclusions,
existing components and evidence, alternatives, architecture and ownership, public function and
data contracts, error recovery, logging, portability and resource bounds, test strategy,
migration/rollback, open questions and an executable dependency graph. Each public function
has a purpose, signature, input/output, preconditions, postconditions, failure semantics,
ownership/lifetime, side effects, and corresponding test cases. Specify determinism,
threading and version compatibility where relevant.

A reviewer checks whether the proposed solution is necessary, coherent with current
architecture and safely decomposable. Approve only when a contributor unfamiliar with the chat
can implement a task from the checked-in material. Design revisions after task publication require a reviewed design PR for the same feature.
Keep published task IDs stable: use new IDs for new work, never recycle or remove IDs.
Coordinate changes with affected assignees and consumers before asking for review.

## Revise an approved feature

1. Keep the original request open and approved. For a previously accepted feature,
   ask the maintainer to remove `feature-accepted` and reopen the same request first.
   The original design lead (or another eligible lead assigned by the maintainer on
   the design issue) opens a new `design/F<number>` PR from current main.
2. Update the design and WORKPACKAGES.csv. Add new IDs for new work; append or
   adjust dependencies. Increase the task's `revision` integer for every directly changed contract,
   including contract changes described only in the Markdown specification or
   linked design documents. The guard checks bumps for changed CSV contracts. The initial value is 1. Never decrement it.
   A title-only edit or reordering a dependency/path list is cosmetic.
3. Run `python3 tools/feature_workflow.py impact --base origin/main --feature F123`
   (replace F123 with the real ID), then `python3 tools/feature_workflow.py validate`.
   The PR guard includes the impact report in the Actions step summary: new tasks,
   directly changed existing tasks, transitively affected dependents, unaffected
   tasks and which impacted issue acceptances or assignments require revalidation.
   Review the report and coordinate with current owners before merging.
4. Approval is the maintainer's merge of that design PR. No issue is invalidated
   merely because a proposal is opened. Reconciliation from trusted main compares
   each task's deterministic contract fingerprint, including its transitive
   dependency contracts. A changed fingerprint reopens previously accepted issues,
   removes their accepted status and recomputes readiness. Affected assigned work
   keeps its owner, who can revalidate or release it. Unaffected accepted tasks
   remain accepted; new tasks are published on the same feature and map.
5. The task issue and PR must carry the current `Task contract: <fingerprint>`
   line. If a revision changes the fingerprint, rebase or update the implementation,
   rerun the tests and replace the old contract line only after revalidation.
   The guard rejects stale lines; the merge reconciler also refuses to accept a
   stale implementation if the checks were not rerun (the guard reruns on PR body edits). It cannot undo merged code.

Fingerprints cover the CSV acceptance, test requirements, paths, dependencies and
explicit revision. They do not understand semantics in prose: the design lead must
bump the relevant revision for prose-only contract changes, and the maintainer must
review this decision. No code, reports or issue history are deleted by revalidation.
A legacy task issue with no verifiable fingerprint cannot establish acceptance of
the current contract and is conservatively revalidated when next reconciled.


## Work packages

Use IDs such as `F123-W01-A`, with explicit dependency IDs (separated by spaces), unique title,
repository-relative file/directory scopes (separated by spaces), acceptance, named test
commands or evidence and a positive contract revision (initially 1). An independent integration task depends on all implementation tasks.
Tasks should be small enough for one review, large enough to provide a useful deliverable.
Overlapping writes must be sequenced or coordinated with a shared contract owner.
Public contract changes belong to a reviewed design task and its consumers.

Validate locally with `python3 tools/feature_workflow.py validate`.
After a design lands on main, the Features workflow creates one issue per task. The issue
body includes the approved scope, acceptance and evidence. Use the issue rather than editing
a CSV to reserve work.

The [project website](https://syruskyury.github.io/tagforce-decomp/#features) automatically
shows an equivalent progress map grouped by work package (W01, W02, etc.) from the
merged plan. Each task has one square; accepted tasks are green, and claimed, ready,
blocked and not-yet-published tasks use distinct states. The square links to its task
details. The map is a read-only projection of the plan and bot-managed issue state;
there is no additional manifest, manual publication, or per-task design approval.

- `feature-task-ready`: all dependencies accepted. Comment `/claim` on the task issue, alone on the first line.
- `feature-task-claimed`: assigned by the bot; only the assigned contributor should implement.
- `feature-task-blocked`: at least one dependency has not been accepted.
- `feature-task-accepted`: reviewed and accepted; downstream tasks can start.

Comment `/release` to relinquish your own claim. For an abandoned claim ask the maintainer
to unassign it. Existing claims timeouts do not apply to feature tasks.
A contributor must wait for assignment before changing code. The bot uses the issue assignment
as authority; if GitHub cannot assign a user, it reports the failure and the maintainer can
assign an eligible contributor manually. Tasks do not become accepted just because a PR was
opened or an unrelated issue was closed.

## Implementation and review

Follow [the repository engineering standards](ENGINEERING-STANDARDS.md) throughout design and implementation.

Use branch `feature/F123-W01-A` (forks are supported), with PR body lines
`Feature task: F123-W01-A`, `Task issue: #1234` and the exact `Task contract: <fingerprint>`
line shown on the current bot-generated task issue. Do not use a closure keyword
for the task issue; the merged PR reconciliation records acceptance. The PR guard checks
the approved plan from the base SHA, changed paths, presence of the handoff, current
feature approval, task assignment and accepted dependencies.
The maintainer checks the assignment, dependencies, contract compliance and evidence before merging.
The automation only accepts a merged task PR whose branch, task reference and assigned author agree.
For exceptional maintenance or reassignment, a maintainer may add the accepted label manually
after reviewing the evidence. A task issue closed without acceptance remains unaccepted.

Write `docs/features/F123/reports/F123-W01-A.md` based on [the handoff template](../features/HANDOFF.template.md).
Run the documented tests and any affected module tests. For new C or duel code keep the
existing inventory/function-to-test mapping and applicable [C standard](../duel-engine/C-ENGINEERING-STANDARD.md).
Every new production function must be covered by at least one test exercising its contract.
Use representative failure cases and cross-module integration checks. Record toolchain,
commands, observed results, untested paths and next safe action. Run the existing PR guard.
Never publish private game data or claim a skipped or synthetic test proves real runtime behavior.

## Final acceptance

When all task issues are accepted the request becomes `feature-review`. The maintainer
checks requirements-to-tests coverage, integration and failure behavior, applicable platform
tests, documentation, and remaining limitations. An integration task proves assembled behavior;
passing unit tests alone is insufficient. Only the maintainer applies `feature-accepted`.
The workflow closes the request only if every task is accepted. If further work is needed,
amend the approved plan through review and add new task IDs before final acceptance.

## Copyable prompts

Start with the complete [feature request and design prompt](../../site/prompts/create-feature.md)
or [existing work prompt](../../site/prompts/contribute.md). The shorter prompts below
apply to specific assigned design or implementation tasks.

Design lead:

```text
Read AGENTS.md and docs/engineering/CONTRIBUTION-FRAMEWORK.md.
Design approved feature F<issue>. Read the request, current code and existing contracts.
Write the engineering design and validated WORKPACKAGES.csv. Include alternatives,
interfaces, failure behavior, evidence, integration and tests. Do not implement the
feature yet. For a revision, keep IDs stable, bump prose-only contract revisions and run
the impact command against upstream main. Open a design/F<issue> PR for maintainer review.
```

Task contributor:

```text
Read AGENTS.md and docs/engineering/CONTRIBUTION-FRAMEWORK.md.
Implement assigned feature task F<issue>-W<nn>-<letter> from its GitHub issue.
Verify assignment, dependencies and the merged design at a known SHA.
Stay inside approved paths. Write readable code, update relevant contracts only when
authorized, test each function and record exact evidence in the task handoff.
Open feature/<task-id> PR with Feature task, Task issue and the exact current Task contract line.
```

## Operating the workflow

The Features workflow runs on main after merges, relevant issue actions and task comments.
It can also be started manually in Actions. It creates missing labels, reconciles approved
requests and tasks and updates ready/blocked states. It uses issue markers and stable IDs,
so rerunning it does not duplicate work. Review failures in the Actions log; rerun after fixing
the cause. An acceptance label for a premature final request is removed, with review state restored.
The workflow is independent of the existing W-item progress site. Merged task PRs are not
received as events: every run looks for them, so a missed run is made good by the next push,
issue change or scheduled run. A merge that cannot be accepted is a warning in the Actions log
with its reason. The plan of the merge commit must hold the current contract, so editing the
body of an old PR does not accept a revised task. To take an acceptance back without revising
the plan, remove the label, reopen the issue and unassign it. Contributors can repeat an
unprocessed claim comment.
A scheduled reconciliation refreshes ready/blocked states and missing issues.
See [the feature index](../features/README.md) for the live issue dashboard.
