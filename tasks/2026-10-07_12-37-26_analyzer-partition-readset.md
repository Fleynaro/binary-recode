# Analyzer Partition Read-Set Currentness

## Task Statement

Continue the hypothesis-system integration and test plans. Investigate the remaining analyzer scheduling requirements around typed input partitions and read-set freshness, then implement the next safe, testable slice that replaces or strengthens the current opaque self-reported fingerprint contract. Analyzer results must be tied to the exact input evidence they consumed; stale results must not publish or retire completed hypothesis output. Add focused regression tests, update the plan, progress report, test ledger, module documentation, and this report. Preserve the serialized project commit lane and do not release the project mutation lock unless every analyzer dependency has snapshot/currentness semantics.

## Execution Timeline

- **2026-10-07 12:37:26 UTC** — Began the next analyzer-currentness checkpoint after finalizing the project-query snapshot slice.

 - **12:38–12:42 UTC (estimate)** — Inspected `AnalyzerResult`, scheduler validation, prior checkpoint notes, test coverage, and remaining read-set requirements. Confirmed the aggregate token was caller-supplied and only compared with the producer-set event.
 - **12:42–12:46 UTC (estimate)** — Added typed partition declarations and exact hypothesis references, canonical bounded SHA-256 framing, scheduler-side digest recomputation, complete-partition enforcement for producer collections, bounded OTel read counts, and focused regression tests.
 - **12:46–12:48 UTC** — Formatted core/runtime and ran focused runtime tests twice, adding the producer collection guard to the second run.
 - **12:48–12:49 UTC** — Updated module documentation, integration/test plans, progress report, ledger, and this report; ran tidy and `git diff --check`.

## Implementation Details

