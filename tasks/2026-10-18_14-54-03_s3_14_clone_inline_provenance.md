# S3.14 Clone, Inline, Wrapper Provenance and Field-Shape Deduplication

## Task Statement

Continue the Program Semantic Model roadmap with S3.14. Review existing integration fixtures and implementation for cloned functions, inlined equivalents, wrappers, and repeated field observations. Ensure separate machine instruction and function provenance is retained while compatible field shapes can be deduplicated for connected semantic views. Do not infer identical source methods or runtime object identity from code-shape similarity alone. Add the required large helper containing many `COPY`/`ADD` operations to detect pathological repeated traversal, and add any missing assertions, fixes, and paired reports. Update the roadmap and test/report documentation, run focused and full appropriate validation, and commit this slice before moving on.

## Execution Timeline

- 2026-10-18 14:54:03 UTC: Started the S3.14 audit after committing S3.13 as the current savepoint.
- 2026-10-18 14:55 UTC: Audited existing S1.16 same-shape/independent-origin and S2.11 direct/indirect/inline fixtures. They did not combine address-distinct clone bodies, an actual wrapper, an inline-expanded caller access, and a large pointer-valued COPY/ADD chain.
- 2026-10-18 14:59 UTC: Added a paired-report integration test for cloned readers, wrapper calls, inline lowering, per-LOAD provenance, shared shape identity, and the negative SameType/SameObject contract. Added a separate 1,024-operation pointer chain that must retain its +0x10 field and reach the LOAD by traversal.
- 2026-10-18 15:04 UTC: Focused VERIFY and REWRITE runs passed, generated both S3.14 snapshots, and Mermaid validation accepted the traversal diagrams. The report explicitly explains partial backward routes caused by unknown call-memory effects and open-world callers.
- 2026-10-18 15:06-15:08 UTC: Restored snapshot mode to VERIFY; full Class Recovery test executable and Mermaid validation passed. Reviewed the generated reports, roadmap, README links, and final source diff.
- 2026-10-18 15:09 UTC: Committed the S3.14 implementation, paired reports, roadmap entry, README navigation, and execution report as the requested savepoint.

## Implementation Details

The existing semantic model already keeps operation occurrences function-scoped and deduplicates compatible observed field layouts without merging owner groups. Existing integration tests covered related pieces but not the complete S3.14 fixture. The new [decoy integration module](../services/class-recovery/tests/class_recovery_decoy_integration_tests.cppm) therefore adds a clone A/B pair, a wrapper that calls A, a caller containing the inline-equivalent LOAD, and a separate 1,024-operation alternating pointer COPY/ADD-zero chain. It checks exact per-LOAD field provenance, one shared +0x10/8-byte observed shape, separate clone owner views, no must SameType/SameObject between independently supplied RCX/RDX roots, all four direct call edges, end-to-end traversal to the long-chain LOAD, and aggregate build-span operation count.

The paired [semantic report](../services/class-recovery/tests/reports/semantic_model/S3_14CloneInlineWrapperProvenance.md) and [raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/control_flow/S3_14CloneInlineWrapperProvenance.md) are linked from the test and report READMEs. The raw report shows three separate field reads and their traversals. Its partial backward results are expected: the caller has no call-effect summary guaranteeing the intervening calls preserve memory, and clone functions may also have callers outside this bounded fixture. The report now states these open boundaries. The design roadmap records S3.14 as closed while noting that P4 and other roadmap gates remain open.

## Problems and Resolutions

The first full run compiled successfully and passed 121 of 122 tests; the Mermaid validator also passed. The new clone test initially assumed the caller was model function index zero, but semantic function rows are canonically sorted and need not preserve input order. The assertion failed when locating RCX/RDX occurrences. Replaced the positional assumption with lookup by exact `FunctionKey`, reran the focused test successfully, and confirmed the shape/provenance assertions had already passed. This was a test-only indexing defect; no production algorithm change was needed. Reported partial backward routes are expected: unknown call effects leave the caller's memory state open, and a function's implicit entry can have callers outside the fixture. The paired report now explains both conditions.

## Validation

Validation results:

- `.\build.bat class_recovery --test --snapshot-mode=verify` — first full run: build passed; 121/122 GoogleTests passed and the new occurrence-order assumption failed. The class test executable took 11.58 s; Mermaid validation passed in 17.71 s; wrapper command took approximately 142.9 s including CMake reconfiguration and compilation.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryCloneProvenanceIntegration.* --snapshot-mode=verify` — focused test and Mermaid validator passed (CTest 2/2, 15.34 s; wrapper 25.03 s).
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryCloneProvenanceIntegration.* --snapshot-mode=rewrite` — rewrote the new paired snapshots; focused test and Mermaid validator passed (CTest 2/2, 13.54 s; wrapper approximately 93.2 s due snapshot-mode CMake reconfiguration and compilation).
- `.\build.bat class_recovery --test --snapshot-mode=verify` — final full run: all 122 GoogleTests passed in 8.81 s and Mermaid validation passed in 13.32 s (CTest 2/2, 22.21 s; wrapper approximately 104.9 s including snapshot-mode reconfiguration and compilation).
- The long COPY/ADD test passed in the first full run in 1.103 s, including field `+0x10`, traversal reachability, and aggregate telemetry assertions. The existing 10,000-function stress test also passed in 8.204 s.
- `git diff --check` passed on final review. One combined diff-preview command returned 1 after PowerShell truncated its `git diff` output; rerunning `git diff --check` standalone passed, with no whitespace errors.

## Performance and Process Reflection

Total wall-clock duration was about 15 minutes 27 seconds (14:54:03-15:09:30 UTC). By estimate, investigation used 2 minutes, source/test/report/documentation edits 4 minutes, final review and commit reporting about 3 minutes, and build/test execution plus waiting about 6 minutes. Each test/build wrapper was run once per listed command: first full VERIFY 142.9 s (one test assertion failed), focused VERIFY 25.03 s, focused REWRITE 93.2 s, and final full VERIFY 104.9 s. The class test executable durations were 11.58 s, 0.07 s, 0.07 s, and 8.81 s; Mermaid validation durations were 17.71 s, 15.24 s, 13.37 s, and 13.32 s. Snapshot-mode changes triggered two extra feature-wide incremental compilations; that was necessary to create the new golden files and return the cache to VERIFY. One test-only retry fixed a canonical function-order assumption. The final check was full Class Recovery plus the report parser rather than the project-wide suite because this slice changed only the Class Recovery integration module and its report baselines. No format/tidy command, parallel agent, or worktree conflict occurred. For a similar slice, generate a missing report in the intended snapshot mode earlier and avoid switching the CMake snapshot mode twice after source stabilization.

## Final Outcome

S3.14 is complete and saved in a commit: clone, wrapper, inline, compatible-shape, false-equality, and long pointer-chain cases are covered; paired reports are golden-verified and Mermaid-validated; roadmap and README navigation are updated; the final full Class Recovery VERIFY passes all 122 tests. No production algorithm change was needed. The overall Program Semantic Model goal remains active: P0, P2-P12 and other plan gates remain open, and work continues from this savepoint.
