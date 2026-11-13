# PSM Dynamic Stack Activation Binding and Stable Test Reports

## Task Statement

Continue the Program Semantic Model implementation in the `global-isolated-dfg` worktree while preserving the complete objective in [the PSM design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). Advance the high-priority invocation-qualified stack-memory behavior: follow a caller-owned stack object through nested calls without confusing it with same-offset storage in another activation, and retain uncertainty when an exact dynamic binding cannot be proved. Reuse Global DFG as the machine-graph authority; add focused tests, report artifacts, and observability for changed behavior.

The user then asked to remove the changing `Model identity` from test Markdown reports so report snapshots remain stable. This includes the semantic-model manifest row and the `psm-model-sha256?` session identity rendered in paired raw Global DFG reports. The user attached a screenshot of `PackedSignExtensionProjectsToSourceSignBit.md`: its ?Analysis-owned target view? paragraph embedded `psm-model-sha256-v24-?` between ?immutable view? and ?(epoch 1)?. The stable epoch and Global DFG target revision should remain visible while the unstable identity value is omitted.

The full PSM plan remains active until its contracts, whole-program service behavior, durable compact index, observability, scale gates, and supplied stress-fixture acceptance criteria are completed and validated.

## Execution Timeline

- **2026-11-04 08:57:46 UTC** ? Began this continuation after verifying the recursive root-frame boundary behavior.
- **Before 10:11 UTC** ? Implemented query-local stack activation bindings in the Global DFG contracts and resolver; added two-hop caller-to-callee stack-coordinate translation and a focused integration test. Preserved conservative behavior for recursive histories that cannot be uniquely bound.
- **2026-11-04, approximately 10:15 UTC** ? Inspected report generation and found `Model identity` in the semantic report manifest. Removed that emitted row and removed the exact row from 199 checked-in semantic-model snapshots.
- **2026-11-04, approximately 10:20 UTC** ? The user clarified with a screenshot that the same unstable model hash also appeared in the paired raw Global DFG report. Removed `session_identity` from that report sentence while retaining overlay epoch and target revision, then rewrote 199 raw report snapshots with the stable wording.
- **2026-11-04, approximately 10:23 UTC** ? A direct `cmake --build` attempt failed immediately because the plain PowerShell environment did not expose MSVC's standard-library include path (`cstddef`). Switched to the repository's `build.bat`, which initializes the Visual Studio environment.
- **2026-11-04, approximately 10:25?10:28 UTC** ? The first wrapper build was interrupted by new user input while compiling; no compiler error was reported. Re-ran the focused VERIFY build/test through the wrapper and confirmed the intended GoogleTest case ran and passed.
- **2026-11-04, approximately 10:33 UTC** ? Verified that checked-in service test reports contain neither the `Model identity` label nor `psm-model-sha256` values, and inspected the generated paired reports.
- **2026-11-04, approximately 10:35 UTC** ? Rewrote the pre-existing local `build/test-reports` Markdown outputs too, so stale generated files opened from the build directory no longer show the old parameter.

## Implementation Details

- Added query-local activation-binding records to [the Global DFG contract](../core/contracts/global_dfg.cppm). A location can carry a resolver-owned chain describing exact stack-coordinate translation across call boundaries; public query entry points discard caller-supplied bindings.
- Updated [the Global DFG resolver](../services/global_dfg/src/global_dfg_service.cppm) to translate owner-bound stack coordinates using the callee's stack-pointer adjustment and call-frame return-address adjustment. The binding verifies its originating graph/function/revision and composes through multiple calls. Unprovable recursive history remains partial instead of being promoted to an exact alias.
- Added `ClassRecoveryStackMemoryIntegration.StackActivationBindingComposesAcrossTwoCalls` to [the class-recovery lifetime integration tests](../services/class-recovery/tests/class_recovery_lifetime_integration_tests.cppm). It carries one caller stack object through two callees, resolves the leaf STORE back to the caller-owned range, and checks the expected must-read/effect result and telemetry evidence.
- Added paired reports for the new case: [semantic-model report](../services/class-recovery/tests/reports/semantic_model/StackActivationBindingComposesAcrossTwoCalls.md) and [raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/control_flow/StackActivationBindingComposesAcrossTwoCalls.md).
- Updated [the semantic report writer](../services/class-recovery/tests/class_recovery_tests.cppm) to omit the per-run `Model identity` manifest row. `model_id` remains part of the in-memory model and internal query-overlay identity; only report output was changed.
- Updated [the Global DFG report generator](../services/global_dfg/tests/global_dfg_report_generator.cppm) to say ?immutable analysis-owned view? without rendering `session_identity`. It still reports the overlay epoch and pinned Global DFG target revision.
- Rewrote 199 existing semantic snapshots by deleting exactly one `Model identity` row per file, and 199 paired Global DFG snapshots by replacing the hash-bearing overlay sentence. No diagram content was changed.
- Cleaned the ignored local `build/test-reports` output tree as well: 401 generated Markdown files changed, with 200 stale manifest rows and 201 overlay session-identity phrases removed. These are generated outputs, not source fixtures.
- Updated [Global DFG documentation](../services/global_dfg/README.md), [class-recovery documentation](../services/class-recovery/README.md), [class-recovery test documentation](../services/class-recovery/tests/README.md), and the P4 checklist in the PSM design plan to describe the current exact-binding scope and its recursive-history limit.

