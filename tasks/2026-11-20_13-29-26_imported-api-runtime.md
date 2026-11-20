# Execution Report: Imported API Runtime Helper

## Task Statement

In a separate backend/frontend worktree, implement a C++23 helper in the existing built-in header that invokes imported Windows library functions through `LoadLibraryW` and `GetProcAddress`, caching loaded libraries and resolved procedures. Update source materialization so generated imported-function bodies forward their original arguments and return the real API result. Add a compiled fixture that uses project-owned types and calls `KERNEL32_DLL::GetTickCount`, `CreateFileW`, `CloseHandle`, and `WriteFile`, without including `Windows.h` or other external Windows headers. Run the `dev:extension:migration` workflow through decompiling all functions and compiling all materialized sources using `materialized_sources.json.in`; fix resulting compile errors.

## Execution Timeline

- 2026-11-20 13:29 UTC: Checked repository instructions and worktree state; measured about 51.7 GB free on C:.
- 2026-11-20 13:29 UTC: Created paired backend/frontend worktree `C:\RE\wt\imported-api-runtime` using `scripts/create_agent_worktree.bat`.
- 13:30–13:35 UTC: Traced the materializer's built-in header and imported function generation. Settled on a shared per-DLL cache and a per-export typed cache, preserving the recovered declaration's calling convention and argument types.
- 13:35–13:39 UTC: Implemented the helper, forwarding bodies, focused tests, fixture, build targets, and module docs.
- 13:36–13:37 UTC: First `cmd /c build.bat source_materialization --test` run failed one of 317 tests because an expected rendered signature omitted the renderer's `::` qualification. Corrected the expectation; the focused rerun passed all 317 tests in 9.38 seconds. The first run took about 47 seconds including initial core compilation.
- 13:39–13:43 UTC (approx.): Installed frontend dependencies from the lockfile and ran `pnpm run dev:extension:migration`; frontend and backend build succeeded and the migration profile opened. Profile build and launch took about 3 minutes 14 seconds.
- 13:43–13:48 UTC (approx.): Confirmed automatic migration had completed, then decompiled all functions. Task 602 completed 355/355 internal functions; project task queue showed 1,669 completed tasks and zero failures. A redundant explicit migration RPC returned `-32602` because the destination already contained migrated ReCode data; the open project state confirmed migration had succeeded.
- 13:48–13:55 UTC (approx.): Verified the generated configuration matched `sdk/patch/materialized_sources.json.in` (SHA-256 `38C0A22D61098612CE792649B9FD3ADAACD43A0678F3775F5A0BF88BA83DF2EA`) and configured compilation of 1,309 materialized source/header files. The first compile exposed a fixture type mismatch for `L""` versus the project's `LPCWSTR`; changed the fixture to use the project-owned `LPCWSTR` type directly. The separate fixture target then compiled successfully.
- 13:55–14:04 UTC: Updated the generated build wrapper to build both executables and reran it from the migration project's `recode/build` directory. The full materialized target and fixture both built successfully (exit code 0). This final build took about 6 minutes 40 seconds after CMake regenerated the Visual Studio project graph.
- 2026-11-20 14:04 UTC: Ran `git diff --check`; no whitespace errors. Recorded final results and remaining limitations below.

## Implementation Details

- Added `re::imported_api_string`, `re::imported_api_module`, and `re::imported_api` to the generated `types/builtins.h`. Each module template specialization retains one `HMODULE`, and each typed export specialization retains its resolved function pointer for process lifetime. Loader declarations are provided without requiring Windows SDK headers.
- Imported functions with usable non-variadic, non-`thiscall` signatures now generate forwarding bodies that pass their arguments and return the API result. Library names are derived from the imported namespace (`KERNEL32_DLL` becomes `KERNEL32.DLL`). Unsupported signatures preserve the descriptive throwing fallback. Missing parameter names receive stable generated identifiers used both in the declaration and forwarding call.
- Added the compile-only fixture and a dedicated `ReCodeImportedApiFixture` target. The migration build wrapper now builds it together with `ReCodeMaterializedSources`.
- Updated relevant source-materialization and SDK patch documentation.
- Main implementation: [text_builder.cppm](services/source_materialization/src/text_builder.cppm), [materialization_service_tests.cppm](services/source_materialization/tests/materialization_service_tests.cppm), [type_rendering_tests.cppm](services/source_materialization/tests/type_rendering_tests.cppm), [imported_api_compile_fixture.cpp](sdk/patch/imported_api_compile_fixture.cpp), [recode_materialized_sources.cmake](sdk/patch/recode_materialized_sources.cmake), [build_materialized_sources.bat.in](sdk/patch/build_materialized_sources.bat.in).

