# Audit PDB Types Missing Generated Headers

## Task Statement

In the main checkout at `C:\RE\re`, audit PDB-imported types that appear in project type search but do not have a generated type-definition file. Fix the issue for `_iobuf` and `_s_ESTypeList`, then identify and repair any other types with the same condition. Ensure those types receive real file bindings and generated headers so function declarations can include them and users can navigate to their definitions. Add focused regression coverage and run focused validation only; do not run the full backend test suite.

The user attached a screenshot of `FUN_140009EE0.cpp` showing `_iobuf* param_1` highlighted in `_fclose_internal` while the source includes only function headers and no `_iobuf` type header. The user also identified `_s_ESTypeList` and requested an audit for all similar PDB types whose files were not created.

## Execution Timeline

- 2026-10-12 20:00:03 UTC — Confirmed the working directory is the main checkout `C:/RE/re`, branch `main`, and there are no pre-existing changes. Created this report before investigation.
- 2026-10-12 — Inspected `LegacyAnalysisAdapter::source_declarable` and found it rejected every global type name beginning with `_`, except the recently special-cased `__crt_cached_ptd_host`. The fixture PDB dump contains 153 distinct top-level global underscore-prefixed type identifiers, including `_iobuf` and `_s_ESTypeList`.
- 2026-10-12 — Checked the runtime RPC discovery; no backend instance was running. The checkout `.env` already specifies TRACE logging, but with no active instance, used the real PDB-backed RPC integration test instead of starting another frontend session.
- 2026-10-12 — Changed the importer to emit all otherwise source-compatible global named PDB declarations, including underscore-prefixed names. Added a regression audit across every imported global declaration requiring a type-file binding, `source/tree` entry, and physical header. Added explicit field checks and include checks for `_iobuf` and `_s_ESTypeList`.
- 2026-10-12 — The first focused run reached the generated-header check but failed because `IsInExceptionSpec` had not yet been materialized by `source/tree`. Primed its decompilation before requesting the tree; the focused test then passed. Strengthened the audit to check physical headers for the entire global declaration set and reran successfully.
- 2026-10-12 — Added direct search assertions proving both example type results navigate to the bound absolute header paths instead of `types/<name>.h` fallback paths. The final focused build/test passed.
- 2026-10-12 20:22 UTC — Final diff/whitespace review completed on `main`; the work remains uncommitted.

## Implementation Details

Updated [`runtime/project/analysis/legacy_analysis_adapter.cppm`](../runtime/project/analysis/legacy_analysis_adapter.cppm) to remove the blanket global leading-underscore exclusion after existing namespace, identifier, and nested-type checks. Valid global PDB names now receive the same deterministic standalone file binding as other source-compatible named declarations. This fixes the shared condition affecting `_iobuf`, `_s_ESTypeList`, and `__crt_cached_ptd_host`, rather than adding one-off exceptions.

Expanded [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm) to audit every imported source-compatible global PDB declaration for an ID, file binding, generated source-tree entry, and physical header. Explicit checks cover `_iobuf`'s `_Placeholder`, `_s_ESTypeList`'s `nCount`/`dispTypeArray` fields, their generated headers, and the includes in `_fclose_internal` and `IsInExceptionSpec` headers. Updated [`runtime/project/README.md`](../runtime/project/README.md) and [`services/analyzers/pdb_universal/GHIDRA_PORT.md`](../services/analyzers/pdb_universal/GHIDRA_PORT.md) to document underscore-prefixed global declarations and the remaining exclusions.

## Problems and Resolutions

- The blanket underscore filter caused valid global CRT and ABI types to remain searchable but not source-backed. Replaced it with the existing source-declarability rules, which continue to exclude standard-library namespaces, implementation namespaces, nested records, and invalid C++ names.
- The first test iteration found the `IsInExceptionSpec` function header in the source-tree inventory but it was marked `materialized: false`; the function had not been decompiled yet. Explicitly called `decompiler/get` before `source/tree`, then verified the resulting header's include.
- CMake printed repeated module-location disagreement diagnostics for the PDB Universal and Microsoft demangler modules while regenerating dyndep files. The focused build continued and linked successfully.

