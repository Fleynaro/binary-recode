# Analyzer Scheduler Output Contract

## Task Statement

Continue the active goal of completing `todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md`, completing the required cases from `todo/hyp-system/HYPOTHESIS_SYSTEM_TEST_PLAN.md`, and realizing the original user intent in `todo/hyp-system/IDEA.md`. This checkpoint advances the analyzer contract and scheduler path so native analyzer results can carry typed hypothesis outputs and completed producer publications through the project commit lane. Preserve atomic publication, revision-pinned inputs, and the rule that failed or cancelled work cannot replace the last completed output. Add focused regression coverage and update the plan, progress report, test ledger, and execution report.

## Execution Timeline

- **2026-10-07 11:56:16 UTC** — Started this checkpoint and created its report before source investigation.
- **11:56–12:01 UTC (estimated)** — Traced `AnalyzerResult`, scheduler report collection, coordinator publication, current cancellation/task contracts, and relevant plan/test-ledger entries.
- **12:01–12:07 UTC (estimated)** — Added typed hypothesis output to the analyzer result/report path, guarded thrown/invalid/stale/cancelled task outcomes, and added focused scheduler regression tests.
- **12:07 UTC** — Formatted runtime sources and confirmed the then-current six-test scheduler group; added a seventh test for synchronous analyzer entry-point exceptions.
- **12:10:04 UTC** — Resumed this checkpoint after context compaction; verified the active worktree and report state.
- **12:10–12:11 UTC** — Reran the complete seven-case scheduler group, project publication integration cases, runtime tidy, and final diff whitespace check; synchronized progress/test documents.
- **12:12:27 UTC** — Finalized the checkpoint report after the final status/diff review. Elapsed wall-clock time from task start: approximately **16 minutes 11 seconds**.

## Implementation Details

- [`../core/contracts/analyzer.cppm`](../core/contracts/analyzer.cppm) extends `AnalyzerResult` with typed `HypothesisEvent` proposals. The scheduler can now carry hypothesis output without allowing analyzers to mutate the durable store directly.
- [`../runtime/analysis/analysis_scheduler.cppm`](../runtime/analysis/analysis_scheduler.cppm) adds the typed output to `SchedulerReport`, rejects invalid task handles, contains synchronous analyzer and asynchronous task exceptions, rejects output stamped with a different snapshot revision, and discards the whole report after cancellation or any analyzer failure. The snapshot comparison is intentionally global and conservative until per-partition fingerprints exist. Bounded telemetry records typed event counts at analyzer and run boundaries.
- [`../runtime/project/analysis/analysis_coordinator.cppm`](../runtime/project/analysis/analysis_coordinator.cppm) combines successful scheduler output with legacy adapter typed events and publishes it with ordinary analysis facts through the existing mixed commit path.
- [`../runtime/tests/runtime_tests.cppm`](../runtime/tests/runtime_tests.cppm) adds seven focused cases for typed transport, stale revision, cancellation, invalid task, task-future exception, synchronous analyzer exception, and later-analyzer failure after an earlier typed proposal.
- [`../runtime/analysis/README.md`](../runtime/analysis/README.md), [`../runtime/project/analysis/README.md`](../runtime/project/analysis/README.md), [`../core/contracts/README.md`](../core/contracts/README.md), the [integration plan](../todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md), [progress report](../todo/hyp-system/HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md), [test plan](../todo/hyp-system/HYPOTHESIS_SYSTEM_TEST_PLAN.md), and [`../runtime/tests/HYPOTHESIS_TEST_LEDGER.md`](../runtime/tests/HYPOTHESIS_TEST_LEDGER.md) document the new contract and explicit remaining gaps.

## Problems and Resolutions

- The first source read used `core/diagnostics.cppm`, which does not exist at that path; the diagnostic module is under `core/domain/`. This was a read-only path-probe error and caused no source changes.
- A few intermediate patch applications failed because a file was included twice in one patch, a README context had changed, or formatting had shifted the target lines. Each rejected patch made no change; edits were reapplied against the current source.
- One `tidy.bat core --check` attempt exited 1 after about **9.83 seconds**. Clang-tidy could not parse MSVC module consumers using `.ifc` imports; output reported module-consumer skips and no actionable source diagnostic. Runtime tidy passed, and normal C++ module builds compiled the changed core contract.
- The first capture of the final scheduler test command was truncated by the output limit, so the command was rerun with a bounded output budget. The rerun completed successfully with an explicit pass result.

