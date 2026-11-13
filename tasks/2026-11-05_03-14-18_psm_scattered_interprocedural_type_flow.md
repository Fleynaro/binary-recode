# PSM Scattered Interprocedural Type Flow

## Task Statement

Continue an important unfinished P5 item in the `global-isolated-dfg` worktree. Determine whether a caller's packed or scattered LOAD-to-STORE memory mapping can safely transfer range-qualified type-use evidence across a known interprocedural memory route. If existing contracts can represent the transfer soundly, implement a bounded projection that preserves every bit mapping and its provenance. Otherwise add negative integration coverage, make the conservative rejection observable, and document the contract needed for a future implementation. Keep paired reports stable, assert OTel/log behavior, and validate the focused test and report diagrams. Do not commit unless requested.

## Execution Timeline

- 2026-11-05 03:14 UTC: Started inspection of semantic relation ranges, type-state transfer, memory source fragments, and the existing big-endian interprocedural fixture.
- 2026-11-05 03:19–03:26 UTC (approx.): Completed the first focused REWRITE and resumed its VERIFY build after context compaction. The focused test passed; the exact total duration of the already-running VERIFY command is unavailable.
- 2026-11-05 03:27 UTC: Confirmed the source fragment contains four byte mappings while relation/type-state contracts accept a single contiguous interval. Added a dedicated scattered-mapping rejection counter and strengthened the big-endian integration test.
- 2026-11-05 03:28–03:30 UTC (approx.): Focused REWRITE passed and refreshed the semantic report.
- 2026-11-05 03:30–03:33 UTC (approx.): Focused VERIFY passed after recompiling the affected C++ module targets.
- 2026-11-05 03:34 UTC: Reviewed the generated report and corrected ambiguous endian wording: offset `+0x14` is the higher-address, low-significance dword of the big-endian qword.
- 2026-11-05 03:35–03:37 UTC (approx.): Reran focused REWRITE/VERIFY, checked the regenerated report and volatile-field absence, ran the Mermaid validator and `git diff --check`, and recorded the plan checkpoint.
- 2026-11-05 03:39–03:50 UTC (approx.): Added the missing structured-log assertion for the scatter rejection count, reran focused REWRITE/VERIFY, parsed the full Mermaid report corpus again, and finalized the execution report.
- 2026-11-05 03:50–03:53 UTC (approx.): Rechecked the final task report and plan diff, confirmed the focused source/test/report paths are the only files touched for this checkpoint, and recorded final timings.

## Implementation Details

- Inspected the single-range `source_bits` / `destination_bits` contract in [`core/contracts/class_recovery.cppm`](../core/contracts/class_recovery.cppm), its type transition checks in [`semantic_type_constraints.cppm`](../services/class-recovery/src/semantic_type_constraints.cppm), and snapshot encoding in [`semantic_snapshot_codec.cppm`](../services/class-recovery/src/semantic_snapshot_codec.cppm). Interprocedural memory fragments already retain a vector of byte mappings, but a semantic relation and the type solver cannot express a piecewise value view.
- Kept the cross-function type projection conservative for this case. Flattening four mappings to one interval or applying a 32-bit consumer requirement to the whole 64-bit STORE value would misstate the data flow. The transfer pass now increments `rejected_scattered_mapping_count` separately from other malformed/range-map rejections and exports it as both an OTel span attribute and a structured-log field in [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm).
- Strengthened `ProjectsPackedBigEndianFieldFromWiderCalleeStore` in [`class_recovery_memory_state_route_tests.cppm`](../services/class-recovery/tests/class_recovery_memory_state_route_tests.cppm). The test verifies all four byte mappings, complete current-memory resolution, absence of an exact single-interval STORE-to-LOAD relation, absence of the misleading 32-bit upper-use claim on the full-qword source, and the dedicated scatter-rejection span attribute and structured-log field.
- Clarified the independent C sketch and test/report wording so the big-endian `+0x14` access is identified as the higher-address, low-significance dword. The generated report [`PackedFieldSourceFragmentAcrossBigEndianDirectCall.md`](../services/class-recovery/tests/reports/semantic_model/PackedFieldSourceFragmentAcrossBigEndianDirectCall.md) shows the four mappings in the packed current-memory and current-state sections.
- Appended a design checkpoint to [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). The next sound implementation needs a bounded grouped bit-range/value-view representation through relation storage, snapshot persistence, type propagation, and report rendering; it must not flatten mappings to a convex hull or allocate one fact per bit.

## Problems and Resolutions