## Problems and Resolutions

- One focused unit assertion encoded a rendered signature incorrectly; updated it to reflect the existing C++ type renderer. The rerun passed.
- The first full fixture compile used a wide string literal where the recovered `LPCWSTR` alias did not accept that literal on this toolchain. Rewrote the fixture to pass a variable declared using the repository's own `LPCWSTR` type; fixture compilation then passed.
- One attempt to invoke the generated batch file from the backend repository root failed because the script exists in the migration project's build directory. Reran from that directory successfully; this was a working-directory mistake.
- The materializer emitted existing MSVC alignment and linker warnings for recovered Windows resource/runtime symbols. They did not prevent either target from compiling/linking; no new compile errors remained.

## Validation

- `cmd /c build.bat source_materialization --test`: first run 316/317 (failed assertion described above); corrected rerun 317/317 passed, about 9.38 seconds.
- `pnpm install --frozen-lockfile`: completed in about 21.9 seconds.
- `pnpm run dev:extension:migration`: frontend/backend build and migration profile launch succeeded, about 3m14s.
- Migration project status: open and ready; decompile-all task 602 completed 355/355 internal functions; zero failed background tasks. All-source materialization count: 1,309 files.
- Generated `recode/build/materialized_sources.json` SHA-256 matched `sdk/patch/materialized_sources.json.in`: `38C0A22D61098612CE792649B9FD3ADAACD43A0678F3775F5A0BF88BA83DF2EA`.
- `cmd /c build_materialized_sources.bat`, run from the migration project's `recode/build` directory after copying the current repository CMake template, fixture, and wrapper into the temporary migrated project: exit code 0. Both `ReCodeMaterializedSources.exe` (58,368 bytes) and `ReCodeImportedApiFixture.exe` (122,880 bytes) were produced. It compiled all selected materialized sources and linked the fixture.
- `git diff --check`: passed.
- The executables were compiled and linked, not run; the fixture calls real Windows APIs and would perform file operations.
- The all-source build was run again after changing the batch wrapper so the final committed workflow itself was validated; project regeneration caused a full rebuild rather than an incremental one.

## Performance and Process Reflection

- Total elapsed task time: about 34 minutes 47 seconds (13:29:26–14:04:13 UTC).
- Approximate focused investigation/design and edits: 10–12 minutes. Migration/profile setup and inspection: 5–7 minutes. Unit build/test runs: about 56 seconds of command time. Frontend/backend profile build and launch: about 3 minutes 14 seconds. Final full materialized-source rebuild: about 6 minutes 40 seconds. Remaining elapsed time was spent waiting for and inspecting the migration/decompile workflow, resolving the fixture compile diagnostic, and documenting results; category estimates overlap slightly because operations were monitored while other work continued.
- Focused source-materialization tests were used during implementation. The broad materialized-source compile was reserved for the requested migration acceptance workflow, then repeated once after updating the generated wrapper to ensure the final workflow builds both targets.
- One first-run test assertion failure and one fixture compile failure were code/test issues and were fixed. The duplicate migration request and wrong-directory batch invocation were workflow mistakes, resolved by checking project state and rerunning from the intended directory. The long final compile was expected work, not an infrastructure retry.
- No parallel agents or worktree conflicts occurred. Future runs could avoid the final full rebuild if the build wrapper is tested before the first all-source compile; this run required the second build because the wrapper target list changed after the initial compile.

## Final Outcome

The requested helper, materializer forwarding, tests, fixture, build target, documentation, and migration validation are complete in the paired worktree. Both the all-materialized-sources executable and the dedicated imported-API fixture compile and link successfully. Signatures that cannot safely be forwarded (variadic or `thiscall`, or unavailable signatures) still use the existing throwing fallback. The temporary migrated project and its build outputs remain available under the system temporary directory for inspection; the generated build log is a diagnostic artifact and can be deleted after final review.
