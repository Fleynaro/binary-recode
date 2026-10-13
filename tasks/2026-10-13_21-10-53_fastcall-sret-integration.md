# Windows x64 Aggregate Return Integration Test

## Task Statement

Audit the Global DFG integration tests for existing coverage of a function returning a structure by value into caller-owned stack storage. If that case is absent, add a two-function Low P-code integration test using the Windows x64 fastcall convention: the caller invokes a function such as `create_ped()`, the returned structure is materialized in caller stack storage rather than modeled as a source-level pointer, and the test verifies the ABI boundary and resulting data flow. Generate the usual Markdown report, review it for ABI and DFG correctness, and run the focused test.

## Execution Timeline

- **2026-10-13 21:10:53 UTC** - Started by searching Global DFG integration sources and report snapshots for aggregate-return, hidden-result, and sret coverage.
- **Coverage audit** - Found no Global DFG integration fixture for an aggregate returned by value into caller-owned storage. Existing register returns, pointer out parameters, and class-recovery constructors test distinct behavior.
- **ABI check** - Confirmed Microsoft's [x64 calling convention documentation](https://learn.microsoft.com/en-us/cpp/build/x64-calling-convention?view=msvc-170): a 12-byte structure is returned through caller-allocated memory, its hidden destination pointer is the first argument in RCX, and the callee also returns that address in RAX.
- **Fixture implementation** - Added `FastcallReturnsPedIntoCallerStackBuffer`, a two-function Low P-code case with a 12-byte stack-local `Ped`, 32-byte shadow space, hidden RCX destination, callee stores at offsets 0/4/8, and RAX pointer echo. Added address and call-boundary assertions, telemetry span checks, and report generation.
- **Report review** - The first report showed the correct ABI mechanics but revealed that the caller's local LOAD records remain separate from query-time callee memory effects. Updated assertions to prove each caller LOAD uses the same `RSP + 0x20/0x24/0x28` object range and added an explicit report observation so it does not imply a direct STORE-to-LOAD SSA edge.
- **Fixture-source polish** - Made both explanatory C snippets valid C with a `typedef` and `<stdint.h>`. One edit initially dropped the caller raw-string delimiter and failed compilation; restored the delimiter and reran the focused rewrite successfully.
- **Final verification** - Rewrote the reviewed golden, then ran the new fixture and existing six-argument fastcall report in VERIFY mode. Both passed. `git diff --check` also passed.
- **2026-10-13 21:27:12 UTC** - Finalized the execution record. Total wall-clock duration was 16 minutes 19 seconds.

## Implementation Details

- Added the new integration fixture to [global_dfg_boundary_integration_tests.cppm](../services/global_dfg/tests/global_dfg_boundary_integration_tests.cppm). The caller reserves `0x38` bytes, including the Win64 `0x20`-byte shadow-space area, and uses `RSP + 0x20` as the 12-byte `Ped` destination. It passes that address in RCX, then loads the three fields from offsets `+0`, `+4`, and `+8`.
- The callee stores `type=2`, `health=100`, and `flags=0x15` through RCX, copies RCX into RAX, and returns. The test verifies the exact stack-derived call input, RAX's callee definition, all three memory effects through `resolve_call_output`, the caller LOAD address calculations, two-way call-argument traversal edges, and relevant query spans.
- Centralized the deterministic Windows x64 ABI fixture profile and readable register aliases in [global_dfg_test_support.cppm](../services/global_dfg/tests/global_dfg_test_support.cppm); the existing six-argument fastcall fixture now uses the shared profile helper. The new report excludes only unused narrow XMM aliases so all declared report aliases have evidence.
- Added coverage notes to [tests/README.md](../services/global_dfg/tests/README.md) and checked in the generated [FastcallReturnsPedIntoCallerStackBuffer.md](../services/global_dfg/tests/reports/FastcallReturnsPedIntoCallerStackBuffer.md) snapshot.

## Problems and Resolutions