## Validation

- `.\format.bat core` — passed once (**7.884 s**, 197 files).
- `.\format.bat runtime` — passed three times (**12.241 s**, **11.506 s**, and **9.846 s**, 206 files each); the final run included the synchronous-exception test change.
- `.\build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.AnalysisSchedulerCarriesTypedHypothesisPublication:RuntimeInfrastructureTest.AnalysisSchedulerRejectsStaleAnalyzerRevision:RuntimeInfrastructureTest.AnalysisSchedulerDiscardsOutputWhenCancelled:RuntimeInfrastructureTest.AnalysisSchedulerRejectsInvalidTask:RuntimeInfrastructureTest.AnalysisSchedulerContainsTaskException:RuntimeInfrastructureTest.AnalysisSchedulerContainsAnalyzerException:RuntimeInfrastructureTest.AnalysisSchedulerFailureDiscardsEarlierPublicationResults` — final run passed all seven selected cases; wrapper duration **6.46 s**, CTest **0.11 s**. Earlier four- and six-case scheduler groups also passed before the final synchronous-exception case was added.
- `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.CompleteCandidateProfilePublishesAndReplacesAtomically:ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField` — passed both selected project integration cases after coordinator integration. The final rerun took **37.92 s** including incremental compilation, with **9.35 s** test time and **9.48 s** CTest time. Two earlier focused project runs also passed the same pair (approximately **76 s** and **46.3 s**, including rebuilds).
- `.\tidy.bat runtime --check` — passed three times (approximately **9.67 s**, **8.00 s**, and final **7.22 s**); the tool analyzed two compatible translation units and skipped 204 MSVC `.ifc` module consumers.
- `.\tidy.bat core --check` — failed once for the module-import parser limitation described above; no fix-mode command was run.
- `git diff --check` — passed before and after final documentation edits (about **0.1 s** each); only repository LF-to-CRLF normalization warnings appeared.
- No full all-mode suite was run in this checkpoint. The narrow runtime and project filters cover the changed scheduler contract and its commit-lane integration; a broader all-mode pass remains a later integration milestone.

## Performance and Process Reflection

- Total wall-clock duration: approximately **16 minutes 11 seconds**.
- Time allocation is estimated from command durations and work intervals: about **4 minutes** investigating the current contracts and plan, **5 minutes** editing implementation/tests/docs, **3 minutes** building and running focused tests, **1 minute** formatting/static checks, and **2 minutes 26 seconds** on command setup, patch retries, result review, and report updates.
- Scheduler tests were run in three successively widened filters (four, six, then seven cases) because the synchronous exception boundary was added after the initial implementation. This was a purposeful focused progression; the final seven-case run is the authoritative result.
- Project integration was run three times because coordinator changes and scheduler contract changes landed at different points; the final run reused the build and completed in under 38 seconds. A full build was intentionally not repeated because the touched runtime/project dependency path was covered by the focused wrappers.
- Runtime formatting and tidy were repeated after source edits; there was no agent/worktree conflict. Core tidy consumed about ten seconds but provided no useful source analysis due the `.ifc` limitation. The wrong-path probe and rejected patch attempts added under a minute combined.
- For the next scheduler slice, first define the partition/read-set identity and freshness contract in the plan and tests, then implement it with a small model and tests. This avoids treating repeated global-revision checks as a substitute for read-set correctness.

## Final Outcome

Completed typed hypothesis-event transport from native analyzer results through the scheduler report into the coordinator's mixed commit lane. Scheduler failure, cancellation, invalid task, exception, and stale global revision outcomes fail closed, with seven focused tests and two project integration tests passing. Plan, progress report, test plan, and test ledger are synchronized.

This checkpoint does **not** complete the integration goal. Per-analyzer input/output descriptors, precise partition read-set fingerprints and freshness validation, stale retries, completion and budget status, partial-delta policy, producer-wide cancellation wiring, WorkKey coalescing/backpressure, concurrent completion ordering, and a persistent producer lookup index remain open. The overall goal must remain active.
