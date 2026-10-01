# Backend source production and mutation extraction

## Task Statement

Continue refactoring by moving more responsibilities out of BackendService, which is still roughly 4,000 lines. Preserve runtime behavior and ownership boundaries, update the refactoring checklist and relevant module documentation, and finish with the project tests passing.

## Execution Timeline

- 2026-10-01 19:45:44 UTC - Started the task and created this report.
- 2026-10-01 19:46-19:52 UTC - Inspected section 4A of [REFACTOR.md](../REFACTOR.md), source-service ownership, the 4,194-line BackendService, and generated-function artifact construction. Selected source rendering and completed-decompilation transformation as the first boundary.
- Implementation - Added GeneratedSourceTextBuilder and GeneratedFunctionArtifactBuilder, wired them into BackendService and CMake, and updated the source package documentation and checklist.
- Follow-up extraction - Moved generated-source type/bit-field/enum/comment/rename/refresh mutations into SourceMutationCoordinator. BackendService now supplies a synchronous, request-lock-scoped context containing state references and lifecycle callbacks.
- Validation - Refreshed the RPC target graph from a clean isolated build, fixed a temporary-context reference error, corrected fixture-root environment paths, and completed the full CTest suite. Re-ran formatting, tidy, and the RPC build after the final source change.
- Final update - 2026-10-01 21:15:11 UTC - Reviewed the final diff and recorded validation and remaining follow-up.

## Implementation Details

- Added [text_builder.cppm](../runtime/rpc/service/source/text_builder.cppm) with GeneratedSourceTextBuilder. It renders type, global, and function headers from canonical descriptors and borrowed type-file bindings. It owns no project, cache, or filesystem state.
- Added [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm) with GeneratedFunctionArtifactBuilder. It converts a completed native decompilation into generated C, High P-Code DTOs, source-map ranges, and editable symbol entries.
- Added [mutations.cppm](../runtime/rpc/service/source/mutations.cppm) with SourceMutationCoordinator. It validates and applies source type, bit-field, enum, comment, rename, and refresh edits; commits canonical values through ProjectFacade; maintains process-local overlays; and assembles mutation change sets. Its references and callbacks are borrowed for the synchronous request while BackendService retains serialization and lifecycle ownership.
- Reduced [backend_service.cppm](../runtime/rpc/backend_service.cppm) from 4,194 to 2,524 lines, a decrease of 1,670 lines (about 40%). BackendService remains the RPC composition root and retains project/query state ownership, decompilation scheduling, artifact cache ownership, the request lock, and the callback adapters.
- Registered all three source modules in [CMakeLists.txt](../runtime/rpc/CMakeLists.txt). Updated the source package navigation in [service/source/README.md](../runtime/rpc/service/source/README.md), RPC navigation in [runtime/rpc/README.md](../runtime/rpc/README.md), and architecture rows/checklist items in [REFACTOR.md](../REFACTOR.md).
- Preserved method names, RPC DTOs, canonical ProjectFacade write paths, cache invalidation/refresh order, generated-source output, and existing telemetry behavior.

## Problems and Resolutions

- The first mechanical source extraction cut the original body at the wrong location and produced malformed braces/missing helper methods. Rebuilt the extraction from the original backend body, fixed the builder boundary, and compiled the RPC target successfully.
- Existing backend processes held files in the default build output. The default clean build failed on locked files, and an isolated focused RPC test passed 1/1 but its wrapper returned an error when the post-test publish step reached the locked canonical output. Left the running processes untouched and used isolated build and publication roots.
- The first full CTest setup pointed fixture lookup at the isolated publication root and completed with 35/56 test executables passing; the failed cases could not find SLA files. Added an alias from the isolated repository root to the existing services fixture tree.
- The first full run after mutation extraction passed relative RECODE_SOURCE_ROOT and RECODE_BUILD_DIR values. CTest consequently resolved SLA fixture paths from the build working directory; 87 GoogleTest cases reported missing-fixture failures before the run was interrupted at about 60 seconds. Re-ran with absolute paths and all tests passed.
- One parallel full build failed during concurrent vcpkg z-applocal DLL copies before CTest started. Re-ran serially with CMAKE_BUILD_PARALLEL_LEVEL=1.
- The first clean build of SourceMutationCoordinator found that an rvalue context aggregate could not bind to a non-const reference. Changed the synchronous consumer to take const SourceMutationContext&, which still mutates its referenced state, then rebuilt and passed the complete suite.
- clang-tidy exits successfully but cannot parse MSVC module consumers backed by .ifc files. It processed one supported translation unit and skipped 76 module consumers, including the new modules; this is a tooling limitation rather than a complete static-analysis pass.
- A report file was briefly written one directory above the repository while locating the worktree root; it was removed immediately. This report is maintained only in the current worktree.

