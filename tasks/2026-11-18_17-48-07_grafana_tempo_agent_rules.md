# Task Execution Report: Grafana and Tempo Agent Rules

## Task Statement

Update the backend and frontend `AGENTS.md` files to clearly instruct agents to use Grafana and Tempo for complex or unclear errors instead of guessing. If existing spans or logs do not provide enough evidence, agents should add the spans and logs needed at the relevant code paths. Keep useful instrumentation in the code after resolving the issue; do not remove it as temporary debugging instrumentation.

## Execution Timeline

- 2026-11-18 17:48 UTC: Inspected both root agent instruction files, repository status, and existing observability guidance.
- 2026-11-18 17:49 UTC: Updated backend and frontend observability instructions and this report.

## Implementation Details

- Updated [`AGENTS.md`](../AGENTS.md) to make Grafana/Loki and Tempo investigation mandatory for complex, unclear, or performance-related backend issues, require operation/trace correlation, and explicitly retain useful added instrumentation.
- Updated the frontend checkout's [`AGENTS.md`](../../re-vscode/AGENTS.md) with the same diagnostic expectation, emphasizing correlation from frontend operation IDs through backend spans and keeping instrumentation after the fix.

## Problems and Resolutions

- The backend already had Grafana/Tempo troubleshooting guidance, but it did not explicitly state that newly added diagnostic spans and logs should remain after the issue is fixed. Strengthened the existing guidance rather than creating a conflicting duplicate section.
- The working tree contains unrelated user changes. Left them untouched.

## Validation

- Inspected both files and confirmed the new guidance is under their observability/telemetry rules.
- Used `rg` to check both instruction files for Grafana, Tempo, and instrumentation-retention wording.
- No build or tests were run; this change only updates agent documentation.

## Performance and Process Reflection

- Total wall-clock duration: approximately 2 minutes.
- Investigation: approximately 1 minute; editing and review: approximately 1 minute; build/test/wait time: 0 minutes.
- No retries, tooling delays, or worktree conflicts. No build or test command was run because behavior and code were unchanged.
- A focused search of the relevant instruction sections was sufficient; reading or validating the entire projects would not add useful coverage for this documentation-only change.

## Final Outcome

- Both backend and frontend instructions now direct agents to use Grafana and Tempo for complex diagnostics, add missing useful instrumentation, and retain it after resolution.
- No implementation, tests, or unrelated files were changed.
