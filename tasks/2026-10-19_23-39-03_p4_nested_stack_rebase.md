# P4 Nested Stack Address Rebase Continuation

## Task Statement

Continue the active Program Semantic Model implementation after saving the completed exact callsite stack-address translation slice in commit `25b291d1`. Advance the next bounded P4/G07 boundary by testing and, where needed, implementing exact root-relative memory address rebasing through a transit-only relay call. The fixture must demonstrate that a caller stack-relative object passed through multiple functions retains each callsite's identity and exact byte displacement when a downstream callee reads or writes a field. Add focused Global DFG and Class Recovery coverage as appropriate, generate and verify the Markdown integration reports, retain explicit uncertainty for recursion or ambiguous mappings, add required English comments and telemetry, update the design continuation and module documentation, and run focused snapshot VERIFY validation. The larger Program Semantic Model plan remains active and is not completed by this slice.

## Execution Timeline

- 2026-10-19 23:39 UTC: Began the next P4/G07 continuation after committing `25b291d1`; reviewed the open plan items and existing call-output memory composition.
- 2026-10-19 23:40 UTC: Selected a three-function fixture: the caller passes `RSP+0x100`, the relay passes the pointer plus `0x10` in RDX, and the writer subtracts `0x0c` before storing.
- 2026-10-19 23:43 UTC: First focused build completed in 176.97 seconds. The test failed because the fixture overwrote RCX before querying the caller-side range; the resolver correctly treated that current RCX as the adjusted pointer, so the requested `RCX+4` in the relay was not the original object's field.
- 2026-10-19 23:47 UTC: Corrected the fixture to keep the original relay base in RCX and pass the adjusted pointer through RDX, matching its second Microsoft x64 argument slot. A direct relay-to-writer query and the outer caller-to-relay query now independently check both translations.
- 2026-10-19 23:55 UTC: The corrected fixture exposed a production resolver defect. For a leaf writer with an exact STORE base in RDX, the resolver also tried every ABI pointer register; unused RCX carried the same root at a different offset and falsely made the exact STORE mapping ambiguous. Restricted ABI-port fallback to transit functions or functions with no exact memory bases.
- 2026-10-20 00:02 UTC: Focused Global DFG REWRITE passed after the resolver fix; renamed the test so its golden is categorized under `interprocedural/`, corrected the displayed RDX displacement, and asserted exact-rebase span outcomes for both query hops.
- 2026-10-20 00:07 UTC: Global DFG VERIFY passed for both the old direct-call case and new nested-call case. Mermaid validation parsed 733 diagrams in 75 interprocedural reports. The dependent Class Recovery guarded memory-route test and its paired Mermaid CTest also passed.
- 2026-10-20 00:14 UTC: The staged `git diff --cached --check` caught one extra terminal blank line in the new golden that was not visible while it was untracked. Enabled the report generator's existing terminal-blank trim option, rewrote the golden, and reran focused snapshot VERIFY successfully.

## Implementation Details

- Added `GlobalDfgLowPcodeReports.CallsiteNestedStackAddressTranslationComposesRelayAdjustments` in [global_dfg_integration_tests.cppm](../services/global_dfg/tests/global_dfg_integration_tests.cppm). It asserts the inner `RCX+4 -> RDX-0x0c` and outer `RSP+0x104 -> RCX+4` mappings, checks the exact writer value, asserts one exact-rebase span per query, and includes both call-input observations plus a caller-object traversal in the generated report.
- The first fixture draft accidentally overwrote the relay's RCX base before the query point. Keeping the original object in RCX and sending the adjusted pointer in the second ABI argument (RDX) makes the intended memory identity explicit and avoids a false positive.
- Updated [global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm) so exact leaf-body memory bases take precedence over unrelated ABI pointer ports. Transit functions and bodies without normalized memory bases still consider the ABI ports needed to find forwarded memory effects.
- Updated the Global DFG source and test READMEs, the categorized [report index](../services/global_dfg/tests/reports/README.md), and the P4/G07 continuation in [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). The new golden is [CallsiteNestedStackAddressTranslationComposesRelayAdjustments.md](../services/global_dfg/tests/reports/interprocedural/CallsiteNestedStackAddressTranslationComposesRelayAdjustments.md).
- The previous committed checkpoint added exact root-plus-displacement rebasing and persisted caller/callee offsets for one call hop. This continuation probes its transit-only nested case.

## Problems and Resolutions

- Initial nested test failure: the fixture's relay reused RCX for the adjusted pointer, so an RCX-based query referred to the adjusted object. This was a fixture modeling error; the relay now retains RCX and forwards the adjusted pointer in RDX.
- The corrected test then found a real ambiguity defect: leaf writers with concrete STORE address bases were also compared against unused ABI argument registers. If an unused argument held the same root at another displacement, this prevented exact rebasing. ABI candidates are now limited to transit functions or functions with no normalized memory base.
- Four initial focused runs failed at assertions while narrowing the fixture and resolver issue; no compile error remained. Their individual durations and causes are recorded below.
- Staging exposed a trailing blank line at EOF in the new Markdown golden. The report API already provides `trim_terminal_blank_line`; enabling it regenerated a clean golden and the final VERIFY passed. No hand-edited report content remains.
- Earlier focused builds reported `ninja: warning: premature end of file; recovering` and rebuilt dependencies. `ninja -C build -t recompact` completed in 0.09 seconds but did not eliminate the next dependency rescan; later builds proceeded without repeating that repair command.

