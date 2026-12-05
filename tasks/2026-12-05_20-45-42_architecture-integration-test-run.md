# Architecture Integration Test Run

## Task Statement
Run the relevant backend architecture end-to-end tests from `tests/integration/end_to_end_tests.cppm` on the current checkout using `build.bat integration --test --gtest_filter=ArchitectureIntegrationTest.*` (or an obviously narrower filter). Use a finite timeout of 540 seconds and check disk space. The existing CourierShift RPC is using the successful main backend build, so do not run a mode that links or overwrites `recode-backend.exe`; do not stop any process. Do not modify code or golden baselines, and identify/report unknown generated files. Create this execution report. Report the command, test cases, and elapsed times to the main agent. Do not touch the game project, original, or backup, and do not use UI automation.

## Execution Timeline
- 2026-12-05 20:45:25: Task received; inspected integration tests and build mode.
- 2026-12-05 20:45:42: Confirmed `integration` builds only `architecture_end_to_end_tests`; about 35.8 GB free; `recode-backend.exe` is running as PID 54200. Existing unrelated worktree changes were present and left untouched.
- 2026-12-05 20:45:42–20:51:09: Ran the filtered build/test command with a 540-second timeout. The integration test executable built successfully; CTest completed with one passing and one failing test.
- 2026-12-05 20:51:09: Inspected the generated report against the checked-in golden, enumerated the generated project artifacts, and confirmed the live backend remained running.

## Implementation Details
- No source code or test baseline changes are planned. This file is the only intended repository edit.
- `build.bat integration` targets `architecture_end_to_end_tests` (`build.bat:125-128`). The test executable writes report output beneath `build/test-reports`; the architecture suite contains `FullPeRuntimePipelineProducesProjectionAndReport` and `DecompilesKnownFixtureFunctionsToC` in [`tests/integration/end_to_end_tests.cppm`](../tests/integration/end_to_end_tests.cppm).
- Ran `build.bat integration --test --gtest_filter=ArchitectureIntegrationTest.*` with a 540-second timeout. The test-produced report is `build/test-reports/full-pipeline/full_pipeline_report.md`; its project data is in `build/test-reports/full-pipeline/project/` (`event-blobs/`, `events.log`, `input-manifest.v1`, `inputs/`, `objects/`, `projection.sqlite`, and `runtime.sqlite`). These are expected build-tree outputs. Other sibling directories were already present in `build/test-reports` and are not attributed to this run.
- The generated report says 36 registered analyzers and includes `Data Referenced Function Discovery`; the checked-in snapshot says 35. The test reports this at line 11. The baseline was only read, not changed.

## Problems and Resolutions
- The first timestamp probe used `Get-Date -AsUTC`, unsupported by this machine's Windows PowerShell 5.1; switched to `[DateTime]::UtcNow` and recorded a valid UTC timestamp. No task state was changed by the failed probe.
- `FullPeRuntimePipelineProducesProjectionAndReport` remains failing because of the analyzer-count/list snapshot mismatch described above. No baseline rewrite or source change was in scope, so the discrepancy is reported rather than modified.

## Validation
- Preflight: `git status --short`; confirmed user changes are present and will be preserved.
- Preflight: process query found `recode-backend.exe` PID 54200 at `build/recode-backend.exe`; selected integration mode does not target it.
- Preflight: C: free space was 35,787,702,272 bytes.
- Command: `build.bat integration --test --gtest_filter=ArchitectureIntegrationTest.*` (PowerShell invocation: `.\build.bat integration --test "--gtest_filter=ArchitectureIntegrationTest.*"`). The integration target built successfully; CTest test #73 then returned failure.
- `ArchitectureIntegrationTest.FullPeRuntimePipelineProducesProjectionAndReport`: failed after 3.564 seconds; generated-vs-golden mismatch at line 11 (36 versus 35 registered analyzers).
- `ArchitectureIntegrationTest.DecompilesKnownFixtureFunctionsToC`: passed in 3.222 seconds.
- GoogleTest total: 6.787 seconds; CTest total: 8.80 seconds. The build/test invocation finished before its 540-second timeout. Its exact shell wall time was not reported by the command tool; the task window from report creation to post-run inspection was 5 minutes 27 seconds, so that is an upper bound for the invocation.
- Post-run inspection confirmed the existing backend process PID 54200 was still running. `git status --short` showed no changes to the golden or test/source files from this run; the execution report is the only new tracked-worktree artifact from this task. C: had about 35.8 GB free before the run.
- The build emitted MSVC C4251 DLL-interface warnings while rebuilding dependencies, but completed and linked the architecture test executable. No unknown generated paths outside the expected `build/test-reports/full-pipeline/` output were found.

## Performance and Process Reflection
- Total task wall time through post-run inspection: approximately 5 minutes 44 seconds from task message time (20:45:25 UTC) to inspection (20:51:09 UTC). The measured preflight/report setup took about 17 seconds; exact build duration and separate build-vs-wait time were not exposed by the shell wrapper. Test execution itself took 8.80 seconds according to CTest.
- The command ran once. No focused rerun was made because the failure is a deterministic snapshot difference and the user prohibited baseline changes; a full suite was not run because only the architecture-filtered cases were requested.
- One timestamp probe failed immediately because PowerShell 5.1 does not support `Get-Date -AsUTC`; `[DateTime]::UtcNow` recovered the timestamp. No additional build/test retries, environment setup, agent/worktree conflicts, or process termination occurred.
- Faster future reporting would be supported by having the command runner emit command wall time directly. Filtering to these two test cases was the narrowest relevant validation and avoided unrelated integration executables.

## Final Outcome
- The filtered architecture end-to-end executable built and both requested cases ran. The native decompilation case passed; the projection/report case failed due to a 35-vs-36 analyzer snapshot mismatch. The baseline, source code, and active backend process were left untouched. Generated report/project data remain under `build/test-reports/full-pipeline/`.
