# Program Semantic Model P5 Continuation: Packed Field-Coordinate Type Constraints

## Task Statement

Continue the active implementation of the Program Semantic Model/class-recovery service described in the [Program Semantic Model design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). The overall goal remains full implementation of its Global DFG contracts and extensions, automatic whole-program analysis, compact durable facts/indexing, observability, and all required tests. For this increment, extend shared-field-slot type constraints to handle packed fields without conflating adjacent bit lanes, preserve directed type-use semantics and provenance, enforce a bounded mapping scan, add focused coverage and OTel assertions, update documentation, and validate the Class Recovery suite and generated reports. Do not claim the overall plan is complete.

## Execution Timeline

- 2026-10-24 05:29:29 UTC: Created this report before implementation and selected packed field-slot type constraints as the next open P5 boundary.
- 2026-10-24 05:42 UTC (approx.): Initial focused build exposed that std::ranges::lexicographical_compare used std::ranges::less, whose total-ordering requirements are stronger than SemanticBitRangeMapping provides.
- 2026-10-24 05:45 UTC (approx.): Replaced that call with an explicit strict tuple comparator and reran the focused build.
- 2026-10-24 05:47 UTC (approx.): Focused ClassRecoveryTypeCapabilityConstraints suite passed after compiling the modified service and tests.
- 2026-10-24 05:49 UTC (approx.): Full REWRITE run generated reports but could not truncate source snapshots with Windows user-mapped sections open. Mermaid validation passed; C++ report checks failed at snapshot writes.
- 2026-10-24 05:51 UTC (approx.): Atomically replaced 304 generated report snapshots (152 Global DFG and 152 semantic-model reports), then ran the full suite in VERIFY.
- 2026-10-24 05:54 UTC (approx.): Full Class Recovery verification completed successfully; synchronized the plan and module README.
- 2026-10-24 05:58 UTC (approx.): Applied a brace/comment-only cleanup to the comparator and rebuilt it; the exact packed-lane test passed.
- 2026-10-24 06:00 UTC: Final P5 documentation review and git diff --check completed with exit code 0.
- 2026-10-24 06:03 UTC (approx.): Reworked the shared report snapshot helper to write sibling temporary files and atomically replace existing reports, preventing mapped Markdown files from blocking REWRITE.
- 2026-10-24 06:09 UTC: Full REWRITE and VERIFY both passed after the snapshot-writer change; final diff and report-link checks completed.
- 2026-10-24 06:11 UTC (approx.): Added field-slot pointer read/write capability coverage and a P5 plan/test-index entry; the focused test passed.
- 2026-10-24 06:12 UTC: The expanded 227-case Class Recovery suite passed in VERIFY with Mermaid validation.

## Implementation Details

- Extended derive_field_slot_type_constraints in [semantic_type_constraints.cppm](../services/class-recovery/src/semantic_type_constraints.cppm) to admit packed field observations only when the complete logical-to-physical bit-map shape is valid and exactly equal across the slot. The canonical slot key includes owner view, byte offset, logical value width, context, logical range, and every value/memory bit mapping; adjacent lanes in the same memory word therefore remain separate.
- Kept machine identity and type compatibility distinct. STORE-to-LOAD pairs emit directed type_assignability; same-direction compatible observations retain the existing MAY compatibility rule. Packed candidates do not create exact_bits or same_type.
- Added a deterministic cap of 2,000,000 inspected mapping rows, bounded independently from field/candidate/relation budgets. Budget exhaustion marks the model incomplete and adds field_slot_type_constraint_budget.
- Added PropagatesTypeUseAcrossMatchingPackedFieldCoordinates and CarriesPointeeRequirementsAcrossFieldAssignability in [class_recovery_type_capability_tests.cppm](../services/class-recovery/tests/class_recovery_type_capability_tests.cppm). They cover lower-bound flow to LOAD values, upper-use flow back to STORE values, adjacent packed-lane separation, bounded mapping exhaustion, independent read/write pointer effects across field assignability, aggregate span attributes, and structured lifecycle logs.
- Ruleset is v33; the persisted snapshot schema stays v51 because no serialized row layout changed. Updated the shared report writer in [report_snapshots.cppm](../tests/report_snapshots.cppm) to use a sibling temporary file and atomic replacement, so REWRITE works while a viewer holds an old Markdown mapping. Updated the [design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md), [source README](../services/class-recovery/src/README.md), and [test index](../services/class-recovery/tests/README.md) to explain packed mapping limits and the pointer-effect regression. Generated report goldens were refreshed from the complete build-tree output; see [the semantic-model report](../services/class-recovery/tests/reports/semantic_model/SharedCrossFunctionFieldSlotCarriesTypeUse.md) and [its raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/control_flow/SharedCrossFunctionFieldSlotCarriesTypeUse.md).

## Problems and Resolutions

