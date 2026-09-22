# High P-Code Backend and Workspace Integration

## Task Statement

Implement and validate the backend side of a production-quality High P-Code visualizer for the Binary Recode frontend. The backend must expose the native decompiler's semantic high-level P-Code/SSA representation through `backend_service` RPC rather than only returning C text or a raw low-level P-Code listing. The response must preserve SSA Varnode identities, PcodeOp identities, explicit input/output data-flow, HighVariable relationships where available, storage/address metadata, instruction provenance, and readable operation/value labels. Add realistic backend/mock coverage and runtime RPC integration tests, including the real recursive function at entry `0x140001150`.

The work must be performed in the dedicated backend/frontend worktree pair created for this task. It must follow the repository's C++23 module, CMake, vcpkg, build-wrapper, documentation, and validation rules. After a later merge of `main`, resolve conflicts without discarding the current `main` source-map behavior. Ensure a plain `build.bat rpc` produces a deterministic backend artifact in the sibling backend checkout so the frontend development and E2E runners can discover it without requiring `BINARY_RECODE_BACKEND_PATH`. Keep that environment variable as an explicit exceptional override only.

The original user requirements also included the corresponding frontend visualizer, context-menu entry, interaction model, and tests. This report focuses on the backend/RPC/build and runner-facing work completed by this agent; the frontend graph implementation is referenced only where it affects the backend contract or executable discovery.

## Execution Timeline

- 2026-09-21 20:32 UTC: Created the isolated `high-pcode` backend/frontend worktree pair and began backend/decompiler/RPC investigation.
- 2026-09-21 20:35-20:45 UTC: Confirmed that native decompiler results already contained `high_pcode`, PcodeOp provenance, Varnode provenance, and instruction provenance, but the runtime projection discarded these fields and existing RPC exposed only C text/listing data.
- 2026-09-21 20:45-21:05 UTC: Extended the core decompilation projection and decompiler service transfer, then implemented the structured `highPcode/get` backend handler and semantic JSON projection.
- 2026-09-21 21:05-21:20 UTC: Added the frontend mock High P-Code fixture and cross-boundary contract validation. Initial backend/frontend focused checks passed.
- 2026-09-22 08:32 UTC: After `main` was merged into the branch, inspected `runtime/rpc/backend_service.cppm`, found a source-map merge conflict, and resolved it in favor of the marker-based implementation from `main` while preserving High P-Code dispatch/projection.
- 2026-09-22 08:40-09:20 UTC: Added runtime integration coverage for the exact `0x140001150` function, then extended the production process-frame test to create a project, run native analysis, and invoke `highPcode/get` through the actual backend executable.
- 2026-09-22 09:00-09:30 UTC: Diagnosed stale C++ module caches and notification frames without request IDs. A clean RPC build and ID-aware response selection resolved both issues; the runtime suite reached 19/19 passing tests.
- 2026-09-22 10:04-10:46 UTC: Investigated the continuing `Unknown method: highPcode/get` screenshot. The root cause was stale `%TEMP%\\recode-build-*` executable discovery, not the function or RPC implementation. Replaced temporary-directory scanning with workspace-local sibling discovery and published backend artifacts.
- 2026-09-22 10:17-10:35 UTC: Updated `build.bat` and CMake resource-path handling so `build.bat rpc` publishes `../binary-recode/build/ghidra-backend.exe` and runtime DLLs while keeping Sleigh resources addressable outside the temporary short-path build directory.
- 2026-09-22 10:35-10:46 UTC: Validated the workspace-local runner with a real backend readiness probe and a real E2E smoke run. Backend startup, project creation, native analysis, listing, generated source navigation, and related workflow steps executed successfully; two unrelated pre-existing type-editor assertions remained.
- 2026-09-22 10:47-11:00 UTC (estimated from command completion): Re-ran the final RPC build after publication/CMake changes; the suite again passed 19/19 and republished the backend artifact. The no-override readiness probe passed against that fresh artifact.
- 2026-09-22 13:06 UTC: Created and finalized this English execution report in the backend worktree.

## Implementation Details

