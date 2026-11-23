# Decompiler Runtime and Test Map

## Task Statement

Produce a medium-to-very-thorough, implementation-free map of important runtime call families that construct decompiler options/providers, including single-function, background/batch source, optional raw CLI, patch-preview contract, and special-view paths. Identify source/cache/task dependencies and documented RPC constraints. Inventory real test names and gaps in the decompiler data/integration suites and backend end-to-end suite, including harness limitations and exact focused build/CTest commands to run current tests, including the complete backend end-to-end executable but not the whole project. Do not run builds/tests, use UI, perform exploit work, implement changes, or edit `REFACTOR.md`/code. Return compact evidence with repository-relative file paths and line ranges, group tests by contract, provide exact GTest names/filter commands, and state concrete coverage gaps. Notify the parent early of consequential findings. Write only this execution report.

## Execution Timeline

- 2026-11-23 13:42:52 UTC — Started repository-only runtime/test inventory; no build or test execution planned.
- 2026-11-23 13:42–13:45 UTC — Located and read the decompiler data/integration test files, the architecture end-to-end source, the decompiler test CMake registration, and relevant README/CLI documentation. Searched for runtime decompiler/provider construction and source/task/RPC call sites. Work was interrupted by the model backend rate/credit gate before a consolidated runtime map was completed.
- 2026-11-23 13:45–13:52 UTC — The user narrowed the task to finalizing this existing report as a partial handoff, explicitly prohibiting further research, implementation, builds, and tests. No further repository inspection was performed.
- 2026-11-23 13:52:04 UTC — Finalized this partial report. Approximate elapsed wall-clock time from the recorded start: 9 minutes 12 seconds; active inspection time is not reliably measurable from tool timestamps.

## Implementation Details

Investigation only; this report is the sole file created or edited. No source, code, `REFACTOR.md`, or other files were changed.

Static inspection established the following partial evidence:

