# Edit Function Prototypes

## Task Statement

Implement function prototype editing for real analyzed/decompiled functions, not only reusable data types. Users must be able to add, remove, and edit parameters; change the return type and calling convention; and apply an existing prototype either from `types/xxx.h` or another function. Prototypes should remain implicit by default in the type listing, but be editable on the functions where they are applied. Add an `Edit Prototype` context-menu item when right-clicking a function header and open the existing type/signature editor for that function. Reuse the existing `FunctionSignature` functionality at the core level rather than duplicating signature logic. Work in a separate paired backend/frontend worktree.

The attached screenshot shows a decompiled function whose local variable `in_register_00000080` appears to represent a missing third parameter (`param_3`). The user notes that analyzer output can be incomplete and expects to correct the real function prototype manually.

## Execution Timeline

- 2026-09-25 13:33:52 UTC: Began task; inspected paired-worktree scripts and current backend status.
- 2026-09-25 13:34 UTC: Created paired worktree `C:\RE\wt\prototype-editor` using `scripts/create_agent_worktree.bat`; began tracing existing type and function editing flows.
- About 8 minutes after start: Confirmed ordinary functions already use core `FunctionSignature` and `AssignFunctionSignature`, while the editor/RPC path exposed only signature data types; added an ordinary-function prototype RPC and reused the existing signature form.
- About 20 minutes after start: Added function-header context-menu routing, type/function prototype selection, core event persistence for extended signature fields, and focused UI/RPC tests.
- About 45 minutes after start: Completed frontend type/lint checks. The first RPC suite compiled but exposed a Windows generated-header replacement failure; adjusted file permission handling and started a post-fix RPC suite.
- About 55 minutes after start: The RPC suite passed all 27 tests after correcting generated-file write permissions and restoring the shared integration fixture state. Added the native VS Code editor context-menu path for the header shown in the screenshot, plus the RPC API reference; the final all-target build/test pass is underway.
- About 65 minutes after start: The all-target CTest run passed 56/56 tests (RPC test 379.60 seconds), but Ninja could not relink the RPC test executable twice with `LNK1168`; a serialized focused RPC build has since compiled and linked the current backend/test sources and is rerunning the latest RPC suite.
- Final validation: the serialized latest RPC build linked successfully and passed all 27 RPC tests in 334.52 seconds; focused shared-editor tests and the complete 139-test webview suite also passed. Ran both mandated read-only clang-tidy wrappers; they completed with all module consumers skipped by the current MSVC `.ifc` limitation.

## Implementation Details

- Reused the existing core `FunctionSignature` and `AssignFunctionSignature` command rather than adding a second function-signature implementation. Added `function/prototype/set`; `function/get` now returns the recoverable canonical prototype for the shared editor.
- Added canonical event fields for compiler-spec identity, parameter comments/indirection/storage pieces, return storage, inline hint, and this-call state. Projection replay restores these fields; edits retain compatible existing ABI storage when the calling convention and type still match.
- Added a function-prototype editor view to the existing type-editor panel. It reuses `SignatureEditor` and `materializeFunctionSignature`, and can load a template from an explicit function-signature type or another function. Ordinary edits remain attached to the function and do not create a type-list entry.
- Added `Edit Prototype` to function-header context menus and routed it through the extension-host panel manager. Added contract validation and write-operation notifications.
- Added a native `editor/context` `Edit Prototype` command for the generated function declaration itself. Function source-map entries mark the declaration as `editTarget: prototype`, allowing the editor context key to enable the command only on a function header.
- Updated module/API documentation in [`core/domain/README.md`](../core/domain/README.md), [`core/events/README.md`](../core/events/README.md), [`runtime/projections/README.md`](../runtime/projections/README.md), [`runtime/project/README.md`](../runtime/project/README.md), [`runtime/rpc/README.md`](../runtime/rpc/README.md), and frontend [`BACKEND_INTEGRATION.md`](../../re-vscode/BACKEND_INTEGRATION.md).
- Added the missing [`runtime/rpc/API.md`](../runtime/rpc/API.md) prototype method reference, linked it from the RPC module README, and documented the source-map context target.
- Work is isolated to paired worktree `C:\RE\wt\prototype-editor`.

