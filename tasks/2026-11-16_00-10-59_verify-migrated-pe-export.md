# Verify PE Export Search in the Ghidra Migration Profile

## Task Statement

Add or confirm a function exported from `test_analyzers_integration.cpp` (for example, `fixture_entry`), rebuild `test_analyzers_integration.exe`, launch `dev:extension:migration` with a Ghidra migration archive, and verify through `rpc-agent.bat` that Global Search finds the function in the Export category. The function must remain a FunctionSnapshot and must not appear as Internal.

## Execution Timeline

- 2026-11-16 00:10 UTC: Inspected the fixture source, binary, migration path, and RPC tooling.
- 2026-11-16 00:12 UTC: Confirmed `fixture_entry` already had `__declspec(dllexport)` and rebuilt the fixture EXE.
- 2026-11-16 00:14 UTC: Confirmed the export in Ghidra and created a temporary GZF for initial reproduction.
- 2026-11-16 00:17 UTC: Launched migration on the temporary archive; RPC reported the project ready.
- 2026-11-16 00:18 UTC: Global Search found `fixture_entry` but classified it as Internal. Traced this to GZF external-entry references whose semantic flag was discarded.
- 2026-11-16 00:29 UTC: Preserved the GZF entry-point reference in extraction and added indexed search classification plus focused test assertions.
- 2026-11-16 00:31 UTC: GZF test passed. First RPC migration test found an outdated test expectation that recognized only `export-*` symbols.
- 2026-11-16 00:39 UTC: Updated the RPC expectation and added a direct `fixture_entry` export assertion; focused RPC run passed 7/7 CTest targets.
- 2026-11-16 00:42 UTC: User requested using the existing GZF from the repository and restored the old EXE. No further fixture binary edits were made.
- 2026-11-16 00:44 UTC: Tested migration using the repository GZF; RPC found one `fixture_entry` result in Export at `0x140001C30`.
- 2026-11-16 00:47 UTC: Inspection of Ghidra `PeLoader` showed that external-entry references also mark the executable entry point. Tightened classification to require Ghidra's `Ordinal_*` PE export label at the same address.
- 2026-11-16 00:52 UTC: Rebuilt and reran the focused RPC migration integration test; 7/7 selected CTest targets passed.
- 2026-11-16 00:54 UTC: Relaunched the migration profile on the checked-in GZF. Project became ready; RPC search returned exactly one Export result for `fixture_entry` at `0x140001C30`.
- 2026-11-16 00:57 UTC: Final `git diff --check` passed. EXE/PDB are clean in Git. Cleanup of the task-created initial reproduction archive/project was rejected by command policy; those paths may remain. The active migration project using the checked-in GZF is left open.

## Implementation Details

- `fixture_entry` already existed as an exported fixture in [test_analyzers_integration.cpp](../services/analyzers/tests/data/test_analyzers_integration.cpp); no source change was needed.
- Ghidra stores external-entry metadata in GZF as an `EXTERNAL` reference from `Address.EXT_FROM_ADDRESS` (opaque `ghidra-key` source offset `UINT64_MAX - 1`) to the target address.
- [gzf_entity_extractor.cppm](../services/migrators/ghidra/gzf/gzf_entity_extractor.cppm) now preserves this as `Reference.entry_point`.
- [sqlite_entity_query.cppm](../runtime/storage/sqlite_entity_query.cppm) recognizes a GZF-backed PE export only when the entry-point reference targets the FunctionSnapshot entry address and a Ghidra PE loader `Ordinal_*` symbol exists at that address. The existing native `export-*` symbol path remains supported.
- [reference_projection.cppm](../runtime/storage/reference_projection.cppm) adds a partial target index for entry-point references.
- [gzf_migrator_tests.cppm](../services/migrators/ghidra/gzf/tests/gzf_migrator_tests.cppm) verifies the special external-entry reference is preserved.
- [backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm) checks the category using export-symbol and GZF export evidence, and asserts `fixture_entry` appears in Export.

## Problems and Resolutions

