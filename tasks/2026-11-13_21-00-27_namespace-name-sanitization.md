# Namespace Name Sanitization

## Task Statement

Fix namespace creation so forbidden angle brackets (`<` and `>`) are replaced with underscores, matching the naming constraints already applied to generated entity names and the materializer. Namespace names containing template-like syntax must be sanitized when they are created so Global Search and generated source show valid names. Remove `C:\RE\projects\gta5` and relaunch the `dev:extension:gta5` development profile so the project is regenerated with corrected names.

The user attached screenshots showing Global Search and generated source with namespaces such as `GASPrototype<GASBitmapData,GASEnvironment>` and qualified names containing `<` and `>`. The screenshots illustrate the visible defect: angle brackets remained in namespace names and search results.

## Execution Timeline

- 2026-11-13 21:00 UTC: Started investigation; created this report before implementation.
- 21:02 UTC: Located the shared namespace creation path used by direct namespace creation and imported type/function/symbol snapshots. Added canonical component sanitization and applied it before namespace lookup/creation; applied the same rule to namespace renames.
- 21:04 UTC: Added a focused project-session integration case for direct namespace creation and imported type namespaces containing template punctuation.
- 21:07 UTC: Inspected the requested project and available disk space. The initial Computer Use attempt to close the GTA5 window was interrupted by the user with Escape; subsequent work followed the user's explicit instruction not to use Computer Use.
- 21:09 UTC: The first direct CMake build attempt failed because the bare PowerShell environment selected MSVC 18 Insiders without standard-library include paths. The initial project-test target lookup also failed because the build cache had `BUILD_TESTING=0`.
- 21:10–21:13 UTC: Used the repository's `build.bat` Developer Command Prompt workflow to restore the expected compiler environment and build the project target. Configured the focused project test target and ran only the new GoogleTest case; it passed.
- 21:15 UTC: Confirmed no GTA5 Extension Development Host window was present in the process/window listing. The explicit recursive deletion command for `C:\RE\projects\gta5` was rejected by command safety policy; the profile was not launched against stale data.
- 2026-11-13 21:21 UTC: Resumed after the user removed the GTA5 project and asked to continue without Computer Use. Started `pnpm.cmd run dev:extension:gta5`; frontend compilation passed, then the real backend compiled and launched the migration Extension Development Host.
- 21:25–21:45 UTC: Waited for `project/migrate` to complete while checking SQLite and event-log growth. Migration completed successfully; `project/status` returned `state: open` and `analysisStatus: ready`.
- 21:46–21:47 UTC: Checked the live Global Search RPC, SQLite namespace paths, and generated `.h`/`.cpp` namespace declarations. Sanitized namespace search returned the expected underscore spelling; the raw angle-bracket query returned no results.

## Implementation Details

Added [`source_namespace_path`](../core/domain/source_materialization.cppm), which sanitizes each namespace component with `source_symbol_identifier()` while preserving `::` separators and rejecting empty/malformed components. [`ProjectSession::resolve_or_create_namespace`](../runtime/project/project_session.cppm) applies this path before checking or creating namespace nodes. Entity snapshot normalization canonicalizes namespace strings before batched ownership lookup and persists the sanitized namespace on the event. Explicit namespace creation and rename use the same canonicalization rule.

Added [`NamespaceCreationSanitizesTemplatePunctuation`](../runtime/project/tests/project_tests.cppm), covering both explicit `create_namespace()` and a newly saved type whose imported namespace contains angle brackets and a comma.

The GTA5 migration produced a projection with 13,713 namespaces, 169,884 functions, 82,197 data types, and 673,522 symbols. The selected path `ClassDataTypes::GASPrototype<GASBitmapData,GASEnvironment>` is stored and materialized as `ClassDataTypes::GASPrototype_GASBitmapData_GASEnvironment`.

## Problems and Resolutions

- A bare `cmake --build build --target recode_project_tests --parallel 8` initially failed because the build cache had testing disabled, so Ninja did not expose the target. Enabling tests with bare CMake selected MSVC 18 Insiders outside the Developer Command Prompt and failed to find `<cstdint>`. Resolved by using the repository's `build.bat` workflow, which initializes Visual Studio and vcpkg.
- The initial Computer Use flow was stopped by the user's Escape key. The user then explicitly prohibited Computer Use, so no further UI automation was attempted.
- The first PowerShell recursive deletion request for the GTA5 directory was rejected by command safety policy. The user removed the folder manually, after which the requested profile launch and migration completed.
- Startup logged one `listing/resolvePosition` error for address `0x5000000000000001` (`Address does not identify a listing entry`) and a runtime patch build-task preparation `EEXIST` for an already-created `recode/build/CMakePresets.json`. These diagnostics did not prevent migration, project readiness, Global Search, or generated namespace declarations from working; they are unrelated to this namespace fix.

