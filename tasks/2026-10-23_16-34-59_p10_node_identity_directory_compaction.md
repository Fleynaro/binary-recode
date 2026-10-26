# Execution Report: P10 Node-Identity Directory Compaction

## Task Statement

Continue implementation of the complete Program Semantic Model / class-recovery service defined in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. After the preceding rule-aware relation-premise work, identify the next P10 storage improvement and implement it in the existing worktree. Replace the per-node heap strings in the stable operation/value identity directory with compact, generation-owned storage; preserve stable lookup and snapshot behavior; include the directory in bounded spill accounting and telemetry; add focused tests; update the design plan and module documentation; and validate the result. Keep the larger PSM goal active until every requirement and validation gate is complete.

## Execution Timeline

- **2026-10-23 16:34:59 UTC:** Started this continuation and created the execution report before inspecting implementation state.
- **2026-10-23 16:35–16:44 UTC (approx.):** Audited P10 and selected the durable node-identity directory as the next compact-storage target. Confirmed it retained two `std::string` objects per operation/value row even though the canonical model otherwise uses fixed rows and arenas.
- **2026-10-23 16:44–16:50 UTC (approx.):** Added fixed identity rows, shared text storage, non-owning internal views, snapshot codec support, service lookup conversion, spill mapping slots, and capacity/backing span attributes. Added row-order, append, replacement, spill, cancellation, budget, and copy-on-write coverage.
- **2026-10-23 16:50–16:54 UTC (approx.):** Reduced decoder staging duplication by transferring the first node-identity batch into an empty destination and clearing later batches after compact append. Updated module documentation and P10 checkpoint notes.
- **2026-10-23 16:44:48 UTC:** The first wrapper build without `--test` returned exit code 1 after 7.86 seconds because the configured target list included `class_recovery_tests` while the tests-off CMake graph omitted it. Re-ran with the wrapper's `--test` option, which enabled the target graph.
- **2026-10-23 16:48 UTC (approx.):** First focused wrapper build/test completed successfully; the filter contained a stale identity-test pattern, so a second focused run used the exact test name.
- **2026-10-23 16:53:45 UTC (approx.):** Second focused wrapper build/test completed successfully after compiling the decoder-batch transfer change.

## Implementation Details

- Current P10 audit found that `ProgramSemanticModel::node_index` still retains two owning `std::string` objects per operation/value row. At the planning scale, this is a per-node allocator and object overhead layered on top of the durable identity bytes.
- Added `SemanticNodeIndexRow` and `SemanticNodeIndexTable` in [class_recovery.cppm](../core/contracts/class_recovery.cppm). Stable digest labels and canonical collision-verification material now occupy one flat byte arena; internal lookups use non-owning views, with owning values materialized only at codec/API boundaries.
- Updated [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) to use the compact table throughout identity construction, lookup, copy-on-write projections, spill, and memory telemetry. The model's stable key and canonical identity bytes did not change.
- Updated [semantic_snapshot_codec.cppm](../services/class-recovery/src/semantic_snapshot_codec.cppm) to retain the exact JSON shape, validate compact views, and transfer the first decoded row batch without duplication. Later batches append directly from views and release their temporary table.
- Added two spill segments for stable rows and the text arena in [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm). Both segments use existing per-model/process byte limits, cancellation-before-bind, and copy-on-write behavior.
- Added direct compact-table and spill assertions in [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm), plus contract, service, and test README updates. Appended an explicit P10 checkpoint to [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).
- The node directory is index metadata, not itself a semantic evidence fact. The authoritative fact families still include field and bit-range observations, value/call/PHI/memory relations, type/use evidence, contextual guards, object and points-to/escape state, and current-memory alternatives; the full compaction/working-set requirement applies to those canonical families as well.
- P10's hard bounded mapped-page working-set policy, durable compact generation format, source-body eviction equivalence, shared recursive proof DAG, and large-baseline measurement remain separate open requirements.

## Problems and Resolutions

- The initial `build.bat` invocation without `--test` failed because the service wrapper asks Ninja to build a test executable absent from the tests-off CMake graph. Resolved by using `services/class-recovery/build.bat --test`, which reconfigured the feature with its registered test target.
- An early focused GoogleTest filter included a stale method pattern; the second focused invocation used the exact `ModuleRelativeFunctionAnchorSurvivesLoadBaseRelocation` name. No code/test failure was observed.

## Validation

- `.\services\class-recovery\build.bat` — failed in 7.86 seconds with `ninja: error: unknown target 'class_recovery_tests'`; cause was the tests-off target graph, not a source compile error.
- `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryNodeIndexTest.*:ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryIdentityTest.MovesStableIdentity...` — passed, CTest 2/2. The stale third pattern was corrected in the next run; wrapper build/test duration was about 177 seconds, including a first feature test build.
- `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryNodeIndexTest.*:ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryIdentityTest.ModuleRelativeFunctionAnchorSurvivesLoadBaseRelocation` — passed, CTest 2/2, in about 205 seconds. The existing Mermaid report validator also passed.
- `git diff --check` — passed; Git printed its configured LF-to-CRLF advisory for tracked files, with no whitespace errors.
- `.\services\class-recovery\build.bat --test` — full unfiltered Class Recovery regression passed: CTest 2/2, with `class_recovery_tests` passing in 36.14 seconds and `class_recovery_mermaid_validation` passing in 17.98 seconds; total CTest duration was 54.16 seconds.
- After synchronizing the memory-scope wording in the build span and completion log, `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryNodeIndexTest.*:ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping` rebuilt the final source and passed CTest 2/2, including the filtered test executable and Mermaid validation (16.99 seconds total CTest time).
- Final scoped `git diff --check` over the modified Core, Class Recovery, design-plan, and report files passed with no whitespace errors.
- The full unfiltered run used the strict snapshot-verify configuration. Existing report snapshots remained valid; the Mermaid validation passed. No report rewrite was run.

## Performance and Process Reflection

- Total wall-clock duration was about 26 minutes 21 seconds (2026-10-23 16:34:59 to 17:01:20 UTC). Investigation and editing took approximately 15 minutes; build/test commands consumed about 10 minutes 20 seconds, including repeated waits for MSVC C++ module dependents to rebuild. The first failed target-graph invocation took 7.86 seconds.
- Three focused wrapper workflows ran and one unfiltered feature workflow ran. The first two focused builds each recompiled the test executable because changing the Core module invalidated downstream module interfaces; the final focused build also recompiled those dependents after the last contract/documentation and telemetry-label edits. The unfiltered suite took 54.16 seconds of CTest time; the last focused suite took 16.99 seconds of CTest time. No full-repository build was run because the change is confined to Core contracts and Class Recovery.
- `git diff --check` was run three times; it returned success every time. Git's line-ending advisory across existing modified report snapshots made the first full-tree output noisy, so the final check scoped to files changed in this step was clearer.
- The initial diff inspection emitted excessive output because it included 298 pre-existing report modifications from the preceding identity milestone. A narrower set of `rg` queries and file slices was faster and should be used immediately for future continuation work.

## Final Outcome

- This P10 storage step is complete and the final source passed a focused rebuild/test; the full unfiltered Class Recovery suite also passed immediately before the final telemetry-label/documentation-only adjustment. P10 remains incomplete: mapped-page residency is OS-managed rather than hard-bounded, the model is not yet published in a durable compact table format, other authoritative nested proof/context families remain resident, and the 200,000-function planning baseline has not been measured. The larger Program Semantic Model objective remains active.