## Problems and Resolutions

- The original checkout contains unrelated staged and unstaged changes. To avoid disturbing them, created the requested isolated paired worktree from the current committed branch state; those uncommitted changes are not part of this task worktree.
- Initial frontend typecheck found the new function metadata prototype lacked a matching webview response validator; added the validator and reran typecheck successfully.
- Initial UI test data omitted the `uint32_t` type used by the existing parameter-add control and expected the pre-add type after deletion; corrected the fixture and expected the retained newly added parameter. The focused UI suite then passed.
- Initial RPC test compilation rejected a nested JSON array initializer; factored parameters into a named `JsonValue::Array` and rebuilt successfully.
- The first full RPC suite ran for 439.79 seconds and passed 26/27 tests. The new prototype test exposed `Access is denied` when replacing an existing readonly generated function header. Closing the test stream and removing the restoration write did not resolve it, so the issue was in the production permission helper, not a test-only lock. Changed `make_generated_writable`/`make_generated_readonly` to use explicit `perm_options::add`/`remove`.
- The next full RPC run took 312.99 seconds: the prototype mutation passed, but it left the shared suite fixture changed and caused the following legacy damage-function test to fail. Updated the prototype test to restore the original signature after closing its generated-header stream. The subsequent RPC run passed all 27 tests in 355.64 seconds.
- The full `build.bat all` CTest phase passed 56/56 tests, including core/domain and analyzer integration coverage, but its Ninja build phase logged two `LNK1168` failures while attempting to relink `recode_runtime_rpc_tests.exe`. The wrapper proceeded with CTest and reported success despite the failed link, so that run did not validate the newly added source-map assertion. A subsequent serialized `build.bat rpc` successfully compiled and linked the updated backend and RPC test object; the final CTest rerun passed 27/27.
- First ESLint run found a no-longer-used local assignment after extracting shared signature materialization and one import-order issue; removed the assignment, reordered imports, and reran ESLint successfully.

## Validation

- Worktree creation: `scripts/create_agent_worktree.bat prototype-editor` completed successfully for backend and frontend.
- `pnpm install --offline --frozen-lockfile`: passed once (26.6 seconds; worktree dependencies were absent, packages were available in the local pnpm store).
- `pnpm typecheck` and focused extension `typecheck`: seven invocations across contract/UI iterations. Initial failures caught the missing prototype response validator and a stale contracts build after adding the `prototype` edit target; rebuilding contracts resolved the latter, and the final full typecheck passed.
- Focused Vitest for `functionPrototypeEditor.test.tsx` and `codeDataListing.test.tsx`: final run passed, 26 tests total in 27.21 seconds. The test verifies type-template import, parameter add/remove/edit/save, alternate-function import, and function-header menu routing.
- `pnpm --filter recode-vscode test`: passed twice, 8 tests per run, including prototype protocol routing and operation notification coverage.
- Focused ESLint: first run found two issues; second run passed.
- `build.bat rpc`: configured and compiled the backend/test target. The initial full CTest run took 439.79 seconds, with 26 existing tests passing and the new test failing on readonly generated-source replacement. `build.bat rpc --no-test` passed twice before the permission fix and once after it. Two focused attempts before the permission fix failed in the same header publication path; subsequent RPC runs passed after the permission fix and fixture restoration.
- `format.bat core`, `format.bat runtime`, and `format.bat rpc` were run. Broad formatting touched two unrelated formatting-only files; their original text was restored, and they are not intended changes.
- Frontend production checks: `pnpm build:webview` passed (Vite reported the existing >500 kB chunk-size advisory); `pnpm build:extension` passed after the final contract/menu changes.
- Latest completed `build.bat rpc` before the final source-map target: 27/27 tests passed in 355.85 seconds.
- `build.bat all`: CTest passed 56/56 (the RPC suite took 379.60 seconds), but Ninja failed twice with LNK1168 while relinking the already-existing RPC test executable. A later serialized focused RPC build compiled and linked the updated source-map test and its final suite passed 27/27 in 334.52 seconds.
- `pnpm --filter @recode/webview test -- --coverage=false --pool=forks --maxWorkers=2 --minWorkers=1` failed immediately (<1 second) because the script already supplies those options, creating duplicate `--coverage` values. Reran the package default command successfully: 139/139 tests across 20 files in 87.12 seconds.
- Final focused editor regression run `pnpm --filter @recode/webview exec vitest run tests/dataTypeEditor.test.tsx tests/functionPrototypeEditor.test.tsx --coverage=false --pool=forks --maxWorkers=1 --minWorkers=1`: 20/20 tests passed in 2.78 seconds. `codeDataListing.test.tsx` and function prototype tests also passed in the 26-test focused run.
- `tidy.bat core --check` and `tidy.bat runtime --check` exited successfully, but clang-tidy processed 0 files and skipped 144/103 module consumers respectively because this MSVC toolchain's `.ifc` module format is unsupported by clang-tidy. This is a tooling limitation, not a clean analysis of modified module consumers.
- `pnpm exec prettier --check` passed for all changed frontend files and `runtime/rpc/API.md`. Final `git diff --check` passed for both repositories. `core/contracts/bsim.cppm` and `core/events/symbol_events.cppm` show status-only line-ending refresh after broad formatting but have no normalized content diff and are absent from `git diff --stat`.

