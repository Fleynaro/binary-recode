# Extend Class Recovery Constructor and Shared-Pointee Coverage

## Task Statement

Extend the class recovery integration fixture with additional constructor and nested-object cases. Add a second field to `XXX`; exercise one `XXX` field from the Entity hierarchy and the other from the Actor hierarchy. Add a function that constructs `XXX` and initializes both fields to default values. Add constructor functions for `Entity`, `Vehicle`, `Actor`, and `Player`; each initializes its fields, and the derived constructors invoke their base constructor. Add a self-referential pointer field to `Vehicle` and initialize it in the Vehicle constructor. In the `Independent source-model oracle` section of `InterproceduralClassRecovery.md`, list bodyless function declarations associated with each structure immediately after that structure. Inspect the generated class recovery reports for incorrect DFG/CFG, traversal, field offsets, or recovered layouts; fix the class recoverer if the reports expose analysis errors.

## Execution Timeline

- 2026-10-13 10:52:06 UTC: Started by preserving the current worktree state and locating the class recovery fixture, recoverer, and golden report.
- Pending: design the Low P-code constructor fixtures, update source-model/reporting, run focused tests, inspect reports, and finalize.

## Implementation Details

- Main integration fixture: [`class_recovery_integration_tests.cppm`](../services/global_dfg/tests/class_recovery_integration_tests.cppm).
- Recovery implementation to inspect and change only if generated evidence demonstrates a defect: [`class_recovery.cppm`](../services/global_dfg/src/class_recovery.cppm).
- Class recovery report golden: [`InterproceduralClassRecovery.md`](../services/global_dfg/tests/reports/InterproceduralClassRecovery.md).

## Problems and Resolutions

- Pending.

## Validation

- No validation commands have run yet. Planned checks are the owning class recovery integration test, generated-versus-golden report comparison, `git diff --check`, and manual inspection of both class recovery reports.

## Performance and Process Reflection

- Duration and time spent investigating, editing, building, testing, and waiting: pending.
- Prefer the narrow class recovery integration test while iterating; broaden validation only if implementation changes require it.
- No parallel agents or worktree operations are planned.

## Final Outcome

- Pending.
