# Local `int8` Type Assignment RPC Error

## Task Statement

Investigate the failed attempt to change a local variable's type to `int8` (approximately `int64_t`) in `snapshot_pointer_retarget`. The user supplied operation ID `op_36f12277-2132-46fd-8b12-5d797c2c9cce` and asked to inspect the operation, determine the cause, and add a test if the problem can be reproduced. The attached screenshot shows `snapshot_pointer_retarget` returning `uint4`; its local declaration `int4* piVar1;` is highlighted, and the body reads a 32-bit field at offset `+8`.

## Execution Timeline

- **2026-10-11 22:56:48 UTC:** Started the investigation in the isolated backend/frontend worktree pair at `C:\RE\wt\local-variable-symbols`.
- Queried the supplied operation's trace and correlated it with backend logs. Confirmed that `source/setSymbolType` escaped through the local-symbol type mutation span and was returned as JSON-RPC `-32602`; the log body did not include the original exception text.
- Checked `rpc-agent.bat discover`; no live backend instance was available. Added a focused RPC integration test against the existing PDB-backed snapshot fixture instead of mutating a user project.
- Ran the focused test before the fix. It reproduced the error and exposed the exact invalid-parameter message and local identity.
- Updated mapped-unique storage selection, the focused regression, and the RPC/port documentation.
- Rebuilt and reran the same focused test successfully, then reviewed the diff and ran `git diff --check`.
- **2026-10-11 23:14:12 UTC:** Finished implementation and validation. Total elapsed wall-clock time was approximately **17 minutes 24 seconds**.

## Implementation Details

- [`runtime/rpc/service/source/mutations.cppm`](../runtime/rpc/service/source/mutations.cppm): permit type recovery from `unique` address space only when the local identity is mapped and its provenance includes a non-empty `firstUseAddress`. Dynamic-only unique values remain excluded. Stack storage remains preferred.
- [`runtime/rpc/tests/backend_service_snapshot_tests.cppm`](../runtime/rpc/tests/backend_service_snapshot_tests.cppm): add `SnapshotLocalTypeAssignmentAcceptsInt8ForPointerLocal`, which resolves `piVar1` from generated source-map data, asserts that its identity is `mapped.unique`, assigns `type.int8` through `source/setSymbolType`, and verifies that regenerated code declares `int8 piVar1;` instead of `int4* piVar1;`. It closes the isolated test project to discard the process-local overlay.
- [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm): route the new regression to the expanded PDB-backed snapshot fixture.
- [`runtime/rpc/API.md`](../runtime/rpc/API.md) and [`services/decompiler/GHIDRA_PORT.md`](../services/decompiler/GHIDRA_PORT.md): document mapped unique-space locals with first-use scope as supported while retaining the dynamic-only and split-storage limitations.
- Generalized the snapshot test cleanup guard from prototype-only restoration to fixture-state cleanup so the new test can reliably close its temporary project. Existing restoration call sites keep the same behavior.

## Problems and Resolutions

- **Root cause:** `piVar1` has the stable identity `function-5368715328.local.36.mapped.unique.36608.8.ram.5368715352`. The RPC mutation searched for storage but rejected every `unique` space entry, treating this mapped HighSymbol as a dynamic-only temporary. It then returned `The selected local variable has no mapped storage for native type recovery: ...`.
- **Resolution:** mapped `unique` storage is now eligible when accompanied by mapped identity and first-use scope. The existing native `VariableDescription` provider receives that storage and scope so native type recovery can rebuild the function with the assigned type.
- **Runtime trace limitation:** the supplied trace ID was `4d2ad716dd45b932affab440ae5d3748`. It showed `source/setSymbolType`, an uncaught exception in `source.local_symbol.type`, and JSON-RPC `-32602`, but contained no exception text. Loki held only the generic `JSON-RPC request failed` line. The focused fixture test supplied the concrete error.
- **Live session:** no active backend was listed by `rpc-agent.bat discover`, so the original project was not changed. The isolated test reproduced the same function/local path.
- **Search retry:** an initial recursive `rg` across several worktrees traversed generated dependencies and produced excessive output; it was interrupted after about 10 seconds and replaced by narrow searches. One initial Ghidra source path guess was also invalid; neither attempt changed files.
- **Build diagnostics:** the focused rebuild printed CMake module-location disagreement diagnostics for `analyzer_pdb_universal` and `analyzer_demangler_microsoft`. The build continued, linked the test executable, and returned success.

## Validation

- **Focused command, first run:** `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SnapshotLocalTypeAssignmentAcceptsInt8ForPointerLocal`. Elapsed approximately **187.7 seconds**. Build succeeded; the single selected RPC integration case failed as expected with the mapped-unique storage diagnostic above. The build also launched two patch SDK CTest entries, but the GoogleTest filter matched zero cases in those binaries.
- **Focused command, after the fix:** same command, run a second time. Elapsed approximately **71.7 seconds**, including about **3.0 seconds** for CTest execution. The selected `recode_runtime_rpc_tests` executable passed. The two patch SDK CTest entries again matched zero cases because they do not contain the selected GoogleTest; their CTest entries are not counted as behavioral coverage. This validates the selected GoogleTest case only; it does not run the full RPC suite.
- **Diff validation:** `git diff --check` passed.
- No full E2E or full project test suite was run; validation stayed focused on the reproduced RPC path.

## Performance and Process Reflection

- Total wall-clock duration: approximately **17 minutes 24 seconds** (from the report creation timestamp to final validation).
- Estimated time allocation: approximately **8 minutes** for trace/source investigation and reproduction setup, **2 minutes** editing, **4 minutes 20 seconds** waiting for the two build commands, and the remaining **3 minutes 4 seconds** for result review and report updates. These are estimates; command durations are measured from the runner, while active reasoning time is not separately instrumented.
- The focused build/test command ran **twice**. The first run intentionally established the failure; the second confirmed the fix. The first run took about 3 minutes 8 seconds and its selected GoogleTest took about 1.60 seconds. The second run took about 1 minute 12 seconds; CTest took 3.00 seconds total (selected RPC test 2.83 seconds; the patch entries took 0.02 and 0.15 seconds but each matched zero cases).
- The initial RPC build recompiled approximately **314 tasks** after changes in the snapshot test dependency graph. The retry reused the build and rebuilt the changed RPC/test targets incrementally.
- Full E2E was intentionally skipped because the focused RPC integration test exercises the reported mutation path and the user had requested focused validation in the ongoing task context.
- No agent/worktree conflicts, rebases, or blocked files occurred. The broad recursive search cost roughly 10 seconds; limiting searches to known modules from the beginning would have avoided that retry.

## Final Outcome

The reported `int8` assignment failure is reproduced and fixed for mapped `unique`-space locals carrying first-use scope. The focused RPC regression passes and checks regenerated source text. Dynamic-only and split-storage local type assignment remain unsupported; process-local overrides still live only for the open project session. No live RPC instance was available, and no full E2E suite was run.
