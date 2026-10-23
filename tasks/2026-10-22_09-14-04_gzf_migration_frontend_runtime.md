# GZF Migration Frontend Runtime Verification

## Task Statement

Reproduce the user's report that, after migrating a GZF project through the VS Code frontend, data types are absent and functions do not decompile. Start the paired `dev:extension:real:ready` session in the migration worktree, perform the migration, and inspect the live native backend through `runtime/rpc/rpc-agent.bat`. Use the project and RPC contracts to determine why imported types or decompiler artifacts are not available to the frontend, fix the underlying issue, and verify the corrected end-to-end behavior. Keep the investigation in the existing paired migration worktree and record actual runtime evidence, including operation and trace IDs for failures.

The user explicitly asked the agent to launch the frontend itself and check the migrated project through `rpc-agent.bat`. This task continues the existing GZF migration work in the paired backend and frontend worktrees.

## Execution Timeline

- **2026-10-22 09:14:04 UTC** - Started runtime reproduction in the existing paired migration worktree and created this report.
- Discovered and selected the live backend belonging to the migration worktree with `runtime\\rpc\\rpc-agent.bat discover`; queried its project status and exercised migration/search/decompiler methods through the agent client.
- Confirmed that compact migration data was present in the project catalog, but Global Search's ordinary type text index returned no type results. Traced this to compact imports being stored in `migration_entities` rather than as one `TypeStateChanged` event per type.
- Added a bounded-page fallback for imported type text search, strengthened the GZF integration test, and expanded the frontend migration E2E check to find a migrated structure through Global Search.
- Built and ran focused RPC validation. The first build attempt hit a DLL held by the live backend; after closing the project and stopping that task-owned backend, a compile error exposed a `string`/`string_view` map-key mismatch, which was corrected before the successful build.
- Ran the frontend migration E2E test, then the explicitly requested full backend test workflow. The full workflow exposed three analyzer test link failures due to corrupted incremental PDBs; removing only those known build artifacts and rerunning the analyzer mode passed all 31 analyzer cases.
- Launched a fresh `pnpm run dev:extension:real:ready` session after rebuilding and verified a fresh migration, type search, function search, and decompilation through the live RPC agent. The session remains running for the user.
- **2026-10-22 10:16:47 UTC** - Reviewed both worktree diffs and `git diff --check`; completed this report.

## Implementation Details

