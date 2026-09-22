# Backend/Frontend Integration Execution Report

## Task Statement

Integrate the real backend with the VS Code frontend consistently with the existing mock backend. Generated function files must use stable address-derived names such as `FUN_140001150.cpp` and `FUN_140001150.h` instead of `function-<decimal>`. Every generated function source must include its own header and the headers of directly called functions. Function navigation must allow F12 from a generated call to open the callee implementation `.cpp`, while headers remain declaration/include files. Preserve source-map behavior, update affected frontend tests and documentation, and validate the result with focused backend checks and real-backend VS Code E2E tests.

Original user context included the Russian requirements: match mock naming and include behavior on the real backend, then fix F12 so it opens the callee implementation rather than only the header.

## Execution Timeline

- 2026-09-20 20:33 UTC: Investigated `BACKEND_FRONTEND_INTEGRATION_PLAN.md`, real backend source generation, mock backend naming, include generation, and frontend real-backend smoke coverage.
- 2026-09-20: Implemented stable `FUN_<ENTRY>` source paths, own/callee includes, source-map path matching, stale legacy-file cleanup, and generated header extraction fixes.
- 2026-09-20: Updated real-backend E2E path expectations and documented the generated-source contract.
- 2026-09-20: Fixed F12 navigation by adding function call entries to the real source map and resolving function entities to `.cpp` files.
- 2026-09-20: Added the real E2E F12 regression scenario and corrected its cursor/selection setup after diagnosing include-line matching and selection loss.
- 2026-09-22 13:22:49 UTC: Started this execution report and recorded the completed work, failures, and validation evidence.

## Implementation Details

- [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm)
  - Added stable address-derived `FUN_<ENTRY>` path helpers.
  - Changed generated function paths to `functions/FUN_<ENTRY>/FUN_<ENTRY>.cpp` and `.h`.
  - Added the function's own header and direct callee headers to generated `.cpp` files using relative include paths.
  - Added cleanup for obsolete generated `function-*` files.
  - Updated source-map and symbol-resolution matching to use generated paths rather than mutable entity IDs.
  - Added call-site function entries from decompiler markup and a rendered-body fallback when markup omits `funcname` nodes.
  - Preserved source navigation mappings after prepending include lines.
  - Improved generated header declaration extraction when the decompiler places blank lines before `{`.
- [`extension/src/generatedSource.ts`](../../binary-recode-vscode/extension/src/generatedSource.ts)
  - Resolves function entities to generated implementation `.cpp` files instead of headers.
  - Adds deterministic `FUN_<ENTRY>` token resolution through the generated source tree as a fallback independent of optional third-party C++ language servers.
- [`extension/src/extension.ts`](../../binary-recode-vscode/extension/src/extension.ts)
  - Continues to use the standard VS Code `DefinitionProvider` API for generated C/C++ documents, including include handling.
- [`e2e/real-backend-smoke.test.ts`](../../binary-recode-vscode/e2e/real-backend-smoke.test.ts)
  - Updated real function paths and line expectations.
  - Added an F12/Go to Definition regression that opens a callee `.cpp`, then verifies the existing native source mapping flow.
- [`runtime/rpc/README.md`](../runtime/rpc/README.md)
  - Documents stable function paths, include behavior, and call-site navigation identity.
- [`BACKEND_FRONTEND_INTEGRATION_PLAN.md`](../BACKEND_FRONTEND_INTEGRATION_PLAN.md)
  - Documents mock-compatible naming and include invariants.
- [`extension/README.md`](../../binary-recode-vscode/extension/README.md)
  - Clarifies that VS Code core does not provide a C++ language server and documents the standard DefinitionProvider plus backend source-tree resolution.

## Problems and Resolutions

