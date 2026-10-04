# Execution Report: Follow-up on `add` Snapshot Rejection

## Task Statement

Continue investigating why a snapshot is still not created for the generated `add` function. Inspect OpenTelemetry operation `op_399b5757-b064-48b6-a0c6-8df26da6a4da`, determine whether `undefined8` is being rejected despite its known eight-byte width, and implement a complete fix with focused runtime/RPC and integration tests. The user notes that `undefined` is still a type and that its size should be sufficient. The user continues to launch the extension through `dev:extension:real:ready`. Do not create or run E2E tests.

The earlier task in this worktree also requires the snapshot to be isolated to the generated C++ implementation and not the original or hooked function; preserve that boundary while diagnosing the ABI rejection.

## Execution Timeline

- 2026-10-04 16:51:16 UTC: Created this follow-up report before continuing the source investigation.
- 2026-10-04: Retrieved the supplied Tempo operation and confirmed one invocation, one unsupported target, zero snapshots, diagnostic code 3, parameter ordinal 0, type kind `unknown`, and width 8.
- 2026-10-04: Traced `add` to the decompiler-source fallback. It builds a typed signature without parameter or return storage, then the snapshot builder assigns the Windows x64 default convention.
- 2026-10-04: Updated the ABI proof to infer positional registers only when storage is absent and the Windows x64 convention is recognized. Explicit locations remain checked exactly. Added inference-count DEBUG telemetry and documentation.
- 2026-10-04: Updated the TTD fixture to model the recovered `add` declaration, including an opaque eight-byte first parameter and a module-global sum output. Added RPC metadata assertions and preserved the negative unresolved-pointer check.
- 2026-10-04: Rebuilt the debuggee fixture, ran focused RPC and TTD integration checks, then reran both after the final telemetry change. Formatting, tidy checks, and final diff checks completed.

## Implementation Details

The real prototype was recovered from decompiler C source. Its `FunctionParameter` entries have nonempty type IDs and correct widths, but the source parser does not create `StorageLocation` values; the target builder supplies the default Windows x64 convention. The ABI proof now fills absent parameter locations by positional RCX/RDX/R8/R9 or XMM index and fills absent scalar return storage in RAX/XMM0. It does not replace explicit storage. This lets p-code global-memory analysis use the same inferred register map while preserving the unknown type as opaque bytes; an unknown value still cannot prove a pointer root. See [`../services/debugger/win_ttd/analysis/trace_test_snapshot_proof.cppm`](../services/debugger/win_ttd/analysis/trace_test_snapshot_proof.cppm), [`../services/debugger/win_ttd/analysis/trace_test_snapshot_model.cppm`](../services/debugger/win_ttd/analysis/trace_test_snapshot_model.cppm), and [`../services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm`](../services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm).

