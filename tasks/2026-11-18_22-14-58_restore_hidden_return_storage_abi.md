# Restore the Hidden Aggregate Return Storage ABI

## Task Statement

Correct materialized C++ function declarations and calls for aggregate return values so they preserve the ABI recovered by Ghidra. In the example `FUN_140006550`, the first argument is the hidden `__return_storage_ptr__` passed in `RCX`; the declaration and call must retain that explicit parameter and use an ordinary function call. Do not replace the ABI with a local stack return object, an indirect function-pointer cast, or an invocation helper. Compare the result with the Ghidra oracle, add a focused regression test, and verify the migration output and compilation behavior.

## Execution Timeline

- 2026-11-18 22:14:58 UTC: Started from the user's clarification and inspected the oracle signature for `FUN_140006550`.
- 2026-11-18 22:20 UTC (approx.): Removed the local return-object injection and the call wrapper path; made aggregate returns with a hidden storage pointer use an ordinary function declaration and call whose first parameter is the result pointer.
- 2026-11-18 22:31 UTC (approx.): Fixed the focused test's expected type spellings after confirming the generated declaration preserves the canonical type IDs when no source type-name mapping is available.
- 2026-11-18 22:37 UTC (approx.): Ran the source-materialization tests and focused runtime artifact test successfully.
- 2026-11-18 22:43 UTC (approx.): Re-enqueued 1,211 source files in the existing migration project, then confirmed that its durable source still contained the old local-return transformation. Stopped that idle backend, launched the migration profile against a new project directory, and decompiled all eligible functions.
- 2026-11-18 22:49 UTC (approx.): Confirmed `FUN_140006550` and its callers use the explicit first-parameter ABI, then rebuilt all 1,211 files selected by `materialized_sources.json.in`.
- 2026-11-18 22:58 UTC: Compared the compiler diagnostics with the previous migration build; the same 15 diagnostics remain, with only line-number shifts in one function and no new errors.

## Implementation Details

- Removed the materialization-only `__recode_return_storage` local and its special call wrapper. A recognized hidden result pointer is now exposed as the first pointer parameter in the function declaration, and callers retain ordinary direct calls. The implementation is in [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm), [text_builder.cppm](../services/source_materialization/src/text_builder.cppm), and [source_text_rewriter.cppm](../services/source_materialization/src/source_text_rewriter.cppm).
- Removed the hidden-return text-edit variant and its service handler. Updated [source-materialization documentation](../services/source_materialization/src/README.md) and added tests in [source_text_rewriter_tests.cppm](../services/source_materialization/tests/source_text_rewriter_tests.cppm) and [generated_function_artifact_tests.cppm](../runtime/rpc/tests/unit/generated_function_artifact_tests.cppm).
- The hidden pointer is named `__return_storage_ptr__` and occupies the first parameter slot. It is not represented as a local object. This matches the Ghidra ABI shape shown by [the `FUN_140006550` oracle report](../tests/ghidra_analysis_oracle/data/report/analyzers_integration/FUN_140006550.md).
- The old project at `C:\RE\projects\invoke-clean-migration-20261118` retained its previous generated decompilation source, including the injected local result object. Because development project data is not migration-compatible by default, validation used a fresh migration at `C:\RE\projects\invoke-clean-migration-sret-abi-20261119` rather than mutating or interpreting those stale records as fresh output.
- The fresh project generated 356 function directories and 1,213 `.cpp`/`.h` files (1,211 files selected by the build template). No selected file contains `recode_call::invoke`, `invoke_unknown`, `invoke_return_storage`, `function_pointer_traits`, or `__recode_return_storage`.

## Problems and Resolutions

- The first runtime regression run failed because its assertion expected mapped parameter spellings (`map_type*`, `int4`) while this test intentionally had no source-type mapping for the declaration renderer. The generated source showed the ABI itself was correct; the assertion was updated to expect the canonical type IDs. The focused test then passed.
- Re-enqueuing all source files in the old migration project left `FUN_140006550` unchanged because the durable decompilation artifact already contained the earlier injected local result object. A clean migration confirmed the current code emits the intended first-parameter declaration and ordinary calls.
- The all-artifact C++ build still fails on 15 compiler diagnostics across 12 functions. Comparison with `tasks/materialized-build-errors.txt` shows these are the same pre-existing failures as the earlier migration build; there are no new error classes or locations beyond line shifts caused by source formatting. They concern unrelated recovered types, names, and expressions and are outside this ABI correction. The compiler therefore did not produce `ReCodeMaterializedSources.exe` in this run.

