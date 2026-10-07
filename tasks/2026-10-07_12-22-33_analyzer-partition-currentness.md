# Analyzer Partition Currentness

## Task Statement

Continue the full hypothesis-system integration objective. Build on the newly enforced analyzer-owned producer identity and result-bound input token by adding explicit analyzer completion/budget status semantics. Ensure partial or budget-incomplete runs cannot publish or retire a completed producer set, with focused regression tests and synchronized plan, progress, ledger, module documentation, and execution report. Investigate typed stable partition read dependencies and commit-time currentness as the next scheduler requirement; preserve the single-writer commit lane and fail-closed publication semantics.

## Execution Timeline

- **2026-10-07 12:22:33 UTC** — Started this checkpoint and created the report before investigation.
- **12:22–12:25 UTC (estimated)** — Inspected the analyzer contract, candidate/read-set query APIs, `ProjectSession::analyze_impl`, and coordinator locking. Confirmed analysis currently holds the project mutation mutex for the entire coordinator run, and `AnalysisSnapshot.query` points at the mutable projection rather than a copied project snapshot. Releasing the lock to test stale/unrelated partition commits would therefore be unsafe without first adding a genuinely pinned project query view.
- **12:25 UTC** — Narrowed this checkpoint to the immediately safe producer lifecycle requirement: explicit completion status and budget-incomplete output suppression. Typed partition currentness and lock-free analysis remain open follow-up work.
- **12:25–12:27 UTC** — Added completion-status semantics, the scheduler output gate and tests for both partial and budget-incomplete results. Updated the integration/test/progress documentation, formatted core/runtime, and ran focused runtime and project integration builds/tests plus tidy and diff checks.
- **12:28:11 UTC** — Finalized the checkpoint report after the final test/documentation link review. Elapsed wall-clock time: approximately **5 minutes 38 seconds**.

## Implementation Details

[`../core/contracts/analyzer.cppm`](../core/contracts/analyzer.cppm) now defines `AnalyzerCompletionStatus::{complete, partial, budget_incomplete}` and stores it on `AnalyzerResult`, defaulting to `complete` for existing implementations. [`../runtime/analysis/analysis_scheduler.cppm`](../runtime/analysis/analysis_scheduler.cppm) retains diagnostics from a non-complete result, adds a bounded warning/telemetry category, and discards its commands, affected entities, and every typed hypothesis event before report aggregation. This blocks a partial producer enumeration from being treated as an authoritative completed-set replacement. [`../runtime/tests/runtime_tests.cppm`](../runtime/tests/runtime_tests.cppm) tests both non-complete statuses with an ordinary command and a completed producer-set event.

The focused search also found that [`ProjectSession::analyze_impl`](../runtime/project/project_session.cppm) holds the session mutation mutex for the whole analysis coordinator call, while `AnalysisSnapshot.query` is the mutable projection. Currentness across interleaved revisions cannot be safely demonstrated until that path gains a genuinely pinned read view. This checkpoint implements the safe completion gate and documents typed partition/currentness as open work.

## Problems and Resolutions

Investigation found a prerequisite gap for commit-time partition currentness: analysis serializes all session mutations behind a mutex, and analyzer inputs retain a pointer to the live projection rather than a fixed query view. Unlocking the session during analysis now would expose mutable state to concurrent readers and writers. This checkpoint therefore advances the explicit completion/budget contract, which is independently useful and does not pretend to validate partition freshness.

There were no test/build failures. Core clang-tidy could not parse the MSVC `.ifc` module consumers and failed for two files; runtime tidy passed. This is a tooling limitation and produced no actionable source diagnostic.

## Validation

- `.\format.bat core` — passed (**6.56 s**, 197 files).
- `.\format.bat runtime` — passed (**10.12 s**, 206 files).
- `.\build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.AnalysisSchedulerCarriesTypedHypothesisPublication:RuntimeInfrastructureTest.AnalysisSchedulerUsesRegisteredProducerDescriptorSnapshot:RuntimeInfrastructureTest.AnalysisSchedulerRejectsForeignProducerPublication:RuntimeInfrastructureTest.AnalysisSchedulerRejectsProducerVersionMismatch:RuntimeInfrastructureTest.AnalysisSchedulerRejectsUnboundProducerReadSet:RuntimeInfrastructureTest.AnalysisSchedulerDiscardsIncompleteProducerOutputs:RuntimeInfrastructureTest.AnalysisSchedulerRejectsStaleAnalyzerRevision:RuntimeInfrastructureTest.AnalysisSchedulerDiscardsOutputWhenCancelled:RuntimeInfrastructureTest.AnalysisSchedulerRejectsInvalidTask:RuntimeInfrastructureTest.AnalysisSchedulerContainsTaskException:RuntimeInfrastructureTest.AnalysisSchedulerContainsAnalyzerException:RuntimeInfrastructureTest.AnalysisSchedulerFailureDiscardsEarlierPublicationResults:RuntimeInfrastructureTest.AnalyzerRegistryValidatesGraph` — passed the 13 selected runtime cases; command **25.72 s**, CTest **0.20 s**. The incomplete-output test exercises both `partial` and `budget_incomplete` values.
- `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.CompleteCandidateProfilePublishesAndReplacesAtomically:ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField` — passed both selected project cases; command approximately **50.2 s**, with **9.41 s** test time and **9.51 s** CTest time.
- `.\tidy.bat runtime --check` — passed (**7.57 s**); clang-tidy processed two compatible files and skipped 204 MSVC `.ifc` module consumers.
- `.\tidy.bat core --check` — failed (**7.35 s**) because the tool skipped module consumers and ended with `clang-tidy failed for 2 of 2 files`; normal core/runtime/project builds passed.
- `git diff --check` — passed after all source and documentation edits; only existing LF-to-CRLF normalization warnings were emitted.
- No all-mode suite was run. The focused runtime filter exercises the changed scheduler contract and the project filter checks the project commit path.

## Performance and Process Reflection

- Total wall-clock duration: approximately **5 minutes 38 seconds**.
- Estimated active time: **1 minute 30 seconds** investigation, **1 minute 20 seconds** implementation/documentation, **1 minute 16 seconds** build/test wall time, **25 seconds** formatting/tidy, and **35 seconds** result review/report updates. Estimates use observed command durations and task intervals.
- One focused runtime filter was run after implementation and passed; one focused project filter was run to verify callers and the production publication path. The complete all-mode suite was intentionally skipped because the change only affects scheduler result acceptance and the focused runtime/project wrappers compiled the affected boundaries.
- Formatting was run once per modified C++ module group. Runtime tidy passed; core tidy was attempted once and failed for the known MSVC `.ifc` parser limitation. No agent/worktree conflicts, failed test runs, or dependency/setup delays occurred.
- For the next partition-currentness task, first create an immutable project query/snapshot abstraction and a typed partition token API, then permit analysis to leave the session lock and revalidate exact tokens before commit. Without both pieces, a concurrency test would not represent safe runtime behavior.

## Final Outcome

Added an explicit `complete`/`partial`/`budget_incomplete` result contract. The scheduler now exposes proposals only from complete runs, protecting the previous completed producer set from partial or budget-stopped analysis. Focused runtime and project tests passed, and documentation was updated.

Typed partition currentness, stale retries, and lock-free analyzer execution remain open. This checkpoint does not complete the full integration goal; continue it until the planned partition/read-set, scheduler, layout, and frontend contracts are implemented and tested.
