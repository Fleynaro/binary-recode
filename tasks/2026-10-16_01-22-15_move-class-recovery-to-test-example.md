# Move Class Recovery into a Test-Only Applied Example

## Task Statement

Move `services/global_dfg/src/class_recovery.cppm` into `services/global_dfg/tests/simple_class_recovery`, along with its associated tests and the `tests/reports/class_recovery` report category. Treat class recovery as an applied example of using Global DFG rather than a production capability that the project intends to use directly. Update targets, references, and documentation so the Global DFG service remains usable independently and class recovery is built and exercised only as a test/example module.

## Execution Timeline

- 2026-10-16 01:22:15 UTC — Started the refactor and created this report before implementation.
- 01:23 UTC — Confirmed class recovery was part of the production `ReCode::GlobalDfg` target and its result types were included in the public Core contract aggregate. Inventoried the class-specific and graph-only reports sharing the old category.
- 01:24–01:26 UTC — Moved the analyzer, example-local records, two integration modules, guide, and six class-recovery-owned report snapshots into `tests/simple_class_recovery`. Reclassified the three graph-only discriminator/context reports under `tests/reports/interprocedural`.
- 01:26–01:28 UTC — Updated CMake module ownership, the shared report generator's optional report roots, category routing, and service/core/test documentation. Added the required directory README.
- 01:28–01:29 UTC — Ran the first focused `build.bat global_dfg --test` pass after CMake regenerated the module graph; all selected tests passed.
- 01:29–01:30 UTC — Tightened the example module/type namespace so the moved records no longer live in Core's contract namespace; ran the focused build and tests again.
- 01:30–01:32 UTC — Ran the six selected GoogleTests directly, verified both report roots and the removal of the old category directory, checked for stale active references, updated the moved guide wording, and completed the final diff check.

## Implementation Details

- Moved the analyzer to [class_recovery.cppm](../services/global_dfg/tests/simple_class_recovery/class_recovery.cppm) and its example-only data records to [class_recovery_contracts.cppm](../services/global_dfg/tests/simple_class_recovery/class_recovery_contracts.cppm). Both modules are compiled only into the Global DFG test executable. The records are no longer registered in [core/CMakeLists.txt](../core/CMakeLists.txt) or re-exported by [contracts.cppm](../core/contracts/contracts.cppm).
- Moved the large source-oracle integration suite and the two boundary suites to [simple_class_recovery](../services/global_dfg/tests/simple_class_recovery/). The tests retain their semantic, traversal, telemetry, and golden assertions.
- Moved the six class-recovery report snapshots to [reports/class_recovery](../services/global_dfg/tests/simple_class_recovery/reports/class_recovery/). The three graph-only discriminator/context reports remain owned by ordinary Global DFG tests and now live under [tests/reports/interprocedural](../services/global_dfg/tests/reports/interprocedural/). The old `tests/reports/class_recovery` directory is removed.
- Removed the analyzer module from [services/global_dfg/CMakeLists.txt](../services/global_dfg/CMakeLists.txt). Registered the example modules as sources of the test-only target in [tests/CMakeLists.txt](../services/global_dfg/tests/CMakeLists.txt), and provided separate build-tree and golden report roots.
- Extended [global_dfg_report_generator.cppm](../services/global_dfg/tests/global_dfg_report_generator.cppm) with a documented optional report-root override. Ordinary reports keep the existing default paths; applied-example reports are generated and verified beside the example.
- Updated the service guide, test inventory, source README, report index, Core contract README, and [class-recovery guide](../services/global_dfg/tests/simple_class_recovery/CLASS_RECOVERY.md). Added the required [simple_class_recovery README](../services/global_dfg/tests/simple_class_recovery/README.md), including navigation, dependencies, build configuration, tests, report paths, and parent/child references.

## Problems and Resolutions

