# Execution Report: Preserve String Constants in Generated Reports

## Task Statement

Investigate and fix why generated decompiler reports show a hexadecimal address where a string constant belongs. The user identified `tests/integration/reports/native-function-report-generation/FUN_14000B21C.md`: in `__dcrt_lowio_ensure_console_output_initialized`, the call to `CreateFileW` currently uses `0x140013830`, while the expected output uses `L"CONOUT$"`. Inspect the report's history and trace the logic that renders constants so the root cause can be attributed to this task or an earlier change and corrected.

The user attached a screenshot of a side-by-side Markdown diff. It shows the old report passing `L"CONOUT$"` to `CreateFileW` and the current report passing `0x140013830`; the surrounding function body is otherwise materially the same.

Preserve all unrelated worktree changes from the preceding task. Update the affected report only if rewrite output confirms it, add focused regression coverage, and record validation and remaining limitations here.

## Execution Timeline

- 2026-11-15 18:24 UTC: Started investigation in the existing paired backend/frontend worktree; prior task report changes and generated report diffs are present and must be preserved.
- 2026-11-15 18:25 UTC: Git history shows the expected literal in the earlier report snapshot and in commit `336d78d80`'s string-inference coverage. The current hex output is in the worktree rewrite diff; the shared report writer only persists generated text and does not affect decompilation.
- 2026-11-15 18:27 UTC: Identified the regression in commit `82760f281`: `LegacyMemoryProvider::readonly_ranges()` returned only stack-initializer ranges. The native architecture uses that same set both to mark immutable bytes for C string rendering and to authorize readonly folding. The missing `0x140013830` range therefore failed the existing `Scope::isReadOnly` gate in string rendering.
- 2026-11-15 18:30 UTC: Implementing a separate optional readonly constant-propagation allow-list in the provider contract. The service will again pass all immutable ranges for normal analysis and string rendering, while native readonly folding remains restricted to the p-code-proven stack initializer subset. Added an end-to-end assertion for both affected `CONOUT$` callers.
- 2026-11-15 ~18:38 UTC: The focused decompiler/provider test invocation passed all six CTest executables, including the stack initializer and service range-selection regressions.
- 2026-11-15 ~18:43 UTC: The first rewrite-mode integration run passed with both console call sites rendered as `L"CONOUT$"`.
- 2026-11-15 ~18:49 UTC: Kept the readonly-Varnode branch shape intact while applying the new fold allow-list inside that branch. Rebuilt and reran the rewrite-mode integration test; it passed, the 17 transient report changes from the prior task were cleared, and `git diff --check` passed.

## Implementation Details

The regression came from `82760f281`, not from the report writer. `LegacyMemoryProvider` had overridden the provider's full immutable-range list with only the selected stack initializer ranges. `ProviderArchitecture::apply_provider_readonly_ranges()` marks that list as readonly in the native global scope, and the existing `PrintC::pushAddressStringConstant()` requires `Scope::isReadOnly()` before asking the string manager to format a pointer as a literal. Since `.rdata` at `0x140013830` was no longer included, the existing string renderer correctly fell back to the hexadecimal pointer.

The fix restores full immutable ranges through [`MemoryProvider::readonly_ranges()`](../services/decompiler/src/decompiler.cppm) and adds a separate optional `readonly_propagation_ranges()` allow-list. [`ProviderArchitecture`](../services/decompiler/src/decompiler_impl.cppm) retains full readonly metadata for symbol/string analysis but lets the native readonly action fold Varnodes only when their exact address and width are covered by the optional allow-list. [`LegacyMemoryProvider`](../services/decompiler/decompiler_service.cppm) sets that allow-list to the stack-initializer ranges selected by its bounded p-code scan. The native action uses the new [`Architecture::isReadOnlyPropagationAllowed`](../services/decompiler/src/interface_runtime.cppm) hook, and the string printer and its inference heuristics are unchanged. The end-to-end report test now asserts `L"CONOUT$"` in both `FUN_14000B21C.md` and `FUN_14000B28C.md` output.

## Problems and Resolutions

`build.bat decompiler --test --gtest_filter=DecompilerDatatests.ReadonlyVectorStackInitializerPropagatesScalarLanes:DecompilerServiceMemoryProvider.SelectsReadonlyVectorCopiedIntoStackStorage` passed. All six decompiler CTest executables passed (0.87 seconds CTest total); the optional allow-list still enables the five stack-array lanes and the service selection test still excludes the unrelated readonly store.

`build.bat integration --test --snapshot-mode=rewrite --gtest_filter=ReportSnapshotRewriteTest.LeavesEquivalentExistingSnapshotUntouched:NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` passed twice: once after the initial provider/architecture change (85.95 seconds CTest total) and once after preserving the original readonly-versus-volatile branch semantics (52.99 seconds CTest total). The report test verified both `CreateFileW(L"CONOUT$", ...)` call sites and rejects `CreateFileW(0x140013830, ...)`. After rewrite, no `.md` report snapshots are modified; the corrected `FUN_14000B21C.md` and `FUN_14000B28C.md` match their checked-in goldens. `git diff --check` passed. The builds emitted MSVC C4251 warnings in analyzer code and C4834 warnings in decompiler integration tests; there were no compile or test failures.

## Validation

Pending investigation.

## Performance and Process Reflection

The task took about 24 minutes wall clock (18:24:55–18:49:03 UTC). History and code-path investigation took roughly 5 minutes; implementation and review about 6 minutes; two builds and three test executions about 11 minutes, with the remainder spent on tool output and report updates. The focused decompiler command ran once (about 0.87 seconds CTest time); the integration rewrite command ran twice (85.95 and 52.99 seconds CTest time), with the second run validating the final action-branch structure. A historical-file lookup initially used the post-move report path against the older `336d78d80` tree and failed immediately; `git log --follow` identified the pre-move `runtime/rpc/tests/reports` location. No worktree conflicts occurred. The fix adds one optional bounded range vector per decompilation request and performs a linear membership scan over that request's selected ranges only for readonly Varnodes considered for folding. It adds no project-wide scan or additional retained cache.

## Final Outcome

The reports again render the console string as `L"CONOUT$"`. The regression is traced to `82760f281`, which narrowed immutable ranges at the service provider boundary and inadvertently also hid static strings from native symbol/string analysis. The provider boundary now preserves all immutable ranges while separately constraining constant propagation to proven stack initializers. The decompiler tests, rewrite-mode end-to-end test, and diff check pass. No report snapshot files are modified because corrected output matches the existing goldens; only implementation, regression-test, and execution-report files remain changed.
