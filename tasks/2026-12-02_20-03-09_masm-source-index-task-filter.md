# MASM Section Index and Task Queue Visibility

## Task Statement

Fix MASM section source indexing so Entity Dependents can find every generated `.asm`/`.inc` section file that contains a selected project entity. This must work for all relevant entity kinds, including global variables, functions, and data types, while reusing the existing SQLite source-file and dependency tables and query path used for generated `.cpp`/`.h` files. Also add the MASM section regeneration task kinds to the Task Queue task-type filter and show the concrete section file path in task history.

The user attached screenshots showing Entity Dependents for `engine_banner` listing only `globals/rdata/_global/default.cpp` and `.h` even though `asm/rdata.asm` emits the global. The Task Queue screenshot showed the task-type filter without MASM section regeneration entries. The user later clarified that the section index must cover all entity kinds, not only globals.

## Execution Timeline

- 2026-12-02 20:03:09 UTC - Started the task in the existing paired worktree and created this report.
- 2026-12-02 - Inspected the project’s Global Search dependency IDs, MASM section publication, unified source dependency index, Task Queue RPC filters, and the user’s existing migration-project SQLite projection read-only.
- 2026-12-02 - Found that section publication already indexes function and data-type dependency edges, but global reverse lookup used two different IDs: section rows stored the project symbol ID while Global Search/Entity Dependents queried the address-backed `global.<space>.0x<offset>` ID.
- 2026-12-02 - Added the address-backed global alias edge, bumped the MASM section generation fingerprint so current outputs can be republished, included section paths in durable task names, added frontend task filters, and added regression assertions for global, function, and data-type dependents.
- 2026-12-03 - Ran focused backend and frontend checks. The user’s requested no-PDB integration profile and full RPC test link were blocked by an already-running VS Code development host holding `recode-backend.exe` and a shared DLL open.
- 2026-12-03 - Ran formatting and diff checks; corrected formatting in the new Task Queue test.

## Implementation Details

- In [backend_source_rpc_masm_data_sections.cppm](../runtime/rpc/backend_source_rpc_masm_data_sections.cppm), added `global_symbol_dependency_id` to produce the same address-based identity used by Global Search. During existing section dependency collection, a resolved global now publishes both its project symbol ID and its address-backed alias as `global_symbol` edges. The alias is added at most once per global per section generation. This keeps lookup in the existing unified SQLite source dependency index; it creates no separate MASM index.
- Existing `add_target_dependency` logic already indexes resolved function IDs and global project IDs for emitted labels, references, relocations, imports, and unresolved fields. Existing type-closure traversal indexes each root and nested `data_type`, structure-field, enum-value, function-parameter, and namespace dependency. Regression assertions now exercise global, function, and data-type lookups and require an `asm/` dependent result.
- In [project_session.cppm](../runtime/project/project_session.cppm), changed the section input fingerprint from v4 to v5. This prevents old completed publications (which lack the newly added global alias) from being treated as current and allows normal queue refresh/regeneration to republish them. Also changed durable task names to contain the actual artifact path, e.g. `asm/data.asm` and `asm/rdata_part_2.inc`.
- In [project_tests.cppm](../runtime/project/tests/project_tests.cppm), asserted that queued MASM section tasks expose an `asm/` path and that part tasks end in `.asm` or `.inc`.
- In the paired frontend checkout, updated [contracts/src/index.ts](../../re-vscode/contracts/src/index.ts) with `regenerate_masm_data_section` and `regenerate_masm_data_section_part`. [TaskQueueViewer.tsx](../../re-vscode/webview/src/components/TaskQueueViewer.tsx) routes these filters to `masm_generation` and offers separate filter labels for the `.asm` coordinator and `.asm/.inc` part tasks. [taskQueueViewer.test.tsx](../../re-vscode/webview/tests/taskQueueViewer.test.tsx) verifies that each filter makes the correct queue request and renders the task name containing its section path.
- Kept the user’s pre-existing frontend `package.json` edit intact; it configures fresh output directories for the requested analyzer integration profile.

## Problems and Resolutions

