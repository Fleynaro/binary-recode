# Switch Analysis Reference Flow Investigation

## Task Statement

Trace the references produced by Switch Analysis through the legacy analysis context, event conversion and persistence layers, and downstream consumers. Determine exactly where the references are stored, whether they are durable under current configuration, how they are used by the decompiler or other analysis components, and clarify the distinction between a stored reference and a stored switch-table object. Update the analyzer architecture report with source-backed findings.

## Execution Timeline

- 2026-10-13 19:04 UTC — Began tracing `computed_jump` references from the switch analyzer and located the legacy context, adapter, project reference model, persistence, and decompiler call sites. One broad search included a nonexistent `runtime/decompiler` directory; the valid source locations are being identified through repository inventory.
- 2026-10-13 19:04–19:06 UTC — Confirmed the two promotion gates, producer-scoped event and SQLite replacement, query API, and current downstream use. Updated the main report to distinguish the persisted legacy references from temporary references synthesized by the decompiler’s own jump-table pass.
- 2026-10-13 19:06–19:07 UTC — Revalidated all report links and checked that the final architecture report remains English-only and contains the expected source-backed distinction.

## Implementation Details

- Updated [`../services/analyzers/ANALYZER_ARCHITECTURE.md`](../services/analyzers/ANALYZER_ARCHITECTURE.md) with the exact temporary-context → adapter → event → SQLite/projection/query path and the consumers that were verified in source.
- Traced creation in [`../services/analyzers/decompiler_switch_analysis/src/decompiler_switch_analysis.cppm`](../services/analyzers/decompiler_switch_analysis/src/decompiler_switch_analysis.cppm) and gating/publication in [`../runtime/project/analysis/legacy_analysis_adapter.cppm`](../runtime/project/analysis/legacy_analysis_adapter.cppm); traced atomic row replacement in [`../runtime/storage/reference_projection.cppm`](../runtime/storage/reference_projection.cppm) and decompiler query behavior in [`../services/decompiler/decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm).
- No source code or runtime behavior changed.

## Problems and Resolutions

- A broad `rg` command reported that `runtime/decompiler` does not exist. This was a path assumption, not a source or environment failure; repository file inventory will be used to find the actual decompiler modules.
- A second targeted command guessed `runtime/project/runtime_view.cppm`, which also does not exist, and an early filename regex was too restrictive to return the relevant modules. Both searches took under a second; source inventory and narrower searches located the actual files under `services/decompiler`, `runtime/projections`, and `runtime/project/analysis`.
- One broad cross-reference search produced more output than the tool could show usefully. It was narrowed to the service query call, the analyzer consumers, and the reference-set reducer; no code or evidence was changed by this.

## Validation

- Relative Markdown link validation: 98 links across both reports checked, 0 missing targets.
- Content check: the main report is 793 lines and contains no Cyrillic characters, consistent with the repository’s English-documentation rule.
- Source checks confirmed that the decompiler service's only `IProjectQuery::references_from` call is for imported-call `call_return` classification; the indirect-tail helpers construct their own temporary `computed_jump` references from fresh recovered table targets.
- No build or tests were run: this was a source-backed documentation update only.

## Performance and Process Reflection

- Start: 2026-10-13 19:04:19 UTC. Completion: approximately 2026-10-13 19:07:06 UTC. Total wall-clock duration: about 2 minutes 47 seconds.
- Estimated allocation: investigation 1 minute 35 seconds; report editing 42 seconds; validation 20 seconds; path/search retries and setup 10 seconds. No material wait time.
- Builds/tests: none run (zero attempts and zero duration), intentionally skipped because only Markdown changed. No formatters or static-analysis tools were run. No agents or additional worktrees were used.

## Final Outcome

- Completed the source trace and clarified that a promoted `computed_jump` is a generic queryable reference row, not a switch-table record; under current defaults it is not durable because legacy promotion is disabled.