The TTD integration fixture now has no explicit ABI storage on the `undefined8, u32, u32` signature, writes the sum to a dedicated image global, and returns the sum. The test checks raw argument bytes, global output bytes, and continued rejection of an unresolved pointer root. The runtime/RPC integration test verifies the analyzer `add` prototype retains `undefined8` width 8 while exposing no storage annotations. See [`../services/debugger/win_ttd/analysis/tests/trace_test_snapshot_extraction_tests.cppm`](../services/debugger/win_ttd/analysis/tests/trace_test_snapshot_extraction_tests.cppm), [`../services/debugger/win_ttd/tests/data/debugger_snapshot_function.cpp`](../services/debugger/win_ttd/tests/data/debugger_snapshot_function.cpp), [`../services/debugger/win_ttd/tests/data/debugger_debuggee.cpp`](../services/debugger/win_ttd/tests/data/debugger_debuggee.cpp), and [`../runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm).

When any storage location is inferred, replay writes one bounded DEBUG event carrying only the inferred parameter count and a return-storage flag. The behavior is documented in [`../services/debugger/win_ttd/analysis/README.md`](../services/debugger/win_ttd/analysis/README.md) and [`../runtime/rpc/API.md`](../runtime/rpc/API.md). The symbolized fixture executable and PDB were rebuilt from the updated source; incidental `.lib` and compiler PDB changes were restored.

## Problems and Resolutions

- Tempo showed diagnostic code 3 (`unsupported_abi`) at parameter 0 with type `unknown` and width 8. The rejection was not because `undefined8` lacked a type or size: the decompiler-source parser had left all ABI storage vectors empty, and the proof rejected the missing positional register and return-register facts.
- The previous synthetic positive TTD test supplied storage locations manually, so it did not reproduce the real backend's recovered-prototype shape. The revised integration fixture omits those annotations and models the global write shown by `add`.
- The default ABI is inferred only from an accepted Windows x64 convention and only for empty storage. This preserves fail-closed behavior when explicit storage contradicts the expected register, or when a type/width/indirect flag is unsupported.
- `rpc-agent.bat discover` reported no live RPC backend during this follow-up, so a fresh operation in the user's interactive `dev:extension:real:ready` session could not be triggered here. The focused TTD test reproduces the metadata gap directly; relaunching the extension against the updated backend remains the live confirmation step.
- The first formatter orchestration call failed before launching a shell command because its JavaScript used the reserved word `debugger` as a binding; renaming the binding worked. The first broad patch attempt also had a stale test-comment context and changed no file; a narrower patch applied cleanly. Both were under one second and did not affect build/test results.

- Initial `rg` searches also used nonexistent roots (`features` and `NEW`) and one PowerShell wildcard/quote combination that the shell parsed as an invalid path. Each failed in under one second and was rerun against the actual `services/`, `runtime/`, and `core/` directories; no files were changed by those searches.

## Validation

- `services/debugger/win_ttd/tests/data/build.bat` (from its fixture directory): passed and rebuilt the x64 debuggee plus PDB in 2.34 s.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SnapshotTargetMetadataRetainsUndefinedEightAbiWidth`: passed twice. Each invocation passed all 3 selected CTest entries; the RPC integration executable's filtered test passed in 25.26 s and 25.46 s. Total command wall times were approximately 69.6 s and 60.2 s, including the first target-graph rebuild and later incremental rebuild.
- With the installed TTD recorder selected through `TTD_EXE`, `build.bat ttd_analysis --gtest_filter=WinTtdFunctionTestSnapshot.CapturesRecoveredAddAbiAndReportsUnsupportedTargetInOnePass`: passed twice. Each run passed the recorder CTest (0.46 s and 0.40 s) and the filtered analysis CTest (0.62 s and 0.60 s); total command durations were 15.2 s and 25.3 s. The test created the opaque argument/global-output snapshot and kept unresolved pointer dereferencing unsupported.
- `format.bat debugger` passed twice and `format.bat rpc` passed once. Their broad formatter passes touched unrelated comment wrapping in neighboring modules; those unrelated formatting-only changes were restored after review.
- `tidy.bat debugger --check` passed twice with 0 files processed and 35 module consumers skipped. `tidy.bat rpc --check` passed with 2 files processed and 86 module consumers skipped. The wrappers cannot parse MSVC module consumers with `.ifc` files.
- `git diff --check` passed after implementation and after the final telemetry change. Git emitted only the repository's LF/CRLF conversion notices.
- No E2E tests were created or run.

## Performance and Process Reflection

Total wall-clock duration was approximately **30 minutes** from the report start at 16:51:16 UTC to the final update around 17:21 UTC. Estimated from the command timeline, about 11 minutes went to trace/source investigation, 7 minutes to implementation, comments, tests, and documentation, 8 minutes to builds and test waiting, and 4 minutes to formatting, tidy, diff review, and reporting. The estimation includes analysis gaps where no timed command was active.

The runtime/RPC command was run twice (approximately 69.6 s and 60.2 s each); the first included a broad initial RPC graph build. The TTD command was run twice (15.2 s and 25.3 s), and the native fixture build ran once (2.34 s). The RPC GTest itself took about 25.3 s per run; the focused TTD analysis test took about 0.6 s per run. Formatting ran three wrapper passes total; tidy ran three checks total. One broad formatter pass modified unrelated neighboring comments, which were restored after inspection. No parallel agents, worktree conflicts, rebases, blocked files, or duplicated implementation work occurred.

Using a realistic recovered signature with empty storage in the first TTD test run quickly exposed that the previous synthetic setup had masked the missing-metadata condition. The first RPC build was more expensive than the final code delta because its target graph had not yet been populated in this worktree. Future iterations can save time by retaining build outputs, using the RPC test first to validate recovered metadata, and using the filtered TTD test next to validate replay behavior. Tidy remains limited by the wrapper's MSVC `.ifc` support.

## Final Outcome

Complete. The root cause was missing ABI storage annotations on a decompiler-recovered signature, not the absence of `undefined8` width. The extractor now uses the recognized default Windows x64 calling convention to infer only absent positional parameter and scalar return locations, captures the eight-byte unknown argument as raw bytes, and records a bounded DEBUG summary when it uses this fallback. Explicit locations still have to match the proven ABI, and an unresolved unknown value still cannot be dereferenced. Focused runtime/RPC and TTD integration tests pass; the symbolized fixture binary/PDB and module/API documentation are updated. E2E tests were not created or run. Residual check: restart `dev:extension:real:ready` with the updated backend and create a new snapshot operation, because no live RPC backend was available for an interactive rerun during this follow-up.
