# Program Semantic Model Next-Gap Execution Report

## Task Statement

Continue implementing the complete Program Semantic Model and class-recovery service in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, including required Global DFG extensions, core contracts, automatic whole-program analysis, interprocedural context/value/memory reasoning, durable compact indexing, OpenTelemetry instrumentation, and the complete test/release matrix in `todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`. Preserve the full objective, inspect the current worktree and plan before selecting the next gap, and do not claim completion from partial tests or earlier evidence.

## Execution Timeline

- 2026-10-28 21:26:51 UTC: Started this continuation and created this report before inspecting the current worktree and remaining plan requirements.
- 2026-10-28 21:28 UTC: Clarified the plan's L1-L11 labels by reading section 17.6. They are scale/compiler acceptance workloads, not analysis layers or priority scores. The plan and recent evidence leave L10 and L11 open; the latest L11 attempt safely stopped below its unchanged memory-headroom floor.
- 2026-10-28 21:29 UTC: Rechecked the dedicated scale-gate evidence and corrected the status: L10 is closed; only L11 remains open among those two. The 2026-10-28 L11 fixture requires 24 GiB available system commit; the current machine reports 27.14 GiB, leaving only about 3.14 GiB above the safety floor, so a long dense run is not a responsible next validation attempt. Removed the older contradictory L2 checkpoint wording from the design plan.
- 2026-10-28 21:31–21:47 UTC (approximate): Continued with a concrete P5 route gap rather than ending at the scale-status correction. Extended an indexed-array call receiver to `zext(index) + 1`, diagnosed a route-classification failure, fixed it, regenerated paired snapshots, reviewed both reports, and recorded the behavior in the plan and module READMEs.

## Implementation Details

