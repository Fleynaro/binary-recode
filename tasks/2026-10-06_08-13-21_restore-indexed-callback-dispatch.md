# Execution Report: Restore Indexed Callback Dispatch Coverage

## Task Statement

Restore the analyzer integration fixture's original indexed callback dispatch. Remove the `engine_selected_callback` switch/global indirection and use `engine_callbacks[index & 3U]` at the indirect callsite, preserving the original return behavior. Do not alter the fixture merely to match a limitation in the current snapshot implementation. Add or update production TTD RPC/generated-GTest coverage for the computed `CALLIND` destination, and fix the production snapshot logic so a traced indexed-table call is resolved to its stable same-image module/RVA callee identity. Build the exact analyzer PE, record a fresh trace from that PE, run focused tests and the relevant broader native suite, and update the integration golden if the intentional fixture restoration changes its output. Preserve all existing staged and unrelated worktree changes; do not stage or commit. Do not run VS Code UI/E2E tests.

## Execution Timeline

- 2026-10-06 08:13:21 UTC: Started from the user's explicit paired worktree at `C:\RE\wt\ttd-snapshot-tests` after review showed the callback fixture had been changed from indexed table selection to a mutable global selector.
- 2026-10-06 08:14 UTC: The first fixture patch found the source already restored in the live worktree; preserved that user edit rather than overwriting it. The analyzer executable/PDB still needed rebuilding to match.
- 2026-10-06 ~08:22 UTC: Rebuilt the analyzer PE, disassembled `invoke_callback`, recorded a fresh TTD trace, and confirmed the exact optimized body is `index & 3` -> function-pointer table `LOAD` -> terminal `JMP RAX`.
- 2026-10-06 08:22–09:38 UTC: Extended terminal indirect-tail ABI planning and TTD replay so the runtime-resolved destination maps to a same-image callee identity and ordered tail mock. Updated the RPC regression to check each selector's actual callee RVA, forwarded scalar, callback result, and generated-test rejection case.
- 2026-10-06 09:40 UTC: `build.bat all --test` passed 58/58 CTest targets after the table-dispatch regression and golden were fixed.

## Implementation Details

- Backend: `re/` in the paired worktree; frontend: `re-vscode/`.
- The callback fixture source was already restored by the user before this code pass: `invoke_callback` reads `engine_callbacks[index & 3U]`, returns the callback result unchanged, and `fixture_entry` loops over the table without a switch/global selector. I preserved that behavior and corrected only the fixture comment from `CALLIND` to “indirect destination”, since disassembly shows the compiler's terminal `JMP RAX`. This task adds the production terminal indirect-tail path, stable callee assertions, and a fresh trace; the tracked `.exe`/`.pdb` were rebuilt from the restored source.
- Relevant implementation/test paths: [`services/analyzers/tests/data/test_analyzers_integration.cpp`](../services/analyzers/tests/data/test_analyzers_integration.cpp), [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm), [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm), [`services/debugger/win_ttd/analysis/trace_test_snapshot_proof.cppm`](../services/debugger/win_ttd/analysis/trace_test_snapshot_proof.cppm), and [`services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm`](../services/debugger/win_ttd/analysis/trace_test_snapshot_replay.cppm).
- TTD distinguishes candidate ABI planning from actual destination selection: the backend supplies analyzed same-image candidates, while the indirect-jump callback matches the address observed by TTD and records that candidate's stable module/RVA. The pointer-table load and its address arithmetic are treated as dispatch metadata, not portable object memory.

## Problems and Resolutions

- The initial RPC/TDD run rejected `BRANCHIND` as unsupported; after that opcode became planner-visible, static flow metadata still marked an unresolved terminal target as fallthrough, so recognition was narrowed to the last decoded instruction with one Low-P-code `BRANCHIND` and no preceding control transfer.
- The next run identified indexed table address arithmetic as an unrooted object pointer. The proof now suppresses only values in the backwards dispatch slice: TTD supplies the actual callee identity, so the process-local table pointer must not be serialized as object state.
- Several incremental builds exposed an optional tail-return value passed as a concrete address, a duplicate terminal-instruction declaration, a direct-tail predicate accidentally reused for `BRANCHIND`, and a malformed diagnostic format string. Each compile failure was corrected before the next filtered build.
- Candidate matching initially lacked the caller return type because an optimized terminal JMP has no local return instruction. The test now explicitly supplies the fixture's declared `uint32_t(index, value)` prototype through `function/prototype/set`, and restores the original metadata on test exit; fixture semantics remain unchanged.
- At task start there were no staged changes; the analyzer source already contained the user's unstaged indexed-table restoration, which was preserved without rewriting. The remaining diffs are the TTD/RPC implementation and tests, rebuilt fixture artifacts, expected golden, API note, and this report. Nothing was staged or committed.

