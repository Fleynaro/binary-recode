# Global Definition Generation Root Cause

## Task Statement

Trace and fix why a migrated project shows `recode/globals/default.h` but does not generate `recode/globals/default.cpp`. Start from recent commits, inspect Grafana Tempo/Loki, add diagnostic spans and logs, and explain the root cause. The user suspected that the failure followed the removal of generated `__imp_` globals or the move of PE `.asm` companion generation into the same queue as PE section materialization. Run the complete backend test suite and fix all failures. Internal generation failures must be durably logged and surfaced as a failed task or RPC error instead of being returned as ordinary pending work. Validate the real `dev:extension:migration` profile and inspect generated files. Compile the actual materialized source project from its `materialized_sources.json` manifest when available.

The user attached screenshots showing a migrated workspace where `recode/globals/default.h` existed but `default.cpp` did not. The screenshots also showed an imported-function listing and a global-search selection that could not open its declaration. The user emphasized that `default.cpp` must be generated and permitted snapshot files to be rewritten.

## Execution Timeline

- 2025-11-25 21:14:03 UTC: Resumed investigation after the user rejected an earlier premature conclusion. Confirmed the current checkout was based on the DLL import materialization change and preserved the existing staged and unstaged worktree.
- 2025-11-25 21:35-21:54 UTC (approx.): Queried Grafana Loki and Tempo for `source.global_definition.layout_publish`, global-source publication logs, and the migration trace. Compared span failures with materialized-header markers and database membership counts.
- 2025-11-25 21:42 UTC (approx.): Ran `cmd /c build.bat rpc --test` (about 357 seconds). It exposed stale imported-type-count and DLL-header-path expectations.
- 2025-11-25 21:47-22:03 UTC: Iterated on the focused GZF migration test. Fixed the old `recode/types/libs/kernel32.h` test path and closed test streams that blocked Windows file replacement. The test then exposed stale MASM symbol-decoration assertions (`PEAEEA` versus emitted `PEAXEA`). Added cleanup for stale `__imp_` definition memberships, durable task failure telemetry, source-tree RPC error propagation, and the `generation_failed` diagnostic.
- 2025-11-25 22:56-23:05 UTC (approximately, local test log 03:56-04:05): Ran the final full backend suite with `cmd /c build.bat all --test`, limited build and CTest parallelism to four. All 71 CTest targets passed in 523.23 seconds.
- 2025-11-25 23:07 UTC (approx.): Ran `pnpm run dev:extension:migration` from the frontend checkout. Frontend/backend compilation, packaging, and migration-profile launch succeeded.
- 2025-11-25 23:08-23:10 UTC (approx.): Inspected the migrated project's generated output and backend log. Confirmed `default.cpp`, `default.h`, DLL headers, and adjacent `.def` files were created; generated global files had no `__imp_` entries.
- 2025-11-25 23:10-23:13 UTC (approx.): Ran the generated project's `build_materialized_sources.bat` using its `materialized_sources.json`. CMake selected 597 source inputs, produced the `kernel32.lib` and `user32.lib` import libraries, and linked `ReCodeMaterializedSources.exe`.
- 2025-11-25 23:14 UTC: Re-ran `git diff --check`; it passed.

## Implementation Details

