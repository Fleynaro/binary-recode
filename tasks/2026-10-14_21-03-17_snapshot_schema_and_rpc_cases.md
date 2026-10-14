# Task Execution Report: Snapshot Schema Export and Runtime Case Restoration

## Task Statement

Continue the snapshot recorder integration in the existing isolated backend/frontend worktree. Persist the prepared snapshot schema beside every RPC snapshot and make the snapshot reference it using a safe relative path. The exported schema must explain the captured state, including module-relative global locations and callee routes.

Restore every scenario from the earlier, larger `runtime/rpc/tests/backend_service_snapshot_tests.cppm` suite while retaining the current High-Pcode-to-schema RPC flow. Compare complete snapshot and schema JSON documents against reviewed files under `runtime/rpc/tests/snapshots`. Keep the qsort input/output array case and the 50 trace-backed native-report function case covered, and run the complete focused snapshot test set.

The user attached a screenshot of a snapshot JSON showing `layout.objects`, aliases, cells, `base`, `finalDelta`, and `leave.values`. The user explained that the recorded snapshot did not show its schema, making globals and other captured memory hard to identify, and requested an adjacent schema artifact with a relative link.

## Execution Timeline

- 2026-10-14 21:03:17 UTC — Started in the existing `snapshot-analysis` worktree and created this report before implementation work.
- 21:04 UTC — Compared the current RPC path and recovered the earlier integration cases from the repository history.
- 21:08 UTC — Added serialization for the prepared recording schema, a relative `schemaPath`, and content-addressed schema filenames.
- 21:11 UTC — Added the published recording-schema JSON Schema and extended integration helpers to compare full snapshot and schema documents.
- 21:15 UTC — Restored the 50-function native-report snapshot case and began focused RPC validation in the alternate build tree.
- Later validation found that the shared integration project could make a callee schema appear only after a preceding test analyzed that function. Added a fixed preparation set for the snapshot fixture functions.
- Final full snapshot rewrite and verification both passed; final qsort and schema-link checks completed at approximately 23:23 UTC. Total elapsed wall time was about 2 hours 20 minutes.

## Implementation Details

The RPC persistence path writes the complete, address-free prepared recording schema beside the snapshot. The schema filename is derived from its contents, and the snapshot stores the sibling filename in `schemaPath`. The schema explains target/callee identities, ABI, bounds, roots such as module symbols and RVAs, memory cells, pointer steps, and read/write roles. See [backend_service.cppm](../runtime/rpc/backend_service.cppm), [snapshot_json.cppm](../services/test_snapshots/snapshot_json.cppm), and [recording-schema.schema.json](../services/test_snapshots/schemas/recording-schema.schema.json).

The RPC test helper now checks that `schemaPath` is relative, does not traverse outside the snapshot directory, resolves to a JSON schema artifact, and identifies the same target as the snapshot. It compares complete text for the snapshot, readable function-named schema golden, and content-addressed linked schema. The suite retains 19 analyzer examples, 10 focused historical scenarios, the 50-function native-report case, PDB symbol resolution, local-type behavior, and ABI coverage. The set of 24 unique fixture functions is prepared before capture so callee graph availability and resulting goldens do not depend on test order. See [backend_service_snapshot_tests.cppm](../runtime/rpc/tests/backend_service_snapshot_tests.cppm).

The runtime snapshot directory contains 75 snapshot JSON files, 75 named schema goldens, and 57 content-addressed schema artifacts. The global-write schema identifies its root as a module symbol in `test_analyzers_integration.exe` at RVA 96952.

## Problems and Resolutions

- The default build tree had a live backend holding generated files. Validation used the supported `RECODE_BUILD_DIR` override and the focused `rpc_debugger` mode.
- One duplicate rewrite build was accidentally started while the original mode-switch build was still compiling. The duplicate failed after about 11 seconds with MSVC “Permission denied” on `main.cpp.obj`; process inspection showed the first build still owned the tree. The first build was allowed to finish, and later builds were run sequentially.
- The first full `VERIFY` runs failed only for `example_script_asset_size`. A focused prefix run showed that earlier tests had already analyzed `engine::Asset::size`, allowing the snapshot recorder to attach its pointee-effect schema when recording `engine::ScriptAsset::size`. An isolated run did not have that callee graph. Preparing all 24 fixture functions before the first capture made the analysis state consistent; the complete rewrite and subsequent verify then passed.
- The first patch attempt did not match the exact existing comment text and made no changes. After reading the source context, the corrected patch applied.
- CMake emitted nonfatal module-location diagnostics for analyzer module BMIs during mode switches. The compiler/linker and all relevant test runs completed successfully. The long integration runs also printed periodic OpenTelemetry warning counters; these did not produce snapshot test failures.

