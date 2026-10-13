# Move Shared Telemetry into Observability

## Task Statement

Move runtime/telemetry.cppm and any other OpenTelemetry or logging implementation that belongs to the shared observability layer into observability/cpp. Telemetry now spans nearly all backend services and code, so it should not be modeled as a runtime-only concern. Remove other modules' telemetry dependency on runtime by moving and reconnecting the shared implementation. Preserve applicable behavior, update related build configuration and documentation, and add relevant validation coverage. Perform the work in a separate worktree.

## Execution Timeline

- 2026-10-13 13:48:07 UTC — Recorded the task start and inspected the paired-worktree creation script.
- 2026-10-13 13:48 UTC — Ran cmd /c scripts\create_agent_worktree.bat observability-move; the script created the isolated backend/frontend worktree pair in about 3.8 seconds.
- 2026-10-13 13:49–13:52 UTC — Traced the backend OpenTelemetry implementation, CMake targets, source consumers, and separate frontend SDK.
- 2026-10-13 13:52–14:05 UTC — Moved the C++ modules and documentation, created the Observability CMake/test targets, renamed module imports and target dependencies, and updated build selectors and architecture documentation.
- 2026-10-13 14:05–14:08 UTC — Fixed compile errors from namespace lookup and module import ordering; repeated the focused runtime build until it passed.
- 2026-10-13 14:10–14:22 UTC — Built the RPC/backend dependency graph and ran its selected CTest entries. The outer command wait reached its 600-second limit, while CTest logs recorded all selected tests as passed.
- 2026-10-13 14:22–14:24 UTC — Ran the RPC compile-only mode successfully; it rebuilt the configured 305-step target graph in 113.7 seconds.
- 2026-10-13 14:24–14:29 UTC — Checked module references, local Markdown links, worktree status, and staged/unstaged whitespace; completed the final checks and report at 14:29 UTC.

## Implementation Details

- Moved provider, context, span, structured-log, metric, and value-type implementation into [observability/cpp/telemetry.cppm](../observability/cpp/telemetry.cppm) and [observability/cpp/types.cppm](../observability/cpp/types.cppm). The public module and C++ namespace are now recode.observability.telemetry and recode::observability::telemetry.
- Added the standalone [ReCode::Observability CMake target](../observability/cpp/CMakeLists.txt). OpenTelemetry package lookup and telemetry build metadata now belong to this target, which depends on Core, Std, and vcpkg OpenTelemetry but has no Runtime dependency.
- Updated the 92 C++ source files that import the shared telemetry module and the affected direct CMake consumers across runtime, services, analyzers, RPC, BSim, storage, and debugger code. The old RuntimeTelemetry target and recode.runtime.telemetry module names have no remaining C++ or CMake references.
- Moved the former runtime telemetry README and historical review under observability/cpp, created module/test documentation, and added focused tests for operation identity, W3C context extraction, and nested span restoration. Queue context restoration remains covered by runtime tests.
- Added the observability build mode and selectors to build.bat, format.bat, and tidy.bat, and updated [AGENTS.md](../AGENTS.md), [PROJECT_OVERVIEW.md](../PROJECT_OVERVIEW.md), [REFACTOR.md](../REFACTOR.md), consumer READMEs, and [OBSERVABILITY.md](../docs/OBSERVABILITY.md).
- Updated backend instrumentation scope to recode.backend while preserving existing recode.runtime.* metric names for query compatibility.
- The paired VS Code checkout has a separate Node.js OpenTelemetry SDK and logger in extension/src/telemetry.ts. It instruments a different process and remains frontend-owned; the frontend worktree is clean.

## Problems and Resolutions

- After the module moved, unqualified telemetry shorthand in consumers no longer resolved through the enclosing runtime namespace. Added local aliases after module imports. A second build caught an alias inserted before the remaining imports; moved it below the complete import list. A later build found SQLite telemetry referenced from an outer namespace while its prior alias existed only in a helper namespace; added an outer alias. The fourth focused runtime build passed.
- The first helper for removing extra EOF blank lines treated Git diagnostics as filesystem paths and failed in about 1.6 seconds. Replaced it with enumeration of modified C++ source paths, normalized the affected files, and verified both staged and unstaged diff checks.
- A broad Markdown checker surfaced existing broken links in unrelated legacy documentation and historical plans. The focused check over the new and moved observability Markdown files found no broken local links; unrelated legacy links were left outside this task.
- The RPC test build command reached its 600-second outer wait limit. The CTest log completed immediately afterward and recorded all three selected entries as passed. The command wrapper's final exit status was not captured, so a successful compile-only RPC build was run afterward and completed in 113.7 seconds.
- One final frontend-status probe used an incorrect relative path. Repeating it with the paired worktree's correct absolute location confirmed that the frontend checkout has no changes.
- One report-update tool invocation failed before execution because its JavaScript wrapper had invalid string syntax; no files changed, and the report was written successfully on retry.

