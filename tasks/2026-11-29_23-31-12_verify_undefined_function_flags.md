# Verify Undefined Function Creation Flags

## Task Statement

Trace every function-creation path used by the undefined-function analyzer and verify that every function it creates is persisted with the `undefined` flag set. Explain why `FUN_14000B6DF` previously appeared as a normal function, identify any flag propagation gaps across local and persisted contexts, and fix any incorrect creation path found. Preserve existing project entities on repeated analysis.

## Execution Timeline

- 2026-11-29 23:31 UTC: Started tracing undefined-function creation and snapshot persistence paths.
- 2026-11-29 23:33 UTC: Enumerated every creation call in the undefined-function analyzer. Found one semantic inferred path passing `true` and two residual coverage fallback paths passing `false`.
- 2026-11-29 23:34 UTC: Followed the flag through `AnalysisContext`, function event serialization, SQLite projection decode, and legacy re-analysis merging. Confirmed the bit is preserved; the false value originates at creation.

## Implementation Details

No source code changed. `UndefinedFunctionCoverageAnalyzer` has three calls to `AnalysisContext::create_project_coverage_function`:

- The CFG/inferred candidate path passes `true`, so it creates an undefined function (`services/analyzers/undefined_function/src/undefined_function_coverage.cppm`, around line 1337).
- The project-backed residual coverage fallback passes `false` (around line 729).
- The local-context residual coverage fallback also passes `false` (around line 1452).

`create_project_coverage_function` copies that argument directly to `Function.undefined` before inserting the object and emitting `function_added` (`services/analyzers/shared/src/analyzer_context.cppm`, line 6057). The event serializer writes `is_undefined` from the same field (`core/events/function_events.cppm`, line 354), and the SQLite projection reconstructs it from that field (`runtime/projections/software_model_projection.cppm`, line 7055). The partial analyzer promotion path merges the local flag with the existing snapshot using logical OR, so re-analysis does not silently clear an already-true flag (`runtime/project/analysis/legacy_analysis_adapter.cppm`, line 1486).

Therefore the non-Undefined classification is intentional for residual `coverage-fallback` owners, not a persistence/indexing loss. Existing tests and analyzer documentation explicitly codify this distinction. With the strict default entry-reference option enabled, a residual run without an eligible reference is rejected; when the option is disabled, the analyzer may create a non-undefined coverage owner for residual instructions. An already-persisted false coverage owner remains false on partial reruns unless explicitly reclassified; current analyzer creation skips duplicate entries rather than rewriting existing function metadata.

## Problems and Resolutions

The original suspicion was that the `undefined` bit might be dropped between local analyzer state and SQLite, causing the UI to place a function in Internal. Tracing the complete write/read path ruled that out. The analyzer's coverage fallback deliberately supplies `false`, while the CFG-inferred path supplies `true`. No fix was applied because this request asked to audit the behavior and the repository currently documents/tests coverage-only ownership as a separate, non-undefined classification. Whether reference-qualified coverage fallbacks should instead appear under Undefined is a product-semantics decision.

## Validation

Read-only source audit using `rg` and bounded source excerpts. Confirmed all three analyzer call sites and the flag's assignment, event serialization, SQLite projection decode, and partial-run merge. No tests or builds were run because no source behavior was changed and the request was to trace the existing classification.

## Performance and Process Reflection

The investigation took about 3 minutes wall-clock (23:31–23:34 UTC). Source search and excerpt review took roughly 2 minutes; report writing took under 1 minute. No builds or tests were run. One initial broad search included an invalid path and returned a nonzero result immediately; a later PowerShell quoting issue affected a line-number search, and narrower searches succeeded. No agents or worktrees were used. A focused source search by the three analyzer call sites was the fastest way to establish whether this was creation-time classification or persistence loss.

## Final Outcome

Confirmed that not every function created by the undefined-function coverage analyzer receives `undefined=true`: inferred CFG candidates do, residual coverage fallbacks do not. The latter value is propagated faithfully into the event log and SQLite projection and remains false on partial re-analysis. No code changes were made. Follow-up is needed only if the intended product rule is to classify reference-qualified coverage fallbacks as undefined functions; that would require changing the two fallback call arguments/semantics and updating the tests and docs that currently assert `false`.
