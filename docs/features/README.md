# Feature roadmap

Anyone can propose a new capability. Read the [engineering framework](../engineering/CONTRIBUTION-FRAMEWORK.md)
before designing or implementing one. The existing duel work graph and claim system remain unchanged.

## Start with an LLM

- [Create a feature request and engineering plan](../../site/prompts/create-feature.md).
- [Contribute to existing work](../../site/prompts/contribute.md).

Both prompts are available on the [project site](https://syruskyury.github.io/tagforce-decomp/#contribute).

## Live dashboard

The [YuGiOh Ultimate Force feature map](https://syruskyury.github.io/tagforce-decomp/#features)
is generated automatically from each approved design and its task issues. One work package
row contains one square per task; accepted tasks turn green. No manual upkeep is required.

- [Propose a feature](https://github.com/SyrusKyury/tagforce-decomp/issues/new?template=feature-request.yml)
- [Feature requests](https://github.com/SyrusKyury/tagforce-decomp/issues?q=is%3Aissue+label%3Afeature-request)
- [Approved designs in progress](https://github.com/SyrusKyury/tagforce-decomp/issues?q=is%3Aissue+is%3Aopen+label%3Afeature-design)
- [Ready tasks](https://github.com/SyrusKyury/tagforce-decomp/issues?q=is%3Aissue+is%3Aopen+label%3Afeature-task-ready)
- [Claimed tasks](https://github.com/SyrusKyury/tagforce-decomp/issues?q=is%3Aissue+is%3Aopen+label%3Afeature-task-claimed)
- [Blocked tasks](https://github.com/SyrusKyury/tagforce-decomp/issues?q=is%3Aissue+is%3Aopen+label%3Afeature-task-blocked)
- [Features awaiting acceptance](https://github.com/SyrusKyury/tagforce-decomp/issues?q=is%3Aissue+is%3Aopen+label%3Afeature-review)
- [Accepted features](https://github.com/SyrusKyury/tagforce-decomp/issues?q=is%3Aissue+label%3Afeature-accepted+is%3Aclosed)

Merged feature plans live in directories named F followed by their request issue number.
For a revision to an existing feature, follow the [revision workflow](../engineering/CONTRIBUTION-FRAMEWORK.md#revise-an-approved-feature).
The PR guard reports affected tasks; only merging the approved design triggers revalidation.
Templates are starting points, not feature plans.

Validate: `python3 tools/feature_workflow.py validate`.