- [backend_source_rpc_globals.cppm](../runtime/rpc/backend_source_rpc_globals.cppm) removes `__imp_` import-address cells from global header membership and source planning. Before publishing a `.cpp`, it also prunes stale persisted `__imp_` definition memberships in bounded batches. This prevents the renderer from requesting global blocks that it intentionally no longer emits.
- The global-definition publication span records member counts and output paths. Failed publication records the target path, membership count, and exception text as a required ERROR telemetry log and span attributes.
- [dispatcher.cppm](../runtime/task_queue/dispatcher.cppm) records durable task-handler failures through required telemetry logs, including task ID, task kind, attempt, diagnostic code, and error message. `generation_failed` is terminal rather than retrying the same stable invalid input.
- [diagnostics.cppm](../core/domain/diagnostics.cppm) adds the append-only `generation_failed` diagnostic. [project_session.cppm](../runtime/project/project_session.cppm) assigns it when aggregate project-header generation has exhausted child tasks.
- [backend_source_rpc_tree.cppm](../runtime/rpc/backend_source_rpc_tree.cppm) surfaces failed, cancelled, or superseded durable project-header tasks as an RPC error and required ERROR log. Pending/retrying tasks remain deferred.
- [backend_service.cppm](../runtime/rpc/backend_service.cppm) now falls back from an unresolved literal destination slot to its exact indexed reference and moves a stale pointer target onto an aggregate's offset-zero pointer field when the aggregate overlay is applied.
- [backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm) verifies migrated `globals/default.cpp`, absence of `__imp_` in global C++ output, and current DLL header paths. [task_queue_runtime_tests.cppm](../runtime/tests/task_queue_runtime_tests.cppm) verifies stable generated-artifact failures terminalize without retry.
- [data_section_materialization_tests.cppm](../services/source_materialization/tests/masm/data_section_materialization_tests.cppm) now asserts the stable `PUBLIC recode_rdata_start` MASM anchor emitted for companion assembly.
- Rewrote the permitted generated type-report snapshots through the integration snapshot rewrite mode after the shared builder began including `types/builtins.h`.

## Problems and Resolutions

- **Root cause:** commit `5c46832d7` stopped materializing `__imp_` import-address cells into generated C++, but persisted global declaration/definition file memberships still contained those symbols. Grafana showed 992 definition members but only 934 emitted header markers: the 58-member difference was the import-address cells. When the `.cpp` layout publisher asked for those missing markers, it threw before writing `default.cpp`. The MASM companion queue change was not the cause.
- Tempo recorded the `source.global_definition.layout_publish` failures, but the UI received a deferred source tree and the tree handler treated all non-completed header tasks as ordinary pending work. Loki lacked a task-handler ERROR record. Required publication/task ERROR logs and RPC failure propagation now make this failure visible.
- The focused GZF test had stale assumptions from the DLL header move, open streams that caused a Windows sharing violation during regeneration, and stale MASM pointer decoration. Each was corrected to match the generated contract.
- The initial full-suite run exposed three other stale/failing checks: generated type snapshots lacked the shared builtin include, the MASM test rejected the stable `PUBLIC recode_rdata_start` anchor, and the GZF listing-pointer test assumed an unresolved RVA could not fall back to its exact reference. The pointer bug was that a present-but-empty destination slot blocked fallback to a valid indexed reference; aggregate decoration also left the stale function target on the aggregate root. Fixed the pointer behavior and assertions, then rewrote 147 snapshots as allowed by the user.
- One focused RPC build failed in CMake's post-build copy because the root `recode-debugger-worker.exe` was temporarily unavailable, even though the target copy existed. A subsequent normal `build.bat` configure/build succeeded; this was a transient build artifact failure.
- The actual generated-source build succeeded with MSVC alignment and narrowing warnings and linker warnings `LNK4006` (duplicate `__security_cookie`) and `LNK4088` (the executable is emitted because `/FORCE` is enabled). The executable and both import libraries were produced. This validation covers compilation/link completion; the generated executable was not run.
- The migration-profile backend log contained one generic OpenTelemetry SDK error summary during initial `workspace/load`; migration then completed and generated the expected files. It did not coincide with global-definition publication, which succeeded. The earlier missing-file incident is independently recorded by its Tempo publication span.

## Validation

