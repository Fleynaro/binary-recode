# P5 Affine Guard Boundary Coverage Execution Report

## Task Statement

Continue the active Program Semantic Model goal in the `global-isolated-dfg` worktree. Strengthen P5 affine scalar-guard coverage with Low P-code integration cases that prove width-modular wraparound and same-width subtraction, while rejecting a reversed constant-minus-variable expression. Preserve the existing call-only relay and provenance assertions, regenerate and inspect the paired reports, and validate the focused test. Do not change production semantics unless the new boundary tests reveal a defect; do not claim the overall PSM objective is complete.

## Execution Timeline

- 2026-11-02 08:14:16 UTC: Created this report before editing the fixture.
- 2026-11-02, about 08:16 UTC: The first focused build exposed an invalid `operator->` use on a semantic occurrence-table iterator. Changed the test helper to dereference the iterator explicitly.
- 2026-11-02, about 08:18 UTC: Added the wrapping, supported subtraction, and rejected reversed-subtraction routes, with MAY/provenance and exact-group assertions; regenerated both report snapshots.
- 2026-11-02, about 08:20 UTC: Inspected the backward traversal diagram and confirmed it includes the new arithmetic operations and all caller routes. Tightened the report summary to describe the model's aggregate unsupported frontier accurately.
- 2026-11-02, about 08:22 UTC: Rebuilt and reran the focused test after the report-text correction; the test and loader identity target passed.
- 2026-11-02, about 08:23 UTC: Parsed all diagrams in the paired reports and confirmed generated and checked-in Markdown agree by SHA-256.
- 2026-11-02 08:24 UTC: Staged the 381 pending paths in the requested worktree and committed them as `662b549b150b60039fa9fd9a55f8a3e076f10ee9` (`Update semantic model analysis and integration coverage`).

## Implementation Details

Extended [`class_recovery_type_capability_tests.cppm`](../services/class-recovery/tests/class_recovery_type_capability_tests.cppm) with three independent Low P-code callers through the existing call-only relay:

- `UINT32_MAX + 8` at 32 bits wraps to the reader's selector value `7` and produces a MAY field type-use relation.
- `8 - 1` exercises the supported same-width `x - constant` case and produces the corresponding MAY relation.
- `1 - 0xfffffffA` also evaluates to `7` modulo 2^32 for this input, but remains unsupported because the constant is the left operand. It produces no field type-use relation.

The positive cases require operation, call-boundary, and projected-call provenance. All three computed values must remain outside their source selector's exact-value group. The unsupported candidate is reported through the model's aggregate guarded-projection frontier. Production semantics were not changed.

Updated the test catalog in [`tests/README.md`](../services/class-recovery/tests/README.md), the P5 milestone in the [Program Semantic Model plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md), and the paired semantic/raw-DFG snapshots:
[`semantic report`](../services/class-recovery/tests/reports/semantic_model/ScalarGuardRebasesAcrossCallOnlyRelay.md) and
[`Global DFG report`](../services/class-recovery/tests/reports/global_dfg/interprocedural/ScalarGuardRebasesAcrossCallOnlyRelay.md).

## Problems and Resolutions

- The first focused build failed after 12.9 seconds because `SemanticNodeIndexTable::const_iterator` has no `operator->`. Replaced `entry_occurrence->exact_value_group` with `(*entry_occurrence).exact_value_group`; subsequent focused builds compiled and passed.
- A full-root Mermaid validator invocation exceeded its 30-second result window and returned no captured exit code. The process was no longer present at the next check, so that broad attempt is recorded as inconclusive. A focused run of Mermaid's actual parser subsequently validated all 45 diagrams in the two changed reports.
- An attempted shell command that combined process control with temporary-directory cleanup was rejected before execution by the command safety layer. It made no changes. The focused parser was run from stdin against the two report files instead, avoiding temporary files.
- A `Get-Date -AsUTC` bookkeeping command failed because this Windows PowerShell version does not support that parameter; a separate `[DateTime]::UtcNow` query supplied the UTC timestamp. One combined status command also had a PowerShell parenthesis typo and was immediately rerun correctly. Neither issue affected source, reports, or validation.
- One initial documentation patch did not match the actual source-summary wording and changed nothing. After inspecting the source, applied the correction to the right lines and regenerated the snapshots.

## Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityIntegration.RebasesScalarGuardAcrossCallOnlyRelayByExactAndAffineActuals --snapshot-mode=REWRITE`
  - Run 1: compile failure after 12.9 seconds; fixed the iterator access described above.
  - Run 2: passed in 22.3 seconds; CTest ran the focused GoogleTest and loader identity target (2/2 targets, 0.75 seconds total).
  - Run 3, after tightening the generated report summary: passed in 24.2 seconds (2/2 targets, 0.30 seconds total).
- Mermaid's pinned parser, invoked against the paired reports: passed twice, first in 3.9 seconds and finally in 2.0 seconds; **45 diagrams across 2 reports** parsed successfully.
- SHA-256 comparison after the final REWRITE confirmed each generated report equals its checked-in snapshot byte-for-byte.
- `git diff --check`: passed with exit code 0. The working tree contains existing line-ending normalization notices from Git, but no whitespace errors.
- The full Class Recovery suite was not rerun for this test-only boundary extension. The focused integration case exercises all new positive and negative routes; the broader suite had passed before this extension.

## Performance and Process Reflection

Elapsed wall time from report creation through commit and final status check was about **10 minutes 21 seconds**. Editing and fixture inspection took about 3 minutes; report/traversal and build investigation took about 4 minutes; compilation and test execution took about 59 seconds over three build invocations; focused Mermaid parsing took about 6 seconds. The inconclusive broad parser invocation used one 30-second result window. Timing buckets are approximate because command setup and tool overhead overlap. One compile retry was needed; no agent, worktree, rebase, or file-lock conflicts occurred. A focused CTest filter was appropriate because production code did not change, while both generated reports were separately checked with the real Mermaid parser.

## Final Outcome

The requested affine boundary coverage, generated reports, traversal diagrams, documentation, and focused validations are complete in `global-isolated-dfg`. Commit `662b549b150b60039fa9fd9a55f8a3e076f10ee9` contains the 381 pending paths from this worktree. The final status check found a clean worktree. The complete Program Semantic Model goal remains active: this closes only the modular-boundary cases for the bounded scalar-affine guard rule; broader P5 constraints, P10/P12 gates, L11 scale validation, and other plan items remain open.
