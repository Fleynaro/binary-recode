# Namespace Rename Error Investigation

## Task Statement

Investigate the backend error reported by the user when renaming a namespace in the `dev:extension:real:migration` profile. The supplied operation identifier is `op_5b4b7a4f-3f39-440e-9da1-2e082d5b2d43`. Use the available correlated logs and trace data, identify the failing stage and code path, and make a focused fix if the evidence identifies a defect. Work in the main checkout.

## Execution Timeline

- 2026-11-08 21:20:50 UTC — Started investigation in the main checkout and created this report before code/log inspection.
- 2026-11-08, shortly after start — Discovered the live backend instance in the main checkout and correlated the supplied operation ID to trace `e02ba5ccb1b194386754490f8a587935`. The request was `source/renameNamespace`; the RPC failed with `-32602` in about 5.45 ms.
- 2026-11-08, investigation — The backend trace showed that the rename handler resolved the selected type-file path, but its nested `source/map` used `lookup_mode=non_type_document` and returned zero entries. The handler then rejected the namespace before committing any mutation. Inspected the path classification and found that automatic type-header recognition only covers `types/...`, while the rename handler also accepts indexed legacy type bindings outside that directory.
- 2026-11-08, implementation — Changed `rename_namespace` to pass the exact indexed relative path as `typeFileRelativePath` to its nested source-map request when the selected file is a data-type binding. Added a regression test using a bound header under `migration/ghidra/`, outside `types/`.
- 2026-11-08, build and verification — Reconfigured and built the RPC test target. The wrapper then started all CTest shards despite the GoogleTest filter, so stopped that broad test launch after the executable had been built and ran only the two relevant GoogleTest cases directly; both passed.
- 2026-11-08 21:41 UTC - Ran the final whitespace check and completed this report.

## Implementation Details

The root cause was a mismatch between two valid ways to identify a generated type header. `rename_namespace` first used the SQLite `data_type_file_by_path` index, which supports imported/legacy bindings at arbitrary normalized `.h` paths. It then called `source_map` with only `documentPath`; that helper auto-detects a type file only when the path is under `types/`. For a legacy path, the nested map treated the header as an ordinary document, produced no namespace entries, and the rename returned `-32602`.

The fix carries the already validated relative path into the nested map request as `typeFileRelativePath`. This selects the exact indexed file and keeps the lookup bounded. The extra query remains an exact SQLite indexed lookup, with no project-wide scan. Regression coverage is in [backend_service_source_map_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_map_tests.cppm); the implementation is in [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm).

## Problems and Resolutions

- A TraceQL operation-ID query using the reference syntax was rejected by the configured Tempo parser (`unexpected span`). The Loki record already supplied the trace ID, so fetched that exact trace directly instead of broadening the query.
- A direct CMake build first failed with `unknown target 'recode_runtime_rpc_tests'` because the current cache had testing disabled. Reconfigured through `build.bat rpc --test`, which enabled the target and built it successfully.
- The repository wrapper's `rpc --test --gtest_filter=...` still selected the four sharded RPC CTest entries and patch SDK suites. Stopped that broad test launch after the target built, then ran the executable directly with precise GoogleTest filters.
- The telemetry deliberately omitted the RPC body and detailed exception text. The failing stage was still identified from the selected header lookup, the empty nested `source/map`, the returned `-32602`, and the handler's validation path. No namespace event was committed before the rejection.

## Validation

- Loki query for the supplied operation ID found `rpc.method=source/renameNamespace`, `rpc_error_code=-32602`, and trace ID `e02ba5ccb1b194386754490f8a587935`. Tempo confirmed the backend's nested source map used `non_type_document` and emitted zero entries; the rename failed before mutation.
- `cmd.exe /d /s /c 'call "%ProgramFiles%\Microsoft Visual Studio\18\Insiders\Common7\Tools\VsDevCmd.bat" -arch=x64 && "%VCPKG_ROOT%\downloads\tools\cmake-4.4.2-windows\cmake-4.4.2-windows-x86_64\bin\cmake.exe" --build "C:\RE\re\build" --target recode_runtime_rpc_tests --parallel 16'`: failed in 1.6 seconds with `unknown target` because tests were disabled in the active cache.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.NamespaceRenameUsesTheSelectedIndexedHeaderPath`: configured and built successfully. Its automatic CTest phase began all RPC shards; that phase was stopped after the build and is not counted as a complete test run.
- `recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.NamespaceRenameUsesTheSelectedIndexedHeaderPath`: passed 1/1 (3.355 seconds total; 1.928 seconds in the test).
- `recode_runtime_rpc_tests.exe --gtest_filter=BackendServiceIntegrationTest.NamespaceRenamePersistsAcrossNestedAndAncestorSourceRefreshes:BackendServiceIntegrationTest.NamespaceRenameUsesTheSelectedIndexedHeaderPath`: passed 2/2 (6.882 seconds total; 5.532 seconds in the tests).
- `git diff --check`: passed with no whitespace errors.

## Performance and Process Reflection

Total elapsed wall time was about 20 minutes, from the report's fixed start time to its final update. About five minutes were spent waiting for CMake to re-enable tests and build the RPC test target and its module dependencies (estimated from the streamed build command). Focused execution took 10.2 seconds across the two commands; the new test ran twice. Investigation and editing took about 15 minutes, estimated as the remainder after build and focused-test waits. No frontend changes, worktree conflicts, or agent coordination were involved.

The first Loki query used a four-hour window and reported 359,939 scanned lines before returning the single matching backend record. A one-hour stats query had returned zero chunks despite data being available in the broader interval; subsequent Tempo lookup was direct by trace ID. Starting with a narrower time range around the operation would reduce log-query work on a future investigation. The broad CTest phase was not allowed to run; no full suite was requested for this focused backend fix.

## Final Outcome

The reported rename failed because the backend omitted the exact indexed type-file path when asking `source/map` to validate a namespace in a legacy header outside `types/`. The backend now passes that path through, and both the new nonstandard-header regression and the existing nested/ancestor namespace-rename test pass. Restart/relaunch `dev:extension:real:migration` to load the rebuilt backend before retrying. No full backend suite was run for this focused fix.
