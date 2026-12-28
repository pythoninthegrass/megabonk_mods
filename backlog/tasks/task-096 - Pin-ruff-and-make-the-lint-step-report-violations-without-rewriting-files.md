---
id: TASK-096
title: Pin ruff and make the lint step report violations without rewriting files
status: Done
assignee: []
created_date: '2026-12-28T22:49:14Z'
updated_date: '2026-12-28T22:51:54Z'
labels: []
dependencies: []
type: bug
ordinal: 425000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
task check rewrites unrelated Python files: the lint task runs whatever ruff is first on PATH, and ruff.toml sets fix-only, so ruff check applies fixes. fix-only also means the step can never fail, which hides existing violations.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [x] #1 task lint and the commit hook run the ruff version the project pins, and .tool-versions pins the same version
- [x] #2 task lint never rewrites Python files
- [x] #3 task lint fails on a ruff violation
- [x] #4 ruff check reports no violations in scripts, src, tests and tools; any ignore is scoped and justified
<!-- AC:END -->

## Definition of Done
<!-- DOD:BEGIN -->
- [x] #1 task check passes
- [x] #2 Tests written first for testable logic
- [x] #3 Docs updated
- [x] #4 Conventional commit with no attribution
<!-- DOD:END -->

## Implementation Plan

<!-- SECTION:PLAN:BEGIN -->
1. Red tests in tests/test_lint_config.py: no fix-only; lint task and commit hook use `uv run ruff check`; .tool-versions matches the pyproject lower bound; ruff reports nothing.
2. Remove fix-only, point the lint task and hook at the pinned ruff (the hook passes --fix to keep fixing), pin 0.17.3 in .tool-versions.
3. Scope an F811 ignore to the pocketbase test modules that import fixtures by name; fix the other violations by hand or with ruff's fixes, preserving behavior (zip gets strict=False). Restore any test or code hidden by a redefinition.
4. Update CONTRIBUTING.md; run pytest and task check.
<!-- SECTION:PLAN:END -->

## Final Summary

<!-- SECTION:FINAL_SUMMARY:BEGIN -->
The lint task and commit hook run the project's pinned ruff through uv run; .tool-versions pins 0.17.3. fix-only is gone, so lint only reports and fails on violations (the hook passes --fix). All violations are fixed; F811 is ignored only for the pocketbase modules that import fixtures by name. Cleanup surfaced a shadowed reloc test that never ran (renamed), a duplicate render_plan (the older copy removed after confirming identical output), a repeated dict key, and a character-set rstrip used as a suffix strip. task check exits 0 (3622 passed, 1 skipped, 1 xfailed) and leaves the tree unchanged.
<!-- SECTION:FINAL_SUMMARY:END -->