## Validation

- Offline candidate discovery: `llvm-pdbutil dump --types services/analyzers/tests/data/test_analyzers_integration.pdb` and a PowerShell filter found 153 distinct top-level global underscore-prefixed identifier names in the fixture PDB; `_iobuf` and `_s_ESTypeList` were verified as complete definitions. These names motivated the general importer rule rather than two narrow exceptions.
- RPC availability check: `runtime/rpc/rpc-agent.bat discover` reported no live instances. `.env` specifies `RECODE_LOG_LEVEL=TRACE` and TRACE component overrides, but runtime RPC calls were not made against an inactive backend.
- First focused validation: `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.PdbUniversalResolvesFixtureFunctionAndGlobalNames` compiled the updated backend/test executable but failed because the generated `IsInExceptionSpec.h` was still unmaterialized. The RPC case took 21.96 seconds; the two patch SDK CTest executables passed; total CTest time was 23.63 seconds. The CMake/Ninja build took about 143 seconds end to end due to a broad dependency refresh in the preserved build tree.
- Focused validation after priming `IsInExceptionSpec`: the same filtered `build.bat rpc --test` command passed. The RPC case took 23.80 seconds; all three CTest executables passed, total CTest time was 23.84 seconds. Build/test invocation took about 66 seconds.
- Final focused validation after adding the physical-file audit for every source-compatible global PDB declaration: the same filtered command passed. The RPC case took 23.78 seconds; all three CTest executables passed, total CTest time was 23.82 seconds. Build/test invocation took about 68 seconds.
- Final search-navigation validation: `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.PdbUniversalResolvesFixtureFunctionAndGlobalNames` passed after adding search result path assertions for `_iobuf` and `_s_ESTypeList`. The RPC case took 25.67 seconds; all three CTest executables passed, total CTest time was 25.71 seconds. Build/test invocation took about 74 seconds.
- `git diff --check` passed. The complete backend test suite was intentionally not run; the task and project instructions call for focused validation.

## Performance and Process Reflection

- Total elapsed wall time was approximately 23 minutes (20:00:03–20:22:55 UTC). PDB/source investigation took about 6 minutes, implementation and test updates about 8 minutes, focused builds and tests about 6 minutes, and final diff/report review about 3 minutes. Phase estimates are approximate; command durations are measured from the runner/CTest output.
- The focused RPC build/test command ran four times: once for the first test iteration, once after priming the exception-spec function artifact, once after expanding the audit to all physical type headers, and once after adding type-search navigation assertions. Each invocation launched three CTest executables; the GoogleTest filter selected only the PDB integration test. No full test suite was run.
- One compile/test iteration failed for a test setup issue (`materialized: false`), fixed by priming the function artifact. The initial preserved-build reconfigure rebuilt a broad dependency graph; subsequent focused iterations were about half as long. No worktree or parallel-agent conflicts occurred.
- For future type-import issues, an always-on importer audit result listing skipped top-level TPI identifiers would expose these orphaned declarations before editor search surfaces them.

## Final Outcome

All imported source-compatible global PDB declarations in the fixture now receive real type-file bindings and materialized headers. The focused integration audit passed for the full global declaration set, and explicit regression checks prove `_iobuf` and `_s_ESTypeList` are included from their owning function headers with their fields present. This also generalizes the previous `__crt_cached_ptd_host` exception to the entire valid global underscore-prefixed type group.

The existing intentional omissions remain: standard-library/implementation namespaces, nested declarations that do not have standalone source ownership, and names that cannot be represented as C++ identifiers. No live RPC backend was available, so validation used the checked-in fixture through the focused backend RPC integration test. No commit was created.