## Validation

All build commands used the alternate build tree via `RECODE_BUILD_DIR` and `RECODE_BUILD_SHORT_PATH=1`.

- `services/test_snapshots/build.bat --test --snapshot-mode=rewrite` — passed 2/2 registered CTest tests. CTest took 1.24 seconds; the full wrapper command took about 20.3 seconds.
- `build.bat rpc_debugger --test --snapshot-mode=rewrite --gtest_filter='*Snapshot*:*PdbSymbolResolver*'` — initial full snapshot rewrite passed; runtime CTest took 90.83 seconds.
- The corresponding full `VERIFY` run before order stabilization took 93.81 seconds and failed 39/40 cases at `example_script_asset_size`.
- A targeted `example_script_asset_size` rewrite passed in 4.71 seconds of CTest time. Its immediate duplicate build failed due to the concurrent compile described above.
- The second full `VERIFY` run before the fix took 104.45 seconds and reproduced the same one-case failure. The five-case diagnostic prefix run took 12.67 seconds and isolated the test-order-dependent callee graph.
- After stabilizing fixture analysis, the full rewrite command passed all 40 GoogleTest cases from 8 suites; CTest took 138.39 seconds.
- After switching back to verify mode, the full `VERIFY` command passed all 40 cases; CTest took 135.34 seconds.
- A JSON/link validation script parsed all 75 snapshots and all linked schemas, confirmed that every link is safe and present, and checked that each schema target key matches its snapshot target key: 0 invalid artifacts.
- The qsort snapshot decodes to input `[41, 7, 23, 9, 18]` and leave state `[7, 9, 18, 23, 41]`; its arguments also record count 5 and element width 4.
- `git diff --check` exited 0. Git printed line-ending normalization warnings for modified files; no whitespace errors were reported.
- Formatting, clang-tidy, and unrelated full-project tests were not run, consistent with the repository validation instructions.

The build logs are in the task-specific alternate build tree: [stable full rewrite](../../snapshot-build/full-snapshot-rewrite-stable-analysis.log), [stable full verify](../../snapshot-build/full-snapshot-verify-stable-analysis.log), [pre-fix full verify](../../snapshot-build/full-snapshot-verify-final.log), and [prefix diagnosis](../../snapshot-build/script-asset-prefix-verify.log).

## Performance and Process Reflection

Total wall-clock duration was approximately 2 hours 20 minutes from the report start to final artifact review. Based on milestone timestamps, investigation and source tracing took about 42 minutes, implementation and golden generation about 46 minutes, build/test waiting about 40 minutes, and final review/report work about 11 minutes; these phase allocations are estimates, while the individual CTest durations above came from CTest output.

The runtime snapshot filter was run eight times: two full rewrite runs, three full verify runs, one targeted rewrite, one five-case verify diagnosis, and one duplicate rewrite build that failed before testing. Two full verifies failed before the fixture-order fix; the final rewrite and verify passed. Snapshot-service tests were run once. The JSON-link validation was run after artifact generation and again during final review.

Changing the CMake snapshot mode rebuilt a broad C++ module dependency graph (about 240–278 Ninja actions per switch) before the test executable could run. Separate persistent build trees for `VERIFY` and `REWRITE` would avoid repeatedly recompiling after cache-mode changes. There were no parallel-agent or worktree conflicts; one same-tree duplicate command caused the short compiler-file lock failure above.

## Final Outcome

The RPC snapshot now links to an explanatory adjacent schema through a relative path. All historical snapshot scenarios, the 50 native-report function capture, and the qsort unsorted-input/sorted-output case are represented by complete JSON goldens. The final focused runtime `VERIFY` passed 40/40 cases, all 75 schema links resolve, and the qsort contents are verified as `[41, 7, 23, 9, 18]` before the function and `[7, 9, 18, 23, 41]` after it.

No snapshot-specific test failure remains. Nonfatal CMake BMI location diagnostics and periodic telemetry warning counters were observed during the long integration runs.