- Added the semantic decompilation projection in [`core/domain/decompilation.cppm`](../core/domain/decompilation.cppm), including high-level P-Code text and `DecompilationPcodeOperationProvenance` records alongside existing Varnode/instruction provenance.
- Transferred native decompiler provenance in [`services/decompiler/decompiler_service.cppm`](../services/decompiler/decompiler_service.cppm) instead of allowing the data to disappear between the native decompiler and runtime facade.
- Added `highPcode/get` dispatch and response construction in [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm). The projection creates stable `op.<sequence>` and `vn.<create_index>` IDs, semantic operation categories, readable constants/registers/stack/memory/temporary labels, HighVariable fields, explicit `inputs`/`output`, value `uses`, address spaces, offsets, sizes, and instruction-to-operation reverse mappings.
- Added real-function integration coverage in [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm). The test locates the function by exact entry `0x140001150`, checks graph shape and referential integrity for operation/value/use/instruction IDs, checks malformed request errors, and verifies the production framed transport path.
- Updated [`build.bat`](../build.bat) to clear stale published RPC artifacts before RPC/all builds and publish the executable plus runtime DLLs into the stable backend checkout `build/` directory after successful compilation/tests.
- Updated [`runtime/project/CMakeLists.txt`](../runtime/project/CMakeLists.txt) and [`services/sleigh/CMakeLists.txt`](../services/sleigh/CMakeLists.txt) to use the original workspace source root for the embedded Sleigh specification path. This prevents a published executable from retaining an unusable temporary `SUBST` drive path.
- Updated frontend-facing discovery in [`binary-recode-vscode/extension/src/backendClient.ts`](../../binary-recode-vscode/extension/src/backendClient.ts), [`binary-recode-vscode/tools/launch-real-extension.mjs`](../../binary-recode-vscode/tools/launch-real-extension.mjs), and [`binary-recode-vscode/tools/run-real-e2e.mjs`](../../binary-recode-vscode/tools/run-real-e2e.mjs). Default discovery is limited to the current workspace's sibling `../binary-recode` checkout; temporary build caches are never scanned.
- Kept `BINARY_RECODE_BACKEND_PATH` as an explicit override. The E2E runner may pass its internally discovered source-workspace path to the temporary installed extension because the installed extension has no sibling checkout; this is runner plumbing and does not require user configuration.
- Added default-discovery regression coverage in [`binary-recode-vscode/extension/tests/sourceMapping.test.ts`](../../binary-recode-vscode/extension/tests/sourceMapping.test.ts) and removed the requirement for `BINARY_RECODE_BACKEND_PATH` from [`binary-recode-vscode/extension/tests/backend.real.integration.ts`](../../binary-recode-vscode/extension/tests/backend.real.integration.ts).
- Documented the stable artifact and discovery contract in [`binary-recode-vscode/BACKEND_INTEGRATION.md`](../../binary-recode-vscode/BACKEND_INTEGRATION.md).

## Problems and Resolutions

### Existing RPC did not expose High P-Code

- Symptom: the frontend could request decompiler C text and listing P-Code, but no structured high-level SSA graph existed at the RPC boundary.
- Root cause: the native decompiler already captured `high_pcode` and provenance, while `DecompilerService` and `BackendService` discarded those fields.
- Resolution: added core/service projection fields and the `highPcode/get` structured response.

### Merge conflict in `backend_service.cppm`

- Symptom: merging `main` produced conflict markers in the source-map range generation section.
- Root cause: the branch used fixed line-number source mappings while `main` had moved to marker-based type ranges.
- Resolution: retained the current marker-based `main` implementation and verified that High P-Code dispatch/projection remained present. No conflict markers remain.

### Stale C++ module cache

- Symptom: an incremental build reported missing `Decompilation::high_pcode` and `pcode_provenance` even though the source file contained them.
- Root cause: an old `recode.core` module interface was reused across short-path temporary build directories.
- Resolution: ran the prescribed clean RPC build and verified a complete rebuild before rerunning tests.

### Notification frames broke the process integration test

- Symptom: the test threw `invalid map<K,T> key` while locating responses after `analysis/start`.
- Root cause: analysis emitted JSON-RPC notifications without an `id`; the test assumed every frame had an integer `id`.
- Resolution: response selection now checks for an `id` field and ignores notifications, while still requiring responses for the expected request IDs.

### Frontend selected an old backend

- Symptom: the running extension displayed `Unknown method: highPcode/get` even after rebuilding a backend that passed direct RPC tests.
- Root cause: real launch scripts scanned all `%TEMP%\\recode-build-*` directories and could select an older executable from another build/worktree.
- Resolution: removed temporary-directory discovery, restricted default search to `../binary-recode`, and made `build.bat rpc` publish a deterministic backend executable in that checkout.

### Published executable resource path

- Symptom: the build system used a short `SUBST` drive for C++ module path limits, which could leave a published executable referencing a drive that no longer existed.
- Root cause: `SLEIGH_RUNTIME_SPECIFICATION_DIR` was derived directly from `CMAKE_SOURCE_DIR` during the short-path configure.
- Resolution: preserve the original source root in `RECODE_SOURCE_ROOT`, use it for the compile definition, and copy runtime DLLs beside the published executable.

### Remaining E2E failures