## Validation

- The preceding checkpoint's focused Global DFG and Class Recovery REWRITE/VERIFY tests passed before commit `25b291d1`.
- Failed initial REWRITE: `CMAKE_BUILD_PARALLEL_LEVEL=1 .\build.bat global_dfg --test --snapshot-mode=rewrite --gtest_filter=GlobalDfgLowPcodeReports.NestedStackAddressTranslationComposesRelayAdjustments`; 176.97 seconds. The first version overwrote the queried relay base in RCX.
- Failed diagnostic runs of the same focused test: 173.36 and 152.32 seconds. The corrected relay fixture still did not rebase, prompting a detailed result dump. A fourth run with that dump failed after 154.92 seconds and confirmed the resolver returned an unmatched symbolic STORE query because ABI candidate selection was ambiguous.
- Resolver-fixed REWRITE: same wrapper with the focused nested test; passed in 141.08 seconds and produced the first report. After test renaming, RDX text correction, and span assertions, final categorized REWRITE passed in 27.29 seconds.
- Terminal-blank-trim REWRITE: same focused wrapper after enabling the renderer trim flag; passed in 154.84 seconds and rewrote the committed golden without an empty terminal line.
- Snapshot VERIFY: `CMAKE_BUILD_PARALLEL_LEVEL=1 .\build.bat global_dfg --test --snapshot-mode=verify --gtest_filter=GlobalDfgMemory.ExactStackAddressCallTranslationKeepsCallsiteOffsetsSeparate:GlobalDfgLowPcodeReports.CallsiteNestedStackAddressTranslationComposesRelayAdjustments`; passed in 105.68 seconds.
- Final golden VERIFY after the trim: `CMAKE_BUILD_PARALLEL_LEVEL=1 .\build.bat global_dfg --test --snapshot-mode=verify --gtest_filter=GlobalDfgLowPcodeReports.CallsiteNestedStackAddressTranslationComposesRelayAdjustments`; passed in 129.62 seconds.
- Dependent Class Recovery VERIFY: `CMAKE_BUILD_PARALLEL_LEVEL=1 .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryMemoryStateIntegration.RetainsGuardedCalleeStoreInvocationRoute`; passed in 330.27 seconds, including both `class_recovery_tests` and `class_recovery_mermaid_validation` CTest entries.
- Standalone interprocedural Mermaid check: `node .\validate_mermaid_reports.mjs ..\..\..\..\build\test-reports\global_dfg\interprocedural ..\..\..\global_dfg\tests\reports\interprocedural`; passed in 3.68 seconds (733 diagrams across 75 reports).
- `git diff --check` passed. Full-project tests were intentionally not run; the focused direct/nested resolver tests and directly dependent Class Recovery memory-route test cover this change.

## Performance and Process Reflection

- Wall-clock duration: approximately 35 minutes 16 seconds from the first UTC timestamp (2026-10-19 23:39:03 to 2026-10-20 00:14:19).
- Wrapper validation ran ten times: four failed focused Global DFG attempts (176.97, 173.36, 152.32, 154.92 seconds); five passing Global DFG REWRITE/VERIFY runs (141.08, 27.29, 105.68, 154.84, 129.62 seconds); and one passing dependent Class Recovery VERIFY run (330.27 seconds). Each command was run once per listed purpose. The standalone Mermaid parser ran once for 3.68 seconds; Ninja log recompact ran once for 0.09 seconds.
- Serial build/test waiting totaled about 25 minutes 46 seconds; the Mermaid parser and Ninja repair added about 4 seconds. Investigation, fixture/service edits, documentation, and review used the remaining roughly 9 minutes 26 seconds. This split is estimated from total wall time minus measured command time because editing and investigation overlapped conversational milestones.
- No full-project build or test suite is planned; validation will target the nested call-output and Class Recovery report paths.

## Final Outcome

- Completed: Global DFG rebases an exact memory query through an adjusted pointer in a transit-only relay, keeps each hop's address mapping, and no longer treats unused ABI pointer ports as competing leaf STORE bases. The categorized report, test documentation, service documentation, P4/G07 plan continuation, and execution record are updated.
- Verified: focused Global DFG REWRITE/VERIFY, the existing Class Recovery guarded two-hop route VERIFY, 733 Mermaid diagrams, and `git diff --check` passed.
- Remaining: this proves static root-relative offsets only. Runtime frame activation identity, recursion-safe stack lifetime, symbolic points-to/alias alternatives, dynamic arithmetic, and general memory epochs/clobbers remain open P4/G07 work. The overall Program Semantic Model goal remains active.
