# Execution Report: Decompiled Symbol Interaction

## Task Statement

Extend the frontend's read-only decompiled source view so users can edit semantic symbols in place. Pressing F2 or choosing `ReCode: Change Type` from the context menu on a function parameter type or return type must offer the existing type-editing workflow; this already works when invoked on a parameter name and for function prototypes/signatures. Pressing F2 or using the context menu on a function name must allow renaming both the current function and a callee, in `.h` and `.cpp` files. Add corresponding tests.

The user's stated goal is maximum interactivity: visible symbols should support renaming or assigning a type, and types themselves should be interactive, while editing source that is otherwise read-only.

## Execution Timeline

- 2026-09-23 20:51:14 UTC: Task began. Checked backend/frontend Git state, located the paired frontend checkout, and inspected recent execution reports for related parameter-type and type-picker behavior.
- 2026-09-23 21:05 UTC (approx.): Traced generated-source symbol resolution, existing F2/context-menu routes, native source-map generation, return-type mutation, and mock source rendering.
- 2026-09-23 21:11 UTC: Added native `.cpp`/`.h` return and parameter type-token mappings, function return signature mutation/recovery, frontend return-type symbol routing, mock source-map metadata, and initial RPC/model/E2E coverage.
- 2026-09-23 21:12 UTC: Formatted RPC using the repository wrapper with an explicit relative path. Initial builds exposed test declaration scope and signature recovery issues, which were corrected.
- 2026-09-23 21:27 UTC: Mock backend tests passed after closing a generated read-only source stream before subsequent mutations. Initial frontend typecheck and mock build passed.
- 2026-09-23 22:25 UTC (approx.): Full RPC integration passed after fixing source range mapping and test file-handle lifetime. E2E type and rename scenarios passed; two unrelated listing/clipboard checks remained failing.
- 2026-09-23 22:39 UTC: Tightened signature recovery to reject unknown return spellings without modifying the function, then reran the focused native integration case successfully.
- 2026-09-23 22:44 UTC: Added final native assertions that function-name mappings resolve in both generated `.cpp` and `.h`; the focused RPC test passed again.
- 2026-09-23 22:53 UTC: Verified all five review reports, retained pointers to prior review history at the clean baseline commits, checked final Git status/whitespace, and completed the execution report.

## Implementation Details

- Native source maps now mark return and parameter type ranges in both generated function implementation and prototype documents, with `editTarget`, current `typeId`, function owner, and parameter child ID metadata in [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm).
- Source mutation now handles `targetKind: "return-type"` for native functions through `AssignFunctionSignature`. When no signature was projected by analysis, it recovers the declaration signature so parameter edits preserve known return types; it recognizes `void` explicitly and rejects other unresolved return spellings without mutating the function.
- The frontend routes return-type edits to the owning function ID in [`../re-vscode/extension/src/extension.ts`](../../re-vscode/extension/src/extension.ts) and extends source-map contracts in [`../re-vscode/contracts/src/index.ts`](../../re-vscode/contracts/src/index.ts). Existing F2 and context-menu commands require no new command registrations.
- The mock backend mirrors editable return/parameter tokens and return-type mutations in [`../re-vscode/backend-mock/src/model.cpp`](../../re-vscode/backend-mock/src/model.cpp), with model assertions in [`../re-vscode/backend-mock/tests/model_test.cpp`](../../re-vscode/backend-mock/tests/model_test.cpp).
- Native tests cover return/parameter type mappings and mutation in [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm). VS Code E2E coverage exercises F2 on parameter/return types and function renaming through a call, a prototype, and a definition in [`../re-vscode/e2e/native.test.ts`](../../re-vscode/e2e/native.test.ts).

## Problems and Resolutions

- `scripts/setup_multi_workspace.bat` detected that the frontend already exists and that the workspace differs from its template. Its non-interactive replacement prompt received no valid choice, so it retained the existing workspace and reported the multi-workspace as ready. No workspace files were modified by that script.
- A PowerShell 5.1 timestamp command using unsupported `Get-Date -AsUTC` failed immediately; obtained the timestamp with `[DateTime]::UtcNow` instead.
- The first `format.bat rpc` invocation failed because PowerShell does not resolve the current-directory batch file without a path; rerunning through an explicit relative path succeeded. The mock checkout has no `.clang-format`; applying Google fallback reflowed existing `backend-mock` C++ lines in addition to the functional edits. This unrelated textual churn remains a process issue to assess during final diff review.
- Initial native RPC build exposed a test-scope error (`header_path` used before declaration); moved its declaration before the first header read and rebuilt.
- Initial full native RPC test run took 220.65 seconds and failed 3 tests while recovering function signatures. Recovery originally searched the first occurrence of a function name and did not account for calling-convention text. Changed it to identify the declaration via its first parameter list, match the declaration name before that list, strip trailing calling-convention text, recognize `void`, and fail closed for an unknown non-void return type.
- Mock `recode-mock-self-test` initially terminated with Windows exit `0xc0000409` during a mutation following the new return-type assertion. The test retained an open `ifstream` on the readonly generated source; closing that stream before further mutations resolved the crash. Both mock CTest tests then passed.
- A no-test RPC build initially failed on dereferencing a `DataTypeId` returned from `optional::value_or`; assigned the strong ID value directly and rebuilt successfully.
- Native integration tests initially failed with Windows access-denied errors when test streams remained open during generated-file replacement. Closed the custom-type and function-header streams before the next mutating RPC request; the focused test then passed.
- The first E2E reverse-selection helper placed the active cursor just outside the mapped token. Adjusted its cursor and shift-selection length so the active position stays within the token range; the two requested E2E scenarios passed.
- Existing context-menu assertions used stale labels/actions. Updated them to the observed `Go to Definition` label and corrected the unsupported `Show References` expectation to assert absence; the remaining menu tests passed.
- Full native E2E still has two unrelated failures: a virtualized listing item (`entry.239999`) times out, and a clipboard read runs while its document is not focused.

