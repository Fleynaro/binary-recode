# P10 Remaining Authoritative Fact Pages

## Task Statement

Continue implementing the complete Program Semantic Model and class-recovery service specified by `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, including the required Global DFG extensions, Core contracts, service behavior, observability, automatic whole-program analysis, durable compact indexing, and the unit, integration, and stress tests from `todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`. Preserve the full objective and keep it active until the requirements and validation gates are audited as complete. This continuation inspects the current P10 spill implementation, selects a remaining high-volume authoritative fact family that still lacks bounded application-controlled page residency, implements the next migration step with safe access semantics and telemetry, and runs focused validation.

During the continuation, the user asked what “authoritative compact fact storage” means. The explanation distinguishes machine-grounded observations and relations retained as evidence from conclusions inferred from those facts and from rebuildable lookup accelerators.

## Execution Timeline

- 2026-10-25 04:46:12 UTC: Began this continuation and created the execution report before inspecting the current worktree.
- 2026-10-25 04:46–04:55 UTC (approx.): Audited the remaining spill family candidates and selected `SemanticSourceBodyRangeTable`: its per-function memberships and range rows are high-volume fixed data, while its text arena must remain stable for the existing non-owning source-range view.
- 2026-10-25 04:55–05:03 UTC (approx.): Added bounded page backing for fixed source-body rows, spill-option/telemetry wiring, safe row-copy reads in Core, regression coverage, and module documentation. The focused build and one test passed.
- 2026-10-25 05:03–05:05 UTC: Ran the existing spill test group and directly confirmed 9 GoogleTests, all passing.
- 2026-10-25 05:05–05:11 UTC (approx.): Added explicit opt-out coverage and reran the focused build; then reran all 9 spill tests successfully.
- 2026-10-25 05:11 UTC: Recorded the still-open P10 gates in the design plan and finalized this report.

## Implementation Details

`SemanticSourceBodyRangeTable` now stores its fixed function-membership rows and fixed exact-range rows in the shared bounded page-cache file by default, using `SemanticQueryIndexSpillOptions::page_back_source_body_ranges`. The shared address-space/module/digest text arena remains in the ordinary mapping, so `SemanticSourceBodyRangeView` keeps its established stable `string_view` contract. `SemanticSourceBodyRangeTable::range_count()` and `view()` now read fixed rows by value and translate page-source failures to `std::runtime_error` while retaining out-of-range behavior.

The spill transaction now accounts, copies, creates typed page views for, attaches, and reports the two row families independently. It still binds the text segment in the primary mapping. The new `ClassRecoveryQueryIndexSpillTest.SourceBodyRangeRowsUseBoundedPageCache` verifies multiple exact ranges, an explicit empty-function membership, fixed-row eviction and reload, source text view stability, owning-value parity, telemetry, opt-out to the primary mapping, and temporary-file cleanup.

Documentation was updated in [Core contracts](../core/contracts/README.md), [Class Recovery service](../services/class-recovery/README.md), [service sources](../services/class-recovery/src/README.md), and the [Program Semantic Model plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

The inspection command `rg -n "frontier_backed_bytes|object_group_backed_bytes|source_body" services/class-recovery/src/semantic_query_index_spill.cppm | tail -35` ran for about 4.5s and failed because PowerShell has no `tail` executable; it was rerun with `Select-Object -Last 35`. Two `apply_patch` attempts did not match long README contexts and made no changes (under 1s each); the target text was re-read and the edits were applied as smaller patches. Neither issue affected the implementation or validation. Builds emitted no compiler errors.

## Validation

`git diff --check --` over the seven touched source, test, documentation, and plan files passed. Git printed only its normal LF-to-CRLF working-copy notices.

Validation commands and results:

- `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.SourceBodyRangeRowsUseBoundedPageCache` — first run rebuilt Core, Class Recovery, and dependent tests and passed the selected CTest target; elapsed about 7m38s, CTest 0.88s. After adding the opt-out assertion, it rebuilt affected test modules and passed again; elapsed about 5m43s, CTest 0.70s.
- `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.*` — passed 1/1 CTest targets in 0.48s (4.7s total command wall time). This run preceded the opt-out addition.
- `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.SourceBodyRangeRowsUseBoundedPageCache` — confirmed exactly 1 GoogleTest ran and passed in 14ms.
- `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.*` — confirmed all 9 spill GoogleTests ran and passed, first in 385ms and, after the opt-out change, in 369ms.

The full Class Recovery suite, full repository suite, large stress fixtures, and representative 200,000-function memory/throughput checks were not run. They are outside this focused storage increment and remain required before P10 can close.

## Performance and Process Reflection

Elapsed wall time was approximately 25m30s from the report timestamp to final validation. Investigation and editing took about 12m05s, primarily tracing the spill transaction's row sizing, copy, attach, and string-view lifetime rules. Builds consumed about 13m21s total: approximately 7m38s for the first focused rebuild and 5m43s after adding opt-out coverage. The GoogleTest bodies took under 0.4s each suite run; wrapper overhead was under 5s for the no-rebuild spill-group run. `git diff --check` took about 2.5s. The two module-level rebuilds were expensive because Core contracts and the monolithic test executable invalidate broad C++ module dependencies; they were run only after a coherent implementation/test milestone, not after each edit. No tests or formatting commands were retried for code failures. The failed PowerShell `tail` inspection and two nonmatching patch contexts cost under a minute combined. No parallel agents, worktree conflicts, or duplicated implementation occurred. A targeted translation unit or split test module for query-index spill cases would reduce repeated C++ module rebuild time in future storage work.

## Final Outcome

This source-body row paging increment and its focused regression are complete. The durable model still has many authoritative and proof payload families outside the bounded cache; whole-build staging is not hard bounded, source-body eviction equivalence across full model publication/reload is not established, and no representative 200,000-function resource/throughput evidence exists. P10 and the complete Program Semantic Model objective therefore remain active and incomplete.
