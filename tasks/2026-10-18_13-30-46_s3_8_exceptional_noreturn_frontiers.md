# S3.8 Explicit Transfer Paths and Unsupported Frontiers

## Task Statement

Continue the Program Semantic Model implementation after the S3.7 savepoint. Complete S3.8 from the design plan: verify and, where needed, implement distinct normal, exceptional, and no-return control-transfer paths; ensure instructions after a no-return call are unreachable; and ensure unsupported transfer paths remain explicitly incomplete without stale opaque-unwind guards contaminating unrelated routes. Add or refine low-P-code integration coverage and paired Markdown reports for any gaps, fix demonstrated defects, run focused and complete Class Recovery validation including Mermaid parsing, update the plan and test documentation, and preserve a clean, reviewable savepoint.

## Execution Timeline

- 2026-10-18 13:30:46 UTC: Created this report after committing S3.7 as `db3380e1`; began S3.8 inspection.
- 2026-10-18: Reviewed the existing normal/exceptional/no-return integration and Global DFG tests. The existing fixture already covered those three known routes, but it lacked an unsupported terminal transfer and did not assert that an unknown handler guard stays off the normal successor.
- 2026-10-18: Added an explicit unknown terminal-transfer CFG edge, partial CFG telemetry/logging, and conservative guard propagation for disconnected blocks under incomplete CFGs. Added a Low P-code report test and assertions for both the earlier known read and the later unresolved read.
- 2026-10-18: The first filtered run failed one assertion because the guard renderer preserves the conjunction `(true && call_normal_return)` rather than simplifying it. Changed the assertion to verify the normal route token and reject any unknown token; the feature behavior and Mermaid validation were already passing.
- 2026-10-18: Added an optional terminal-blank-line trim setting to the paired report helper calls for the three affected reports. The renderer's global-Dfg report had one extra trailing blank line, so the helper now forwards the existing renderer option only for these snapshots.
- 2026-10-18: A focused rebuild caught an argument-position mistake while wiring the report option. Corrected the call to use the existing tenth parameter; the focused snapshot rewrite then passed.
- 2026-10-18 13:49 UTC: Completed VERIFY validation for all 116 Class Recovery tests and all 175 Global DFG tests, checked Mermaid diagrams and whitespace, and prepared the S3.8 savepoint for commit.
- 2026-10-18 13:50 UTC: Finished this execution report and began the final staged review before creating the S3.8 commit.

## Implementation Details

