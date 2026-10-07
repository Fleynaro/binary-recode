# Call-Target Read Currentness

## Task Statement

Continue the user's long-running objective to complete all core work in `todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md`, use `HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md` to identify remaining work, satisfy `HYPOTHESIS_SYSTEM_TEST_PLAN.md`, and realize the intent in `IDEA.md`. This checkpoint covers the next unimplemented analyzer-currentness contract: exact CallTarget candidate-set reads. The resolver must preserve the canonical callsite subject and exact non-empty scope across every bounded page, fingerprint the complete candidate identities and eligibility from the same pinned hypothesis query, keep redundant support from staling a still-eligible set, and fail closed on malformed, incomplete, or over-budget results. Add strong regression coverage, maintain OTel at meaningful operation boundaries, and update the implementation/test plans, progress report, test ledger, module documentation, and this report. Keep the larger integration goal open while planned work remains.

## Execution Timeline

- **2026-10-07 14:05:17 UTC** - Started after completing checkpoint 53; inspect CallTarget query contracts and identify the exact unresolved INC from the integration plan.
- Confirmed that `call_target_set` already exists as a partition kind but has no resolver. The durable CallTarget subject is callsite-specific and independent of the selected callee candidate; the pinned candidate query can filter that subject by exact `CallTargetHypothesis.v1` kind and scope while returning deterministic IDs and grounded eligibility.
- Selected a canonical partition key over that exact subject and non-empty scope, with a bounded candidate-page fingerprint that detects newly discovered targets and support changes while ignoring extra recipes for a proposition that remains eligible.
- Found the root defect: the first candidate page was queried with exact scope, but subsequent pages dropped the scope filter. Fixed the later-page query to reuse both kind and scope filters.
- Added `CallTargetQueryPartition` canonical key encode/decode and a scoped `call_target_set` resolver using stable bounded pages, exact record consistency checks, identity bytes, eligibility, and fail-closed count/byte bounds.
- Expanded the project regression to 65 same-entry target alternatives, so it reads beyond the 64-row page boundary. It checks alternate recipe stability, exact-scope token separation, durable replay, last-support withdrawal, and new candidate growth.
- Added a separate adversarial runtime test query containing 65 rows in the requested scope and one same-subject distractor in another scope. It verifies the continuation page receives and retains the exact requested scope.
- The first enlarged project test compile hit MSVC C1128. Added target-local `/bigobj` to the integration test executable. Two later test runs caught invalid test-helper requests over the public 64-row page limit; changed the test to collect all pages at that limit.
- The runtime test target graph changed to include the new module, so ran the required clean runtime build. Its first compile exposed two test-proxy return types named in the wrong namespace; corrected them and the incremental focused runtime build passed.
- Updated the integration plan, test plan (INC-21), progress checkpoint 54, ledger, core/runtime analysis docs, project test docs, and this report. The overall goal remains open.

## Implementation Details

