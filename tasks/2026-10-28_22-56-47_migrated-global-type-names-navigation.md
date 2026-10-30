# Migrated Global Type Names and Navigation

## Task Statement

Fix generated global declarations in migrated projects so they use meaningful C++ data-type names instead of leaking identities such as ghidra.type.18446744073709551615. Make F12 navigation from a type reference in recode/globals/default.h find and open the generated type definition, including the screenshot example __crt_lc_time_data. Preserve correct pointer, array, and namespace spelling where applicable, and add focused regression coverage.

The user attached a screenshot of recode/globals/default.h. It shows multiple declarations rendered with ghidra.type.18446744073709551615* and shows F12 on __crt_lc_time_data reporting “No definition found for '__crt_lc_time_data'”.

## Execution Timeline

- **2026-10-28 22:56:47 UTC** - Started the task report and traced the displayed global type spelling and F12 behavior.
- **2026-10-28 23:08-23:12 UTC (approx.)** - Confirmed Ghidra defines NULL_DATATYPE_ID as signed -1. The archive preserves it through unsigned integer fields, yielding 18446744073709551615. Traced global F12 through source-map resolution and found that the editor needed to identify the selected global declaration and its concrete type header.
- **2026-10-28 23:12 UTC (approx.)** - Chose a bounded selected-global path: retain the editable outer type identity, return the terminal definition type and its SQLite-indexed header path, and let the editor supply the selected line rather than mapping the whole globals header.
- **2026-10-28 23:45-2026-10-29 00:00 UTC (approx.)** - Completed the selected-global fallback, corrected source-map line indexing, extended regression assertions, ran focused checks, and launched the integrated ready session.
- **2026-10-29 00:00 UTC** - Finalized this report. Total elapsed wall time from task start was approximately 63 minutes 34 seconds.

## Implementation Details

- In [gzf_entity_extractor.cppm](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm), normalize Ghidra's signed -1 datatype sentinel to canonical type.void in both the complete-catalog identity path and the fallback identity path.
- In [type_rendering.cppm](../runtime/rpc/service/source/type_rendering.cppm), render a legacy persisted sentinel as void_t when no corresponding descriptor exists. Pointer and declaration rendering therefore preserve their pointer shape while removing the invalid pseudo-type name.
- In [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm), selected global type mappings now return the outer editable type ID plus the terminal definition type ID and its indexed type-header path. When the canonical project symbol table does not contain an artifact-only generated global, lookup falls back to the retained bounded generated-global inventory and then the bounded artifact LRU.
- Selected global mapping accepts a zero-based line and one bounded declaration line. It resolves only the selected declaration and one indexed type-file membership; it does not scan preceding globals during the normal editor path. The fallback stable-marker scan remains for callers that do not provide a cursor hint or when the line is stale.
- In [resolution.cppm](../runtime/rpc/service/source/resolution.cppm), source/resolveSymbol forwards the selected global identity and line hint to source/map. Source ranges and editor positions now consistently use zero-based lines.
- In [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts), F12 on a global type token supplies the nearby stable global marker and current declaration line. The frontend follows the returned type-file path directly and asks the backend to materialize that single indexed header if it is deferred.
- Updated [contracts/src/index.ts](../../re-vscode/contracts/src/index.ts) and [API.md](../runtime/rpc/API.md) for the optional cursor hint and definition type fields.
- Added focused assertions in [type_rendering_tests.cppm](../runtime/rpc/tests/unit/type_rendering_tests.cppm), [backend_service_source_mutation_tests.cppm](../runtime/rpc/tests/integration/backend_service_source_mutation_tests.cppm), and the GZF import integration case in [backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm).

## Problems and Resolutions

