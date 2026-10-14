# qsort Snapshot RPC Failure

## Task Statement

Refine snapshot recording in services/debugger/win_ttd/analysis so it works for a broad range of functions and runs quickly. First make qsort at FUN_140002200 produce a snapshot that explicitly shows an unsorted input array and its sorted output, and add those exact arrays to runtime/rpc/tests/backend_service_snapshot_tests.cppm. Verify the live failure identified by operation op_48eb86df-e411-4da1-9279-5f4cbc5d67da in Grafana.

Select 50 other functions from tests/integration/reports/native-function-report-generation whose executions are present in TTD traces. Record and inspect a snapshot for every selected function. Add coverage for a few interesting CRT or other functions that call imported external APIs such as Kernel32; implement external-import support if it is missing. If snapshot recording is slow, optimize it and rerun the complete snapshot test set.

Work in a separate paired backend/frontend worktree. Start the frontend with dev:extension:real:ready and use runtime/rpc/rpc-agent.bat to create and inspect a live qsort snapshot.

The user attached a screenshot of the ReCode function editor for FUN_140002200. It shows the generated prototype void_t __cdecl qsort(void_t* param_1, uint8 param_2, uint8 param_3, PdbFunctionType_4219 *param_4), with the caret near __cdecl qsort; the body begins with pointer/count checks. This is relevant evidence for the ABI investigation.

## Execution Timeline

- 2026-10-14 11:06:59 UTC — Started the task and created this report in the isolated worktree.
- Created the paired snapshot-analysis backend/frontend worktree with scripts/create_agent_worktree.bat.
- Queried the user-provided Grafana operation. Tempo showed a 185.7 ms traceTestSnapshot/create span that returned unsupported_abi for parameter ordinal 0, a pointer of width 8; no snapshot was created.
- Implemented pointer-root and callback identity support, improved P-code address proof and array-range capture, and added explicit qsort array assertions and SDK callback tests.
- Started dev:extension:real:ready in the isolated frontend. A live qsort RPC then created one snapshot; its input and output arrays and comparator identity were checked.
- Selected 50 other report functions proven present in the checked-in TTD trace. A live RPC batch created 50 snapshots, and all 50 files passed structural and hermeticity checks.
- The complete snapshot filter initially exposed one unrelated-but-included runtime-patch adapter test failure: large-project source generation had deferred the selected function's canonical source. Added a single-function materialization fallback.
- Rebuilt and reran the full snapshot filter: all 38 tests passed. After a final brace-only control-flow clarity edit, reran the focused qsort, 50-function, and runtime-patch tests successfully.
- Closed the temporary isolated Extension Development Host after live RPC validation and final build checks.
- Final report update: approximately 2026-10-14 13:37 UTC, about 2 hours 31 minutes after task start.

## Implementation Details