- The first build failed because MSVC could not satisfy std::ranges::less total-ordering requirements for the mapping row, even though its contract defines the required strict tuple comparison. Replaced the default comparator with an explicit predicate using the contract operator<; the focused rebuild passed.
- The first full REWRITE reported 118 failed GoogleTest cases because the helper truncated existing source snapshots directly. Investigation confirmed Windows user-mapped sections blocked that write, while same-volume replacement succeeded. A one-time atomic refresh of the 304 build-generated goldens unblocked VERIFY. The shared helper now writes a sibling temporary file and atomically renames it over the destination; a subsequent full REWRITE passed with the mapped-report environment still active, followed by VERIFY.
- Two exploratory PowerShell commands were incompatible with the installed Windows PowerShell/.NET version (Path.GetRelativePath was unavailable, and a subsequent V8 helper attempt assumed btoa/TextEncoder). They made no repository changes; the final path check and atomic update used compatible relative-path handling and Python os.replace.

## Validation

- Focused command: build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityConstraints.* --snapshot-mode=REWRITE - passed; CTest 1/1, selected cases completed in 0.05 s (0.16 s CTest total). The wrapper rebuilt changed class-recovery sources/tests in about 111 s.
- Full snapshot-generation command: build.bat class_recovery --test --snapshot-mode=REWRITE - CTest total 71.90 s; report rewrites failed on mapped source files, while Mermaid validation passed in 22.91 s. This run is recorded as failed and was not treated as passing validation.
- Final full rewrite after the atomic-writer fix: build.bat class_recovery --test --snapshot-mode=REWRITE - passed, 2/2 CTest entries; 226 GoogleTests passed in 47.11 s, Mermaid validation passed in 22.06 s, and CTest total was 69.28 s.
- Full final command: build.bat class_recovery --test --snapshot-mode=VERIFY - passed, 2/2 CTest entries; the executable ran 226 GoogleTest cases and passed in 51.50 s; Mermaid validation passed in 22.82 s; CTest total 74.41 s. The wrapper reconfigured and rebuilt test modules after changing snapshot mode, taking about 161 s of observed command wait time.
- Final focused command after comparator cleanup: build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityConstraints.PropagatesTypeUseAcrossMatchingPackedFieldCoordinates --snapshot-mode=VERIFY - passed; CTest 1/1 and the selected case completed in 0.06 s (0.09 s CTest total). The C++ module dependency rebuild took about 115 s.
- Pointer-effect focused command: build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityConstraints.CarriesPointeeRequirementsAcrossFieldAssignability --snapshot-mode=VERIFY - passed; CTest 1/1 and the selected case completed in 0.07 s (0.09 s CTest total).
- Final full VERIFY after the atomic-writer fix: build.bat class_recovery --test --snapshot-mode=VERIFY - passed, 2/2 CTest entries; 226 GoogleTests passed in 47.16 s, Mermaid validation passed in 22.64 s, and CTest total was 69.90 s.
- Final full VERIFY after adding the field pointer-effect case: build.bat class_recovery --test --snapshot-mode=VERIFY - passed, 2/2 CTest entries; 227 GoogleTests passed in 47.54 s, Mermaid validation passed in 23.20 s, and CTest total was 70.76 s.
- Generated artifacts: all 152 global_dfg reports and all 152 semantic_model reports were present; 304 goldens were updated atomically. git diff --check exited 0; Git emitted only normal LF-to-CRLF working-copy notices.

## Performance and Process Reflection

- Wall-clock duration from report creation through final verification and documentation checks: approximately 43 minutes.
- Estimated active investigation/editing/documentation time: approximately 27 minutes; compiler and full-suite execution/waiting time: approximately 13 minutes. Exact stage wall times are available only for CTest totals and the successful wrapper calls above; the initial failed build full wall time was not captured by the command runner.
- Validation command counts: the focused wrapper was run four times (one compile failure, one filtered-suite pass, then exact packed-lane and pointer-effect test passes); the full REWRITE wrapper was run twice (one mapped-file failure before the helper fix, then one pass); the full VERIFY wrapper was run three times and passed each time (the final run included 227 GoogleTests). No full-project all build was run.
- The full suite was repeated in both modes after changing the snapshot writer because the helper behavior is part of generated-report reliability. Atomic sibling replacement avoids Windows mapped-file truncation failures without adding an extra persistent report copy.
- No parallel agents, worktree conflicts, or rebase work occurred. A concise compiler error and an early check of mapped-file state would have shortened the initial diagnostic cycle.

## Final Outcome

This increment is complete: packed-coordinate type constraints, pointer-effect propagation coverage, an explicit mapping work bound, telemetry checks, documentation, a mapped-file-safe snapshot writer, and 304 regenerated reports are in place; focused tests plus full Class Recovery REWRITE and final 227-case VERIFY pass. The overall Program Semantic Model goal remains active. Pointer-capability variance, polymorphic field-view closure, general recursive constraint solving, remaining P5 gates, unfinished P8/G06 and P10/P11/P12 requirements, and baseline-scale resource evidence remain follow-up work.
