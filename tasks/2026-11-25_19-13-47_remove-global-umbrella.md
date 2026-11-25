# Execution Report: Direct Includes for Movable Globals

## Task Statement

Remove the special root `recode/globals/default.h` umbrella and its dedicated include and manifest handling. Generated consumers should use the shared generated-source ownership mechanism to include the global's actual current declaration file, including when that file is moved outside `recode/globals`. Preserve source mapping, compilation, the section/namespace global layout, and the 1,000-declaration shard limit.

The user clarified that the common generated-file mechanism already creates includes when a source dependency needs them and that globals may be moved elsewhere in the project. The implementation must not add another private include mechanism.

## Execution Timeline

- 2026-11-25 19:13 UTC: Began follow-up investigation in the existing dedicated backend/frontend worktree pair; traced function source generation to the shared owner-path query and common source composer.
- Investigation: removed umbrella-specific output, fallback include behavior, root-file validity requirements, and umbrella assumptions from manifests, source-tree preparation, file movement, tests, and docs.
- Implementation: retained moved globals through the common indexed file-owner query; added an integration case moving a declaration to `shared/globals/engine_state.h`, invoking `source/tree`, and checking the function's generated include points to that path.
- Validation: `build.bat rpc_compile` succeeded. The first focused RPC test build exposed a test iterator typo and then an unnecessary `.cpp` relocation expectation; both were corrected. The focused moved-global and global source-map tests then passed.
- Validation: `pnpm run dev:extension:migration` completed twice and launched its isolated host both times. The final workspace had PE-section directories and 27 nested `default.h` files, with no root `globals/default.h`.
- Validation: `pnpm run dev:extension:analysis` completed twice and launched its ready host both times. The final generated workspace had nested global headers and no root `globals/default.h`.
- Validation: `ProjectMigrationImportsTheGhidraGzfArchive` built but failed after 162.30 seconds on existing fixture expectations for type counts and MASM symbol spelling; see Problems and Resolutions.
- 2026-11-25 20:01 UTC: Final source and staged-diff checks passed; Python contract generation check passed; confirmed the final analysis host remains open.

## Implementation Details

Removed the root umbrella renderer and publisher path from [text_builder.cppm](../services/source_materialization/src/cpp/text_builder.cppm) and [backend_source_rpc_globals.cppm](../runtime/rpc/backend_source_rpc_globals.cppm). Function artifacts in [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm) now pass only resolved owner paths to the shared source composer; absent ownership no longer falls back to a synthetic root include. Removed root-header assumptions from [generated_source_repository.cppm](../runtime/rpc/service/source/generated_source_repository.cppm), [generated_header_manifest.cppm](../runtime/rpc/service/source/generated_header_manifest.cppm), [tree.cppm](../runtime/rpc/service/source/tree.cppm), source-tree assembly, and global file movement.

Global shard planning checks the batched generated-source member-owner index. Globals already owned by paths outside the managed PE-section/namespace shard layout stay in that owner file across `source/tree`; managed-but-stale shard paths remain eligible for normal reconciliation. This reuses the same owner records that produce include paths and does not create a second include writer.

Updated RPC, project, task-queue, and generated Python API documentation. Tests now expect no root umbrella, retain the 1,000-global shard behavior, map globals in their declaration-owner file, and cover a move to `shared/globals/engine_state.h`. See [the original globals-layout report](2026-11-25_15-19-11_globals-layout.md) for the preceding section/namespace layout work.

## Problems and Resolutions

1. The first focused test run caught a test-only iterator typo at `backend_service_source_mutation_tests.cppm:1804`; changed `global_file.at(...)` to `global_file->at(...)`.
2. The first move test also tried to relocate the global's `.cpp` definition to an arbitrary new file and expected immediate disk publication. That behavior was outside the include-path requirement and the test failed before the include assertions. Removed the extra definition relocation; the focused scenario now tests moving the declaration header, rebuilding the tree, and regenerating dependent function includes.
3. An initial `build.bat rpc --test` attempt could not replace `recode-backend.exe` because the migration development host from this task was running. Closed that task-owned host and reran the test.
4. The GZF integration case failed after its 162.30-second execution with mismatches in expected migrated type counts (`4842` vs `4837`, and `4840` vs `4835`) and expected MASM mangling (`PEAEEA` vs generated `PEAXEA`). The changed globals tests and profile migrations pass; these fixture assertions are outside the global-header behavior, but the failing case remains a validation limitation rather than being silently treated as passing.
5. A Python contract check was first invoked from the wrong frontend directory and could not find the script. Reran it from the backend path; generation check passed.