- **Stale backend CMake cache:** The first `build.bat rpc` stopped before compilation because `CMakeCache.txt` referenced another checkout path. Reconfigured with the required `build.bat rpc --clean`; subsequent focused builds passed.
- **Stale mock E2E cache:** The first `pnpm test:e2e:real` failed during frontend preparation because `backend-mock/build/CMakeCache.txt` referenced another path. Refreshed it with `cmake --fresh -S backend-mock -B backend-mock/build -G Ninja -DCMAKE_BUILD_TYPE=Release` and reran the same E2E command.
- **F12 initially opened the header:** Real function entities were resolved to `function-header` files. Changed frontend resolution to prefer `function-source` and updated the E2E expectation.
- **Some calls had no F12 target:** Real source maps only relied on decompiler `funcname` markup. Added a rendered-body fallback for direct callee names and a frontend address-derived token fallback.
- **E2E selected an include instead of a call:** `getLineOfText('FUN_140001180')` matched the include path first. Restricted the lookup to `iVar1 = FUN_140001180`.
- **E2E lost source selection after returning from the callee:** Reopened the original source and explicitly restored focus and selection before checking native CMP mapping.
- **Backend compile error in fallback implementation:** The first fallback build used `(*callee)->` for an already dereferenced pointer. Corrected it to `callee->` and reran the backend build successfully.
- **Initial frontend package-manager check:** Early `pnpm` validation encountered a locked/stale `node_modules` removal error. After the E2E preparation refreshed dependencies, frontend typecheck and formatting checks passed.
- **C++ static-analysis limitation:** `tidy.bat rpc --check` completed but skipped MSVC module consumers because clang-tidy could not parse generated `.ifc` files. This is an environment/toolchain limitation, not a reported source failure.

## Validation

- `build.bat rpc --clean`: passed after the stale-cache recovery; used once because the preserved cache belonged to another checkout path.
- `build.bat rpc`: passed repeatedly after implementation changes; focused RPC build and registered RPC test completed with `100% tests passed`.
- `format.bat rpc`: passed and formatted the RPC module.
- `tidy.bat rpc --check`: completed with 0 processed files and 11 expected MSVC module-consumer skips due to `.ifc` parsing.
- `pnpm --filter ghidra-vscode typecheck`: passed.
- `pnpm exec prettier extension/src/generatedSource.ts e2e/real-backend-smoke.test.ts --check`: passed.
- `pnpm test:e2e:real`: final run passed with `2 passing` in approximately 4 minutes. The final artifact set is under [`test-artifacts/e2e/2026-09-20T22-47-54-477Z-42280`](../../binary-recode-vscode/test-artifacts/e2e/2026-09-20T22-47-54-477Z-42280).
- Manual framed-RPC checks verified generated `FUN_*` paths, own/callee includes, source-map call entries, symbol resolution, and removal of stale `function-*` files.
- `git diff --check`: passed for both backend and frontend worktrees.

## Performance and Process Reflection

- Total wall-clock duration of the implementation/debugging work was approximately 4 hours on 2026-09-20, including multiple real VS Code E2E runs; this report was finalized on 2026-09-22.
- Investigation and code reading took approximately 35 minutes; backend/frontend editing took approximately 55 minutes; focused builds and formatting took approximately 20 minutes; real E2E execution and waiting took approximately 15 minutes per run.
- The full real E2E command was run multiple times because each F12 regression exposed a separate test setup issue. This was intentionally retained as the final validation because the behavior depends on the real VS Code editor and backend process.
- Focused `rpc` builds were used instead of full-project builds because only `runtime/rpc` changed on the backend. Frontend validation used the extension typecheck and real E2E build pipeline.
- Time was lost to two stale CMake caches, one locked frontend dependency directory, and one compile retry caused by an incorrect pointer expression. No agent/worktree conflicts, rebases, or duplicated parallel implementation work occurred.
- A similar task would be faster with a repository-local clean-cache E2E setup command and a dedicated backend source-map test fixture that intentionally omits decompiler `funcname` markup.

## Final Outcome

- Completed stable mock-compatible function naming and include generation on the real backend.
- Completed source-map call identity and F12 navigation to callee implementation `.cpp` files.
- Preserved headers as declaration/include artifacts rather than F12 destinations.
- Added and passed real-backend E2E coverage for callee navigation.
- Remaining limitation: VS Code core does not provide C++ semantic navigation by itself; optional cpptools/clangd behavior is not required for generated `FUN_*` navigation and was not added as a dependency.
- Remaining validation limitation: clang-tidy could not analyze MSVC module consumers generated as `.ifc` files.
