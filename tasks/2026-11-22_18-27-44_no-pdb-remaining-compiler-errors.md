# Remaining No-PDB Compiler Errors

## Task Statement

Continue the [no-PDB compileability work](2026-11-22_16-18-24_no-pdb-cpp-compileability.md), report progress, and eliminate all errors in the generated C++ without changing otherwise valid output. Use the latest commits, task reports, native evidence, and [Ghidra oracle](../tests/ghidra_analysis_oracle/data/report/analyzers_integration_no_pdb) as references. Add regression tests for each generalized correction. After each correction batch, delegate only exact profile launch, complete decompilation and source regeneration, manifest compilation, and inventory updates to GPT Luna. Delegate any Grafana/Tempo analysis separately. Do not substitute guessed ABI or fixture-specific exceptions for native behavior.

## Execution Timeline

- 18:27 UTC: Started from clean `51450d70f`; reviewed the 82-error round-three inventory and MSVC diagnostics.
- Investigated the final source payload versus the standalone artifact and found lost expression evidence in grouped publication. Delegated remaining CFG trace analysis read-only.
- Added the grouped materializer regression. Passed the focused materialization suite and architecture end-to-end test; froze the product files and delegated round-four regeneration to GPT Luna.
- Grouped the baseline `C2440`/`C2660` source lines by their actual transfer. The largest repeated patterns are the unnamed CFG entry (`FUN_14000B3E0`, 12), a notification wrapper (`_NLG_Notify`, 10), and indirect forwarders (`FUN_140004ED4`, six; `FUN_140003CB0`, six; `FUN_1400072E8`, five). These are overlapping causal families: a missing CFG fixup can also make its parent appear to return `void`.
- 19:12 UTC: GPT Luna completed the full round-four compile and updated the cumulative inventory. Inspected the actual remaining diagnostics and prioritized exact ABI and shared storage evidence over fixture-specific fallback casts.

## Implementation Details

- [Grouped publication](../services/source_materialization/src/materialization_service.cppm) retains each member's verified implicit address cells as it lifts their declarations out of the body. This reuses the standalone pointer-boundary and pointer-field logic and does not add RPCs, SQLite reads, or project-wide state. The extra vector is bounded by that member's existing preamble.
- [Source rewrites](../services/source_materialization/src/source_text_rewriter.cppm) accept generated `re::array<T, N>` declarations in the pointer type scan and explicitly preserve pointer bits in an address-cell assignment when the entire operand is a proven pointer. Integer arithmetic and shadowed names remain unchanged.
- The [grouped regression](../services/source_materialization/tests/materialization_service_tests.cppm) covers both pointer/integer assignment directions, a generated array pointer, matching-width slice to an anonymous pointer field, a partial-width slice left unchanged, and integer-only arithmetic left unchanged.

## Problems and Resolutions

- Round-three baseline is not compileable: 82 errors across 49 function translation units.
- Initial regression build exposed incorrectly ordered C++ designated initializers; fixed the fixture. The next attempt revealed that the candidate record needed an owning generated type file. The regression passes with a type owner and no made-up pointer name.
- The three undeclared named globals are not analogous to unknown auto-labels. Exact native RAM provenance establishes 8-, 8-, and 4-byte cells, but their projected symbols have no declaration in `globals/default.h`. Plan to preserve their shared storage only after identifying the owning declaration path and its invalidation behavior. Do not introduce function-local duplicates or widen the 4-byte counter to pointer width.
- `rg` was not available in the shell for an aggregate diagnostic command; the subsequent bounded Node parser grouped the retained compiler log. Its first invocation had an extra closing parenthesis and was retried with the syntax fixed.

## Validation

- `cmd.exe /d /c build.bat source_materialization --test --gtest_filter=SourceMaterializationService.RepairsTypedStoresAfterGroupedPreambleExtraction`: one filtered test passed, 0.10 s CTest.
- `cmd.exe /d /c build.bat source_materialization --test`: focused suite passed, final build and test 107.674 s with 0.35 s CTest.
- `cmd.exe /d /c build.bat integration --test --gtest_filter=ArchitectureIntegrationTest.DecompilesKnownFixtureFunctionsToC`: passed in 281.288 s including a wide incremental configuration rebuild; 4.29 s CTest. A full repository suite was not run.
- GPT Luna invoked `pnpm run dev:extension:test_analyzers_integration_no_pdb` once, confirmed a rebuilt live backend despite the launcher wrapper error `Unknown: ChildProcess.kill`, force-decompiled all 343 internal functions, and refreshed all 717 generated paths. `cmd.exe /d /c recode\build\build_materialized_sources.bat` exited 1 in 12.770 s. See the [current inventory](2026-11-21_13-50-05_test-analyzers-no-pdb-compiler-errors.md#latest-verification-2026-11-22-1912-utc-round-four-exact-no-pdb-verification) and [independent report](2026-11-22_18-54-26_no-pdb-round-four-verification.md).
- `git diff --check` passed (usual Git LF-to-CRLF notices only).

## Performance and Process Reflection

- Started with approximately 20.23 GiB free on C:. Reuse the existing backend build and keep separate full-build transcripts.
- Elapsed to this checkpoint: approximately 48 minutes (18:27:44 to 19:15:23 UTC from the request timestamp and PowerShell UTC clock). One stable full focused materialization run (107.674 s), one architecture E2E run (281.288 s), and one fresh manifest compile (12.770 s) took about 6 minutes 42 seconds of measured build/test time. Three early targeted iterations isolated fixture problems before the final focused run; early retries lacked separate wall timings. Investigation and editing occupied the rest of the active window and overlapped the delegated profile setup and regeneration; no exact split is available. The broad E2E rebuild was required by the publication change, not repeated during narrow lexical iteration. A shared build snapshot was frozen until fresh executable confirmation. Use the accepted round-four corpus for the next scoped diagnosis rather than recompute the baseline.

## Final Outcome

- Round four reduced the independently measured errors from 82 to 80 (131 to 80 over the accumulated cycles); 49 translation units still fail, with no header errors. Three assignment errors disappeared and one incompatible `int4*` to `undefined1*` call diagnostic appeared. The result is not compileable yet.
- Remaining codes: 40 `C2440`, 29 `C2660`, 8 `C2664`, 3 `C2065`. The isolated regression proves the verified whole-field slice rewrite; the real migrated `ExceptionRecord` store still lacks the evidence needed by that rewrite. Exact indirect/forwarded ABI recovery, typed internal-call edges, and declaration ownership for named native cells remain open. A read-only CFG telemetry subtask had not published a refreshed conclusion at the checkpoint; no new CFG implementation or claim relies on that subtask.