- [`core/contracts/analyzer.cppm`](../core/contracts/analyzer.cppm) now defines stable semantic partition kinds, typed partition reads, exact immutable hypothesis-ID reads, and `AnalyzerReadSet`. The canonical helper sorts IDs and partition entries, uses length-prefixed versioned bytes, and rejects empty or duplicate IDs/keys, unknown partition kinds, incomplete enumerations, excessive item/field sizes, and over-budget serialized input.
- [`runtime/analysis/analysis_scheduler.cppm`](../runtime/analysis/analysis_scheduler.cppm) recomputes the digest for analyzer output instead of trusting a self-reported aggregate. Every nonempty output must declare an exact input or a partition. A completed producer-set output must include at least one complete partition so a list of known IDs cannot hide new or omitted collection members. The scheduler checks producer namespace/version and the event fingerprint before collecting output. Telemetry records only total read-item count, not IDs, keys, or tokens.
- [`runtime/tests/runtime_tests.cppm`](../runtime/tests/runtime_tests.cppm) covers order-independent partition and ID hashing, token sensitivity, duplicate and incomplete-read rejection, output without a declared read, exact-ID-only completed-collection rejection, producer identity/version, forged fingerprint rejection, cancellation/failure gates, and registry metadata validation.
- Updated [`core/contracts/README.md`](../core/contracts/README.md), [`runtime/analysis/README.md`](../runtime/analysis/README.md), [`HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md), [`HYPOTHESIS_SYSTEM_TEST_PLAN.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_TEST_PLAN.md), [`HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md), and [`HYPOTHESIS_TEST_LEDGER.md`](../runtime/tests/HYPOTHESIS_TEST_LEDGER.md).

## Problems and Resolutions

- Adding exact hypothesis IDs changed `AnalyzerReadSet` aggregate field order; two test fixtures still used the previous one-field aggregate form. Replaced them with explicit field assignments and added a regression covering ID ordering and duplicate IDs.
- The scheduler initially reported only partition counts. Changed this to a bounded aggregate read-item count so exact-ID reads are represented without exposing high-cardinality values.
- Exact IDs cannot safely authorize a completed producer collection: they do not declare collection scope or prove complete enumeration. Added a scheduler rejection and regression requiring at least one complete partition for producer-set output.
- Two broad documentation patches did not apply because target text differed from expected context; no partial changes were applied. Reapplied edits in smaller exact-context patches.
- `tidy.bat core --check` failed because clang-tidy cannot parse MSVC `.ifc` module consumers; it reported failure for 2/2 analyzed units without actionable source diagnostics. This matches the existing tool limitation. `tidy.bat runtime --check` passed while skipping 204 module consumers.

## Validation

- `.\format.bat core` — passed twice, formatting 197 files per run; paired core/runtime run wall times were about 10.6 and 10.5 seconds.
- `.\format.bat runtime` — passed twice, formatting 206 files per run.
- `.\build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.AnalyzerReadSetFingerprintIsCanonicalAndComplete:RuntimeInfrastructureTest.AnalysisSchedulerRejectsOutputWithoutTypedReadSet:RuntimeInfrastructureTest.AnalysisSchedulerCarriesTypedHypothesisPublication:RuntimeInfrastructureTest.AnalysisSchedulerUsesRegisteredProducerDescriptorSnapshot:RuntimeInfrastructureTest.AnalysisSchedulerRejectsForeignProducerPublication:RuntimeInfrastructureTest.AnalysisSchedulerRejectsProducerVersionMismatch:RuntimeInfrastructureTest.AnalysisSchedulerRejectsUnboundProducerReadSet:RuntimeInfrastructureTest.AnalysisSchedulerDiscardsIncompleteProducerOutputs:RuntimeInfrastructureTest.AnalyzerRegistryValidatesGraph` — passed, 1/1 CTest entry; command 25.8 seconds, CTest 0.26 seconds.
- `.\build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.AnalyzerReadSetFingerprintIsCanonicalAndComplete:RuntimeInfrastructureTest.AnalysisSchedulerRejectsOutputWithoutTypedReadSet:RuntimeInfrastructureTest.AnalysisSchedulerCarriesTypedHypothesisPublication:RuntimeInfrastructureTest.AnalysisSchedulerUsesRegisteredProducerDescriptorSnapshot:RuntimeInfrastructureTest.AnalysisSchedulerRejectsForeignProducerPublication:RuntimeInfrastructureTest.AnalysisSchedulerRejectsProducerVersionMismatch:RuntimeInfrastructureTest.AnalysisSchedulerRejectsUnboundProducerReadSet:RuntimeInfrastructureTest.AnalysisSchedulerRequiresPartitionForCompletedProducerSet:RuntimeInfrastructureTest.AnalysisSchedulerDiscardsIncompleteProducerOutputs:RuntimeInfrastructureTest.AnalyzerRegistryValidatesGraph` — passed after adding the collection guard, 1/1 CTest entry; command 25.5 seconds, CTest 0.15 seconds.
- `.\tidy.bat runtime --check` — passed; analyzed 2 compatible translation units and skipped 204 MSVC module consumers (about 7.7 seconds for parallel tidy checks).
- `.\tidy.bat core --check` — failed for the known MSVC `.ifc` parsing limitation, 2/2 analyzed units; no actionable source diagnostic was emitted.
- `git diff --check` — passed; Git printed only existing LF-to-CRLF normalization warnings.
- `rg -n "input_read_set_fingerprint|read_partition_count|input_read_set|AnalyzerReadSet|AnalyzerPartitionKind" core runtime services` — confirmed the old fingerprint field and partition-count attribute are no longer referenced in searched source trees.

The task stayed on focused runtime tests because only the analyzer contract and scheduler validation changed. The compiler rebuilt dependent core/runtime modules during both focused commands.

## Performance and Process Reflection

- Total wall-clock time: **12 minutes 43 seconds** (12:37:26–12:50:09 UTC).
- Estimated time: **4–5 minutes investigation**, **3–4 minutes editing/docs**, **about 51 seconds focused builds/tests**, **about 11 seconds formatting**, and **about 8 seconds parallel tidy checks**. Remaining time was review, setup, and documentation reconciliation; estimates use command wall time and milestone timestamps.
- Each focused runtime validation ran once per filter (two total). Core and runtime formatting each ran twice because the final collection guard changed code after the first format pass.
- The core tidy check ran once and failed due to the known MSVC module-interface limitation. No retry was made because the failure mode was understood and unrelated to actionable source diagnostics. Runtime tidy and diff checks each ran once.
- No subagents, worktrees, merge conflicts, or blocked-file delays occurred. One test-fixture compatibility issue and two patch-context mismatches were corrected in the same worktree.
- A shorter initial inspection of all `AnalyzerReadSet` aggregate initializers would have caught the fixture issue before formatting/building. Smaller grouped documentation patches would have avoided the two patch-context retries.

## Final Outcome

Typed analyzer read declarations and scheduler-side canonical digest binding are implemented and covered by focused tests. Completed producer collections require a complete partition; exact hypothesis IDs remain available as supplemental direct reads. Documentation and the test ledger now reflect this contract.

Provider-supplied partition tokens are still not recomputed against current partition contents. Negative-dependency subscriptions, commit-time freshness validation, stale-work retry, analyzer input materialization, WorkKey coalescing/backpressure, and safe release/reacquisition of the project lock remain open. This checkpoint does not complete the overall hypothesis-system integration plan.