## Validation

- `services/analyzers/tests/data/build.bat` — passed and rebuilt the exact restored fixture PE/PDB.
- `node --input-type=module -e "import { prepareReadyTtdTrace } from './tools/prepare-ready-ttd-trace.mjs'; const trace = prepareReadyTtdTrace({ backendRoot: 'C:/RE/wt/ttd-snapshot-tests/re', workspaceRoot: process.argv[1] }); console.log(trace);" $workspaceRoot` from `re-vscode`, where `$workspaceRoot` was `%TEMP%\ttd_snapshot_rpc_indexed_callbacks_20261006_0822` — recorded the fresh ready trace for the rebuilt PE.
- `llvm-objdump.exe -d --start-address=0x140001280 --stop-address=0x1400012C0 services/analyzers/tests/data/test_analyzers_integration.exe` — confirmed the indexed selector/table load terminates at `JMP RAX`.
- `$env:TTD_TEST_TRACE = Join-Path $env:TEMP 'ttd_snapshot_rpc_indexed_callbacks_20261006_0822\recode\traces\test_analyzers_integration.run'; .\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.SnapshotCreationResolvesIndirectCallbackDestinationPerInvocation` — passed. Assertions check all four `index & 3` slots against stable callback RVAs, callback arguments, callback results, target results, and the correct versus deliberately bad generated implementation.
- `build.bat integration --test --gtest_filter=ArchitectureIntegrationTest.FullPeRuntimePipelineProducesProjectionAndReport` — after replacing the golden with current generated report, the owning test passed (CTest case 21.34 s). A final generated/golden comparison matched byte-for-byte.
- `build.bat all --test` with `TTD_TEST_TRACE` and `TTD_TEST_REQUIRED` removed — passed 58/58 CTest targets. Wrapper elapsed time was 448.15 s; CTest total was 409.64 s, including 405.14 s for the runtime RPC executable. The trace-backed indexed-table case was run separately on its fresh trace.
- `format.bat debugger`, `format.bat rpc`, and `format.bat analyzer` passed after their final edits. `tidy.bat debugger --check`, `tidy.bat rpc --check`, and `tidy.bat analyzer --check` exited zero but skipped MSVC `.ifc` consumers (0/39, 2/86, and 0/171 files processed/skipped). `git diff --check`, `git diff --cached --check`, and scope review passed.
- No VS Code UI/E2E tests were run. The TTD branch case was validated through RPC and generated C++ tests, not the extension host.

## Performance and Process Reflection

- Wall-clock duration: approximately 1 hour 31 minutes (08:13:21–09:44 UTC).
- Estimated time allocation: about 24 minutes investigating the TTD callback, candidate planner, and failure diagnostics; 30 minutes editing proof/replay, test assertions, API text, and report; 5 minutes fixture/trace/build setup; and 32 minutes waiting on synchronous RPC/integration/full-suite runs. The longest wait was the 448.15-second full native suite.
- The filtered indexed-callback RPC ran nine times: eight earlier attempts failed while the terminal `BRANCHIND`, dispatch-address proof, tail-plan matching, or caller return ABI were being corrected; the final fresh-trace run passed. Individual failed wrapper durations were not Stopwatch-recorded; incremental builds and their output were synchronous, and exact per-attempt times are unavailable. The analyzer fixture build and TTD recorder each ran once. The owning full-pipeline integration test ran twice (stale-golden failure, then pass). `build.bat all --test` ran once and passed. Each of the three tidy wrappers ran once in final validation; each relevant formatter wrapper was run after its changes.
- No commits or new worktrees are planned. No UI/E2E work is planned.

## Final Outcome

- The requested source behavior is restored, and the production TTD/RPC path now captures an indexed callback table's computed terminal indirect destination as a same-image tail mock. The fresh-trace RPC/generated-GTest regression verifies all selector entries, callee identities, arguments/results, and wrong implementation rejection; the full native suite passes and the golden matches. Remaining limits are explicit: terminal indirect-tail mock arguments are currently restricted to supported non-pointer scalar ABIs, and generic edited-vtable/function-pointer identity matching remains a separate generated-callable-registry gap. No UI/E2E tests were run; no changes were staged or committed.
