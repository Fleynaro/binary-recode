# Global DFG Object Discriminator Integration Reports

## Task Statement

Add two report-producing Low P-code integration tests to the Global DFG service. The first must model an `Entity` with common `id` and `type` fields, branch on the type discriminator, and access `Vehicle`-specific or `Ped`-specific fields on the corresponding branch. The second must build and report three functions: a shared function X called by Y and Z, where Y calls it only under `type == 1` and Z calls it only under `type == 2`. Both cases must expose their DFG and CFG in generated Markdown reports. The second case must stop at graph generation: it must not aggregate the caller discriminator evidence or infer a combined class family for X. Keep the integration scenarios in the Global DFG integration test module, include explanatory commented C sketches in the reports, and validate the relevant tests.

## Execution Timeline

- 2026-10-12 16:07:51 UTC - Started the task and created this execution report in the active worktree.
- Early investigation - Reviewed the Global DFG report helper and existing local/interprocedural discriminator fixtures to reuse their Low P-code memory and branch conventions.
- Implementation - Added the local Vehicle/Ped field-guard fixture and the three-function `entity_inspect` / `handle_vehicle` / `handle_ped` fixture. Updated the integration-test README.
- Validation - Generated both new checked-in Markdown goldens, reviewed their graph guards and call paths, then ran the same filtered tests in compare mode and the complete Global DFG test mode.
- 2026-10-12 16:14:16 UTC - Completed the implementation and final source/report checks. Elapsed wall time at this milestone was 6 minutes 25 seconds.

## Implementation Details

- Added `DiscriminatorSelectsVehicleAndPedFields` to [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm). It loads `Entity.id` at offset 0 and `Entity.type` at offset 4, branches on values 1 and 2, and reads/combines the distinct Vehicle and Ped float fields. Assertions cover the six expected field offsets, both branches, and both subtype computations.
- Added `GuardedVehicleAndPedCallersRemainSeparate` in the same integration test module. It builds `entity_inspect` (X), `handle_vehicle` (Y), and `handle_ped` (Z) in one `GlobalDataFlowService`, checks the direct call targets and local discriminator constants, and reports all three local graphs. It does not call any context or discriminator aggregation query.
- Added commented C sketches alongside the Low P-code test inputs. The multi-function sketches put the `entity_inspect` prototype in global scope in each caller snippet. The code uses no `<stdint.h>` include.
- Added exact Markdown goldens: [DiscriminatorSelectsVehicleAndPedFields.md](../services/global_dfg/tests/reports/DiscriminatorSelectsVehicleAndPedFields.md) and [GuardedVehicleAndPedCallersRemainSeparate.md](../services/global_dfg/tests/reports/GuardedVehicleAndPedCallersRemainSeparate.md). The reports visibly retain each function's CFG/DFG; their operation tables show the guards on the subtype loads and caller calls.
- Updated [tests/README.md](../services/global_dfg/tests/README.md) to describe both scenarios and the deliberate no-aggregation boundary.

## Problems and Resolutions

- The first filtered build failed during compilation after approximately 4.5 seconds because the fixture helper `operation` accepts four parameters; the initial test code also passed a separate output width. The output storage already carries its width, so the extra arguments were removed. The next filtered build compiled and generated both reports successfully.
- The report files were first emitted with the report helper's explicit golden-update option so their complete output could be reviewed. The option was then removed from the tests; the final filtered run compared generated reports against the checked-in goldens byte-for-byte.
- Git reported that it may convert the modified source and README line endings from LF to CRLF. This did not affect `git diff --check` or test execution. Existing unrelated untracked review artifacts in the worktree were left untouched.

## Validation

- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.DiscriminatorSelectsVehicleAndPedFields:GlobalDfgLowPcodeReports.GuardedVehicleAndPedCallersRemainSeparate` - first run failed at compile time for the helper arity issue above (4.5 seconds); second run passed and generated the goldens (8.9 seconds); third run passed with normal golden comparison enabled (8.1 seconds).
- `.\build.bat global_dfg --test` - passed the complete focused Global DFG test mode (2.1 seconds; one registered CTest executable).
- `git diff --check` - passed. The combined final inspection command took about 0.22 seconds; its trailing `rg` returned status 1 because the searched `update_golden` and `<stdint.h>` strings were absent, as intended.
- Manually inspected both golden reports. The local report shows the type-1 Vehicle and type-2 Ped branch guards around their memory reads. The multi-function report shows separate `handle_vehicle` and `handle_ped` call edges to `entity_inspect` guarded by their respective type comparisons; X remains an independent local graph.
- No full-project build/test, formatter, or static-analysis run was needed: only the Global DFG test module changed, and its full focused test mode passed.

## Performance and Process Reflection

- Total elapsed wall time: approximately 6 minutes 25 seconds from 16:07:51 to 16:14:16 UTC.
- Time allocation, estimated from command and milestone timestamps: about 1 minute 40 seconds on repository/test-pattern investigation, about 4 minutes 21 seconds on implementation, report review, and documentation, and about 24 seconds waiting for the three filtered build/test runs, full focused suite, and diff checks. No long-running command or polling loop was used.
- The filtered build/test command ran three times: once for the compile failure, once to generate the goldens, and once to verify the fixed goldens. This repetition was necessary to get an early compile check, create the new expected reports, then validate them in non-update mode. The complete module test mode ran once and reused the existing build without recompilation.
- No parallel-agent or worktree conflict occurred. The initial helper-signature mismatch was the only implementation retry; checking the fixture helper before writing the first version would have avoided one build cycle.
- A similarly scoped change would be faster by inspecting the test helper signatures before composing repeated Low P-code calls and by generating multiple reviewed goldens together in the initial focused run.

## Final Outcome

Both requested discriminator integration cases and their Markdown reports are implemented. The second report retains three separate local graphs and explicitly records that cross-caller aggregation and class-family inference were not run. The full focused Global DFG test mode and final golden comparisons passed. No service inference behavior or runtime integration was changed.
