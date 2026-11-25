# `invoke_callback` Global Address Relocation - Execution Report

## Task Statement

Fix MASM materialization for `invoke_callback` in the `masm-compileability-base` worktree. The user reports that the reference at `0x140013A00` points to the existing global `engine_callbacks`, but the generated assembly still spells the address as `__ImageBase + 13a00h`. Determine why the reference resolver does not use the generated C++ global, correct it using the existing reference and symbol data, add regression coverage, and verify the regenerated assembly through the GZF migration integration scenario. The user's migration instance was reported open; inspect it if an active instance is available. Do not compile `.asm`.

## Execution Timeline

- 2026-11-24 01:39 UTC - Began investigation and created this report in the requested worktree.
- Inspected the original assembly and confirmed the generated operand was `LEA RCX, [__ImageBase + 13a00h]`.
- Queried the migration project's indexed SQLite projection and generated sources. `engine_callbacks` is defined in `globals/default.cpp`, and multiple unrelated/analysis aliases share its address.
- Added regression assertions to the GZF migration integration test. The first run failed, confirming that the symbol was not entering the MASM linker-identity map.
- Traced the failure to a leading explanatory C++ comment inside the managed global block. Its semicolon was interpreted as declaration syntax by the MSVC name parser, causing mangling to fail and the address to fall back to `__ImageBase`.
- Updated managed declaration extraction to skip leading `//` comments for globals and adjusted exact-start ownership resolution so a reference to a global's exact address does not require a stored object extent.
- Rebuilt and reran the focused GZF migration integration test. Final run passed all 7 selected CTest executables in 112.05 seconds; the migration test took 110.95 seconds.
- Checked for an active ReCode migration backend. None was running, and the isolated migration test cleaned its temporary project on completion. The test's assertions validate the generated `.asm` directly. MASM was not compiled.
- 2026-11-24 02:56 UTC - Completed implementation and report.

## Implementation Details

- In [`runtime/rpc/backend_source_rpc_masm.cppm`](../runtime/rpc/backend_source_rpc_masm.cppm#L113), added bounded leading-comment removal for generated C++ declarations. Both the current source-file global path and the referenced-global owner lookup now pass the actual C++ declaration, rather than a preceding prose comment, to the name mangler. This fixes `engine_callbacks` mangling to `?engine_callbacks@@3PEAEEA`.
- In the address-owner resolver in the same module (around line 1006), exact symbol starts now resolve before checking for same-address aliases or requiring a nonzero storage size. Interior references still require extent information and remain ambiguous when same-address candidates exist.
- In [`runtime/rpc/tests/integration/backend_service_project_tests.cppm`](../runtime/rpc/tests/integration/backend_service_project_tests.cppm#L3415), extended the existing GZF migration test to refresh `invoke_callback`, read its generated companion, require `EXTERN ?engine_callbacks@@3PEAEEA:BYTE` and `LEA RCX, [?engine_callbacks@@3PEAEEA]`, and reject `__ImageBase + 13a00h`.

## Problems and Resolutions

- **The exact global address still fell back to `__ImageBase`.** The first attempted fix addressed alias ordering and zero-sized pointer metadata, but regression output still contained the old operand. Further tracing showed the global descriptor and generated definition were present; MSVC mangling failed because the managed block began with a comment containing `;`. Declaration extraction now removes leading comments before mangling.
- **The same comment parsing bug existed in two code paths.** Fixing only the inline current-file definition extractor was insufficient; referenced globals are read through the batched generated-source declaration collector. Both paths now use the comment filtering rule.
- **Validation is relatively slow.** The selected GZF migration case imports the archive and decompiles functions. Several diagnostic reruns were needed to trace the failure; the final focused run passed.
- **The interactive migration project was unavailable for direct inspection.** Process inspection found no running `recode-backend` migration instance, and the final integration test removed its temporary imported project. The integration test itself regenerates and reads the assembly, with explicit assertions for the required symbol spelling.

## Validation

- Command: `cmd /c build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.ProjectMigrationImportsTheGhidraGzfArchive` with `CMAKE_BUILD_PARALLEL_LEVEL=2`.
- Final result: **passed**. Seven selected CTest executables passed; `recode_runtime_rpc_tests` ran the GZF migration case in 110.95 seconds. Total CTest time was 112.05 seconds.
- The focused integration test reads the generated `.asm` from the imported project and verifies the external declaration, the symbol-based `LEA`, and absence of the absolute image-base expression.
- `git diff --check` passed.
- `.asm` compilation was intentionally not run, per task instruction.
- Diagnostic failed runs before the correction each took approximately 96-102 seconds; one intermediate run was interrupted after about 60 seconds while the declaration extraction fix was being completed. These were code-level failures of the new regression assertions, not compiler or infrastructure failures.

## Performance and Process Reflection

- Total wall-clock duration was approximately 77 minutes (01:39-02:56 UTC). Investigation and tracing consumed roughly 50 minutes, edits and report work roughly 14 minutes, and validation/build waits roughly 13 minutes. These category totals are estimates from command durations and session timestamps.
- The focused GZF migration integration test was run seven times: five completed with expected regression failures during diagnosis, one was interrupted after roughly 60 seconds, and the final run passed. Each completed run spent about 96-112 seconds in the migration case. Repeating the full import was expensive, but it provided the real generated C++ and MASM context that a small unit test could not reproduce.
- The incremental C++ build portion completed before each integration run; no full project test suite or MASM assembler invocation was used.
- No agent or worktree conflicts occurred. Temporary instrumentation was removed before the successful run.
- A faster follow-up would be to isolate declaration extraction and mangling into a focused unit-level test using a managed global block with a leading comment containing punctuation, while retaining this one end-to-end regression.

## Final Outcome

The `invoke_callback` exact reference at `0x140013A00` now resolves to the generated MSVC-decorated `engine_callbacks` global. Regression coverage passed through the GZF migration integration scenario, and no MASM compilation was performed. Direct inspection of an interactive open migration instance was not possible because no ReCode backend instance was active; the integration test regenerated and validated the companion in its isolated migration project.