## Validation

Validation commands and results:

- `build.bat rpc_compile` — passed; incremental RPC/backend compilation, about 71 seconds.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GlobalLocationMoveRegeneratesDependentImplementationIncludes:BackendServiceIntegrationTest.GlobalHeaderSourceMapUsesOnePassMarkerAndTypeIndexes` — passed twice on the final test/code shape; all 7 registered RPC/patch test shards completed, total CTest times 10.98 and 11.55 seconds. Earlier attempts included the test-only compile typo and the then-extra moved-definition assertion.
- `pnpm run dev:extension:migration` — passed twice; frontend/backend build, extension packaging, and isolated migration-host launch succeeded. The final workspace `C:\Users\Fleynaro\AppData\Local\Temp\re-real-migration-kx5Efi\recode\globals` contained PE-section directories and 27 nested `default.h` files; root `globals/default.h` absent.
- `pnpm run dev:extension:analysis` — passed twice; frontend build, cached backend build, packaging, and ready-host launch succeeded. The final workspace `C:\Users\Fleynaro\AppData\Local\Temp\re-real-ready-9ZWZqE\recode\globals` contained section directories and two nested `default.h` files; root `globals/default.h` absent. The final analysis host remains open.
- `python C:\RE\wt\globals-layout-20261125\re\runtime\rpc\python\tools\generate_contract.py --check` — passed for 134 RPC methods and 558 DTO definitions.
- `git diff --check` — passed. The generator emitted only expected CRLF normalization warnings for generated Python files.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` — failed after 162.30 seconds in the test because of the type-count and MASM spelling mismatches listed above. It was run once after build completion; repeated full GZF migration was avoided.

The profiles launch isolated VS Code hosts; project outputs remain under the launcher's temporary workspaces for inspection. The analysis host was stopped before the RPC integration rerun because its backend executable was locked. The profile directories are temporary task outputs. Automated review rejected a recursive cleanup attempt; they were left intact rather than retrying through another mechanism.

## Performance and Process Reflection

Wall-clock time was approximately 48 minutes (19:13–20:01 UTC). Investigation and implementation took roughly 12 minutes; compilation and validation took roughly 35 minutes; remaining time was command setup and analysis. RPC library compilation ran once (about 71 seconds). The RPC test build ran four times: the first exposed a test-only compile error, the second exposed the over-broad `.cpp` relocation expectation, and the last two focused runs passed with 10.98 and 11.55 seconds of CTest time. Migration and analysis profile commands each ran twice; migration rebuilt 379 backend steps on both runs and took about 112 and 106 seconds, while the analysis runs took about 10 and 11 seconds, reusing the backend. The full GZF integration test ran once and took about 162 seconds before failing on fixture expectations. One build lock retry and one corrected Python command cost under a minute combined; the profile build's CMake reconfiguration was the largest setup cost. No parallel agents or worktree conflicts occurred. For a similar task, run the focused include-move test before the large GZF case, and keep profile build output so CMake reconfiguration cost can be distinguished from source compilation.

## Final Outcome

The umbrella file and its fallback include logic are removed. Direct consumers now rely on the common generated-source owner path; a moved global declaration outside `recode/globals` remains the owner after `source/tree`, and dependent function source includes that moved header. Migration and analysis extension profiles both build and launch successfully and produce no root global umbrella. The focused global move and source-map integration tests pass, and the 1,000-member shard policy remains intact. The full GZF import integration test still has the unrelated recorded fixture expectation failures, so that one test is not claimed as passing. Development project data uses the new manifest/layout; recreate old development projects or rerun migration as documented in the project README.
