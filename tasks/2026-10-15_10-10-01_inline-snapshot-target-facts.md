# Inline Snapshot Target Facts Report

## Task Statement

Remove `core/contracts/snapshot_target_facts.cppm` and move the ABI and callee fact types it defines into the runtime RPC backend, where they are used. Update module registration and documentation, preserve snapshot schema preparation behavior, and validate the affected C++ targets.

## Execution Timeline

- 2026-10-15 10:10:01 UTC - Started the follow-up cleanup in the existing `snapshot-analysis` worktree and created this report.
- 2026-10-15 10:10:30 UTC (approx.) - Confirmed the three fact types are consumed only by `runtime/rpc/backend_service.cppm`; moved them into that module's private snapshot-facts namespace and updated its type references.
- 2026-10-15 10:11:10 UTC (approx.) - Removed the deleted contract from the core module list and aggregate export, and removed its documentation section.
- 2026-10-15 10:12-10:16 UTC (approx.) - Rebuilt the core target and ran its registered tests, then compiled the RPC dependency closure in an isolated build directory because the worktree build output is held by a running backend.
- 2026-10-15 10:17:43 UTC - Completed reference scans, fixed the README EOF whitespace found by `git diff --check`, staged the removal so it cancels the earlier staged addition, and reviewed the final staged diff.

## Implementation Details

- Moved `SnapshotAbiTypeFacts`, `SnapshotCallTargetFacts`, and `SnapshotTargetFacts` into the private `snapshot_facts` namespace in [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm). The field meanings and ABI/callee semantics remain unchanged; the records are now local to the RPC orchestration module that combines them before schema preparation.
- Removed the module from [`core/CMakeLists.txt`](../core/CMakeLists.txt) and [`core/contracts/contracts.cppm`](../core/contracts/contracts.cppm), then deleted `core/contracts/snapshot_target_facts.cppm`.
- Updated [`core/contracts/README.md`](../core/contracts/README.md) to describe the recorder boundary without presenting RPC-only target facts as a core contract.

## Problems and Resolutions

- The target facts had been staged as a newly-added file by the preceding task. Staging its deletion canceled that addition, so the combined change has no `snapshot_target_facts.cppm` entry.
- The first `git diff --check` found an extra blank line at the end of `core/contracts/README.md`; the trailing whitespace was removed and both the worktree check and final staged check passed.
- `build.bat core --clean --test` printed access-denied warnings for DLLs and `recode-backend.exe` held by the existing backend process. The script continued, rebuilt the core target, and returned success; the RPC build used an isolated output directory and also completed successfully.

## Validation

- `.\build.bat core --clean --test` - run once; completed successfully in approximately 76.7 seconds. The registered `core_domain_tests` suite passed 1/1 test executable (0.28 seconds reported for the executable; 2.08 seconds total CTest time). The clean configure/build refreshed the changed C++ module target graph.
- `$env:RECODE_BUILD_DIR = Join-Path $env:TEMP 'recode-snapshot-removal-rpc-build'; $env:RECODE_SOURCE_ROOT = Join-Path $env:TEMP 'recode-snapshot-removal-rpc-publish'; .\build.bat rpc` - run once; RPC and its dependencies compiled and linked successfully in approximately 140.7 seconds. This was a build check; the RPC mode was not run with tests enabled.
- `git diff --check` - first run reported the README EOF blank line; after correction, a second run passed. `git diff --cached --check` also passed after staging.
- Searched the repository twice with `rg -n "snapshot_target_facts|core::contracts::Snapshot(AbiType|CallTarget|Target)Facts" --glob '!tasks/**' .`; both searches returned no code/documentation references (exit code 1 because there were no matches).
- Final status contains no `snapshot_target_facts.cppm`; the three types and all their uses compile from the private runtime RPC namespace.

## Performance and Process Reflection

- Total wall-clock duration was approximately 7 minutes 42 seconds, from 10:10:01 to 10:17:43 UTC. Build/test commands accounted for approximately 3 minutes 37 seconds: 1 minute 17 seconds for core clean-build plus tests and 2 minutes 21 seconds for RPC compilation/linking. The remaining approximately 4 minutes 5 seconds covered inspection, edits, documentation/report updates, final review, and command/tool overhead; these are combined estimates rather than separately timed editor intervals.
- Each build command was run once. Core clean rebuild was justified by the removed module changing the CMake target graph; RPC compiled its broader transitive dependency closure in the isolated build tree. No full-project build/test suite was run.
- `git diff --check` was run twice because the first identified a fixable EOF whitespace issue; the final staged check ran once. The obsolete-reference search ran twice and found none.
- No parallel agents or worktree conflicts were used. Reusing the worktree build directory was avoided for RPC because the live backend held output files; using the existing isolated build directory avoided stopping that process. For a similar cleanup, the isolated RPC build could be configured before editing to shorten final verification time.

## Final Outcome

- Removed the core snapshot-target-facts module and moved its three data types into runtime RPC implementation scope, preserving field semantics and schema preparation behavior. Updated core module registration, aggregate exports, and contract documentation. Core tests and RPC compilation passed; no remaining risks specific to this move were identified.
