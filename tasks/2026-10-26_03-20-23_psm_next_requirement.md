# Program Semantic Model Continuation: Machine-Read Text Paging

## Task Statement

Continue the full implementation of the Program Semantic Model and class-recovery objective in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. Preserve its complete requested scope: Global DFG extensions, public contracts, a standalone service, observability, automatic whole-program analysis, durable compact indexing, and all planned unit, integration, and stress tests based on `RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`. Reinspect the current worktree and plan, select the next materially incomplete requirement based on evidence, implement it with focused validation, and do not claim the overall objective is complete until every planned requirement is proven.

For this continuation, the selected requirement was to page the address-space names and image-content digests stored by `SemanticMachineDataReadFactTable` through the bounded shared fact-page cache, preserving view lifetime, opt-out behavior, telemetry, and snapshot compatibility. The existing compact snapshot checks also had to remain buildable under the current MSVC toolchain, and the malformed-input validation test had to remain present.

## Execution Timeline

- 2026-10-26 03:20:23 UTC - Created this report at task start.
- 2026-10-26 03:22 UTC - Audited unchecked P10 gates and selected machine-read text as the next bounded authoritative-payload gap: fixed image-read rows were paged, but their address-space/digest text still occupied the primary mapping.
- 2026-10-26 03:41 UTC - Implemented text-range paging, selected-string view ownership, spill accounting/copy/attachment, telemetry, opt-out assertions, and service documentation. Initial validation was blocked by repeatable MSVC C1001 in a snapshot test translation unit.
- About 03:52 UTC - Recorded the first validation checkpoint after four optimized focused build attempts and a Debug investigation. Optimized builds failed with C1001 in the snapshot codec test module; Debug compiled but its test processes encountered a modal protobuf runtime assertion before GoogleTest startup.
- Later in this continuation - Split compact snapshot coverage into a separate module and removed the ineffective per-source `/Od` override. The full focused build completed without C1001. Restored malformed-document validation as a separate test module after discovering it had been displaced during test isolation.
- 2026-10-26 04:24 UTC - Machine-read paging, telemetry assertions, test isolation, documentation, and final focused validation completed. Total elapsed wall time from task start: approximately 63 minutes 41 seconds.

## Implementation Details

- [class_recovery.cppm](../core/contracts/class_recovery.cppm) adds the selected-text payload owner to `SemanticMachineDataReadFactView` and keeps contiguous reads zero-copy while page-backed views own their selected address-space/digest bytes.
- [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm) accounts for the text segment as a shared fact-page range, copies and attaches that range under the existing `page_back_machine_data_read_rows` policy, and reports text bytes and page-backed state. It reserves the machine-read, memory-state, context, and relation-support counters early so bounded telemetry capture retains them.
- [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm) checks page eviction, retained selected strings, exact storage values, opt-out mapping parity, and spill telemetry. It now explicitly verifies that machine-read text byte counts and page-backed state are visible in the captured span.
- [class_recovery_compact_snapshot_tests.cppm](../services/class-recovery/tests/class_recovery_compact_snapshot_tests.cppm) isolates compact-container encoding, deterministic byte identity, public decode, streaming-store equivalence, corruption rejection, and codec telemetry from the cancellation/parser module that triggered C1001.
- [class_recovery_snapshot_input_validation_tests.cppm](../services/class-recovery/tests/class_recovery_snapshot_input_validation_tests.cppm) retains duplicate-property, wrong-table-type, and truncated-document rejection coverage as a separate small test module.
- [CMakeLists.txt](../services/class-recovery/tests/CMakeLists.txt) registers both isolated test modules. [tests/README.md](../services/class-recovery/tests/README.md) documents the split coverage, and [src/README.md](../services/class-recovery/src/README.md) documents machine-read text paging.
- [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) records this incremental P10 result and keeps the overall goal explicitly open.

## Problems and Resolutions

1. **MSVC C1001 in the snapshot codec test module.** Repeated optimized builds crashed the compiler at the snapshot-codec test translation unit. One-worker retry, moving the new view implementation out of the exported class, and a temporary per-source `/Od` option did not resolve it. The test was split into a dedicated compact-snapshot module; the ineffective `/Od` override was removed. A later focused build compiled and linked the full class-recovery test executable without C1001.
2. **Bounded span-capture attribute loss.** The spill span had more attributes than the test capture's 128-key limit. The direct spill regression first reported missing memory-state payload and context counters, then memory-state row count, then relation support-bundle counters. The relevant aggregate keys, including the new machine-read text metrics, are now reserved before broad per-table attributes and overwritten with final values. The spill regression passes with explicit checks for machine-read text bytes and page-backed state.
3. **Test assertion scope error.** The first added text-byte assertion referred to `machine_data_reads` outside its local fixture scope. The test now copies the expected byte count to an outer fixture variable; the next build compiled successfully.
4. **Malformed-input test preservation.** During test isolation, the duplicate-property/wrong-type/truncated-document test was absent from the source. It was restored in its own module and documented so isolation did not remove coverage.
5. **Debug test environment issue remains unexplained.** The Debug build completed, but both CTest and a `--gtest_list_tests` probe reproduced a modal `libprotobufd.dll` assertion (`non-zero size null string_view`) before GoogleTest startup. This was not treated as a code-test pass. Release/RelWithDebInfo focused validation was used for the completed gate.

