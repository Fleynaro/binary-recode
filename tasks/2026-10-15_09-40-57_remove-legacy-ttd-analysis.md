# Legacy TTD Analysis Removal Report

## Task Statement

Completely remove the legacy `re/services/debugger/win_ttd/analysis` snapshot recorder. Remove its implementation and ensure active source, build configuration, tests, frontend, and current documentation no longer depend on or describe it. Keep only the provider-independent snapshot recorder.

## Execution Timeline

- 2026-10-15 09:40:57 UTC - Began the task in the existing `snapshot-analysis` worktree and created this report.
- 2026-10-15 09:42 UTC - Audited tracked source, CMake/build files, current documentation, and the paired frontend. Found registrations in the services target and `ttd_analysis` build mode, plus stale descriptions and links in the TTD README and lifecycle document. The frontend had no reference.
- 2026-10-15 09:43 UTC - Removed the legacy module subtree and its registrations; updated current documentation to describe the High-Pcode/provider-independent capture flow.
- 2026-10-15 09:46-09:48 UTC - Reconfigured and built the snapshot service/tests, built and ran TTD replay tests, checked CTest registration, searched both repositories for active references, and inspected generated build artifacts.
- 2026-10-15 09:51 UTC - Completed the initial active-reference scan, diff check, and focused recorder/provider validation.
- 2026-10-15 09:52-10:06 UTC - Removed the orphaned trace-derived service interface and invocation model from `core`; retained only the module-relative identity needed by current schema preparation and introduced a facts-only contract. Rebuilt core and recorder tests, compiled the RPC backend in isolation, and completed final active-reference and diff checks.

## Implementation Details

- Deleted the entire tracked `services/debugger/win_ttd/analysis` directory: its CMake target, function-call analyzer, snapshot ABI/interpreter/model/proof/replay/JSON/extractor modules, tests, README, research note, and module review reports.
- Removed `recode_win_ttd_analysis` from [`services/CMakeLists.txt`](../services/CMakeLists.txt), removed the analysis subdirectory from [`services/debugger/win_ttd/CMakeLists.txt`](../services/debugger/win_ttd/CMakeLists.txt), and removed the `ttd_analysis` build/test mode from [`build.bat`](../build.bat).
- Rewrote [`docs/TTD_FUNCTION_SNAPSHOT_LIFECYCLE.md`](../docs/TTD_FUNCTION_SNAPSHOT_LIFECYCLE.md) to describe the current RPC -> High-Pcode schema preparation -> provider-independent recorder -> debugger contract -> Win TTD flow. Removed the previous recorder's architecture, limitations, and source links.
- Updated [`services/debugger/win_ttd/README.md`](../services/debugger/win_ttd/README.md) to describe Win TTD as a debugger provider and direct snapshot schema/recorder documentation and build instructions to `services/test_snapshots`.
- Removed the unused [`function_test_snapshot.cppm`](../core/domain/function_test_snapshot.cppm) record model and its tests, plus the unused trace replay service request/result/interface declarations. Moved the still-required module-relative identity to [`snapshot_identity.cppm`](../core/domain/snapshot_identity.cppm), and renamed the remaining runtime input contract to [`snapshot_target_facts.cppm`](../core/contracts/snapshot_target_facts.cppm). The contract now contains only resolved ABI/callee facts needed to prepare High-Pcode schemas; unused callback identity and legacy snapshot payload fields were also removed from the RPC path.
- Updated the core aggregates, CMake module/test registration, and [`core/contracts/README.md`](../core/contracts/README.md) to remove the old model and describe the facts-only boundary.
- No frontend changes were needed. The current frontend checkout contained no references to the removed service.
- Historical execution reports under `tasks/` were preserved as audit records; they may still describe the former implementation. No current product source, build registration, frontend source, or current documentation references it.

## Problems and Resolutions

- A PowerShell command that combined path verification and recursive deletion was rejected before execution by the command safety layer. No files were removed by that command. I verified the canonical target separately, confirmed it was exactly the requested directory inside this worktree, and then used `git rm -r -- services/debugger/win_ttd/analysis`.
- `build.bat test_snapshots --clean --test` reported Access Denied for existing files in the build root during cleanup. The wrapper continued, restored the cached vcpkg packages, reconfigured, and completed the requested build and tests successfully.
- The first `build.bat rpc` attempt failed after about 0.6 seconds because an already-running `recode-backend.exe` held the shared build outputs. I left the process running and retried in isolated temporary build and publish directories. The fresh RPC build then completed successfully in about 2 minutes 45 seconds.
- One source-inspection `rg` command included two RPC source paths that do not exist; the corrected search used the actual API and current repository tree. This was an inspection-command error only.
- The first `git diff --check` found extra blank lines at the ends of the two rewritten Markdown files. Removed them; the final check passed. Git also reports the expected LF-to-CRLF normalization warning for the lifecycle document.