## Problems and Resolutions

- **Missing MSVC include environment:** A direct CMake build selected `cl.exe` without Visual Studio's standard library include path and failed with `fatal error C1083: Cannot open include file: 'cstddef'`. This was an environment/setup failure, not a source failure. The repository `build.bat` initialized the Visual Studio environment and built successfully.
- **Interrupted first wrapper build:** The first `build.bat` run had progressed through 531 of 542 Ninja steps before user input interrupted its process handle. It reported no code error. The focused wrapper build resumed incremental compilation and completed.
- **CTest filter scope:** The wrapper registered both the class-recovery suite and loader-identity suite. `LastTest.log` shows the loader-identity executable selected zero tests under the requested filter, while the intended `StackActivationBindingComposesAcrossTwoCalls` case ran once and passed. CTest itself reported 2/2 executable tests successful; only the class-recovery executable ran the requested GoogleTest case.
- **Remaining modeling limit:** A nested exact binding is now composed across direct calls. Recursive stack histories with multiple possible dynamic activations can still be partial; this is intentional until the model can distinguish those activations without inventing alias certainty.

## Validation

- **Passed, focused build and test:**
  `cmd /c build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryStackMemoryIntegration.StackActivationBindingComposesAcrossTwoCalls`
  Result: `class_recovery_tests` and `class_recovery_loader_identity_tests` passed under CTest (2/2); `LastTest.log` confirms the requested GoogleTest case ran once and passed in 38 ms. The full wrapper command took approximately 122 seconds, primarily due to rebuilding dependent C++ module test sources.
- **Failed environment-only build attempt:**
  `cmake --build build --target class_recovery_tests --config Debug --parallel 4`
  Result: failed in 0.23 seconds with missing MSVC `cstddef` include path; rerun through `build.bat` passed.
- **Snapshot mode:** `build/CMakeCache.txt` reports `RECODE_TEST_SNAPSHOT_MODE:STRING=VERIFY`.
- **Generated-report inspection:** The just-generated semantic report contains no `Model identity` row. Its paired raw report says ?immutable analysis-owned view (epoch 1)? and keeps ?Global DFG target revision 1?, without the session hash.
- **Report search:** Exact searches over service docs, checked-in class-recovery/Global DFG test reports, and local generated reports found no `Model identity` labels and no `psm-model-sha256` hashes.
- **Whitespace check:** `git diff --check` on the changed contract, resolver, test, and report-generator source files exited successfully. Git emitted only its line-ending normalization notices.
- **Previously completed diagram check:** Before the text-only identity cleanup, the Mermaid validator parsed 6,504 diagrams across 889 Markdown reports successfully (approximately 41.6 seconds). This edit changed report prose and metadata only, not Mermaid fences.
- **Focused validation was selected** because the behavior change affects one stack-binding integration fixture and the report format, while the wider PSM test suites are long. No full class-recovery or full-project test suite was run during this report-format follow-up.

## Performance and Process Reflection

- **Elapsed wall clock:** Approximately 98 minutes 49 seconds from the recorded 08:57:46 UTC start to the last verification at 10:36:35 UTC. Most time was spent in earlier P4 resolver/test investigation and C++ module compilation; the report-format edit itself was small.
- **Investigation and editing in this continuation:** About 10?15 minutes combined, including locating both generators, checking all report snapshots, applying exact metadata-only rewrites, and inspecting generated output.
- **Build/test commands:** The direct CMake build was attempted once and failed in 0.23 seconds due to the uninitialized compiler environment. The wrapper build/test command was attempted twice: the first attempt was interrupted after roughly 2.5 minutes while still compiling; the second completed in approximately 122 seconds. The focused CTest run itself took 0.56 seconds; the requested GoogleTest case took 38 ms.
- **Prior focused stack-binding tests:** The 11-case filter `ClassRecoveryStackMemoryIntegration.*:ClassRecoveryLifetimeIntegration.RecursiveStackFramesKeepAliasCertaintyOpen:ClassRecoveryStress.SeparatesStaticTlsAndStackStorageOrigins` passed 11/11 in both REWRITE and VERIFY modes before this report-only follow-up.
- **Retries/setup overhead:** The first raw build lost time because the command bypassed `build.bat` and therefore lacked the developer environment. The first wrapper invocation then overlapped with user steering and was interrupted; the final wrapper run reused the resulting incremental build.
- **Parallel work:** No agent delegation, worktree conflicts, rebases, or duplicated implementation occurred. The one unrelated `build.bat rpc` process observed in the main checkout was left untouched.
- **Efficiency improvement:** For this repository's MSVC/C++ module build, start with `build.bat` rather than invoking CMake from an uninitialized shell. For future snapshot-only edits, keep edits limited to generator-owned fields and run the narrowest report-producing case in VERIFY before broad validation.

## Final Outcome

The P4 nested-call stack-binding behavior and focused integration evidence are in place, and test reports no longer expose the changing semantic model hash or overlay session identity. The generated report retains useful stable epoch and target-revision details. The focused build/test passed in VERIFY, and checked-in report snapshots were cleaned.

The overall PSM objective is **not complete**. Recursive stack memory can remain conservatively partial, and other plan requirements, broader integration coverage, performance/resource validation at the target scale, and the supplied full stress-fixture acceptance criteria remain open for subsequent work. No changes were staged or committed.
