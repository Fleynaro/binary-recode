# Program Semantic Model Continuation

## Task Statement

Continue implementing the complete Program Semantic Model / class-recovery service described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, including the required Global DFG extensions, core contracts, standalone service, telemetry, automatic whole-program analysis, durable compact indexing, and all planned unit, integration, and stress tests from `todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`. Preserve the full requested scope, inspect the current worktree and plan, make concrete progress on an outstanding requirement, and validate the affected behavior. Keep the overall goal active until a requirement-by-requirement completion audit proves every planned deliverable and focused validation is complete.

## Execution Timeline

- 2026-10-25 03:02:11 UTC: Started this continuation and created the task report before inspecting repository state.
- 2026-10-25 03:02–03:06 UTC: Confirmed the active worktree is `re/global-isolated-dfg` at `81091e51`; retained the existing dirty tree without cleanup or staging. Reviewed the P10 storage implementation and the plan's latest whole-gate audit.
- 2026-10-25 03:06 UTC: Clarified the design meaning of “authoritative compact facts”: normalized semantic claims and proof/provenance references persisted in PSM, while Global DFG remains authoritative for machine operations and exact bit transformations.
- 2026-10-25 approximately 03:06–03:29 UTC: Continued P10 by adding a spill family for points-to support handles, exact-value groups, and semantic domains, plus range accessors, service usage, telemetry, and focused assertions. The inherited focused run compiled successfully but passed only 5/7 selected spill tests; virtual-table telemetry was missing from bounded capture and snapshot encoding failed on a page-backed header table.
- 2026-10-25 03:29:13–03:37:53 UTC: Rebuilt and reran the spill suite after correcting page-backed header access and reserving virtual-table telemetry. Six of seven tests passed; the added early attributes displaced the existing `spilled` marker from the capture buffer.
- 2026-10-25 03:38:09–03:44:14 UTC: Reserved `spilled` early and reran `ClassRecoveryQueryIndexSpillTest.*`; all seven GoogleTests passed.
- 2026-10-25 03:44:24–03:47:54 UTC: Ran the new Core range-view regression against the first implementation. It passed, but a subsequent scalability review found that copying the entire requested range could exceed the page-cache budget even though page frames were released.
- 2026-10-25 03:49:58–03:50:06 UTC: The first lazy-view Core rebuild failed with MSVC C7568/C2955 because `SemanticPagedRowView` was not fully namespace-qualified.
- 2026-10-25 03:50:20–03:53:20 UTC: Qualified the imported type and reran the Core range-view test successfully.
- 2026-10-25 03:53:23–04:05:46 UTC: Rebuilt the Class Recovery consumers and reran all seven spill tests against the final lazy range view; CTest passed 1/1 target.
- 2026-10-25 04:07:52–04:08:04 UTC: Strengthened the Core test to traverse the range through `begin()/end()` both before and after source-page eviction; the focused Core test passed again.
- 2026-10-25 04:08 UTC: Ran `git diff --check` over the changed contracts, service, tests, and docs; no whitespace errors were reported. Updated module documentation, the P10 design log, and this execution report. The overall goal remains active and P10 remains open.

## Implementation Details

The new `page_back_value_relation_indexes` spill policy groups six compact numeric segments: points-to support occurrences, exact-value group headers and memberships, and semantic-domain headers, memberships, and rule codes. The spill path places these segments in the existing shared fact-page file/cache, reports the family state and bytes, and retains the opt-out behavior that keeps the complete family in the primary mapping. See [the spill implementation](../services/class-recovery/src/semantic_query_index_spill.cppm).

`SemanticRowRangeView<Row>` now preserves zero-copy spans for resident/contiguous rows. For page-backed ranges it retains the shared page-source descriptor and copies a row into the active iterator only when dereferenced; it does not allocate `row_count * sizeof(Row)` or pin cache frames across caller work. Snapshot validation uses checked `read()` results for paged exact-group/domain headers, and semantic-tag overlay construction follows the same access rule. The bounded span capture reserves the late virtual-table summary and `spilled` keys before broad attributes can consume its fixed 128-key budget.

Tests now cover page-backed exact/domain/support data, exact row access, lazy range lifetime across eviction, one-page cache behavior, telemetry, and resident-versus-paged snapshot parity. Core and service documentation describe the new storage behavior. The [Core contract](../core/contracts/semantic_table.cppm), [range-view regression](../core/tests/semantic_page_access_tests.cppm), [service regression](../services/class-recovery/tests/class_recovery_tests.cppm), [Core documentation](../core/contracts/README.md), and [Class Recovery documentation](../services/class-recovery/README.md) were updated.

