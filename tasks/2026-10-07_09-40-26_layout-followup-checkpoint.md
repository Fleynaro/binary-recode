# Hypothesis Layout Follow-up Checkpoint

## Task Statement

Continue the active goal of completing all major work in `todo/hyp-system/HYPOTHESIS_SYSTEM_INTEGRATION_PLAN.md`. Use `todo/hyp-system/HYPOTHESIS_SYSTEM_PROGRESS_REPORT.md` to find remaining requirements, realize the initial intent in `todo/hyp-system/IDEA.md`, and add and run the required regression coverage in `todo/hyp-system/HYPOTHESIS_SYSTEM_TEST_PLAN.md`. Treat the current worktree as authoritative, implement a concrete open requirement with suitable tests, and keep the plan, progress report, test plan, and test ledger accurate. The overall goal should remain active while any integration-plan work remains.

## Execution Timeline

- **2026-10-07 09:40:26 UTC** - Started this checkpoint and created the execution report before investigating current project state.
- **Investigation** - Read the latest progress checkpoints and the LAYOUT-04 test contract, then traced the existing no-PDB RPC fixture and aggregate integration case. Identified the specific open acceptance gap: project and UI tests covered explicit union grouping, but the native RPC fixture did not produce a same-offset pair.
- **Implementation** - Added an exported uncalled fixture function with volatile four-byte and eight-byte reads at `+0x50`. Extended the real RPC case to assert both field propositions cite one DFG, reject an ungrouped overlap without revision change, accept one explicit group as a two-field partial aggregate, report partial currentness, and replay idempotently. Added a deterministic golden Markdown report and updated the fixture/RPC READMEs, hypothesis progress report, test plan, and ledger.
- **Validation and correction** - The first filtered RPC build completed and exercised the new assertions, then failed at the final Markdown comparison because the newly referenced golden baseline did not yet exist. Inspected the generated output, added the deterministic reviewed baseline, formatted both affected C++ areas, and reran the filtered build and test successfully.
- **2026-10-07 09:49:04 UTC** - Completed final focused validation and updated the integration plan, progress report, test plan, test ledger, and execution report. The overall hypothesis-system goal remains active.

## Implementation Details

- [`services/analyzers/tests/data/hypothesis_f10_fixture.cpp`](../services/analyzers/tests/data/hypothesis_f10_fixture.cpp) exports `hypothesis_f10_union_fields`, whose two volatile reads use the same entry pointer and byte offset but distinct storage widths. Keeping these as separate native operations prevents the compiler from folding the fixture into one observation.
- [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm) now checks the full native-to-RPC path. It verifies width-specific IDs and common DFG evidence, tests rejection before event append when no group is declared, then checks explicit group acceptance, partial currentness, unchanged identity on retry, and revision stability.
- [`runtime/rpc/tests/reports/explicit-union-rpc.md`](../runtime/rpc/tests/reports/explicit-union-rpc.md) is a deterministic golden report for the observed contract. Fixture and test navigation was added to [`services/analyzers/tests/data/README.md`](../services/analyzers/tests/data/README.md) and [`runtime/rpc/tests/README.md`](../runtime/rpc/tests/README.md).
- The LAYOUT-04 checkpoint and regression ledger now record positive real-binary RPC coverage. Remaining layout lifecycle, selected-layout, variant, vector, and broad plan work is still listed as open.

## Problems and Resolutions

1. **Missing golden report on the first test run.** The new test assertions reached report generation and all prior expectations passed, but the helper correctly failed because `runtime/rpc/tests/reports/explicit-union-rpc.md` had not yet been created. Inspected the generated report in the build test-output directory, added it as the reviewed fixed baseline, and reran the same command successfully. This was a test-contract setup failure, not a native analysis or RPC assertion failure.
2. **Static-analysis scope limitation.** The analyzer test fixture is deliberately excluded from clang-tidy as `tests/data`, while C++ module consumers are skipped because clang-tidy cannot load MSVC `.ifc` imports. The fixture was compiled by the focused RPC build; the changed integration-test module was also compiled and executed by that test. Runtime tidy still analyzed the two compatible translation units it could process.

## Validation

- `build.bat rpc --test --gtest_filter=BackendServiceHypothesisListIntegrationTest.FunctionScopeIncludesUnownedFieldAndSupportsUserNomination` — passed on the final run; all 3 selected CTest entries passed. The RPC integration entry ran in 16.41 seconds; total CTest time was 16.59 seconds. The filtered integration case also verified the generated Markdown exactly matches its fixed baseline.
- The same build/test command was run twice. The first attempt took approximately 65.5 seconds including build and CTest, and failed only because the golden baseline was missing. The second took approximately 60 seconds including incremental rebuild and CTest, and passed.
- `format.bat rpc` — passed, 88 files processed in about 5.55 seconds. `format.bat analyzer` — passed, 175 files processed in about 6.64 seconds. The wrappers ran concurrently; combined wall time was about 6.8 seconds.
- `tidy.bat runtime --check` — passed in about 7.5 seconds; 2 compatible translation units were analyzed and 204 module consumers skipped.
- `tidy.bat analyzer --check` — passed in about 5 seconds; no production translation units were analyzable, 172 module consumers were skipped, and the fixture source was intentionally skipped as test data.
- `git diff --check` — passed in about 0.4 seconds. Git emitted non-failing LF-to-CRLF working-copy normalization warnings for modified files.
- No full-project test run was performed: this checkpoint targets the RPC/native-fixture path and the focused `rpc` build rebuilt its affected dependency graph. Remaining broader integration requirements are still open and need their own focused suites before final project-wide validation.

## Performance and Process Reflection

Total wall-clock duration was approximately 8 minutes 38 seconds, from report creation at 09:40:26 UTC through final documentation review at 09:49:04 UTC. Investigation and source tracing took roughly 1 minute; editing the native fixture and RPC assertions took about 2 minutes; reviewing the generated report, updating documentation, and reviewing the final diff took about 2 minutes. The two RPC build/test attempts consumed about 126 seconds wall time combined; their CTest portions took 17.98 seconds on the first run and 16.59 seconds on the final run. Formatting took about 6.8 seconds wall time, runtime/analyzer tidy took about 12.5 seconds combined, and diff checking took about 0.4 seconds. The remaining time consisted of reasoning about the end-to-end request contract and handling command output/review; durations not reported directly by the runner are estimates. The first failed run was useful because it demonstrated the actual production path reached golden comparison; checking for the fixed report before starting the test would have avoided one build/test cycle. There were no agent or worktree conflicts and no unrelated test suite was run.

## Final Outcome

Completed the positive native same-offset union-group RPC slice and its regression, golden report, fixture documentation, plan checkpoint, and ledger entry. The LAYOUT-04 gap for a positive real-binary grouped RPC write is closed. Complete-union freshness, selected `DataTypeDescriptor` materialization and capability checks, vector spans, producer-wide lifecycle deltas, support-loss invalidation, scheduler refresh, LAYOUT-05 through LAYOUT-08, the remaining F01-F28 scenarios, and full-plan validation remain unfinished. No work was intentionally omitted from this checkpoint; these items remain open because they are separate requirements in the still-active integration plan. The overall goal is not complete.