- **Problem:** The memory resolver preserves four endian-reversed source-byte mappings, but the semantic relation fact stores one optional source interval and one optional destination interval. The type solver also keys evidence to one contiguous subject range, so it cannot express a logical type view composed from mapped fragments.
  **Resolution:** Rejected the interprocedural type transfer, exposed a dedicated scatter rejection counter, and asserted that neither an exact interval relation nor an unsound 32-bit claim over the full qword is created. Full scatter propagation remains a documented P5 gap.
- **Problem:** The report called `+0x14` the “upper dword,” which could be read as the high-significance half even though it is the low-significance half in this big-endian fixture.
  **Resolution:** Updated the explanatory C variable and generated report to say “higher-address, low-significance dword.”
- **Build overhead:** Each snapshot-mode invocation reconfigured CMake and rebuilt many C++20 module targets even though the behavior change was test/report-focused. This was a tooling/build-system cost; no compiler or test failures occurred.

## Validation

- `cmd /c build.bat class_recovery --test --snapshot-mode=REWRITE --gtest_filter=ClassRecoveryMemoryStateIntegration.ProjectsPackedBigEndianFieldFromWiderCalleeStore` - passed three times. Approximate build durations were 135, 114, and 196 seconds. Each CTest run passed both registered targets; the last run reported 0.34 seconds total CTest time.
- `cmd /c build.bat class_recovery --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryMemoryStateIntegration.ProjectsPackedBigEndianFieldFromWiderCalleeStore` - passed three times. The first VERIFY was already running when work resumed, so its total duration is not recoverable. The next two recompiled the target set and took about 150 and 206 seconds; both CTest targets passed each time, with the last run reporting 0.57 seconds total CTest time.
- `node services/class-recovery/tests/mermaid_validation/validate_mermaid_reports.mjs build/test-reports/class_recovery services/class-recovery/tests/reports services/global_dfg/tests/reports services/global_dfg/tests/simple_class_recovery/reports` - passed three times; each run parsed 6,624 Mermaid diagrams across 909 Markdown reports. The final run took about 39 seconds.
- `git diff --check` — passed (exit 0). Git emitted line-ending normalization notices for existing modified files; no whitespace errors were reported.
- `rg -n "Model identity|Rule set|program-semantic-model\.rules\.v[0-9]+|psm-model-sha256" services/class-recovery/tests/reports/semantic_model/PackedFieldSourceFragmentAcrossBigEndianDirectCall.md` — returned no matches (expected exit 1), confirming the reviewed report has no volatile model/rule identifiers.
- The complete Class Recovery suite was not run; the scope was a focused fixture/report change and paired snapshot validation. No commit was created.

## Performance and Process Reflection

- Total elapsed time: approximately 39 minutes, from 03:14 to 03:53 UTC.
- Investigation, code review, and documentation/report inspection occupied approximately 21-23 minutes by estimate. The five fully timed REWRITE/VERIFY builds consumed about 13 minutes; the first VERIFY duration is unavailable because it was already running during context compaction. Three Mermaid passes consumed about 2 minutes total, and the final scoped `git diff --check` took under 2 seconds.
- Six focused snapshot-mode commands were run (three REWRITE, three VERIFY); both registered CTest targets passed on every run. The third pair was necessary after the missing structured-log assertion was added. CMake reconfiguration caused broad C++ module recompilation even though the production behavior was unchanged.
- Mermaid validation ran three times: before and after the wording correction, and after the final test change. Each pass parsed the same 6,624 diagrams across 909 reports.
- No failed code builds or tests, agent/worktree conflicts, or duplicated implementation occurred. One `rg` command failed because PowerShell parsed a regex containing unescaped quoting as a path; it was immediately rerun with a simpler pattern and did not affect files. A patch attempt to match console-rendered Unicode punctuation also failed without changing files; no retry was needed for the implementation. The main inefficiency was repeated CMake reconfiguration and module recompilation for separate snapshot modes. A future improvement is a build wrapper that avoids unnecessary target regeneration while preserving separate REWRITE/VERIFY semantics.

## Final Outcome

- Completed safe scatter rejection, dedicated telemetry/log visibility, focused regression assertions, a clearer generated report, and a plan checkpoint.
- The report demonstrates the correct four-byte big-endian mapping and selected `[27,32)` physical lane. The service does **not** yet propagate type-use across a multi-fragment source map; that limitation is now explicit and tested.
- Remaining important work: design and implement a bounded composite bit-range/value-view contract end-to-end, including compact persistence, type-state propagation, provenance-aware reports, and positive/negative tests. The P5, P10/P12/L11, and overall Program Semantic Model plan remain incomplete.
