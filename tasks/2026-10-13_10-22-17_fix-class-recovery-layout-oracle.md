# Fix Class Recovery Source Layout Oracle

## Task Statement

Resolve review finding CR-01 by making the class recovery source-model declarations consistent with the field offsets emitted by the Low P-code fixture and expected by the oracle. Keep the intended machine offsets, make padding explicit, improve regression coverage, regenerate the affected Markdown golden report, and validate the focused class recovery integration test.

## Execution Timeline

- 2026-10-13 10:22:17 UTC: Started the CR-01 fix in the isolated `global-isolated-dfg` worktree. The review/task reports from the preceding review task were already staged; preserve those changes.
- 2026-10-13 10:22-10:26 UTC: Inspected the fixture builders, source sketch, oracle rows, golden verification, and CR-01 review evidence. Chose to preserve the existing P-code offsets and model their padding explicitly.
- 2026-10-13 10:26-10:28 UTC: Added compiled typed layout counterparts, shared padding/offset constants, runtime member-offset assertions, and report-text checks. Ran the focused test once; it failed only because the generated class report now had the expected four padding declarations absent from the golden.
- 2026-10-13 10:28-10:29 UTC: Inspected the generated-versus-golden diff, updated the class recovery golden, reran the focused test successfully, checked the diff, and updated the historical review finding to Resolved.

## Implementation Details

- Primary source: [`class_recovery_integration_tests.cppm`](../services/global_dfg/tests/class_recovery_integration_tests.cppm).
- Affected class-focused golden: [`InterproceduralClassRecovery.md`](../services/global_dfg/tests/reports/InterproceduralClassRecovery.md).
- The intended offsets remain those represented in Low P-code: Vehicle `0x20`, Ped `0x24`, Player `0x30`, and NPC `0x34`. The printable source sketch now includes 8, 12, 24, and 28 reserved bytes respectively after each base subobject.
- Added compiled typed layout counterparts and shared byte counts so fixture emission, `OracleField` expectations, and typed member-offset checks use the same offsets. Added static assertions for base and expected derived positions, plus assertions that the printable declarations contain the same padding sizes.
- Updated the [`CR-01 review finding`](../services/global_dfg/review/2026-10-13_10-07-10_class-recovery-report-review.md#L29) with its resolved status and follow-up validation. The raw report sketch remains explanatory text; the typed counterpart is what the compiler lays out.

## Problems and Resolutions

- The initial focused run reported a golden mismatch after the source sketch changed. Inspection showed only the intended four padding declarations and explanatory comments had changed; P-code and recovered rows were unchanged. Updated the class recovery golden and reran the test successfully.
- One early PowerShell `rg` diagnostic command had an unterminated quote and returned a parser error; rerunning with single-quoted search expressions succeeded. This was a command-quoting issue and did not affect source files.

## Validation

- Ran twice: `.\build.bat global_dfg --test --gtest_filter=GlobalDfgClassRecovery.ReconstructsInterproceduralLayoutsFromLowPcode`.
  - First run: compilation succeeded; the owning test failed on the expected class-report golden mismatch. Approximate command duration: 13.7 seconds.
  - Second run after reviewing and updating the golden: passed, CTest `1/1`; command duration about 2.1 seconds and CTest reported `0.08` seconds.
- `git diff --check` passed for the final changes. Also inspected the generated-versus-golden diff; it contained only the four explicit padding declarations and comments.
- Did not run the full Global DFG or project test suite; the focused test owns both affected class recovery goldens and layout assertions.

## Performance and Process Reflection

- Total wall-clock duration was about 7 minutes 27 seconds (10:22:17-10:29:44 UTC). Estimated breakdown: investigation 2 minutes, editing and review updates 3 minutes, build/test and golden comparison 20 seconds, and report/final diff checks 2 minutes; the remainder was interactive tool and response time.
- The focused owning test was used instead of the full suite because only one class recovery integration fixture and its golden changed. The first run was useful to expose the deliberate baseline delta; after confirming its contents, the same focused test was rerun once.
- One command retry was spent correcting a PowerShell quote; no build retries, dependency setup, or wait/poll cycles were needed. No parallel-agent or worktree conflicts occurred.
- A similar fix would be faster if the report generator could render directly from the compiled layout model, eliminating the need to verify a typed counterpart against printable source text.
- No parallel agents or worktree operations are planned.

## Final Outcome

- CR-01 is resolved: the displayed source layout now accounts for all four Low P-code offsets, and tests bind the P-code, oracle expectations, compiled layout checks, and report declarations together.
- The affected golden is [`InterproceduralClassRecovery.md`](../services/global_dfg/tests/reports/InterproceduralClassRecovery.md); the Global DFG golden did not change because the Low P-code and graph are unchanged.
- Remaining limitation: the explanatory source snippet itself is not compiled as a translation unit, although its specific derived-field names and padding sizes are asserted against compiled typed layout counterparts.