- Initial backend run: `cmd /c build.bat rpc --test` (about 357 seconds; failed on stale imported type count and old DLL header path). Updated the fixture expectations.
- Focused GZF integration iterations: the first failed on the old DLL header path; the second exposed open file handles; a later run (117.7 seconds including build) generated and read `globals/default.cpp` but failed on stale MASM decoration. After corrections, the focused GZF migration test passed (about 108.82 seconds including build).
- Focused dispatcher test: `cmd /c build.bat runtime --test --gtest_filter=RuntimeTaskQueueDispatcher.GeneratedArtifactFailureDoesNotRetryIdenticalInput` passed. It verifies a stable generation failure does not retry and persists the last error.
- Snapshot regeneration: `cmd /c build.bat integration --test --snapshot-mode=rewrite` passed in 75.74 seconds and rewrote 147 type-report snapshots.
- Focused source-materialization suite: `cmd /c build.bat source_materialization --test` passed; its standalone CTest target took about 0.34 seconds.
- First full suite: `cmd /c build.bat all --test` failed 3 of 71 targets: stale architecture report snapshots, the MASM anchor expectation, and the GZF pointer-target assertion. All three were investigated and corrected.
- Final full backend suite: with `CMAKE_BUILD_PARALLEL_LEVEL=4` and `CTEST_PARALLEL_LEVEL=4`, `cmd /c build.bat all --test` passed 71 of 71 CTest targets. CTest took 523.23 seconds after the build; the first complete run took about 664.51 seconds.
- Migration profile: `pnpm run dev:extension:migration` completed with exit code 0. The real migrated workspace contained `recode/globals/default.cpp` (207,103 bytes), `default.h`, `libs/kernel32.h/.def`, and `libs/user32.h/.def`. The global `.h` and `.cpp` had no `__imp_`. DLL headers had one `extern "C"` block each and non-inline `__declspec(dllimport)` declarations; `.def` files had populated `EXPORTS` sections.
- Generated project build: `cmd /c call <migration-workspace>\recode\build\build_materialized_sources.bat` completed successfully from the generated manifest. CMake selected 597 inputs, created `generated_import_libraries/kernel32.lib` and `user32.lib`, and linked `bin/ReCodeMaterializedSources.exe`. Compiler/linker warnings are listed above; there were no compile or link errors.
- Final `git diff --check` passed. Git emitted line-ending notices for rewritten Markdown snapshots; no whitespace errors were found.
- A CMake module-location disagreement warning appeared during reconfiguration. A standalone CMake command without the Visual Studio developer environment failed because `cstddef` was unavailable; subsequent builds used `build.bat`, which initialized the toolchain.

## Performance and Process Reflection

- The retained report spans 2025-11-25 to 2026-11-25 because the task resumed across separate sessions; this is a calendar span, not continuous work. The recorded first checkpoint estimated 49 minutes of active investigation. The goal timer reports 7,416 seconds (about 2 hours 4 minutes) elapsed for the completed goal, including build/test waits and the later verification phase. Known timed build/test commands total approximately 33 minutes, excluding the migration-profile build/launch and editing/investigation; exact per-edit timing was not recorded.
- The full backend suite ran twice (initial: 3/71 failures; final: 71/71 pass). Snapshot rewrite ran once. The focused GZF test was attempted multiple times (path failure, Windows handle failure, stale decoration failure, then pass). The dispatcher test, focused materialization suite, generated manifest build, and final `git diff --check` each passed. One CMake post-build copy attempt and one standalone CMake invocation failed before the supported wrapper/retry succeeded.
- Broad backend/RPC checks were appropriate after the first full run exposed failures in multiple subsystems. The generated-project build was deferred until after migration so it compiled the actual generated outputs. MSBuild's repeated warning output obscured progress; a future run should redirect it to a temporary log and report only errors and the final summary.
- No parallel agents or additional worktrees were used. Existing staged and unstaged changes were preserved. Grafana's initial trace response was too large; selecting only the target operation and publication spans reduced follow-up inspection work. One final source scan first used a nonexistent top-level `recode/` directory in the backend checkout; rerunning it against `core`, `runtime`, and `services` confirmed that legacy import templates and module/string helpers are absent from production sources. The first report rewrite also used an unsupported PowerShell `utf8NoBOM` encoding name; the final write used the supported UTF8 encoding.

## Final Outcome

- Fixed the stale `__imp_` global layout memberships that blocked `default.cpp` generation.
- Added publication spans and required ERROR logs; terminal generation failures now remain diagnosable and surface through source-tree RPC instead of looking like pending work.
- Fixed pointer target resolution exposed by the complete test suite, updated stale assertions, and rewrote snapshots with user authorization.
- Verified the migration-profile output and compiled/linked the manifest-driven generated project, including the DLL import libraries.
- All 71 backend CTest targets pass.
- Remaining limitation: generated executable linking emits `LNK4006`/`LNK4088` warnings for the duplicate security cookie and `/FORCE`; the generated executable was not run. Existing development projects with old persisted `__imp_` memberships are sanitized at global-definition publication.