- **Address identity mismatch:** Read-only inspection of the user’s migration project confirmed section edges existed under project IDs such as `Symbols:...`, but no edge existed for Global Search’s `global.ram.0x14000C290` key. Added the address-backed alias to the same dependency rows. The migration project itself was not modified.
- **Profile and full RPC link blocked by active process:** `recode-backend.exe` and `abseil_dll.dll` are held by the active `recode-backend.exe` process (PID 39712) for the open development host. The requested `pnpm dev:extension:test_analyzers_integration_no_pdb` reached and passed frontend build, then stopped at backend build because those files could not be replaced. The launch/profile phase did not run and did not create its new output project. A direct RPC test target build compiled the changed RPC module and then failed linking for the same locked executable. The process was left untouched.
- **Prettier check:** The initial check reported formatting only in the added test. Ran Prettier on that file and repeated the check successfully.
- **Standalone Ninja invocation:** Running the object target without the Visual Studio developer environment failed to locate `stdarg.h`; retrying with `VsDevCmd.bat` compiled the changed MASM source module but Ninja proceeded to link the global backend target, where the active-process lock caused LNK1104. This is an environment/target-graph limitation, not a C++ compile diagnostic.
- **Extra source-object retry setup:** A later attempt to wrap only the integration-test compiler command in a temporary `.cmd` was rejected by the command runner before execution. No repository file was changed by that attempt. The test target’s integration source had compiled successfully in the earlier direct compiler-command invocation recorded in the task session; the full executable could not be linked or run while the development host held the backend binary.

## Validation

- Passed `pnpm --filter @recode/webview typecheck` (10.9 s).
- Passed `pnpm --filter @recode/webview test -- taskQueueViewer.test.tsx -t "Regenerate MASM section"` (both new cases passed).
- Passed `pnpm --filter @recode/webview test -- taskQueueViewer.test.tsx` (12/12 passed; Vitest reported 5.55 s). An earlier run during native compilation hit the pre-existing MASM companion test’s 5 s timeout; the retry passed. The focused file suite was used instead of the full frontend suite because only the Task Queue contract/view changed.
- Passed `build.bat project --test --gtest_filter=ProjectRuntimeTest.QueuesDataLikeSectionsOnTheBoundedMasmLane` (1/1 test; CTest 2.26 s, total build invocation about 130 s including initial compilation). It verifies MASM section task names expose `.asm`/`.inc` artifact paths.
- Changed `backend_source_rpc_masm_data_sections.cppm` compiled successfully as part of the RPC build before its later link step failed on the locked executable. The modified RPC integration test source also compiled successfully through a direct compiler invocation; the RPC test executable could not be linked/run due to the same lock.
- The requested `pnpm dev:extension:test_analyzers_integration_no_pdb` was run. Frontend build passed; backend build failed because the active development host held required output binaries. No generated profile output was produced, so generated-project boundary checks from that profile remain unverified in this run.
- Passed `pnpm exec prettier --check contracts/src/index.ts webview/src/components/TaskQueueViewer.tsx webview/tests/taskQueueViewer.test.tsx` after formatting the new test.
- Repeated the focused Task Queue suite after the formatting change: `pnpm --filter @recode/webview test -- taskQueueViewer.test.tsx` passed 12/12 (Vitest 2.65 s; command 3.55 s).
- Passed `git diff --check` in both the backend and frontend worktrees.
- Failed checks were not repeated as broad suites: the RPC test/profile failures share the same external file-lock cause, and broad builds would repeat the lock without yielding more evidence. No database or project-open latency query path was changed; the existing indexed, bounded source-dependents query and unified SQLite tables remain in use.

## Performance and Process Reflection

- Wall-clock task duration from the recorded 2026-12-02 20:03:09 UTC start to final verification at 2026-12-02 20:43:26 UTC was about 40 minutes. Precise active editing versus investigation time was not separately instrumented; estimates are unavailable and are not presented as measurements.
- Focused frontend typecheck took 10.9 s; the final focused TaskQueueViewer test file reported 2.65 s (the earlier passing retry reported 5.55 s). Focused backend project queue test reported 2.26 s of CTest time, while its initial native build invocation took about 130 s. Repeated broad compilation was avoided after the profile and RPC link both hit the same process lock.
- The first focused frontend test invocation overlapped native compilation and hit one pre-existing 5 s test timeout; a retry passed. Prettier initially failed on the new test formatting and passed after one formatting pass.
- No parallel agents or worktree conflicts were used. The existing paired backend/frontend worktree was used as required by the task’s context. One isolated compiler-command retry was rejected by the runner before execution; it cost setup time but changed no files.
- For a similar change, checking active output-binary locks before starting the long profile build and running its required profile only after the backend host is stopped would avoid the repeated link failure. The implementation and validation otherwise used narrow test targets and existing indexes, without introducing broad project scans or additional persistent indexes.

## Final Outcome

- Implemented reverse lookup of MASM section dependencies for address-backed globals while preserving project-ID dependencies and existing shared SQLite source-index tables.
- Confirmed and added regression coverage for globals, functions, and data types.
- Added MASM section task kinds to Task Queue filtering and concrete `.asm`/`.inc` paths to task-history labels.
- Focused frontend checks and backend queue-task check passed. The requested no-PDB integration profile and full RPC integration execution remain unverified because the open development host holds shared backend output files. Rerun those checks after the host releases the binaries; the current implementation work is otherwise complete.
