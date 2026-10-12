# Global DFG Report Readability

## Task Statement

Update every checked-in Global DFG integration report and its Markdown report generator. Render constant storage without the `const:` tag (for example, `const:0x123400:8` as `0x123400:8`) and render unique storage as `u_<offset>:<size>` (for example, `unique:0x28:4` as `u_28:4`) consistently in tables and graph labels. Put the tables belonging to `CFG and exact incoming-edge slots`, `Local DFG`, and `SSA values and sparse entries` inside collapsed Markdown sections while keeping CFG and DFG diagrams visible outside those sections. Update generated golden reports and validate the owning tests.

## Execution Timeline

- 2026-10-12 15:19:18 UTC — Started by inspecting the report generator and current worktree status.
- 2026-10-12 15:19–15:20 UTC — Updated the common storage formatter, normalized tagged constant/unique identities in guard expressions, and wrapped the CFG edge table, Local DFG operation table, and SSA values table in `<details>` sections. Mermaid blocks remain outside those sections.
- 2026-10-12 15:20 UTC — Ran the focused build/test command. Compilation succeeded; the three golden-report comparisons failed as expected because their checked-in baselines still had the old formatting. Inspected generated-versus-fixed content, confirmed only the requested report presentation changed, and copied the generated reports into the owning `reports/` directory.
- 2026-10-12 15:20 UTC — Hardened guard-token parsing so malformed diagnostic text remains unchanged rather than throwing during report generation.
- 2026-10-12 15:20–15:21 UTC — Re-ran the focused build/tests successfully and checked all golden reports for legacy storage tags, balanced collapsible tags, required sections, and the `u_28:4` example. `git diff --check` passed.

## Implementation Details

The report generator now uses one readable representation for storage identities everywhere it renders them: fixture register aliases still take precedence; constants use `0x<offset>:<width>`; unique temporaries use `u_<offset>:<width>`; other spaces retain their tagged identity. Guard expressions also normalize decimal or hexadecimal offsets into that representation. The three requested tables are independently collapsible while the corresponding headings and Mermaid CFG/DFG diagrams remain visible. Updated the golden reports at [IrreducibleThreeEntryStateMachine.md](../services/global_dfg/tests/reports/IrreducibleThreeEntryStateMachine.md), [OverlappingSubregisterWritesThroughLoopJoins.md](../services/global_dfg/tests/reports/OverlappingSubregisterWritesThroughLoopJoins.md), and [TransitRegisterAcrossThreeFunctions.md](../services/global_dfg/tests/reports/TransitRegisterAcrossThreeFunctions.md).

## Problems and Resolutions

The first post-change test run reported three golden mismatches. The generated report text showed the requested normalized storage labels and collapsible table sections, so these were expected fixture-baseline mismatches rather than graph behavior changes; updating the three checked-in golden reports resolved them. A first ad hoc PowerShell balance check used `String.Split` and produced a false imbalance because of overload behavior; replacing it with explicit regex match counts passed for every report. No implementation limitation remains known.

## Validation

 - `.\build.bat global_dfg --test` — run 1: completed compilation and ran all 42 GoogleTests; 39 passed and the 3 Markdown golden comparisons failed against the intentionally stale baselines. Command elapsed about 30.2 seconds including CMake reconfiguration and compilation; GoogleTest itself took 41 ms.
- `.\build.bat global_dfg --test` (run 2) — passed, 42/42 tests; 1.88 seconds. This validated the updated golden reports before the final parser-hardening edit.
- `.\build.bat global_dfg --test` (run 3) — passed, 42/42 tests after parser hardening; 13.25 seconds including recompilation.
- PowerShell report scan — passed for all three goldens: no `const:` or `unique:0x` tags remain, collapsible sections are balanced, all requested headings exist, and `u_28:4` is present in the multi-function report. The first version of this check was invalid due to the shell `Split` overload and was immediately replaced with regex counts.
- `git diff --check` — passed; Git emitted only its standard LF-to-CRLF working-copy notices for edited files.

## Performance and Process Reflection

Total wall-clock time was about 2 minutes 25 seconds (15:19:18–15:21:43 UTC). Approximate active editing took 30 seconds; investigation, generated-versus-golden inspection, and report scanning took about 60 seconds; builds/tests took about 45 seconds across three runs; tool startup and brief command handoffs account for the remaining 10 seconds. No long idle waits occurred. One baseline-mismatch run was necessary to generate and inspect the new golden output, and a second passing run checked the updated reports before a small parsing-hardening change; a third focused run covered that final change. The focused Global DFG target was appropriate because only its test report generator and report goldens changed. The initial shell balance-check retry cost under one second. No agent or worktree conflicts occurred. A future generator-level unit test could isolate unusual malformed guard-token text, though the report generator is currently exercised by the owning integration tests and the golden contracts.

## Final Outcome

All requested report display changes are implemented and the three golden reports are updated. CFG and DFG diagrams stay visible; only their related tables collapse. Focused build/tests pass 42/42. No runtime behavior or graph contents were intentionally changed.