Read section 17.6 of [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md#scale-and-compiler-lanes). It defines: L1 10k relay depth; L2 100k callsite fan-in into one polymorphic helper; L3 10k virtual targets; L4 5k callers with three known targets plus unknown residual; L5 2k recursive SCC convergence/retraction; L6 100k independent same-shaped types; L7 1M repeated accesses with compact provenance; L8 pointer depth/cycles; L9 guard alternative interning/widening; L10 hot-callsite mutation reuse; L11 representative-density 200k-function model residency and query/reload. These are workload IDs in the scale/compiler lane, not semantic-model stages. The dedicated evidence closes L10. L11 remains open; the sparse 200k profile and 10k density analogue do not substitute for its required representative-density workload.

The P5 regression extends `guarded_array_element_caller_fixture` in [`class_recovery_regular_type_graph_tests.cppm`](../services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm) to widen the 32-bit index before adding one, then compute the selected element with `PTRADD` stride `0x20`. `find_node_views` in [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) now treats both `address_expression` and `computed_dependency` rows as address-formation provenance only when their transformation is `address_calculation`. An already indexed object root is a valid route stop only when every incoming local value dependency satisfies that predicate. This keeps computed base/index/stride dependencies from becoming false pointer-alias alternatives while retaining the exact local COPY, call binding, call context, MAY certainty, and caller guard. The test proves the caller guard projects at `+0x28` and the shared-callee field at `+0x30`, with both retaining the same original index occurrence and 0x20 stride. `tests/README.md` and `src/README.md` now describe the scenario and route rule.

## Problems and Resolutions

The previous user-facing answer incorrectly said both L10 and L11 were open. The plan's older L2 checkpoint repeated that stale status, while the later dedicated L10 entry and the explicit scale-gate summary show L10 is closed. Re-read the dedicated evidence, corrected the answer in commentary, and removed the contradictory shorthand from the plan. L11 remains open: its 24 GiB system-commit floor is currently met by only about 3.14 GiB of margin, while the host has about 16.34 GiB free physical memory; the test's own safety checks are likely to stop the lengthy run again. Do not report that as a completed L11 run.

Two source searches initially used incorrect file names/paths (`class_recovery_memory_state_integration_tests.cppm` and `services/global-dfg/src/global_dfg_service.cppm`) and returned file-not-found errors; corrected searches located the actual `class_recovery_memory_state_route_tests.cppm` and underscore-named `services/global_dfg/src/` tree. The first documentation patch also targeted a guessed text line and failed without changing files; an exact-line patch then succeeded.

The new computed-receiver test initially exposed `ambiguous_local_value_route`: the exact indexed object root had incoming address-formation provenance represented by both `address_expression` and `computed_dependency`. Diagnostic output confirmed the route stopped at a real object-group root, so treating the two rows as two pointer aliases was incorrect. The fix recognizes either row kind only with the explicit `address_calculation` transformation and only applies the early stop when all incoming local value dependencies are address calculations. After the fix, semantic assertions passed; the first post-fix CTest attempt then failed solely because checked-in snapshots still reflected the prior fixture. REWRITE regenerated both paired reports, and the subsequent VERIFY passed.

## Validation

Plan/status review used `rg` and direct reads of section 17.6 and the dedicated L10/L11 entries. `Get-CimInstance Win32_OperatingSystem` reported 27.14 GiB free virtual commit, 63.15 GiB total virtual memory, and 16.34 GiB free physical memory; the 200k-density L11 case was not rerun because only 3.14 GiB remained above its 24 GiB safety floor and recent attempts stopped at that floor.

Focused code/report validation was run with:

- `build.bat ...` first failed because PowerShell did not resolve the current-directory wrapper; subsequent invocations used `.\build.bat`.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryRegularTypeGraph.ProjectsIndexedCallerGuardOntoExactSharedElement --snapshot-mode=REWRITE` passed both registered CTest entries and rewrote the semantic-model and raw Global DFG snapshots.
- The same command with `--snapshot-mode=VERIFY` passed both registered CTest entries.
- Before snapshot regeneration, focused VERIFY attempts failed on expected snapshot differences; the initial route diagnosis also identified the actual `ambiguous_local_value_route` defect. The first two wrapper runs took approximately 19 and 21 seconds respectively. The post-fix rebuild compiled 43 dependent C++ targets; its test run first reported stale snapshots, then REWRITE and VERIFY passed.
- `node .\validate_mermaid_reports.mjs ..\..\..\..\build\test-reports\class_recovery ..\reports ..\..\..\global_dfg\tests\reports ..\..\..\global_dfg\tests\simple_class_recovery\reports` parsed 5,746 Mermaid diagrams across 809 Markdown reports.
- Reviewed the regenerated route: forward traversal includes widened index, `PTRADD`, guard, exact COPY, call boundary, and callee LOAD; backward traversal is correctly partial at the implicit-entry frontier. The semantic report shows the `+0x28` guard and `+0x30` projected field on the same affine indexed view, with distinct callers and contexts.
- `git diff --check -- services/class-recovery/src/README.md services/class-recovery/tests/README.md services/class-recovery/src/class_recovery_service.cppm services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` passed after the documentation updates. A trailing-whitespace scan of this untracked task report found no matches. Git emitted only expected LF-to-CRLF working-copy notices.

## Performance and Process Reflection

Elapsed wall-clock time through 21:49:35 UTC was 22 minutes 44 seconds from the report's 21:26:51 UTC start. The initial scale-gate/status investigation took 4 minutes 23 seconds; subsequent route diagnosis and fixture/service review took about 3 minutes; code changes took about 4 minutes; dependent builds, focused tests, snapshot regeneration and Mermaid validation took about 4 minutes of observed/estimated wall time; and final report/documentation review took about 7 minutes. The final dependent-target build and snapshot wrapper timings were not retained exactly; the two pre-fix focused wrapper runs took about 19 and 21 seconds. The final validation completed the REWRITE and VERIFY wrappers and parsed 5,746 Mermaid diagrams. The CMake wrapper rebuilt 43 dependent targets, so the module wrapper's broad dependency setup cost more than a direct executable invocation; focused snapshots avoided the much larger full Class Recovery suite. One incorrect `build.bat` invocation, two expected-snapshot failures before REWRITE, and two rejected documentation patches were corrected; path/search retries took only a few seconds. No agents or worktree conflicts were involved. L11 was not rerun because the host had only about 3.14 GiB above its 24 GiB guard and recent attempts crossed that safety threshold before semantic-model work. A future continuation should use a host with materially more commit headroom for L11 and preserve the exact route-failure diagnostics in the regular-type-graph test.

## Final Outcome

The scale-gate plan status is consistent: L10 is closed and L11 remains open. One P5 computed indexed-receiver route bug is fixed, its test and paired reports pass focused VERIFY, and the route is documented in the plan and module READMEs. This closes only that receiver/context boundary. L11, broader P5 requirements, P10/P12 scale gates, and the complete Program Semantic Model objective remain active and incomplete.

### Continuation update - 2026-10-28 21:49 to 22:02 UTC

#### Implementation details

The P4/G07 follow-up changes `bind_memory_state_invocation_routes` in [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm). It previously scanned the complete canonical semantic relation table for every stored invocation route while looking for that route's `call_argument` rows, giving avoidable `O(R x Q)` work for `R` routes and `Q` relations. The binder now makes one additional relation-table pass to build a temporary compact sorted vector of `(boundary occurrence, relation row)` pairs, and binary-searches the matching callsite range. The added work is `O(Q + C log C + R log C + A)`, where `C` is the indexed call-argument row count and `A` is the number of matching rows actually examined. The temporary index is scoped to the binder and is not retained in the published model.

A dedicated `class_recovery.memory_state_invocation_binding` span and structured log expose indexed rows, callsite range lookups, examined candidate rows, temporary index payload capacity, selected strategy, and complete/partial result. [`class_recovery_memory_state_route_tests.cppm`](../services/class-recovery/tests/class_recovery_memory_state_route_tests.cppm) independently derives expected work counters from the model and checks the span strategy, minimum index capacity, and matching log fields. The source and tests READMEs document this bounded index and instrumentation; the plan records the narrow P4/G07 closure. This does not close the memory-epoch solver.

#### Problems and resolutions

The first build failed with MSVC C3889 because a test predicate named the owning relation type while `.views()` returns lightweight views. The predicate now accepts the deduced view type. The second run showed that new counters were missing because they had been attached to `class_recovery.memory_state_projection`, a span that is intentionally reset before this later binder. A dedicated binding span was added and the test now reads its counters there. The final run passed; both earlier failures were test/instrumentation wiring issues, not semantic route failures.

#### Validation

`.\build.bat class_recovery --test --gtest_filter=ClassRecoveryMemoryStateIntegration.KeepsSiblingCallRoutesToSharedStoreDistinct --snapshot-mode=VERIFY` ran three times: run 1 took about 134 seconds and failed test compilation with C3889; run 2 took about 25 seconds and failed the span-counter assertion; run 3 took about 197 seconds and passed both registered CTest entries, including the selected GoogleTest. The focused snapshot VERIFY passed without report changes. `git diff --check` passed for the changed source, test, module READMEs, and design plan. Mermaid validation was not repeated because this continuation changed no report Markdown or diagrams; the prior 5,746-diagram validation remains relevant to the earlier report changes.

#### Performance and process reflection

Total wall-clock time through 2026-10-28 22:02:33 UTC was about 35 minutes 42 seconds from task start at 21:26:51 UTC. The first and final route-index wrapper runs took about 134 and 197 seconds because the MSVC module graph rebuilt many dependent targets; the middle run took about 25 seconds. The three route-index attempts consumed about 5 minutes 56 seconds including setup. Investigation/edit/build time was estimated from timestamps rather than separately measured. The repeated wrapper rebuild was required to compile the instrumentation/test changes after two failures, but a future iteration should invoke the already-built focused test binary directly when changing only test assertions. No agents, worktree conflicts, or duplicated parallel work occurred. L11 was not rerun: the host had only about 3.14 GiB above its 24 GiB safety floor, and prior attempts stopped at that guard.

#### Current outcome

The P5 indexed-receiver route correction and this P4/G07 route-binding index both have focused passing VERIFY evidence. L10 is closed; L11 remains open. The general P4/G07 memory-epoch solver, broader P5 requirements, P10/P12 scale gates, and the full Program Semantic Model objective remain incomplete. No commit was created.

### Continuation update — 2026-10-28 22:12 to 22:20 UTC

#### Execution timeline

- 22:12 UTC (approx.): Reopened the active PSM worktree and inspected the guarded affine-array call-projection regression, generated semantic/raw reports, and current documentation coverage.
- 22:14–22:17 UTC (approx.): Ran the focused snapshot VERIFY wrapper. CMake reconfigured and rebuilt 43 dependent module targets before the selected test executed.
- 22:18–22:19 UTC (approx.): Parsed Mermaid diagrams across the Class Recovery semantic-model and Global DFG report trees, then checked the changed-file diff and report paths.
- 22:20 UTC: Updated the test/report READMEs and P5 progress entry; recorded this continuation.

#### Implementation details

Added report-navigation entries in [`tests/README.md`](../services/class-recovery/tests/README.md) and [`reports/README.md`](../services/class-recovery/tests/reports/README.md) for `ProjectsAffineArrayGuardOnlyToMatchingCallsiteIndex` and its paired artifacts. Updated [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) with the exact boundary this fixture validates: a caller's guard on `base[i]` can support a guarded field-slot constraint for a helper call receiving `i`, while a second call receiving `j` keeps an explicit unresolved frontier. The regression also requires distinct affine index occurrences/stride provenance, rejects fabricated ExactBits/SameType/SameObject claims, and checks aggregate OTel span/log evidence. The raw Global DFG artifact starts traversals from both index values.

Reviewed the generated paired reports at [`RegularTypeGraphGuardedAffineArrayCallProjection.md`](../services/class-recovery/tests/reports/semantic_model/RegularTypeGraphGuardedAffineArrayCallProjection.md) and [`RegularTypeGraphGuardedAffineArrayCallProjection.md`](../services/class-recovery/tests/reports/global_dfg/control_flow/RegularTypeGraphGuardedAffineArrayCallProjection.md). The semantic field-view rows show the two independent caller index occurrences and the original callee guard; the relation assertion and machine oracle retain callsite-specific support for the matching index and withhold it for the other. In the raw traversal report, the `i` and `j` forward slices take separate callsite edges into the same helper formal; backward slices stop at the expected implicit-entry boundary. Mermaid parsing confirms the visualizations render syntactically.

#### Problems and resolutions

The first combined documentation patch used a context sentence that did not exactly match the current tests README, so `apply_patch` rejected the whole patch in under one second without modifying files. Read the exact surrounding text and reapplied the three documentation changes using the repository's current wording. An attempted PowerShell `Get-Date -AsUTC` option was unsupported by the installed Windows PowerShell; that combined shell command returned in about 1.1 seconds, and UTC timestamps were obtained from the clock tool instead. Neither issue changed code or test artifacts.

#### Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryRegularTypeGraph.ProjectsAffineArrayGuardOnlyToMatchingCallsiteIndex --snapshot-mode=VERIFY` passed. The wrapper completed in approximately 199 seconds including CMake reconfiguration and rebuilding 43 dependent targets; CTest passed both registered targets (2/2), with the selected GoogleTest taking 0.17 seconds and total CTest time 0.94 seconds. The snapshots matched in VERIFY mode.
- From `services/class-recovery/tests/mermaid_validation`, `node .\validate_mermaid_reports.mjs ..\reports\semantic_model ..\reports\global_dfg` passed, parsing 2,454 Mermaid diagrams across 362 Markdown reports in 28.41 seconds.
- `git diff --check -- services/class-recovery/tests/README.md services/class-recovery/tests/reports/README.md todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm` passed; both paired report paths exist.
- No broad Class Recovery suite or 200k/10M L11 run was repeated. The focused test covers the new guard/index boundary, and the full Mermaid report trees relevant to this module were parsed. L11 remains resource-gated as documented above.

#### Performance and process reflection

This continuation took about 9 minutes wall clock, estimated from the UTC timestamps. Inspection and report cross-checking took about 2 minutes; documentation edits and review took about 2 minutes; the focused build/VERIFY took 3 minutes 19 seconds, mostly synchronous compiler wait across 43 rebuilt targets; Mermaid validation took 28.41 seconds; and about 1 minute was spent reading the P5 plan context, doing final checks, and recording results. Each build/test wrapper and validator ran once. The actual selected test and CTest phase stayed under one second. One rejected patch and the unsupported timestamp option cost less than a minute combined. No agent, worktree, or merge conflicts occurred. For future report-only updates, use direct snapshot validation only when source changed and avoid broad module dependency rebuilds; keep Mermaid validation at the report-tree scope being changed.

#### Current outcome

The guarded affine-array callsite boundary is now documented and passes focused snapshot VERIFY. The reports preserve the distinction between the caller's guarded `i` element and the unrelated `j` element and their Mermaid graphs parse. This does not complete general interprocedural guard rebasing, the wider P5 requirements, L11, P10/P12, or the full Program Semantic Model objective. No commit was created.

### Continuation update - 2026-10-30 01:42 UTC

#### Execution timeline

- Resumed the interrupted P5 regression work and inspected the source, test executable, generated report pair, and task log. The old command handle was unavailable; an initial process check found one test executable still running, and a later process check confirmed it had exited before the final wrapper verification.
- The initial focused run exposed that the new two-hop field-slot relation was absent. Added rejection-stage span counters and temporary diagnostics, which isolated two root causes: the relay's symbolic `implicit_entry_port` index was rejected as a non-value affine term, and the same symbolic ABI actual was rejected while validating exact projection ancestry.
- Updated affine-term validation and exact call-projection validation to accept the contract-level semantic-value node kinds. Removed temporary high-volume diagnostics after the failure was understood. Corrected the frontier assertion to point at the unguarded relay projection, where uncertainty actually arises.
- Added focused assertions for symbolic port identity, matching-index MAY assignability with both call boundaries, no relation for the unrelated index, no fabricated identity facts, rejection telemetry, and the relay-view frontier. Updated module/test/report navigation and the design-plan progress log.
- The focused snapshot VERIFY passed and the Mermaid validator parsed both report trees. Reviewed the generated graphs and semantic relation/frontier rows manually.

#### Implementation details

[`semantic_type_constraints.cppm`](../services/class-recovery/src/semantic_type_constraints.cppm) now uses `is_semantic_value_node_kind` when validating affine array-index terms and exact callsite actuals. This allows a demand-created ABI entry port to participate in address equations and call-route validation while preserving its symbolic identity; no local Global DFG value is synthesized. The field-slot span also reports candidate rejection counts by affine shape, metadata, value shape, packed-bit shape, and projection-chain stage.

[`class_recovery_regular_type_graph_tests.cppm`](../services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm) now covers caller -> call-only relay -> guarded reader. The `i` route yields one MAY STORE-to-LOAD type-assignability relation supported by both call boundaries; the `j` route yields no such relation. The unguarded relay row remains an explicit frontier, and the fixture rejects SameObject, SameType, and ExactBits claims. Paired reports are [semantic](../services/class-recovery/tests/reports/semantic_model/RegularTypeGraphGuardedAffineArrayTwoHopCallProjection.md) and [raw Global DFG](../services/class-recovery/tests/reports/global_dfg/control_flow/RegularTypeGraphGuardedAffineArrayTwoHopCallProjection.md); the latter includes forward and backward traversals from both selected indexes. Updated [`src/README.md`](../services/class-recovery/src/README.md), [`tests/README.md`](../services/class-recovery/tests/README.md), [`reports/README.md`](../services/class-recovery/tests/reports/README.md), and [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

#### Problems and resolutions

- The first version of the regression failed because its intended exact affine path went through a relay formal represented only by `implicit_entry_port`. Three `SemanticNodeKind::value` checks excluded that supported semantic endpoint. Replacing them with the shared semantic-value predicate fixed both candidate admission and projection-edge validation.
- One diagnostic test build failed to compile because a temporary diagnostic local reused the existing `type_constraint_span` name. Renaming it fixed the compile error; all temporary diagnostic strings were later removed.
- A subsequent assertion expected the guarded-projection frontier on the outer `j` field. The report and counters showed that the actual unresolved view is the shared, context-free relay projection. The test now checks that relay group; the `j` route is separately proven not to receive the type relation.
- Several incremental wrapper attempts rebuilt dependent C++ module targets after each diagnostic edit. The interrupted session was not treated as evidence of success; a later no-op VERIFY and direct process inspection established the final state.

#### Validation

- `& .\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryRegularTypeGraph.ComposesAffineArrayGuardAcrossTwoCallsiteHopsWithoutCrossIndexLeakage` passed 1/1 in 0.213 seconds (0.778 seconds command wall time).
- `build.bat class_recovery --test --gtest_filter=ClassRecoveryRegularTypeGraph.ComposesAffineArrayGuardAcrossTwoCallsiteHopsWithoutCrossIndexLeakage --snapshot-mode=VERIFY` passed both registered CTest targets (2/2); CTest took 0.54 seconds and the wrapper took 2.87 seconds with no rebuild required.
- From `services/class-recovery/tests/mermaid_validation`, `node .\validate_mermaid_reports.mjs ..\reports\semantic_model ..\reports\global_dfg` passed, parsing 2,469 diagrams across 364 reports in 29.845 seconds.
- `git diff --check` over the touched service, docs, test, report, plan, and execution-log files passed. Git printed only its existing LF-to-CRLF conversion notices.
- Earlier failed attempts are retained in the tool history: a temporary diagnostic compile failed with C2374/C2086; focused semantic assertions failed before and during root-cause isolation. The overall Class Recovery suite and L11 200k/10M gate were not rerun.

#### Performance and process reflection

This continuation involved eight focused `build.bat class_recovery` rebuild attempts before the final no-op VERIFY. Summing tool-reported 30-second command/wait intervals gives an estimated 19-20 minutes spent waiting for dependent MSVC module builds and CTest; exact process wall times are approximate because one session was interrupted and completed outside its original observation handle. The final direct test took 0.213 seconds, final wrapper 2.87 seconds, and Mermaid validation 29.845 seconds. Investigation and edits were roughly 10-15 minutes by tool chronology. Repeated diagnostic edits caused several expensive rebuilds; a better iteration would first add one consolidated stage-level rejection report, then make the semantic fix and final assertions in one source edit. One compile retry was needed for a temporary-name collision. No agent or worktree conflicts occurred.

#### Current outcome

The two-hop implicit-entry-port guard route is implemented, tested, and represented in passing paired snapshots. Exact index `i` is accepted with both call boundaries, `j` remains separate, and the shared unguarded relay projection retains its frontier. The P5 plan is updated for this boundary. L11, broader P5 obligations, P10/P12 scale gates, and the complete Program Semantic Model objective remain open. No commit was created.

### Continuation update - 2026-10-30 01:44-01:57 UTC

#### Execution timeline

- 2026-10-30 01:44 UTC: Answered the user's question about L1-L11 from section 17.6: they are scale/compiler workload IDs, not implementation layers or priority scores. L10 has passing evidence; the representative-density L11 gate remains open.
- 2026-10-30 01:46 UTC: Inspected the pending P5 guard behavior and found that the local typed-guard validator accepted only graph `value` nodes. A complete guard containing an object discriminator plus a demand-created scalar ABI entry port was discarded even though the port is a semantic value in its function.
- 2026-10-30 01:48-01:51 UTC: Changed both operand validation and guard-key normalization to use `is_semantic_value_node_kind`. Extended the existing guarded field-slot contract fixture with a second conjunct `selector == 7`, where `selector` is an `implicit_entry_port`; added an assertion that the two-predicate route is present. Updated module/test documentation and the P5 progress log.
- 2026-10-30 01:51-01:55 UTC: The first focused VERIFY passed after the code/test change. Following a final route-shape assertion, the incremental C++ module dependency graph rebuilt 37 targets; final focused VERIFY passed. The type-capability and regular-type-graph filters passed in snapshot VERIFY, and their direct GoogleTest runs passed 15/15 and 27/27.
- 2026-10-30 01:56 UTC: Checked the full worktree diff for whitespace. The whole-tree check reports trailing blank lines in 11 existing report diffs; targeted checks over files changed in this continuation pass. Sampled L11 host resources: 33.23 GiB available commit, 13.78 GiB free physical memory. The commit floor is met, but with 9.23 GiB margin and earlier resource-cancelled attempts, the dense 200k/10M workload was not repeated.

#### Implementation details

[`semantic_type_constraints.cppm`](../services/class-recovery/src/semantic_type_constraints.cppm) now treats symbolic ABI entry ports as semantic values when validating guard operands and encoding function-local guard identities. This affects complete local guard routes; it does not rebase scalar guard operands across function calls. The guard still must include an exact owner-field predicate before it can qualify a field-slot constraint.

[`class_recovery_type_capability_tests.cppm`](../services/class-recovery/tests/class_recovery_type_capability_tests.cppm) adds the implicit selector-port conjunct to the existing exact-context regression and verifies that the route retains both predicate rows and still emits the expected MAY type relation without leaking to sibling contexts or array elements. [`src/README.md`](../services/class-recovery/src/README.md), [`tests/README.md`](../services/class-recovery/tests/README.md), and [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) document this supported local case and the remaining interprocedural scalar-guard gap.

#### Problems and resolutions

- A valid symbolic ABI input was rejected as an invalid guard operand because the code used direct equality with `SemanticNodeKind::value`. The contract already defines `is_semantic_value_node_kind` to include `implicit_entry_port`; using it at both the route validation and normalization points fixed the rejection without creating a synthetic graph node.
- A whole-worktree `git diff --check` exited 1 because 11 report files in the pre-existing mixed diff contain an extra blank line at EOF. Those generated snapshots were not touched by this implementation; targeted staged and unstaged whitespace checks over the source, test, documentation, plan, and task report passed.
- The L11 safety floor is 24 GiB available commit. Current free commit is above it, but only by about 9.23 GiB, with 13.78 GiB physical memory free; previous dense attempts cancelled before the full inventory. L11 was intentionally deferred rather than counted as passed or weakening its guard.

#### Validation

- Final focused wrapper: `build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityConstraints.KeepsGuardedFieldSlotTypeUseWithinTheExactContext --snapshot-mode=VERIFY` passed both registered CTest targets. It rebuilt 37 dependent C++ module targets in about 166 seconds; the focused CTest phase took 0.11 seconds.
- Broader focused wrapper: `build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapability* --snapshot-mode=VERIFY` passed both CTest targets in 4.13 seconds with no rebuild.
- Direct `class_recovery_tests.exe --gtest_filter=ClassRecoveryTypeCapability*` passed 15 tests across 2 suites in 0.263 seconds.
- `build.bat class_recovery --test --gtest_filter=ClassRecoveryRegularTypeGraph.* --snapshot-mode=VERIFY` passed both registered CTest targets in 19.46 seconds; the actual focused test phase took 0.96 seconds.
- Direct `class_recovery_tests.exe --gtest_filter=ClassRecoveryRegularTypeGraph.*` passed 27 tests in 1.228 seconds.
- Targeted staged and unstaged `git diff --check` passed for all files changed in this continuation. Whole-tree `git diff --check` failed only on the 11 existing report EOF whitespace findings described above.
- L11's disabled 200k-function/10-million-operation test was not run in this continuation; no claim is made that it passed.

#### Performance and process reflection

Total wall time was about 13 minutes 15 seconds from 01:44:37 to 01:57:52 UTC. Investigation and plan/test review took about 4 minutes; code and documentation edits took about 1.5 minutes; two focused wrapper rebuilds consumed about 5 minutes 43 seconds, and focused no-op/direct validation took about 25 seconds excluding those builds. The remaining time covered resource-gate review and execution-report updates/final checks. The first full dependency rebuild was followed by one small test assertion edit, which caused a second rebuild of 37 targets; consolidating the test assertions before the first build would have saved about 2 minutes 46 seconds. One wrapper ran before the final test assertion and the second verified the final source. Focused runs were used because this change is isolated to P5 guard validation; the broader Class Recovery suite and L11 resource gate were not run. No agents, worktree conflicts, or duplicated parallel work occurred.

#### Current outcome

Local typed guards can now include a symbolic ABI scalar alongside the object-field discriminator. The focused test and related type-capability/regular-type-graph suites pass with snapshots in VERIFY mode. Cross-function rebasing of scalar guard operands, broader P5 constraints, L11 representative-density validation, P10/P12 gates, and the overall PSM goal remain open. The mixed worktree was not committed.

### Continuation update - 2026-10-30 02:37-02:46 UTC

#### Execution timeline

- 2026-10-30 02:37 UTC: Answered the user's question about L1-L11. They are the plan's named scale and compiler acceptance workloads, not architecture layers or priority scores. Continued the active P5 guard-route work afterward.
- 2026-10-30 02:39-02:41 UTC: Confirmed the regression explicitly selects the reader's RDX scalar entry, the unchanged caller's RDX entry, and the caller's RDX entry that is overwritten after its guard. Regenerated the paired reports in snapshot REWRITE mode.
- 2026-10-30 02:42-02:45 UTC: Ran focused snapshot VERIFY against the regenerated report pair.
- 2026-10-30 02:45 UTC: Inspected the raw traversal report. It contains backward and forward diagrams for all three roots. The matching caller's forward route reaches the call-only relay and guarded reader; the changed caller's old RDX value stops before the call after the later overwrite, so the pre-overwrite guard is not attached to the new actual.
- 2026-10-30 02:45 UTC: Ran the Mermaid parser over the semantic-model reports and the Global DFG interprocedural report directory, and checked whitespace on the touched source, test, documentation, plan, task report, and paired reports.

#### Implementation details

[`class_recovery_type_capability_tests.cppm`](../services/class-recovery/tests/class_recovery_type_capability_tests.cppm) now explicitly supplies three RDX slice traversal origins to `ScalarGuardRebasesAcrossCallOnlyRelay`. Previously, the report generator selected only the object pointer as the default root, which made the scalar guard transfer hard to inspect even though the assertions exercised it. The raw Global DFG report at [`ScalarGuardRebasesAcrossCallOnlyRelay.md`](../services/class-recovery/tests/reports/global_dfg/interprocedural/ScalarGuardRebasesAcrossCallOnlyRelay.md) now visualizes both directions from each selected scalar value. The semantic report remains paired at [`ScalarGuardRebasesAcrossCallOnlyRelay.md`](../services/class-recovery/tests/reports/semantic_model/ScalarGuardRebasesAcrossCallOnlyRelay.md).

The reader's RDX slice is `register:0x10:4`; the matching and changed callers use the same 4-byte slice. The backward slice from the reader reaches the relay/caller argument paths and retains an explicit `no_caller_for_implicit_entry` frontier. A forward slice from the matching caller crosses its callsite into the relay and reader. The changed caller's forward slice ends at the old RDX value's uses before the overwrite; no edge claims that this old value reaches the call using the replacement constant.

#### Problems and resolutions

- The default report traversal root was the object's RCX entry, so its graph did not make scalar selector rebasing visually auditable. Added explicit roots for the reader and both caller RDX entries, then rewrote and verified the paired report snapshots.
- Both REWRITE and VERIFY wrapper invocations regenerated CMake configuration and rebuilt a broad dependency set (200 and 197 Ninja steps respectively), even though the code change was confined to the focused test/report setup. This was wrapper/configuration rebuild cost, not a compile or test failure; both completed successfully. The exact focused GoogleTest itself remained below 0.2 seconds.

#### Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityIntegration.RebasesScalarGuardAcrossCallOnlyRelayByExactActual --snapshot-mode=REWRITE` passed both registered CTest targets (2/2). The wrapper took approximately 120 seconds; the focused test took 0.13 seconds and CTest 0.54 seconds.
- `build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityIntegration.RebasesScalarGuardAcrossCallOnlyRelayByExactActual --snapshot-mode=VERIFY` passed both registered CTest targets (2/2) with snapshots matching. The wrapper took approximately 153 seconds; the focused test took 0.12 seconds and CTest 0.39 seconds.
- From `services/class-recovery/tests/mermaid_validation`, `node .\\validate_mermaid_reports.mjs ..\\reports\\semantic_model ..\\reports\\global_dfg\\interprocedural` passed, parsing 958 diagrams across 204 Markdown reports in 6.05 seconds.
- `git diff --check` over the touched source, test, README, design plan, execution report, and both generated reports passed. Git emitted only its existing LF-to-CRLF conversion notices.
- The raw report inspection confirmed three traversal origins and both directions per origin. No full Class Recovery suite, unrelated report-tree sweep, or L11 200k/10M workload was run in this continuation.

#### Performance and process reflection

This continuation took about 9 minutes wall clock, estimated from UTC tool timestamps. Inspection and report review took about 2 minutes; regenerating and validating the explicit traversal output took approximately 2 minutes of edits/review; the REWRITE and VERIFY wrappers consumed about 4 minutes 33 seconds combined, while their selected test and CTest phases together consumed under one second. Mermaid validation took 6.05 seconds, and the remainder covered wrapper setup, result review, and this execution-log update. Each build wrapper and the Mermaid validator ran once. The two expensive wrapper rebuilds were required to regenerate and then verify snapshots, but repeated environment/configuration work dominated the actual test. In a future report-only iteration, inspect whether the snapshot-mode configuration can avoid invalidating unrelated module outputs before rerunning the same wrapper. No agents, worktree conflicts, or duplicated work occurred.

#### Current outcome

The scalar guard route is now directly visible from reader and caller RDX roots, and the generated graphs render syntactically. Focused behavior and snapshot verification pass. L11, other P5 gaps, P10/P12 gates, and the complete Program Semantic Model objective remain open. No commit was created.

### Continuation update - 2026-10-30 02:46-03:01 UTC

#### Execution timeline

- 2026-10-30 02:47 UTC: Followed the P5 open item for local aliases at interprocedural scalar guard boundaries. Confirmed the model already stores a compact exact-value group for full-width COPY and same-width CAST values, so no new alias index or fact table was needed.
- 2026-10-30 02:48-02:51 UTC: Updated guard normalization to use that group only after exact call-argument substitutions and only when the normalized local value has a known width equal to the predicate operand width. Canonical constants remain canonical; computed values and partial-width aliases remain outside the new rule. Added a dedicated span/log counter.
- 2026-10-30 02:51-02:56 UTC: Extended the existing Low P-code fixture with a matching full-width RDX self-COPY and retained the bad caller's COPY-from-constant overwrite. Added assertions for the exact-value-group equality, Low P-code COPY actual, expected guarded relation, and telemetry; updated the source sketch, module docs, test docs, and plan progress.
- 2026-10-30 02:56 UTC: Snapshot REWRITE passed, generating updated semantic and raw traversal reports.
- 2026-10-30 02:57-02:59 UTC: Snapshot VERIFY passed. Inspected that the matching traversal contains the RDX COPY before the call and the changed route does not carry its previous RDX value through the replacement.
- 2026-10-30 03:00 UTC: The Mermaid validator passed and the full `ClassRecoveryTypeCapability*` filter passed in VERIFY mode. A targeted whitespace check passed.

#### Implementation details

[`semantic_type_constraints.cppm`](../services/class-recovery/src/semantic_type_constraints.cppm) now canonicalizes a non-field guard operand to its `exact_value_group` after call-route rebasing when the local occurrence's known width equals the guard operand width. This reuses the model's existing exact COPY/same-width CAST partition. The route never promotes arithmetic, extraction, extension, or unknown-width values to identity. If a call substitution resolves to a constant, the canonical constant key is retained instead of a function-local group ID. The new `scalar_guard_exact_value_group_normalization_count` is emitted as both a span attribute and a structured-log field.

[`class_recovery_type_capability_tests.cppm`](../services/class-recovery/tests/class_recovery_type_capability_tests.cppm) now makes the matching caller execute `COPY RDX, RDX` before the call. The test checks that the call actual has the same non-sentinel exact-value group as the guarded RDX entry and is the output of a real Low P-code COPY. The second caller still writes constant 8 to RDX after checking `selector == 7`; it receives no relation. The updated paired reports are [semantic](../services/class-recovery/tests/reports/semantic_model/ScalarGuardRebasesAcrossCallOnlyRelay.md) and [raw Global DFG](../services/class-recovery/tests/reports/global_dfg/interprocedural/ScalarGuardRebasesAcrossCallOnlyRelay.md). The raw report shows the matching COPY along the forward traversal and retains separate implicit-entry frontiers for backward caller slices.

Updated [`src/README.md`](../services/class-recovery/src/README.md), [`tests/README.md`](../services/class-recovery/tests/README.md), and [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). No new module or durable schema was added.

#### Problems and resolutions

- The first build failed after about 199 seconds because the new test used `operator->` on `SemanticNodeIndexTable::const_iterator`. Replaced it with explicit iterator dereferencing.
- The next focused run failed an assertion expecting a separate `exact_bits` relation for the local COPY. Inspection of the grouping implementation showed that exact COPY identity is represented by `exact_value_group`; a second relation row is not emitted for that local copy. The test now checks the authoritative group equality and confirms the call actual is the COPY output.
- A subsequent test run revealed that copying RDX into a `unique` temporary did not change the ABI register value used by the call resolver. The fixture now emits `COPY RDX, RDX`, which creates the intended new SSA version of the actual call register. REWRITE then passed.
- A PowerShell `rg` inspection command failed in under one second because its quoted pattern had an unterminated string. Reissued the searches with a simpler pattern; no files were affected.

#### Validation

- First REWRITE attempt: `build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityIntegration.RebasesScalarGuardAcrossCallOnlyRelayByExactActual --snapshot-mode=REWRITE` failed compilation in about 199 seconds (iterator syntax described above).
- Second REWRITE attempt: same command completed in 27.15 seconds; CTest failed the single focused GoogleTest in 0.17 seconds on the unjustified expectation of a local `exact_bits` relation.
- Third REWRITE attempt: same command completed in 22.62 seconds; the focused GoogleTest failed in 0.14 seconds because the temporary unique copy was not the ABI call actual.
- Final REWRITE: same command passed 2/2 registered CTest targets in 25.98 seconds; the focused GoogleTest took 0.19 seconds and CTest 0.24 seconds.
- Snapshot VERIFY: `build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityIntegration.RebasesScalarGuardAcrossCallOnlyRelayByExactActual --snapshot-mode=VERIFY` passed 2/2 CTest targets in about 147 seconds after rebuilding 197 Ninja steps; the focused GoogleTest took 0.10 seconds and CTest 0.44 seconds.
- Broader focused VERIFY: `build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapability* --snapshot-mode=VERIFY` passed 2/2 CTest targets in 2.56 seconds with no rebuild; CTest took 0.36 seconds.
- From `services/class-recovery/tests/mermaid_validation`, `node .\\validate_mermaid_reports.mjs ..\\reports\\semantic_model ..\\reports\\global_dfg\\interprocedural` parsed 958 diagrams across 204 Markdown reports successfully (26.11 seconds).
- `git diff --check` over the touched source, test, README, design plan, task log, and paired reports passed. Git emitted only its existing LF-to-CRLF conversion notices.
- No full Class Recovery suite or L11 200k/10M resource-gated run was performed in this continuation.

#### Performance and process reflection

This continuation took about 15 minutes wall clock, estimated from the 02:46-03:01 UTC interval. Source/test/docs edits and code inspection took approximately 5 minutes; the first failed compile took about 3 minutes 19 seconds; two short failing focused attempts took 49.77 seconds combined; the final REWRITE took 25.98 seconds; VERIFY consumed about 2 minutes 27 seconds; the broader filter took 2.56 seconds; and Mermaid parsing took 26.11 seconds. There were four REWRITE wrapper runs, one focused VERIFY wrapper, one broader focused VERIFY wrapper, and one Mermaid parser run. The explicit source-to-actual check added two test failures before the model's exact-value-group representation and ABI register semantics were understood. The first test iteration should have inspected those model contracts before asserting a new relation row or using a unique temporary. No parallel agents or worktree conflicts occurred.

#### Current outcome

Exact full-width local aliases can now preserve a scalar guard across exact interprocedural call bindings, with width validation and telemetry. Computed relay transformations, partial-width conversions, broader guard formulas, P5 generalization, L11, P10/P12, and the full Program Semantic Model objective remain open. No commit was created.

### Continuation update - 2026-10-30 03:02-03:46 UTC

#### Execution timeline

- 2026-10-30 03:03 UTC: Clarified that L1-L11 are the scale/compiler workload IDs in plan section 17.6, not priorities or implementation layers; recorded the exact workload names in the user-facing response.
- 2026-10-30 03:04-03:08 UTC: Advanced the semantic rule vocabulary from v44 to v45 after the same-width exact-value-group guard normalization added in the previous continuation. Updated current-rule compatibility checks and snapshot-migration tests; schema version stayed unchanged.
- 2026-10-30 03:08-03:12 UTC: Updated class-recovery module/test docs and the design-plan progress log. The first focused VERIFY confirmed snapshot migration passed and detected expected stale v44 report snapshots.
- 2026-10-30 03:12-03:28 UTC: Ran full snapshot REWRITE. The 294-case main suite found one stale mega-integration assertion: an adjusted pointer stops at its indexed local object root, so the exact local relay-to-reader boundary is complete while the caller's Ped guard remains excluded.
- 2026-10-30 03:28-03:30 UTC: Corrected the mega-test oracle to require exactly the local adjusted-relay-to-reader binding and no inherited outer guard. Focused REWRITE passed.
- 2026-10-30 03:30-03:46 UTC: Full snapshot VERIFY passed, including the complete main suite, loader identity tests, and repository Mermaid validation.

#### Implementation details

The default [`ProgramSemanticModel::rule_set_version`](../core/contracts/class_recovery.cppm) is now v45. v45 is included in the existing fragmented-memory and implicit-entry compatibility groups in [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) and [`semantic_snapshot_codec.cppm`](../services/class-recovery/src/semantic_snapshot_codec.cppm). The migration test first downgrades v45 to v44 before continuing its older-version compatibility chain. No snapshot field or row layout changed.

The full REWRITE exposed that [`class_recovery_mega_integration_tests.cppm`](../services/class-recovery/tests/class_recovery_mega_integration_tests.cppm) still expected an adjusted receiver's local route to be incomplete. The production query intentionally treats an indexed address-calculation object root as the route boundary; its route to the reader is exact locally and does not include the outer caller's guard. The test now asserts the single `psm_adjusted_object_relay -> psm_shared_object_reader` binding and verifies that the outer Ped guard context is absent. The generated mega report now describes that local-root boundary.

Updated the top-level service README, source/test README files, and [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). Standard REWRITE updated all enabled-test reports to v45. Two reports from explicitly disabled release workloads remain historical v44 artifacts: [`HundredThousandIndependentSameShapedObjectGroupsShareOneCandidate.md`](../services/class-recovery/tests/reports/semantic_model/HundredThousandIndependentSameShapedObjectGroupsShareOneCandidate.md) and [`OneMillionRepeatedSameShapeLoadsKeepDistinctProvenance.md`](../services/class-recovery/tests/reports/semantic_model/OneMillionRepeatedSameShapeLoadsKeepDistinctProvenance.md). Their fixtures contain no scalar guards, so the v45 derivation change does not alter their facts; their stored version/identity still records the actual v44 generation. The L7 fixture's prior documented run took 2,676 seconds and peaked at 14.85 GB private memory, so it was not repeated solely to rewrite its historical artifact.

#### Problems and resolutions

- The first PowerShell search command had a quoting parse error and completed in under one second; the search was reissued with single-quoted patterns.
- Focused VERIFY compiled successfully and passed the v45-to-v44 migration test. The guard test reported only that its generated reports still contained v44 metadata; the full REWRITE addressed this.
- Full REWRITE initially failed one mega-test oracle after 866.37 seconds. This was an expectation mismatch, not a model assertion or report parser error. The query correctly stopped at an indexed computed object root and returned the exact local call boundary without the outer Ped context. The test now checks that behavior directly.
- Snapshot-mode changes trigger wrapper CMake reconfiguration and a broad test target rebuild. No source compile errors occurred in the final runs.

#### Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityIntegration.RebasesScalarGuardAcrossCallOnlyRelayByExactActual:ClassRecoverySnapshotTest.RoundTripsRelationProofPremisesAndMigratesLegacyBundlesConservatively --snapshot-mode=VERIFY`: compilation succeeded; the migration test passed, and the guard test reached only the expected old-report snapshot mismatch. CTest took 0.31 seconds; the preceding broad rebuild took about 229 seconds.
- `build.bat class_recovery --test --snapshot-mode=REWRITE`: CTest ran 3 registered targets for 912.22 seconds. Loader identity passed; Mermaid validation passed (45.22 seconds); the main executable ran 294 tests, with 292 passing, one process-isolated test skipped, and the mega route-oracle assertion failing. This failed run is retained here rather than hidden.
- `build.bat class_recovery --test --gtest_filter=ProgramSemanticModelMegaIntegration.RecoversComposedObjectEvidenceAcrossWholeProgramRoutes --snapshot-mode=REWRITE`: passed 2/2 CTest targets in 24.60 seconds.
- `build.bat class_recovery --test --snapshot-mode=VERIFY`: passed 3/3 CTest targets in 766.46 seconds. The main executable ran 294 tests: 293 passed and `ClassRecoverySnapshotStore.ProcessQuotaWorker` was intentionally skipped; loader identity passed; Mermaid validation parsed every report successfully in 53.72 seconds.
- Checked generated scalar-guard report metadata: it names rule set v45, and the mega report shows the adjusted relay's local exact route without the outer Ped context. The only remaining semantic report headers naming v44 are the two disabled L6/L7 artifacts called out above.
- `git diff --check` over changed production, test, documentation, plan, and task-report files passed; Git emitted only existing LF-to-CRLF conversion notices.
- The full disabled 100k L6 and 1M-access L7 fixtures were not rerun. L6's prior full run took about 234 seconds; L7's prior full run took about 2,676 seconds. L11's 200k/10M run remains resource-gated and was not attempted here.

#### Performance and process reflection

This continuation took about 44 minutes wall-clock time, estimated from the UTC start and end points. Approximately 7 minutes went to source/test/doc edits and inspection; approximately 3 minutes to tracing the stale mega assertion and correcting its oracle; and approximately 34 minutes to wrapper builds, full REWRITE/VERIFY test execution, and waiting. The focused first build took about 229 seconds; full REWRITE CTest took 912.22 seconds; the focused mega REWRITE took 24.60 seconds; and full VERIFY CTest took 766.46 seconds. Each was run once, except the focused migration/guard VERIFY and full REWRITE/VERIFY were separate validation phases required by snapshot versioning. The broad full suite was appropriate because the rule vocabulary is serialized into model identities and generated reports. No agents, worktree conflicts, rebases, or duplicated implementation occurred. The full 1M L7 workload was deliberately not repeated because only its historical version metadata could change and its documented run cost is about 45 minutes with high memory use; that artifact remains correctly labeled with the version that produced it.

#### Current outcome

The v45 rule vocabulary, backward snapshot compatibility, current enabled-test report snapshots, and the adjusted-receiver route oracle are consistent. The full Class Recovery CTest suite passes in VERIFY. Historical v44 labels remain only in reports for disabled L6/L7 release workloads. L11, P10/P12, broader P5 constraints, and the overall PSM plan remain open. No commit was created.

### Continuation update - 2026-10-30 03:48-04:10 UTC (in progress)

#### Execution timeline

- 2026-10-30 03:48 UTC: Resumed the full PSM goal and re-read the current scale-gate evidence. L10 is closed; L11 remains an explicit opt-in gate, while P10/P12 and broader P5 work remain open in the overall plan.
- 2026-10-30 03:48 UTC: Measured live system headroom with the same Windows `GlobalMemoryStatusEx` API used by the L11 fixture: 29.94 GiB available commit, 10.70 GiB available physical memory, and a 63.82 GiB commit limit. The fixture's 24 GiB guard currently has about 5.94 GiB of commit headroom above its safety floor.
- 2026-10-30 03:50 UTC (approx.): Rebuilt the Class Recovery test executable in REWRITE mode with only the disabled L11 test selected; the wrapper's registered CTest entries passed, while the disabled GoogleTest itself was not selected by CTest.
- 2026-10-30 03:50-04:04 UTC (approx.): Directly ran the exact disabled 200,000-function / 10-million-operation fixture. It reached semantic-model construction, then its in-build 24 GiB available-commit guard canceled the build at 25,726,558,208 bytes (about 41 MiB below the floor). The direct test exited successfully with one explicit skip after 855.836 seconds; this is not a completed L11 run.
- 2026-10-30 04:05-04:10 UTC: Inspected the L11 fixture, its test-only body store, Global DFG residency configuration, the 10k density measurement, and prior high-fan-in scale data. The 10k density run used about 0.9 GB additional private bytes for one million semantic occurrences, so linear extrapolation indicates that the 20-million-occurrence L11 build needs substantially more than the roughly 5.9 GiB headroom available above the safety floor at startup.

#### Implementation details

No source changes have been made in this continuation so far. The source of truth is the L11 fixture and safety guard in [`class_recovery_stress_tests.cppm`](../services/class-recovery/tests/class_recovery_stress_tests.cppm), the invocation requirements in [`tests/README.md`](../services/class-recovery/tests/README.md), and scale gate L11 in [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). The fixture publishes graph bodies through a disk-backed store with zero resident graph-body budget, then hands detached projections into one whole-program model build. The model's one-million-occurrence 10k analog peaked about 0.9 GB above its semantic-build baseline; the L11 fixture creates 20 million operation/value occurrences and cannot be expected to fit within this machine's approximately 5.9 GiB initial headroom without reducing build-time resident duplication or obtaining more system commit. The 24 GiB safety floor was not changed. The first attempted plan-history search also requested an older task-report filename that is not present in this worktree; no file was changed.

#### Problems and resolutions

- One batched PowerShell read referenced a stale task-report filename and a nonexistent top-level `cmake` directory. Both were inspection-only path mistakes; the actual files were located through the plan and current task inventory. No repository state was affected.
- The L11 safety callback canceled semantic-model construction when available commit crossed the configured floor. The test correctly returned an explicit GoogleTest skip and retained its protection; a collector connection warning also appeared once during the run, while in-process span capture remained available. The cancellation is a resource limitation, not an assertion failure or completed scale result.

#### Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.DISABLED_TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=REWRITE`: build succeeded and CTest reported 2/2 registered entries passing; because the selected test is disabled, this wrapper run executed zero L11 GoogleTest cases.
- `build\services\class-recovery\tests\class_recovery_tests.exe --gtest_also_run_disabled_tests --gtest_filter=ClassRecoveryScale.DISABLED_TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity`: ran once for 855.836 seconds, exited 0, and explicitly skipped after the semantic-build guard observed 25,726,558,208 bytes available commit. No L11 model assertions, reload checks, or paired reports were completed.
- Read the checked-in 10k representative-density report: 10,000 functions, 500,000 operations, 1,000,000 occurrences, 490,000 relations; semantic build took 44,062 ms and peaked 899,727,360 private bytes above its baseline. Read the earlier completed sparse 200k performance report and confirmed it covers a lower-density workload, not L11.
- Current post-run process inspection showed several unrelated applications using commit, including multiple editor/browser/VM processes. No applications or machine settings were changed to manufacture more headroom. The test's 24 GiB floor remains intact.
- No code or documentation validation beyond read-only inspection has been performed in this continuation yet; L11 remains open.

#### Performance and process reflection

This continuation has used about 22 minutes wall time so far. Source and artifact investigation took approximately 6 minutes; the wrapper rebuild and filtered CTest took about 3 minutes (estimated from command start/end); the direct L11 attempt ran for exactly 855.836 seconds; remaining process and report inspection took about 3 minutes. The direct test was run once. The wrapper's zero-case CTest pass was not treated as L11 validation. One read-only PowerShell memory-type probe failed in under one second because its optional Visual Basic type was unavailable; the process inventory command still completed, and no system state was changed. No agents, worktree conflicts, or duplicated work occurred. A useful next step is to instrument and bound the semantic build's transient identity/projection allocations before another dense-scale attempt; blindly repeating the same workload with similar initial headroom is unlikely to reach completion.

#### Current outcome

L11 reached semantic-model construction but did not finish: the safety guard canceled it at the configured 24 GiB floor. Current scale evidence suggests that the model's dense occurrence and relation construction needs materially more headroom than this machine had, so the next attempt should follow a concrete reduction of transient resident duplication or a verified increase in available commit. The plan remains active; no completion claim is made.

### Continuation update - 2026-10-30 04:12 UTC (in progress)

#### Task statement

Continue the active Program Semantic Model implementation. Use current repository and plan state, preserve the complete scope, and choose a concrete uncovered P5/P2/P10/P11 requirement for implementation and focused validation. Do not weaken the 24 GiB L11 safety floor or change host memory configuration.

#### Execution timeline

- 2026-10-30 04:12 UTC: Re-read the remaining P5 acceptance items and current exact interprocedural scalar-guard implementation. The implementation explicitly refuses computed scalar relays; current integration coverage checks unchanged full-width COPY and changed-constant actuals, but not a partial-value extraction followed by zero-extension.

#### Implementation details

No code changes have been made yet in this continuation. The candidate regression belongs beside `RebasesScalarGuardAcrossCallOnlyRelayByExactActual` in [`class_recovery_type_capability_tests.cppm`](../services/class-recovery/tests/class_recovery_type_capability_tests.cppm): preserve the same caller guard and object-field route, then pass a `SUBPIECE`/`INT_ZEXT` selector to the call-only relay. The model must not treat this computed actual as the guarded input's exact alias; its field evidence remains visible and its unsupported guarded type relation must retain an explicit frontier.

#### Problems and resolutions

None yet. The current implementation's comment identifies arithmetic, extraction, and other computed dependencies as unsupported for exact-value normalization. The test will verify the partial/extract case conservatively before any production behavior is changed.

#### Validation

No build or test command has run in this continuation yet. The latest full Class Recovery VERIFY remains the evidence for the prior state, not for this new regression.

#### Performance and process reflection

This continuation has taken approximately two minutes so far, mostly from reading the current plan, semantic guard normalization, and existing test fixture. No build time has been spent. No agents or worktree conflicts are involved.

#### Final outcome

In progress. The exact-width COPY route remains covered; the partial extraction/zero-extension boundary is selected for the next focused P5 regression. The overall Program Semantic Model goal remains active.

### Continuation update - 2026-10-30 04:12-04:27 UTC (in progress)

#### Execution timeline

- 2026-10-30 04:12 UTC: Revalidated the worktree, current task report, P5 test, and latest L11 evidence before continuing. The worktree is still the existing `re/global-isolated-dfg` branch with a large mixed staged/unstaged change set; no commit or reset was attempted.
- 2026-10-30 04:13-04:16 UTC: Extended the scalar-guard call-only relay fixture with a third caller that extracts byte one of a full-width exact copy of RDX using `SUBPIECE`, zero-extends it back to 32 bits using `INT_ZEXT`, and passes that computed result through the same relay. Since the checked selector is `7`, byte one is known to be zero on the guarded route, so the transformed actual must not satisfy the reader's `selector == 7` guard. Added model assertions for call binding, exact-value-group separation, canonical operations, field projection, and absence of a false guard-derived MAY type relation. Added the caller to the paired report input and traversal roots, then updated the test README.
- 2026-10-30 04:16 UTC: The first focused REWRITE build compiled and linked, but the new test failed in 37 ms because the fixture's original selector entry had no exact-value group when it had no exact COPY operation. Corrected the fixture to make a full-width local COPY before the extraction, so the test now compares a real exact alias group against the computed extraction/extension output.
- 2026-10-30 04:18 UTC (approx.): The initial computed route using byte zero passed, but review showed that `selector == 7` makes that extracted value equal to 7, so an absent relation would encode an unsupported false negative. Changed the fixture to extract byte one instead; under `selector == 7`, the actual is zero and cannot satisfy the reader's equality guard.
- 2026-10-30 04:20-04:26 UTC: Regenerated paired reports in REWRITE mode, reran focused snapshot VERIFY after the final fixture change, checked the source report's explicit `SUBPIECE` byte offset and `INT_ZEXT`, reran the repository Mermaid validator, and ran `git diff --check`.

#### Implementation details

The existing positive full-width COPY path and stale constant-replacement path remain intact. The new caller is deliberately guarded by `selector == 7` before extracting byte one; this makes the intended value of the computed actual zero, which cannot satisfy the reader's `selector == 7` guard. The fixture therefore tests the negative range-conversion case without expecting a false MAY relation, while ensuring the exact-value index does not collapse `SUBPIECE`/`INT_ZEXT` into an alias. The generated report includes the route and its canonical transformation nodes. Changes are in [`class_recovery_type_capability_tests.cppm`](../services/class-recovery/tests/class_recovery_type_capability_tests.cppm) and [`tests/README.md`](../services/class-recovery/tests/README.md).

#### Problems and resolutions

- The first combined patch did not apply because its final report-string context had drifted. No files were changed by that attempt. The change was split into smaller exact-context patches, which applied successfully.
- The first focused test exposed an invalid assertion assumption rather than a production defect: unaliased local-entry values are not guaranteed to have an exact-value-group ID. The fixture now creates an explicit full-width COPY, asserts that the input and copy share a real group, then checks that SUBPIECE/INT_ZEXT does not join it.

#### Validation

`build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityIntegration.RebasesScalarGuardAcrossCallOnlyRelayByExactActual --snapshot-mode=REWRITE` was run three times. The first run took 16.542 seconds, compiled and linked, but failed the invalid exact-group assumption described above. The second run took 14.342 seconds and passed 2/2 CTest entries for the byte-zero draft. The final run with byte-one extraction took about 120 seconds because the wrapper reconfigured CMake and rebuilt the test target; both entries passed and it regenerated the final paired reports. The same focused command in VERIFY mode was run twice after report generation. The first run took about 96 seconds; the final run took about 99 seconds; each reconfigured CMake, rebuilt the test target, and passed both registered CTest entries (2/2; selected test body 0.10 seconds).

The first Mermaid command used a stale script path and failed in 0.135 seconds with `MODULE_NOT_FOUND`; no reports were read or changed by that attempt. The corrected command, run from `services/class-recovery/tests/mermaid_validation`, was run twice: `node .\validate_mermaid_reports.mjs ..\..\..\..\build\test-reports\class_recovery ..\reports ..\..\..\global_dfg\tests\reports ..\..\..\global_dfg\tests\simple_class_recovery\reports`. It parsed 5,850 diagrams across 821 Markdown reports both times (29.853 seconds for the draft and 21.525 seconds for the final report set). `git diff --check -- services/class-recovery/tests/class_recovery_type_capability_tests.cppm services/class-recovery/tests/README.md services/class-recovery/tests/reports/semantic_model/ScalarGuardRebasesAcrossCallOnlyRelay.md services/class-recovery/tests/reports/global_dfg/interprocedural/ScalarGuardRebasesAcrossCallOnlyRelay.md tasks/2026-10-28_21-26-51_psm_next_semantic_gap.md` passed after both edits; Git emitted only LF-to-CRLF conversion notices. Manual report inspection confirmed the final computed caller's Low P-code table shows `SUBPIECE(..., const:0x1:4)` followed by `INT_ZEXT`, and its traversal reaches the relay call while preserving the original byte-extraction nodes. The backward selector slice retains that route and marks the implicit-entry boundary partial. The semantic report records the computed caller's unresolved guard frontier alongside the exact route's accepted MAY relation.

#### Performance and process reflection

This continuation took about 15 minutes wall-clock time (04:12-04:27 UTC). Approximately seven minutes went to source/report inspection, fixture editing, and report review; focused REWRITE runs took 16.542, 14.342, and about 120 seconds; focused VERIFY runs took about 96 and 99 seconds; the Mermaid validator took 29.853 and 21.525 seconds; and diff checks completed in under one second each. REWRITE ran three times because the first assertion assumption was corrected, then the byte-zero fixture was revised to byte one after semantic review. VERIFY and Mermaid validation each ran twice to cover both draft and final report content. The full test suite and L11 were not repeated: this change is one focused P5 regression and paired reports, while L11 remains resource-gated. One multi-hunk patch was rejected immediately and replaced by smaller exact-context patches; one Mermaid invocation used the wrong working directory and was corrected. No parallel agents, worktree conflicts, rebases, or duplicated implementation occurred. A faster next iteration would avoid repeated whole-target rebuilds when switching snapshot modes, if that can be done without bypassing the project build wrapper.

#### Final outcome

The exact COPY caller, stale constant caller, and computed SUBPIECE/INT_ZEXT caller now have assertions and paired reports. The computed route extracts byte one, which is zero when the guarded selector equals 7, so it correctly receives no MAY type constraint; its DFG route remains visible and the unresolved frontier is explicit. Focused snapshot REWRITE/VERIFY, paired report inspection, Mermaid parsing, and diff checks pass. No production algorithm changed in this continuation. P5 as a whole, L11, P10/P12, and the complete PSM objective remain active.

### Continuation update - 2026-10-30 04:30-04:56 UTC

#### Execution timeline

- 2026-10-30 04:30 UTC: Revalidated the active `re/global-isolated-dfg` worktree, the current PSM design, existing continuation report, and the `FunctionWorkGraphProjection` staging path. The worktree contains a large mixed staged/unstaged implementation and report set, so no broad staging, reset, or commit was attempted.
- 2026-10-30 04:31-04:39 UTC (approx.): Traced operation and nested P-code input storage from the public Global DFG graph through detached projection consumers. Confirmed `GlobalDfgValue.inputs` is not a duplicate of ordinary operation inputs; it carries value-composition/PHI data and must remain separate.
- 2026-10-30 04:39-04:45 UTC (approx.): Replaced per-operation owned input vectors in the detached projection with compact rows and projection-owned flat arenas, then generalized the dependent value-flow transfer helper to accept the compact row type. Added row-size, arena-capacity, and avoided-allocation telemetry and test assertions.
- 2026-10-30 04:45-04:55 UTC (approx.): Corrected three compile/test wiring errors, passed focused snapshot REWRITE and VERIFY, then passed the complete Class Recovery CTest suite in VERIFY mode.
- 2026-10-30 04:56 UTC: Rechecked the L1-L11 table and status after the user asked what those identifiers mean. They are scale/compiler workload lanes from plan section 17.6, not priority levels or analysis phases; L11 is the only one of the eleven without completion evidence.

#### Implementation details

`FunctionWorkGraphProjection` in [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) now stores compact `FunctionWorkOperation` rows with spans into two projection-owned contiguous arenas: ordered SSA input IDs and retained nonredundant P-code input storage. Arena sizes are checked and reserved before spans are bound; the projection is noncopyable and nonmovable so those spans cannot be invalidated by owner relocation. Exact SSA-backed P-code input elision remains unchanged. Value-level composition inputs remain separate because they represent PHI/register-composition semantics rather than duplicated operation operands. The estimator, release accounting, and telemetry include the compact row and arena payloads. `semantic_packed_value_flow.cppm` accepts the compact operation row through a deduced reference type.

The dense 10k fixture verifies 500,000 flattened SSA input IDs in a 4,000,000-byte arena, 500,000 avoided per-operation input-vector allocations, and 8,000,000 fewer fixed row bytes. The sampled semantic-build private-memory delta was 865,562,624 bytes versus 853,647,360 in the preceding sample. The change demonstrates fewer projected allocations and smaller row payload but does not demonstrate lower peak memory. It does not close L11.

The `L1`-`L11` labels referenced in this report are the workload rows in plan section 17.6, “Scale and compiler lanes.” They name release/nightly scale/compiler workloads, not priority scores or semantic-analysis stages. The cases are: L1 10k relay depth; L2 100k callsite fan-in to one polymorphic helper; L3 10k virtual targets; L4 5k callers with three known targets and an unknown residual; L5 a 2k-function recursive SCC with convergence and seed retraction; L6 100k independent same-shaped types; L7 one million repeated accesses with compact provenance; L8 pointer depth/cycles under a path budget; L9 guard-alternative interning and widening; L10 hot-callsite mutation reusing unchanged graphs; L11 representative-density residency and query/reload at 200k functions. Current plan evidence closes L1-L10; L11 remains open because the 200k representative-density workload has not completed.

#### Problems and resolutions

- The first generic helper still required `GlobalDfgOperation`, and the first test assertion landed in a scope that represented a different fixture. Both were corrected by generalizing the helper and locating each assertion beside the fixture whose telemetry it checks.
- The detached input arenas reduce allocation count and row payload, but the sampled process-level private-memory delta was slightly higher than the preceding sample. No peak-memory reduction is claimed from this evidence.

#### Validation

Validation attempts and results:

- `build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=REWRITE` first failed after about 19.9 seconds because `append_pcode_fingerprint` accepted only the public operation type. After generalizing that helper, a second attempt failed after about 14.8 seconds because the packed value-flow transfer lambda still required `GlobalDfgOperation`. Both compile-time issues were fixed.
- The next attempt compiled the service but failed test compilation because an expected operation-count assertion had been inserted into a different 200k fixture scope. The assertion was corrected to use that fixture's own telemetry; the density fixture received its own exact row-count assertions.
- Focused snapshot REWRITE then passed 2/2 registered CTest entries; the selected density test took 61.80 seconds.
- Focused snapshot VERIFY passed 2/2 entries. CMake reconfiguration and dependent-target rebuild took about 2 minutes 30 seconds; the selected density test took 51.14 seconds.
- `build.bat class_recovery --test --snapshot-mode=VERIFY` passed all 3/3 CTest entries: the main Class Recovery suite in 558.70 seconds, loader identity in 0.27 seconds, and Mermaid validation in 36.97 seconds; CTest total was 595.70 seconds. The main suite's exact GoogleTest pass/skip count is available in `build/Testing/Temporary/LastTest.log`; no L11 case was run as part of this enabled suite.
- `git diff --check` passed after the source and documentation edits, with only expected line-ending notices. The full CTest run included repository Mermaid report validation.

#### Performance and process reflection

This continuation took approximately 26 minutes wall-clock. About nine minutes went to source/data-flow inspection and implementation; three compile/test failures consumed about two minutes of direct command time plus diagnosis; focused REWRITE took 61.80 seconds; focused VERIFY plus reconfigure/rebuild took about 3 minutes 21 seconds; and full CTest VERIFY took 595.70 seconds. The module wrapper's CMake graph rebuild added substantial setup time, so future iterations should use a direct already-built focused test executable for assertion-only adjustments when snapshot generation is not needed. The implementation avoided 500,000 operation-input allocations in the 10k density fixture, but its sampled private-memory delta was about 11.9 MB higher than the prior sample, so this was not an L11 memory win. No agents or worktree conflicts were involved.

#### Final outcome

The detached operation-input projection now uses compact span-backed rows and contiguous arenas, with focused telemetry assertions and passing focused and full CTest VERIFY evidence. The measured sample establishes fewer allocations and reduced fixed row payload but not a lower peak-memory result. L1-L10 are complete according to the scale-lane evidence; L11 is still open, as are other PSM requirements such as broader P5/P10/P12 obligations. The full Program Semantic Model objective remains active and incomplete.

### Continuation update - 2026-10-30 04:59 UTC (completed)

#### Task statement

Continue the complete Program Semantic Model implementation from the current worktree. Preserve the full design and stress-fixture scope, inspect current evidence, and make a concrete source/test improvement toward an uncovered requirement. Do not claim completion from narrow validation.

#### Execution timeline

- 2026-10-30 04:58 UTC: Rechecked the existing mixed staged/unstaged worktree and PSM report before selecting the next implementation slice. The primary scale gate L11 and broader P4/P5/P10/P12 requirements remain open.
- 2026-10-30 04:59 UTC: Reviewed detached graph projection consumers and selected copied SSA value rows as a high-volume representation gap. Confirmed Class Recovery consumes forward value inputs and PHI edge associations but does not consume Global DFG reverse `uses` rows.
- 2026-10-30: Replaced detached `GlobalDfgValue` copies with compact `FunctionWorkValue` rows and two graph-owned flat arenas for input IDs and PHI incoming-edge IDs. Generalized graph-value index/find helpers and packed-flow/type-constraint consumers to use the graph's row type. Added exact source/projected row-width and arena telemetry, density-test checks, and a PHI regression for nonempty spans.
- 2026-10-30: Updated the class-recovery module/service/test documentation and design-plan evidence with the 288-to-248-byte row measurement and its limitations.
- 2026-10-30 05:08 UTC: Started the full Class Recovery VERIFY command after focused verification had passed.
- 2026-10-30 05:17 UTC: Full VERIFY completed successfully: all three CTest entries passed in 538.33 seconds. Focused `git diff --check` and staged diff checks both returned zero for the changed source, test, and documentation paths.

#### Implementation details

`FunctionWorkGraphProjection::values` now stores `FunctionWorkValue`, a compact immutable projection of the public value facts. It retains canonical IDs, value kind, storage, defining operation, constant, ordered source IDs, register-composition metadata, PHI incoming-edge IDs, callsite, and persistence. The projection intentionally omits reverse `uses`; consumers derive def-use relationships from operation inputs. `value_input_ids` and `value_phi_incoming_edge_ids` own contiguous payload, and row spans are assigned after full reservation. The projection is noncopyable/nonmovable, keeping those spans stable. Generic graph-value indexing and lookup let the same semantic consumers operate on public and detached row types.

Handoff spans/logs expose source and projected row widths, fixed bytes reduced, flattened input/PHI edge counts, avoided per-value vectors, and arena capacities. The 10,000-function density artifact records 288-byte source rows, 248-byte compact rows, and 20,000,000 fewer fixed row bytes across 500,000 values. This fixture has no PHI/value-input payload; `ClassRecoveryStress.PhiEdgeAlternativesDoNotMergeObjects` separately checks nonempty input and incoming-edge spans. Fixed row savings do not include arena payload, allocator bookkeeping, or other build stages and did not prove a matching RSS reduction.

#### Problems and resolutions

The first compile after changing the value row type found remaining hardcoded `GlobalDfgValue` member projections in semantic type-constraint and packed-value-flow helpers. Replaced them with the graph's inferred row type and a generic ID projection; the focused PHI and density tests then compiled and passed. No runtime or snapshot semantic mismatch was found in the full VERIFY run. A repository-wide `git diff --check` reports trailing blank lines at EOF in previously changed integration-report files and line-ending notices; targeted unstaged and staged checks for this continuation's source, test, and documentation paths both pass. Those unrelated report files were not modified in this continuation.

#### Validation

Commands and results for this continuation:

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.PhiEdgeAlternativesDoNotMergeObjects --snapshot-mode=VERIFY`: the first compile attempt failed on the hardcoded public value-row type; after the generic helper fix, the focused build completed and both registered CTest entries passed. The selected GoogleTest case took about 0.10 seconds; dependent compilation took about 126.6 seconds.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=VERIFY`: passed both registered CTest entries; the selected density case took 49.96 seconds and the command completed in about 49.98 seconds. The generated build artifact reports 10,000 functions, 500,000 operations, 1,000,000 semantic occurrences, 490,000 relations, 34,577 ms semantic-build duration, 861,413,376-byte private-memory delta, and 797,286,400-byte working-set delta. It reports 500,000 flattened operation-input IDs / 4,000,000 arena bytes and 20,000,000 fixed value-row bytes saved. These are machine-specific samples.
- `.\build.bat class_recovery --test --snapshot-mode=VERIFY`: passed all 3/3 CTest entries. The Class Recovery executable ran 294 tests: 293 passed and ClassRecoverySnapshotStore.ProcessQuotaWorker was skipped; it also reported three disabled tests. Loader identity passed all 7 tests. Timings were 516.19 seconds for the main suite, 0.27 seconds for loader identity, and 22.10 seconds for Mermaid validation; total CTest time was 538.33 seconds. The enabled full suite does not run the opt-in disabled L11 200,000-function/10-million-operation fixture.
- `git diff --check -- <changed source/test/documentation paths>` and `git diff --cached --check -- <same paths>`: both exited 0. A broader unstaged check also reports trailing blank lines in earlier integration reports and CRLF conversion notices; these are outside this continuation's files.

#### Performance and process reflection

The continuation took about 20 minutes wall-clock, from 04:58 to 05:18 UTC. Source/data-flow inspection and implementation took roughly 3 minutes; the generic-row compile repair and focused PHI verification took about 2 minutes; density VERIFY took about 50 seconds; full CTest VERIFY took 538.33 seconds, mostly in the main stress suite. Time spent waiting for test execution dominated this continuation. No agent or worktree conflicts occurred. Full CTest was run once after the focused checks rather than repeatedly; the narrow tests were used first for faster feedback. The measured fixed-row saving is concrete, but the 10k private and working-set deltas remain large and machine-dependent, so this change is not presented as closing the whole-build RAM gate.

#### Final outcome

Compact detached SSA value rows are implemented, documented, and covered by both a populated-PHI preservation regression and a 10k density measurement. Focused VERIFY, full Class Recovery VERIFY, and report Mermaid validation all pass. The 288-to-248-byte row reduction saves 20 MB of fixed row payload in the 500k-value fixture; the full-build memory and L11 200k/10M gates remain open, as do broader P2/P4/P5/P10/P12 plan items. The overall Program Semantic Model goal remains active and incomplete.
### Continuation update - 2026-10-30 05:20 to 05:39 UTC

#### Task statement

Continue the complete Program Semantic Model implementation from the current worktree. Inspect the current design and stress-fixture plans, choose a concrete uncovered requirement, implement the source and test changes needed to advance that requirement, and validate them at an appropriate scope. Preserve the full class-recovery objective and do not infer overall completion from a focused result.

#### Execution timeline

- 2026-10-30 05:20 UTC: Began a fresh evidence review after the compact detached SSA value-row change passed the full enabled Class Recovery VERIFY suite. The current worktree remains mixed staged/unstaged; no cleanup, broad staging, or commit is planned as part of this continuation.
- 2026-10-30 05:21 UTC: Re-read the P2/P4/P10/P11/P12 milestone and fixture checklists. Selected compact operation instruction-address projection as the next scale improvement. The current host reports 23.90 GiB available commit, below L11's unchanged 24 GiB startup floor, so the 200k/10M test would resource-skip and is not rerun in this continuation.
- 2026-10-30 05:24 UTC: Answered the user's L1-L11 clarification from plan section 17.6: these are named scale/compiler workload cases, not priorities or analysis phases. L10 has completion evidence; L11 remains open.
- 2026-10-30 05:30 UTC: The first focused 10k-density VERIFY passed 2/2 CTest entries and produced the updated row-size artifact. Added an explicit projection-time check for the shared instruction-space invariant, then reran VERIFY against the final code.
- 2026-10-30 05:33 UTC: Focused VERIFY passed 2/2 CTest entries after the invariant check; selected density case duration was 48.89 seconds. Updated the design plan and module/service/test documentation with the measured row widths and limitations.
- 2026-10-30 05:39 UTC: After clarifying that the saved bytes are the repeated address-space objects embedded in rows, rebuilt the generated performance artifact with the precise label. Final VERIFY passed 2/2 CTest entries; focused staged and unstaged `git diff --check` also passed.

#### Implementation details

Selected a P2/P10 whole-build residency reduction: each detached operation copied a full `Address` even though the Global DFG builder selects only instructions from the function entry address space. `FunctionWorkOperation` now retains the exact 64-bit instruction offset and reconstructs `Address{function.entry.space, offset}` for operation identity and content fingerprints. Projection rejects a source graph if an operation violates the shared-space invariant. Handoff OTel attributes/log fields expose source/projected row widths, the avoided repeated address payload, and the reconstruction strategy. Density and 200k high-fan-in tests assert exact byte accounting; the density fixture also queries operation/value views and reloads their source nodes after releasing graph handles.

The generated 10k performance artifact reports 288-byte source operation rows and 240-byte compact rows: 24,000,000 fewer fixed row bytes for 500,000 operations, including 16,000,000 bytes from repeated address-space objects embedded in each row. The fixture still retains its 4,000,000-byte flattened SSA input arena. The latest sampled semantic-build private and working-set deltas were 822,181,888 and 769,605,632 bytes; these are machine-dependent phase samples and do not demonstrate a whole-build RSS reduction. Updated [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm), the Class Recovery service/module/test READMEs, and the PSM design-plan evidence accordingly.

#### Problems and resolutions

The first `Get-Date -AsUTC` timestamp command failed because this PowerShell version does not support that parameter; the UTC clock tool supplied the timestamp. A broad `rg` command also passed a wildcard path that PowerShell did not expand as intended; a focused read of the generated performance artifact succeeded. One documentation patch used an incomplete source path and was rejected without modification; the corrected patch applied. No code/test failures occurred. The projection-time address-space assertion was added after the first successful VERIFY, so VERIFY was rerun; a third run updated the generated artifact after its table label was clarified.

#### Validation

Commands and results:

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=VERIFY` first passed 2/2 CTest entries before the explicit address-space assertion was added. The selected test took 49.33 seconds, CTest total was 49.70 seconds, and the command session took about 140 seconds including dependent module rebuild.
- The same focused VERIFY command passed again after the invariant check: 2/2 CTest entries; selected test 48.89 seconds; CTest total 48.91 seconds; command session about 165 seconds including dependent rebuild. No snapshots were rewritten.
- A third focused VERIFY run rebuilt the clarified performance-report labels: 2/2 CTest entries; selected test 49.64 seconds; CTest total 49.67 seconds; command session about 196 seconds including dependent rebuild. No snapshots were rewritten.
- [`TenThousandFunctionInventoryRepresentativeDensity.performance.md`](../build/test-reports/class_recovery/performance/TenThousandFunctionInventoryRepresentativeDensity.performance.md) records 500,000 operations, 288-byte source rows, 240-byte compact rows, 24,000,000 fixed row bytes reduced, 16,000,000 repeated address-space object bytes avoided, and the phase memory samples cited above.
- `git diff --check -- <continuation files>` and `git diff --cached --check -- <continuation files>` both exited 0; Git emitted expected LF-to-CRLF notices only.
- Full Class Recovery VERIFY is not rerun for this continuation; it passed in the immediately preceding continuation before the compact-address change. The focused density test exercises the new representation, durable operation/value source reload, and semantic node-view parity. L11 was not retried because the host had 23.90 GiB available commit at the start, below its 24 GiB safety floor.

#### Performance and process reflection

Elapsed wall-clock time was about 19 minutes, from 05:20 to 05:39 UTC. Investigation and source/documentation edits took roughly 6 minutes. Three focused VERIFY wrapper runs consumed about 140, 165, and 196 seconds including dependent-target rebuild; each selected test ran for about 49–50 seconds. The second run was necessary after adding the invariant check. The third run only refreshed a generated table label and was avoidable: the repeated CMake module scan/rebuild dominated the ~50-second test, so report wording should have been settled before the final verification pass. Time sampling was based on command-runner yield intervals and CTest's exact durations. The full suite was not repeated because the previous continuation had already run it and this narrowly targeted row-layout change has a dedicated density/reload regression. No agents, worktree conflicts, rebases, or duplicated parallel edits occurred. The timestamp/search retries and rejected patch together cost under a minute. A faster future loop could invoke the existing focused test binary after CMake dependencies are up to date, avoiding the wrapper's module-scan/rebuild overhead.

#### Final outcome

Compact detached operation addresses are implemented, documented, and verified in the 10k representative-density fixture. The final 500k-operation sample reduces fixed row payload by 24 MB while preserving operation identity and node-view answers across cold source reload; the performance artifact now identifies the address-space object bytes precisely. This does not establish a whole-build memory reduction and does not close L11, broader P2/P10 residency work, or the overall Program Semantic Model objective, which remains active.

### Continuation update - 2026-10-30 05:40 UTC (in progress)

#### Task statement

Continue the active full Program Semantic Model implementation in the isolated worktree. Re-read the current plan and implementation state, choose an open requirement that moves toward the complete service rather than merely extending prior scale counters, implement the necessary code and tests, and validate the result. Keep L11 and the broader P2/P10 requirements open until their full evidence exists.

#### Execution timeline

- 2026-10-30 05:40 UTC: Verified the active checkout is `C:\RE\wt\global-isolated-dfg\re`, not the separate main checkout. The worktree has extensive mixed staged/unstaged changes; no reset, broad staging, or commit is authorized.
- 2026-10-30 05:43 UTC: Re-read the open P2 whole-build-residency and P10 authoritative fact-table requirements. Selected the detached memory-access predecessor adjacency as the next target: replace one owning `may_reach_accesses` vector per projected row with immutable spans into a projection-owned arena, preserving every predecessor ID and order.
- 2026-10-30 05:45 UTC: Added compact memory-access rows and projection-owned predecessor arena accounting, then extended routine L7 source-chain and OTel handoff assertions. The first focused VERIFY passed before a test-oracle review found that the performance report would show zero memory-row metrics for the disabled million-access run.
- 2026-10-30 05:47 UTC: Moved the handoff metric extraction/assertions to the common L7 path so routine and million-access runs both record real values. Updated the service, source-module, test, and design-plan documentation.
- 2026-10-30 05:49 UTC: Reran the focused VERIFY after the final test change. The selected GoogleTest case passed; targeted staged and unstaged `git diff --check` passed.

#### Implementation Details

`FunctionWorkGraphProjection::memory_accesses` now uses compact `FunctionWorkMemoryAccess` rows. Each row preserves every scalar and storage fact while its ordered `may_reach_accesses` span points into `FunctionWorkGraphProjection::memory_access_predecessor_ids`. Projection first sums the source predecessor payload with overflow checks, reserves the flat arena, copies each row's sequence, and only then creates the borrowed spans. The projection is already noncopyable/nonmovable, keeping the spans tied to their owner. Generic memory-access indexing and inferred-row consumers allow the existing algorithms to accept both the public source rows and compact detached rows.

The `class_recovery.compact_graph_handoff` span and structured log now report total accesses, flattened predecessor IDs, nonempty per-row predecessor vectors avoided in the detached duplicate, public/projected row sizes, fixed row bytes reduced, arena capacity, and storage strategy. Payload estimation and the memory-access release accounting also include the compact row type and flat arena capacity.

The routine L7 fixture now checks all 100 source graphs: each has ten memory accesses, the first has no predecessor, and every later access links to the immediately previous ID in order. Captured handoff assertions verify 1,000 access rows, 900 predecessor IDs, 900 avoided detached vector allocations, the row-size equation, minimum arena payload, and the selected storage strategy. The generated performance artifact records 200-byte source rows, 192-byte detached rows, 8,000 fixed row bytes reduced, and 7,200 arena bytes. Including only row and predecessor-ID payload, this nets 800 fewer bytes before allocator bookkeeping; the source graph still owns its original vectors during projection, so no whole-process RSS reduction is claimed. The same metric extraction also runs for the disabled one-million-access L7 case if that resource-intensive test is explicitly invoked.

#### Problems and Resolutions

The first documentation patch for the source-module README used stale line context and was rejected without modifying the file; a narrower patch against the current paragraph applied successfully. The initial test implementation extracted memory handoff metrics only inside the routine 1,000-access branch, which would have emitted zero measurements in the million-access report. This was caught before finalization; metric collection and core equations now run for both L7 scales, while the routine case retains its separate type-slot-index assertions. The first implementation VERIFY passed, but the final VERIFY was rerun after this test-oracle correction.

#### Validation

The final validation command was `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.OneThousandRepeatedSameShapeLoadsKeepDistinctProvenance --snapshot-mode=VERIFY`. It rebuilt the changed test module and passed both selected CTest entries. `LastTest.log` confirms that `class_recovery_tests` ran exactly one GoogleTest case, `ClassRecoveryScale.OneThousandRepeatedSameShapeLoadsKeepDistinctProvenance`, which passed in 1.534 seconds. The companion loader-identity executable ran zero cases because the same GoogleTest filter does not match it; CTest reports that filtered empty executable as passed. Total CTest time was 1.61 seconds and the incremental wrapper completed in about 34 seconds. The earlier implementation VERIFY also passed 2/2 CTest entries, with the selected test at 1.65 seconds; it was superseded by the final run after moving the assertions.

The generated [`OneThousandRepeatedSameShapeLoadsKeepDistinctProvenance.performance.md`](../build/test-reports/class_recovery/performance/OneThousandRepeatedSameShapeLoadsKeepDistinctProvenance.performance.md) confirms 1,000 memory accesses, 900 predecessor IDs, 900 detached per-access vector allocations avoided, 200-byte source rows, 192-byte projected rows, 8,000 fixed row bytes reduced, and 7,200 bytes of predecessor arena capacity. The final run's sampled semantic-build duration was 1,346 ms; process counters are reported as machine-specific measurements only.

`git diff --check -- <six changed source/test/docs paths>` and `git diff --cached --check -- <same paths>` both exited 0. Git emitted expected LF-to-CRLF notices. The full Class Recovery suite and standalone Mermaid report validator were not rerun: this continuation changes only the internal detached memory-access row representation and its focused L7 assertions/report metrics, with no renderer or report schema change. A prior full suite predates this change and is not presented as validation of it.

#### Performance and Process Reflection

Elapsed wall-clock time was about 9 minutes 43 seconds, from 05:40 to 05:49 UTC. Inspection, implementation, and documentation took roughly 6 minutes; the first focused build/VERIFY took about 119 seconds and the final incremental build/VERIFY about 34 seconds. The selected test took 1.65 seconds on the first run and 1.534 seconds on the final run; final CTest total was 1.61 seconds. The second run was necessary after moving assertions so the one-million report path could not silently print zero memory metrics. The full suite was intentionally not repeated because no algorithmic/report-rendering behavior changed and the focused test checks source chain order, handoff bytes, OTel fields, semantic model invariants, and generated performance output. The CTest loader executable is an empty result under the filter; only the selected Class Recovery test provides implementation evidence. No agents, worktree conflicts, rebases, or parallel duplication occurred. The stale-context documentation patch cost one short retry. A future full L7 release run remains expensive and resource-gated; the routine analogue gives fast regression feedback without claiming that it closes the million-access gate.

#### Final Outcome

Detached memory-access predecessor adjacency is compacted, instrumented, documented, and covered by the routine L7 repeated-LOAD integration stress test. Final focused VERIFY and targeted staged/unstaged whitespace checks passed. This change does not establish process-RSS improvement, does not validate the disabled one-million access tier during this turn, and does not close L11 or the broader P2/P10 requirements. The full Program Semantic Model objective remains active.

### Continuation update - 2026-10-30 05:50 UTC (in progress)

#### Task statement

Continue the complete Program Semantic Model implementation in the isolated worktree. Revalidate the prior continuation's files and report, correct any newly discovered documentation issue, select another unresolved plan requirement, and make focused implementation and test progress without narrowing the overall objective.

#### Execution timeline

- 2026-10-30 05:50 UTC: Reconfirmed the active worktree and inspected the prior continuation report and latest PSM plan entries. The plan's new focused-build command contains a control character where the `build.bat` path was intended.
- 2026-10-30 05:51 UTC: Replaced the plan's backspace with the intended path separator and scanned the plan/report/service README files; no control characters remain. The remaining plan identifies P2 whole-build residency, P10 bounded page residency, P11 mandatory mega coverage, and P12/L11 release workloads as open.
- 2026-10-30 05:52 UTC: System available commit measured 27.20 GiB, above the existing 24 GiB L11 safety floor. Started the opt-in 200,000-function/10-million-operation density test in snapshot VERIFY; the same CTest session remains live.
- 2026-10-30 05:56 UTC: Confirmed the test process is active and system available commit is still 26.85 GiB. CTest captures test output until process completion; no result is available yet.
- 2026-10-30 05:57 UTC: The L11 run failed after 335.41 seconds during graph publication when the append-only body-store write failed. It did not hit the 24 GiB memory guard. Disk inspection showed 3.47 GB free; the routine 10k density artifact records 226,226,674 spool bytes for 10,000 functions, implying about 4.52 GB for 200,000 and strongly suggesting volume exhaustion.
- 2026-10-30 06:00 UTC: Added test-only zlib compression with raw fallback for records that would expand, exact decoded-byte reconstruction, compressed/original byte counters, and a repetitive-record round-trip test. The targeted body-store VERIFY passed.
- 2026-10-30 06:02 UTC: The 10k representative-density VERIFY passed and cold-reloaded its source nodes. Its body spool fell from 226,226,674 to 14,027,982 bytes (16.1x); system headroom measured 27.28 GiB available commit and 3.48 GB free disk after cleanup.
- 2026-10-30 06:04 UTC: Tightened the stress spool's stored-size validation and clarified that its encoded-byte metric is logical pre-compression input. Documented exact lossless compression/raw-fallback behavior in the test README. Fixed the two validation-command lines below after noticing their display-only leading spaces.

#### Implementation Details

The plan entry is repaired and all touched plan/report/service README files pass the control-character scan. The test-only append-only body spool now compresses canonical input records with zlib `Z_BEST_SPEED` when the compressed payload is smaller, otherwise stores the original bytes. Each in-memory record range tracks stored/original sizes and whether compression was used; reads decompress and validate the exact original byte count before returning the canonical record. Reusable compression scratch avoids a heap buffer allocation per function. The spool exposes original and stored byte totals, and both are recorded in the density performance artifacts. The existing vcpkg zlib dependency is linked only to the Class Recovery test executable.

Added `ClassRecoveryScaleBodyStore.CompressesLargeRecordsAndRestoresExactInput`; it asserts a 256 KiB repetitive record is compressed below one tenth of its original size and reconstructs byte-for-byte. The existing append/read/append test also verifies short records are stored raw when compression would expand them. The 10k representative-density fixture passed after the store change, exercising real Global DFG canonical records, flushes, cold source-node reloads, and paired reports. Its spool is 14,027,982 bytes versus 226,226,674 original bytes, a 16.1x reduction. At the same fixture density this predicts about 281 MB for the 200k tier; this extrapolation does not prove the L11 gate until that run completes.

#### Problems and Resolutions

The previous continuation's JavaScript patch string interpreted `\b` in `\.\build.bat` as a backspace, corrupting the plan's displayed command. Replaced that byte with the intended single path separator and rescanned all changed documents for C0 control characters; none remain. The source implementation and test were unaffected. A first attempt to reuse the `Add-Type` structure from a separate PowerShell process failed because type definitions are process-local; defining the struct again in the sampling process produced valid available-commit readings. The L11 body-store write failed while available commit remained above 26 GiB. The test store writes canonical body records uncompressed; the 10k artifact's measured 226 MB spool projects to about 4.52 GB at 200k, above the 3.47 GB free-space sample. The write error does not retain the OS disk error, so volume exhaustion is a strong inference rather than a captured OS diagnosis. Transparent zlib compression in the test-only store should remove this environmental disk ceiling without changing the exact body bytes returned to Global DFG.

#### Validation

The PowerShell command `$env:GTEST_ALSO_RUN_DISABLED_TESTS = '1'; .\build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.DISABLED_TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=VERIFY` failed after 335.387 seconds at `class_recovery_stress_tests.cppm:12523` with `Scale body-store record could not be written`; CTest exited 1/2, with the loader-identity executable filtered to zero tests. The available-commit samples were 27.20 GiB at startup and 26.85 GiB during execution, so the memory guard stayed satisfied. C: had 3,466,784,768 bytes free after cleanup; the routine 10k density artifact stores 226,226,674 bytes for 10,000 functions, which implies about 4,524,533,480 bytes for 200,000 with this same fixture. This strongly indicates the uncompressed temporary spool exceeded free disk, although the test store did not preserve an OS-level error code. Model construction, cold reload checks, and the L11 reports were not reached.

`.\build.bat class_recovery --test --gtest_filter=ClassRecoveryScaleBodyStore.* --snapshot-mode=VERIFY` reconfigured against the already-installed vcpkg zlib package, rebuilt the stress-test module, and passed both selected CTest entries; the companion loader-identity executable ran zero cases under the filter. The selected class-recovery executable ran the body-store test family, including compression round-trip. The wrapper completed in about 46 seconds, including CMake regeneration and compile.

`.\build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=VERIFY` passed 2/2 selected CTest entries. `LastTest.log` confirms the density GoogleTest passed in 50.750 seconds and exercised real compressed source bodies through the exact two-node cold reload checks. CTest total was 50.81 seconds. The generated [`TenThousandFunctionInventoryRepresentativeDensity.performance.md`](../build/test-reports/class_recovery/performance/TenThousandFunctionInventoryRepresentativeDensity.performance.md) reports the 226,226,674-to-14,027,982-byte spool reduction. C: had 3,477,311,488 bytes free and system commit headroom was 27.283 GiB after the run.

#### Performance and Process Reflection

Elapsed time at this checkpoint is about 12 minutes from 05:50 to 06:02 UTC. The first L11 wrapper ran for 335.41 seconds and failed at disk write. After the store change, the focused body-store wrapper took about 46 seconds including CMake regeneration; the selected 10k density test took 50.750 seconds and CTest took 50.81 seconds. Source editing and test-store analysis took about 4 minutes; system memory queries were under one second each. The 10k analogue supports the compressed-disk estimate but does not prove L11 semantics or memory safety. No agents or parallel-worktree operations occurred. The initial L11 failure and a process-local PowerShell type retry were environmental/tooling overhead, not test assertion time.

#### Final Outcome

The plan command corruption is fixed and changed documents have been scanned. The test-only body spool now compresses and restores canonical records; body-store unit tests and the 10k dense analogue pass with a measured 16.1x spool reduction. L11 has not yet been retried after compression; its full 200k/10-million semantic build, query/reload checks, and reports remain outstanding. The full PSM objective remains active.

### Continuation update - 2026-10-30 06:17 UTC

#### Task Statement

Clarify the L1-L11 labels from the active Program Semantic Model plan, then continue the authorized work by retrying the 200,000-function dense L11 workload after reducing test-spool disk usage. Determine whether the full semantic model, source reload checks, and generated reports complete; distinguish a CTest process exit from an actual GoogleTest pass when the resource guard skips the case.

#### Execution Timeline

- 2026-10-30 06:03 UTC: Explained that L1-L11 are independent scale/compiler release-gate identifiers from plan section 17.6, not implementation phases or CPU cache levels.
- 2026-10-30 06:04 UTC: Tightened compressed test-record range validation, corrected the logical-byte metric comment, documented compression and raw fallback in the test README, and repaired two command renderings in this report.
- 2026-10-30 06:05 UTC: Started the opt-in 200,000-function / 10-million-operation test with snapshot VERIFY; the wrapper rebuilt the changed stress-test module.
- 2026-10-30 06:15 UTC: The selected GoogleTest completed after 586.179 seconds. DFG publication passed, but semantic construction hit the 24 GiB commit safety floor and skipped the remaining L11 assertions.
- 2026-10-30 06:17 UTC: Confirmed the exact skip reason and resource sample in LastTest.log, checked generated report timestamps, and ran staged and unstaged whitespace validation for the relevant source and documentation paths.

#### Implementation Details

Updated the L1-L11 plan heading with a short definition: these are independent traceability/release-gate IDs, and a guarded skip does not close a gate. The stress-test body store validates both compressed and original record sizes, describes encoded bytes as logical pre-compression input, and the test README now explains the exact compression/raw-fallback contract. The changes are in the [stress test module](../services/class-recovery/tests/class_recovery_stress_tests.cppm), [test README](../services/class-recovery/tests/README.md), and [Program Semantic Model plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

#### Problems and Resolutions

The post-compression L11 retry no longer fails while writing the body spool: it published the full graph inventory and entered semantic construction. The active process guard then observed 25,766,309,888 available-commit bytes, 3,493,888 bytes below its 24 GiB floor, and safely canceled the remaining work. GoogleTest reported the selected case as SKIPPED, even though CTest returned success for both registered entries; the filtered loader-identity executable ran zero cases. The full semantic-model assertions, source reload checks, and paired reports therefore did not run, and L11 remains open. The test log also recorded one OTLP HTTP client error summary without retaining a detailed message.

A first multi-file patch used a stale context, and a retry with a relative path resolved against the main checkout rather than the active worktree; no files were changed by either failed patch. Re-read the exact context and applied the edits using the active worktree's absolute paths. The PowerShell version also rejected Get-Date -AsUTC; UTC timestamps were obtained through DateTime.UtcNow instead.

#### Validation

The focused command was:

    $env:GTEST_ALSO_RUN_DISABLED_TESTS = '1'; .\build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.DISABLED_TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=VERIFY

The build succeeded and CTest returned 2/2 registered entries, with 586.29 seconds total test time. LastTest.log shows that the selected ClassRecoveryScale GoogleTest was SKIPPED after 586.179 seconds because the semantic-model phase reached the safety floor; this is not a successful L11 gate. The companion loader-identity executable ran zero tests under the filter. The exact reported commit sample was 25,766,309,888 bytes versus the 25,769,803,776-byte floor. The run started with about 27.55 GiB available commit and ended with about 24.65 GiB; approximately 3.237 GB remained free on C:. Graph publication completed and there was no body-store write error, but semantic assertions, cold node reload, and current-run paired report generation were not reached.

The body-store compression and 10k density focused VERIFY runs had passed earlier in this continuation. The current L11 build also compiled the added stored-size guard and README-independent code changes. Staged and unstaged git diff --check passed for the stress test, its CMake file, the tests README, and the PSM plan; Git emitted only expected LF-to-CRLF notices. Mermaid validation was not rerun because this attempt generated no reports and did not change renderer or graph syntax.

#### Performance and Process Reflection

This continuation took about 14 minutes from the first inspection through report updates. The dense L11 wrapper used about 11 minutes overall: approximately one minute for incremental compilation/setup and 586.29 seconds in CTest. The selected GoogleTest ran once; the filtered companion executable ran zero cases. Resource sampling was performed about every 30 seconds during the long run to keep progress visible and to monitor the guard margin. Source inspection, small documentation/code edits, and final checks took roughly two additional minutes. One long run was necessary to determine whether compression resolved the previous disk failure and to observe the independent memory guard. The full suite was intentionally not run after the skipped L11 case because it would not resolve that scale gate; prior focused body-store and 10k validations cover the test-only compression path. No subagents, worktree conflicts, rebases, or duplicated implementation occurred. Two patch retries and one unsupported PowerShell date option added minor tooling overhead.

#### Final Outcome

L1-L11 terminology is now explained in the plan. Lossless body-spool compression resolves the previous disk-write bottleneck, and the 10k analogue passes. The 200k DFG inventory and 10-million-operation publication now completes, but L11 is still incomplete because the semantic build reaches the configured 24 GiB safety floor and skips before model checks, source reload, or paired reports. No CTest pass is being presented as proof that the skipped test passed. The complete PSM objective remains active; lowering peak model-build residency or running with verified additional system-commit headroom is still required.
