# Struct-Field Read Currentness

## Task Statement

The user asked to continue the full hypothesis-system integration, using the integration plan, progress report, required test plan, and original intent as the source of truth. The overall objective is to finish the planned system and its regression coverage, not merely to close an isolated checkpoint.

This checkpoint implements provider-backed currentness for analyzer reads of `struct_fields`. It must preserve the exact target, scope, condition context, composition mode, and traversal limits; distinguish membership-only reads from reads that depend on active proof evidence; reject incomplete or over-budget queries; validate through the same pinned hypothesis view used immediately before publication; retain the project mutation lock while other providers lack snapshot/currentness contracts; add regression tests; and update the integration plan, progress report, test plan, test ledger, module documentation, and this report. No new screenshot was attached for this checkpoint.

## Execution Timeline

- **2026-10-07 13:30:06 UTC** - Began after checkpoint 51. Reviewed `StructFieldQueryPage` fingerprints, query options, provider API, and existing analyzer partition handling.
- **13:32-13:34 UTC (estimated)** - Chose two dependency contracts: membership-only enumeration and proof-sensitive full query. Added a canonical target/options key, a new partition kind for the evidence-sensitive mode, and a bounded currentness resolver.
- **13:34 UTC** - A path lookup for `runtime/build.bat` failed because this repository uses the root `build.bat`; located the correct root wrapper and proceeded.
- **13:34-13:36 UTC (estimated)** - Added target-key, token-sensitivity, membership-change, SameType-route support-change, and incomplete-traversal tests. The first focused build and direct test run passed.
- **13:36-13:40 UTC (estimated)** - Updated the plans, progress report, ledger, and READMEs. Tightened the route-support fixture and reviewed canonical parsing and page-shape validation.
- **13:40-13:45 UTC (estimated)** - Formatted core/runtime, reran the focused build and tests, ran read-only tidy checks, checked the diff, and finalized this report.

## Implementation Details

- Added `StructFieldQueryPartition` and canonical versioned encode/decode helpers in [`project_query.cppm`](../core/contracts/project_query.cppm). The key distinguishes type occurrences, ABI endpoints, and exact DFG nodes; preserves scope, context, context composition, and traversal budgets; validates canonical numeric fields; and omits pagination because provider tokens describe the complete logical query.
- Added `AnalyzerPartitionKind::struct_field_query` beside `struct_field_enumeration` in [`analyzer.cppm`](../core/contracts/analyzer.cppm). The former uses the complete proof/support read-set token; the latter uses the membership-only enumeration token.
- Implemented both currentness paths in [`read_set_currentness.cppm`](../runtime/analysis/read_set_currentness.cppm). The resolver decodes the key, reruns a normalized first-page query on the pinned `IHypothesisQuery`, verifies target and page shape, checks the appropriate completeness contract, and fails closed when a token is missing.
- Added three focused regressions in [`runtime_tests.cppm`](../runtime/tests/runtime_tests.cppm): all target variants round-trip with pagination-independent keys; an alternate SameType proof route changes only evidence-sensitive currentness, while a new supported field changes membership; and a SameType traversal stopped by a low state budget cannot claim currentness.
- Updated [`HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md), [`HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md), [`HYPOTHESIS_SYSTEM_TEST_PLAN.md`](../todo/hyp-system/HYPOTHESIS_SYSTEM_TEST_PLAN.md), [`HYPOTHESIS_TEST_LEDGER.md`](../runtime/tests/HYPOTHESIS_TEST_LEDGER.md), and the core-contract/runtime-analysis READMEs.

## Problems and Resolutions

- **Build-wrapper path lookup:** The attempted `Get-Content runtime/build.bat` path did not exist. The repository provides `build.bat` at its root; subsequent build commands used that wrapper. This was a navigation error, not a build failure.
- **Tidy cannot analyze two existing core translation units:** `tidy.bat core --check` fails because clang-tidy cannot find the MSVC modules `recode.core.struct_field` and `recode.core.type_aggregate` from `struct_field_validation.cpp` and `type_aggregate_validation.cpp`. The changed module interface itself is skipped by the wrapper because clang-tidy cannot consume MSVC `.ifc` files. This is a tooling limitation; the MSVC build compiles the changed module successfully.
- **Tidy cannot analyze two runtime fixture translation units:** `tidy.bat runtime --check` fails because the generated `debugger_attach_debuggee.cpp.obj.modmap` and `runtime_patch_debuggee.cpp.obj.modmap` files are absent. The changed runtime module consumer is skipped for the same MSVC IFC limitation. This is a tooling/build-metadata issue, not a reported source diagnostic.
- **Patch context mismatches:** Two documentation patch attempts did not match existing text/hunk formatting. They made no changes; smaller targeted patches applied the intended updates.

