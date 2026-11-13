# G06 Increment: Bounded Recursive Return Transform Chains

## Task Statement

Continue implementing the complete Program Semantic Model described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. For this increment, extend the existing narrow symbolic recursive-return summary so a recursive return may pass through a bounded straight-line chain of supported full-width literal `INT_ADD` and `INT_SUB` operations. Preserve the actual Low P-code operation outputs and exact recursive call provenance; do not fold expressions, fabricate constants, or describe computed influence as an exact copy. Add positive and negative integration coverage and categorized Markdown reports, update the design/test documentation, run focused validation, and leave the overall goal active because this does not complete G06 or the full Program Semantic Model.

## Execution Timeline

- 2026-10-24 07:13:46 UTC: Created this report after confirming the previous transformed-return increment and its focused validation report are complete.
- Inspected the existing SCC proof, which accepted only one transform operation after the recursive return register effect.
- Extended the proof record with an ordered chain and validated every operation's full-width output, literal operand, first call-effect input, and subsequent exact SSA producer link.
- Updated the positive A <-> B integration fixture to apply `INT_ADD` followed by `INT_SUB` in both members. Added assertions that both operations survive in query provenance and that the resolver reports two transform operations for the root member.
- The first compile exposed an incorrect assumption that `GlobalDfgValue` carries its owning function/revision. Removed those nonexistent fields and used the graph-local value table plus exact defining-operation/output links instead.
- Rebuilt and rewrote the paired computed-return reports, then verified snapshots, ran the recursive Global DFG filter, the dependent Class Recovery suite, and Mermaid parsing.
- 2026-10-24 07:25:41 UTC: Recorded final validation and remaining G06 boundaries.

## Implementation Details

- Extended [global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm) so each recursive call proof may retain an ordered vector of supported full-width literal `INT_ADD`/`INT_SUB` operations, with the existing final-operation key retained for locating the returned SSA producer.
- The proof accepts only one straight-line continuation block that ends in RETURN. It requires the first transform input to be the exact RAX call effect for that callsite, each later transform input to be the preceding operation's exact SSA output, and each operation output to be the exact RAX slice defined by that operation. `INT_SUB` still requires the carried value in operand zero. Arithmetic remains symbolic; it is neither folded nor represented as an exact copy.
- Solver provenance now includes every transform operation and the exact recursive call operation. The bounded transform count includes every operation in the root member's proved chains.
- Updated [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm): the mutual-recursion positive case now contains an ADD-then-SUB chain in both functions and asserts intermediate/final outputs, exact call provenance, chain-operation provenance, raw-reference parity, telemetry, and traversal. The no-independent-base negative test remains and rejects fabricated values.
- Rewrote the positive categorized report at [MutualRecursiveComputedReturnsKeepBothSymbolicExpressionRoutes.md](../services/global_dfg/tests/reports/interprocedural/MutualRecursiveComputedReturnsKeepBothSymbolicExpressionRoutes.md). The report now shows both operations in each function's Low P-code, SSA and traversal diagrams.
- Updated [tests/README.md](../services/global_dfg/tests/README.md) and the G06 progress entry in [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). G06 remains explicitly incomplete.

## Problems and Resolutions

- The first compile failed because the new SSA-chain proof tried to read `function` and `graph_version` from `GlobalDfgValue`, but those identity fields belong to the containing graph/reference, not the value row. The proof already searches a graph-local `values_by_id` table, so the corrected check uses the exact value ID, `kind`, `defining_operation`, storage slice, and owning operation's `output` link. The corrected module compiled and the integration cases passed.
- A chain can be unsound if it merely writes the same register repeatedly without consuming the previous SSA definition. To prevent that, validation now checks both directions of each local edge: the next operation input identifies the previous operation output, and the preceding operation's `output` points back to the same graph-local value row.
- The Class Recovery mode rebuilt many dependent C++ module/test objects after the Global DFG module changed. This was expected module dependency invalidation, not a source or test failure; the dependent suite eventually completed successfully.