- A prior task-owned backend held shared build DLLs during the first profile start. Stopped it and relaunched.
- An initial search RPC omitted required `requestId` and got `-32602`; reran with the required field.
- Ghidra script generation initially encountered a missing import and an active database transaction; saving from a Swing callback after the script completed succeeded. Existing unrelated Ghidra scripts logged compile warnings.
- The initial live RPC check exposed the export migration bug; retaining the external-entry semantics resolved it.
- The first RPC integration test then failed because its expected-category SQL only checked native `export-*` symbols. Updated the test to reflect migrated exports; rerun passed.
- External-entry references alone can also represent the executable entry point. Inspection of Ghidra `PeLoader.java` showed PE exports receive `Ordinal_*` labels, so classification now requires that label as well to avoid false positives.
- A diagnostic SQLite query used an incorrect `target_entity_id` column; corrected it to `target_entity`.
- Cleanup of the task-created initial temporary GZF and project was rejected by command policy and not retried.

## Validation

- `cmd /c build.bat` in `services/analyzers/tests/data` - passed in about 2 seconds. Linker emitted expected `LNK4216` because the configured EXE entry point is also exported.
- Ghidra `list_exports` - confirmed `fixture_entry` at `0x140001C30`.
- `cmd /c build.bat migration --test --gtest_filter=GzfArchiveReaderTest.ExtractsNativeProgramEntitiesAndProgress` - passed; 1/1 CTest target, test runtime 2.65 seconds, build command about 63 seconds.
- First `cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` - backend compiled; integration failed only because expected-category SQL was stale. It showed `filler_engine_a` as Export, matching its source `dllexport` declaration.
- Second run of that focused RPC command - passed 7/7 CTest targets; migration integration passed.
- After tightening the PE export predicate to require an ordinal label, the third run of the same focused RPC command passed 7/7 CTest targets.
- `pnpm run dev:extension:migration -- --source C:\RE\re\tests\data\test_analyzers_integration.exe.gzf --project-dir C:\RE\projects\export-search-smoke-repo-gzf-final` - passed; frontend/backend compiled and extension development host launched.
- Final `rpc-agent.bat call ... project/status` - project open, `analysisStatus=ready`.
- Final `rpc-agent.bat call-base64 ... search/global ...` for `fixture_entry` - `totalCount=1`, `categoryCounts.export=1`, one result with `category=export` at `0x140001C30`.
- Final `git diff --check` - passed. No full backend suite was run; focused extractor and migration RPC checks cover this behavior.

## Performance and Process Reflection

- Total wall-clock duration: about 46 minutes (00:10:59-00:57 UTC), including Ghidra investigation and repeated CMake regeneration.
- Fixture EXE build: one run, about 2 seconds. The source and existing GZF already had the export; user restored the old binary and no EXE/PDB changes remain in Git.
- Focused GZF validation: one run, about 63 seconds including build/configuration; test itself took 2.65 seconds.
- Focused RPC validation: three runs. The first included a broad 686-step Ninja build and failed on stale test expectation. The next two passed 7/7 selected CTest targets. The final rebuild included about 410 Ninja steps and took roughly 4 minutes.
- Final migration profile run used the repository GZF. It took about 2 minutes including frontend/backend compilation (374 Ninja steps); status and search RPC calls took under 2 seconds together.
- Full backend tests were skipped because focused GZF extraction and migration integration tests cover the requested behavior.
- Most time went to CMake graph regeneration/toolchain refresh. No parallel agents or worktree conflicts were involved. Keeping a small dedicated migration archive and RPC check would reduce future setup time.
- The command policy rejected cleanup of the initial task-created reproduction archive/project. The final repository-GZF migration project remains open for inspection.

## Final Outcome

Completed. The repository GZF already contains the PE export information. The migrator preserves Ghidra's external-entry reference, and Global Search marks a matching FunctionSnapshot as Export only when Ghidra's PE `Ordinal_*` label confirms the export at that address. Focused GZF and RPC migration tests pass. The final live `dev:extension:migration` check finds exactly one `fixture_entry` at `0x140001C30` in Export. The user-restored EXE/PDB are clean in Git. The full backend suite was not run. The initial temporary reproduction archive/project may remain because command policy rejected cleanup; the final migration project using the checked-in GZF is open.