- Updated [global_dfg_builder.cppm](../services/global_dfg/src/global_dfg_builder.cppm) so a provider-marked terminal instruction with `FlowKind::none` emits an unresolved `unknown_terminal_transfer` edge. The builder marks the CFG incomplete and unmodeled, counts such edges in `recode.global_dfg.unsupported_terminal_transfer_count`, and emits one aggregate debug log rather than silently treating the instruction as a normal function exit.
- Guard propagation now labels blocks with no represented predecessor as `unknown(cfg_path)` when the graph has an unresolved CFG route. This keeps later decoded instructions from being falsely labeled `unreachable`. Existing known no-return functions with complete CFGs continue to mark post-call blocks `unreachable`.
- Extended [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm). The exceptional/no-return case now checks that the handler's unknown guard stays on the handler and the normal continuation stays complete. The new `UnsupportedTerminalTransferRemainsAnOpenFrontier` test reads object offsets +0x08 before an opaque terminal CALLOTHER and +0x10 after it, pinning the former to MUST/`true` and the latter to unknown/`unknown(cfg_path)`.
- Extended [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm) with a documented optional setting for trimming the terminal blank line added by the raw Global DFG report helper. Only snapshots whose expected renderer boundary needed it opt in.
- Generated categorized snapshots [semantic](../services/class-recovery/tests/reports/semantic_model/S3_8UnsupportedTerminalTransferRemainsAnOpenFrontier.md) and [raw CFG/traversal](../services/class-recovery/tests/reports/global_dfg/control_flow/S3_8UnsupportedTerminalTransferRemainsAnOpenFrontier.md). Updated the [Global DFG README](../services/global_dfg/README.md), [Class Recovery test README](../services/class-recovery/tests/README.md), [report index](../services/class-recovery/tests/reports/README.md), and [design-plan continuation](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- The initial focused run expected the exact text `call_normal_return`, while the current guard builder intentionally preserves a literal `true` conjunction. The test now checks that the normal-route token remains present and that the expression contains no `unknown` component. No production change was needed for this assertion mismatch.
- Code inspection found that unsupported terminal instructions had no CFG edge at all, and disconnected blocks in an incomplete graph could be rendered as `unreachable`. Added an explicit unresolved edge and unknown guard instead. The new integration assertions passed after the change.
- The first report-helper edit passed an extra argument beyond the helper signature and failed compilation. Inspected the declaration, routed the option through its existing tenth `trim_terminal_blank_line` parameter, rebuilt, and regenerated the affected snapshots successfully.
- The generated raw report initially differed from its baseline by one renderer-added trailing blank line. Exposed the already-supported trim option in the helper and enabled it only for the S3.7/S3.8 reports whose generated snapshots use that renderer path; focused rewrite and later VERIFY runs passed.

## Validation

- Initial focused rewrite: `.\build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryControlTransferIntegration.*`. The wrapper took about 132.6 seconds including the first affected module rebuild. Four filtered cases ran; three passed and the existing exceptional/no-return test failed only on the unsimplified guard spelling. Mermaid validation passed in 14.47 seconds; CTest took 14.77 seconds total.
- Corrected focused rewrite: same command, once. Wrapper about 41.6 seconds; all four cases passed (0.12 seconds), Mermaid validation passed (18.61 seconds), and CTest took 18.78 seconds.
- An initial report-helper compile after adding the trim option failed after about 23.5 seconds because the new argument was supplied in the wrong position. The parameter position was corrected.
- Focused rewrite after fixing the helper: same command, once. Wrapper about 85.3 seconds; all four cases passed (0.12 seconds), Mermaid validation passed (13.96 seconds), and CTest took 14.19 seconds.
- Full Class Recovery VERIFY was run twice: the first pass completed 116 tests across 27 suites (9.78 seconds), parsed 3,685 diagrams across 504 report files (15.30 seconds), and CTest completed in 25.23 seconds. After final snapshot cleanup, the final pass again completed 116/27 (8.96 seconds), parsed the full report set (13.07 seconds), and CTest completed in 22.12 seconds; the final wrapper took about 111 seconds including the snapshot-mode reconfigure/rebuild.
- Full Global DFG VERIFY: `.\build.bat global_dfg --test --snapshot-mode=verify`, once. All 175 tests across 25 suites passed (6.86 seconds); CTest took 6.89 seconds and the wrapper about 48.3 seconds. The class-recovery Mermaid validation also parsed the raw Global DFG report set.
- `git diff --check` passed with only the repository's expected LF-to-CRLF working-copy notices. The final unstaged diff review confirmed the changes are limited to the S3.8 builder behavior, integration assertions and snapshots, report helper normalization, module/test documentation, design-plan continuation, and this task report. CMake snapshot mode is `VERIFY`.

## Performance and Process Reflection

- Total wall-clock duration through final review was about 19 minutes 18 seconds (13:30:46–13:50:04 UTC). Estimated active time: investigation 4 minutes, implementation and test edits 5 minutes, report/doc updates 2 minutes, validation/review 3 minutes, and build/test waits about 5 minutes; these are rounded from command durations and observed work intervals.
- Each distinct focused filtered command was run three times: initial assertion-failing rewrite (~132.6 seconds), corrected rewrite (~41.6 seconds), and corrected rewrite after the report trim (~85.3 seconds). One extra compile attempt (~23.5 seconds) failed on a helper argument-position error and was not a test run.
- Full Class Recovery VERIFY was run twice, once before and once after report normalization; Global DFG VERIFY was run once. Those broader runs were retained for final confidence because the report helper affects snapshots across both owning and dependent services. No full-project build or unrelated suite was run.
- The first build was comparatively expensive because it rebuilt the affected module graph. Later checks were narrower, with only the final snapshot-mode transition causing another larger rebuild. No agent, worktree, rebase, or blocked-file conflicts occurred. A faster workflow would have inspected the report-helper signature before the first edit and used a short generated Markdown diff immediately after the first rewrite.

## Final Outcome

- S3.8 is implemented and validated. The explicit unresolved edge prevents an opaque terminal transfer from masquerading as a normal exit, while guards after that frontier remain unknown instead of being falsely classified as unreachable. Both paired reports are present and Mermaid-valid. Full Class Recovery (116 tests) and Global DFG (175 tests) VERIFY suites passed, and whitespace validation passed. The reviewed changes are ready for the S3.8 commit; S3.9 follows. Broader machine-alias and unwind modeling remains outside this S3.8 slice.