The P10 gap remains broader than a single fact family. Thirteen selected row/payload families now use the shared bounded page cache, while other authoritative/context/proof segments remain in the primary OS-managed mapping. Spill still happens after semantic facts, identity, and postings have been materialized, so it does not bound whole-build peak memory. The next P10 gate remains a whole-store design/measurement: stage/table density, complete nested-segment coverage, build/solver/page-cache/disk budgets, and equivalence checks across eviction and reload. See [the P10 milestone](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md#p10--compact-persistence-and-graph-eviction).

## Problems and Resolutions

The inherited first spill run exposed two failures. Snapshot validation directly indexed page-backed exact-group and semantic-domain headers; `operator[]` correctly rejected that access, but the broad codec catch surfaced a misleading UTF-8 JSON error. Replaced those accesses with checked row reads and propagated storage diagnostics. Late virtual-table telemetry was absent from the fixed capture because the span had already filled its 128-attribute test buffer; reserved those four summary keys before bulk telemetry.

The next rerun exposed a capture-cap side effect: reserving four keys displaced the existing `spilled` marker. Reserving that marker at span start restored both the old and new telemetry assertions.

Reviewing the new range helper found a separate large-input risk: its first paged implementation copied the complete selected range into an owning vector. Replaced that with a lazy page-backed range retaining the shared source descriptor and copying only the row held by an iterator. The first build then found an unqualified imported type; fully qualifying `recode::core::contracts::SemanticPagedRowView` fixed the C++ module compile.

The active worktree contains extensive pre-existing changes. It was preserved; no reset, cleanup, staging, or commit was performed. A separate initial Core build passed for the earlier range-copy design but was superseded by the final lazy-view Core and Class Recovery runs.

## Validation

- Inherited baseline: `CMAKE_BUILD_PARALLEL_LEVEL=1; .\services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.*` completed in an estimated 10–12 minutes; 5/7 GoogleTests passed. The two failures were the virtual-table telemetry capture and page-backed snapshot validation described above. The exact prior-run log was not present in the task directory.
- `services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.*` (03:29:13–03:37:53 UTC, 8m40s): build succeeded; CTest 1/1 target ran, with 6/7 filtered GoogleTests passing and one missing `spilled` capture attribute.
- Same Class Recovery command (03:38:09–03:44:14 UTC, 6m05s): build succeeded; CTest 1/1 target passed, all seven filtered GoogleTests passed (test execution 7.80s). See [build log](2026-10-25_03-02-11_psm_next_milestone.build2.stdout.log).
- `build.bat core --test --gtest_filter=CoreSemanticPageAccessTest.SemanticRowRangeViewKeepsPageCopiesAliveWithoutPinningFrames` (03:44:24–03:47:54 UTC, 3m30s): passed 1/1 CTest target for the initial range-copy design; superseded after the range-sized-allocation review.
- Same Core command (03:49:58–03:50:06 UTC, 8s): failed compilation with MSVC C7568/C2955 for an unqualified `SemanticPagedRowView`; no tests ran. See [failed build log](2026-10-25_03-02-11_psm_next_milestone.core2.stdout.log).
- Same Core command (03:50:20–03:53:20 UTC, 3m00s): passed 1/1 CTest target and the selected range-view GoogleTest. See [Core build log](2026-10-25_03-02-11_psm_next_milestone.core3.stdout.log).
- Final Class Recovery command (03:53:23–04:05:46 UTC, 12m23s): rebuilt all invalidated modules and passed CTest 1/1 target for `ClassRecoveryQueryIndexSpillTest.*`; CTest duration was 3.72s. See [final service build log](2026-10-25_03-02-11_psm_next_milestone.final.stdout.log).
- Final Core command (04:07:52–04:08:04 UTC, 12s): rebuilt only the changed range test module and passed CTest 1/1 target, with explicit iterator traversal before/after eviction. See [final Core iterator log](2026-10-25_03-02-11_psm_next_milestone.core4.stdout.log).
- `git diff --check -- <changed contracts, source, tests, docs, and report>`: passed with no whitespace-error output. Git printed only its normal LF-to-CRLF working-copy warnings for tracked text files.

## Performance and Process Reflection

Elapsed wall-clock time was approximately 65 minutes 56 seconds (03:02:11–04:08:07 UTC). Editing and source review took an estimated 18–20 minutes; about 44–46 minutes were spent waiting on builds/tests, including an inherited 10–12 minute run. Current measured build/wait durations were 8m40s, 6m05s, 3m30s, 8s (failed compile), 3m00s, 12m23s, and 12s; selected CTest execution times were 7.80s or less. The first two Class Recovery wrapper invocations used Ninja's default parallelism; the later Core and final Class Recovery runs set `CMAKE_BUILD_PARALLEL_LEVEL=1` and `CTEST_PARALLEL_LEVEL=1` to avoid the known MSVC module-memory pressure. The first error-driven test rerun was useful but added another six-minute build; reserving all known telemetry keys together before retrying would have avoided the `spilled` regression and one extra pass. The lazy range redesign avoids turning page-cache savings into an unbounded per-group copy, though row-pin throughput remains unmeasured. No agents or worktree conflicts were used. The Core compile error and failed capture assertion were code/workflow failures, not environment failures. Full Class Recovery and full-project suites were intentionally not run; focused tests cover the modified contracts, and P10 still requires separate whole-store scale/resource validation.

## Final Outcome

This increment adds page-backed storage for value-relation indexes, fixes snapshot access and telemetry capture regressions, and replaces range-sized paged copies with lazy row-by-row iteration. Final focused Core and Class Recovery tests pass. P10 and the complete Program Semantic Model objective are not complete: whole-build peak memory, remaining nested fact/context/proof payloads, source-graph eviction/reload equivalence, disk/cache budgeting, baseline-scale RAM/throughput measurements, remaining plan fixtures, and the final requirement audit are still outstanding. No commit was made.
