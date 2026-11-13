# S3.2 Shared Handler Through Callback and Virtual Dispatch

## Task Statement

Continue the complete Program Semantic Model implementation after the S3.1 savepoint. Implement the next planned S3.2 adversarial fixture using machine-only Low P-code, ABI profiles, and image facts: one handler implementation must be a possible target of both an ordinary function-pointer callback and a virtual table slot, while each callsite keeps its own receiver and target-slot provenance. Verify that sharing a code address does not merge the `Task` and `VirtualEntity` object views, and that a scalar callback field is not identified as a vfptr unconditionally. Add focused integration assertions, paired categorized Markdown reports, observability checks where appropriate, documentation updates, and run focused plus directly dependent validation. Preserve the broader user goal of completing all Program Semantic Model plan gates and continue to the next planned item after committing a validated savepoint.

## Execution Timeline

- 2026-10-18 11:00:44 UTC: Started S3.2 after committing S3.1 as `82523ec7`.
- 2026-10-18 11:01 UTC: Read the S3.2 acceptance row and machine fixture from the Program Semantic Model design and mandatory stress fixture plan. Existing S2.4 callback-table and S2.1 virtual-dispatch tests provide neighboring patterns but do not test the same implementation address through both distinct receiver routes.
- 2026-10-18 11:03 UTC: Added an isolated Low-P-code integration fixture with three functions, two indirect dispatchers, a shared handler, an ABI profile, and three independent image relocations.
- 2026-10-18 11:05 UTC: Added semantic assertions for target discovery, callback/vfptr use categories, callsite-qualified receiver bindings, object-view separation, and telemetry.
- 2026-10-18 11:07 UTC: Generated and inspected the paired Markdown snapshots. Moved the raw graph report into the `interprocedural/` category and corrected the explanatory source sketches to show the fixture's pinned image receivers.
- 2026-10-18 11:19 UTC: Completed the final full Class Recovery VERIFY run, checked all 110 GoogleTest cases and Mermaid diagrams, reviewed the diff, and prepared the S3.2 savepoint.

## Implementation Details

- Added [`class_recovery_shared_handler_integration_tests.cppm`](../services/class-recovery/tests/class_recovery_shared_handler_integration_tests.cppm). It builds `ordinary_callback_dispatch_machine`, `virtual_slot_dispatch_machine`, and one `shared_handler_machine` from canonical Low P-code. The callback object contains one direct code-pointer relocation; the second object contains a data-pointer relocation to a table whose selected slot relocates to the same handler. The source sketches are report-only and now describe the fixed image receiver addresses actually present in the Low P-code.
- The test verifies that both CALLIND expressions find the same installed handler while retaining residual unknown alternatives, with one image read for the callback and two separate reads for the virtual route. It also verifies callback code-pointer versus virtual-vptr data-pointer uses, independent call-argument source occurrences flowing to the one handler RCX entry, no callback virtual-table metadata, no SameType/SameObject receiver relation, and no object group containing roots from both caller functions.
- The build-span assertion checks the exact `class_recovery.static_dispatch_candidate_count == 2` attribute, and the diagnostic capture checks that the analyzer emits a structured lifecycle log. Malformed object-root function indexes fail the test instead of being silently skipped.
- Added the module to [`tests/CMakeLists.txt`](../services/class-recovery/tests/CMakeLists.txt) and documented the scenario in [`tests/README.md`](../services/class-recovery/tests/README.md).
- Added `SharedHandler` to [`report_category_for_name`](../services/global_dfg/tests/global_dfg_report_generator.cppm), so its raw graph golden belongs to `interprocedural/`; updated the owning Global DFG test README. The stale baseline under `global_dfg/memory/` was removed.
- Checked in the generated [semantic-model report](../services/class-recovery/tests/reports/semantic_model/S3_2SharedHandlerCallbackAndVirtualReceivers.md) and [raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/interprocedural/S3_2SharedHandlerCallbackAndVirtualReceivers.md). The raw report shows both CALLIND routes, separate reads at Task +0, VirtualEntity +0, and table +8, common target, and residual unknown edges. The semantic report shows separate object views and both callsite-specific receiver contexts for the shared handler field observation.

## Problems and Resolutions

- The first report review found that the raw graph report was categorized as `memory/`, which hid the fact that this is an interprocedural dispatch scenario. The report generator now classifies the `SharedHandler` case under `interprocedural/`, and the old misplaced baseline was removed after the new categorized baseline was written.
- The initial source sketches described the receiver as a function parameter, while the fixture deliberately uses absolute image addresses so static target discovery can consume exact relocations. Updated the report-only sketches to show those pinned addresses and explain why the fixture uses them; this keeps source-oracle claims aligned with the actual Low P-code.
- A first documentation patch did not match the README's wrapped Markdown context and made no file change. The insertion point was then moved to the integration-test index after review so the S3.2 description no longer captures unrelated older virtual-family notes.
- CMake regenerated and rebuilt dependent C++ module test objects whenever the snapshot mode switched between VERIFY and REWRITE. These were build-graph/tooling costs rather than code or test failures; subsequent unchanged-configuration checks reused the build.

## Validation

- Focused fixture validation ran three times: one VERIFY run and two REWRITE runs using `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoverySharedHandlerIntegration.*` (the REWRITE invocations also used `--snapshot-mode=rewrite`). All three passed the single selected GoogleTest case and Mermaid validation. Approximate wall times, including build/configuration, were 137 s, 103 s, and 113 s respectively.
- Full validation ran three times using `.\services\class-recovery\build.bat --test` in VERIFY mode. The final run passed all 110 GoogleTest cases and both CTest entries: `class_recovery_tests` (15.69 s) and `class_recovery_mermaid_validation` (18.09 s), 33.85 s total CTest time. Earlier full runs also passed in 26.59 s and 25.81 s CTest time.
- Mermaid syntax validation passed in all six build invocations. The final VERIFY run confirms the rewritten S3.2 snapshots match generated output and that every checked-in report diagram still parses.
- `class_recovery_tests.exe --gtest_list_tests` reported 110 cases. `git diff --cached --check` found no source whitespace defects; it reported the generated raw Markdown snapshot's final blank line and Git's LF-to-CRLF working-copy notices.

## Performance and Process Reflection

Total wall-clock duration was about 19 minutes from the recorded 11:00:44 UTC start to the final validation at 11:19 UTC. Approximately 6 minutes went to plan/code/report inspection and implementation, under 2 minutes to targeted test and documentation edits, and about 11 minutes to six build/test invocations. Their measured/estimated durations were 137 s, 103 s, 107 s, 113 s, 109 s, and 87 s; CTest itself accounted for about 155 s across all invocations. Three focused runs were used to exercise the new fixture while rewriting its snapshots, followed by three full service runs to verify the complete 110-case suite and reports. Snapshot-mode changes caused two broad dependent-module rebuilds; grouping final report edits before one REWRITE would have avoided one redundant ~113-second rebuild. No parallel-agent, worktree, merge, or blocked-file conflicts occurred. The tool's 30-second Windows command yield limit required short continuation calls for long builds, but only one or two continuations per command were needed.

## Final Outcome

S3.2 is implemented and validated. The integration test and paired categorized reports establish shared code-target identity without merging callback and virtual receiver views or treating the callback as a vfptr. The entire Class Recovery suite and Mermaid report validation pass. No runtime or public contract changes were made. The overall Program Semantic Model goal remains active; proceed to S3.3 after committing this savepoint.