## Validation

- `git status --short --branch` before edits in both checkouts: clean (`main...origin/main`).
- `scripts/show_project_paths.bat`: backend and frontend paths resolved successfully.
- `pnpm build:contracts`: passed once. `pnpm build`: passed once for contracts, WebView, extension, and mock backend.
- `pnpm typecheck`: passed twice; contracts, WebView, and extension typechecks completed. `pnpm exec tsc -p e2e/tsconfig.json` also passed.
- `pnpm test:unit`: passed twice, 124/124 tests; the final recorded duration was 64.48 seconds.
- `pnpm build:backend`: passed four times. Existing aggregate-initializer warnings were reported; no new `return_type_id` warnings remain after explicit fixture initialization.
- `ctest --test-dir backend-mock/build --output-on-failure`: ran three times: two failed with exit `0xc0000409` before test stream lifetimes were fixed; the final run passed 2/2 in 0.53 seconds.
- RPC repository format wrapper completed successfully on each corrected invocation and formatted 13 RPC files. The first current-directory invocation failed immediately until an explicit relative path was used. Mock C++ was formatted with Google fallback (no mock-local `.clang-format`); using a wide line limit reduced but did not remove unrelated line reflow.
- `pnpm exec prettier --write`/`--check` passed for changed TypeScript. Formatting/check commands were repeated during E2E iteration.
- `cmd /c "build.bat rpc"`: first failed compiling a test due to temporary `header_path` scope; later full runs exposed signature and test-stream issues. The final full RPC run passed all 25 cases in 351.27 seconds.
- Focused native `DamageFunctionStructurePointerTypeImportsHeaderAndRegeneratesSource` passed after final recovery and function-name map assertions in 64.57 seconds; earlier focused reruns also passed in 62.60 and 62.71 seconds.
- `cmd /c "build.bat rpc --no-test"`: initially failed on strong-ID dereferencing, then passed twice after correction.
- `pnpm test:e2e --test-file native.test.js`: final run passed 8 tests and failed 2 unrelated virtualized-listing/clipboard checks. Both new rename/type interaction scenarios passed.
- `tidy` read-only check completed but analyzed 0 files and skipped all 13 RPC module consumers because clang-tidy cannot process these MSVC module interfaces in the current configuration.
- `git diff --check`: passed in both checkouts. Final statuses contain only intended source, task-report, and module-local review-report changes; no generated build artifacts are tracked.
- Created review reports at [`runtime/rpc/REVIEW_REPORT.md`](../runtime/rpc/REVIEW_REPORT.md), [`backend-mock/REVIEW_REPORT.md`](../../re-vscode/backend-mock/REVIEW_REPORT.md), [`contracts/REVIEW_REPORT.md`](../../re-vscode/contracts/REVIEW_REPORT.md), [`extension/REVIEW_REPORT.md`](../../re-vscode/extension/REVIEW_REPORT.md), and [`e2e/REVIEW_REPORT.md`](../../re-vscode/e2e/REVIEW_REPORT.md).

## Performance and Process Reflection

- Total wall-clock duration: approximately 2 hours 2 minutes 14 seconds (2026-09-23 20:51:14 to 22:53:28 UTC).
- Time estimates: investigation/context setup about 20 minutes; implementation and test development about 34 minutes; build/test execution and waiting about 38 minutes; retries, formatting correction, report work, and review about 30 minutes. Estimates are reconstructed from tool command durations and milestone timestamps.
- Expensive validation: `cmd /c "build.bat rpc"` ran four times: one test compile failure, two incomplete suite runs during recovery, and the final 25/25 pass (351.27 seconds). The filtered RPC regression ran seven times across iterations (three failed while mapping/Windows file handles were being fixed; final iterations passed, last duration 64.57 seconds). E2E ran five times, with a final 8/10 result; each run took roughly 3-4 minutes. Repeats were required to resolve real source-mapping and file-lock failures.
- Mock CTest ran three times (two failures, one 0.53-second pass); mock backend built four times. Frontend unit tests ran twice (124/124); typecheck ran twice; contract build ran once; full frontend build ran once; E2E TypeScript compilation ran several times and passed.
- Google fallback formatting reflowed roughly 1.4K lines across the mock C++ files, mostly textual rather than behavioral changes. No formatter configuration was present; a local config or range-limited formatting would have avoided much of this churn.
- Setup incurred one unsupported PowerShell 5.1 UTC option and one batch-file path-resolution retry. A non-interactive workspace setup prompt did not replace the existing workspace. Native test retries also uncovered two Windows file-handle lifetime issues, both resolved by closing streams before mutations.
- No parallel agents or worktree conflicts occurred. Independent frontend/native build and test processes were run concurrently where safe.
- Process improvements: establish formatting configuration before touching legacy C++, distinguish test-only file locks from runtime failures earlier, use focused test filters after the initial full pass, and use `[DateTime]::UtcNow` plus explicit relative batch paths in this PowerShell environment.

## Final Outcome

The requested parameter/return type interactions and function renaming are implemented and tested in native RPC, mock, unit, and E2E workflows. Full RPC tests passed 25/25 before final focused runs; the final focused test verifies source-mapped function names and parameter/return types in `.cpp`/`.h`. Frontend unit tests pass 124/124; both new E2E interaction tests pass. The E2E suite remains partially blocked by two unrelated listing/clipboard failures. Signature recovery for nested function-pointer and other unusual C declarators is not verified; unresolved non-void types fail closed without changing the function. Tidy did not inspect MSVC modules in this environment. Five module-local review reports were completed and found no critical/high/medium issues.
