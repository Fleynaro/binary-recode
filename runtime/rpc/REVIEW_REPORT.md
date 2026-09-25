# Runtime RPC Change Review

## Review Scope

- [x] Review date: 2026-09-25.
- [x] Reviewer: Kilo implementation agent.
- [x] Scope confirmed: the native HTTP transport, discovery manifests, JSON-RPC telemetry response metadata, agent client, API reference, and focused dispatcher test added for the agent-access task.
- [x] Reviewed diff: staged and unstaged task changes relative to `HEAD` in `runtime/rpc`; unrelated concurrent command-timeout documentation was excluded from this review scope.
- [x] Source inspection: [`http_server.cppm`](http_server.cppm), [`server.cppm`](server.cppm), [`main.cpp`](main.cpp), [`CMakeLists.txt`](CMakeLists.txt), and relevant comments in [`tests/rpc_tests.cppm`](tests/rpc_tests.cppm).
- [x] Test inspection: direct dispatch correlation test in [`tests/rpc_tests.cppm`](tests/rpc_tests.cppm) and the existing native backend integration suite.
- [x] Validation status: focused RPC suite and post-change `--no-test` build passed; clang-tidy skipped the module consumers as documented below.
- [x] Files/areas not inspected: non-Windows runtime behavior was not executed; it was source-inspected only. Full C++ validation was not repeated after comment-only formatting and the additive manifest process-name field.

## Findings

### Critical

No findings.

### High

No findings.

### Medium

No findings.

### Low

No findings.

## Verified Strengths

- Both stdio and HTTP use the same parsed-request dispatcher and backend service callback; HTTP does not reimplement individual methods.
- The listener binds loopback and port zero by default, requires a random bearer credential for `/rpc`, bounds request headers/body, and publishes one atomic manifest per process.
- Discovery metadata includes a unique instance ID, PID/process name, endpoint, and selected worktree. Shutdown removes only the owning manifest; dead-process records are pruned by the client.
- Valid success and method-error responses preserve `result`/`error` and include operation/trace correlation metadata.

## Reviewed Areas With No Findings

- CMake socket linkage is Windows-conditional; source includes POSIX socket support.
- The `.bat` client reads credentials internally and does not print manifest tokens.
- The API reference covers the typed RPC methods and separates native runtime methods from transport routes.
- New C++ functions and the dispatch test have purpose comments immediately before their declarations.

## Validation Results

- [x] `.\build.bat rpc`: passed once; the RPC integration suite took 348.98 seconds.
- [x] `.\build.bat rpc --no-test`: passed after final manifest schema change.
- [x] `.\format.bat rpc`: passed; final `git diff --check HEAD` passed.
- [x] `.\tidy.bat rpc --check`: wrapper exited successfully but analyzed 0 files and skipped 15 MSVC `.ifc` module consumers.
- [x] Manual live real/mock HTTP requests, mixed-instance discovery, telemetry error metadata, and orderly manifest cleanup passed (details in [`../../tasks/2026-09-25_09-02-11_agent-runtime-http-rpc.md`](../../tasks/2026-09-25_09-02-11_agent-runtime-http-rpc.md)).

## Unresolved Questions

- [x] None blocking this change. Live mutation was not performed because the exercised onboarding hosts had no project open.

## Residual Risks

- [x] The native accept loop in [`HttpServer::serve`](http_server.cppm) handles one HTTP client at a time. A long-running RPC delays health checks and later requests to that instance; discovery retains a live PID as `unresponsive` rather than deleting its manifest.
- [x] Non-loopback host configuration in [`HttpServer::configure`](http_server.cppm) exposes the listener to the configured network. The bearer token is still required for RPC, and the API documentation restricts this to trusted networks.
- [x] The repository clang-tidy wrapper cannot analyze the MSVC module interface/consumer sources; native compilation and tests remain the available verification.

## Follow-Up Decision

- [x] No critical, high, or medium findings require remediation. No finding fixes are proposed.