## Validation

- `git diff --check`: passed with no whitespace errors.
- `cmake --build build --target recode_project_tests --parallel 8`: failed in 0.3 seconds with `unknown target 'recode_project_tests'` because the configured build had `BUILD_TESTING=0`.
- `cmake -S . -B build -DBUILD_TESTING=ON`: configure completed in 10.5 seconds, but the immediately following direct build exposed an MSVC environment issue (`fatal error C1083: Cannot open include file: 'cstdint'`).
- `build.bat project`: completed successfully in approximately 86 seconds using the repository's Visual Studio Developer Command Prompt workflow.
- `build.bat project --test --gtest_filter=ProjectRuntimeTest.NamespaceCreationSanitizesTemplatePunctuation`: built and ran the focused test successfully in approximately 68 seconds; CTest reported `1/1` suite passed and the filtered GoogleTest case passed.
- `pnpm.cmd run dev:extension:gta5`: frontend contracts, Vite webview, and extension compiled; the native backend build completed; the script launched the migration profile using `C:\Users\Fleynaro\GTA5-base.exe.gzf` and `C:\RE\projects\gta5`.
- Migration completed. `project/status` returned `state: open`, `analysisStatus: ready`, project `GTA5.exe`.
- Read-only SQLite verification found 13,713 namespaces and **0** current paths containing `<` or `>`. `search/global` with `filter: namespaces` and query `GASPrototype_GASBitmapData_GASEnvironment` returned two complete results with clean spellings. The same search with query `GASPrototype<` returned zero results.
- `rg -l '^\s*namespace\s+[^{};]*[<>]' C:\RE\projects\gta5\recode -g '*.h' -g '*.cpp' | Measure-Object` returned `Count: 0`. Generated [`source_016.h`](<C:/RE/projects/gta5/recode/types/ghidra/classdatatypes/source_016.h>) declares `namespace GASPrototype_GASBitmapData_GASEnvironment`; [`default_0012.h`](<C:/RE/projects/gta5/recode/globals/default_0012.h>) uses the sanitized qualified name in a global declaration.
- A read-only probe reproduced the startup `listing/resolvePosition` diagnostic for the first function entry. Listing range and project/search reads succeeded. Runtime patch task setup also logged `EEXIST` for the existing `CMakePresets.json`; neither issue blocked migration or namespace verification.

## Performance and Process Reflection

Total lifecycle wall-clock duration: approximately 47 minutes (21:00:27-21:47:34 UTC), including the pause between user turns. Active work after the user resumed took approximately 26 minutes; migration itself took about 20 minutes from backend launch to ready status. Investigation/source tracing took about 5 minutes, implementation/test authoring about 4 minutes, initial project build/test about 4 minutes, resumed frontend/backend build about 4 minutes, and migration wait/live verification about 21 minutes. The failed target lookup took 0.3 seconds; direct CMake compile failure took about 1.5 seconds; configure took 10.5 seconds; `build.bat project` took about 86 seconds; focused test build/run took about 68 seconds; the profile launcher took about 4 minutes before opening the host. The focused project test ran once; the full suite was not run. No parallel agents or worktrees were used. The main avoidable delay was invoking raw CMake before the repository's Developer Command Prompt workflow; future C++ validation should start with `build.bat <mode>`. The user removed the project after command safety policy rejected the initial deletion attempt. No Computer Use was used after the user prohibited it.

## Final Outcome

- Implemented namespace name sanitization at creation and rename boundaries, preserving qualified namespace separators and converting template punctuation through the existing canonical entity-name sanitizer.
- Built the backend project target and passed the new focused integration test.
- The user removed the old project; `pnpm run dev:extension:gta5` rebuilt and launched the migration profile, and the GTA5 project is now open and ready.
- Verified the live Global Search result, zero invalid namespace paths in SQLite, and zero angle-bracket namespace declarations across materialized headers and implementation files.
- Remaining unrelated diagnostics: startup `listing/resolvePosition` reports no listing entry at the selected first function address; runtime patch task preparation logged `EEXIST` for an already-created `CMakePresets.json`. Neither affected migration or the requested name checks.