## Validation

Commands and observed results:

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoverySnapshotCodec.CompactBinaryTableDirectoryRoundTripsAndRejectsCorruption` - RelWithDebInfo; 530-step focused build and link completed in about 6 minutes; CTest ran both registered executables and passed 2/2. The class-recovery executable received the requested filter.
- `.\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoverySnapshotCodec.CompactBinaryTableDirectoryRoundTripsAndRejectsCorruption` - passed 1/1 in 122 ms.
- `.\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryQueryIndexSpillTest.EscapeOnlyPageBackingIsReportedAsBoundedFactPages` - first run failed 1/2 because captured span keys exceeded the 128-attribute capture budget. This exposed the telemetry issue fixed above.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryQueryIndexSpillTest.EscapeOnlyPageBackingIsReportedAsBoundedFactPages` - first retry failed to compile after the test referenced a fixture-local variable outside its scope (about 78 seconds); after the scope fix, another run compiled but failed two telemetry expectations for relation support-bundle counters (about 3 minutes 16 seconds). After early reservation of all affected keys, the same focused wrapper passed both registered CTest executables (2/2; about 4 minutes 45 seconds).
- Direct combined filter `ClassRecoverySnapshotCodec.CompactBinaryTableDirectoryRoundTripsAndRejectsCorruption:ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryQueryIndexSpillTest.EscapeOnlyPageBackingIsReportedAsBoundedFactPages` - passed 3/3 GoogleTests in 181 ms.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoverySnapshotCodec.RejectsDuplicatePropertiesWrongTypesAndTruncatedDocuments` - passed both registered CTest executables (2/2; 20.5 seconds), preserving the malformed-input regression.
- `git diff --check` - passed; Git emitted only its normal LF-to-CRLF working-tree notices.

Earlier failed validation, retained for completeness:

- Four optimized focused builds failed with C1001: 112.9 s, 108.9 s, 7.1 s incremental retry, and 154.6 s after the view implementation was moved out of the exported class.
- A full Release build failed again with C1001 in the snapshot codec module (about 2.5–3 minutes).
- The test-local `#pragma optimize("", off)` retry still failed with C1001 at a shifted line; the per-source `/Od` retry also failed at the original line. Their exact elapsed times were not retained.
- `.\build.bat class_recovery --config=Debug --test --gtest_filter=...` compiled all 528 build steps. The loader test was recorded failed after 366.16 seconds behind the protobuf assertion; the main test process was manually stopped after reproducing the same assertion with `--gtest_list_tests`. Neither test reached GoogleTest bodies.

Only focused Class Recovery builds and tests were run. The complete Class Recovery suite and whole-project build were not run because this continuation addressed one storage family and prior Debug execution could not start test bodies. The page-backing regression and compact/snapshot validation regressions were executed directly and through the supported wrapper.

## Performance and Process Reflection

- Total task wall time at final report update: about 63 minutes 41 seconds.
- Investigation and editing: approximately 27 minutes, including storage-path audit, test/telemetry diagnosis, test-module isolation, and documentation/report updates.
- Build/test waiting: approximately 36 minutes across repeated focused builds, including the initial full dependency rebuild, three post-fix retries caused by the module interface dependency graph, earlier C1001 attempts, and the Debug runtime-assertion investigation. Individual measured waits are listed above; timings marked approximate are estimates from tool elapsed times.
- Focused regression execution: under one second for the final direct three-case filter; the malformed-input focused wrapper took 20.5 seconds including configuration/build overhead. CTest ran two registered executables per wrapper invocation, including the separate loader-identity test.
- The full first build after changing the module source list was expensive (about 6 minutes and 530 build steps) because CMake regenerated the module graph and rebuilt dependencies. Subsequent module-interface edits still invalidated many test modules, taking about 3 minutes each; a better next iteration would separate storage telemetry changes from broadly imported module interfaces and avoid another target-graph edit until several test files are ready.
- Two failed focused retries were useful: one caught a test-local scope error at compile time; another revealed that span attributes were silently outside the bounded test-capture budget. I did not suppress either failure.
- No agent or worktree conflicts, rebases, or duplicated work occurred. The initial ineffective pragma and `/Od` attempts added compiler retries without value; isolating the test module resolved the compiler issue directly.

## Final Outcome

The machine-read address-space/digest text now uses bounded page storage, preserves selected-string view lifetime through eviction, exposes page-backed telemetry, keeps the opt-out and snapshot representation intact, and passes its focused regression. Compact snapshot tests compile without the previous C1001, and malformed-input rejection coverage is present and passes. The design-plan history and test documentation are updated.

This completes only the selected P10 subtask. Whole-model build and solver residency, remaining authoritative manifests and proof payloads, source-body eviction equivalence, the complete snapshot/failure matrix, and representative 200,000-function RAM/disk/throughput gates remain open. The full Program Semantic Model objective is not complete.