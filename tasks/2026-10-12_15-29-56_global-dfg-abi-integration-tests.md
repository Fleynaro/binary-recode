# Global DFG ABI Integration Scenarios

## Task Statement

Add two Low P-code integration scenarios to the Global DFG service tests. The first must exercise a diamond-shaped control-flow join and verify that the value merge is represented by an edge-indexed PHI. The second must exercise a caller function invoking a callee with six parameters under the Microsoft x64 `__fastcall` convention: argument two is a 32-bit `float`, the first four logical positions use their ABI register slots, and positions five and six arrive on the stack. Render each scenario in a generated Markdown report with readable CFG/DFG graphs and explanatory commented C sketches. Validate the new cases with the focused Global DFG tests.

## Execution Timeline

- 2026-10-12 15:29:56 UTC — Began by checking current worktree status, the integration fixture conventions, ABI slot definitions, stack mapping behavior, and report generator interface.
- 2026-10-12 15:30–15:32 UTC — Added the diamond fixture, exact PHI incoming-edge checks, and the first six-argument calling-convention fixture. The initial draft used `double`; on reviewing the user's requested type, corrected it to a 32-bit `float` carried in the four-byte XMM1 slice.
- 2026-10-12 15:32–15:34 UTC — Added ABI provenance assertions for four register slots and two stack slots, C sketches and report observations. Updated report-generator wording to clarify that convention interpretations come from fixture facts/assertions, not from C sketches.
- 2026-10-12 15:32–15:35 UTC — Ran builds to generate the two new reports and refresh the existing three reports after the explanatory wording change. The first run confirmed the new semantic assertions and failed only because new golden files did not yet exist; the next report-focused run generated the new golden output and exposed expected stale/missing baselines.
- 2026-10-12 15:35–15:36 UTC — Inspected the generated reports, updated the goldens, ran all five report integration tests and then the complete Global DFG test suite. Both passed. A final static report scan and `git diff --check` passed.
- 2026-10-12 15:36–15:37 UTC — Removed the now-obsolete report generated from the superseded `double` draft, confirmed only the final `float` fastcall report remains, and rechecked the task report and diff whitespace.

## Implementation Details

Added two report-producing tests to [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm). The diamond test confirms that one PHI for the shared temporary has exactly two inputs, carries the distinct e4/e5 incoming-edge identities, points to the consuming join block, and merges the two expected branch constants. The Microsoft x64 call test models arguments 1, 2, 3, and 4 in RCX, XMM1, R8, and R9, with argument 2 as a four-byte IEEE-754 `float`; arguments 5 and 6 are written in the caller's outgoing stack area. It checks that the callee-entry stack slots at 0x28 and 0x30 resolve to caller offsets 0x20 and 0x28 after accounting for the return address, and that each of the six locations reaches the intended constant write.

Added explanatory commented C sketches and observations to [DiamondJoinUsesExactIncomingEdgePhi.md](../services/global_dfg/tests/reports/DiamondJoinUsesExactIncomingEdgePhi.md) and [MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument.md](../services/global_dfg/tests/reports/MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument.md). Updated the three existing report baselines because the report's general ABI note now accurately distinguishes fixture-established conventions from source-sketch inference. Updated [tests/README.md](../services/global_dfg/tests/README.md) to document the added coverage.

## Problems and Resolutions

The first implementation draft represented argument two as `double`, which was broader than the requested C `float`; corrected the ABI register slice and bit pattern to 32-bit float before accepting its baseline. Its obsolete intermediate report was removed after the correction. Initial test failures were expected golden setup failures: the new reports did not exist yet, and the shared ABI explanation had changed in the three existing reports. The fixtures' semantic assertions passed, the final goldens were reviewed and installed, and the final integration/full-suite runs passed. No known behavior or validation limitation remains.

## Validation

- `.\build.bat global_dfg --test` — run 1: compiled successfully and ran 44 tests; 42 passed and the two new integration cases reached the golden comparison but failed because their reports were not yet checked in. About 30.2 seconds including CMake reconfiguration/build; test process about 0.18 seconds.
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.*` — run 2: all five integration scenarios executed; baselines failed because the three existing reports had stale ABI wording and the two new reports had no golden files. About 16.5 seconds including generator recompilation; GoogleTest took 31 ms.
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.*` — run 3: passed all five report integration cases against the first reviewed baselines; this version used `double` and was superseded after correcting the requested parameter type. About 1.93 seconds, GoogleTest 70 ms.
- `.\build.bat global_dfg --test` — run 4: passed all 44 tests against that same intermediate `double` draft; superseded by the final 32-bit float version. About 1.78 seconds, CTest 80 ms.
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.DiamondJoinUsesExactIncomingEdgePhi:GlobalDfgLowPcodeReports.MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument` — run 5: diamond passed; the float call test's semantic and call-input assertions passed before the expected missing-golden error. About 6.9 seconds including test recompilation; test process took 7 ms.
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument` — run 6: all semantic assertions passed; the command ended at the expected missing-golden error while generating the corrected float report. About 7.2 seconds including recompilation; test process took 5 ms.
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.*` — run 7: passed all five final report integration cases; about 1.77 seconds, GoogleTest 40 ms.
- `.\build.bat global_dfg --test` — run 8: passed the complete final 44-test service suite; about 1.78 seconds, CTest 70 ms.
- Golden-report assertions — passed for all checked-in reports: balanced `<details>` tags; no old `const:` or `unique:0x` storage spellings; required float, XMM1 and stack evidence; distinct diamond PHI edge labels; and no `#include <stdint.h>` in the report fixture source.
- `git diff --check` — passed. Git printed standard working-copy LF-to-CRLF notices, with no whitespace errors.

## Performance and Process Reflection

Total elapsed wall time was about 8 minutes 1 second (15:29:56–15:37:57 UTC). Approximate active editing took 115 seconds; source/ABI investigation and report review took 155 seconds; eight build/test invocations took about 68 seconds; report generation and baseline updates took about 55 seconds; tool startup, final cleanup, and short handoffs took about 89 seconds. There were no idle waits or worktree conflicts. Four test commands ended with expected golden-related failures while baselines were absent or stale; two other runs passed against the intermediate `double` draft and were repeated after correcting the requested type. Each generated final report was inspected before copying; then both the focused report suite and full service suite passed. The extra ABI note edit caused the three existing reports to be refreshed, but prevented a misleading report statement. For similar additions, checking the requested type width before the first fixture draft would avoid one compile and golden regeneration cycle.

## Final Outcome

Both requested Low P-code integration scenarios, semantic assertions, commented C sketches, generated Markdown reports, and test documentation are complete. The five report integration tests and all 44 Global DFG service tests pass. The calling-convention fixture explicitly models the Microsoft x64 positional register/stack layout; it does not invoke a native compiler or claim source-prototype inference by the service.
