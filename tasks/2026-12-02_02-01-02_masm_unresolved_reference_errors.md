# MASM Unresolved Reference Errors

## Task Statement

Remove the MASM code-reference fallback that synthesizes `recode_code_ref_*` procedures for unresolved function addresses. When an address cannot be resolved at its use site, emit an assembler-level error there so the generated assembly cannot compile. Apply the same hard-error mechanism in both `services/source_materialization/src/masm/masm_materialization.cppm` and the MASM data-section materialization path. Replace unresolved-reference comments with actionable assembly errors wherever the materializer currently reports an error only in comments.

## Execution Timeline

- 2026-12-02 02:01:02 UTC: Created this report before inspecting or changing source.
- 2026-12-02: Traced the `recode_code_ref_*` path from runtime listing capture through the shared resolver to section rendering; removed the leaf-body discovery and thunk emission.
- 2026-12-02: Changed unresolved MASM address references to emit `.ERR` at their instruction or data field; added regression checks for section references, function operands, and copied address fields.
- 2026-12-02: Verified LLVM's MASM-compatible assembler rejects `.ERR <...>` with the diagnostic text and exit code 1.
- 2026-12-02: Focused source-materialization suite passed. The integration suite built the modified RPC module; two architecture pipeline tests passed, while a separate full-report generation case failed because source coverage remained incomplete.

## Implementation Details

Removed the synthetic code-reference fallback end to end:

- `runtime/rpc/backend_source_rpc_masm_data_sections.cppm` no longer queries Listing to recognize unowned `LEA RAX, ...; RET` bodies or adds synthesized function targets.
- `services/source_materialization/src/masm/reference_resolver.cppm` no longer carries fallback target offsets or plans fallback thunks. A referenced address without a function/global/section owner remains an unresolved field.
- `services/source_materialization/src/masm/data_section_materialization.cppm` no longer accepts or emits `CodeReferenceFallback` procedures. It writes `.ERR <Unresolved MASM reference at address ...>` at unresolved fields and marks the result `compile_ready == false`.
- `services/source_materialization/src/masm/masm_materialization.cppm` writes `.ERR` at instruction references lacking a linker name, unresolved copied pointer fields, and missing decoded instruction bodies. It no longer substitutes a `NOP` for missing instruction text. Existing diagnostics/readiness continue to report these cases.
- Updated MASM module and test README descriptions. Added/updated focused tests to assert the hard-error output and absence of `recode_code_ref_*` generation.

Relevant files: [runtime MASM section capture](../runtime/rpc/backend_source_rpc_masm_data_sections.cppm), [reference resolver](../services/source_materialization/src/masm/reference_resolver.cppm), [data-section renderer](../services/source_materialization/src/masm/data_section_materialization.cppm), [function renderer](../services/source_materialization/src/masm/masm_materialization.cppm), [section tests](../services/source_materialization/tests/masm/data_section_materialization_tests.cppm), and [function tests](../services/source_materialization/tests/masm/masm_materialization_tests.cppm).

## Problems and Resolutions

The initial focused build exposed one stale test expectation: missing decoded text was still asserted to produce a `NOP`. The implementation now emits `.ERR`, so the test was updated to assert the hard error and non-ready state. No product-code defect was found in that run.

The full integration test executable's final report-generation test failed after 318.42 seconds because it reported 162 pending function sources while the decompilation task said `completed`; the preceding 17 tests passed, including both architecture integration pipeline tests. This failure is outside the changed MASM reference handling. A separate `build.bat rpc` attempt failed in 1.1 seconds with `Access is denied` while replacing `build\\recode-backend.exe` and a DLL, which were held by running backend processes. The integration build subsequently compiled the changed RPC object and linked `recode_runtime_rpc.lib` successfully.

## Validation

Validation performed:

- `llvm-ml.exe /c /Fo build\\masm-err-syntax-probe.obj tasks\\masm-err-syntax-probe.asm` — intentional failure, as required: LLVM MASM reported the `.ERR` text at the directive and returned exit code 1. The temporary probe source was removed afterwards; no object was produced.
- First `build.bat source_materialization --test` — build succeeded; test run failed only at the obsolete NOP assertion. Wall time was approximately 65 seconds.
- Second `build.bat source_materialization --test` — passed all 593 tests in 11.3 seconds.
- Final `build.bat source_materialization --test` after adding explicit no-thunk and diagnostic assertions — passed all 593 tests in 18.6 seconds (test execution 0.28 seconds).
- `build.bat integration --test` — built the changed runtime RPC section materializer and linked the RPC static library. 17/18 integration tests passed; `ArchitectureIntegrationTest.FullPeRuntimePipelineProducesProjectionAndReport` and `ArchitectureIntegrationTest.DecompilesKnownFixtureFunctionsToC` both passed. The suite failed only at `NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` because its source coverage snapshot had 162 pending functions. Wall time was 328.9 seconds.
- `build.bat rpc` — failed before compilation in 1.1 seconds because existing processes held the backend executable and DLL; the subsequent integration build compiled the changed RPC module.
- `git diff --check` — passed. `rg` confirmed there are no remaining `recode_code_ref_*`, `CodeReferenceFallback`, or synthesized-leaf references under `runtime` or `services/source_materialization`.

MSVC `ml64.exe` was not on PATH. The exact MASM `.ERR` syntax was validated with the installed LLVM MASM-compatible assembler; full generated-artifact assembly was not run.

## Performance and Process Reflection

Total wall-clock duration was about 26 minutes from report creation to final review. Source inspection and edits took approximately 7 minutes; focused source-materialization build/test work took about 95 seconds across three runs, including the first run that exposed the stale test. The integration build and test took 328.9 seconds; most elapsed time was build compilation and the full report-generation case. The standalone RPC build retry cost 1.1 seconds and was blocked by file locks. No subagents or worktrees were used. The required end-to-end check was run once because it is a broad, expensive suite; the two relevant architecture tests passed, and the isolated source-materialization suite passed in full. A faster future workflow would avoid rebuilding the full integration dependency graph when only the focused unit target is affected, while still running the mandated end-to-end check at a suitable milestone.

## Final Outcome

The `recode_code_ref_*` fallback was removed. Unresolved data-section references, function operands without linker identities, copied address fields without symbolic relocations, and instructions without decoded text now emit MASM `.ERR` directives at the relevant use/field, preventing successful assembly. Focused source-materialization tests pass and verify no generated code-reference thunk remains. The modified RPC module compiles as part of the integration build. One broader integration report-generation test remains failing due to incomplete asynchronous function coverage; no MASM-specific integration failure was observed. The installed LLVM MASM-compatible assembler confirmed `.ERR` causes a hard assembly failure. `ml64.exe` was unavailable for an additional native assembler check.