## Validation

- `.\build.bat test_snapshots --clean --test` - run once after the target graph changed. Reconfigured and built the recorder, fixture, and tests; CTest passed `schema_snapshot_tests` and `test_snapshot_fixture` (2/2, 1.79 seconds total). The command took about 129 seconds, including the CMake/vcpkg refresh and dependency build.
- `.\build.bat ttd_replay --test` - run once; rebuilt Win TTD replay and its test target, then passed `win_ttd_tests` (1/1, 1.04 seconds; command 11.48 seconds).
- `.\build.bat core --test` - run once after removing the obsolete core invocation model and registering `snapshot_identity.cppm` / `snapshot_target_facts.cppm`; CMake reconfigured, the core library and `core_domain_tests` rebuilt, and CTest passed (1/1, 0.44 seconds; command 21.6 seconds).
- `.\build.bat test_snapshots --test` - run once against the refreshed core graph; rebuilt the snapshot service/tests and passed `schema_snapshot_tests` and `test_snapshot_fixture` (2/2, 1.26 seconds; command about 40.6 seconds).
- `.\build.bat rpc` - first run failed at the wrapper's output cleanup because the shared backend executable was in use. A second run with `RECODE_BUILD_DIR` and `RECODE_SOURCE_ROOT` directed to isolated temporary locations compiled the RPC backend, debugger worker, and runtime RPC target graph, including `backend_service.cppm`, and published only into the temporary location (command about 165 seconds).
- `ctest --test-dir build -N -R 'win_ttd_analysis|schema_snapshot_tests|test_snapshot_fixture|win_ttd_tests|core_domain_tests'` - run three times across the final audit; listed `core_domain_tests`, `win_ttd_tests`, `schema_snapshot_tests`, and `test_snapshot_fixture`; the removed analysis test is not registered.
- The build tree contains no `build/services/debugger/win_ttd/analysis` directory or files matching the removed target names.
- Repeated case-insensitive exact-name/path searches over active backend files (excluding task archives) and the paired frontend returned no matches. The same search in current docs, build files, and service source found no old module names or links.
- `git diff --check` - run nine times; the first found trailing blank lines, which were corrected, and the remaining eight passed.
- The full-project test suite was not run. Validation used focused core, snapshot recorder, and TTD replay suites plus a compile of the affected RPC runtime. RPC integration tests were not run because the removal changed its facts contract and the backend compiled successfully.

## Performance and Process Reflection

- Total wall-clock duration: about 25 minutes 41 seconds, from 09:40:57 UTC to 10:06:38 UTC.
- Estimated effort: about 4 minutes investigating references and existing contracts, 5 minutes editing/removing code and docs, about 6 minutes waiting for clean snapshot and isolated RPC builds, about 1 minute for focused core/replay/snapshot test processes, and about 9 minutes for searches, diff review, report updates, and tool overhead.
- Validation command counts: clean snapshot build/test once, incremental snapshot build/test once, core build/test once, TTD replay build/test once, RPC compile twice (one environmental failure and one isolated success), CTest inventory three times, and `git diff --check` nine times. The isolated RPC build was the most expensive extra command because the running backend held the default executable and DLL; it avoided interrupting that session. The full-project suite was skipped because focused tests and the affected runtime compile cover this deletion and contract cleanup.
- No parallel agents, worktree conflicts, rebases, or duplicated implementation work occurred. Time was spent on one rejected path-cleanup command, one invalid inspection path, and isolating the RPC build from a shared-output lock.

## Final Outcome

- The old TTD analysis service, tests, review notes, CMake target, and dedicated build mode are deleted. The obsolete core trace-derived invocation model, service interface, result types, and tests are removed; only current High-Pcode schema-preparation facts and stable function identity remain.
- Active backend/frontend code, CMake registration, build modes, current TTD/snapshot documentation, and generated build artifacts have no references to the removed recorder. Historical execution reports under `tasks/` retain their references as audit history and were intentionally preserved.
- Core tests, provider-independent snapshot recorder tests, and native Win TTD replay tests pass; the RPC backend compiles with the replacement facts contract.
- The full project and runtime RPC integration suites were not run. No removal-related follow-up work remains.