- The null datatype sentinel was being treated as an ordinary missing type after conversion to unsigned. The importer now normalizes it before synthesizing a Ghidra identity, and the renderer also supports old persisted references.
- Some generated globals are present in the retained generated-global snapshot but have no direct SQLite symbol row. Selected mapping originally rejected these. It now checks the retained snapshot before the bounded function-artifact LRU.
- The first selected-map test exposed a one-line offset: the request was zero-based while the backend converted it to one-based. Both selected and full global source mappings now use zero-based positions.
- An integration-test extension initially ran after background source-tree publication had started. Concurrent publication could replace globals/default.h and produced an access-denied error. The selected-global assertions were moved before the background source-tree request, and the test closes its input stream before later writes.
- A focused build initially hit a transient MSVC “Permission denied” on an unrelated test object. A retry progressed. A later build was blocked because the integrated ready session held the backend executable and DLL open; the exact backend and Extension Development Host started by this task were stopped, the focused tests ran, and the ready session was relaunched successfully.
- The first build command used the wrong relative path (..\\build.bat from runtime/rpc) and failed immediately; subsequent builds used ..\\..\\build.bat. Two read-only source inspection commands also failed immediately because PowerShell does not provide head and because backend paths were queried from the frontend checkout. Both queries were rerun from the proper shell/root.
- CMake reported analyzer module BMI-location disagreements during reconfiguration, but the focused build continued. Switching between the VS 2026 developer prompt used by build.bat and the VS 2022 compiler selected by the frontend build caused two broad 334/437-step rebuilds.
- The targeted GZF import integration case executed the new assertions successfully: the canonical type catalog had no sentinel identity and globals/default.h had no leaked sentinel spelling. The test later failed at an existing generated-C report comparison for FUN_140001020.md, where its expected function name was absent. That later assertion is outside this task and was not changed. Since the test case exits unsuccessfully, it is recorded as a failed broader focused check, not as a passing test.

## Validation

- Passed: pnpm typecheck in the frontend checkout, once. It completed within the first 30-second command wait while the backend build continued.
- Passed: ..\..\build.bat rpc --test --gtest_filter=RuntimeRpcTypeRendering.RendersGhidraNullDatatypeSentinelAsVoid:BackendServiceIntegrationTest.GlobalTypeOverlaySkipsFullListingMaterialization. The selected GoogleTest cases passed, and all three selected CTest executables passed.
- Passed again after the final source changes with the same focused command: 3/3 CTest executables passed; the RPC test executable ran only the two named GoogleTest cases.
- Partially passed: a focused run also selected BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive. The new sentinel assertions in that test passed before a later unrelated generated-C report assertion failed for FUN_140001020.md. The other two GoogleTest cases passed.
- Passed: git diff --check in both backend and frontend checkouts. The only final status message was a Git line-ending normalization warning for the edited C++ test file.
- Passed: pnpm run dev:extension:real:ready launched successfully twice. The first session was stopped by this task to release its backend binary for the focused test build; the final launch completed and remains available in VS Code.
- No full backend test suite or E2E suite was run. Focused RPC checks were used as requested; no manual F12 click-through was performed in a migrated GZF window.

## Performance and Process Reflection

- Total wall-clock duration: approximately 63 minutes 34 seconds, from 2026-10-28 22:56:47 UTC to 2026-10-29 00:00:21 UTC.
- Estimated time allocation: about 42 minutes investigating and editing, and about 21 minutes building, testing, and waiting for integrated launches. The estimates are derived from command elapsed times and the task start/final timestamps.
- Ran the focused backend build/test command 10 times, plus one initial invocation with an incorrect relative build.bat path that failed immediately. The focused runs included several test-driven retries; the final two runs passed.
- The first two backend build/test runs took approximately 3 minutes and 90 seconds. Subsequent focused attempts took approximately 29, 62, 137, 145, 29, 1, 213, and 18 seconds. These include compile time and, where applicable, CTest runtime.
- Ran frontend typecheck once. Ran pnpm run dev:extension:real:ready twice; each invocation rebuilt the backend, taking approximately 165 and 141 seconds. The compiler mismatch between the backend test wrapper and frontend launcher accounted for most avoidable waiting.
- No parallel agents or worktree conflicts occurred. Backend and frontend typecheck were run in parallel once; the typecheck completed while the backend build continued.
- A consistent MSVC/CMake toolchain between focused backend tests and the frontend launcher would avoid repeated full rebuilds on similar work. Keeping selected-global tests before asynchronous source-tree generation also avoids test-only file publication races.

## Final Outcome

The importer no longer creates the unsigned Ghidra null-type pseudo-identity, legacy references render as void_t, and global type F12 resolution now follows a selected declaration to its indexed type header without building a project-wide map. The focused rendering and source-resolution tests pass, frontend typecheck passes, and the integrated ready frontend is running.

The GZF import integration test’s new sentinel assertions passed, but that test later fails on an existing generated-C report comparison for FUN_140001020.md. Full backend and E2E suites were intentionally not run. A manual F12 check in a freshly migrated GZF VS Code window remains follow-up validation.