## Validation

- `C:\RE\re\build.bat source_materialization --test` — passed; all source-materialization tests passed (CTest 1/1, 0.07 seconds on the final run).
- `C:\RE\re\build.bat rpc --test --gtest_filter=RuntimeRpcGeneratedFunctionArtifact.EmitsHiddenAggregateReturnStorageAsFirstParameterAndUsesOrdinaryCallAbi` — passed (CTest 7/7, 0.28 seconds; the build wrapper also scheduled six adjacent RPC/Patch test groups despite the GoogleTest filter). The initial run failed only on the test's overly specific type-name expectation.
- `pnpm run dev:extension:migration -- --source C:\RE\re\tests\data\test_analyzers_integration.exe.gzf --project-dir C:\RE\projects\invoke-clean-migration-sret-abi-20261119` — completed; real backend launched and the fixture migrated.
- `rpc-agent.bat call <instance> taskQueue/startDecompileAll {}` and `taskQueue/status` — completed with 356 eligible functions, 355 body-backed functions in the coordinator, zero pending functions, and zero failed tasks.
- On the old project, enqueued all 1,211 registered source files via 13 bounded `taskQueue/enqueueSourceFilePage` RPC pages; this exposed that the persisted decompilation artifact itself was stale. In the fresh project, `taskQueue/status` reported 356 eligible functions, 355/355 body-backed functions complete, zero pending work, and zero failed tasks.
- `cmd /c build_materialized_sources.bat` in the fresh project's `recode/build` — selected all 1,211 configured source/header artifacts, then failed on the same 15 pre-existing diagnostics. Captured diagnostics at `C:\RE\projects\invoke-clean-migration-sret-abi-20261119\recode\build\materialized-build.log`.
- Compared the current diagnostics with `tasks/materialized-build-errors.txt`: baseline 15, current 15, no new diagnostic; two apparent differences were only line-number shifts in `FUN_14000A1BC`.
- RPC verification through `rpc-agent.bat` confirmed the backend was running the migration project. Fresh `FUN_140006550.cpp/.h` both declare the result pointer first; `FUN_1400076EC.cpp` and `FUN_140007BC4.cpp` call it directly with `&storage` as argument one.
- No full backend test suite was run, consistent with the active instruction to avoid another full backend run.

## Performance and Process Reflection

- Wall time from task start through the final compile comparison was approximately 44 minutes; timestamps are UTC and intermediate milestones are approximate.
- The largest iteration cost was the initial runtime RPC target rebuild after stopping an idle backend that locked build outputs. It took about 104 seconds and exposed one test expectation mismatch. The profile launch then reused the backend build; frontend compilation and packaging took about 9 seconds.
- The full 1,211-file materialized-source build took about 25 seconds on its first attempt and 23 seconds to capture its complete diagnostic list on the second attempt. It was run twice because the first console output was truncated; the second output was redirected to a project-local log for reliable diagnosis.
- Focused tests were preferred: source materialization ran once after the implementation, and the runtime ABI test was rerun after correcting its expected spellings. The `rpc --test` wrapper executes adjacent CTest groups in addition to the selected GoogleTest case; this cost is recorded above.
- The old project's completed output could not validate regeneration because durable source artifacts were already stored. A clean project avoided any manual database edits and provided a trustworthy migration check.

## Final Outcome

- The requested ABI correction is implemented and verified on a fresh migration: aggregate return storage is the first explicit pointer parameter, and materialized calls are ordinary direct calls. The call helpers, traits, and injected local result object are absent from the generated artifact set.
- All 356 eligible functions were indexed, 355 body-backed functions were decompiled, and all 1,211 configured `.cpp`/`.h` artifacts were regenerated. The source build introduced no diagnostics beyond the 15 already recorded in the previous migration build, so no unrelated fixes were made during this focused ABI correction.
- Remaining work: resolve the previously known 15 compile defects in their respective decompiler/input or materialization layers before claiming that this fixture produces the final executable. No `ReCodeMaterializedSources.exe` was produced in this run.