- The real E2E runner successfully started the workspace-local backend and completed the backend-heavy workflow. Two existing type-editor scenarios still failed with `Line number -1 does not exist` and `Timed out waiting for WebView pointer typedef regeneration`. These are outside backend discovery/High P-Code RPC scope and were not changed.

## Validation

- `cmd /c build.bat rpc --clean --no-test`: passed after merge; confirmed a clean C++23 backend build.
- `cmd /c build.bat rpc`: passed; runtime RPC target and tests completed with `19/19` tests passing. The final run took approximately 265 seconds for CTest and published `build/ghidra-backend.exe`.
- `pnpm --filter ghidra-vscode test`: passed; default sibling backend path regression test passed.
- `pnpm --filter ghidra-vscode test:integration:real`: passed without `BINARY_RECODE_BACKEND_PATH`; readiness reported `ghidra-cpp23/1.0`.
- `pnpm typecheck`: passed for contracts, webview, and extension.
- `pnpm format:check`: passed after formatting the resolver/runner files.
- `node tools/run-real-e2e.mjs --test-file real-backend-smoke.test.js`: backend startup and the real workflow passed through project creation, native analysis, search, listing, generated source, and navigation. The scenario reported one passing test and two unrelated existing type-editor failures.
- `pnpm build`: passed for contracts, webview, extension, and mock backend; Vite emitted the existing large-chunk warning.
- Targeted ESLint on changed runner files reported only pre-existing issues in the touched legacy integration/E2E files: three existing smoke-test unused-variable issues and one existing `no-unsafe-finally` issue. No new resolver-specific lint error was introduced.
- `cmd /c tidy.bat rpc --check` was attempted earlier in the task family and could not run because the wrapper expected `build/compile_commands.json` while the short-path build placed compilation data in a temporary directory. This remains a tooling limitation, not a code diagnostic.
- `git diff --check` passed for the final backend/frontend source changes; no merge conflict markers remain.

## Performance and Process Reflection

- Approximate wall-clock span of the implementation/debugging task family: 2026-09-21 20:32 UTC to 2026-09-22 10:47 UTC, about 14 hours 15 minutes elapsed with substantial idle/tool wait periods. The report-writing task began at 2026-09-22 13:06:54 UTC.
- Estimated active investigation and editing time: 3.5-4 hours. Investigation focused on existing decompiler provenance, RPC dispatch, build wrapper behavior, and runner path resolution before edits were made.
- Estimated build/test wait time: 35-45 minutes. The longest single validation was the final `build.bat rpc` test run at approximately 265 seconds; the full real E2E smoke run took about 8 minutes including VS Code/ChromeDriver setup and execution.
- `build.bat rpc --no-test` was run multiple times because the merge exposed stale module-cache behavior and later because build publication/CMake resource-path changes required recompilation. The clean build was intentionally reserved for the module-cache issue; subsequent checks used focused RPC builds where possible.
- Runtime RPC integration tests were run after the initial implementation, after conflict resolution, after notification-frame fixes, and in the final full suite. The final count was 19/19 passing.
- Frontend resolver/readiness checks were run repeatedly while correcting root ordering and packaged-extension fallback behavior. This was necessary because source extension paths and temporary installed extension paths have different sibling ancestry.
- One merge conflict was encountered in `backend_service.cppm`; it was resolved directly without rebase or worktree duplication. No parallel-agent file conflict was observed.
- The first E2E attempt failed quickly because the temporary installed extension could not see the source sibling backend. The runner was then changed to pass its workspace-local discovery result internally. A second E2E run confirmed the fix before exposing unrelated type-editor failures.
- A faster equivalent workflow would have added the stable backend publication contract before the first frontend E2E run and used a single focused smoke script through `package.json` instead of downloading/running the complete real suite during discovery debugging.

## Final Outcome

- Completed the backend High P-Code/SSA RPC projection and verified it on the real `0x140001150` function.
- Resolved the post-merge backend conflict while preserving current `main` source-map behavior.
- Added direct, framed transport, malformed-request, and real-function integration coverage.
- Made `build.bat rpc` publish a stable workspace-local backend executable and runtime DLLs.
- Made extension readiness and E2E runners discover the backend from `../binary-recode` without requiring user-supplied `BINARY_RECODE_BACKEND_PATH`.
- Confirmed that the original `Unknown method: highPcode/get` symptom came from stale executable selection and is eliminated by the new workspace-local discovery path.
- Intentionally did not modify the unrelated type-editor E2E failures (`Line number -1` and pointer typedef regeneration timeout).
- Remaining operational requirement: after pulling these changes, run `build.bat rpc` in the sibling backend checkout and restart the real extension so it starts the newly published executable.