## Validation

- `.\build.bat runtime --test --gtest_filter=RuntimeInfrastructureTest.StructFieldPartitionKeysRoundTripTargetsAndIgnorePagination:RuntimeInfrastructureTest.StructFieldPartitionCurrentnessTracksMembershipAndProofChanges:RuntimeInfrastructureTest.StructFieldPartitionCurrentnessRejectsIncompleteTraversal` - run **3 times**, each passed. Durations were **29.52 s**, **29.72 s**, and about **30.0 s** plus the final completion handoff. The last invocation compiled the final formatted sources and passed the runtime CTest entry.
- `.\build\runtime\tests\recode_runtime_tests.exe --gtest_filter=RuntimeInfrastructureTest.StructFieldPartitionKeysRoundTripTargetsAndIgnorePagination:RuntimeInfrastructureTest.StructFieldPartitionCurrentnessTracksMembershipAndProofChanges:RuntimeInfrastructureTest.StructFieldPartitionCurrentnessRejectsIncompleteTraversal` - run **3 times**, each confirmed **3/3 GoogleTests passed**; process durations were **0.074 s**, **0.098 s**, and **0.088 s**.
- `.\format.bat core` - run **2 times**, passed (about **7.59 s** and **7.95 s**).
- `.\format.bat runtime` - run **3 times**, passed (about **11.57 s**, **11.22 s**, and **12.15 s**).
- `.\tidy.bat core --check` - run **3 times**, failed on the two module-visibility diagnostics described above; no fix mode was run.
- `.\tidy.bat runtime --check` - run **2 times**, failed on the two missing `.obj.modmap` files described above; no fix mode was run.
- `git diff --check` - passed with only the repository's existing LF-to-CRLF notices.
- `Get-Content runtime/build.bat | Select-Object -First 160` - failed in about **0.3 s** because the wrapper is at the repository root; this was path discovery only.
- Full project/all-mode tests were not run: this checkpoint changed core contracts and runtime currentness, so the focused runtime target was the narrow relevant validation. The broader final integration pass remains due after the remaining plan items are implemented.

## Performance and Process Reflection

- **Wall-clock duration:** Approximately **15 minutes 17 seconds** from 13:30:06 UTC to the 13:45:23 UTC final report update, measured from UTC clock readings.
- **Time allocation (estimated):** Investigation **2.5 min**; implementation and test editing **5.5 min**; documentation and review **3.0 min**; build/test execution **about 1.5 min**; formatting and tidy execution **about 1.5 min**; command/report overhead **about 1.3 min**. No meaningful waiting time beyond the synchronous build handoff.
- **Repeated checks:** The focused build was run three times because the test fixture and then the final key validation changed between runs. Direct GoogleTest was run after each meaningful revision. Runtime formatting was run three times after fixture edits; core formatting was run twice after the codec validation refinement. Core tidy was run three times: once for the initial check, once to capture concise diagnostics after output truncation, and once after the final source update. Runtime tidy was run twice, including the final source state. `git diff --check` was run twice, both times passing.
- **Process friction:** The missing subdirectory build-wrapper lookup cost under one second. Two patch-context mismatches required targeted retries. The final build exceeded the command runner's 30-second foreground window by a fraction and completed through one required session handoff; there was no recurring polling.
- **Parallel work:** No agents, worktrees, file conflicts, rebases, or duplicated implementation work were used.
- **Next-time improvement:** Inspect the repository-root wrapper paths before the first build command, and capture tidy diagnostics to a temporary log on the first run to avoid repeating the same check only to recover output hidden by truncation.

## Final Outcome

Checkpoint 52 is complete: StructField analyzer dependencies now have canonical provider-backed currentness with distinct membership and evidence modes, focused regressions, updated plans, and documentation. The focused runtime build/tests and formatting passed. Tidy remains blocked by the described MSVC module and missing-modmap limitations.

The full user-requested integration goal remains active. SameType component, call-target, broad project-model, artifact-memory, and decoder currentness; stale-read retry; per-analyzer input materialization; WorkKey scheduling; numeric budget reporting; and safe lock release remain open, as do other requirements listed in the integration and test plans.
