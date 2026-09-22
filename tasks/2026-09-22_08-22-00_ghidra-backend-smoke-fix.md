# Backend Smoke Test Fix Execution Report

## Task Statement

Investigate why backend tests started through `build.bat` stop at the
`ghidra_backend_smoke` test and eventually time out. Identify the origin and
purpose of that test, create an isolated backend/frontend worktree using the
repository's prescribed worktree workflow, reproduce the failure, fix the test
configuration or runtime behavior, and validate the focused and full backend
test suites. Keep the change scoped to the backend task and document the
result.

Original request context: the backend tests do not complete normally, the
`ghidra_backend_smoke` test appears unexpectedly, and the user requested a
worktree and an attempted fix.

## Execution Timeline

- 2026-09-22 08:22 UTC: Inspected the build wrapper, RPC CMake files, server,
  transport, worktree scripts, and existing test reports.
- 2026-09-22 08:30 UTC (approximate): Confirmed that
  `ghidra_backend_smoke` originated from `runtime/rpc/CMakeLists.txt` and was
  registered as `add_test(NAME ghidra_backend_smoke COMMAND recode-backend)`.
- 2026-09-22 08:35 UTC (approximate): Created the paired worktree with
  `scripts/create_agent_worktree.bat ghidra-smoke-fix`.
- 2026-09-22 08:40 UTC (approximate): Built the RPC target without tests and
  reproduced the process behavior. An open stdin pipe kept the executable
  alive for approximately 3.1 seconds until EOF; a closed stdin returned
  immediately.
- 2026-09-22 09:00 UTC (approximate): Removed the standalone smoke test and
  updated RPC module documentation.
- 2026-09-22 09:05 UTC: Ran the focused RPC build and tests successfully.
- 2026-09-22 09:10 UTC (approximate): Ran the first full build. Linking failed
  because a parallel `z-applocal` operation temporarily held a file lock.
- 2026-09-22 09:15 UTC (approximate): Retried the full build; compilation,
  linking, and all registered tests passed.
- 2026-09-22 13:52 +05:00: The fix was present on the worktree branch as
  commit `e3b692984da83d25705d479f9a1c38baea84de64`.

## Implementation Details

- Removed the standalone `ghidra_backend_smoke` CTest registration from
  [`runtime/rpc/CMakeLists.txt`](../runtime/rpc/CMakeLists.txt).
- Kept the production executable unchanged. Its blocking behavior is required:
  [`runtime/rpc/server.cppm`](../runtime/rpc/server.cppm) reads framed requests
  until clean stdin EOF.
- Reused the existing executable-level integration test
  `ProductionBackendFramesRequests` in
  [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm).
  That test feeds finite framed input through a redirected file, validates
  responses and diagnostics, and therefore provides a deterministic process
  smoke check.
- Updated [`runtime/rpc/README.md`](../runtime/rpc/README.md) and
  [`runtime/rpc/tests/README.md`](../runtime/rpc/tests/README.md) to document
  the EOF requirement and the supported executable-level test.

The standalone test was removed instead of changing production stdin handling:
making the backend exit when stdin remains open would break its intended JSON-
RPC server lifecycle.

## Problems and Resolutions

- **Problem:** `ghidra_backend_smoke` launched `recode-backend` without sending
  requests or closing stdin. `Server::run()` correctly waited for input, so
  CTest waited until its long default timeout.
  **Resolution:** Removed the invalid standalone registration and retained the
  finite-input executable integration test.
- **Problem:** A direct CTest invocation with the harness's already-closed
  stdin passed immediately, which initially masked the issue.
  **Resolution:** Used a deliberately open pipe and observed that the process
  duration matched the producer lifetime, confirming EOF as the cause.
- **Problem:** The first full build failed during parallel linking with
  `The process cannot access the file because it is being used by another
  process` in vcpkg `z-applocal` handling.
  **Resolution:** Retried the unchanged build; it completed successfully. This
  was classified as a transient Windows/vcpkg parallel file-lock issue, not a
  source or test failure.

## Validation

- Environment checks confirmed `VCPKG_ROOT`, `GHIDRA_INSTALL_DIR`, and
  `GHIDRA_SOURCE_DIR` were set to existing locations.
- `build.bat rpc --no-test`: completed successfully and produced the backend
  executable.
- `ctest --test-dir %TEMP%\\recode-build-S -R "^ghidra_backend_smoke$" --timeout 3`:
  passed with closed stdin, demonstrating why a closed-input harness can hide
  the problem.
- Open-pipe reproduction: backend remained alive until the pipe producer
  closed stdin, then exited successfully after approximately 3.1 seconds.
- `build.bat rpc`: passed the focused RPC test, 1/1, in 160.21 seconds.
- CTest registration inspection: 56 total tests, including
  `recode_runtime_rpc_tests`, and no `ghidra_backend_smoke` entry.
- First `build.bat all`: failed during linking because of a transient file
  lock in parallel vcpkg post-link deployment.
- Retried `build.bat all`: passed 56/56 tests in 200.03 seconds.
- `git diff --check`: passed.
- C++ formatting and clang-tidy were not run because no C++ source was
  modified; the change only touched CMake and Markdown documentation.

## Performance and Process Reflection

- Total wall-clock duration: approximately 45-60 minutes from investigation
  through final validation; timestamps are estimated from tool milestones.
- Investigation and diagnosis: approximately 10-15 minutes.
- Worktree setup and editing: approximately 5 minutes.
- Focused RPC build/test: approximately 160 seconds for the test phase, plus
  incremental build/configuration time.
- Full build/test: 200.03 seconds on the successful retry.
- Failed full-build retry cost: approximately 1-3 minutes; the failure was an
  environmental file-lock race, not a code failure.
- Focused validation was run once after the edit because the affected target
  was isolated and provided fast feedback. The full suite was reserved for the
  final milestone and was run twice only because the first attempt encountered
  the transient linker lock.
- No parallel-agent conflicts, rebases, blocked source files, or duplicated
  implementation work occurred.
- A faster equivalent workflow would first inspect the generated CTest file and
  run the process with controlled stdin before compiling the full tree; this
  would reduce diagnosis time when the test is only a process-lifecycle smoke
  entry.

## Final Outcome

The source of `ghidra_backend_smoke` was identified as the RPC module's CMake
`add_test` registration. The registration was removed because it launches a
long-running RPC server without an EOF-producing input source. The existing
finite-input executable integration test remains as the meaningful process
smoke check. Focused RPC tests and the complete 56-test backend suite pass.

No production runtime behavior was weakened, and no follow-up code changes are
required for this specific timeout. The worktree retains the documented fix on
its task branch.
