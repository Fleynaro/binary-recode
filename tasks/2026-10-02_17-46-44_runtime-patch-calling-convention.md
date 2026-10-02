# Runtime Patch Calling Convention Generation

## Task Statement

Fix runtime-patch compilation for `FUN_1400011B0` by correcting generated function declarations that emit `default` as a calling-convention token. When the convention is unknown, generated prototypes must omit it; do not substitute `default`. Preserve the intended x64 ABI behavior without adding an unsupported convention marker. The caller in `build/FUN_1400011B0.cpp` includes `functions/FUN_140001180/FUN_140001180.h` to use `decltype(&FUN_140001180)` and calls the function through `function<decltype(&FUN_140001180)>(0x1180ULL)`. The generated function header must compile, while ordinary read-only `functions/**/*.cpp` implementation files must remain excluded from the runtime-patch DLL; only function headers and `build/*.cpp` files should participate in the patch build. Reproduce and fix the compile failure, validate using the integration executable `services/analyzers/tests/data/test_analyzers_integration.exe` where these functions are defined, add relevant tests, and do not run frontend E2E tests.

The user attached two screenshots. The first shows the runtime-patch task compiling `build/FUN_1400011B0.cpp`, with MSVC errors originating from `functions/FUN_140001180/FUN_140001180.h` and cascading errors in the patch source. The second shows the generated header declaration `int4 default FUN_140001180(int4 param_1);`, with `default` highlighted as invalid. The first screenshot also shows the intended caller expression `function<decltype(&FUN_140001180)>(0x1180ULL)(param_1 + -1)` and the include of the read-only function header.

The attached build log reports MSVC error C2321 (`'default' is a keyword, and cannot be used in this context`), followed by syntax errors C2146/C4430/C2377/C2059 in the same prototype and cascading errors in `FUN_1400011B0.cpp`. It confirms that the patch project was compiling `build/FUN_1400011B0.cpp` when it included the generated `FUN_140001180.h`.

## Execution Timeline

- 2026-10-02 17:46:44 UTC: Began the task in the existing paired runtime-patch worktrees and created this report before implementation.
- 2026-10-02 17:47–17:56 UTC (approx.): Inspected the attached MSVC diagnostics, traced generated function-header publication through `GeneratedSourceTreeService` and `GeneratedSourceTextBuilder`, and confirmed the runtime-patch CMake source glob includes only `functions/*/build/*.cpp`.
- 2026-10-02 17:56–18:00 UTC (approx.): Updated canonical header rendering, the real-fixture RPC integration case, the frontend CMake compile regression, and generated-source module documentation.
- 2026-10-02 18:00 UTC (approx.): Ran `format.bat rpc` and Prettier on the changed frontend test.
- 2026-10-02 18:00–18:02 UTC (approx.): Ran the focused RPC build/test against the analyzer integration executable; all three selected CTest targets passed, including the filtered RPC regression.
- 2026-10-02 18:02 UTC: Compiled a runtime-patch DLL using the caller/callee regression fixture; the test also verified that a read-only `.cpp` containing `#error` was excluded.
- 2026-10-02 18:02–18:04 UTC: Passed the runtime-patch transform unit tests, extension typecheck, RPC clang-tidy check, and Prettier check.
- 2026-10-02 18:04–18:12 UTC: Ran the full RPC build and CTest suite. The RPC integration executable took 351.04 seconds; all three registered RPC/patch SDK tests passed.
- 2026-10-02 18:12 UTC: Strengthened the RPC assertion to compare the complete expected callee declaration, then rebuilt and reran the focused backend integration test; all three CTest targets passed again in 24.86 seconds.
- 2026-10-02 18:18–18:22 UTC: Checked the real-ready launcher configuration and confirmed its ready workspace uses the same analyzer fixture already exercised by the RPC integration test. Reviewed final diffs and confirmed only the intended backend, frontend test, documentation, and task-report files changed.

## Implementation Details

- [`runtime/rpc/service/source/text_builder.cppm`](../runtime/rpc/service/source/text_builder.cppm) now removes the literal `default` marker from the copied function declaration when it renders a canonical C++ header. The decompiler's internal convention metadata still determines the ABI; the generated C++ declaration relies on the platform's implicit x64 ABI when no named convention is known. Named conventions remain unchanged.
- [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm) extends the real analyzer-fixture test for caller `FUN_1400011B0` and callee `FUN_140001180`. It verifies stable root-relative includes and confirms the generated callee header declares `FUN_140001180(int4 param_1)` without `default`.
- [`extension/tests/runtimePatchProjectBuild.test.ts`](../../re-vscode/extension/tests/runtimePatchProjectBuild.test.ts) now builds an editable caller that includes a separate read-only callee header and invokes it through `function<decltype(&FUN_140001180)>(0x1180ULL)`. A canonical read-only callee `.cpp` intentionally contains `#error`; successful DLL creation proves the CMake source selection excludes it.
- [`runtime/rpc/service/source/README.md`](../runtime/rpc/service/source/README.md) describes the new header-rendering contract. The C++ module also gained its required purpose comment, and the new helper documents its parameter, result, and preservation invariant.