- **Missing direct Result import** - The first compile failed because the new shared ABI helper named `recode::core::Result` without directly importing its diagnostics module. Added `import recode.core.diagnostics;`; the next build passed.
- **Unused report aliases** - A later report check rejected XMM low-lane aliases that the new graph never reads. Kept the ABI profile complete, but removed those unused 4-byte labels from this report's alias map. The report now names the full ABI register alternatives while only declaring ranges the fixture can evidence.
- **Local memory versus call-query evidence** - The generated caller memory table marks its LOAD effects unknown and does not create direct local SSA edges from callee STOREs to caller LOADs. This fixture checks the current supported query contract instead: `resolve_call_output` resolves the exact callee stores when queried through the hidden result pointer, and separate assertions prove that the caller LOAD addresses coincide with that stack object. The report explicitly records this distinction; no broader memory-model behavior was changed.
- **Raw-string delimiter in source sketch** - An edit to make the C snippet valid dropped the C++ raw-string opener and triggered cascading parser errors. Restoring `R"c(` fixed the source; the rewrite build and final VERIFY both passed.
- No unresolved build, report, or test failures remain.

## Validation

- Coverage audit: `rg` over `services/global_dfg/tests` for aggregate, sret, hidden return, return buffer, and related patterns; no equivalent Global DFG structure-by-value test existed.
- ABI behavior: reviewed the official Microsoft x64 calling-convention page linked above.
- Final report generation: `services\global_dfg\build.bat --test --gtest_filter=GlobalDfgBoundaryIntegration.FastcallReturnsPedIntoCallerStackBuffer --snapshot-mode=rewrite` passed after the final source-sketch edit. The test completed in 0.06 seconds; command wall time was 10.4 seconds with the build already configured.
- Final focused snapshot verification: `services\global_dfg\build.bat --test --gtest_filter=GlobalDfgBoundaryIntegration.FastcallReturnsPedIntoCallerStackBuffer:GlobalDfgLowPcodeReports.MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument --snapshot-mode=verify` passed. The CTest executable completed in 0.07 seconds, the CTest invocation took 0.15 seconds, and command wall time was 34.4 seconds including CMake/vcpkg configuration and compilation. Both the new report and the existing fastcall report were verified.
- Twelve build/test commands were run in total: five successful REWRITE runs and four successful VERIFY runs, plus three failed iterations (missing import, unused aliases, and a missing raw-string opener). All failures were resolved. `git diff --check` passed six times.
- The report's ABI, Low P-code, memory, call graph, and traversal sections were inspected manually. The focused GoogleTest validates report snapshots and report invariants; no standalone Mermaid renderer/parser was run. No formatter, static analyzer, or full Global DFG suite was run because the change is isolated to this fixture and its shared test helper.

## Performance and Process Reflection

- Total elapsed wall time was 16 minutes 19 seconds. Investigation, edits, report inspection, and documentation took an estimated 9 minutes 56 seconds; build/test execution and waiting took an estimated 6 minutes 23 seconds, derived from measured command durations.
- The focused build/report command ran twelve times because the shared ABI aliases, the report, and its assertions were refined in stages. Snapshot-mode transitions triggered CMake/vcpkg setup and module dependency scanning; this dominated validation time, while individual test executions stayed below 0.1 seconds. Three failures were iteration defects (an import, unused alias labels, and a raw-string opener), not environment or service failures. No parallel agents, worktree conflicts, or duplicated edits occurred.
- A faster iteration would have been to settle the shared alias contract and inspect the caller memory table before the first golden rewrite, and to check raw-string delimiters in the source diff before starting a build. No full suite was needed for this isolated fixture change.

## Final Outcome

The audit found no prior structure-by-value stack-return test, so the requested fastcall sret fixture and its Markdown report are now present. The ABI boundary, hidden pointer return, structure field stores, caller stack addresses, traversals, and query spans are asserted and the focused new and existing report tests pass in VERIFY mode. The implementation intentionally leaves the local LOAD-to-callee-STORE SSA relationship as query-time memory-effect evidence rather than claiming a direct local DFG edge. No runtime or unrelated Global DFG behavior was changed, and no commit was requested or created.