## Validation

- Worktree setup: cmd /c scripts\create_agent_worktree.bat observability-move — passed in about 3.8 seconds; created the isolated pair required for the task.
- Focused observability build/test: build.bat observability --clean --test — run once and passed in about 45.6 seconds, including clean configuration. The recode_observability_tests CTest entry passed; its three test cases completed in 0.47 seconds.
- Focused runtime build/test: build.bat runtime --test — run four times. The first three compile attempts failed before tests while resolving the namespace/import issues above; their exact durations were not captured, and each ended within the command runner's 30-second wait. The fourth run passed in about 48 seconds. CTest passed 1/1 entry in 6.03 seconds; the executable ran 110 cases, with 109 passed and one intentionally skipped.
- RPC/backend tests: build.bat rpc --test — run once with a 600-second process-wait limit. The wrapper reported BUILD_TIMED_OUT; the CTest log records all three selected entries as passed: recode_patch_sdk_tests (48 cases, 0.30 seconds), recode_runtime_rpc_tests (154 cases, 355.88 seconds), and recode_patch_sdk_runtime_tests (1 case, 0.13 seconds). See [LastTest.log](../build/Testing/Temporary/LastTest.log). The CTest suite ran three selected entries from the registered set; a final wrapper exit code is unavailable.
- RPC/backend compile: build.bat rpc — run once without tests and passed in 113.7 seconds. It completed the 305-step configured build graph, including the backend, debugger worker, runtime, RPC, decompiler, PE loader, and TTD analysis dependencies.
- Source/configuration checks: scanned 92 consumer files for the new module import, checked for old RuntimeTelemetry/module names, confirmed the OpenTelemetry CMake lookup exists only under observability/cpp, and verified no consumer using telemetry shorthand lacks the new alias.
- Documentation checks: local links in all observability Markdown files and this execution report resolved. The paired frontend status was clean.
- Whitespace checks: git diff --check and git diff --cached --check both exited 0; no trailing-whitespace or extra-EOF-blank-line findings remained. Git emitted only its configured LF-to-CRLF working-copy notices.
- Formatting and static-analysis tools were not run because repository instructions require an explicit request to use them. No full-project all build or complete test suite was run.
- Runtime build output is available in [validation-runtime.log](../build/validation-runtime.log); the RPC CTest output is in [LastTest.log](../build/Testing/Temporary/LastTest.log).

## Performance and Process Reflection

- Total wall-clock duration was about 41 minutes 7 seconds, measured from the recorded 13:48:07 UTC start to 14:29:14 UTC completion.
- Estimated time allocation: about 6 minutes investigating sources and target ownership, 13 minutes editing code/build/docs, 14 minutes in build/test commands and their waits, 3 minutes on setup/retries, and 5 minutes on final checks/reporting. These categories are estimates derived from the task timeline and tool waits.
- The worktree script ran once in about 3.8 seconds. The observability clean build ran once in about 45.6 seconds; its CTest entry took 0.47 seconds. Runtime validation ran four times: three short compile retries and one passing run of about 48 seconds, including a 6.03-second CTest invocation. RPC tests ran once; the outer 600-second limit expired even though its CTest log records 355.88 seconds for the main RPC suite and passes for all selected entries. The compile-only RPC build then ran once in 113.7 seconds and passed.
- The RPC validation incurred the largest delay. Changing from the test-enabled RPC mode to compile-only mode triggered a CMake reconfigure and a second 305-step build; retaining one build configuration and allowing at least 12 minutes for build.bat rpc --test would avoid that repeat on a similar task.
- About 1.6 seconds were lost to the first EOF-cleanup helper's path parsing failure. Runtime compile retries exposed three distinct namespace/import issues and were resolved before the successful runtime build. The broader Markdown check also spent time reporting unrelated legacy links; a scoped checker gave the useful result.
- No parallel agents were used. There were no worktree conflicts, rebases, blocked files, or duplicated implementation changes. vcpkg dependencies were already available from its package cache.
- For similar work, inventory all consumers and enclosing namespaces before changing imports, preserve the same CMake testing configuration across focused modes, and set the command wait limit above the measured duration of the slowest selected integration test.

## Final Outcome

- Completed the shared C++ telemetry relocation and removed the runtime telemetry target/module dependency from consumers. The Observability target, module/tests, build selectors, and architecture documentation are in place.
- Focused Observability and runtime tests passed; RPC/backend CTest logs show all three selected entries passed; the compile-only RPC/backend build passed.
- No frontend files changed. The only validation limitation is that the outer build.bat rpc --test wrapper timed out before its final exit status could be captured, although its CTest log records all selected tests passing and the later compile-only RPC build succeeded.
- No additional behavior changes or follow-up work are known.