- [function_test_snapshot.cppm](../core/domain/function_test_snapshot.cppm) and [trace_test_snapshot.cppm](../core/contracts/trace_test_snapshot.cppm) add a portable function-pointer value with stable module/RVA identity and record direct callback arguments in the extraction result.
- [trace_test_snapshot_json.cppm](../services/debugger/win_ttd/analysis/trace_test_snapshot_json.cppm) serializes callback identities without process addresses. The schema minor version advances to 4; callback return values remain explicitly unsupported by validation.
- [trace_test_snapshot_model.cppm](../services/debugger/win_ttd/analysis/trace_test_snapshot_model.cppm) captures callback arguments and checked dynamic array offsets, including count-times-element-size expressions. It reserves bounded opaque pointer roots only when P-code proof requires them.
- [trace_test_snapshot_proof.cppm](../services/debugger/win_ttd/analysis/trace_test_snapshot_proof.cppm) scopes Sleigh unique temporaries to their owning instruction, recognizes MSVC alignment NOPs, accepts proven 64-bit opaque data pointers and callbacks, composes checked dynamic offsets, and restores the entry stack-pointer fact after modeled CALL return-address pushes. These changes let qsort's array accesses and comparator calls be proven without treating arbitrary integers as pointers.
- [trace_test_snapshot_replay.cppm](../services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm) resolves concrete observed memory accesses against argument roots and limits callback entry reads to the ABI pointee and observed effect ranges. This avoids reading a conservative 64 KiB root at every comparator invocation.
- [snapshot_test_runtime.cppm](../sdk/patch/snapshot_test_runtime.cppm) materializes stable callback identities through cached executable trampolines and verifies callback arguments at direct mock boundaries. [patch_sdk_tests.cppm](../sdk/patch/tests/patch_sdk_tests.cppm) covers an in-place sort and stable callback identity.
- [backend_service_snapshot_tests.cppm](../runtime/rpc/tests/backend_service_snapshot_tests.cppm) asserts qsort input bytes for [41, 7, 23, 9, 18], output bytes for [7, 9, 18, 23, 41], comparator identity, and comparator array offsets.
- The snapshot test module already contained focused external-import coverage for GetTickCount, GetSystemTimeAsFileTime, LocalAlloc, a two-object LocalAlloc graph, and a terminal GetCurrentProcessId transfer. The imported-call adapter already supported the needed Kernel32/KernelBase cases, so I reused those tests instead of adding duplicate fixtures. The live 50-function run also confirmed KERNEL32.DLL calls in several snapshots.
- [backend_service.cppm](../runtime/rpc/backend_service.cppm) now materializes only the selected function source when runtime-patch artifact creation needs a canonical file but whole-project generation is deferred by the automatic function limit. This fixed the adapter test without starting a full generation pass.
- [analysis README](../services/debugger/win_ttd/analysis/README.md) documents the callback and array-proof behavior.

## Problems and Resolutions

- The supplied operation failed at the target ABI check: parameter 0 was an unresolved eight-byte pointer, so its array root could not be proven. The trace also showed no callback slots captured. Grafana reported 235 PDB candidates with no supported member target. The extractor now accepts a pointer-sized opaque root only when the P-code and observed accesses prove its use, and captures callbacks as stable identities.
- Several focused qsort iterations exposed successive proof gaps: multi-byte MSVC alignment NOPs, instruction-local Sleigh unique varnodes, dynamic pointer arithmetic, and the synthetic CALL return-address push leaving the inferred RSP displaced. Each was addressed and the qsort fixture passed.
- The first complete *Snapshot* run passed 37 of 38 tests. RuntimePatchArtifactRpcCreatesCallbackSourceAndSnapshotAdapter failed because its 3,500-function project deferred whole-tree generation and runtime-patch then required a missing selected source. Setting the environment limit did not affect the test service's default constructor. The RPC now reuses its existing interactive single-function materialization path; the test passes.
- An early build attempt while the live backend was still open failed with Access denied when replacing a loaded DLL. I stopped the backend process started for this task after collecting live RPC evidence, then rebuilt successfully.
- CMake printed module-location disagreement diagnostics during the first broad incremental graph regeneration, but Ninja completed and all selected CTest targets passed.
- The first Grafana query used a TraceQL pipeline where the server required both predicates inside one span filter; correcting the query returned the requested trace. The first PowerShell snapshot-verification command had an unmatched Join-Path parenthesis; simplifying path construction fixed the verifier. Neither command changed repository files.

## Validation