## Validation

- Formatting: format.bat rpc ran 7 times and succeeded each time. The final run formatted 77 files in about 4.19 seconds; total formatting time was about 28.7 seconds.
- Static analysis: tidy.bat rpc --check ran 4 times and exited 0 each time (about 3.00, 2.74, 2.77, and 2.95 seconds). Each run processed one supported file and skipped 76 MSVC module consumers.
- Focused clean build/tests: build.bat rpc --clean --test ran twice. The initial default-output run failed during cleanup/compilation because of locked outputs and an early extraction compile error (about 2.5 minutes). The isolated run compiled and passed its one RPC CTest in 345.11 seconds, but the wrapper exited 1 during its post-test publish step because the canonical SQLite DLL was locked.
- Clean target-graph build: build.bat rpc --clean ran once for the mutation module. It configured and built the clean target graph but stopped at BackendService compilation because of the temporary-context reference error (about 52.5 seconds). After fixing the reference, build.bat rpc succeeded in about 28.4 seconds.
- Incremental RPC builds: build.bat rpc ran 7 times total. Three early runs failed compilation (about 18.3, 19.1, and 25.5 seconds); one compiled but failed at post-build publication on a locked file (about 25.45 seconds); three later runs succeeded (about 32, 28.4, and 26.7 seconds). The final run rebuilt the formatted RPC sources successfully.
- Full build/tests: build.bat all --test ran 5 times. Two earlier runs were environment/build failures (wrong fixture root: 35/56 passed, CTest 47.63 seconds; parallel DLL-copy failure before tests). A full suite passed 56/56 before the mutation extraction (CTest 395.90 seconds). The first post-mutation relative-root run was interrupted after about 60 seconds due solely to missing SLA fixture paths. The final absolute-root run built successfully and passed 56/56 tests (CTest 368.01 seconds; recode_runtime_rpc_tests passed in 362.80 seconds). The wrapper exited 0.
- Final diff validation: git diff --check succeeded on 5 runs, including the final review; the execution report was separately checked for trailing whitespace.
- Build logs are available at [source-production-rpc-build.log](../build/source-production-rpc-build.log), [source-production-all-build.log](../build/source-production-all-build.log), and [source-builder-compile.log](../build/source-builder-compile.log).

## Performance and Process Reflection

- Total elapsed wall-clock time: approximately 89 minutes 27 seconds at final review, measured from the recorded UTC start and clock. It includes user/session pauses and is not continuous editing time.
- Activity estimates (not separately timed): initial investigation took about 6 minutes based on its recorded timeline; implementation, comments, documentation, and review took about 30 minutes; build and test command waits total at least 30 minutes based on captured test/build durations; about 22 minutes remain attributable to environment setup, retries, diagnosing failures, and session/tool overhead.
- Captured CTest durations include 345.11 seconds for focused RPC, 47.63 seconds for the first fixture-root failure, 395.90 seconds for the earlier full pass, about 60 seconds for the interrupted relative-root attempt, and 368.01 seconds for the final full pass. The parallel post-processing failure was not timed separately; its duration is estimated at about 2 minutes from the command timeline. Other approximate build durations are stated above.
- Work was serial with no parallel-agent or worktree conflicts. Time was lost to locked canonical outputs, the two fixture-root mistakes, parallel DLL-copy contention, and one compile retry. Starting with an isolated absolute build/publication/fixture-root setup would have avoided most of those retries.
- The full suite passed after the final functional change. Formatting and tidy were rerun afterward, followed by a successful RPC build; the complete suite was not rerun after that style-only pass.

## Final Outcome

- Completed extraction of generated source rendering, decompiler artifact production, and source mutations. The corresponding items are checked in REFACTOR.md.
- BackendService is now 2,524 lines, down 1,670 lines from the inspected 4,194-line starting version.
- The final full build and all 56 registered tests passed. The last RPC rebuild and formatting/static-analysis commands also succeeded, with the documented clang-tidy module limitation.
- Other independent REFACTOR.md work remains outside this slice. No RPC method, wire contract, telemetry behavior, or canonical write path was intentionally changed.
