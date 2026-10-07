# Analyzer Partition Freshness Contract

## Task Statement

Continue the active hypothesis-system objective: complete the integration plan and required test plan, guided by the current progress report and original idea. Advance the next open scheduler and producer-lifecycle requirement by binding each native completed producer publication to its analyzer's declared stable producer namespace, semantic version, and output read-set fingerprint. Add focused regression tests and synchronize the plan, progress report, test ledger, and execution documentation. Preserve the existing immutable hypothesis history, atomic publication, cancellation/failure behavior, and project commit-lane architecture. Treat per-partition token recomputation/currentness and stale retry as separate follow-up work if the existing project query contract cannot validate them safely in this slice.

## Execution Timeline

- **2026-10-07 12:12:33 UTC** — Started this checkpoint and created the report before investigation.
- **12:12–12:16 UTC (estimated)** — Traced the plan's INC-05/07 contract, native scheduler interface, coordinator, project query, existing struct-field read-set fingerprints, and current publication-set event. Confirmed the event stores a read-set string, but the scheduler has no analyzer-owned producer identity and no generic partition-token validator.
- **12:16–12:18 UTC (estimated)** — Added producer namespace/version metadata to `AnalyzerDescriptor`, an input read-set fingerprint to `AnalyzerResult`, validation for every completed publication set, and registration-time metadata-pair validation. Extended tests for wrong producer ownership and mismatched read-set tokens.
- **12:18–12:19 UTC (estimated)** — Changed registry ordering to return the exact descriptor snapshot captured at registration; added coverage that mutating an implementation's later descriptor cannot redirect output. Added a separate version-mismatch test and both halves of the incomplete metadata-pair case.
- **12:19–12:21 UTC** — Formatted, built and ran focused runtime/project filters, ran runtime tidy and core tidy, reviewed the focused diff, and ran `git diff --check`.
- **12:22:26 UTC** — Finalized this checkpoint report after the final documentation and whitespace review. Elapsed wall-clock time: approximately **9 minutes 53 seconds**.

## Implementation Details

`AnalyzerDescriptor` now declares optional producer namespace/version metadata and `AnalyzerResult` carries an input read-set fingerprint. The registry rejects half-specified producer metadata and returns `ScheduledAnalyzer` entries containing the exact descriptor snapshot captured at registration. Before the scheduler collects output, it checks every completed producer set against the captured namespace/version and the result's read-set token. The test helper mutates its live descriptor after registration to prove execution still uses the captured declaration.

The only production native `IAnalyzer` currently emits no producer set. Existing struct-field query fingerprints are content-sensitive but narrowly typed; the project query has no generic stable-partition fingerprint interface. This checkpoint therefore enforces descriptor/result/event agreement but does not claim live per-partition freshness.

## Problems and Resolutions

Investigation found that the event type already contained producer identity/version and a read-set fingerprint, but the native analyzer contract did not. The scheduler also used to call `analyzer->descriptor()` at run time even though the registry had stored the registration-time descriptor. The fix carries the captured descriptor with the scheduled implementation and checks output against that immutable declaration.

No generic project-query API currently recomputes arbitrary stable partition fingerprints at commit time. This checkpoint binds the analyzer-reported token to the event token and defers typed partition enumeration/currentness checks to a separate contract; it does not claim that an opaque hash is fresh.

An intermediate patch attempt mixed contexts from two files and was rejected without mutation; it was reapplied as separate file sections. `tidy.bat core --check` exited 1 after **8.22 seconds** because clang-tidy skipped MSVC `.ifc` module consumers and reported `clang-tidy failed for 2 of 2 files`; no actionable source diagnostic was produced. Normal core/runtime/project module builds passed.

## Validation