- Grafana operation op_48eb86df-e411-4da1-9279-5f4cbc5d67da resolved to trace 0142783505684592905546dd94c4bdb4. The backend snapshot span lasted 185.7 ms and recorded created_count=0, unsupported_count=1, diagnostic code 3 (unsupported_abi), parameter ordinal 0, pointer width 8. After the P-code and ABI changes, the live qsort call succeeded.
- Launched pnpm run dev:extension:real:ready from the paired frontend worktree; discovered the live backend with runtime/rpc/rpc-agent.bat discover.
- Live qsort RPC operation op_b5e187dc53e04d66bbbb00536fcb3da4, trace 5455832c19c710472ee23730cba0fc20: created 1 snapshot in 50 ms, with no diagnostics. The snapshot contains the exact unsorted input and sorted output arrays, comparator identity test_analyzers_integration.exe+RVA 0x1610, and 10 comparator calls.
- Live 50-function batch operation op_452e8179932d4450ac6039bfc89cd072, trace a2cf95ccc3648756d32e0afc80e7ce40: 50 targets processed and created, zero unsupported invocations, zero target failures, in 98 ms. All 50 snapshot JSON files parsed and passed checks for schema major 1, expected module and RVA, normal_return, hermetic=true, empty diagnostics, and presence of arguments, inputs, mockCalls, and expectedOutputs. Total snapshot file size was 180,362 bytes. The selected Kernel32 snapshots recorded external callees in KERNEL32.DLL.
- Focused qsort build/test: build.bat rpc --test --gtest_filter=AdditionalAnalyzerSnapshotExamples.SnapshotCreationExampleQsortFunction passed. The runtime RPC CTest target reported success; CTest took 21.92 s.
- The 50-function integration test independently mined the 356-report catalog against the checked-in TTD trace, required execution evidence for all selected entries, created and validated all 50 snapshots, and passed in 19.611 s.
- Runtime-patch adapter regression: it failed twice before the fallback (2.984 s and 2.986 s including the environment-limit retry), then passed after the fix (one test in 2.810 s).
- Full snapshot suite command: build/runtime/rpc/tests/recode_runtime_rpc_tests.exe --gtest_filter=*Snapshot*. The initial run took 154.522 s and passed 37/38; the final run took 150.813 s and passed 38/38. This covers 16 BackendServiceIntegrationTest cases, 19 external and native snapshot examples, and three supporting RPC/runtime suites.
- Final focused wrapper command included qsort, the 50-function integration test, and the runtime-patch adapter test. All three CTest executables passed; the runtime RPC test target took 36.94 s and total CTest time was 36.99 s.
- build.bat rpc after the implementation took about 111.8 s wall time and completed its three selected CTest executables in 7.47 s. A subsequent focused rebuild/test after the final brace-only edit took about 94.6 s wall time.
- git diff --check passed. No formatter or static-analysis tool was run, per repository instructions. No full-project test suite was run; the complete snapshot filter and directly relevant focused tests were run.

## Performance and Process Reflection

Total wall-clock duration was about 2 hours 31 minutes from the report start to final update. A stopwatch was not used for work categories; estimates from the task timeline are approximately 73 minutes for Grafana/source investigation, 60 minutes for implementation and diff review, 14 minutes for build/test/RPC execution and waiting, and 3 minutes for worktree/report administration. Measured longer validations were the initial full snapshot run at 154.522 s, the final full snapshot run at 150.813 s, the 50-function integration test at 19.611 s, the first focused RPC build at about 111.8 s, and the final focused wrapper run at about 94.6 s.

The large C++ module graph was regenerated once because snapshot module interfaces changed; subsequent builds were incremental. Keeping the ready-mode backend open prevented replacement of a loaded DLL, so collecting live evidence before stopping that owned process avoided repeated build failures. The first full filtered suite's one failure identified a separate single-source materialization defect, which was fixed before the final suite. The final focus run verified the last control-flow edit without repeating the full 151-second suite because that edit only made existing conditional scope explicit and did not change behavior.

## Final Outcome

Completed in the isolated paired worktree. qsort snapshots now preserve the unsorted input and sorted output arrays and replay comparator callbacks through stable identities. All 50 selected trace-executed report functions produced valid snapshots in both the integration sweep and live RPC batch. Kernel32/KernelBase import snapshots are supported for the existing allowlisted API signatures and their tests pass. All 38 snapshot-filtered tests pass.

Known limits remain explicit: replay is Windows x64 focused; dynamic memory roots and ranges are bounded; function-pointer returns are unsupported; external imports are supported through the existing Kernel32/KernelBase allowlist rather than arbitrary DLL signatures.
