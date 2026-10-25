# Execution Report: Speed, RAM, and Disk Guidance

## Task Statement

Add an important backend `AGENTS.md` section directing agents to balance speed against RAM usage during optimization. They must not move unbounded data into RAM in pursuit of speed without estimating its maximum size, especially for large binaries. Define a large binary with practical reference scales of about 200,000 functions, 10 million instructions, and 500,000 references, and require extrapolating design costs to those scales. Keep and query data through the SQLite projection using efficient SQL and indexes. Allow RAM caches, such as instruction chunks, only with explicit memory bounds and eviction of unused data. Disk usage may be traded for performance within reasonable limits.

## Execution Timeline

- 2026-10-22 18:21:49 UTC — Read the repository root `AGENTS.md` and started this report.
- 2026-10-22 18:22 UTC — Added the resource-budget guidance under `Project Direction`; reviewed the diff and working-tree status.

## Implementation Details

- Added `Performance and Resource Budgets` to the backend root [`AGENTS.md`](../AGENTS.md). It requires balancing speed against RAM, estimating behavior at a large-binary baseline (200,000 functions, 10 million instructions, and 500,000 references), using efficient SQLite projection queries and indexes, bounding and evicting RAM caches, accounting for reasonable disk tradeoffs, and validating resource costs.
- No source code, runtime behavior, or environment-variable definitions changed.

## Problems and Resolutions

- None. The repository already had unrelated modified files and another task report in the working tree; they were left untouched.

## Validation

- `git diff --check` — passed (exit code 0; under one second).
- Reviewed `git diff -- AGENTS.md tasks/2026-10-22_18-21-49_ram-speed-disk-guidance.md` and `git status --short`. The report is untracked and therefore does not appear in `git diff`; its content was reviewed directly. No build or tests apply to this documentation-only change.

## Performance and Process Reflection

- Total wall-clock duration: approximately 21 seconds (18:21:49–18:22:10 UTC).
- Investigation: under one second of tool time for reading `AGENTS.md`; editing: under one second of patch tool time; validation: under one second for the diff check and review commands. Build/test time: 0 seconds; none were applicable.
- `git diff --check` ran once. A focused diff and status review were used; a full build/test suite was intentionally skipped because only Markdown documentation changed.
- No retries, setup delays, asynchronous waits, parallel agents, or worktree conflicts. For similar changes, the existing root guidance gave a clear insertion point and validation scope.

## Final Outcome

- Completed the requested backend guidance in `AGENTS.md`. No follow-up work is required for this documentation change.
