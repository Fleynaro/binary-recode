# Reduce Listing Work During Analysis

## Task Statement

Implement source changes with substantial performance potential from the analyzer and provider optimization plan. Do not start a build, tests, benchmarks, analysis, or post-edit verification. Stop after the edits.

## Execution Timeline

- 2026-12-03 12:42:56 UTC. Started static inspection of the compatibility adapter and the existing Listing stream.
- 2026-12-03 12:45:41 UTC. Completed the SQLite stream and adapter edits and updated the module documentation.

## Implementation Details

The compatibility adapter used a transient 512-row cursor page for reconciliation. Each call could reopen the same immutable scope even when the previous page ended inside it. The adapter now merges its ordered local instructions with the existing scope-once Listing stream. The SQLite reader pins one budgeted scope group across batches of up to 512 rows and releases its cache mutex before invoking the consumer. The model projection forwards the same batch to the adapter. The adapter keeps one output scope and publishes it as it advances. A selected profile with an empty local instruction map skips the persisted Listing scan. Complete profiles still reconcile omitted rows under their target owner.

For a dense 3,500–4,300-row scope, the old loop could read and deserialize the same group for roughly 7–9 cursor calls. The new path traverses each active scope once during reconciliation and retains the existing one-group storage budget, one 512-row DTO buffer, and one output scope. There is no new persistent data, project-wide index, or cache allocation policy. The elapsed time impact is unmeasured.

[Optimization plan](2026-12-03_12-37-36_analyzer-provider-optimization-plan.md) · [SQLite Listing reader](../runtime/storage/sqlite_listing_query.cppm) · [Projection](../runtime/projections/software_model_projection.cppm) · [Compatibility adapter](../runtime/project/analysis/legacy_analysis_adapter.cppm) · [Module documentation](../runtime/project/analysis/README.md)

## Problems and Resolutions

An initial merge patch did not apply because one existing expression spanned two lines. The subsequent edit used the exact source block. The persisted scope scan already had the required visibility and overlay semantics, so the change reuses it without a format or schema change.

## Validation

No builds, tests, benchmarks, analysis runs, or post-edit checks were performed, as requested.

## Performance and Process Reflection

Elapsed time was about 3 minutes, including source inspection and edits. The targeted source reads took seconds each. One patch context retry took less than a minute. Build, test, benchmark and external wait time were zero. There were no agents, rebases, or worktree conflicts.

## Final Outcome

The source now uses a single Listing stream for reconciliation and skips the Listing pass for a selected profile with no decoded instruction output. Runtime performance and correctness remain unverified.