- `.\format.bat core` — passed (**6.67 s**, 197 files).
- `.\format.bat runtime` — passed twice (**10.33 s** and final **11.40 s**, 206 files each); the final run included descriptor snapshot, wrong-version, and registry assertions.
- `.\build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.AnalysisSchedulerCarriesTypedHypothesisPublication:RuntimeInfrastructureTest.AnalysisSchedulerUsesRegisteredProducerDescriptorSnapshot:RuntimeInfrastructureTest.AnalysisSchedulerRejectsForeignProducerPublication:RuntimeInfrastructureTest.AnalysisSchedulerRejectsProducerVersionMismatch:RuntimeInfrastructureTest.AnalysisSchedulerRejectsUnboundProducerReadSet:RuntimeInfrastructureTest.AnalysisSchedulerRejectsStaleAnalyzerRevision:RuntimeInfrastructureTest.AnalysisSchedulerDiscardsOutputWhenCancelled:RuntimeInfrastructureTest.AnalysisSchedulerRejectsInvalidTask:RuntimeInfrastructureTest.AnalysisSchedulerContainsTaskException:RuntimeInfrastructureTest.AnalysisSchedulerContainsAnalyzerException:RuntimeInfrastructureTest.AnalysisSchedulerFailureDiscardsEarlierPublicationResults:RuntimeInfrastructureTest.AnalyzerRegistryValidatesGraph` — final run passed all 12 selected cases; command duration **20.03 s**, CTest **0.18 s**. An earlier 10-case version of the filter also passed before the captured-descriptor and wrong-version cases were added.
- `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.CompleteCandidateProfilePublishesAndReplacesAtomically:ProjectRuntimeTest.UncalledFunctionEntryPointerWriteProducesStructField` — passed both selected project tests before and after switching registry order to captured descriptors. Final run took approximately **45.6 s**, with **11.23 s** test time and **11.36 s** CTest time. The earlier run, after adding analyzer contract fields, took approximately **56.3 s**, with **16.01 s** test time and **16.25 s** CTest time.
- `.\tidy.bat runtime --check` — passed after final code changes in **8.03 s**; it analyzed two compatible translation units and skipped 204 MSVC `.ifc` module consumers.
- `.\tidy.bat core --check` — failed once as described above; no fix mode was run.
- `git diff --check` — passed twice, including after final source review; only existing LF-to-CRLF normalization warnings appeared.
- No full all-mode suite was run. The focused runtime group exercises the changed scheduler/registry contracts; the project group compiles consumers and checks producer publication integration.

## Performance and Process Reflection

- Total wall-clock duration: approximately **9 minutes 53 seconds**.
- Estimated active time: **3 minutes** investigation, **2 minutes 30 seconds** editing/documentation, **2 minutes 10 seconds** tests/builds (about two minutes of that was project build/test), **25 seconds** formatting/static checks, and **1 minute 4 seconds** patch review/report work. Estimates use observed command durations and wall-clock intervals.
- Runtime tests were run twice: the 10-case filter passed before registry snapshot hardening, then the final 12-case filter passed. Project integration ran twice because the registry return contract changed after the first pass; both passed. This focused expansion avoided repeating the all-mode suite.
- Runtime formatting ran twice because source/test edits followed the first format; core formatting ran once. Runtime tidy ran after final source edits and passed. Core tidy was attempted once and failed due MSVC module-parser support; no source-level fix could resolve it.
- One patch attempt was rejected for mixed-file context and corrected in seconds. There were no agent/worktree conflicts, blocked files, duplicated implementation, dependency downloads, or test failures.
- For the next step, define typed stable partition keys and a commit-time fingerprint provider before analyzers claim freshness. The current token-equality rule binds the result to its event but cannot establish that those inputs remain current.

## Final Outcome

Completed producer identity/version declaration, registration-time descriptor capture, and result-to-publication read-set token binding, with 12 focused runtime cases and two project integration cases passing. Progress and test documentation are synchronized.

This does **not** complete partition freshness. The input fingerprint remains opaque and self-reported; no typed partition/read-set input or commit-time token recomputation exists. Freshness across unrelated project revisions, stale retries, completion/budget states, partial-delta policy, WorkKey coalescing/backpressure, and external cancellation remain open. Keep the full hypothesis-system goal active.