## Problems and Resolutions

- The compile failure came from treating the decompiler's `default` convention label as C++ syntax. The canonical header was built by copying the declaration from decompiler output, so fixing only the editable runtime-patch copy would leave read-only callee headers invalid. Header rendering now omits this metadata marker at its source.
- An initial broad `rg` command used a malformed regular expression, and a later search used PowerShell wildcard paths that `rg` could not resolve. A read attempted from the frontend worktree also referenced a backend-only path. These were command/context mistakes, produced no file changes, and were replaced with targeted searches in the correct checkout.
- `tidy.bat rpc --check` skipped C++ module consumers because the wrapper cannot parse MSVC `.ifc` module artifacts; it still processed the two applicable translation units successfully. No code or test failure remains.

## Validation

- `cmd /c format.bat rpc`: passed; formatted the RPC directory's 84 C++ files. Final backend diff remained limited to the intended source, test, and README.
- `pnpm exec prettier extension/tests/runtimePatchProjectBuild.test.ts --write`: passed; `pnpm exec prettier extension/tests/runtimePatchProjectBuild.test.ts --check` also passed.
- `cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GeneratedCallerAndCalleeHeadersOmitUnknownCallingConvention`: passed twice. Each CTest run covered the RPC integration executable plus both patch SDK test targets; 3/3 passed, with 25.11 and 24.86 seconds total CTest time. The RPC target used `services/analyzers/tests/data/test_analyzers_integration.exe` as its real fixture.
- `pnpm --filter recode-vscode exec tsx --test tests/runtimePatchProjectBuild.test.ts`: passed 1/1. CMake completed the runtime-patch workflow and produced `ReCodePatch.dll` in 14.08 seconds; the DLL build itself took 13.90 seconds.
- `pnpm --filter recode-vscode exec tsx --test tests/runtimePatchTransform.test.ts`: passed 8/8 in 0.33 seconds.
- `pnpm --filter recode-vscode typecheck`: passed in 2.26 seconds.
- `cmd /c tidy.bat rpc --check`: passed; 2 non-module translation units processed, 82 module consumers skipped by the wrapper's MSVC IFC limitation.
- `cmd /c build.bat rpc --test`: passed the full RPC/patch SDK suite, 3/3 CTest targets. The RPC integration executable took 351.04 seconds and total CTest time was 351.24 seconds.
- `git diff --check`: passed in both worktrees. No frontend E2E tests or separate GUI Extension Host session were run; the real analyzer executable was loaded by the backend RPC integration fixture.

## Performance and Process Reflection

The task took approximately 35 minutes 56 seconds from the report's 17:46:44 UTC start to the final review at 18:22:40 UTC. Estimated active time was about 14 minutes investigating source generation and fixture behavior, 4 minutes editing and reviewing, and 8 minutes running formatting, typechecking, and short tests; about 7 minutes 25 seconds were spent in measured CTest execution, with additional setup and build waits. These estimates use the recorded task timestamps and command durations.

The focused backend build/test command was run twice; its CTest phases took 25.11 and 24.86 seconds. The frontend CMake DLL test was run once (14.08 seconds total, 13.90 seconds inside CMake), the transform test once (0.33 seconds), the extension typecheck once (2.26 seconds), `format.bat rpc` once (3.88 seconds), `tidy.bat rpc --check` once (4.44 seconds), and Prettier's write/check commands once each (0.37 and 0.56 seconds). The full `build.bat rpc --test` command was run once; its RPC integration test took 351.04 seconds. The broader run was justified because header text feeds generated source maps as well as runtime patch includes. It completed without failures.

Formatting scanned the full RPC directory (84 C++ files), while the final backend diff remained focused. The full and final focused build commands each performed 148 Ninja actions, including module scans and recompilation; this cost more than an isolated incremental compile but avoided a clean rebuild. The clang-tidy wrapper could analyze only two non-module translation units because 82 module consumers depend on MSVC `.ifc` files. No worktree conflicts, rebase work, duplicate edits, or external-service setup were needed. A similarly scoped task can be faster by locating `GeneratedSourceTextBuilder` early and running the filtered fixture test before the full regression suite.

## Final Outcome

Unknown calling-convention labels are omitted from canonical generated function headers, so the `FUN_1400011B0` caller can include `FUN_140001180.h` without invalid `default` syntax. The real analyzer-fixture RPC regression and the CMake caller/callee DLL regression both pass, and the complete RPC CTest suite passes. Canonical read-only `.cpp` files remain excluded from patch builds; only editable `build/*.cpp` translation units are compiled. Frontend E2E tests were intentionally not run. No remaining implementation risks or required follow-up work were identified.
