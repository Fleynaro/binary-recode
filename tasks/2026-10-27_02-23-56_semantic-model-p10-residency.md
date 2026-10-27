# Program Semantic Model P10 Residency Follow-up

## Task Statement

Continue implementing the complete Program Semantic Model and class-recovery service described by `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, including its Global DFG extensions, contracts, service, observability, automatic whole-program analysis, durable compact index, and required unit, integration, and stress tests using the supplied `RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`. The overall goal remains open until every planned requirement is implemented and validated. For this iteration, inspect the committed P10 posting-page-cache increment and the remaining P10 gates, then implement the next highest-value bounded-memory improvement with focused regression coverage, update the design log/module documentation, validate the relevant tests, and commit the checkpoint. Do not report the full goal complete based on this increment.

## Execution Timeline

- 2026-10-27 02:23:56 UTC: Created this report before beginning the next P10 audit. Confirmed the active worktree is `C:/RE/wt/global-isolated-dfg/re`, clean, at commit `8b815ab5`.
- 2026-10-27 02:24-02:28 UTC: Read the unchecked P10 persistence/eviction gate and the latest P10 progress notes. Confirmed `SemanticVirtualTableMetadataFactTable` still placed all ABI text in the primary mapping and its `text_range()` required a contiguous `data()` pointer, unlike its already page-backed row segments.
- 2026-10-27 02:28-02:34 UTC: Added an independent default-on page policy for the virtual-table text arena, spill-file segment/view binding, and checked owning text reads. Added an isolated 16-byte-page/one-frame regression and the independent opt-out check.
- 2026-10-27 02:34-02:39 UTC: The first build failed because the test used incorrect page-statistics member names. The next build exposed an outdated mapped-text expectation and a cleanup assertion while the owning table was still alive. Corrected both and got the focused three-test filter green.
- 2026-10-27 02:39-02:44 UTC: The full spill-test filter found that the prior query-posting increment had pushed an existing points-to count past the 128-attribute span-capture budget. Moved query-posting byte detail to the structured spill event, kept a compact page-backed status, and updated the telemetry assertion. A trial info-log capture assertion was not supported by the diagnostic capture seam and was removed; paging remains checked through the span family summary and page-store statistics.
- 2026-10-27 02:44-02:47 UTC: Rebuilt with the complete spill-test filter, passed all 18 spill tests and six virtual-table/vtable-related integration tests, updated module documentation and the design log, and verified `git diff --check`.
- 2026-10-27 02:47 UTC: Committed the validated checkpoint (`Page virtual table metadata text`) and verified the worktree is clean.

## Implementation Details

- Added `page_back_virtual_table_metadata_text`, enabled by default and independent from the fixed fact/support/read-row policy. Nonempty virtual-table ABI text now joins the same model/process bounded page store, with a fourth aligned spill-file segment and a `SemanticPagedRowView<char>` attachment.
- Changed `SemanticVirtualTableMetadataFactTable::text_range()` to perform a bounds-checked range read into an owning string. Owning fact results therefore survive later cache eviction, while the snapshot wire shape and public fact API remain unchanged.
- Spill family telemetry reports `virtual_table_metadata_text` in the bounded span summary; the structured event reports page-backed state and exact payload bytes. The query-posting span keeps the boolean status, while its byte count remains in the structured event to preserve the bounded span capture's high-value authoritative counters.
- Added `VirtualTableMetadataTextUsesBoundedPagesAndOwnsReads`: two candidates with long distinct address-space names, ABI labels, explanations, and digests are read through a 16-byte page and one-frame cache; the test checks exact values after eviction, the one-frame ceiling, backing-byte parity, and spill-file cleanup. Extended the independent-policy regression to cover the text opt-out.
- Updated [Core Contracts README](../core/contracts/README.md), [Class Recovery README](../services/class-recovery/README.md), [test README](../services/class-recovery/tests/README.md), and the [P10 design log](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).
- Relevant implementation and regression files: [semantic_virtual_table_metadata.cppm](../core/contracts/semantic_virtual_table_metadata.cppm), [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm), and [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm).

## Problems and Resolutions

- The first compile rejected `current_frames` and `peak_frames`; `SemanticRowPageStoreStatistics` names these fields `resident_pages` and `peak_resident_pages`. The test now uses the contract's actual names.
- The next build found that an older assertion still required the virtual-table text to remain mapped, and the new cleanup check ran before the local metadata table released its page-store owner. Updated the assertion for default paging and scoped the table so file cleanup is checked after destruction.
- The first all-spill test run found a captured-span regression in `AuthoritativeFieldAndScalarFactsShareTheBoundedMapping`. `Span::attribute()` capture is capped at 128 distinct attributes; the previously added query-posting byte key had displaced the points-to support counter. Removed that byte key from span capture while retaining the byte metric in the structured spill event and the boolean status in the span. The final all-spill run passes the points-to counter assertion.
- An attempted test of the info-level structured event through `DiagnosticCaptureScope` did not expose that event in its capture. Removed the unsupported capture assertion; the event fields remain emitted, while regression checks use the supported span summary and direct page-store statistics.

## Validation

- `git diff --check` — passed. Git printed its existing LF-to-CRLF working-copy notices; no whitespace errors were reported.
- `services/class-recovery/build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.VirtualTableMetadataTextUsesBoundedPagesAndOwnsReads:ClassRecoveryQueryIndexSpillTest.LayoutObjectGroupAndVirtualMetadataPagingCanBeDisabledIndependently:ClassRecoveryQueryIndexSpillTest.CfgEdgesTagsAndObservedLayoutsUseCompactRowsAndSharedSpill --snapshot-mode=VERIFY` — run four times: first compile failed on the incorrect statistics names; second CTest run failed the stale text-mapping expectation and premature cleanup assertion; third and fourth passed CTest 2/2 (the Class Recovery test executable and loader-identity companion). The successful runs took approximately 0.16 seconds CTest time each.
- `services/class-recovery/build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.* --snapshot-mode=VERIFY` — run three times. The first failed on the displaced points-to span attribute; the second failed only on the unsupported info-log capture assertion; the final run passed CTest 2/2, with all 18 spill tests passing in the Class Recovery executable and loader identity passing. The successful CTest run took 0.50 seconds.
- Direct `class_recovery_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.*` — final run passed all 18 tests in 0.417 seconds. An earlier run was used to locate the span-capture regression (17 passed, one failed), followed by a single-test confirmation.
- Direct `class_recovery_tests.exe --gtest_filter=*VirtualTableMetadata*:*Vtable*:*VTable*` — passed all six relevant tests across three suites, including vtable discovery, metadata compaction, and the new bounded-text test, in 0.128 seconds.
- Direct three-test focused filter for virtual-table paging, independent opt-out, and cross-family spill — passed 3/3 on two runs (0.071 and 0.069 seconds).
- No full Class Recovery suite, 200,000-function workload, or dense 10-million-operation workload was rerun; the change is isolated to spill storage of the ABI metadata text segment. Those broader P10/P12 gates remain open.

## Performance and Process Reflection

- Total wall-clock duration: approximately 24 minutes 12 seconds, from 02:23:56 to 02:48:08 UTC at the final report update.
- Investigation, editing, documentation, and review took about 11 minutes 20 seconds. Six build-wrapper invocations consumed about 11 minutes 50 seconds combined (estimate from the 30-second command yields and session completion chunks); their CTest phases took 0.16-0.63 seconds. The slowest rebuild compiled 37 Ninja actions after spill and test module changes; repeated test-module interface rebuilds dominated wait time.
- The first attempt ran 99 actions and stopped at test compilation; subsequent rebuilds ran 32, 22, 22, 37, and 22 actions. Direct GoogleTest executions were each below half a second. The wrapper was used for all builds as required; direct executable runs added per-case counts that CTest's summary did not show.
- The focused spill filter was appropriate for this storage change, and the complete spill-family filter was added after it exposed a real telemetry regression. No full suite or scale profile was repeated because this increment does not alter graph traversal, model construction, snapshot schema, or the stress fixture's analysis semantics.
- The repeated test rebuilds were costly because the changed test file is a shared C++ module interface. A smaller dedicated spill-test module would reduce feedback time for future storage regressions, provided the test helpers and module dependency graph can be split without duplicating fixtures.

## Final Outcome

- The virtual-table metadata text arena now follows the default application-controlled page-cache policy and remains safe to consume after eviction. Focused storage, opt-out, ABI metadata, and spill-family checks pass.
- P10 is still incomplete: whole-build staging/residency, graph-body eviction equivalence, complete snapshot/cancellation/disk-failure coverage, and representative-density 200,000-function resource gates remain open. The full Program Semantic Model and class-recovery objective is not complete.
- Checkpoint commit: `Page virtual table metadata text`.