## Performance and Process Reflection

- Total wall-clock duration is approximately 90 minutes (estimate from the user-provided 13:33:52 UTC start and tool/test chronology; no wall-clock timer was running).
- Setup/worktree creation took about 2 minutes; initial architecture investigation about 10-15 minutes; implementation/integration about 30 minutes; builds/tests/static checks and waiting about 40 minutes. Edit-vs-investigation time was not independently measured.
- Frontend dependency installation took 26.6 seconds. The full webview suite took 87.12 seconds, the final focused shared-editor tests 2.78 seconds, and the earlier focused listing/editor run 27.21 seconds. Extension tests took about 1 second per run; typechecks and ESLint completed in several seconds per invocation after corrective runs.
- RPC CTest runs took 439.79, 312.99, 355.85, 379.60 (within the all-target suite), and 334.52 seconds for the final focused run. The first two exposed a production readonly replacement bug and then test-fixture leakage, both corrected before passing runs. The all-target CTest run passed 56/56 but its build phase hit two transient `LNK1168` relink failures; a serialized focused RPC build then linked the latest source-map test and passed 27/27.
- Full webview unit tests ran once successfully (139 tests, 87.12 seconds); the focused shared-editor tests ran after the final return-type assertion (20 tests, 2.78 seconds). Extension tests ran twice successfully (8 tests per run). Frontend typecheck and extension build were repeated after contract/context-menu changes; both passed.
- Clang-tidy was invoked once per affected C++ area and completed without diagnostics, but analyzed no files because all module consumers were skipped. A future toolchain/configuration that emits a clang-tidy-compatible module database is needed for meaningful static analysis here.
- No parallel-agent or worktree conflicts occurred. The first implementation pass had a malformed test JSON initializer; frontend validators/fixtures and the generated-file readonly behavior required focused correction.
- Using the custom paired-worktree script isolated both repositories as required. A faster repeat would start with an existing preserved C++ build directory or prepare the focused CTest target before running the full RPC suite.

## Final Outcome

Implementation is complete. The latest focused RPC suite passed 27/27 with the source-map assertion; the all-target CTest phase passed 56/56, and frontend build/tests and formatting checks passed. Clang-tidy remains an explicit validation limitation because no C++ module consumer could be analyzed. Native VS Code GUI behavior was not manually exercised. No requirements have been intentionally omitted.