- In [`runtime/projections/software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm), added a compact-import fallback to the project-model type text search. When native type-search categories are empty, it pages normalized imported `data_type` records and imported type-file bindings, matches type and field text, computes category counts, and returns the same search DTO used by ordinary project data. Results retain only the requested bounded page of descriptors; imported type-file paths such as `types/ghidra.h` are carried into navigation results. This restores Global Search visibility without expanding the compact event log into one event per type.
- In [`runtime/rpc/tests/integration/backend_service_project_tests.cppm`](../runtime/rpc/tests/integration/backend_service_project_tests.cppm), added an assertion that searching imported types for `Entity` returns the structure with the correct generated-header path. The GZF integration coverage also checks imported type count, function signatures, tail-call flow, and `qsort` against the native-function report expectations.
- In [`re-vscode/e2e/project-migration.test.ts`](../re-vscode/e2e/project-migration.test.ts), updated the migration progress assertion to the current 27 entity families and 4,837 imported types, then checks that Global Search finds the imported `Entity` structure before selecting `filler_engine_a` and confirming generated C++ source opens.
- Root cause: the migration's compact snapshot correctly exposed types through `types/get`, but the Global Search type endpoint consulted the native SQLite type-text index. Since compact migration records are stored in `migration_entities`, no native type-event search rows existed, so Global Search reported zero results. The user-visible absence of types was therefore a search projection gap, not a failed archive import.
- The decompiler was also checked independently. A named migrated function is searchable and `decompiler/get` succeeds; the GZF integration assertions now exercise a saved-prototype function with an external tail-call target and `qsort`'s four typed parameters to guard against `halt_missing`, out-of-bounds flow, and lost signatures.
- No runtime RPC method contract changed, so `runtime/rpc/API.md` did not require modification.

## Problems and Resolutions

- **Live DLL prevented the first focused RPC build.** `build.bat rpc` failed while the task's own backend process held `build\\abseil_dll.dll`. Closed the task-owned project through RPC and stopped that process to release the file; no unrelated VS Code/backend instance was stopped.
- **First compile after unlocking exposed a type mismatch.** The fallback search's group map used `std::string` keys while a conditional expression inferred `std::string_view`. Made the group explicitly a `std::string`; the following focused RPC build succeeded.
- **Full backend workflow had three missing analyzer executables.** `build.bat all --test` compiled the main targets but linking three analyzer test binaries failed with `LNK1285` for corrupted incremental PDB files. CTest consequently reported 60 passed and 3 Not Run. Removed only those three PDB artifacts under the build directory, then ran `build.bat analyzer --test`; all 31 analyzer tests passed. Across the two runs, every one of the original 63 registered CTest cases passed, although this was not one clean 63/63 invocation.
- **Standalone TypeScript command used the wrong project root.** `pnpm exec tsc --noEmit --pretty false` at the frontend root exited with TypeScript help because the root has no `tsconfig.json`. The E2E runner uses the correct `e2e/tsconfig.json`; that compile passed as part of the successful E2E run.
- `git diff --check` passed in both worktrees. Git printed only line-ending conversion warnings for existing GZF documentation/test files; no whitespace errors were reported.

## Validation

- **Live real-ready startup:** `pnpm run dev:extension:real:ready` from the paired frontend worktree completed successfully (final launch: approximately 113.6 seconds) and opened the Extension Development Host with the rebuilt native backend. `project/status` reported an open, ready project.
- **Live RPC migration:** `runtime\\rpc\\rpc-agent.bat discover` was used to select the migration worktree instance; migration was then invoked with `call-file`. It completed successfully with 4,837 data types, 408 functions, 11,178 instructions, and 4,828 symbols. The resulting storage report included a 3,408-byte event log and non-zero snapshot, object store, and projection data.
- **Live type search:** `search/global` for `Entity` with the types filter returned 8 matching records including the `struct` named `Entity`, with its correct `types/ghidra.h` navigation path. Category counts were 7 function signatures and 1 structure.
- **Live function and decompiler check:** Global Search found `filler_engine_a`; `decompiler/get` returned generated source containing its declaration and body, without `halt_missing`. The GZF integration test additionally checks `update_entity_pointer`'s saved parameters and external tail call, and `qsort`'s four typed parameters.
- **Focused backend build:** `build.bat rpc` succeeded after the two resolved initial failures; successful build duration was approximately 80 seconds.
- **Focused backend integration test:** `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` passed. The command took approximately 198.6 seconds including build/reconfiguration; three registered CTest entries completed, with 57.26 seconds total CTest time and the target RPC integration case taking 56.62 seconds.
- **Frontend E2E:** `pnpm exec node tools/run-real-e2e.mjs --test-file project-migration.test.js` passed 1/1 test. Start/end timestamps were 2026-10-22 09:43:15.121Z and 09:45:31.852Z (about 136.7 seconds). The runner's `pnpm exec tsc -p e2e/tsconfig.json`, frontend build/package, and VS Code UI test all passed. Artifact directory: [`re-vscode/test-artifacts/e2e/2026-10-22T09-43-15-115Z-47944`](../re-vscode/test-artifacts/e2e/2026-10-22T09-43-15-115Z-47944).
- **Full backend tests, as requested earlier in this task chain:** `build.bat all --test` ran all 63 registered tests: 60 passed, and 3 analyzer tests were Not Run because their executables did not link after the PDB errors. The CTest portion took 1,161.34 seconds. After targeted PDB cleanup, `build.bat analyzer --test` passed all 31 analyzer tests in 13.08 seconds total (8.61 seconds CTest). Thus all 63 cases passed across the full run and recovery run; the complete 63-case workflow was not repeated as one clean invocation.
- **Diff checks:** `git diff --check` passed in both backend and frontend worktrees.
- No failed runtime RPC remained in the final live verification. The successful live operation IDs were migration `op_617384fed0624321835e6b3478cb1955` (trace `e0a745fe9eb716ad782765bca9416a52`), type search `op_ad8359db020e4cb881b94b662c7e8e07` (trace `c893617f09682a9781e2f7747d5c73bb`), and function search `op_385e4a2d2e8248e39df260e23a358acf` (trace `2e8b44490fb6682f4d190e69fbfa26fb`). The successful status request was `op_6c13f624a0854a53b260afa357c4cfbc` (trace `38dd3725f61d434fa10eca86084aeda5`).

## Performance and Process Reflection

- Measured wall-clock span from report creation to final diff review: **62 minutes 43 seconds**. This includes the explicitly requested full backend suite and the real-ready frontend launch.
- Measured long command durations: successful focused RPC build about **80 seconds**; focused RPC test command about **198.6 seconds**; frontend E2E **136.7 seconds**; final real-ready launch about **113.6 seconds**; analyzer recovery build/test **13.08 seconds**; and full CTest execution **1,161.34 seconds**. These measured durations total at least **28 minutes 23 seconds**, excluding the full-build/link phase, failed retries, runtime RPC work, and shorter inspections.
- Time spent investigating and editing was approximately **15-20 minutes combined** based on the command and report timeline; exact per-activity timing was not separately logged. Most elapsed time beyond that was synchronous build/test execution and tool wait time. The full suite was intentionally run because the user had explicitly requested all backend tests in the preceding task turns; focused RPC and E2E checks provided faster feedback before that broad milestone.
- The standalone TypeScript invocation and first RPC build were avoidable retries: use the E2E project's `tsconfig` directly and close the task-owned backend before a link step that replaces loaded DLLs. The full-suite PDB recovery required one focused analyzer rerun and was less costly than rebuilding every target from a clean tree.
- No parallel agents, worktree conflicts, rebases, or duplicate implementations occurred. The task stayed in the existing paired worktree.

## Final Outcome

- Fixed the Global Search projection gap that hid compactly imported GZF datatypes and added backend and frontend regression coverage.
- Verified that a fresh real-ready session can migrate the archive, find the `Entity` structure and imported functions, and obtain generated decompiled source for a selected function through the live RPC-backed project.
- The focused migration integration checks cover `update_entity_pointer` tail-call flow and `qsort` signature parameters. All 63 backend test cases passed across the initial full run and analyzer recovery run; the full 63-case workflow was not rerun as a single clean invocation.
- The real-ready VS Code session remains open with the fresh backend so the user can continue checking the project.
- No known runtime failure remains from this verification. Type text search scans the compact imported type records in bounded pages; it retains an ID/name lookup to support searching fields by referenced type name, so auxiliary name-index memory scales with the number of imported types.