## Validation

- Passed: ` .\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.MutualRecursiveComputedReturnsKeepBothSymbolicExpressionRoutes --snapshot-mode=REWRITE` after the initial correction; the updated two-operation fixture passed and regenerated its report (about 85.6 seconds including build).
- Passed: ` .\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.MutualRecursiveComputedReturnsKeepBothSymbolicExpressionRoutes:GlobalDfgLowPcodeReports.MutualRecursiveComputedReturnsWithoutBaseRemainUngrounded --snapshot-mode=REWRITE` after bidirectional SSA output validation; both cases and report generation passed (about 84.8 seconds including build).
- Passed: the same two-test command with `--snapshot-mode=VERIFY`; both report snapshots matched (about 60.2 seconds including dependency rebuild).
- Passed: ` .\build.bat global_dfg --test --gtest_filter=*Recursive* --snapshot-mode=VERIFY`; the recursive-filtered Global DFG CTest target passed (about 2.1 seconds).
- Passed: ` .\build.bat class_recovery --test --snapshot-mode=VERIFY`; both `class_recovery_tests` and `class_recovery_mermaid_validation` passed. The test executable took 46.97 seconds and Mermaid target took 22.19 seconds; total reported CTest time was 69.20 seconds. The complete wrapper/build command took about 240 seconds due to dependent module recompilation.
- Passed: `node .\validate_mermaid_reports.mjs ..\..\..\global_dfg\tests\reports\interprocedural` from `services/class-recovery/tests/mermaid_validation`; 388 diagrams across 40 reports parsed (about 2.1 seconds).
- Passed: `git diff --check` for the changed service, test, report, README, plan, and this task report (about 0.2 seconds; Git emitted only expected CRLF normalization warnings).
- Failed attempt recorded: the first ` .\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.MutualRecursiveComputedReturnsKeepBothSymbolicExpressionRoutes --snapshot-mode=REWRITE` stopped during compilation after about 13.7 seconds because the proof referenced nonexistent `GlobalDfgValue::function` and `GlobalDfgValue::graph_version` members. The ownership check was corrected as described above; no test or report was run in that attempt.

## Performance and Process Reflection

- Wall-clock duration from report creation at 07:13:46 to final update at 07:25:41 UTC was about 11 minutes 55 seconds. Build/test commands consumed about 8 minutes 7 seconds of that time; source inspection/editing, report review, Mermaid/diff checks, and documentation updates took about 3 minutes 48 seconds (estimated from the command timeline).
- The source module and Global DFG test executable were rebuilt more than once because the wrapper reconfigured module dependencies. After the final rebuild, snapshot VERIFY and recursive-filter execution were fast. The Class Recovery verification took the most wall time because 33 dependent build objects were refreshed; it was run once at the dependent-feature milestone rather than repeatedly during edits.
- The first compile failure was caught in a single focused build. Reviewing the contract's `GlobalDfgValue` and `GlobalDfgOperation` definitions before editing would have avoided that retry. No full-project build was run because the changes affect Global DFG and its Class Recovery consumer, both of which received focused validation.
- No agents, parallel worktrees, blocked files, rebases, or duplicated implementation occurred. The source graph and the task report are in the current worktree only.

## Final Outcome

- Completed this increment: bounded multi-operation full-width literal ADD/SUB chains in eligible recursive return equations, exact SSA-chain proof checks, per-operation provenance and telemetry count, an expanded positive integration fixture/report, and existing no-base negative coverage.
- Remaining G06 work includes mixed identity/computed routes, broader operators and expression shapes, branching/local-loop equations, recursive memory and a shared value/MemorySSA lattice, widening, and certificate invalidation. Other Program Semantic Model gates also remain. The overall goal stays active; this increment does not claim full plan completion, and no commit was created.