- The requested files exist at [`../services/decompiler/tests/decompiler_datatests.cppm`](../services/decompiler/tests/decompiler_datatests.cppm), [`../services/decompiler/tests/decompiler_integration_tests.cppm`](../services/decompiler/tests/decompiler_integration_tests.cppm), and [`../tests/integration/end_to_end_tests.cppm`](../tests/integration/end_to_end_tests.cppm). The datatest module has embedded Sleigh/native cases (helper/provider setup at lines 100–179; first named cases at 521 onward) and a manifest test at line 5719. Representative discovered tests include `DecompilerDatatests.PortedForloop1` (521), `DecompilerDatatests.OriginalDivoptUnsignedDivisionMatchesXmlCases` (679), and `DecompilerDatatests.OriginalBitfieldsCoverAllXmlFunctions` (3157). The integration module directly exercises scripted Low P-Code and provider metadata (provider harness at 69–237); representative cases include `DecompilerLowPcode.EmitsNativeCastsOnlyForRequiredConversionsInCppMode` (474), `DecompilerLowPcode.DirectRelativeBranchDiamond` (3870), and `DecompilerFrontend.RedecompilesFromCachedHighPcodeAfterParameterTypeChange` (5429).
- CMake registers these decompiler files in the single `decompiler_tests` executable and CTest entry; see [`../services/decompiler/tests/CMakeLists.txt`](../services/decompiler/tests/CMakeLists.txt#L3-L31). The backend architecture end-to-end source is built as `architecture_end_to_end_tests` and registered as one serial CTest test with a 1800-second timeout; see [`../tests/integration/CMakeLists.txt`](../tests/integration/CMakeLists.txt#L1-L20) and lines 37–40.
- The end-to-end file has two architecture-level decompilation scenarios: `ArchitectureIntegrationTest.FullPeRuntimePipelineProducesProjectionAndReport` (596) and `ArchitectureIntegrationTest.DecompilesKnownFixtureFunctionsToC` (607). The latter explicitly calls the facade's `decompile(function->key).get()` for fixture exports at lines 685–739. A separate RPC-backed report fixture at lines 433–584 waits for project decompilation and source-queue drain; its test is `NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` (1082).
- Runtime searches found candidate admission/consumer points in [`../runtime/project/project_session.cppm`](../runtime/project/project_session.cppm): service setup at 7358; interactive request/decompile path around 7565–7589; batch entry around 7637–7702; and durable task consumer around 6389–6402. RPC source artifact reads are in [`../runtime/rpc/service/functions.cppm`](../runtime/rpc/service/functions.cppm#L1245-L1313), including cache/durable-hit and queued outcomes. These locations were identified but not traced end-to-end into every provider/options constructor or task dependency.
- The standalone CLI constructs a `Decompiler` and calls it at [`../services/decompiler/cli/decompiler_cli.cppm`](../services/decompiler/cli/decompiler_cli.cppm#L881-L883); its contract and example CLI commands are in [`../services/decompiler/cli/README.md`](../services/decompiler/cli/README.md). The decompiler test README explicitly describes real Sleigh/native report cases, direct Low-P-Code scenarios, and suite boundaries at [`../services/decompiler/tests/README.md`](../services/decompiler/tests/README.md#L3-L18).

This is deliberately not a complete requested inventory. I did not finish tracing background/source batch, special-view, patch-preview, or all task/cache/dependency call paths; did not extract the documented RPC latency/boundedness constraints; and did not produce the exhaustive grouped list of actual test names, exact recommended GTest filters, harness limitations, or verified focused commands. The parent handoff is reported by the user as covering runtime/test evidence; this report does not independently validate that handoff.

## Problems and Resolutions

- The model backend rate/credit gate interrupted the investigation before the requested map was consolidated. This was an environment/tooling interruption, not a repository command or code failure. The user subsequently directed that work stop and the existing report be finalized honestly as partial; I followed that instruction rather than repeating research.
- No build or test command was attempted or failed. No implementation was needed or authorized.

## Validation

- Performed repository-only inspection using `glob`, `grep`, and `read` against the decompiler test modules, their CMake/README/CLI docs, `tests/integration/end_to_end_tests.cppm` and its CMake registration, and decompiler-related runtime call-site searches. This confirms the cited files, representative test declarations, and CMake target/CTest names stated above; it is not a complete audit.
- No command-line validation, builds, tests, UI, or exploit work was performed. Exact focused build/CTest commands were not established in this partial audit and are intentionally not guessed.
- Only `tasks/2026-11-23_13-42-52_decompiler-runtime-test-map.md` was written, as permitted.

## Performance and Process Reflection

- Total wall-clock duration: approximately 9 minutes 12 seconds (13:42:52–13:52:04 UTC); active investigation vs. waiting cannot be measured reliably. Investigation occupied approximately the first 2–3 minutes before interruption; remaining time included interruption/recovery and report finalization.
- Editing: report creation at task start and one final report update; no source editing. Investigation: static file search/reading only. Building/testing: zero commands, durations, or attempts, as explicitly required. Full validation was not appropriate for this non-implementation plan request.
- The model backend rate/credit gate was the sole recorded wait/blocker; exact lost time is unknown. No retries of builds/tests, setup, worktree/rebase conflicts, parallel agent conflicts, or duplicated source changes occurred. Parent coverage reduced the need for duplicate research after the narrowed request.
- For a future audit of this scope, an uninterrupted inspection window and early handoff of the runtime source map would avoid a partial test inventory; no additional validation is justified under the final instruction.

## Final Outcome

- Partial execution report finalized. It records the inspected files, representative runtime/test evidence, the interruption and parent handoff context, and what was not completed. It does not claim to satisfy the exhaustive runtime-family, RPC-constraint, test-name/filter, harness-gap, or command inventory requested initially. No code or plan was changed; no builds or tests were run.