- [`../core/contracts/project_query.cppm`](../core/contracts/project_query.cppm): added length-framed, canonical `CallTargetQueryPartition` key codec over exact subject and non-empty scope with a 4096-byte bound.
- [`../runtime/analysis/read_set_currentness.cppm`](../runtime/analysis/read_set_currentness.cppm): extended subject candidate-set fingerprinting for exact `CallTargetHypothesis.v1` and scope filters. The same filters now apply to every page; candidate identity, canonical key, required references, eligibility, page order/total, and overall candidate/byte budgets are checked. Existing read-set currentness spans remain the aggregate OTel boundary; no per-row telemetry was added.
- [`../runtime/tests/runtime_tests.cppm`](../runtime/tests/runtime_tests.cppm): added the canonical CallTarget partition key round-trip and malformed-key test.
- [`../runtime/tests/call_target_currentness_tests.cppm`](../runtime/tests/call_target_currentness_tests.cppm): added an adversarial pinned `IHypothesisQuery` with 65 requested-scope records and one same-subject row in another scope; the test requires the resolver to retain scope on page two.
- [`../runtime/tests/CMakeLists.txt`](../runtime/tests/CMakeLists.txt): registered the focused scope-continuation module in the runtime test target.
- [`../runtime/project/tests/project_tests.cppm`](../runtime/project/tests/project_tests.cppm): expanded the durable direct-call test with 65 alternatives and currentness transitions. Added a documented helper that pages candidate rows using the provider's maximum of 64.
- [`../runtime/project/tests/CMakeLists.txt`](../runtime/project/tests/CMakeLists.txt): enabled MSVC `/bigobj` only for `recode_project_tests` after the new integration scenario crossed the default object section limit.
- Updated [`../runtime/analysis/README.md`](../runtime/analysis/README.md), [`../core/contracts/README.md`](../core/contracts/README.md), [`../runtime/project/tests/README.md`](../runtime/project/tests/README.md), [`../runtime/tests/HYPOTHESIS_TEST_LEDGER.md`](../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and both hypothesis-system plans/reports.

## Problems and Resolutions

- **CallTarget scope was lost after the first page.** The first resolver query used the canonical scope, but the continuation query passed `std::nullopt`; this made a multi-page read query a different candidate universe. Reused the exact scope on continuation pages and added a 65-candidate integration case that traverses a second page.
- **MSVC object section limit.** The first project build failed with C1128 while compiling the enlarged existing project integration module. Added target-local `/bigobj`, matching the compiler's requested remedy; the project test then compiled and linked.
- **Test helper exceeded the provider's page limit.** First attempt requested 128 dependencies, then a follow-up requested 128 candidates; the APIs cap both at 64. Updated dependency/candidate collection to read bounded pages and assert stable complete totals. Final project test passes.
- **The adversarial query test initially failed to compile.** Two methods returned `FunctionBodyCandidateListing` and `FunctionBodySelection` from `core`, but the contracts declare them under `core::contracts`. Corrected the return types; the clean build's subsequent incremental run compiled and passed.
- **Static analysis cannot consume current module build artifacts.** `clang-tidy` fails on two pre-existing core translation units whose imported module IFCs are missing, and two runtime debuggee helpers with missing MSVC `.obj.modmap` files. The changed module units themselves are skipped by the repository wrapper because clang-tidy cannot parse MSVC IFC module consumers.
- **Goal tracker rejected a duplicate objective.** `get_goal` showed the same full-plan objective already exists in paused state; `create_goal` rejected a second unfinished goal. Work in this turn continued on the same stated objective, but the goal tracker exposes no active/resume status through the available tool API.

## Validation

- Passed once (28.15 s): `.\build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.CallTargetPartitionKeysRoundTripExactSubjectAndScope` (1/1 selected CTest entry).
- The CMake target-graph refresh used `.\build.bat runtime --clean --test --gtest_filter=RuntimeInfrastructureTest.CallTargetPartitionCurrentnessRetainsScopeAcrossPages:RuntimeInfrastructureTest.CallTargetPartitionKeysRoundTripExactSubjectAndScope`. Its first clean run failed after 57.26 s on the two incorrect test-proxy namespaces; after correction, `.\build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.CallTargetPartitionCurrentnessRetainsScopeAcrossPages:RuntimeInfrastructureTest.CallTargetPartitionKeysRoundTripExactSubjectAndScope` passed in 22.10 s (2 selected GoogleTests in 1 CTest entry).
- Project command ran six times (durations measured by the command runner):
  - First run: `.\build.bat project --test --gtest_filter=ProjectRuntimeTest.DirectCallTargetsPreserveBodyAmbiguityAndRejectForgedGraphBindings` failed in 36.67 s with MSVC C1128 before test execution.
  - Second run after `/bigobj`: failed in 22.47 s because the fixture requested 128 dependency rows, above the API's 64-row limit.
  - Third run after fixing dependency paging: failed in 21.72 s because one candidate-page assertion requested 128 rows.
  - Fourth run after adding exact bounded candidate pagination: passed in 22.83 s (1/1 selected CTest entry).
  - Fifth run after adding distinct-scope token coverage: passed in 22.83 s (1/1 selected CTest entry).
  - Sixth run after adding fresh-activation recovery coverage: passed in 21.60 s (1/1 selected CTest entry).
- Formatting: `.\format.bat core` passed once in 10.6 s; `.\format.bat runtime` passed seven times in about 9.9 to 10.6 s each as test edits stabilized.
- Static analysis: `.\tidy.bat core --check` failed twice (6.73 s and 6.90 s) on missing `recode.core.struct_field` and `recode.core.type_aggregate` modules in `core/domain/struct_field_validation.cpp` and `core/domain/type_aggregate_validation.cpp`. `.\tidy.bat runtime --check` failed twice (7.48 s and 7.22 s) on absent `debugger_attach_debuggee.cpp.obj.modmap` and `runtime_patch_debuggee.cpp.obj.modmap` artifacts. No fixes were applied.
- `git diff --check` passed four times (initial check about 0.4 s, second 0.12 s, third 0.11 s, final 0.12 s). Git emitted only its existing LF-to-CRLF conversion notices.
- The full project suite and whole-repository build were intentionally not run at this incremental checkpoint. The integration plan remains active; broad validation belongs at the final plan-completion milestone.

## Performance and Process Reflection

At the final measured update (2026-10-07 14:42:15 UTC), elapsed wall-clock time was 36 minutes 58 seconds from the report start. Build/test commands accounted for about 4 minutes 16 seconds (three runtime build attempts and six project attempts); formatting accounted for about 1 minute 21 seconds; clang-tidy accounted for about 28 seconds; inspections/diff checks accounted for about 1 minute. The remaining roughly 30 minutes were spent investigating the contract and failure, implementing the resolver and regressions, documenting the checkpoint, and reviewing the patch. These task-phase splits are estimates from the timeline after subtracting measured command durations: about 6 minutes investigation, 18 minutes coding/test design, and 6 minutes documentation/review. Two build handoffs consumed 34 seconds total; no repeated log polling was used. There were no parallel agents, worktree conflicts, rebases, or duplicated delegated changes. The three test-helper/compile failures were resolved before the final focused project and runtime passes. The full suite was deferred because this is one incremental checkpoint in a larger active plan. For future resolver work, inspect provider page caps before writing integration helpers and keep growing project integration coverage split or compiled with `/bigobj`.

## Final Outcome

CallTarget set currentness is implemented and focused runtime/project regressions pass. The original scope-filter continuation bug is fixed, the candidate page boundary and support/membership transitions, including withdrawal and fresh-activation recovery, are covered, and implementation/test plans are synchronized. The only validation failures are the documented clang-tidy module-artifact issues. Broad model enumeration, artifact memory, decoder configuration, stale retries, per-analyzer input materialization, WorkKey scheduling, safe lock release, and the remaining hypothesis-system plan/tests are not complete; continue with the next pending integration item. The larger goal remains open.