- The initial batched PowerShell move command was rejected before execution; it made no filesystem changes. I used `git mv` for tracked files and verified the resulting worktree status.
- A relative-path patch briefly created the new README in the main checkout rather than this worktree. I removed that file and its empty directories immediately, verified the main checkout returned to a clean status, and wrote the README using the explicit current-worktree path. No task changes remain outside this worktree.
- One early `rg` invocation had an invalid regular-expression grouping and returned a parser error; a simpler `Select-String` query was used instead. One patch attempt also had an outdated context and applied no changes; the affected hunks were then applied against the current lines.
- The final direct test run printed one bounded OpenTelemetry SDK warning/error summary while all six tests passed. The focused CTest runs also passed; the warning's underlying telemetry/exporter cause was not investigated because it is outside this file-move task.

## Validation

- Ran `build.bat global_dfg --test --gtest_filter=GlobalDfgClassRecovery.*:GlobalDfgClassRecoveryBoundary.*:GlobalDfgLowPcodeReports.DiscriminatorSelectsVehicleAndPedFields:GlobalDfgLowPcodeReports.GuardedVehicleAndPedCallersRemainSeparate:GlobalDfgLowPcodeReports.NestedTagContextsSelectDistinctFieldGroups` twice. Both CTest runs passed (`1/1` registered CTest target); the first run reconfigured CMake and rebuilt the focused target, and the second rebuilt the moved modules after their namespace adjustment.
- Ran `build/services/global_dfg/tests/global_dfg_tests.exe` with the same filter twice. Each run executed six GoogleTests across three suites; all six passed, including the class-oracle reports, both boundary reports, and the three re-categorized DFG reports.
- Snapshot verification confirmed the class-recovery reports resolve from `tests/simple_class_recovery/reports/class_recovery` and graph-only tag-context reports resolve from `tests/reports/interprocedural`. No golden contents needed rewriting.
- `git diff HEAD --check` passed. A local-link check across the moved module guide and active service/test indexes found no broken relative links. Searches over active source and documentation found no remaining references to the removed Core contract module, production analyzer source, old test paths, or old report category. The old category directory is absent.
- Did not run the complete Global DFG test suite or project-wide tests: the source move was covered by compilation of the complete `global_dfg_tests` executable plus the six directly affected tests. Did not run formatting or static analysis because they were not requested and project instructions prohibit running them otherwise.

## Performance and Process Reflection

- Total wall-clock duration: approximately 9 minutes 58 seconds (01:22:15–01:32:13 UTC).
- Time estimates from the activity timeline: investigation about 2 minutes; moves, code, and documentation edits about 4 minutes; build/test waiting and inspection about 3 minutes.
- Build command count: 2. The first run, including CMake regeneration, vcpkg metadata checks, compilation, and CTest, took about 74 seconds (three tool waits of 30.2, 30.1, and 13.6 seconds). The second focused incremental run took about 30.6 seconds (30.3 and 0.3 seconds). CTest reported 0.62 seconds and 0.17 seconds respectively.
- Direct test command count: 2; each completed in about 0.4 seconds. GoogleTest reported six passing cases in roughly 0.06 seconds per run. Diff/reference checks each took under one second.
- CMake reconfiguration was necessary because module sources moved between Core, the production service, and the test target. The repeated incremental build was used only after moving example data into its final isolated namespace; no full-project test run was repeated.
- No agent or worktree conflicts occurred. The short-lived README placement mistake and rejected move command cost under a minute; future edits should use explicit worktree paths and `git mv` for tracked relocations from the outset.

## Final Outcome

Class recovery now exists solely as a test-only Global DFG applied example under `services/global_dfg/tests/simple_class_recovery`. The production Global DFG library no longer builds its analyzer, Core no longer exports its example records, all associated tests and six report snapshots moved, and the three general DFG tag-context reports remain in the ordinary report tree. Focused build and snapshot validation passed. The only noted residual is the one SDK warning observed in a direct test invocation; it did not fail any test and was not traced in this task. No commit was created.