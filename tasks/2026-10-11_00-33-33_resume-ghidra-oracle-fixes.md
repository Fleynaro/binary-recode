# Resume Ghidra Oracle Fixes

## Task Statement

Continue the existing Ghidra-oracle remediation for `services/analyzers/tests/data/test_analyzers_integration.exe` in the current paired worktree. Resume the highest-priority uncompleted discrepancy from the existing comparative report. Implement each behavior fix as a separate commit, add or strengthen focused unit coverage, then run focused integration checks where appropriate. Regenerate selected reports through the live Runtime RPC method `function/reports/generate` and compare them with the Ghidra oracle. Preserve the project's `int4` and `uint8` typedefs. Run focused checks only; do not run the full test suite.

## Execution Timeline

- 2026-10-11 00:33:33 UTC - Resumed the oracle-remediation task after committing the wrapped function-declaration name fix as `2f56e77`.
- 2026-10-11 - The user redirected this continuation to regenerate the complete checked-in function-report dataset after noticing only sample reports had been refreshed. Regenerated and validated all 356 reports, then passed the focused report-generation integration test. No new Ghidra-oracle behavior fix has been selected yet; the broader remediation remains in progress.
- 2026-10-11 - Full report review found duplicated names in two lambda `operator()` declarations. Fixed declaration-boundary parsing, added a focused unit regression, and regenerated all reports through the live RPC; all 356 names now validate and both lambda declarations are correct. The broader Ghidra-oracle discrepancy queue remains open.

## Implementation Details

No new analyzer-boundary or decompilation-behavior discrepancy has been selected in this continuation yet. The name-rendering correction updated [`text_builder.cppm`](../runtime/rpc/service/source/text_builder.cppm) so callable names containing parentheses are preserved as one identifier. The report artifacts under [`native-function-report-generation`](../runtime/rpc/tests/reports/native-function-report-generation/) now contain canonical names throughout all 356 decompiled declarations. Continue with the next outstanding oracle discrepancy as an isolated fix.

## Problems and Resolutions

The first focused test attempt could not refresh a build DLL while the task-owned live backend was running; stopping that backend resolved the lock. The subsequent builds printed non-blocking CMake module-location disagreement diagnostics for analyzer modules, then completed successfully. A response validator initially misread inline code spans for MSVC names containing backticks; correcting it allowed the saved full RPC response to be validated without another request.

## Validation

The live `function/reports/generate` method produced all 356 reports before and after the callable-operator correction. `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.FunctionReportGenerationWritesAllOracleStyleFiles` passed all 3 selected CTest entries in 321.02 seconds; after the correction, `.\build.bat rpc --test --gtest_filter=RuntimeRpcGeneratedFunctionArtifact.*` passed its 3 selected CTest entries in 0.15 seconds. A post-generation scan found no report title/metadata mismatches, no missing decompiled C block, no canonical-name declaration misses, and no address-based fallback names. Full-suite tests remain excluded.

## Performance and Process Reflection

The resumed task has taken about 41 minutes 6 seconds of elapsed wall time from its start at 00:33:33 UTC to the 01:14:39 UTC checkpoint. The first focused report-generation CTest run took 321.02 seconds; the post-correction artifact test invocation took about 82 seconds wall-clock, with 0.15 seconds in CTest. The real-ready launch spent about 1 minute 56 seconds rebuilding 311 targets after a toolchain switch. Two full RPC report-generation calls took about 15 seconds each; one PowerShell parser error and Markdown title-check false positives were resolved using the saved response. One initial build attempt failed after 0.31 seconds due to a DLL lock. No full-suite run or parallel-agent work occurred. The broader oracle-fix work remains pending.

## Final Outcome

The requested full function-report refresh is complete and focused validation passed. The original Ghidra-oracle remediation goal remains open; continue with the next outstanding behavior discrepancy in a separate code fix and commit.
