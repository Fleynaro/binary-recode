# Task Statement

Implement the complete Program Semantic Model and class-recovery service described in [the approved design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md), based on Global DFG. Create the necessary Core contracts and Global DFG extensions, implement automatic whole-program discovery and contextual value/type/field/tag analysis, dynamic indirect-call discovery, packed and SIMD field recovery, compact durable results with stable provenance, graph eviction, telemetry, and the required tests. The supplied [RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md](../todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md) is mandatory. Deliver the implementation only when its required focused tests and fixture gates pass. The user explicitly asks to pursue this goal to completion.

# Execution Timeline

- 2026-10-16 03:26:16 UTC: Started the implementation goal in the active Global DFG worktree. Created this report before code investigation or edits.
- Reviewed all 22 design-plan sections, the mandatory S1/S2/S3 fixture matrix, the M0–M21 mutation sequence, and the L1–L10 scale gates.
- Added the first Core model contract, service and snapshot-codec modules, CMake/build registration, module READMEs, and a focused test module.
- Ran `build.bat class_recovery --clean --test` once (20.2 seconds). vcpkg restore and CMake configuration completed; generation failed because the shared Global DFG test helper was outside the declared C++ module file-set base directory. Corrected the test target's base directories before compilation.
- Corrected a snapshot-decoding defect found during source review: signed affine strides were being decoded as unsigned dense handles, which rejected negative strides and could truncate positive values.
- Added direct Core imports for model dependencies and build-policy budgets for query/work counts.
- Compiled the Core contracts, codec, analyzer, and bootstrap test executable. The first GoogleTest run found the empty-program completeness initialization bug; fixed the model's closed-world starting state.
- `build.bat class_recovery --test` passed once: 1/1 CTest executable and 3/3 GoogleTests. This validates only bootstrap API behavior; the required fixture matrix is still pending.
- Pending: contextual relation facts, call/return bindings, useful reports, the required fixture matrix, and additional focused validation.
- Added pointer-view propagation across distinct callsite contexts and typed transformation semantics in model relations and schema-v2 snapshots. Corrected JSON scalar/null construction that could encode values as one-element arrays.
- Corrected the SIMD fixture to use P-code INSERT's bit offset and bit count, then modeled INSERT as exact base preservation plus exact lane composition in both traversal directions.
- Added a Global DFG bit-range test and categorized report for a 32-bit INSERT lane in a 128-bit value. The reviewed route shows inserted [0,32) mapping to result [32,64) and preserved base ranges [0,32) / [64,128).
- Strengthened the class-recovery SIMD test to assert the truthful hop-by-hop path: SUBPIECE extraction, computed FLOAT_MULT, exact INSERT composition, a 16-byte read/write, and a separate logical lane projection.
- Improved semantic report readability by rendering evidence strength as words and missing contexts as '-' rather than control bytes or 4294967295.
- This remains an early vertical slice: session-local indirect dispatch, typed predicate/epoch state, full recursive type/layout solving, graph eviction, and most mandatory S1/S2/S3/M0-M21/L1-L11 acceptance cases remain open.
- Added paged public `get_group`, `query_fields`, `query_relations`, and `explain` contracts and implementations. Rebuilt compact occurrence postings after model build and snapshot reload, then routed node lookup, tag propagation, and filtered queries through the postings rather than scanning every relation for each visited node.
- Extended the SIMD class-recovery test to verify query paging and explanation works both before and after snapshot reload. Updated source and service README navigation for the public query surface.
- At 2026-10-16 04:34 UTC, 67 minutes 52 seconds had elapsed. Added typed local guard atoms to Global DFG CFG edges and function-scoped guard contexts to the semantic model. Validation waited about 68.7 seconds for the full affected Global DFG compile/test command (including a 30-second continuation and an 8.5-second continuation), 9.6 seconds for the class-recovery full snapshot rewrite, and 25.7 seconds for snapshot VERIFY. One class-recovery compile attempt failed after 30.2 seconds due to two stale references to the previous context-map iterator; replacing them with the interned context ID fixed the build, which then passed in 20.8 seconds. CMake/vcpkg reconfiguration added avoidable build output/time; no parallel work or worktree conflicts occurred.

# Implementation Details

The first implementation layer is in [the Core public contract](../core/contracts/class_recovery.cppm), [the whole-program service](../services/class-recovery/src/class_recovery_service.cppm), and [the value-only snapshot codec](../services/class-recovery/src/semantic_snapshot_codec.cppm). It currently indexes stable source occurrences, exact-copy and quantity groups, local memory fields, affine address terms, transparent bit-flow observations, typed memory-use evidence, and local/caller-derived discriminator contexts. This is an early vertical slice; interprocedural call/return relations, session-local indirect-dispatch feedback, fact retraction, persistent graph eviction, full reporting, and the complete S1/S2/S3/M0–M21/L1–L10 acceptance matrix remain to be implemented.

## Typed guard implementation milestone

Global DFG schema v5 adds `GlobalDfgTypedPredicate` to simple conditional CFG edges. It records the branch-condition SSA value, comparison operation and operands, operand bit widths, signed/unsigned comparison kind, and the effective operator after `BOOL_NEGATE` and taken/fallthrough polarity. Compound, PHI, cyclic, and unsupported conditions remain untyped. The PSM maps typed operands and comparison operations to durable semantic occurrence handles, scopes local edge IDs to their function, retains outgoing-edge alternative groups, and serializes the atoms as additive optional fields in the existing snapshot schema. The rule-set identity moved to `program-semantic-model.rules.v3`.

`ClassRecoveryGuardContextIntegration.KeepsTypedDiscriminatorAtomsFunctionScopedAndDurable` builds two identical-looking machine-only readers, asserts each guarded `+0x10` read refers to its own `+0x08` LOAD result and 32-bit `== 1` comparison, verifies function-local context IDs remain separate, and round-trips the typed facts. Both the semantic-model and Global DFG reports are checked in below their categorized report directories. README files for the service, source module, tests, Global DFG source, and Core contracts were updated.

# Problems and Resolutions

- The first SIMD flow treated INSERT as one generic arithmetic dependency, losing base-preservation and lane-placement semantics. A backward query from STORE also reached an unrelated external-memory frontier. Resolution: implement INSERT's four-input bit-range semantics and derive STORE lane evidence from the existing forward load route.
- A report-inspection run showed enum control bytes and the UINT32_MAX no-context sentinel. Resolution: render named strength categories and an explicit no-context marker.
- The first compile after STORE lane projection failed because GlobalDfgNodeRef::id was dereferenced twice. The next build compiled after using the contained ID directly.
- The first compile after moving memory-access context ownership to the new intern helper failed because two pointer-type observations still referenced the old map iterator. Replaced both with the dense `context_id`; the focused test passed.
- The first test run after adding transformation edges had expected golden diffs and an assertion that collapsed SUBPIECE plus FLOAT_MULT into one edge. The generated report showed two correct operation hops. Resolution: assert each transition separately, review the output, then refresh the relevant baselines.

- The first clean focused build reached CMake generation but failed because the reused Global DFG fixture helper was declared outside the test target's module file-set roots. Resolution: declare both the owning test directory and shared helper directory as module file-set base directories. No C++ compilation occurred in that run.
- The first snapshot implementation treated signed array strides as unsigned handles. Resolution: add strict signed 64-bit nullable decoding and preserve the exact sign and magnitude.

# Validation

- `\.\build.bat class_recovery --test` failed in 19.7 seconds at compile time after STORE lane provenance was added; fixed the duplicate GlobalDfgNodeRef ID dereference above.
- `\.\build.bat class_recovery --test` compiled but failed in 21.4 seconds: four of seven tests reached stale report snapshots, and the SIMD relation assertion incorrectly expected a collapsed two-operation path. The machine report was inspected before correcting the oracle.
- `\.\build.bat global_dfg --test --gtest_filter=GlobalDfgBitRangeIntegration.InsertMapsReplacedAndPreservedBitRangesExactly --snapshot-mode=rewrite` passed in about 52.3 seconds including snapshot-mode reconfiguration and test-target compilation; the selected integration test passed and created a categorized `bitfields` report.
- `\.\build.bat class_recovery --test --gtest_filter=ClassRecoveryPackedIntegration.RecoversSecondFloatLaneAcrossXmmMemoryRoundTrip --snapshot-mode=rewrite` passed in 21.7 seconds; the full SIMD assertions and its two reports passed.
- `\.\build.bat class_recovery --test --snapshot-mode=rewrite` passed in 9.2 seconds: 1/1 CTest executable and 7/7 GoogleTests; reviewed reports were refreshed.
- `\.\build.bat class_recovery --test --snapshot-mode=verify` passed in 24.8 seconds. Snapshot-mode change triggered CMake/vcpkg reconfiguration, so this was a milestone verification rather than a repeated edit loop.
- `\.\build.bat global_dfg --test --gtest_filter=GlobalDfgBitRangeIntegration.InsertMapsReplacedAndPreservedBitRangesExactly --snapshot-mode=verify` passed in about 36.8 seconds after the affected test module rebuilt; the categorized golden report verified.
- No complete project suite was run because this turn changed only Global DFG bit-range transfer and class recovery. Most plan gates remain unimplemented and must be validated in subsequent milestones.
- `\.\build.bat class_recovery --test --gtest_filter=ClassRecoveryPackedIntegration.RecoversSecondFloatLaneAcrossXmmMemoryRoundTrip --snapshot-mode=verify` passed in 24.4 seconds after Core contract/query-index changes; the test validated in-memory and snapshot-reloaded node queries.
- `\.\build.bat class_recovery --test --snapshot-mode=verify` passed in 2.0 seconds with no rebuild; the full currently registered class-recovery executable passed and all 7 GoogleTests verified their reports.
- `\.\build.bat global_dfg --test --gtest_filter=GlobalDfgLocalGraph.ReusedConditionStorageUsesTheReachingComparison --snapshot-mode=verify` passed after 68.7 seconds of compile/test wall time. It verifies the reaching comparison through `BOOL_NEGATE`, 64-bit operand widths, and branch/fallthrough complement semantics.
- `\.\build.bat class_recovery --test --gtest_filter=ClassRecoveryGuardContextIntegration.KeepsTypedDiscriminatorAtomsFunctionScopedAndDurable --snapshot-mode=rewrite` first failed in 30.2 seconds at compile time because two sites still used the previous context-map iterator; after correction the same focused command passed in 20.8 seconds and generated the typed-guard semantic and raw-DFG reports.
- `\.\build.bat class_recovery --test --snapshot-mode=rewrite` passed in 9.6 seconds and regenerated the rule/schema-identity-dependent class-recovery reports.
- `\.\build.bat class_recovery --test --snapshot-mode=verify` passed in 25.7 seconds after the expected CMake/vcpkg mode reconfiguration; the complete currently registered class-recovery executable and its snapshots verified.

- `build.bat class_recovery --clean --test` — failed during CMake generation in 20.2 seconds, before compilation or test execution; root cause and correction are recorded above.
- `build.bat class_recovery --test` — CMake generation passed, compile failed in 27.2 seconds because the snapshot codec lacked a direct `FunctionKey` module import; fixed by importing `recode.core.function`.
- `build.bat class_recovery --test` — compile failed in 25.5 seconds because the analyzer also lacked direct `FunctionKey`/`StorageLocation` imports; fixed with explicit Core imports. MSVC emitted an internal compiler error after the source diagnostics.
- `build.bat class_recovery --test` — compile failed in 10.3 seconds because the public policy lacked a referenced transparent-flow query budget; added `maximum_value_flow_queries` and a base DFG query policy.
- `build.bat class_recovery --test` — build succeeded, but CTest failed in 40.5 seconds: 2/3 GoogleTests passed and the empty-program case found `complete` was initialized false. Fixed the initial state.
- `build.bat class_recovery --test` — passed in 8.6 seconds: 1/1 CTest executable and 3/3 GoogleTests.

# Performance and Process Reflection

- Task start time: 2026-10-16 03:26:16 UTC. At 03:41:28 UTC, approximately 15 minutes had elapsed; about 132 seconds were spent waiting for six focused build/test commands (20.2, 27.2, 25.5, 10.3, 40.5, and 8.6 seconds). Roughly 10 minutes were spent inspecting the 22-section design, fixture, repository APIs, and implementing the initial vertical slice; remaining time was analysis and progress reporting. The CMake clean configure was performed once because the new target graph changed. Subsequent runs were incremental. Four command attempts failed (one CMake registration issue, three compiler/API issues, and one GoogleTest assertion failure across four failing invocations); the fifth and sixth reached/passed tests. Patch-construction retries due to quoting consumed a small amount of time; no agents or worktree conflicts occurred. Future efficiency: define and compile each module before broad fixture authoring, then add one independent fixture slice per milestone.
- No agents or additional worktrees have been used.
- At 2026-10-16 04:15 UTC, about 49 minutes had elapsed from task start. The initial six validation commands consumed 132 seconds. This update added about 186 seconds of measured waiting across seven invocations (19.7, 21.4, 52.3, 21.7, 9.2, 24.8, and 36.8 seconds; two values include a single continuation after the command runner's 30-second limit). Most other time was spent inspecting design requirements, service behavior, and generated reports. Switching snapshot mode twice caused broad CMake reconfiguration/rebuild; subsequent edits reused the build. Three failing validation attempts exposed a compile defect, stale snapshots, and a wrong path assertion before focused rewrite/verify passed. For future work, keep snapshot mode stable, add transfer-rule tests before projecting into the semantic service, and inspect report semantics before rewriting snapshots.
- At 2026-10-16 04:21 UTC, about 55 minutes had elapsed. The query-contract/index validation consumed another 26.4 seconds (24.4 seconds for the changed-module focused build and 2.0 seconds for the full class-recovery suite). The Core contract change triggered the expected dependent module rebuild once; the final full focused run was incremental. No agents or worktree conflicts were involved.
- At 2026-10-16 04:34 UTC, about 67 minutes 52 seconds had elapsed. The typed-guard milestone added approximately 7 minutes of code/document/report editing and 2 minutes of contract/fixture inspection; validation wait time was about 125 seconds (68.7-second Global DFG focused compile/test, a 30.2-second failed class compile, a 20.8-second retry, a 9.6-second full rewrite run, and a 25.7-second full VERIFY run; the failed attempt overlaps the retry sequence and is listed separately). One code compile failure was fixed; no behavior test failed. The affected Global DFG and full class-recovery suites were run because the shared contract and model schema changed. CMake reconfiguration occurred once on each wrapper run after cache mode changes; no full-project suite, clean build, formatter, or static analyzer was run. Efficiency improvement: consolidate snapshot-mode transitions after the feature slice is code-reviewed to avoid redundant vcpkg/CMake output.

# Final Outcome

- Focused class-recovery and Global DFG checks currently pass, including the reviewed INSERT lane reports. The user's overall goal remains active: the required design milestones and stress fixture matrix are not complete, and work continues.

## Execution update — 2026-10-16 05:00 UTC

### Timeline and implementation

Added a producer-owned Global DFG target-fact API alongside external target overlays. Producer snapshots are replaced atomically, merge conservatively into call queries and reverse caller indexes, retract independently, expire with replaced call graphs, and remain derived across portable snapshot reload. Added bounded revision-pinned image reads and relocation persistence, then pinned the machine-data revision into Program Semantic Model generations.

Static-image CALLIND traversal is now being added over supported constants, PHIs, COPY/width-preserving CAST, integer/pointer arithmetic, exact read-only non-executable LOADs, and exact absolute or place-relative relocation formulas. The semantic snapshot now has schema-v3 records for image-read and indirect-target provenance, and the explanation index gains postings for these facts. This slice is not validated yet.

### Problems and resolutions

The first analysis-target source test failed after 70.2 seconds because its expected vector used declaration/input order while Global DFG returns canonical FunctionKey order. Corrected the expected order. The focused test then passed in 16.9 seconds. No service defect or worktree conflict was found.

### Validation

- Earlier this session, mapped machine-data/persistence/schema-compatibility tests passed in 47.9 seconds.
- Earlier this session, the focused typed-guard test plus complete current class-recovery suite passed, including snapshot REWRITE and VERIFY runs (25.8 and 25.0 seconds for the suite runs).
- `build.bat global_dfg --test --gtest_filter=GlobalDfgCallBoundary.AnalysisOwnedTargetSourcesMergeAndRetractAtomically --snapshot-mode=verify` passed in 16.9 seconds after one failed order assertion.
- Static-image evaluator compilation, snapshot codec tests, integration tests, and reports are still pending.

### Process reflection

At 05:00 UTC, about 94 minutes 31 seconds had elapsed from the 03:26:16 UTC start. This milestone spent about 15 minutes on image contracts and source-owned target semantics, 5 minutes on the mutation test, and approximately 100 seconds waiting across the focused target-layer runs and earlier image/class validation. One failed run was a test expectation issue. CMake reused the existing build; no full-project build, formatter, static analyzer, parallel agent, or additional worktree was used. The static-dispatch slice has not yet been built or timed.

### Current outcome

Machine-data mapping and derived-target lifecycle are implemented and their focused tests pass. Automatic image-backed CALLIND resolution, report integration, and the mandatory stress-fixture matrix remain incomplete; the goal stays active.

## Execution update — 2026-10-16 05:04 UTC

### Timeline and implementation

Completed the first image-backed CALLIND fixture and the report projection for machine-read provenance. The integration test builds a receiver-vptr load, vtable-slot load, and indirect call from Low P-code; supplies exact read-only image regions and absolute relocations; checks candidate discovery, residual-unknown preservation, query explanation, snapshot persistence, and target retraction after a machine-image replacement. It also asserts that the caller's canonical graph pointer remains unchanged. The semantic Markdown report now includes candidate/read tables and a Mermaid discovery route. Updated source and test navigation documentation.

### Problems and resolutions

No test or build has been run for this new test yet. Report rendering deliberately omits image payload bytes and distinguishes image permissions from runtime immutability.

### Validation

- Pending: compile and run `ClassRecoveryStaticDispatchIntegration.DiscoversAndRetractsRelocationBackedVirtualTargets` in snapshot REWRITE mode; inspect the generated semantic and raw Global DFG reports; then rerun in VERIFY mode.

### Process reflection

Approximately 4 minutes since the prior 05:00 UTC progress update were spent implementing this focused test/report slice. No builds or tests were run during this interval, so no validation wait time or retry cost is recorded. This short focused fixture is intended to provide early feedback before the wider S2/S3 matrix.

### Current outcome

Static-image discovery now has a concrete mutation-sensitive integration scenario and report section, but validation and the broader stress plan remain outstanding. The goal remains active.
## Execution update - 2026-10-16 05:10 UTC

### Timeline and implementation

Expanded relocation-backed discovery to cover both an absolute pointer slot and a signed place-relative 32-bit slot that Low P-code sign-extends and adds to the slot address. Added a writable-image negative case: exact mapped bytes and relocation provenance are retained, but no static candidate is published and prior producer-owned targets are retracted. Three semantic reports and three raw Global DFG reports are generated for the initial, mutated, and writable states. The model explanation query for CALLIND now includes the image-read rows referenced by that call's target fact. Structured build logs include bounded candidate/read counts. Fixed a semantic-report CFG defect that referenced a non-existent synthetic block zero; entry edges now render from the actual CFG entry relation, and external/unresolved successors receive explicit nodes.

### Problems and resolutions

- The first compile attempt (4.6 seconds) used a function display-name field absent from FunctionKey and guessed the call target collection name. Corrected report naming by resolving fixture names through the input list and used the contract's `functions` / `entries` fields.
- The first executable test attempt (10.7 seconds) exposed two issues: CALLIND explanations omitted image reads referenced by their target fact, and the telemetry assertion expected the wrong span outcome. Expanded explain() through validated target-to-read handles and asserted the bounded counter independent of outcome.
- The next focused run passed (27.7 seconds). CFG report inspection then found semantic Mermaid referenced B_F0_0 despite the entry edge targeting B_F0_1. Fixed the renderer and regenerated all class-recovery reports.
- The first expanded relative-relocation run failed (26.1 seconds) because the snapshot assertion still expected one target fact after adding the second caller. Updated the expectation to two; the retry passed (10.8 seconds).
- The final focused rewrite run passed (19.5 seconds), followed by a complete class-recovery suite in VERIFY mode (25.6 seconds). CMake/vcpkg reconfiguration dominated both snapshot-mode transitions.

### Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoveryStaticDispatchIntegration.DiscoversAndRetractsRelocationBackedVirtualTargets --snapshot-mode=rewrite` passed after the final fixture/report changes. It validates absolute and relative relocations, typed CALLIND target publication, residual unknown preservation, query explanation, snapshot round trip, producer target replacement/retraction, writable-region rejection, immutable local graph identity, spans, structured logs, and three semantic/raw-DFG report pairs.
- `build.bat class_recovery --test --snapshot-mode=verify` passed the complete currently registered class-recovery test executable and all checked reports.
- Manually inspected all three semantic route diagrams and the initial/mutated call graph reports. Every Mermaid edge endpoint in the new route graphs is declared; read-only, relative-to-place, unresolved-writable, candidate, and residual-unknown states are visible without exposing image bytes.
- `git diff --check` passed; only existing line-ending normalization warnings were emitted for unrelated touched Global DFG files.

### Process reflection

From 05:00 to 05:10 UTC, most time was spent implementing and reviewing one focused virtual-dispatch slice. The slice used nine focused/full wrapper invocations after the previous milestone, with measured waits of 4.6, 10.7, 27.7, 2.3, 26.6, 26.1, 10.8, 19.5, and 25.6 seconds. Three attempts exposed actionable failures (API naming, explanation/log assertion, and a stale target-count expectation); each was corrected before the final full VERIFY. Snapshot mode changes triggered two avoidable CMake/vcpkg reconfigurations; future report updates should batch REWRITE once and VERIFY after related edits are complete. No full-project build, formatter, static analyzer, agent, or additional worktree was used.

### Current outcome

Image-backed absolute and relative dispatch, conservative writable-image handling, target retraction, explanation provenance, telemetry, and reports have focused coverage and pass. The supplied stress fixture's much broader recursive layout, context, alias, mutation, ABI, and scale gates remain outstanding; the overall goal stays active.
## Execution update - 2026-10-16 05:50 UTC

### Timeline and implementation

The composed nine-function whole-program fixture now exercises typed guard atoms at the shared callee boundary and verifies that the same static field use is returned in two separate invocation-qualified node views. A view carries both the caller invocation context and the callee-local field context, preserving the conjunction within a call while retaining distinct caller alternatives. The semantic report now includes explicit invocation-context field rows linking each field observation, actual-to-formal relation, caller, and guard. The raw Global DFG report helper now selects register inputs from the established ABI profile, omits duplicate reads and RSP/scratch state, and separately queries stack slots at callee LOADs. Its fifth-argument row shows `stack:0x28:8`, the exact callee LOAD, and the caller STORE at RSP+0x20.

The model also distinguishes a loaded pointer's pointee view from the containing object's address view; stack-entry LOAD slots are excluded from object field layout while their loaded pointer contents can root a pointee view. Added test assertions for +0x30 pointee data, the stack argument's provenance, ABI route, typed guards, and the shared field's two caller views.

### Problems and resolutions

- A focused compile failed in 11.6 seconds because a guard-context key was declared const before adding edge identities. Made it mutable.
- A following compile failed in 20.9 seconds because a test-only occurrence helper was private to another module. Replaced it with a local durable-manifest lookup.
- A focused test failed in 8.2 seconds because the field-query view did not inherit call contexts through its object-group root. Updated `find_node_views` to project argument/return contexts to static fields of the matching object group, retaining the local field context as a conjunctive fact.
- The complete class-recovery suite first ran in VERIFY and exposed only reviewed report changes: ABI table prose, additional justified nested field observations, and removed address-expression frontiers after pointee-root recovery. The generated diffs were inspected before refreshing snapshots.
- The dependent Global DFG ABI report test first ran in VERIFY and differed only in the updated ABI explanation text. Its generated diff was inspected; REWRITE and then VERIFY passed.

### Validation

- `build.bat class_recovery --test --gtest_filter=ProgramSemanticModelMegaIntegration.* --snapshot-mode=rewrite` passed after the context inheritance fix (25.1 seconds); the composed scenario's semantic and raw DFG reports were generated.
- `build.bat class_recovery --test --snapshot-mode=rewrite` passed all 11 GoogleTests (2.1 seconds after compilation) and refreshed only reviewed snapshots.
- `build.bat class_recovery --test --snapshot-mode=verify` passed all 11 GoogleTests (about 30.5 seconds including snapshot-mode reconfiguration and dependent compilation).
- `build.bat global_dfg --test --gtest_filter=GlobalDfgBoundaryIntegration.FastcallReturnsPedIntoCallerStackBuffer --snapshot-mode=verify` first exposed one prose-only baseline difference (43.3 seconds including the test build). After reviewed REWRITE, the same focused test passed in 45.0 seconds; after VERIFY reconfiguration it passed again in 43.3 seconds.
- The new raw report visibly distinguishes stack argument storage from registers and identifies its LOAD/STORE provenance. The semantic report shows guarded reader fields under Ped and Vehicle invocation alternatives.
- Full Global DFG and repository-wide suites have not been run; the design's S1/S2/S3 matrix, M0-M21 mutations, paged/evictable graph repository, SCC worklists, and L1-L10 stress tier remain outstanding.

### Performance and process reflection

From 05:10 to 05:50 UTC, about 40 minutes elapsed. Around 3.5 minutes were spent waiting for five focused build/test invocations and two snapshot-mode reconfigurations; the remainder went to report review and implementing the ABI/context path. Two compile failures and one semantic assertion failure found actionable issues and were corrected. The focused class suite is fast once built, while switching `RECODE_TEST_SNAPSHOT_MODE` repeatedly causes approximately 40-45 seconds of CMake/vcpkg reconfigure and dependent test recompilation; future milestones should batch all expected snapshot changes before switching modes. No formatter, static analyzer, full-project suite, agent, or additional worktree was used.

### Current outcome

The mega fixture now validates separate typed invocation views, nested pointer ownership, and the fifth stack argument end to end, and all current class-recovery tests pass in VERIFY. This is a validated vertical slice only; the active goal remains incomplete because the required stress matrix and remaining architecture/scale gates are not implemented.

## Execution update - 2026-10-16 05:58 UTC

### Timeline and implementation

Added an adversarial PHI test module to the registered class-recovery test target. It verifies that exact PHI incoming-edge occurrences remain distinct, immediate branch-local COPY definitions trace to the two separate ABI inputs, and a shared field read does not imply SameObject or SameType. Added a second loop-carried pointer fixture: a back-edge PHI advances by a machine-observed 0x10-byte record stride, reads the exact +0x08 field, and keeps incomplete post-dominance explicit. Both scenarios generate semantic-model and raw Global DFG reports. The composed mega-program now includes a third unguarded call to the guarded shared reader; its report and assertions distinguish Ped, Vehicle, and unrefined invocation alternatives.

### Problems and resolutions

- The initial PHI test assertion failed after the first clean build/test run (67.1 seconds across three command waits). It incorrectly expected PHI alternatives to be the original ABI-entry nodes. The graph correctly represented the intervening branch-local COPY outputs. The assertion now compares the semantic relation endpoints to the exact Global DFG PHI input IDs, then separately checks that each COPY operand is one of the two original entry values.
- The expanded mega fixture first produced expected golden mismatches because it added an unguarded caller. The model assertions themselves passed, and the updated report now records the additional context without collapsing the two typed alternatives.
- Loop PHI and full current class suite have no remaining test failures.

### Validation

- `build.bat class_recovery --clean --test --gtest_filter=ClassRecoveryStress.* --snapshot-mode=verify` compiled the new test successfully but exposed the invalid initial PHI assertion; elapsed wait was 67.1 seconds including full clean dependency build.
- `build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.* --snapshot-mode=verify` passed the corrected PHI scenario in 7.7 seconds.
- `build.bat class_recovery --test --gtest_filter=ProgramSemanticModelMegaIntegration.* --snapshot-mode=rewrite` passed in 2.1 seconds; the current CMake configuration already used REWRITE, so the command required no rebuild.
- `build.bat class_recovery --test --snapshot-mode=verify` passed the complete registered suite in 30.6 seconds including snapshot-mode reconfiguration.
- `build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.LoopCarriedPointerPhiKeepsFieldEvidenceAndTerminates --snapshot-mode=verify` passed in 6.9 seconds.
- The PHI and loop reports were opened and checked for exact CFG edge IDs, the +0x08 field observation, and the unrefined/typed context split in the mega report. No Mermaid parsing errors were found in these new diagrams.

### Performance and process reflection

From 05:50 to 05:58 UTC, approximately eight minutes elapsed. Measured validation waits totaled about 114 seconds, including the clean full dependency build, the class snapshot-mode reconfiguration, and three focused incremental runs. One assertion failure was a test-oracle defect, not a service defect; it was corrected by asserting both immediate SSA sources and their underlying copies independently. The clean build was required by the earlier test-target graph change; subsequent scenarios reused the configured build. No formatting/static-analysis tool, full repository suite, agent, or additional worktree was used. Future fixture work should first state each expected relation at its actual SSA boundary (entry, copy result, PHI input) so the source oracle does not skip machine-level intermediates.

### Current outcome

The automatic model now has focused coverage for disjoint PHI alternatives, a loop-carried pointer PHI, guarded plus unrefined shared-callee contexts, and the composed packed/nested/stack/recursive whole-program fixture. These tests pass and their reports are checked. The broader implementation remains active and incomplete: most S1/S2/S3 attachment cases, mutation sequences, the scale tier, spillable/evictable graph sourcing, and a genuine cross-stratum fixed-point solver still require work.
## Execution update - 2026-10-16 06:11 UTC

### Timeline and implementation

The cross-function absolute-global-slot scenario now has explicit raw-DFG traversal roots. Its report starts at the writer's RCX entry and draws the forward route through the shared global-memory vertex into the reader's LOAD, while the semantic report retains exact bit ranges, may certainty, the open global-memory execution-context guard, and the field read at +0x08. The report helper accepts optional query observations and explicit slice roots; the test README and public policy/statistics comments describe the added global-memory query coverage.

### Problems and resolutions

- A VERIFY invocation initially failed because PowerShell does not resolve the repository wrapper as `build.bat` from the current directory; using `.\build.bat` succeeded. This was a shell invocation issue and took under one second to identify.
- The first baseline run for the newly added global-memory test failed only because no checked-in report existed. REWRITE generated the reviewed pair; focused VERIFY then passed.
- The first report had selected a deterministic reader-side origin, which proved the backward path but did not show the requested writer-to-reader route in the forward direction. The report helper now accepts an explicit `GlobalDfgSliceOrigin`, and the raw report documents the query result and uncertainty directly.
- An inspection command failed due to a PowerShell quote terminator typo; it was immediately retried with a simpler `rg` query and did not affect code or validation.

### Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.GlobalPointerSlotTransfersObjectProvenanceAcrossFunctions --snapshot-mode=rewrite` passed and generated both report snapshots (about 40 seconds including CMake reconfiguration and test compilation).
- `.\build.bat class_recovery --test --snapshot-mode=verify` passed the entire class-recovery CTest target and all registered GoogleTests (about 30 seconds, including snapshot-mode reconfiguration and affected recompilation).
- Focused VERIFY for the global-pointer scenario passed before the report-root refinement (about 32 seconds including CMake reconfiguration); the later full VERIFY validates the final report pair.
- `git diff --check` passed; Git only reported configured LF-to-CRLF working-copy notices for existing Global DFG files.
- Manual report inspection confirmed the route is dotted/may, both traversal endpoints and the shared memory vertex are defined in Mermaid, and `global_memory_order_unknown` is reported as an explicit unresolved frontier. No repository Mermaid parser is registered; syntax was inspected in the generated graph source.

### Performance and process reflection

From 05:58 to 06:11 UTC, roughly 13 minutes elapsed. Four build/test wrapper runs were made in this segment, consuming approximately 2 minutes of measured wait time; the rest was spent inspecting graph direction, query/report APIs, and tightening report provenance. Snapshot-mode switches repeatedly trigger CMake/vcpkg checks and dependent test compilation, so future baseline changes should be batched. Two command-entry mistakes cost under a second each. No full repository suite, formatter, static analysis, agent, or extra worktree was used.

### Current outcome

The cross-function global pointer-slot scenario now verifies both the machine-level Global DFG route and semantic may-provenance without conflating the slot address with its pointee. The full current `class_recovery` suite passes. The overall implementation goal remains active: most fixture-plan cases, service/Global DFG architecture gates, mutation replay, memory eviction, and 200k-function scale validation are not yet complete.
Report command transcription correction: the wrapper commands above were executed as `.\build.bat ` (without the leading space). The literal `\u005c` in the earlier ASCII-only append is a transcription artifact and was not part of the shell command.
## Execution update - 2026-10-16 06:21 UTC

### Timeline and implementation

Added a second global-memory stress case with two unrelated writers and one reader. It asserts that each writer independently reaches the reader LOAD as a may relation, that no direct SameObject or SameType fact joins the writers, and that a shared pointee-field read remains visible. Both explicit forward-slice routes are rendered. The global-memory transfer stage now has its own span, bounded counts, and one aggregate lifecycle log. Corrected the misleading `fixed_point_rounds` metric to `pointer_propagation_depth`; semantic snapshot schema v5 writes the corrected name and reads legacy schema v4. Added `maximum_address_expression_depth` so SSA address normalization does not consume the separate nested-pointer budget, and bounded pointer propagation now records a `pointer_transfer_depth` frontier at the cap.

### Problems and resolutions

- The first compile of the two-writer regression (about 31 seconds) failed because the test module had not imported `FunctionKey`; qualifying it as `recode::core::FunctionKey` fixed the test code.
- The first execution of the depth-limit fixture failed after compilation (about 32 seconds): pointer depth remained zero, the expected frontier was absent, and the field was not recovered. Inspection identified the cause: `maximum_pointer_depth` was also used as the recursion limit for the full SSA address-expression resolver. The resolver now uses its own `maximum_address_expression_depth`; the same regression passes and retains the field while stopping type propagation at depth one.
- Snapshot v4 compatibility is preserved by reading its legacy `fixed_point_rounds` field as the historical pointer-depth statistic, while new writes use schema v5 and `pointer_propagation_depth`.

### Validation

- `.\build.bat class_recovery --test --snapshot-mode=verify` passed the then-current complete suite (2.4 seconds).
- The first two-writer compile failed once on test-only type qualification; the corrected focused VERIFY passed (8.0 seconds).
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.GlobalSlotWriterAlternativesRemainMayAndSeparate:ClassRecoveryStress.LoopCarriedPointerPhiKeepsFieldEvidenceAndTerminates:ProgramSemanticModelMegaIntegration.* --snapshot-mode=verify` passed all selected cases and the telemetry attribute assertion (26.9 seconds including rebuild).
- The initial depth-cap test failed as described above; after introducing the independent address-expression bound, `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.PointerPropagationDepthLimitProducesFrontier --snapshot-mode=rewrite` passed (35.1 seconds including core contract recompilation) and generated both report views.
- The earlier focused snapshot migration test passed both the new global-slot alternatives and empty-model v4-to-v5 decode checks.
- Mermaid source for both global-writer routes and the capped-pointer frontier was manually inspected. Repository-wide or unrelated feature tests were not run.

### Performance and process reflection

From 06:11 to 06:21 UTC, approximately ten minutes elapsed. About 2.5 minutes were spent waiting across six build/test invocations; the rest was used for tracing source-to-destination report direction, inspecting the resolver and contracts, and correcting policy semantics. Three issues were exposed: one test compile error, one depth-budget coupling defect, and one initial assertion failure set; all were fixed and focused tests now pass. Snapshot REWRITE required a CMake reconfigure and contract recompilation. No formatter, static analysis, full repository suite, agent, or additional worktree was used.

### Current outcome

The tested global-memory route preserves competing may writers, reports its open execution-order frontier, and has bounded spans/logs. Pointer-transfer depth is now a real enforced budget independent from address-expression recursion. The full design remains incomplete: required S1/S2/S3 matrix, mutation replay M0-M21, multi-stratum solver, paged/evictable Global DFG storage, and the 200k-function release gate remain outstanding.

Command transcription note: as in the previous update, the literal `\u005c` sequence in the first command bullets represents the single PowerShell path separator; the actual command used was `.\build.bat ` without the leading space.
## Execution update - 2026-10-16 06:41 UTC

### Timeline and implementation

Fixed strength convergence in `services/class-recovery/src/class_recovery_service.cppm`. Tag propagation now records the strongest evidence seen for each `(tag, occurrence, context, seed, relation)` binding and re-enqueues it only when a later route improves the evidence. This prevents a short MAY route from hiding a stronger MUST route and still terminates because the four-level strength lattice can improve only finitely many times. Added `ClassRecoveryTagIntegration.StrongerAlternativeProofReachesDownstreamBindings`, which constructs the MAY-before-MUST fork and verifies the downstream binding reaches MUST.

### Problems and resolutions

- The previous visited set keyed only the binding identity, not evidence strength. Its first-arrival behavior made result strength depend on fact-row order and could propagate weaker evidence downstream after a stronger proof existed. Replaced first-arrival suppression with monotone strength relaxation and stable in-place result updates.
- The focused build initially spent most of its time regenerating C++ module dependencies because both the service and test module changed. The compile and focused CTest completed successfully; no snapshot rewrite was needed because this unit scenario emits no report.

### Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryTagIntegration.StrongerAlternativeProofReachesDownstreamBindings --snapshot-mode=verify ` passed (about 33 seconds including CMake/vcpkg checks, module rebuild, and focused CTest).
- The test checks an intentionally weaker edge is processed before the stronger alternative, then asserts the downstream result is MUST. A broader `class_recovery` VERIFY run is still required after this edit.
- No formatter, static analysis, or unrelated/full-project test suite was run.

### Performance and process reflection

From 06:35 UTC to 06:41 UTC, about six minutes elapsed. Roughly 33 seconds were spent in the build/test command; the remainder was spent inspecting the tag propagation contract and reasoning through the lattice order and repeated-work termination. One focused build was run. No agents, worktree conflicts, or duplicate edits occurred. A similar fix would be faster if tag proof paths already had a documented strength-order invariant and a dedicated rule-engine test helper.

### Current outcome

Tag overlays now converge to the strongest available proof independent of insertion order for each scoped relation binding, with a regression test. This is one correctness fix in the active PSM implementation; the analysis-owned target session, bounded graph leases/eviction, broader mandatory fixture matrix, mutation sequence, and scale gates remain outstanding.

## Execution update - 2026-10-16 07:03 UTC

### Timeline and implementation

Added an immutable Global DFG query target view to `GlobalDfgQueryPolicy` and made call-target snapshots and interprocedural resolver paths consume it. Static dispatch in class-recovery now builds this local view for call-binding work rather than replacing a service-wide target producer. The view is base-revision pinned, carries a stable session identity and local epoch, suppresses other analysis-owned rows for its queries, and leaves manually supplied targets/direct calls available. The Global DFG integration test uses three installed candidates to prove two independent views choose distinct effects, the default registry remains unchanged, and stale revisions return `conflict`.

The test exposed a Global DFG bug: when only an analysis-owned target source existed, a complete source row still inherited the raw indirect-call `unknown` state. The service now starts the producer-only union as closed and computes uncertainty from those rows; the regression verifies a complete target resolves without an unknown remainder.

Extended the Markdown report path to apply one query policy to call-graph rendering, local/interprocedural slices, and transparent value-flow traversal. Class-recovery report generation reconstructs that view from durable target facts, so reports now show the candidate target edge and its call-input traversal while also stating that the shared registry was not changed. Moved one historical model report before a later image mutation because query views correctly reject the old source revision.

### Problems and resolutions

- The first focused overlay test failed because a complete producer row still returned `residual_unknown_call_target`. Root cause was default `residual=true` being OR-ed with the producer row. The target-union initialization now reflects whether manual/direct evidence exists; the focused test passes.
- The class-recovery run initially reported only expected snapshot drift after shared-registry mutation was removed. Report contents were inspected before refreshing: the semantic report retains method A/B candidates, the raw query report shows the PSM-owned target view and call route, and the default service view remains unresolved. No unexpected DFG body changes were observed.
- Report query views rejected a historical model after the fixture advanced its machine-data revision. This is the intended stale-session check; the report is now generated while its pinned image revision is current.
- Two compile retries were required while adding the report query-policy parameter: one unqualified policy type and one attempt to order `FunctionKey` without a comparator. Both were corrected using the fully qualified type and an entry/entity comparator.

### Validation

- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgCallBoundary.* --snapshot-mode=verify ` passed (about 69 seconds including module rebuild).
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgCallBoundary.QueryTargetOverlaysAreIsolatedAndRevisionPinned --snapshot-mode=verify ` failed once in 18 seconds on the producer-only residual bug; after the fix the same focused test passed (2 seconds incremental). One intervening wrapper process exceeded the 30-second return window; its result handle was not retained, so the command was rerun synchronously and passed.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryStaticDispatchIntegration.DiscoversAndRetractsRelocationBackedVirtualTargets:ClassRecoveryStaticDispatchIntegration.ResolvesCallindThroughLocallyStoredVptr --snapshot-mode=verify ` built and executed both cases (about 38 seconds); after query-aware report rendering, both implementation assertions passed but seven reviewed report snapshots differ as expected. The VERIFY failure is not yet resolved; inspected diffs show expected session target edges, traversal routes, changed target revisions, and wording. Refresh and VERIFY remain required.
- A subsequent class-recovery attempt exposed two compile errors, both fixed. The latest focused run built and executed both tests (about 20 seconds); only expected snapshot comparisons failed.
- No formatter, static analysis, or full-project tests were run.

### Performance and process reflection

From 06:41 to 07:03 UTC, about 22 minutes elapsed. Roughly three minutes were spent waiting for builds/tests, including one run with a lost shell-session handle; most time went to tracing target revisions, inspecting report deltas, and threading one immutable policy through both query and rendering layers. Three focused suites/filters were run, with two failed test runs for a real residual-state defect and expected stale goldens, plus two compile retries. A shared helper that turns model target facts into a query view and a wrapper that preserves command-session metadata would reduce repeated mapping and avoid the one lost result handle.

### Current outcome

Analysis-owned targets are now isolated for resolver, slice, value-flow, and report queries, with explicit revision rejection and a regression for producer-only completeness. Class-recovery no longer publishes its static targets to the shared registry. The report snapshots need reviewed REWRITE/VERIFY, and the query overlay still lacks the design's context-qualified alternatives and durable service-level session/query contract. Paged body leases, multi-stratum fixed-point analysis, full context/guard model, broad stress fixture matrix, and scale validation remain incomplete.

## Execution update - 2026-10-16 07:13 UTC

### Timeline and implementation

Rechecked the analysis-owned Global DFG query overlay after the prior report changes. The isolated-view regression now also follows forward slices through two competing call-target views, proving the selected candidate's effects do not leak between query sessions. Full class-recovery and Global DFG snapshot suites initially reported only reviewed Markdown drift: the generated query-resolution prose now accurately describes ABI-selected stack inputs and reports with a PSM target view now disclose that view. Inspected representative diffs, rewrote the owning snapshots, and reran both suites in VERIFY mode.

### Problems and resolutions

- The first complete class-recovery VERIFY run failed 13 cases because expected reports still contained the pre-overlay text and omitted the analysis-owned target-view section. DFG and semantic assertions in those cases passed. Representative diffs showed only those intentional report changes; the owning snapshots were rewritten and verified.
- The first complete Global DFG VERIFY run failed nine report comparisons. Inspection showed the regenerated call-input explanation now names stack slots consumed by actual callee `LOAD`s, correcting an outdated statement that the table only displays caller memory sources. One legacy simple-class DFG report had the same wording change. Snapshots were updated through the standard REWRITE mode and independently verified.
- No implementation/test assertion failures remain in the affected complete test executables after snapshot verification.

### Validation

- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgCallBoundary.QueryTargetOverlaysAreIsolatedAndRevisionPinned --snapshot-mode=verify ` passed (2.1 seconds; test itself 0.04 seconds).
- `.\build.bat class_recovery --test --snapshot-mode=verify ` first completed build and test execution in 21.0 seconds but failed 13 stale snapshot comparisons; after review, `--snapshot-mode=rewrite` passed in 34.8 seconds and the subsequent VERIFY passed in 34.0 seconds.
- `.\build.bat global_dfg --test --snapshot-mode=verify ` first completed in 44.5 seconds and failed nine stale report comparisons; after review, `--snapshot-mode=rewrite` passed in 49.5 seconds and the subsequent VERIFY passed in 50.6 seconds. The Global DFG executable ran 136 cases; the final CTest target passed.
- The previous focused Global DFG call-boundary suite and class-recovery static-dispatch checks remain recorded in the 07:03 update.
- No formatter, static analysis, or unrelated/full-project suite was run.

### Performance and process reflection

From 07:03 to 07:13 UTC, about ten minutes elapsed. The test/build wrappers consumed roughly 3.2 minutes of wall time across seven invocations, with two calls requiring one bounded wait because they exceeded the command runner's 30-second initial return window. Investigation and diff review took most of the remaining time. Switching VERIFY/REWRITE modes repeatedly reruns CMake and vcpkg discovery; batching snapshot review by owning service reduced iteration count. No agent, worktree conflict, or duplicated implementation work occurred.

### Current outcome

Both directly changed C++ feature test targets now pass in snapshot VERIFY mode, and the query-overlay regression covers call graph, call resolution, forward slices, default-registry isolation, and stale revision rejection. This validates the current integration slice only. The larger acceptance gates in PSM milestones P0-P12—including context-qualified target proofs, complete automatic scenario coverage, SCC solving, memory eviction/persistence, Mermaid parser validation, and the L1-L11/200k-function scale lane—remain open and must be implemented before completing the goal.
## Execution update - 2026-10-16 07:18 UTC

### Timeline and implementation

Standardized analysis-target overlay rejection across Global DFG query families. Result-returning APIs (input summaries and contextual access searches) now return typed `invalid_argument` or `conflict` diagnostics. Slice and transparent value-flow APIs return stable incomplete reasons (`invalid_analysis_target_overlay` or `stale_analysis_target_overlay`) without traversing under an invalid view. Discriminator analysis follows the same partial-result contract. Updated the Core query-policy API docs and the Global DFG README to state the revision-pinning behavior.

Expanded `QueryTargetOverlaysAreIsolatedAndRevisionPinned` to exercise both malformed identity and stale revision across call snapshots, effective input summaries, backward/forward slices, backward/forward transparent value flow, contextual access queries, and discriminator analysis. The test clears the generic expected-target revision for these calls so it proves overlay validation itself.

### Problems and resolutions

- Before this change, snapshots and point resolvers rejected stale overlays, while slices and value-flow relied on generic target snapshot checks and could return inconsistent reason codes. Central validation now runs at each public query boundary before any overlay row is consumed.
- The test was designed to distinguish an overlay failure from the independent `expected_target_snapshot_version` precondition; clearing that precondition demonstrated the new stable overlay-specific behavior.
- No compile or logic test failures remained after the focused check.

### Validation

- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgCallBoundary.QueryTargetOverlaysAreIsolatedAndRevisionPinned --snapshot-mode=verify ` passed after the API-boundary change (16.6 seconds, including recompiling Global DFG and its test module).
- `.\build.bat global_dfg --test --snapshot-mode=verify ` passed the full Global DFG target (6.3 seconds wall clock; 136 GoogleTests, 4.38 seconds executable time).
- `.\build.bat class_recovery --test --snapshot-mode=verify ` passed the full class-recovery target (36.4 seconds including recompilation; all registered GoogleTests and snapshots passed).
- `git diff --check` and comment review are still pending for the final end-of-task audit. No formatter or static-analysis tool was run.

### Performance and process reflection

From 07:13 to 07:18 UTC, about five minutes elapsed. One focused test build and two complete feature checks consumed about one minute of active command time; one class-recovery build required a single bounded wait after the wrapper's 30-second return window. Most of the remaining time went to tracing which public query wrappers consume the shared policy and expanding coverage. No retries, setup failures, agent conflicts, or duplicate work occurred.

### Current outcome

Malformed and stale query-local target views now have one explicit contract across result, slice, context, discriminator, and bit-range APIs. Both directly affected service test suites pass. This is still an incremental slice of the active goal: target-context alternatives, broad S1/S2/S3 fixture coverage, iterative recursive summaries, spillable persistence and body eviction, and scale release gates remain unimplemented.
### 2026-10-16 07:31 UTC — Preserve legacy guard confidence while exposing typed-path coverage
- Investigation: adding typed CFG guard alternatives had changed the existing `GlobalDfgGuardResult.complete` calculation. That propagated through context filtering and caused `GlobalDfgDiscriminator.NestedTagHierarchy` to return two contexts where it previously returned one. The same change also altered report prose for unreachable blocks.
- Resolution: made typed route coverage an additive `typed_alternatives_complete` field. Restored the established meaning of `complete` and `precision` to the existing readable local guard; typed per-path confidence remains separately inspectable. Added the typed coverage attribute to `get_local_guard` telemetry and clarified the distinction in the Global DFG README.
- Validation pending: focused nested-tag, typed-guard, and unknown-branch tests, followed by full Global DFG and class-recovery snapshot verification.
### 2026-10-16 07:32 UTC - Verify the typed-path completeness contract
- Added direct assertions that a complete two-route branch reports `typed_alternatives_complete=true`, while unresolved BRANCHIND reports false. This distinguishes whether all typed routes were enumerated from the legacy readable guard's completeness.
- Validation commands and results:
  - `build.bat global_dfg --test --gtest_filter=GlobalDfgDiscriminator.NestedTagHierarchy:GlobalDfgLocalGraph.ReusedConditionStorageUsesTheReachingComparison:GlobalDfgLocalGraph.UnknownIndirectBranchKeepsGuardIncomplete --snapshot-mode=verify` passed; after the contract change, the dependency rebuild and test completed in about 68 seconds, then the final assertion-only rerun completed in 17.4 seconds.
  - `build.bat global_dfg --test --snapshot-mode=verify` passed once after implementation in 6.8 seconds; CTest ran the 136-case executable in 4.46 seconds.
  - `build.bat class_recovery --test --snapshot-mode=verify` passed once after the Core contract change; the build/test command took about 36 seconds and the executable took 0.17 seconds.
- No snapshot rewrites were needed. No formatter or static-analysis tools were run. Diff hygiene review is still pending.
## Execution update - 2026-10-16 08:01 UTC - Validate nested return relay and separate payload traversal

### Timeline and implementation

The S1.1 integration test now queries `resolve_call_output` independently at each nested callsite and verifies all three resolve to the leaf function's concrete `RAX` operation output with no unresolved alternative. Its backward transparent value-flow query also asserts the true route across the relay, rejects argument/return splicing, and retains an explicit incomplete frontier for the transit call whose ABI source has no persistent caller SSA value. The Global DFG traversal implementation now fixes the boundary role on each trace (`call_argument_binding` versus `call_effect`) and never composes a control-only `return_continuation` into payload flow. A `call_boundary_value_unmaterialized` frontier prevents transit-only ABI values from being reported as complete.

The focused test then drove a class-wide raw DFG report change. After inspection, its raw value-flow block contained only the nested return, leaf COPY, and one explicit external-input frontier. The initial full class-recovery VERIFY showed three stale reports with only expected query-aware target deltas: obsolete `call_target_residual_unknown` explanations disappeared, reducing frontiers in two semantic models; the third changed only its deterministic model digest. Reviewed and refreshed those snapshots, then reran VERIFY.

### Problems and resolutions

- A focused negative assertion exposed a real traversal bug: at shared CALL operation anchors the query spliced return flow to an unrelated ABI argument and emitted false reverse `RAX -> RCX` identities. The route-role invariant described above prevents this, and the regression asserts the precise expected transition count and unresolved frontier kind.
- One intermediate compile failed because the test used an unavailable `FunctionKey` symbol. Compared the optional function identity directly through the already-present function key, then rebuilt successfully.
- The class suite's first VERIFY had three report mismatches, not machine-graph/assertion failures. Their exact diffs showed only removal of stale target uncertainty and resulting model digests/counts. REWRITE and a separate VERIFY passed after review.

### Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryInterproceduralIntegration.RelaysOneObjectAcrossThreeNestedCallsWithoutTransitCopies --snapshot-mode=verify` passed after the final S1.1 snapshot review (about 32.1 seconds including target rebuild).
- `.\build.bat global_dfg --test --snapshot-mode=verify` passed the complete directly affected Global DFG suite (about 42.3 seconds including rebuilding the report and integration test modules; 136 GoogleTests).
- `.\build.bat class_recovery --test --snapshot-mode=verify` first failed in 2.4 seconds on three stale reports, with 22/25 tests passing; the three affected test bodies reached report-comparison assertions. After reviewing diffs, `.\build.bat class_recovery --test --snapshot-mode=rewrite` passed in about 33.5 seconds, and the required `.\build.bat class_recovery --test --snapshot-mode=verify` passed in about 31.8 seconds (25 GoogleTests).
- No full-project suite, formatter, or static-analysis run was performed. Snapshot-mode flips caused full CMake/vcpkg discovery and dependent module rescans; these were batched as a report milestone.

### Performance and process reflection

From 07:32 to 08:01 UTC, about 29 minutes elapsed. Build/test commands consumed roughly 140 seconds including three mode-switch configurations, with two calls requiring one bounded continuation after the runner's 30-second first return. Investigation of the boundary edge roles and generated report deltas took most of the remaining time. The deliberately failing traversal assertion was useful: it surfaced a production bug before accepting the report. No agents, parallel builds, worktree conflicts, or duplicated edits occurred. A reusable traversal invariant test at the Global DFG layer and a Mermaid parser check remain desirable; no Mermaid CLI/parser is currently installed in this worktree.

### Current outcome

The S1.1 relay case is fully green, its two Markdown views verify, and both the complete Global DFG and class-recovery targets pass in snapshot VERIFY mode. This is one mandatory fixture within a much larger plan, not completion of the goal. P0 baseline reconciliation, the full S1/S2/S3 fixture matrix, complete type/context/memory semantics, iterative recursive summary acceleration, spillable/evictable graph sourcing, binary persistence failure handling, Mermaid parser validation, compiler lane, and L1-L11/200k scale evidence remain open.
## Execution update - 2026-10-16 08:16 UTC - Report type-use facts and certainty regression coverage

### Timeline and implementation

Extended the semantic-model Markdown renderer with a dedicated `Type-use evidence` table. Each row now identifies the subject occurrence using its function and local operation/value identity, the interpretation category, bit width, evidence strength, context, and provenance occurrence. The analysis manifest includes the number of type-use facts. Guard strings are encoded for Markdown table cells so logical disjunctions cannot create accidental columns; field guard cells use the same escaping.

The unknown-CFG fixture now has report evidence for both uncertainty layers: a branch frontier at its BRANCHIND and a field frontier at the exact LOAD. The table shows data-pointer uses with `unknown` strength in the widened path. Reviewed the PHI-edge report delta and found a justified certainty improvement: both complementary known branch alternatives converge to the same load, so the field observation is `must` within the closed modeled path set. Added explicit assertions for that and the parallel-edge equivalent. Added an assertion that rendered disjunctions encode `||` as `&#124;&#124;`.

Reviewed generated-versus-baseline differences for all 17 semantic reports changed by these additions. The only removed facts were old count headings, unqualified frontier summaries replaced by operation-specific provenance, and the two conservative `may` field rows described above. The paired raw Global DFG reports changed only their analysis-view model IDs after the two model-strength changes.

### Problems and resolutions

- The first focused VERIFY failed only at the expected raw/semantic report comparisons; the changed machine assertions passed. The generated unknown-branch report showed two unknown-strength pointer-use facts and the exact branch/LOAD frontiers.
- A full VERIFY reported 15 stale snapshots after the renderer expansion; 11/26 test cases passed outright. Inspection showed no unexpected relation, route, or machine-layout changes. A filtered PHI rerun confirmed the two new `must` assertions and the Markdown escaping assertion, while only its baselines remained stale.
- Rewrote snapshots only after reviewing generated diffs, then reran the complete feature suite in VERIFY mode.

### Validation

- `.\\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.UnknownCfgAlternativesKeepFieldEvidenceUncertain --snapshot-mode=verify` compiled and ran in 21.1 seconds; failed at two expected stale report comparisons.
- `.\\build.bat class_recovery --test --snapshot-mode=rewrite` refreshed the reviewed output and passed all 26 tests in about 35.5 seconds, including CMake/vcpkg reconfiguration and a single bounded continuation after 30 seconds.
- `.\\build.bat class_recovery --test --snapshot-mode=verify` passed all 26 tests in about 33.3 seconds, also including the VERIFY-mode reconfiguration.
- The filtered four-case certainty/escaping run compiled and ran in 20.7 seconds; the unknown-CFG and loop cases passed, and the PHI cases reached only their expected stale snapshot comparisons. The subsequent full REWRITE/VERIFY includes these assertions.
- No full-project suite, formatter, or static-analysis run was performed. No Mermaid parser was run. `git diff --check` and full comment audit remain pending.

### Performance and process reflection

From 08:01 to 08:16 UTC, about 15 minutes elapsed. Approximately 145 seconds were spent in build/test commands across two CMake mode transitions and focused/full runs. The VERIFY-to-REWRITE-to-VERIFY cycle was intentionally batched at a report milestone; it is expensive because the wrapper reconfigures CMake and rescans dependencies when snapshot mode changes. Reviewing all report deletions and representative semantic/raw output took most of the remaining time. There were no retries caused by compilation, environment, or source conflicts; no agents or parallel worktrees were used. A focused report-diff utility that classifies changed snapshot rows would reduce future review time.

### Current outcome

The class-recovery test suite is green in snapshot VERIFY mode with 26 GoogleTests. Reports now expose type-use evidence and valid table cells; unknown CFG routes stay uncertain, while exhaustive known PHI alternatives can support a `must` access. The active implementation goal remains open. The design's larger P0-P12 gates, especially comprehensive S1/S2/S3 fixtures, materialized layout/type/hierarchy projections, iterative SCC summaries, bounded graph-body residency, persistence failure safety, Mermaid parsing, compiler-lowering validation, and L1-L11/200k scale evidence, are still outstanding.
## 2026-10-16 08:28 UTC - Preserve branch-specific interprocedural return guards

### Execution timeline

- Added exact source-to-guard assertions to `ClassRecoveryStress.InterproceduralChildReturnsKeepPointeeViewsSeparate`: the pointer copied from the child-field LOAD must carry the equality branch, while the unmodified receiver must carry the inequality branch.
- Tightened context assertions to identify only the `choose_next_or_self` call operation, then require two distinct call-return context IDs and guards at that precise boundary.
- Reviewed generated-versus-baseline report changes. The raw DFG report only received the current model identity. The semantic report now has separate return guards and context IDs instead of a joined disjunction duplicated across both results; this is the intended logic correction.
- Rewrote the two reviewed S1.4 report snapshots, then ran the same focused case in VERIFY mode.

### Implementation details

- Updated [`class_recovery_stress_tests.cppm`](../services/class-recovery/tests/class_recovery_stress_tests.cppm) with assertions that inspect concrete defining operations and discriminate the LOAD-derived result from the parameter-copy result.
- The production resolver change in [`global_dfg_service.cppm`](../services/global_dfg/src/global_dfg_service.cppm) takes the path condition from the concrete return definition after resolving an exit state that had joined sibling paths. This prevents both alternatives inheriting the same `A || !A` condition.
- Updated the paired snapshots in [`S1_4InterproceduralChildReturnViews.md`](../services/class-recovery/tests/reports/semantic_model/S1_4InterproceduralChildReturnViews.md) and [`S1_4InterproceduralChildReturnViews.md`](../services/class-recovery/tests/reports/global_dfg/interprocedural/S1_4InterproceduralChildReturnViews.md).

### Problems and resolutions

- Initial focused VERIFY failed at the two S1.4 report comparisons after all machine assertions completed. Inspection showed the intended resolver behavior change: one result is now guarded by `== 1`, the other by `!= 1`, and their invocation contexts have separate IDs. Reviewed and refreshed only those two baselines.
- Snapshot-mode transitions each reconfigured CMake and rebuilt the class-recovery target; this is wrapper behavior, not a compile or test failure.

### Validation

- `.\\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.InterproceduralChildReturnsKeepPointeeViewsSeparate --snapshot-mode=verify` before baseline refresh: test reached the report comparisons; both snapshots were stale as expected. Command took about 9.8 seconds.
- `.\\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.InterproceduralChildReturnsKeepPointeeViewsSeparate --snapshot-mode=rewrite`: passed 1/1 test and refreshed the two reviewed snapshots in about 75.4 seconds, including a single bounded continuation after 30 seconds.
- `.\\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.InterproceduralChildReturnsKeepPointeeViewsSeparate --snapshot-mode=verify`: passed 1/1 test in about 51.2 seconds, including the VERIFY-mode CMake reconfiguration.
- `git diff --check` completed successfully before the final report update; Git printed only its standard LF-to-CRLF working-copy notices. No Mermaid parser is installed in the environment, so diagram syntax validation remains open.
- The full class-recovery suite and the directly affected Global DFG suite have not yet been rerun after the resolver change.

### Performance and process reflection

This S1.4 slice took about 12 minutes wall-clock from the previous milestone. Focused test work itself took under a second; the two snapshot-mode transitions and dependent module rebuilds consumed about 127 seconds. The first patch application failed because its context combined two non-adjacent code regions; splitting it into smaller patches resolved that immediately. No package downloads, parallel workers, worktree conflicts, or duplicated implementation were involved. To reduce future reconfiguration time, keep each report-format or resolver snapshot refresh grouped with its VERIFY pass and use a temporary focused build configuration only if the project wrapper supports it without invalidating the preserved cache.

### Outcome and remaining work

S1.4 now proves concrete branch-to-return-value guard association, separate call-return contexts, separate parent/child field owners, and reports both backward and forward DFG/value-flow traversals. The focused case is green in VERIFY mode. The whole implementation objective remains active; the design's P0-P12 gates and broader Global DFG regression tests remain outstanding.
## 2026-10-16 08:35 UTC - Validate return-guard propagation across both services

### Execution timeline

- Ran the full 136-case Global DFG suite after the return-guard resolver fix. All machine assertions passed; two report baselines were stale because one recursive route became more precise and one traversal visited fewer redundant states.
- Added a guard assertion to the existing A -> B -> C -> A fixture. It requires the concrete RAX base result to retain `RCX == 0` and rejects the impossible conjunction with the same activation's `RCX != 0` path.
- Reviewed all four generated report changes across the raw recursion, nested-tag, and class-recovery mega fixtures. The recursion diff removed a contradictory branch; the nested-tag diff changed only state count with identical graph nodes/edges; class recovery removed the corresponding two impossible derived relations and renumbered later contexts.
- Rewrote the four reviewed baselines, then reran both complete suites in VERIFY mode.

### Implementation details

- The new regression assertion is in [`global_dfg_integration_tests.cppm`](../services/global_dfg/tests/global_dfg_integration_tests.cppm).
- The source fix remains in [`global_dfg_service.cppm`](../services/global_dfg/src/global_dfg_service.cppm), where return alternatives inherit the concrete reaching definition's guard after a joined exit-state query.
- Reviewed snapshots are under the two service-owned `tests/reports/` trees; no generated `build/` report was added to source control.

### Problems and resolutions

- The first complete class-recovery VERIFY had one expected stale semantic snapshot in the mega fixture. Reviewed diff showed two previously emitted recursive relations carried mutually contradictory predicates; those relations were correctly removed by the source fix.
- The first complete Global DFG VERIFY had two expected stale snapshots: the implicit recursion report now displays only the zero-case return guard, and a nested-tag traversal keeps the same 33 nodes/32 edges while reporting 231 rather than 241 visited states. Added a machine assertion for the former and refreshed both only after reviewing the diffs.
- An initial assertion spelling expected the report's hexadecimal constant form in the query result; resolver expressions use the canonical `const:0:8` form. The assertion was made tolerant of both stable renderings and then passed.

### Validation

- `.\\build.bat global_dfg --test --snapshot-mode=verify` before refresh: all 136 GoogleTests ran; 134 passed and the two failures were snapshot comparisons only. Elapsed test time was 5.17 seconds, build/reconfiguration about 44 seconds.
- `.\\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.ImplicitRecursionAcrossThreeFunctionsWithParameterAndReturn --snapshot-mode=verify` after adding the assertion: the new machine assertions passed; only the reviewed report baseline was stale. Each focused run took about 18.7 seconds including compilation.
- `.\\build.bat global_dfg --test --snapshot-mode=rewrite`: passed 136/136 and updated reviewed reports in about 53.8 seconds.
- `.\\build.bat class_recovery --test --snapshot-mode=rewrite`: passed 27/27 in about 30.5 seconds and updated its two affected baselines.
- `.\\build.bat global_dfg --test --snapshot-mode=verify`: passed 136/136 in about 56.8 seconds including the snapshot-mode CMake reconfiguration.
- `.\\build.bat class_recovery --test --snapshot-mode=verify`: passed 27/27 in about 30.2 seconds including target rebuild after reconfiguration.
- `git diff --check` passed; the only output was standard Windows line-ending notices. Mermaid CLI is not installed, so parser-level chart validation remains outstanding.
- No full-project `all` build/test, formatter, or static-analysis command was run. The two directly affected service suites were the narrowest meaningful regression set.

### Performance and process reflection

This regression-and-snapshot milestone took about seven minutes wall-clock. Four wrapper runs across two snapshot-mode transitions took roughly 171 seconds including CMake reconfiguration and module builds; the two test suites themselves ran in about 5.4 and 0.3 seconds. One additional focused Global DFG run took 18.7 seconds because it compiled the edited test module. Most remaining time went to reviewing the recursive route and report differences. The suite failures were report-only and were not hidden. No external packages, parallel agents, or worktree conflicts were involved. Keeping both service suites under one REWRITE configuration and one VERIFY configuration limited the CMake cache transitions to two.

### Outcome and remaining work

The new return-guard correctness behavior is covered at both the Global DFG resolver and semantic-model integration layers. The two full affected suites pass in VERIFY mode. The large design remains incomplete; no P0-P12 milestone is being declared complete by this slice.## 2026-10-16 08:43 UTC - Separate scalar input and output interpretations

### Execution timeline

- Added `SemanticTypeKind::boolean_value` as an append-only enum value, advanced the analyzer rule vocabulary to v5, and extended snapshot decoding and report rendering.
- Replaced the single arithmetic type classifier with separate input/output use categories. Comparisons now constrain operands as integer or float and results as Boolean; Boolean operators, integer/float conversion, and CBRANCH conditions receive their own roles.
- Added a low-P-code stress fixture with FLOAT_EQUAL, INT2FLOAT, FLOAT_TRUNC, integer arithmetic/comparison, Boolean XOR/negation, and a conditional branch. The test asserts result and operand evidence, rejects the old incorrect result types, round-trips Boolean evidence through the snapshot codec, and generates semantic-model and raw DFG reports.
- Audited generated-versus-golden reports before rewriting: 42 changed files corresponded to 21 paired report sets. For pre-existing reports, all semantic-model changes were confined to model/rule identity, the type-use count, and expected integer-to-Boolean or new Boolean-use rows; raw graph report changes were confined to the pinned model identity. No unexpected report lines were found.
- Refreshed the reviewed class-recovery snapshots and re-ran the full focused suite in VERIFY mode.

### Implementation details

- Updated [`class_recovery.cppm`](../core/contracts/class_recovery.cppm) with a stable appended Boolean interpretation kind and rule-set v5 default.
- Updated [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) to independently classify operand and result interpretation, including conversion direction and the CBRANCH condition operand.
- Updated [`semantic_snapshot_codec.cppm`](../services/class-recovery/src/semantic_snapshot_codec.cppm) and report label rendering to accept and display the new enum value.
- Added [`ScalarComparisonsProduceBooleanResultsAndTypedOperands.md`](../services/class-recovery/tests/reports/semantic_model/ScalarComparisonsProduceBooleanResultsAndTypedOperands.md) and its raw graph companion under `tests/reports/global_dfg/control_flow/`.
- Updated class-recovery README navigation and the stress-fixture test description.

### Problems and resolutions

- The first full VERIFY after the rule-version change reported stale snapshots in 19 of 28 GoogleTests. Machine assertions passed; all failures were the expected durable report differences from the changed rule/model identity and new Boolean evidence. A generated-versus-baseline audit found no unrelated report changes, after which the baselines were refreshed.
- The initial focused test run compiled and passed before the fixture was expanded with conversions and a branch. The expanded VERIFY run then failed only at the two new report comparisons because the checked-in first-use snapshot predated the final fixture; the reviewed snapshot refresh resolved it.
- Snapshot mode transitions triggered CMake/vcpkg reconfiguration and a dependency scan. Packages were already installed; no dependency downloads occurred.

### Validation

- `.\\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.ScalarComparisonsProduceBooleanResultsAndTypedOperands --snapshot-mode=verify` passed 1/1 test before fixture expansion in about 39.9 seconds including a bounded command continuation.
- The expanded focused VERIFY compiled and reached only its two expected stale report comparisons; all new machine, conversion, branch, and snapshot round-trip assertions passed. It took about 9.7 seconds.
- `.\\build.bat class_recovery --test --snapshot-mode=verify` before refresh ran 28 GoogleTests: 9 passed and 19 failed only at expected stale report comparisons. The executable test phase took 0.24 seconds; the wrapper run was under 3 seconds.
- `.\\build.bat class_recovery --test --snapshot-mode=rewrite` passed the complete executable and refreshed reviewed snapshots. Wrapper wall time was about 33.7 seconds, including CMake/vcpkg reconfiguration and compilation; the CTest phase took 0.35 seconds.
- `.\\build.bat class_recovery --test --snapshot-mode=verify` passed the complete executable (28/28). Wrapper wall time was about 33.5 seconds, including the mode-switch reconfiguration; CTest took 0.26 seconds.
- Report audit compared every generated Markdown file against its owning baseline. Exactly 42 paired files changed; all pre-existing semantic changes were the new Boolean evidence/rule identity and all pre-existing raw DFG changes were the pinned model identity. The new fixture's operation and CFG reports were manually inspected; no Mermaid parse errors were visible. No external Mermaid parser was installed.

### Performance and process reflection

This scalar typing slice took approximately 28 minutes wall-clock from the preceding 08:35 UTC milestone to 08:43 UTC as measured from milestone timestamps; editing and report review occupied most of that interval. Three relevant build/test validations were performed after the first compile, plus two full-suite snapshot-mode runs. The test executable itself remained below 0.4 seconds; wrapper reconfiguration/build overhead was approximately 67 seconds for rewrite plus verify, with an additional 9.7-second focused compile. The first report audit used a permissive whitelist and produced 283 false-positive changed-line classifications; a narrower second audit correctly found zero unexpected changes among existing reports. No agents, worktree conflicts, retries caused by code, or package downloads occurred. A dedicated semantic snapshot-diff classifier would make rule-version migrations faster to review.

### Outcome and remaining work

The service no longer reports comparison results as integer or floating-point values, conversion input and output roles are distinct, Boolean operators and CBRANCH conditions are represented, and the new enum survives snapshot persistence. The focused class-recovery suite passes in VERIFY mode. This completes one scalar-type correctness slice, not P5 as a whole; type-variable constraints, pointer/pointee alternatives, field type projections, nested closure, the remaining P0-P12 acceptance gates, and large-scale validation remain open.

## Execution update - 2026-10-16 09:22 UTC - Compose exact packed read and write ranges

### Timeline and implementation

- Composed exact Global DFG bit-range transitions across multi-operation paths instead of treating each edge as a complete memory projection. Forward LOAD projections now retain precise read lanes after shifts, masks, extracts, and exact INSERT placement. Reverse STORE projections map each written lane back to its actual input value and preserve untouched source ranges.
- Kept computed arithmetic as `computed_dependency`; the new projections never upgrade a computed `+1` or floating multiply into exact identity. Added external-memory-boundary handling so an unavailable previous STORE does not erase a valid observed read-to-write lane route.
- Expanded the unaligned 16-bit fixture to assert adjacent `[0,3)`, `[3,10)`, and `[10,16)` lanes for reads and writes, exact SSA value ownership, the computed `+1`, and the exact INSERT placement. Added a regression assertion that a root-level global-slot writer without any caller remains an explicit `no_caller_for_implicit_entry` frontier.
- Advanced the semantic rule identity to v7, made reports distinguish logical lane width from the wider Low P-code carrier width, and sorted lane rows from low to high. Updated source/test READMEs and all reviewed paired semantic/raw reports.

### Problems and resolutions

- The first 29-case VERIFY ran 9 tests successfully and failed 20 only at stale report snapshots. Auditing 44 generated reports found no missing baselines; after normalizing model/rule identities, all 22 raw Global DFG reports had no residual differences. Seven semantic reports had intentional packed-lane, source-boundary, statistics, or field-order changes; the remaining semantic changes were limited to model/rule identity and the updated range-composition explanation.
- Review exposed that the new backward write query can reach an uncalled function-entry parameter. That is a real unresolved whole-program input and should remain a frontier, unlike an absent previous memory STORE, which is an external memory seed. Updated the distinction and the frontier explanation, then asserted the uncalled-writer case.
- A first report-audit script used `System.IO.Path.GetRelativePath`, unavailable in the installed Windows PowerShell runtime. Replaced it with a root-prefix-relative path calculation. An initial attempt to locate the test binary used the wrong build path; the supported wrapper supplied the correct target path.
- The task report contained one legacy CP1252 em dash byte that made it invalid UTF-8. Replaced that byte with its UTF-8 encoding before appending this update. Mermaid CLI and the Node `mermaid` package are not installed; parser-level Mermaid validation remains outstanding.

### Validation

- `git diff --no-index` review of the seven residual semantic reports confirmed: the constructor report only reorders one read/write pair; the global-pointer and global-slot reports add explicit uncalled-input frontiers; the mega and XMM reports add the selected lane and computed multiplier edges; the unaligned report replaces incorrect `[3,16)`/wide-carrier lanes with exact adjacent ranges. The remaining residual report diffs were the intended report statistic/explanation updates. No residual changes remained in raw DFG report bodies after normalizing the pinned model identity.
- `\.\build.bat class_recovery --test --snapshot-mode=verify` before refreshing snapshots: 29 tests ran; 9 passed and 20 failed only at expected generated-report comparisons (8.1 seconds wrapper time).
- `\.\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.GlobalPointerSlotTransfersObjectProvenanceAcrossFunctions --snapshot-mode=verify` after adding the no-caller assertion: machine assertions passed; the two expected report comparisons were stale (36.8 seconds including compile).
- `\.\build.bat class_recovery --test --snapshot-mode=rewrite`: 29/29 passed and refreshed 44 report snapshots (50.5 seconds total, including CMake reconfiguration and module builds; CTest took 0.87 seconds).
- `\.\build.bat class_recovery --test --snapshot-mode=verify`: 29/29 passed (45.7 seconds total, including snapshot-mode reconfiguration and module builds; CTest took 0.87 seconds).
- Final report audit found 44 generated reports, zero remaining baseline differences, and zero unbalanced code fences. `git diff --check` passed; only standard Windows line-ending notices were emitted.
- The direct binary-path probe failed in 0.6 seconds because it omitted `services/class-recovery/tests/`. The first PowerShell audit failed in 1.4 seconds due to the unsupported relative-path API; both were tooling mistakes and were corrected without source changes.

### Performance and process reflection

This slice took about 23 minutes from the preceding 08:59 UTC activity marker to 09:22 UTC. Focused code/test compilation and the two full rewrite/verify wrapper runs accounted for about 169 seconds of command wall time; the two full test executions were each under one second. Report inspection and path-composition reasoning took most of the remaining time. Snapshot reconfiguration rebuilt the shared report-snapshot target and class-recovery test modules; this cost was expected for the VERIFY/REWRITE transition. No package download, parallel work, or worktree conflict occurred. A reusable report audit using relative paths supported by Windows PowerShell would avoid the short failed audit attempt.

### Current outcome

Exact packed read/write projection now handles the tested unaligned and SIMD lanes, keeps arithmetic as computed influence, and records genuinely unresolved entry inputs. The class-recovery suite is green at 29/29 with snapshots verified. This completes only the packed-range projection slice. P0-P12 remain open, including wide-copy/multi-consumer gates, broader contextual/type/layout solving, recursive call/memory SCC summaries, graph-body eviction, the complete S1/S2/S3 matrix, and L1-L11/200k-scale measurements.

## Execution update - 2026-10-16 09:41 UTC - Normalize nested memory addresses and trace a narrow reread

### Timeline and implementation

- Added an independent packed integration module/test for an eight-byte LOAD and STORE, low/high four-byte SUBPIECE consumers, floating and integer computations, and a later four-byte read of the copied upper half. The fixture now computes that read address as `(p + 0x20) - 4`, while the preceding wide STORE writes at `p + 0x18`.
- The test exposed that Global DFG address normalization only followed one `INT_ADD`. Extended the bounded normalizer to fold nested constant `INT_ADD` and `INT_SUB` chains, sign-extend constants according to their Low P-code width, check signed accumulation overflow, and retain an opaque address when the expression exceeds its supported shape/depth.
- Added assertions that the reread normalizes to the same receiver base at byte offset `0x1c`, and that backward transparent value flow maps source bits `[32,64)` of the eight-byte payload to destination bits `[0,32)` of the four-byte read through the exact STORE witness. The route correctly terminates at an explicit unresolved source frontier for the earlier LOAD, whose incoming memory is not supplied by the fixture.
- Added the wide-copy semantic/raw Markdown snapshots and refreshed the existing RBP stack-alias report. Its only semantic change is that stores previously printed as a temporary `unique` slice now render as the resolved `[RBP - 0x20]` range. Updated the Global DFG source-module README with the bounded address-folding behavior.

### Problems and resolutions

- The first new-test compile used helper functions that were private to a neighboring C++ module. Replaced those imports with documented local lookup helpers; the focused test then compiled and passed.
- The first attempt to assert the store-to-reread route failed because the Global DFG kept the nested address as a different base and reported an unresolved memory-content frontier. This was a real address-normalization gap, not an expected snapshot difference; the builder fix enabled the exact overlapping memory fragment and the route assertion then passed.
- A follow-up compile spent about 78 seconds rebuilding the changed Global DFG module before discovering that GoogleTest's `EXPECT_EQ` macro split a braced `StorageLocation` expression at its commas. Replaced that comparison with separate base-space/offset/width assertions. No source behavior change was needed for this compile correction.
- The first full Global DFG VERIFY after the address change found one stale report snapshot. Reviewed its complete diff: only the two expected RBP-relative store labels changed from `u_40:8` to `[RBP - 0x20]`; all machine assertions passed. Refreshed that one baseline, then the full suite passed.
- Mermaid CLI and the Node Mermaid parser remain unavailable in this worktree. The new traversal blocks were manually reviewed for balanced fences, unique node identifiers, escaped range delimiters, and the exact STORE witness; parser-executable validation remains outstanding.

### Validation

- `\.\build.bat class_recovery --test --gtest_filter=ClassRecoveryPackedIntegration.PreservesWideWordCopyAndReportsSubpieceFieldLanes --snapshot-mode=verify` initially failed at compile time in 4.8 seconds because the selected helper functions were not exported from the neighboring module. After adding local helpers, the same focused VERIFY compiled and passed (1/1 CTest executable, about 9.9 seconds).
- The first focused route assertion failed (1/1 test) before the Global DFG fix, demonstrating the missing nested-base route. After the fix, one compile failed after about 77.8 seconds due to the macro/braced-initializer issue; after correcting the assertion, focused VERIFY reached only the expected stale report comparisons (about 10.6 seconds), with the address and exact memory-route assertions passing.
- `\.\build.bat class_recovery --test --gtest_filter=ClassRecoveryPackedIntegration.PreservesWideWordCopyAndReportsSubpieceFieldLanes --snapshot-mode=rewrite` passed and refreshed the reviewed new snapshots (about 43.4 seconds including snapshot-mode reconfiguration and module builds; test phase 0.47 seconds). The matching VERIFY passed after switching mode back (about 38.6 seconds; test phase 0.17 seconds).
- `\.\build.bat class_recovery --test --snapshot-mode=verify` passed the full class-recovery target (1/1 CTest executable; test phase 0.30 seconds).
- `\.\build.bat global_dfg --test --snapshot-mode=verify` first ran all 136 GoogleTests: 135 passed and one failed only on the reviewed RBP-label snapshot (wrapper command about 47.7 seconds; CTest 6.87 seconds). `\.\build.bat global_dfg --test --gtest_filter=GlobalDfgBoundaryIntegration.ReusedFifthArgumentSlotsFollowRbpFrameAliases --snapshot-mode=rewrite` refreshed the single expected report (about 47.4 seconds, including CMake/vcpkg reconfiguration). The final full Global DFG VERIFY passed all 136 tests (about 49.4 seconds wrapper time; CTest 5.63 seconds).
- Re-ran `\.\build.bat class_recovery --test --snapshot-mode=verify` after the final Global DFG verification/build; it passed (about 30.9 seconds including the affected module rebuild; CTest 0.31 seconds).
- The generated wide-copy reports were reviewed: the semantic report records offsets `+0x10`, `+0x18`, and `+0x1c`, and the raw report shows the exact backwards `[32,64) -> [0,32)` memory route through the wide STORE followed by the external-source frontier. No new semantic inference upgrades arithmetic to exact identity.

### Performance and process reflection

From the prior 09:22 UTC milestone to this update took about 19 minutes wall-clock. Investigation and report review took roughly 7 minutes, source/test edits about 5 minutes, and build/test commands about 6 minutes total; roughly 2.5 minutes of explicit waiting occurred while the wrapper rebuilt changed C++ modules. Snapshot-mode changes each caused a broad CMake dependency scan and rebuilt the owning integration target; this was expected but costly. The 136 Global DFG tests themselves took 6.87 seconds on the first run and 5.63 seconds on final VERIFY; the class-recovery executable took under 0.4 seconds per full run. One compile failed late after a long dependency rebuild because of a test macro parsing issue, and the first verify required an intentional snapshot refresh. There were no package downloads, agent/worktree conflicts, or duplicated parallel edits. Keeping the snapshot mode stable until a group of report changes is reviewed, and avoiding rebuild-triggering assertions until the fixture compiles, would make a similar slice faster.

### Outcome and remaining work

The service now preserves object-relative offsets across the tested nested add/subtract chain and Global DFG can traverse a narrow reread back through a wider same-function STORE with exact bit-range provenance. The new packed/wide-copy reports verify, and both affected full test suites pass. This is a focused P4/P6 correctness improvement, not completion of either milestone: general affine/indexed addresses, alias and epoch semantics, streaming range cursors, multi-consumer demand, and the remaining P0-P12 requirements are still open. The active goal remains incomplete.

## Execution update - 2026-10-16 09:51 UTC - Preserve structured frontier coordinates

### Timeline and implementation

- Extended `SemanticFrontier` with an optional generation-local context handle and an optional half-open bit interval. The occurrence and object-group handles remain the primary source anchors; new coordinates use the existing `UINT32_MAX`/empty sentinels when unsupported or ambiguous.
- Added a final enrichment pass that correlates each frontier with already-collected field, relation, type-use, and context rows. It only assigns context/range when the candidate set has exactly one value; separate invocation or range alternatives remain unset.
- Advanced the deterministic model identity domain and JSON snapshot schema to v6. The decoder continues to accept schemas 2-5, mapping their absent frontier coordinates to the explicit sentinels. The codec validates context indexes and nonempty ranges.
- Updated semantic report frontiers to show `context Cn` and `bits [begin,end)` where present. Added a guarded-fixture round-trip test plus invalid-context and reversed-range checks. Updated the class-recovery source README.

### Problems and resolutions

- The first full VERIFY after the identity/schema change failed 21 integration tests at report-snapshot comparisons. All reported mismatches were golden reports retaining the old v5 model identity and, for semantic reports, the newly exposed frontier coordinates. The machine assertions and snapshot codec tests passed; this was a reviewed expected artifact change, not a DFG or class-recovery regression.
- Compared all 46 generated reports against their baselines. After normalizing only model identities and the newly added frontier context/range suffixes, zero unrelated differences remained. A separate diff review of five semantic reports confirmed the new coordinates described the unique call context and ranges already present in their supporting field/relation rows.
- Refreshed the reviewed snapshots with the owning test's REWRITE mode, then reran VERIFY successfully.

### Validation

- `\.\build.bat class_recovery --test --gtest_filter=ClassRecoverySnapshotTest.PreservesContextAndBitRangeOnStructuredFrontiers --snapshot-mode=verify`: passed (one selected GoogleTest; 39.7 seconds total including dependency scan/build; CTest 0.09 seconds).
- `\.\build.bat class_recovery --test --snapshot-mode=verify` before snapshot refresh: failed only the expected stale report comparisons (31 GoogleTests, 10 passed and 21 report comparison failures; 2.35 seconds wrapper time, CTest 0.22 seconds).
- Complete report-diff audit: 46 generated reports, zero missing baselines; after normalizing the intentionally changed model identity and frontier coordinate fields, zero residual differences.
- `\.\build.bat class_recovery --test --snapshot-mode=rewrite`: passed all 31 GoogleTests and refreshed the reviewed semantic/raw report set (54.3 seconds including snapshot-mode reconfiguration/build; CTest 1.54 seconds).
- `\.\build.bat class_recovery --test --snapshot-mode=verify`: passed all 31 GoogleTests against the refreshed baselines (55.7 seconds including snapshot-mode reconfiguration/build; CTest 0.73 seconds).
- No full Global DFG rerun was needed: this slice changed only Core class-recovery contracts, its snapshot codec, report rendering, and class-recovery tests; the directly dependent Global DFG behavior is unchanged.

### Performance and process reflection

This slice took about 6 minutes wall-clock from the 09:45 UTC investigation marker to the 09:51 UTC completion marker. Investigation/report audits took about 90 seconds; code/test editing took about 90 seconds; the three build/test commands accounted for approximately 150 seconds, with around 100 seconds spent waiting for two snapshot-mode reconfigurations and rebuilds. The pre-refresh full VERIFY was intentionally run once to expose the exact report deltas; both full snapshot modes rebuilt the owning test target because the cache mode changed. No agent, worktree conflict, package download, or duplicated edit occurred. Keeping a dedicated artifact-only verifier that does not rebuild the test binary when switching VERIFY/REWRITE would reduce this repeated wrapper cost.

### Current outcome and remaining work

Frontier rows now retain and render unique context/range provenance, durable snapshots preserve it, and ambiguous cases do not acquire invented coordinates. The owning class-recovery suite is green at 31/31 in VERIFY mode. This does not complete the active objective. G05 streaming continuation/cursors and batch roots, G02 graph-body eviction/leases, G06 recursive shared summary solving, G07 general symbolic memory/alias epochs, P5/P7/P8/P10, the full S1/S2/S3/M0-M21 matrix, and L1-L11/200k scale validation remain open.

## Execution update - 2026-10-16 09:55 UTC - Verify frontier telemetry and legacy schema behavior

### Timeline and implementation

- Added a bounded `class_recovery.frontier_coordinate_count` attribute to the model-build span and structured completion log. The count includes only frontiers with an assigned context or bit interval.
- Extended the guarded unknown-CFG integration test to require that its field frontier retains the exact field context while the build remains partial, and that the span reports at least one qualified frontier.
- Extended the schema-v6 round-trip test with a schema-v5 compatibility decode; legacy decoding preserves the frontier but uses the explicit unset context/range values. The same test rejects invalid context handles and reversed bit intervals.
- Updated the tests README with the context-qualified frontier coverage.

### Problems and resolutions

- The first telemetry assertion expected a positive coordinate count in the separate complete round-trip fixture, which intentionally has no generated frontiers. That focused test failed at the assertion after compiling successfully (about 43 seconds total; CTest 0.13 seconds). Moved the positive-count check to the partial unknown-CFG fixture and kept the complete fixture's expected count at zero.
- The combined focused run initially needed the modified test modules rebuilt; after moving the assertion, both structured snapshot and unknown-CFG telemetry tests passed.

### Validation

- `\.\build.bat class_recovery --test --gtest_filter=ClassRecoverySnapshotTest.PreservesContextAndBitRangeOnStructuredFrontiers --snapshot-mode=verify`: first run failed only the incorrect positive-count expectation (43 seconds including the service/test rebuild; test failure 0.13 seconds).
- `\.\build.bat class_recovery --test --gtest_filter=ClassRecoverySnapshotTest.PreservesContextAndBitRangeOnStructuredFrontiers:ClassRecoveryStress.UnknownCfgAlternativesKeepFieldEvidenceUncertain --snapshot-mode=verify`: both selected tests passed (24.8 seconds including test rebuild; CTest 0.10 seconds).
- `\.\build.bat class_recovery --test --snapshot-mode=verify`: all 31 GoogleTests passed with report baselines verified (2.7 seconds wrapper time; CTest 0.25 seconds).

### Performance and process reflection

This follow-up took about 3 minutes from 09:51 to 09:55 UTC. The source adjustment and fixture audit took about one minute; compiler dependency scans/rebuilds took roughly 70 seconds; two focused checks and the full suite took under one second of CTest time. One failed test assertion was due to checking the wrong fixture, not production behavior. No report rewrite was needed because telemetry does not appear in golden Markdown. Choosing the partial fixture for positive instrumentation assertions before compiling would have avoided one rebuild.

### Current outcome

Structured frontier coordinates now have build-span/log observability, schema-v5 migration is covered, and the complete class-recovery VERIFY suite remains green at 31/31. The active goal and the major G02/G05/G06/G07/P5/P7/P8/P10/P11/P12 acceptance work remain incomplete.

## Execution update - 2026-10-16 09:56 UTC - Finish frontier migration and telemetry checks

### Timeline and implementation

- Documented the generation-local/unset-sentinel invariant on [`SemanticFrontier`](../core/contracts/class_recovery.cppm). The service logs and spans now expose the bounded number of frontiers that have at least one qualified coordinate in [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm).
- Added schema-v5 compatibility and typed telemetry assertions to [`class_recovery_tests.cppm`](../services/class-recovery/tests/class_recovery_tests.cppm), and asserted real field-frontier coordinates in [`class_recovery_stress_tests.cppm`](../services/class-recovery/tests/class_recovery_stress_tests.cppm). Updated [tests README](../services/class-recovery/tests/README.md) and [source README](../services/class-recovery/src/README.md).

### Problems and resolutions

- One focused test initially failed because it expected a qualified frontier in a complete fixture that produces no frontier. The assertion now expects zero there; the partial unknown-CFG fixture checks the positive count and matching field context.
- The only remaining `git diff --check` output is Git's LF-to-CRLF warning for previously modified Global DFG artifacts. A direct whitespace audit of all eight touched/new task files found zero trailing-whitespace violations.

### Validation

- `\.\build.bat class_recovery --test --gtest_filter=ClassRecoverySnapshotTest.PreservesContextAndBitRangeOnStructuredFrontiers --snapshot-mode=verify`: the first attempt compiled but failed the mistaken telemetry expectation (about 43 seconds including rebuild; CTest 0.13 seconds).
- `\.\build.bat class_recovery --test --gtest_filter=ClassRecoverySnapshotTest.PreservesContextAndBitRangeOnStructuredFrontiers:ClassRecoveryStress.UnknownCfgAlternativesKeepFieldEvidenceUncertain --snapshot-mode=verify`: both tests passed (24.8 seconds including test-module rebuild; CTest 0.10 seconds). This checks schema-v5 fallback, schema-v6 context/range round trip, invalid handle/range rejection, a real context-qualified unknown-CFG frontier, and the span attribute.
- `\.\build.bat class_recovery --test --snapshot-mode=verify`: all 31 GoogleTests passed (2.7 seconds wrapper time; CTest 0.25 seconds).
- Direct trailing-whitespace audit: zero violations. `git diff --check`: no whitespace errors; only existing Windows line-ending notices.

### Performance and process reflection

This update covered roughly one minute after the preceding 09:55 UTC milestone. The focused rebuild took about 25 seconds; both focused cases took 0.10 seconds, and the full class-recovery executable took 0.25 seconds. One incorrect test expectation cost about 43 seconds and was corrected by moving the assertion to the fixture that actually creates a partial frontier. No unrelated build, agent, or worktree activity occurred.

### Current outcome

The class-recovery contract, snapshot migration, reports, and telemetry agree on which frontier coordinates are proven. The class-recovery suite remains green at 31/31. Goal status remains active; the architectural scale, cursor, solver, memory-model, and full fixture-matrix requirements are still outstanding.

## Execution update - 2026-10-16 10:00 UTC - Add body-replacement evidence retraction fixture

### Timeline and implementation

- Completed the announced M11 mutation slice in [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm). One function keeps the same key and entry while its only memory read changes from `+0x08` to `+0x10`; the test verifies new graph revision/content identity, rejects the old graph revision handle, removes stale `+0x08` field evidence from the replacement model, and retains the old immutable model unchanged.
- Added an independent Global DFG and semantic-service replay of the final replacement snapshot. Its canonical model identity must match the mutation result, checking fresh-rebuild equivalence for this bounded scenario.
- Added semantic and raw DFG snapshots at [BodyReplacementRetractsOldFieldEvidence.md](../services/class-recovery/tests/reports/semantic_model/BodyReplacementRetractsOldFieldEvidence.md) and [BodyReplacementRetractsOldFieldEvidence.md](../services/class-recovery/tests/reports/global_dfg/control_flow/BodyReplacementRetractsOldFieldEvidence.md). The semantic view shows only the active `+0x10` read; the raw view grounds it in the replacement Low P-code and its address-to-LOAD traversal.
- Updated the [class-recovery test guide](../services/class-recovery/tests/README.md) to describe the mutation and its two generated report views.

### Problems and resolutions

- A first attempt to inspect the generated reports used an unescaped `+` in a regular expression and `rg` rejected it before reading files. Re-ran the inspection with direct file reads; both generated snapshots were present and their Low P-code, field offset, graph revision, and traversal route agreed.
- The initial mutation test did not yet include the plan's fresh-rebuild comparison. Added an independent service replay and canonical identity equality assertion before the final focused run.

### Validation

- `\.\build.bat class_recovery --test --gtest_filter=ClassRecoveryMutationTest.ReplacingBodyRetractsOldFieldEvidence --snapshot-mode=verify`: passed first with the mutation assertions (10.5 seconds wall time; CTest 0.12 seconds) and passed again after adding fresh-rebuild equivalence (12.8 seconds wall time; CTest 0.12 seconds). The first run created both missing golden reports under the configured VERIFY first-use behavior; the second run verified them.
- Manually inspected both new report files. The semantic model contains exactly one four-byte read at owner offset `+0x10`; the raw graph shows `INT_ADD(RCX, 0x10)` feeding the four-byte `LOAD`, and the traversal continues from the computed address to the read value and return register.
- `git diff --check`: no whitespace errors; Git printed only the existing LF-to-CRLF notices for modified Global DFG files.
- An initial inspection command failed because its regular expression treated `+` as a repetition operator; this was an inspection-command error, not a source or test failure.

### Performance and process reflection

From the 09:56 UTC milestone, this slice took about four minutes wall time. Source review/report inspection took roughly 90 seconds; the two focused builds took 10.5 and 12.8 seconds, including a single test-module rebuild; CTest execution took 0.12 seconds per run. The first command retry was avoided by re-running the inspection with a corrected pattern. No broad class-recovery suite was rerun in this slice because the previous milestone had already passed it at 31/31 and this change was confined to one stress test; a full VERIFY run is the next validation step.

### Current outcome

M11 now has a passing end-to-end regression for unique stale field evidence, immutable prior snapshots, and fresh-rebuild identity equivalence, plus reviewed semantic and raw graph reports. This is one bounded mutation gate only; the complete M0-M21 sequence, shared-support retraction, candidate/target mutations, atomic publication, scale gates, and the design-plan acceptance criteria remain incomplete. The goal remains active.

## Execution update - 2026-10-16 10:03 UTC - Verify independent-support retraction

### Timeline and implementation

- Added fixture-plan M12 in [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm): the original body contains two independent four-byte LOADs at `+0x20`; the replacement retains one `+0x20` load and introduces `+0x38`.
- Assertions count raw support rows by byte offset and width in both immutable generations. They verify the old model retains two `+0x20` supports, the current model retains exactly one, and the new `+0x38` row exists. A clean Global DFG and PSM reconstruction of the final body must produce the same canonical model identity.
- Added reviewed semantic and raw graph reports at [RemovingOneFieldSupportRetainsOtherObservation.md](../services/class-recovery/tests/reports/semantic_model/RemovingOneFieldSupportRetainsOtherObservation.md) and [RemovingOneFieldSupportRetainsOtherObservation.md](../services/class-recovery/tests/reports/global_dfg/control_flow/RemovingOneFieldSupportRetainsOtherObservation.md). Both show exactly two current memory accesses at offsets 32 and 56; the raw Low P-code has matching `INT_ADD` and four-byte `LOAD` operations, and the semantic model has one row for each access.
- Updated [test documentation](../services/class-recovery/tests/README.md) to mention M11/M12 and independent cold-rebuild comparisons.

### Problems and resolutions

- No source or golden failure occurred. The first documentation patch had a stale context line after the earlier README edit; re-read the exact paragraph and applied the narrow correction.
- The focused run created the two absent baselines in VERIFY's documented first-use mode. I inspected both files and reran the full suite in VERIFY after generation.

### Validation

- `\.\build.bat class_recovery --test --gtest_filter=ClassRecoveryMutationTest.RemovingOneFieldSupportRetainsOtherObservation --snapshot-mode=verify`: passed (10.4 seconds wrapper time; CTest 0.11 seconds).
- `\.\build.bat class_recovery --test --snapshot-mode=verify`: passed after all 33 currently registered cases were built; wrapper 2.4 seconds and CTest 0.26 seconds, with no rebuild required. A prior full VERIFY after M11 also passed (10.6 seconds; CTest 0.61 seconds, including project reconfiguration).
- Inspected the semantic and raw Global DFG reports against their source Low P-code. Both show only the active replacement body's `+0x20` and `+0x38` accesses; no stale second `+0x20` observation appears in the new model.
- `git diff --check`: no whitespace errors; only the pre-existing Git LF-to-CRLF notices on unrelated modified Global DFG files.

### Performance and process reflection

This milestone took about three minutes after 10:00 UTC. The fixture and report inspection took about 100 seconds, the focused compile/test took 10.4 seconds, and the full no-op build plus suite took 2.4 seconds (0.26 seconds inside CTest). The documentation patch needed one context retry. No clean build or unrelated validation was run. The currently green suite is a focused service suite and does not validate the still-unimplemented large stress-plan matrix.

### Current outcome

M11 and M12 now cover unique support removal, independent support retention, immutable prior generations, and fresh-rebuild identity for their final snapshots. Their reports are checked in and VERIFY passes. This does not complete P5/M11-M21 or any release gates; contextual support dependencies, dynamic target changes, bounded traversals, persistence/atomic publication, full S1/S2/S3 coverage, and scale tests remain open. The goal remains active.

## Execution update - 2026-10-16 10:05 UTC - Strengthen M12 ownership assertions

### Timeline and implementation

- Added explicit checks that the retained `+0x20` row and new `+0x38` row share the same object group, and that the surviving observation remains MUST-strength. Documented the local count helper's role and parameters in [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm).
- Confirmed the executable currently registers 33 GoogleTests with `class_recovery_tests.exe --gtest_list_tests`.

### Validation

- Re-ran `\.\build.bat class_recovery --test --gtest_filter=ClassRecoveryMutationTest.RemovingOneFieldSupportRetainsOtherObservation --snapshot-mode=verify`: passed after rebuilding the modified stress module (10.35 seconds wrapper; CTest 0.11 seconds).
- Re-ran `\.\build.bat class_recovery --test --snapshot-mode=verify`: all 33 GoogleTests in the registered executable passed (2.39 seconds wrapper; CTest 0.26 seconds; no rebuild needed).
- `class_recovery_tests.exe --gtest_list_tests`: 33 test cases registered.

### Performance and process reflection

This check took about two minutes since the previous report update. Adding explicit ownership/strength assertions required one 10.35-second incremental compile; the focused case itself took 0.11 seconds. The full 33-case VERIFY pass took 2.39 seconds with no rebuild. No extra snapshot rewrite was needed because rendered output was unchanged.

### Current outcome

The two mutation reports and all 33 currently registered class-recovery cases verify after the stronger M12 assertions. The goal remains active with the larger design-plan gates still open.

## Execution update - 2026-10-16 10:13 UTC - Complete M17 pending target body mutation

### Timeline and implementation

- Finalized M17 in [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm). The caller now materializes the candidate function address in RAX, performs a register-indirect `CALLIND`, then continues to `RETURN`; this supplies a realistic local value-flow origin while retaining the exact target address for body installation/removal.
- The test installs and removes the target function body without rebuilding the caller graph. It verifies pending-address retention before/after installation, target-body discovery only while installed, `+0x20` field evidence retraction, previous-model immutability, cold-rebuild identity, and paired semantic/raw reports for all three stages.
- Rewrote the six M17 report snapshots after checking generated Low P-code, CALLIND target alternatives, call graph, field offset/width, and the RAX traversal through CALLIND. The reports now show the same caller graph revision at all stages, with target field evidence present only in the installed stage.
- Updated the [class-recovery test guide](../services/class-recovery/tests/README.md) to describe M17 and its paired report stages.

### Problems and resolutions

- The first separated `COPY` / `CALLIND` / `RETURN` version passed semantic assertions but the raw report generator rejected its absent traversal origin. Made the target expression a real RAX SSA value consumed by `CALLIND`, which gives the report a valid register root and preserves copy-traceable address resolution.
- The next VERIFY run failed only because six checked-in M17 snapshots represented the earlier graph shape/content identity. Inspected generated versus baseline reports; this was an expected fixture update, not a target-resolution or traversal failure. Rewrote the six reviewed baselines and reran VERIFY.
- The first snapshot REWRITE/VERIFY invocations each triggered a full CMake/vcpkg configure and rebuild because the wrapper refreshed its configuration; subsequent focused and full runs reused the build.

### Validation

- `\.\build.bat class_recovery --test --gtest_filter=ClassRecoveryMutationTest.LateIndirectTargetBodyCanBeInstalledAndRemoved --snapshot-mode=verify`: initial attempt failed at report comparisons for six stale snapshots (10.8 seconds before the subsequent wrapper configure issue; CTest 0.12 seconds). Assertions completed; the failure was golden mismatch.
- `\.\build.bat class_recovery --test --gtest_filter=ClassRecoveryMutationTest.LateIndirectTargetBodyCanBeInstalledAndRemoved --snapshot-mode=rewrite`: passed after rewriting reviewed snapshots (about 38.9 seconds including CMake/vcpkg configure and incremental build; CTest 0.24 seconds).
- Repeated the focused command in VERIFY mode: passed (about 39.3 seconds including another wrapper-driven configure/rebuild; CTest 0.17 seconds).
- `\.\build.bat class_recovery --test --snapshot-mode=verify`: all 34 GoogleTests passed (2.53 seconds wrapper; CTest 0.28 seconds; no compilation work).
- Manually inspected all six M17 snapshots. The installed report shows the exact four-byte LOAD at owner offset `+0x20`; the before/removed models have no such field. The raw traversal includes the RAX COPY and CALLIND path, and the semantic report keeps its traversal/report section order intact.

### Performance and process reflection

This milestone took about eight minutes after 10:05 UTC, including investigation of the bounded traversal API. The two wrapper invocations for REWRITE and VERIFY took about 39 seconds each because each unexpectedly reconfigured and rebuilt the test target; actual CTest execution was below 0.25 seconds per run. The full 34-case suite took 2.53 seconds with no rebuild. One failed test run exposed a report-fixture requirement and led to a more realistic register-indirect call shape; one failed VERIFY was expected snapshot drift. Avoiding repeated wrapper reconfiguration would save roughly 75 seconds in this slice. No other builds or agents were used.

### Current outcome

M11, M12, and M17 now have mutation coverage with fresh-rebuild checks and paired reviewed reports; all 34 registered class-recovery tests pass in VERIFY. This remains far short of the full plan: M0-M10, M13-M21, real bounded value-flow cursors, recursive solver and type constraints, the general symbolic memory model, atomic persistence/publication, and 200k-function scale gates are still open. The goal remains active.

## Execution update - 2026-10-16 10:24 UTC - Verify cancellation preserves immutable generations

### Timeline and implementation

- Added fixture-plan M19 coverage to [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm). Three independently address-qualified Low-P-code readers produce a complete baseline model; a second build's cancellation callback returns true on check six, after the first function's occurrence scan and before the second scan.
- The test requires a typed `cancelled` diagnostic, exact cancellation stage telemetry (`cancelled_during_node_scan`), continued page-query access to a held model, and byte-for-byte identical snapshot encoding before and after the unrelated failed build.
- Added semantic-model and raw Global DFG snapshots at [MidBuildCancellationPreservesPreviousGeneration.md](../services/class-recovery/tests/reports/semantic_model/MidBuildCancellationPreservesPreviousGeneration.md) and [the paired control-flow report](../services/class-recovery/tests/reports/global_dfg/control_flow/MidBuildCancellationPreservesPreviousGeneration.md). The reports use the prior complete generation and explain that `build` returns immutable values; it does not maintain a mutable current-model slot.
- Updated the class-recovery test and report navigation guides to describe the cancellation stage and paired report locations.

### Problems and resolutions

- An initial report-inspection command named a nonexistent local report-generator path and exited with code 1 before reading any files; the generator lives in the shared Global DFG test directory. Re-ran inspection through the checked-in report paths and read the actual helper definition.
- The first README patch used a stale context sentence and was rejected without changing files. Re-read the current paragraph and applied a narrower update.
- `git diff --check` completed without whitespace errors. Git printed its existing LF-to-CRLF working-copy notices for already-modified Global DFG files; it did not report content errors.

### Validation

- `\.\build.bat class_recovery --test --gtest_filter=ClassRecoveryMutationTest.MidBuildCancellationPreservesPreviousGeneration --snapshot-mode=verify`: passed; wrapper/build/test took 10.4 seconds, with CTest taking 0.09 seconds. The two new missing baselines were created by the documented VERIFY first-use behavior during the successful focused case.
- Manually checked both new Markdown reports. The semantic snapshot has exactly three raw four-byte reads at +8, +16, and +24 and shows a complete baseline generation. The raw snapshot shows the same three Low-P-code graphs and valid Mermaid traversal diagrams; no partial staging model is represented as published data.
- `git diff --check`: passed apart from line-ending notices described above.

### Performance and process reflection

This milestone took about four minutes from 10:20 UTC to the report update. Source/test edits and report inspection took roughly two minutes; the only build/test command took 10.4 seconds, including incremental compilation, and CTest itself took 0.09 seconds. There were no retries of the test command. One mistaken path lookup and one stale README patch context cost under 20 seconds; both were corrected after inspecting the repository. No parallel agents, extra worktrees, clean builds, formatting, or broad project tests were used.

### Current outcome

M19 now demonstrates deterministic mid-build cancellation and the continued validity of a client-held immutable generation, with telemetry and paired reviewed reports. This is not yet durable atomic publication: the current API returns models and does not own a mutable published-model slot or disk artifact store. The plan's remaining P0-P12 requirements, including M0-M10, M13-M16, M20-M21, bounded resumable Global DFG cursors, general alias/SCC/type solvers, durable staging and eviction, and scale gates, remain open. The goal remains active.

## Execution update - 2026-10-16 10:25 UTC - Reload source and semantic snapshots without stale identity reuse

### Timeline and implementation

- Added fixture-plan M20 coverage to [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm). The test saves three real Global DFG source graphs and a semantic snapshot, loads each through fresh service instances, checks content-stable model identity and stable node lookup, then replaces one body at the same function address and requires the old content-qualified node reference to stop resolving.
- The test checks a field query after reload, checks the semantic snapshot decoder rebuilds usable model identity, verifies both source and semantic service spans, and writes paired semantic/raw snapshots at [ProjectAndSemanticCacheReloadReusesDurableIdentity.md](../services/class-recovery/tests/reports/semantic_model/ProjectAndSemanticCacheReloadReusesDurableIdentity.md) and [the raw graph report](../services/class-recovery/tests/reports/global_dfg/control_flow/ProjectAndSemanticCacheReloadReusesDurableIdentity.md).
- Updated the test/report navigation docs. Corrected the parent service README, which incorrectly said schema-v7 snapshots only read through v6 even though the codec and source README say v2-v7.

### Problems and resolutions

- First focused run failed two assertions after 11.2 seconds wrapper time (CTest 0.11 seconds). The test selected `fields.front()`, but field ordering is by semantic group and the selected row belonged to the unchanged +0x10 reader; this correctly left its old reference valid. The expected +0x08 query had the same ordering assumption. Replaced those assumptions with explicit lookup by exact offset and physical width, so the reference and body replacement now identify the same function.
- A source-inspection shell line used Unix `head`, which is unavailable in the configured PowerShell environment; the following `Get-Content` still ran. Re-ran the inspection with PowerShell-native commands. This did not modify source or invalidate test results.
- One combined README patch failed because its test-guide context had changed after M19. Re-read the current paragraph and applied the targeted edit successfully.

### Validation

- `\.\build.bat class_recovery --test --gtest_filter=ClassRecoverySnapshotTest.ReloadingGraphAndSemanticCachesPreservesContentAndRejectsStaleBodies --snapshot-mode=verify`: first run failed only the field-order assumptions above; corrected rerun passed in 11.2 seconds wrapper time, with CTest taking 0.10 seconds.
- Manually inspected both M20 snapshots. The semantic report has three exact machine field rows and the restored model identity; the raw report displays the reloaded Low P-code and valid Mermaid CFG/DFG sections. The test separately mutates one body and checks stale stable-reference rejection without treating that mutated state as the reload snapshot.
- `rg` review found and corrected the parent README's stale snapshot-compatibility range; source codec remains the implementation authority (writer v7, reader v2-v7).

### Performance and process reflection

This milestone took about six minutes from 10:21 UTC through the documentation update. The first build/test ran 11.2 seconds; the corrected focused run also ran 11.2 seconds, while each CTest invocation took about 0.1 seconds. Source/report review and doc edits took about three minutes. The failed assertion run was useful evidence that report/model group ordering is not a valid proxy for function ordering; the test now selects by machine offset. One PowerShell command mismatch and one stale patch context cost under 30 seconds. No clean or whole-project build, formatting tool, or parallel agent was used.

### Current outcome

M20 now verifies fresh-service restoration of both graph and semantic snapshots, stable content identity across process-local revision allocation, query usability after semantic reload, and rejection of stale references after body replacement. Paired reviewed reports are checked in. M21 order-independence replay, most mandatory fixture families, bounded resumable range cursors, generalized recursive/type/memory solving, atomic artifact publication/eviction, and the scale and release gates remain unimplemented; the overall goal remains active.

## Execution update - 2026-10-16 10:27 UTC - Compare mutation-order replays

### Timeline and implementation

- Added a focused M21 replay case in [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm). Trace A installs caller then target; trace B installs target then caller. Both observe the body-backed field, apply and remove the same explicitly identified field-layout hypothesis, remove the target, and end with one caller and a pending indirect target. Trace B additionally round-trips the final Global DFG source snapshot through a fresh service.
- The test compares final content-addressed model IDs, field/target counts, and residual-target status, and ensures the temporary target field and user projection do not survive. It creates the semantic and raw Global DFG final-state reports at [MutationOrderAndCacheReplayProduceSameFinalContent.md](../services/class-recovery/tests/reports/semantic_model/MutationOrderAndCacheReplayProduceSameFinalContent.md) and [the paired raw report](../services/class-recovery/tests/reports/global_dfg/control_flow/MutationOrderAndCacheReplayProduceSameFinalContent.md).
- Updated the stress-test and report READMEs. Corrected the parent service documentation to say the current schema-v7 writer reads schema versions v2-v7, matching the codec.

### Problems and resolutions

- The focused M21 build and test passed on its first run. The raw report correctly retains a dotted pending-address edge and residual unknown call effect after target removal. The semantic model is partial for that unresolved target, which is expected and explicit; it is not a false closed-world result.
- The first combined README patch had stale context because M19/M20 descriptions had already been inserted. It was rejected without changing files; the current text was re-read and the narrow patch applied successfully.
- The report's forward traversal starts at RAX and retains the CALLIND edge, then marks the unresolved operation dependency. This is a meaningful explicit frontier; the diagram does not claim traversal completeness.

### Validation

- `\.\build.bat class_recovery --test --gtest_filter=ClassRecoveryMutationTest.MutationOrderAndCacheReplayProduceSameFinalContent --snapshot-mode=verify`: passed in 11.25 seconds wrapper time, with CTest taking 0.09 seconds; the two new report baselines were verified/created on first use.
- Manually reviewed both M21 report snapshots. The semantic model has one caller, no target-body fields, a known candidate address with no installed candidate function, and residual uncertainty. The raw report displays the caller's RAX COPY → CALLIND route and matching pending target edge.
- Independently rendered/parsed Mermaid has not yet been run for the new M19-M21 baselines; snapshot verification only checks complete report text. This remains a validation limitation to resolve before claiming the full report gate.

### Performance and process reflection

This milestone took roughly five minutes from 10:23 UTC through the README and report review. The focused wrapper/build/test took 11.25 seconds and CTest 0.09 seconds. Source/test authoring and report inspection took about three minutes. The only test invocation passed without retry; one stale documentation patch cost under 15 seconds. No full-suite run has yet been made after adding M19-M21; it is the next validation step. No clean build, formatting, or parallel work was used.

### Current outcome

The tested M21 subset demonstrates order-independent final facts for caller/target installation, reversible field-layout projection, target removal, and source-snapshot reload. It does not replay every M1-M20 mutation from the stress-plan table, so M21 remains only partially covered. The reports also need independent Mermaid parser validation. The wider design remains far from its release gate: most required fixture families, actual bounded resumable value-flow cursors, general SCC/alias/type solving, disk-staged atomic publication and eviction, compiler lanes, and representative scale tests remain open. The goal remains active.

## Execution update - 2026-10-16 10:29 UTC - Full focused suite after M19-M21

### Timeline and implementation

- Ran the complete registered Class Recovery test executable after adding M19 cancellation, M20 cache reload, and the current M21 mutation-order replay. `--gtest_list_tests` reports 38 registered GoogleTests.
- Reviewed final status and all updated schema-compatibility references. `git diff --check` reported no whitespace errors; its only output was the repository's existing LF-to-CRLF working-copy notices on modified Global DFG files.

### Problems and resolutions

- No code or golden failures occurred in the full focused suite.
- Attempted to obtain a temporary independent Mermaid parser using `npx --yes @mermaid-js/mermaid-cli --version`. It produced npm configuration and TLS warnings, then remained silent through the 30-second command timeout and one 30-second session wait; it was interrupted with Ctrl-C and exited 1. This is a tooling/network installation failure, not a code/test failure. No project dependency or tracked file was added. Independent Mermaid parser validation remains open.

### Validation

- `\.\build.bat class_recovery --test --snapshot-mode=verify`: passed all registered tests; wrapper time 2.21 seconds, CTest 0.27 seconds, no compilation work.
- `class_recovery_tests.exe --gtest_list_tests`: 38 test cases registered.
- `git diff --check`: no whitespace errors; line-ending notices only.
- M19-M21 semantic and raw graph goldens all passed full-text snapshot verification. Mermaid syntax was visually inspected in the three reports, but not independently parsed because the parser package could not be provisioned.

### Performance and process reflection

The full focused validation took 2.21 seconds and was run once after the milestone changes. The test executable itself took 0.27 seconds. The unsuccessful temporary parser acquisition consumed about 60 seconds of wall time; installation was stopped after one bounded wait and no repeated polling. No clean build, full repository test suite, formatter, static analyzer, or parallel agent was used.

### Current outcome

The current Class Recovery suite has 38 registered cases and passes in VERIFY. M19 cancellation, M20 fresh-service cache reload, and one bounded M21 mutation-order scenario have paired reviewed reports. Mermaid parser validation remains unresolved. The complete design/fixture objective is not achieved: M21 lacks replay of all M1-M20 edits; the P0-P12 gates and most S1/S2/S3 families remain open, as do true resumable value-flow cursors, generalized recursive/alias/type solving, artifact-backed atomic publication and graph eviction, compiler-generated lanes, and the scale/release audit. The goal remains active.

## Execution update - 2026-10-16 10:49 UTC - Preserve complete typed guard paths

### Timeline and implementation

- Extended the S1.11 grid fixture with machine-level unsigned guards for both dimensions and asserted that the field access retains both limits on one conjunctive route. Added a separate disjunction fixture where a payload load is reachable either through `first == 1` or through `first != 1 AND second == 2`.
- The fixture exposed that Class Recovery had flattened Global DFG path alternatives into a compatibility list. Added authoritative route rows to the Core contract: predicates are conjunctive inside one route, routes are disjunctive, and each route carries its own completeness. The flat atom list remains available for existing clients.
- Mapped operation-level guard paths into field, caller, PHI, and discriminator contexts; included route structure in canonical model identity; and advanced the rule identity and snapshot writer to v8. The codec reads schema v2-v8, preserves route formulas in v8, and retains legacy flat atoms for older snapshots.
- Added schema-v7 compatibility and malformed nested-handle assertions, a dedicated disjunction test, and paired semantic/raw-DFG reports. Updated module navigation to describe the route contract and scenario.

### Problems and resolutions

- The first focused VERIFY after the source change passed the new disjunction assertions but correctly failed four pre-existing goldens because they still represented schema/rule v7 and the old guard table. This was expected snapshot drift rather than a code failure. Reviewed the regenerated tables first, then updated the baselines in REWRITE.
- The new OR fixture produced two distinct formulas: a direct single-atom route and a nested two-atom route. The S1.11 access preserved both unsigned bounds on one complete route. The reports distinguish path conjunction from route disjunction.
- No independent Mermaid parser was available. The new Markdown graph sources and edge tables were manually reviewed; rendered validation remains a separate limitation.

### Validation

- Focused VERIFY command `\.\build.bat class_recovery --test --gtest_filter=ClassRecoveryGuardContextIntegration.KeepsTypedDiscriminatorAtomsFunctionScopedAndDurable:ClassRecoveryGuardContextIntegration.PreservesDisjunctiveGuardRoutesAndTheirConjunctiveAtoms:ClassRecoveryStress.MultidimensionalGridAndSoaUseIndependentAffinePaths --snapshot-mode=verify`: code compiled and three tests ran; the disjunction case passed, while two changed snapshots failed as expected. Wrapper time was 27.1 seconds; CTest took 0.13 seconds.
- Focused REWRITE of the same three cases passed and refreshed the changed route-aware baselines. Switching snapshot mode reconfigured the existing build and rebuilt affected test modules; total elapsed time was about 42.7 seconds, with CTest taking 0.33 seconds.
- Full `\.\build.bat class_recovery --test --snapshot-mode=rewrite`: passed all 41 registered GoogleTests and regenerated the semantic rule-v8 reports; 2.64 seconds wrapper time, 0.50 seconds CTest time.
- Full `\.\build.bat class_recovery --test --snapshot-mode=verify`: passed all 41 registered GoogleTests and all snapshots; the VERIFY mode switch rebuilt affected test modules in about 41.4 seconds, with CTest taking 0.39 seconds.
- `class_recovery_tests.exe --gtest_list_tests`: 41 cases registered. `git diff --check` reported no whitespace errors; remaining output consists of existing Git LF-to-CRLF working-copy warnings in modified Global DFG files.

### Performance and process reflection

This milestone took roughly five minutes from 10:44 UTC through 10:49 UTC. Source, test, and report edits plus review took an estimated two and a half minutes; build/test commands consumed about 114 seconds, mostly because snapshot-mode changes trigger project reconfiguration and module recompilation. Each validation command was run once. The initial VERIFY mismatch was retained and investigated before REWRITE rather than hidden. No clean build, formatting, static analysis, full-repository test suite, or parallel agent was used. The main time saving for future milestones is to batch a set of reviewed snapshot-affecting changes before switching modes, since each VERIFY/REWRITE transition recompiles a broad dependency slice.

### Current outcome

The semantic index now retains route formulas without losing OR/AND structure, and the new snapshot format round-trips routes while accepting schema-v7 flat contexts. S1.11 and both guard-route reports verify. This does not complete the overall plan: G02/G05-G07, generalized type/SCC solving, atomic artifact publication and graph eviction, most S1/S2/S3 variants, the complete M0-M21 sequence, compiler lanes, Mermaid rendering, and the L1-L11/200k scale gates remain open. The goal remains active.

## Execution update - 2026-10-16 11:02 UTC - Reject must identity inferred from a closed recursive cycle

### Timeline and implementation

- Strengthened fixture-plan M13 in [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm). After deleting the only external caller of A-to-B-to-C-to-A, the test now checks that internal transport remains possible while no same-object relation between recursive members is promoted to `must` solely by cycle closure.
- The test also re-finds the seed relation in the already returned immutable model after removal, directly checking that publishing the new generation did not mutate the old one. The semantic report's MUST/MAY/MUST NOT oracle now states these distinctions explicitly in [M13RecursiveExternalSupportRemoved.md](../services/class-recovery/tests/reports/semantic_model/M13RecursiveExternalSupportRemoved.md). Updated the stress-test guide to explain the evidence threshold.
- Guard-route projection instrumentation from the preceding milestone remains covered by the disjunction test: the build span exposes mapped route, atom, and incomplete-route counts, and the required log records the same bounded aggregates. The schema-v7 migration test now derives a valid v7 snapshot from actual v8 output by removing the v8-only route property, rather than changing the schema integer while leaving future-format content behind.

### Problems and resolutions

- The first M13 VERIFY after the oracle update failed only the reviewed Markdown baseline at line 274; the new must-level assertion and all preceding mutation assertions passed. Rewrote that one affected baseline and then returned the build cache to VERIFY.
- Changing the snapshot mode in either direction caused the wrapper to reconfigure and rebuild the report/test dependency slice. Each mode change took about 42 seconds. This is expected build-wrapper behavior, not a source or test failure.
- No independent Mermaid renderer was added. The updated M13 oracle is plain Markdown and the existing graph blocks were unchanged; independently rendering the suite's Mermaid remains an open P11 report gate.

### Validation

- Focused M13 VERIFY before the report refresh: source compiled and the only failure was the expected golden text difference; wrapper elapsed time was about 12 seconds and CTest took 0.11 seconds.
- Focused M13 REWRITE: passed and refreshed the reviewed baseline; wrapper elapsed time was about 44 seconds including snapshot-mode reconfiguration and rebuild, and CTest took 0.11 seconds.
- Full `\.\build.bat class_recovery --test --snapshot-mode=verify`: passed all 42 registered GoogleTests and their reports; wrapper elapsed time was about 42 seconds including the VERIFY-mode reconfiguration/rebuild, and CTest took 0.48 seconds.
- `class_recovery_tests.exe --gtest_list_tests`: 42 cases registered. `git diff --check`: no whitespace errors; only known Git working-copy LF-to-CRLF notices on previously modified Global DFG sources and reports.
- Manually inspected the M13 removed-generation report: it shows only the three recursive members, retains three local field observations and three may-level recursive transports, contains no must same-object relation, and states the cold-rebuild identity check. The paired raw graph report still shows each machine-grounded call.

### Performance and process reflection

This update ran from approximately 10:59 to 11:02 UTC. The source review and assertions took an estimated one minute. Two snapshot-mode transitions consumed roughly 86 seconds in total; their CTest execution was under one second combined. The first VERIFY failure was a reviewed expected snapshot change, not hidden. The full focused suite was run once after the final source and baseline changes. No full-repository suite, clean build, formatter, static analyzer, external Mermaid install, parallel agent, or additional worktree was used. Keeping REWRITE for the entire suite until all snapshot-affecting edits in a batch are complete avoids one of these broad rebuilds.

### Current outcome

M13 now explicitly rejects a must same-object conclusion derived from the closed cycle alone, while preserving may-level transport, local observations, and immutable prior generations. This strengthens the recursive-support fixture but does not implement the plan's general derivation-support SCC solver. The whole-program objective remains active: G02/G05-G07, the generalized recursive/type/memory solvers, durable graph eviction and atomic artifact publication, most S1/S2/S3 cases, the complete M0-M21 replay, compiler lanes, Mermaid rendering, and scale/release gates are still outstanding.

## Execution update - 2026-10-16 11:26 UTC - Preserve signed address adjustments and ordering guards

### Timeline and implementation

- Confirmed the preceding masked-guard milestone with a full `VERIFY` run: all 43 class-recovery GoogleTests and their checked reports passed.
- Added `SemanticRelationFact::byte_displacement` and made it part of canonical model hashing. Exact constant pointer arithmetic is now represented as `address_expression` edges with the signed byte delta, operation/call support, execution context, and boundary provenance. This preserves the distinction between address arithmetic and exact bit or object identity.
- Extended address normalization to retain each constant `INT_ADD`, `PTRADD`, or `PTRSUB` step from root to memory access. Per-build deduplication uses a sorted tuple set, avoiding a full relation-table scan for every adjustment. Build spans and required structured lifecycle logs expose the aggregate address-adjustment relation count.
- Bumped the semantic model identity to v8, rule set to v10, and snapshot schema to v10. The codec reads v2-v10, preserves signed deltas in v10, and leaves the new property absent when reading older schemas. Validation rejects a displacement attached to a non-address relation.
- Updated the semantic report renderer so exact must-level constant-address edges are solid and include the signed delta. Added M14 regression coverage that changes a thunk-like adjustment from -16 to -24 bytes, observes the field move from +16 to +8, checks that the old immutable model remains queryable, verifies stale support disappears from the new model, round-trips v10 and v7 snapshots, and rejects an invalid displacement relation.
- Added a separate S1.7 integration fixture covering a taken signed-less guard and the fallthrough of an unsigned-less guard. It checks exact discriminator LOAD identity, 32-bit widths, effective operator inversion, snapshot persistence, telemetry counts, and paired semantic/raw reports.
- Updated the service/source/test README files for schema v10 and identity v8. Added generated reports [M14ThunkDeltaMinus0x10.md](../services/class-recovery/tests/reports/semantic_model/M14ThunkDeltaMinus0x10.md), [M14ThunkDeltaMinus0x18.md](../services/class-recovery/tests/reports/semantic_model/M14ThunkDeltaMinus0x18.md), and [S1_7SignedUnsignedOrderingGuards.md](../services/class-recovery/tests/reports/semantic_model/S1_7SignedUnsignedOrderingGuards.md), with their paired raw Global DFG reports.

### Problems and resolutions

- Changing VERIFY/REWRITE mode causes the wrapper to reconfigure and rebuild its report/test dependency slice. I batched all schema/rule/model-identity changes before rewriting the complete report set, then returned the preserved build to VERIFY.
- A direct run of the new M14 test once printed one bounded OpenTelemetry SDK internal error summary. The test and span assertions passed, and the full CTest suite passed; the SDK handler intentionally discards provider messages, so the underlying exporter message could not be identified from this run. A nearby empty-program control test emitted no such message. This remains an environment/telemetry diagnostic to investigate if it recurs; it was not silently treated as a code assertion failure.
- No Mermaid CLI/parser is installed in the worktree. I manually checked the new Mermaid blocks and confirmed the exact delta labels and edge syntax; automated rendering remains part of P11.

### Validation

- Full `\.\build.bat class_recovery --test --snapshot-mode=verify` after the masked-guard update: passed 43 GoogleTests; wrapper elapsed 20.8 seconds, including the mode reconfigure, and CTest took 0.41 seconds.
- First focused M14 VERIFY build/test: passed; wrapper elapsed about 65 seconds while reconfiguring and compiling the module dependency graph; CTest took 0.47 seconds. A direct filtered M14 run passed one case in 0.8 seconds and emitted the single SDK warning described above.
- Focused M14 REWRITE after the report edge-style update: passed; wrapper elapsed about 59 seconds for the snapshot-mode transition/rebuild, with CTest at 0.43 seconds. The full class-recovery REWRITE then passed all 44 then-registered cases in 3.0 seconds wrapper time / 0.79 seconds CTest time.
- Full VERIFY after returning from REWRITE: passed all 44 cases; wrapper elapsed about 50 seconds for reconfiguration/rebuild, with CTest at 0.42 seconds.
- Focused signed/unsigned guard VERIFY: passed; wrapper elapsed 27.0 seconds, including incremental test compilation, with CTest at 0.10 seconds.
- Final full `\.\build.bat class_recovery --test --snapshot-mode=verify`: passed all 45 GoogleTests and reports; wrapper elapsed 2.6 seconds and CTest took 0.41 seconds. `class_recovery_tests.exe --gtest_list_tests` counted 45 cases.
- Manually inspected both M14 semantic reports and the S1.7 guard/relation sections. `git diff --check` reported no whitespace errors; it only printed the worktree's existing LF-to-CRLF notices on other modified Global DFG files. No full-repository tests, formatter, static analyzer, clean build, or external Mermaid package installation was run.

### Performance and process reflection

This tranche ran from approximately 11:02 to 11:26 UTC (about 24 minutes). Repository/plan and call-path investigation took an estimated 12 minutes; implementation and fixture work about 8 minutes; build, test, and mode-transition waiting about 4 minutes; report inspection and final diff checks about 2 minutes. The finite-time wrapper was used for every build/test; two long mode transitions required one continuation each because the runner returned a session after its 30-second Windows wait limit. The full suite was rewritten once after the schema/identity change rather than repeatedly after small edits, then verified twice (44 cases before the last test and 45 afterward). No parallel worktree or agent conflicts occurred. Running the M14 focused case immediately after its last source/report edit would avoid one earlier filtered VERIFY that was superseded by REWRITE, although that extra run also caught the initial report behavior before the final edge-style change.

### Current outcome

The semantic index now exposes exact signed constant address steps as durable, queryable relations and the reports distinguish those from computed dependencies. Signed/unsigned guard polarity is covered by machine-only integration evidence. M14's test is a local thunk-like address chain rather than a complete multi-function ABI adjustor, so cross-function offset composition is still open. The overall objective remains active: G02/G05-G10, generalized type/points-to/SCC solving, atomic publication and graph eviction, most mandatory S1/S2/S3 scenarios, the complete M0-M21 replay, compiler lanes, Mermaid rendering, and scale/release gates remain incomplete.

## Execution update - 2026-10-16 12:05 UTC - Project exact constant-adjustor fields through caller views

### Timeline and implementation

- Extended the M14 adjustor fixture from a relation-only check to a caller-relative field-view check. The callee's `+0x20` memory observation remains intact; the caller receives a provenance-linked `+0x10` row for a `-0x10` argument adjustment, and the mutated `-0x18` body projects the same callee access to `+0x08`.
- Added exact route requirements: the call binding must cover the full pointer width, the callee formal must have matching data-pointer evidence, and all roots through full-width copies/address steps must resolve to one acyclic caller root in that callsite context. Ambiguous or budget-limited paths produce no projected row, and a MAY call binding remains MAY.
- Persisted field-projection source, callsite, actual argument, and signed displacement in snapshot schema 11. Snapshot validation checks all-or-none provenance, an earlier unprojected source field, matching call relation/context, caller/callee ownership, offset equation, unchanged access identity, and no confidence strengthening. Older schema 2-10 inputs load without fabricated projection metadata and receive a canonical identity for decoded content.
- Added build/projection spans and bounded counters, lifecycle logging, public `get_group` query coverage, schema-10 migration and malformed-provenance assertions, immutable-generation/retraction checks, and report tables for caller-relative field views.
- Updated service, source and test READMEs to describe the bounded constant-adjustor behavior, schema 11 and public identity version 9. The reports now label projection provenance and distinguish it from a second machine LOAD/STORE.

### Problems and resolutions

- The first focused VERIFY after the report schema and identity changes failed only the two expected semantic and two raw graph snapshots for each M14 variant. Machine assertions passed; generated output showed the expected caller field views. Reviewed the values and route tables before refreshing the complete class-recovery report set.
- The report renderer initially failed compilation when concatenating `std::string` and `std::string_view`; explicitly materializing the strength label as `std::string` fixed the type mismatch.
- A subsequent M14 run found that call argument transfer is MAY in the Global DFG fixture. The projection rule now accepts MUST or MAY and copies that evidence strength, instead of silently dropping a valid possible route or upgrading it to MUST.
- Independent Mermaid parser validation remains unavailable; generated M14 graph sources were manually inspected and the test checks the numerical route and field offsets directly.

### Validation

- Focused VERIFY `\.\build.bat class_recovery --test --gtest_filter=ClassRecoveryAddressExpressionIntegration.ComposesAdjustorDeltaAcrossCallAndRebuildsFieldRoute --snapshot-mode=verify`: test logic compiled and ran; only expected stale report snapshots failed. Wrapper time was 2.2 seconds.
- Full class-recovery REWRITE `\.\build.bat class_recovery --test --snapshot-mode=rewrite`: passed after a 43.4-second CMake mode transition/rebuild; CTest completed in 0.73 seconds. The full suite ran under the single registered CTest executable.
- Full class-recovery VERIFY `\.\build.bat class_recovery --test --snapshot-mode=verify`: passed after a 45.9-second mode transition/rebuild; CTest completed in 0.43 seconds. `class_recovery_tests.exe --gtest_list_tests` counted 46 GoogleTest cases.
- `git diff --check`: no whitespace errors; output was limited to known LF-to-CRLF working-copy notices on modified Global DFG sources and reports.
- Manual report review confirmed `callee +0x20 + caller delta -0x10 = caller +0x10` and `callee +0x20 + caller delta -0x18 = caller +0x08`, with MAY strength. Full repository tests, formatters and static analysis were not run.

### Performance and process reflection

This continuation took approximately 40 minutes from the prior M14 milestone timestamp at 11:26 UTC to this report update at 12:05 UTC; only the final focused investigation/edit/validation window is measured directly in this turn. The focused filtered test completed in 2.2 seconds but intentionally exposed stale snapshots. Switching VERIFY/REWRITE twice rebuilt the module/test dependency slice and consumed approximately 89 seconds; CTest itself took 1.16 seconds across the two complete suite executions. The first build attempt's report-only failure was reviewed instead of hidden. No clean build, unrelated repository test suite, formatter, static analyzer, external Mermaid install, parallel agent or additional worktree was used.

### Current outcome

M14 now includes a durable and queryable caller-relative field view for unique exact unguarded constant adjustor routes, with provenance, confidence preservation, schema migration and stale-route retraction. This does not satisfy the broader generalized interprocedural points-to/field-context engine: computed or affine paths, guarded projections, multiple/ambiguous routes and recursive path summaries remain out of scope for this narrow rule. The design's G02/G05-G10, generalized type/memory/SCC solving, compact artifact publication and graph eviction, most mandatory S1/S2/S3 coverage, complete M0-M21 sequence, compiler lanes, parsed Mermaid rendering and scale/release tiers remain open. The goal remains active.

## Execution update - 2026-10-16 12:32 UTC - Preserve known typed tag facts on incomplete routes

### Timeline and implementation

- Continued G04 after the prior milestone. The nested tag integration failed because `guard_tag_constraints` discarded an entire route whenever one compound condition was not typed, even though exact tag comparison atoms on that route had already been recovered.
- Removed that route-level filter. The matcher now keeps each exact known atom for conservative pairwise compatibility checks; it still permits an `incompatible` conclusion only when every route pair contradicts and both sides have complete CFG route coverage. Predicate completeness and CFG route coverage remain distinct.
- Strengthened `GlobalDfgDiscriminator.NestedTagHierarchy` to assert the caller route is predicate-incomplete, still fully enumerated, and retains its two known atoms. It also continues checking both caller contexts filter exactly the contradictory caller and keep the compatible caller.
- Removed temporary production `std::clog` diagnostics and kept a compact test-only SSA linkage summary for failures. Updated Global DFG service/source/test documentation for the route-coverage distinction.
- Regenerated the two expected `DisjunctiveTypedGuardRoutes.md` baselines. Reviewed them: the semantic report now retains the additional `type != 1 && flags == 2` route and drops the `V18` unclassified-discriminator frontier; the raw Global DFG report differs only by the resulting deterministic model identity.

### Problems and resolutions

- Initial focused `NestedTagHierarchy` verification failed because the caller's typed route carried two exact atoms but was marked incomplete by an unsupported compound predicate; dropping that route erased all caller constraints. The distinct `typed_route_coverage_complete` contract already provided the safe gate for negative conclusions, so retaining the known conjuncts fixed the false Unknown without making omitted-route claims.
- One attempted retry overlapped a still-running build after its command session had ended; MSVC reported `C1083` permission denied while writing two test object files. Confirmed no `cl`, `ninja`, CTest, or test process remained, then reran the build in isolation. This was a tooling/process overlap, not a source failure.
- The first REWRITE and first VERIFY after switching snapshot modes both failed during a regenerated 127-target graph with MSVC `C3474` opening the snapshot-codec IFC output. Repeating each command in the same cached mode rebuilt the dependency slice and passed. Ninja also emitted its recovery warning after the interrupted dependency-file write; no clean build was needed.
- Generated semantic output was inspected before baselines were rewritten. It showed exact route alternatives and no fabricated flattening of the compound predicate.

### Validation

- `build.bat global_dfg --test --gtest_filter=GlobalDfgDiscriminator.NestedTagHierarchy --snapshot-mode=verify`: failed once before the fix (about 20 seconds) with two contexts instead of one; the failure diagnostics confirmed exact predicate operands, constants, and LOAD offsets.
- The same focused test passed after the route fix (about 30 seconds including module rebuild); it passed again after the test diagnostic formatter change (about 41 seconds including the dependency rebuild).
- `build.bat global_dfg --test --gtest_filter=GlobalDfgDiscriminator.* --snapshot-mode=verify`: passed the complete discriminator category (about 30 seconds wrapper time).
- `build.bat global_dfg --test --snapshot-mode=verify`: passed the complete registered Global DFG CTest executable; wrapper elapsed about 35 seconds and CTest took 6.46 seconds.
- First `build.bat class_recovery --test --snapshot-mode=verify`: 45 of 46 GoogleTests passed; only the two expected semantic/raw snapshots differed. Full class-recovery REWRITE passed all 46 tests after a retry (about 53 seconds wrapper time, 0.79 seconds in CTest). Full class-recovery VERIFY passed all 46 after a retry (about 54 seconds wrapper time, 0.99 seconds in CTest).
- `git diff --check`: passed with no whitespace errors. Git printed only existing LF-to-CRLF notices on modified files.
- No whole-repository suite, formatter, static analyzer, clean build, or external Mermaid renderer was run. The changed Mermaid sections were unchanged; report correctness was asserted through machine-level route tests and reviewed Markdown.

### Performance and process reflection

This tranche ran from approximately 12:05 to 12:32 UTC (about 27 minutes). Source/test edits and diagnostic investigation took an estimated 7 minutes; focused and suite validation waited about 4 minutes total. One mode-switch build retry pair cost about 108 seconds of wrapper time because each first attempt failed while generating the compiler module interface; the successful Global DFG suite run took about 35 seconds and class-recovery rewrite/verify retries about 107 seconds combined. Four relevant test invocations passed after the fix (focused nested twice, discriminator suite once, Global DFG suite once); the class-recovery suite passed twice after rewriting the reviewed snapshots. Failures were retained in this report rather than omitted. One overlapping build attempt wasted roughly 35 seconds; future work should not start another build until a returned build session is confirmed complete. No agent or additional worktree was used.

### Current outcome

G04 now preserves typed predicate operands and known route conjunctions independently from route-enumeration completeness. The nested-tag and disjunctive-route regressions pass, and the two changed baselines document the new result. The overall implementation goal remains active: G02/G05-G10, generalized points-to and recursive type/memory solving, persistent graph eviction, most required S1/S2/S3 and M0-M21 coverage, compiler tracks, parsed Mermaid validation, and scale gates remain incomplete.

## Execution update - 2026-10-16 12:56 UTC - Share slice work across multiple roots

### Timeline and implementation

- Continued the Global DFG prerequisite work with a G05 batch-root API. Added `backward_slice_many` and `forward_slice_many` to the public service contract and implementation; both seed all validated roots into a single context-sensitive worklist and shared visited-state set. Existing single-root APIs delegate to that same kernel, and each batch uses one common state budget and pinned target snapshot.
- `slice_locked` now validates each batch origin independently. A missing/stale/invalid root marks the union incomplete while still allowing valid roots to contribute; an empty batch yields an empty complete result. Deduplication still includes guards, matched call contexts, relay anchors, and global-memory state, so distinct invocation contexts are not merged.
- Added aggregate spans for root/node/edge/visited counts and a structured warning for bounded or unsupported batch frontiers. Added `GlobalDfgSlice.BatchBackwardRootsShareCommonDependencyStates`: two local values share a backward dependency cone and converge on one forward INT_ADD consumer; it compares every returned node/edge to the single-root unions, asserts fewer visited states in both directions, covers an empty batch, and checks the span counters.
- Updated [Global DFG README](../services/global_dfg/README.md), [source module README](../services/global_dfg/src/README.md), and [test README](../services/global_dfg/tests/README.md) for batch semantics and validation.

### Problems and resolutions

- The first G05 test compile failed after about 8.5 seconds because one telemetry assertion lambda needed to capture `forward_batch`. Added an explicit reference capture; the focused test then compiled and passed.
- An attempted incremental rebuild after the prior interrupted clean build reported multiple MSVC C3474 IFC and C1083 object-file output failures. The command contained Ninja's `premature end of file` recovery warning, and no `cl`, `ninja`, CTest, or test process remained afterward. A target clean rebuild was started because the module graph and generated dependency database had been rewritten; the user interrupted its session while it was near step 230/239. The resulting test executable was directly run and passed the then-current backward-only case. The later regular focused build completed the new two-direction test and service implementation successfully. No source compile or assertion errors remained after this recovery.
- The design's full resumable adjacency/transition cursor and reusable continuation/context handle is still not implemented. Batch roots eliminate repeated shared-cone work, but callers cannot pause and resume one huge traversal yet. G05 therefore remains partial and its plan gate stays open.

### Validation

- `build.bat global_dfg --test --gtest_filter=GlobalDfgSlice.BatchBackwardRootsShareCommonDependencyStates --snapshot-mode=verify`: first attempt failed at compile in 8.5 seconds with C3493; after correcting the capture, the backward-only precursor passed once. Final backward+forward+telemetry test passed after an approximately 88-second dependency/test-module build; CTest took 0.85 seconds.
- `build.bat global_dfg --test --snapshot-mode=verify`: passed the complete Global DFG CTest executable after the initial batch implementation (wrapper 13.9 seconds, CTest 10.63 seconds), and again after adding aggregate frontier logging (wrapper 11.1 seconds, CTest 8.45 seconds).
- `build.bat class_recovery --test --snapshot-mode=verify`: passed all registered class-recovery tests after the public contract update (about 65.5 seconds including the dependent module build, CTest 0.64 seconds), and again after the final Global DFG implementation change (about 44.5 seconds, CTest 0.63 seconds).
- A clean `build.bat global_dfg --clean --test --gtest_filter=GlobalDfgSlice.BatchBackwardRootsShareCommonDependencyStates --snapshot-mode=verify` was interrupted by the user during its clean dependency rebuild; it was not counted as a completed validation command. The final focused, full Global DFG, and dependent class-recovery commands above completed without failures.
- `git diff --check` passed with no whitespace errors; Git printed only working-copy LF-to-CRLF notices. No full-repository suite, formatter, static analyzer, or full clean build was run; the clean build was intentionally interrupted and the focused targets provide the relevant validation.

### Performance and process reflection

This continuation ran from approximately 12:32 to 12:56 UTC (about 24 minutes). Design/source review and implementation took an estimated 8 minutes; compilation and tests waited about 5 minutes across the clean-build interruption and focused dependency rebuilds. Snapshot mode stayed at VERIFY, so no report baseline refresh or mode-switch reconfiguration was needed. The public contract invalidated Global DFG and class-recovery C++ module dependencies once; after that, the final full-suite checks were incremental. One compile failure (C3493) was caught by the first test compile and fixed immediately. The interrupted clean build was a user-steered stop, not an ignored failure. No agent or worktree conflict occurred. To reduce future delay, run no clean configure for ordinary interface edits unless the target graph changes; use the preserved build and wait for each build session to return before launching another command.

### Current outcome

Multi-root slice queries now provide real shared-work savings while preserving the existing typed edge union and invocation context identity. Both directions, empty batches, node/edge equivalence, work counts, and spans are covered and the Global DFG and class-recovery suites pass. G05's resumable bounded adjacency/transition cursor remains open, along with G02 bounded body leases, G06 general value/memory SCC solving, G07 symbolic points-to, G09 precise per-frontier records, G10 exceptional/noreturn modeling, the remaining mandatory fixture/mutation/scale/compiler matrix, and other open plan gates. The whole-program goal remains active.

## Execution update - 2026-10-16 13:07 UTC - Add bounded transparent value-flow pages

### Timeline and implementation

- Added a service contract for page requests over transparent bit-range value-flow results. The cursor carries a service-instance nonce, session ID, target snapshot, traversal direction, and the next node/transition offsets. Continuation pages preserve the original transition records, including source/destination bit ranges, semantics, precision, role, guard, certainty, call route, and witnesses.
- Implemented a bounded service-local LRU result cache with configurable session and approximate byte limits. It stores completed result values only, never graph-body handles. Cursors from another service, a different direction, an altered/replayed offset, or an evicted session fail explicitly; clients can release sessions early. If an oversized result cannot be retained, the first page reports a continuation-unavailable reason rather than silently claiming the page is complete.
- Kept `forward_value_flow` and `backward_value_flow` unchanged for clients that need the complete result immediately. The cursor is explicitly documented as result paging after traversal, not suspended worklist continuation; G05 remains partial.
- Added unit coverage for page concatenation against the materialized result, every externally meaningful transition field, publication of a newer graph between pages, service/direction/offset validation, LRU eviction, idempotent cancellation, and page span counts. Updated the Global DFG, source-module, test, and Core contract READMEs.

### Problems and resolutions

- The first focused build failed after about 69 seconds because a test helper treated `GlobalDfgLocalGraph::function` as a `FunctionSnapshot` and accessed a nonexistent `.key`. The production contract/service modules compiled; the fixture was corrected to pass its `FunctionKey` directly.
- Cursor cache insertion and continuation are protected by a separate short mutex and retain immutable value records, not service graph locks or graph pointers. Graph publication during the test confirms subsequent pages remain tied to the captured target revision.
- Page-size and cache-retention bounds are covered, but a truly resumable adjacency/value-flow worklist is not implemented yet. A large traversal still consumes its `maximum_visited_states` budget in its initial request before pages are returned.

### Validation

- First focused `build.bat global_dfg --test --gtest_filter=GlobalDfgValueFlowPage.* --snapshot-mode=verify`: failed at test compilation after approximately 69 seconds with the `FunctionKey::key` fixture mistake; no test assertions ran.
- Focused VERIFY after the fixture correction passed the cursor paging and LRU cases in 22.1 seconds total wrapper time; CTest took 0.10 seconds.
- Final focused VERIFY after adding explicit release and telemetry coverage passed all `GlobalDfgValueFlowPage.*` cases in approximately 79.8 seconds of build/wait time; CTest took 0.10 seconds.
- Full Global DFG VERIFY `build.bat global_dfg --test --snapshot-mode=verify` passed; wrapper elapsed 10.2 seconds and CTest took 7.55 seconds.
- Dependent class-recovery VERIFY `build.bat class_recovery --test --snapshot-mode=verify` passed; wrapper elapsed approximately 52.0 seconds including module rebuild and CTest took 0.43 seconds.
- `git diff --check` passed in under one second; PowerShell displayed Git's LF-to-CRLF working-copy notices, not whitespace failures. No full repository suite, formatter, static analyzer, or clean build was run.

### Performance and process reflection

This tranche took approximately 11 minutes from 12:56 to 13:07 UTC. Plan/API inspection and edge-case design took an estimated 3 minutes; code, tests, and documentation took about 4 minutes; build/test waits consumed about 4 minutes. Three focused build invocations were used: one failed test compilation (about 69 seconds), one passed before the final cancellation addition (22.1 seconds), and the final focused run passed (about 79.8 seconds). The full Global DFG and dependent class-recovery suites were each run once. The interface change rebuilt the dependent module slice; using the narrow focused case first caught the only source issue before the full suites. One defect was a test-fixture type assumption, not service logic. No agents, additional worktrees, formatters, static analyzers, or unrelated full-project commands were used.

### Current outcome

The service now supports bounded, explicitly releasable pagination over completed transparent value-flow results while retaining exact transition context and reporting cursor expiry honestly. This helps clients consume large result vectors incrementally, but does not yet resume traversal computation from a worklist checkpoint. Batch-root sharing remains the only implemented traversal-work reduction under G05. The overall goal is active; stable identity catalogs, bounded graph leases, analysis sessions, worklist continuation, recursive value/memory solving, symbolic points-to, structured per-frontier records, exceptional/noreturn paths, and the full S1/S2/S3/M/L fixture and release matrix remain open.

## Execution update - 2026-10-16 13:22 UTC - Preserve structured traversal frontiers

### Timeline and implementation

- Completed G09's structured frontier output for local slices and transparent bit-range value flow. Each record retains its nearest known node, selected ranges when applicable, guard, matched call-site chain, certainty, and a stable reason; the legacy `incomplete_reason` remains available. The service bounds the record count and marks truncation, and value-flow pages carry frontier records with the corresponding transition page.
- Corrected a report-direction defect found during review: a backward query previously drew its synthetic frontier marker against the requested walk. Frontier annotations now leave the last reached state in both backward and forward value-flow and ordinary DFG traversal diagrams. Added report-helper assertions for every returned and capped frontier marker so an orientation regression fails its owning integration test.
- Updated the plan checklist and Global DFG/Core/source/test documentation. Reviewed generated `IrreducibleThreeEntryStateMachine.md` and `UnalignedThreeAndSevenBitFieldUpdate.md`: the reviewed changes add exact stopping nodes/ranges, guard/certainty context, frontier counts, and correctly directed dotted annotations; the returned operation/value routes and packed-field mappings remain unchanged.

### Problems and resolutions

- The first focused VERIFY compiled and ran the two selected integration tests, but both snapshots were stale at the new structured-frontier output. The newly added direction assertions passed; the mismatch was expected report serialization, not a graph or traversal assertion failure. Reviewed both diffs before updating baselines.
- After the Global DFG baselines were refreshed, class-recovery VERIFY exposed 36 stale copies of the shared raw DFG report format. A representative raw DFG report showed only the same reviewed frontier changes; the semantic-model report remained byte-identical. Refreshed the class-recovery report set and reran the complete suite successfully.
- No Mermaid command-line renderer was available or run. The report generator's Mermaid-safe label scanner and direction assertions ran across the integration cases; visual rendering still has no external engine check in this milestone.

### Validation

- Focused `build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.IrreducibleThreeEntryStateMachine:GlobalDfgBitRangeIntegration.PackedThreeAndSevenBitFieldsTraverseMasksAndArithmetic --snapshot-mode=verify`: compiled and ran both tests, then failed only on the two expected stale snapshots; total wrapper time was about 42.5 seconds and CTest execution took 0.11 seconds.
- `build.bat global_dfg --test --snapshot-mode=rewrite`: passed the full Global DFG suite (CTest 7.73 seconds; wrapper approximately 58.9 seconds) and refreshed 37 categorized Global DFG reports.
- `build.bat global_dfg --test --snapshot-mode=verify`: passed the full Global DFG suite (CTest 6.66 seconds; wrapper approximately 56.7 seconds).
- First `build.bat class_recovery --test --snapshot-mode=verify`: failed 36 of 46 tests at shared report snapshot comparisons after approximately 54.5 seconds; semantic assertions and 10 other tests passed. The generated raw DFG copies were stale because their shared generator now emits structured frontiers.
- `build.bat class_recovery --test --snapshot-mode=rewrite`: passed all 46 tests (CTest 0.59 seconds; wrapper approximately 44.0 seconds) and refreshed the affected categorized report set.
- `build.bat class_recovery --test --snapshot-mode=verify`: passed all 46 tests (CTest 0.52 seconds; wrapper approximately 44.7 seconds).
- The full Global DFG run included `GlobalDfgValueFlowFrontier.StateBudgetReportsAndPagesExactPendingRanges`, which checks budget frontiers retain exact selected ranges and survive value-flow paging. Integration report checks also verify every structured marker is a destination in the requested traversal direction.
- `git diff --check`: passed in under one second; Git reported only LF-to-CRLF working-copy notices.

### Performance and process reflection

This continuation took about 15 minutes 53 seconds from the 13:07 UTC update through 13:22:53 UTC. The six validation commands waited for approximately five minutes in total (42.5, 58.9, 56.7, 54.5, 44.0, and 44.7 seconds). About four minutes went to inspecting frontier semantics and report diffs, three minutes to source/test/documentation edits, and the remaining time to build-output review and progress reporting; these subtotals are estimates. Snapshot-mode changes caused broad CMake/vcpkg wrapper output and rebuilt the affected target slice several times; retaining one mode and batching snapshot review before switching modes would be faster. One initial stale-baseline failure and one dependent stale-baseline failure were recorded and resolved. There were no source compile failures, agent/worktree conflicts, formatter runs, static analysis runs, or full-project test runs.

### Current outcome

G09 is complete for the current Global DFG query families: bounded structured frontiers preserve node/range/context and paging, and both report traversals now annotate their stop points in the requested direction. Global DFG and class-recovery focused suites pass in VERIFY mode. G05 is still partial because page cursors retain completed results rather than a resumable worklist; the complete Program Semantic Model goal remains active, with the other open gates and mandatory fixture/scale matrix still to implement and validate.

## Execution update - 2026-10-16 13:53 UTC - Complete L1 scale gate and bound its report detail

### Timeline and implementation

- Corrected the 10,000-function scale assertion to match the resolver contract: an untouched incoming RCX is returned as a symbolic `local_entry` with exact register storage, and intentionally has no local `value_id`.
- Added focused Global DFG batch-publication tests for caller-before-callee order, one-shot target indexing, returned graph order, duplicate-identity atomic rejection, empty-batch no-op semantics, inventory stability, and the aggregate batch span attributes.
- Adjusted the empty batch span to use the bounded `ok` result category plus `recode.global_dfg.batch_result=empty`; successful non-empty batches use `published`. This keeps empty no-ops out of the telemetry `other` bucket.
- Added a per-section detail limit to semantic-model golden report rendering. Scale reports evenly sample oversized canonical vectors but retain complete model counts and full-model assertions. Refreshed the L1 semantic report from 20,579,605 bytes to 83,510 bytes; its raw Global DFG report remains 35,495 bytes.
- Marked the L1 evidence in the design plan. The scale fixture proves 10,000 manifests, 9,999 adjacent call-argument relations, propagated 64-bit pointer evidence at the root, the exact leaf `+0x10`/four-byte access, and the root ABI binding. It explicitly does not claim that a full context-expanded 10,000-edge slice is memory-bounded; that remains a distinct G05 traversal-scale issue.

### Problems and resolutions

- The first batch-test compile used a nonexistent `resolved_targets` member; the public snapshot exposes resolved functions as `functions`. The same compile caught a non-sized filtered-range assertion; replacing it with `ranges::count_if` fixed both test-only issues.
- The first batch test run passed caller/callee publication but expected the telemetry `outcome` to preserve the literal `empty`. Runtime telemetry maps unrecognized outcome names to `other`; the service now records a successful no-op as `ok` with an explicit bounded batch-result attribute.
- The initial empty-span assertion searched on the wrong normalized outcome and failed one assertion. It now checks the result attribute and expects `ok`.
- A direct source report from the 10k fixture was approximately 20.5 MB because it printed every exact group, type-use, context, and relation row. The renderer now caps only explicitly opted-in scale reports and visibly states each omitted-row count; default reports retain full detail.
- One read-only inspection attempt used Unix `tail` in PowerShell, and one later search expression had an unmatched parenthesis; neither changed files or affected validation.

### Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TenThousandFunctionRelayUsesIterativePointerTransfer --snapshot-mode=verify`: passed. Total wrapper/build time was approximately 42.4 seconds; CTest took 4.54 seconds.
- `build.bat global_dfg --test --gtest_filter=GlobalDfgBatchPublication.* --snapshot-mode=verify`: first attempt failed test compilation after about 30 seconds; corrected compile passed but one empty-span assertion failed in 17.5 seconds. Final focused run passed after about 48.9 seconds total; CTest took 0.08 seconds.
- `build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TenThousandFunctionRelayUsesIterativePointerTransfer --snapshot-mode=rewrite`: passed and refreshed the two L1 reports; total wrapper time was about 42.0 seconds and CTest took 4.38 seconds.
- Full focused feature suites `build.bat class_recovery --test --snapshot-mode=verify` and `build.bat global_dfg --test --snapshot-mode=verify` both passed; wrapper times were about 41.8 and 44.2 seconds, and CTest took 4.71 and 6.22 seconds respectively.
- Report inspection confirmed the complete model totals and leaf/root samples are present, while only the detail rows are sampled. `git diff --check` passed; Git reported only existing LF-to-CRLF working-copy notices. No formatter, static analysis, clean build, or unrelated project suite was run.

### Performance and process reflection

This tranche ran approximately 31 minutes after the prior 13:22 UTC update; investigation and editing accounted for an estimated 12 minutes, the seven wrapper invocations waited about 4.5 minutes in aggregate, and the rest was report inspection, full-suite verification, and coordination notes. The focused batch test caught its contract mistakes before the full Global DFG run. The first scale report exposed a test artifact-size issue that was resolved with opt-in sampling instead of weakening the model assertions. One CMake reconfigure and dependent module rebuild was required for report API edits. No agents, worktree conflicts, formatter runs, or static-analysis runs occurred.

### Current outcome

L1 is implemented and verified in the checked-in suite. Atomic Global DFG batch publication has focused behavior and telemetry coverage. Semantic scale reports are bounded and auditable. G05 remains incomplete: the existing page cursor pages a completed materialized result, and a full deep call-context slice still needs compact route identities and resumable/bounded traversal work before that scale claim can be made. The overall Program Semantic Model goal remains active.

## Execution update - 2026-10-16 14:23 UTC - Add the scalar repeated-call S1.2 case

### Timeline and implementation

- Added `scalar_increment_callee` and `repeated_scalar_callsite_caller` fixtures to the class-recovery integration module. The caller invokes the same Low P-code body with `0x111` and `0x222`, reads each implicit RAX effect into a different local value, and emits no artificial transit COPY in the callee.
- Added `KeepsRepeatedScalarCallsiteInputsAndComputedReturnsSeparate`. It inspects resolved input definitions to prove the constants, verifies both calls return the one static callee `INT_ADD` output, requires separate callsite RAX effects, and runs forward value-flow queries to prove neither result crosses into the other invocation. The service-level relations retain multiple argument and return contexts.
- Generated paired reports at [S1_2ScalarRepeatedCallsiteReturns.md](../services/class-recovery/tests/reports/semantic_model/S1_2ScalarRepeatedCallsiteReturns.md) and [raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/interprocedural/S1_2ScalarRepeatedCallsiteReturns.md). Reviewed the Low P-code constants, call boundaries, static `INT_ADD`, caller effects, and both traversal routes. The raw report renders the arithmetic edge as computed influence, not exact copy.
- Updated [class-recovery test README](../services/class-recovery/tests/README.md) with this coverage.
- Re-audited G05: `value_flow_page` is already implemented, but it pages a completed result retained in a bounded cache. It does not suspend and resume the traversal worklist. The plan's G05 gate therefore remains open; no false completion claim was added.

### Problems and resolutions

- The first focused compile failed in about 6.4 seconds because this test module did not import the short names `FunctionKey` and `PcodeOpcode`. Added local aliases, then the focused build/test passed. This was fixture compilation only; service code did not need modification.
- The full-suite wrapper yielded after 30 seconds before printing its final status, and the orchestration call did not retain the returned process session ID. A process check found no active build/test process; `build/Testing/Temporary/LastTest.log` confirmed the CTest executable had completed with 48/48 tests passing in 7.23 seconds.
- `git diff --check` passed. Git emitted existing LF-to-CRLF notices for already modified tracked files; it reported no whitespace errors.

### Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoveryInterproceduralIntegration.KeepsRepeatedScalarCallsiteInputsAndComputedReturnsSeparate --snapshot-mode=verify`: initial compile failed on missing local aliases after 6.4 seconds; the corrected run passed in 28.7 seconds total, including an approximately 0.10-second CTest invocation.
- After adding explicit assertions that both traversals are complete, the same focused test was run a second time and passed in 29.7 seconds total (CTest 0.10 seconds).
- `build.bat class_recovery --test --snapshot-mode=verify`: wrapper returned after a 30.2-second wait boundary; the saved CTest log confirms the full executable ran 48 tests across 15 suites and all passed (7.23 seconds CTest time).
- Reviewed both S1.2 Markdown reports and verified expected call inputs, shared computed operation, separate call effects, route counts, and the computed `INT_ADD` transition labels.
- `git diff --check`: passed; only line-ending notices appeared. No formatter, static analyzer, or full-repository suite was run.

### Performance and process reflection

This tranche took about six minutes, from the 14:17 UTC investigation to the 14:23 UTC validation review. Investigation and implementation used about three minutes; compile/test waiting took approximately one minute. Two focused build invocations were used (one compile failure and one success), followed by one full feature-suite invocation. The first focused failure was a 6.4-second test-module name issue. The final full-suite process completed successfully, although its final lines were recovered from CTest's saved log because the initial command wait ended at 30 seconds. Reading back the generated reports caught no traversal mismatch. A similar task would be faster by having the command orchestrator print its session ID whenever a synchronous wait yields, and by adding a direct Mermaid parser step to the owning report test workflow.

### Current outcome

S1.2's scalar repeated-call variant now has machine-backed assertions and paired reviewed reports; the class-recovery suite passes 48/48. The goal is still active and incomplete. In particular, result-retaining pagination is not resumable traversal, and the attached fixture's virtual/inheritance adversarial matrix, M0-M21 sequence coverage, L2-L11 scale tiers, compiler lanes, persistence/eviction gates, and full release audit remain outstanding.

## Execution update - 2026-10-16 14:33 UTC - Keep stack-transfer call contexts authoritative

### Timeline and implementation

- Audited `FifthStackPointerTransitsAcrossThreeFunctions` after noticing stack argument edges could expose call-site IDs in `call_chain` while retaining `call_context_id == 0`. The root cause was the stack-route helper appending relay sites only to the legacy vector and assigning the unrelated current traversal context to each edge.
- Changed stack-route construction to resolve each relay's selected callee from its next function in the resolved path, verify that target against the current target snapshot, and intern the relay frames into the result-local parent-linked context table. Edge vectors now materialize from that same route and obey the configured depth cap. Exact suffix/prefix overlap preserves nested prefixes while repeated recursive call sites remain distinct frames.
- Extended the three-function fifth-stack-argument integration case to reconstruct and check exact A-to-B and B-to-C call-site routes, require vector/context consistency, and verify that a zero-length legacy-vector cap still preserves both full routes through context IDs.
- Corrected stale plan language that still described implementation as unauthorized and the `class_recovery` build mode as future work. The plan now states implementation is active, the supplied fixture is mandatory, and unchecked acceptance gates remain open.

### Problems and resolutions

- The first cap test asserted every `call_argument_binding` edge must have a nonempty call context. The slice also returns valid root-local binding edges with context ID zero. Narrowed the cap assertion to the two exact cross-function boundary edges and retained a consistency assertion for local empty-context edges. This was a test-oracle scope error; the route implementation did not fail.
- The first cross-function route assertion passed with the new interned context records; the follow-up cap check confirms the legacy vector can be omitted without losing route reconstruction.

### Validation

- `build.bat global_dfg --test --gtest_filter=GlobalDfgBoundaryIntegration.FifthStackPointerTransitsAcrossThreeFunctions --snapshot-mode=verify`: first focused build/test passed after about 61.3 seconds total across the 30-second wrapper yield and two continuations; CTest took 0.12 seconds. This compiled the Global DFG service and its integration target.
- The same focused test was run again with the legacy-vector cap assertion. It first failed after 18.9 seconds because the test included root-local edges in a cross-function truncation assertion; after narrowing the oracle, the rerun passed in 18.9 seconds (CTest 0.10 seconds).
- `build.bat global_dfg --test --snapshot-mode=verify`: full current Global DFG suite passed in 9.6 seconds; CTest took 6.85 seconds.
- `build.bat class_recovery --test --snapshot-mode=verify`: dependent class-recovery suite passed in about 47.3 seconds across one 30-second wrapper yield and its continuation; CTest took 7.64 seconds.
- `git diff --check` passed for the changed service and integration test. Snapshot VERIFY passed, so no report baseline rewrite was needed. No formatter or static analyzer was run.

### Performance and process reflection

This update ran from approximately 14:25 to 14:33 UTC. Investigation and implementation took an estimated four minutes; focused and full build/test waits consumed about 137 seconds. The first service rebuild took about 61 seconds because several dependent C++ modules were stale; later focused and full checks took 18.9, 9.6, and 47.3 seconds. One test-oracle failure required one short correction and rerun. Running the focused route test before both full suites kept the feedback path narrow. No parallel agents, worktree conflicts, retries due to tooling, formatter, or static analysis were involved.

### Current outcome

Fifth-argument stack routes now have a single reconstructible call-context identity, including when the compatibility vector is truncated. Both Global DFG and dependent class-recovery test executables pass in VERIFY mode. The overall goal remains active: resumable worklist pagination, shared recursive solving, symbolic memory/points-to, exceptional transfers, graph eviction/persistence, most mandatory S1/S2/S3/M/L cases, compiler lanes, and the release audit are still incomplete.

## Execution update - 2026-10-16 14:59 UTC - Add resumable raw slice pages

### Timeline and implementation

- Confirmed that the previous G05 cursor only paged completed transparent value-flow results. Added the first actual resumable worklist API to Core as `GlobalDfgSlicePageRequest`, `GlobalDfgSlicePage`, `GlobalDfgSliceCursor`, and `IGlobalDataFlowService::slice_page` / `release_slice_cursor`.
- Reused the existing iterative slice worklist with an opaque checkpoint that retains pending `SliceState`s, visited keys, policy, target snapshot, and interned call contexts. It now pauses after the requested number of unique top-level worklist states and emits only the current page's nodes, edges, alternatives, frontiers, and newly created context rows. Existing materialized APIs continue using the same traversal without a page limit.
- Added bounded LRU sessions, approximate byte accounting for retained states and analysis overlays, explicit release, sequence-based replay rejection, foreign-service/direction/snapshot checks, and a frontier when continuation retention is disabled or exhausted. Page spans expose bounded counts, work limits, snapshot, completeness, and cursor outcome; eviction emits bounded debug logs.
- Added five focused `GlobalDfgSlicePage` tests covering materialized-result equivalence, A→B→C context reconstruction across pages, replay/foreign/direction/snapshot checks, release, disabled/tiny budgets, LRU eviction, and telemetry.
- Updated the Global DFG/Core READMEs, service guide, test README, and G05 plan status. The G05 gate remains open because `value_flow_page` still computes and retains the complete transparent bit-range result before paging it.

### Problems and resolutions

- The first service compile failed because a local retained-byte counter was declared `const` and adjusted while evicting sessions. Changed it to mutable; this was an implementation error.
- The first test compile attempted vector equality for `GlobalDfgSliceCallContext`, which intentionally has no equality operator. The intra-procedural equivalence case now asserts both route tables are empty; a separate interprocedural test checks exact materialized routes through the public helper.
- An early replay assertion retried a cursor only after its session had completed and correctly received `resource_unavailable`; moved replay verification to immediately after consuming a page while its session remains active, where the contract is `conflict`.
- A GoogleTest macro compile failed because commas inside a braced optional/vector expression were parsed as extra macro arguments. Named expected-route variables fixed the test expression.
- The first A→B→C page test used a gap in instruction addresses and built an incomplete local CFG. The resulting `incomplete_local_cfg` was a fixture issue; made the call and return addresses contiguous and built callee graphs before callers, matching the established transit fixture.
- One initial inspection command used `&&` in Windows PowerShell, which rejected the separator. Two read-only inspection attempts also used Unix `tail` or omitted the worktree path. They made no changes; later reads used PowerShell syntax and an explicit worktree directory.

### Validation

- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgSlicePage.* --snapshot-mode=verify`: first service compilation failed on the const counter after 12.1 seconds; the next compilation reached tests but failed on missing route equality after 53.5 seconds. Subsequent focused runs caught the replay-oracle issue (22.6 seconds), a macro syntax issue (8.4 seconds), and an invalid-CFG fixture (21.3 seconds). Each was corrected.
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgSlicePage.PreservesInterproceduralCallContextAcrossPages --snapshot-mode=verify`: one run failed because the fixture left an instruction-address gap (21.8 seconds); the corrected run passed (21.8 seconds, CTest 0.09 seconds).
- `.\build.bat global_dfg --test --snapshot-mode=verify`: passed the complete Global DFG suite; total wrapper/build time was about 79.3 seconds, CTest took 7.02 seconds.
- `.\build.bat class_recovery --test --snapshot-mode=verify`: passed the complete dependent Class Recovery suite; total wrapper/build time was about 60.2 seconds, CTest took 7.91 seconds.
- `git diff --check`: passed. Git emitted only existing LF-to-CRLF working-copy notices. VERIFY mode produced no golden-report mismatch. No formatter or static analysis was run.

### Performance and process reflection

This tranche covered approximately 16 minutes, from 14:43 to 14:59 UTC. Investigation and editing took an estimated seven minutes; focused and full build/test waits consumed approximately seven minutes, with the remaining time spent on API/docs review and test diagnosis. The test suite exposed three distinct oracle/fixture errors before the full checks. The full Global DFG rebuild took about 79 seconds because Core and service interfaces changed; the dependent Class Recovery build took about 60 seconds. Focused filters were used during iteration, followed by one full run of each affected suite. PowerShell syntax/tooling mistakes cost under one minute. No agents, parallel worktree conflicts, formatter, or static-analysis runs occurred. A future slice cursor should add an interprocedural test before broad validation and should separate raw-slice paging from transparent value-flow paging in its acceptance criteria.

### Current outcome

Raw Global DFG slices can now pause and resume with compact call-context IDs and bounded retention; the new tests and both affected full suites pass. This does not yet fulfill G05's transparent bit-range transition-cursor requirement, and the overall Program Semantic Model goal remains active. Shared recursive solving, symbolic object/points-to analysis, complete fixture gates and scale tiers, persistence/eviction behavior, and the final stress/release audit remain outstanding.

## Execution update - 2026-10-16 15:21 UTC - Verify range-aware frontier reports and resumable value flow

### Timeline and implementation

- Continued the G05 work by checking the two Markdown golden failures from the preceding full Global DFG run. The service already retained the requested intervals in its current structured frontier results; the checked-in reports still described the earlier range-free endpoint state.
- Added focused assertions to `MissingByteOrderKeepsPartialLaneProjectionUnresolved` and the packed-bitfield class-recovery integration test. They require `[32,64)`, `[3,10)`, and `[10,16)` to remain on their respective unresolved frontiers and reject empty ranges where the selected source interval is known.
- Reviewed the two regenerated Mermaid traversals. The frontier endpoint now points from the actual selected SSA node, its label retains the affected range, and the unresolved edge remains conservative. Updated only these two reviewed snapshots using the repository's explicit REWRITE mode.
- Restored VERIFY mode and ran the complete Global DFG CTest target. All 152 GoogleTests in 23 suites passed.
- The resumable transparent value-flow cursor work in this tranche retains its pending transformation worklist, visited-state keys, selected bit ranges, memory-load projections, guards, and call routes between pages. It is bounded by both output count and new work-item count, detects stale referenced graph generations, and reports unavailable continuation scope as frontiers.
- The broader Program Semantic Model goal remains active. The design plan still has open harness/manifest, symbolic-memory/type-solving, dispatch feedback, recursive fixed-point, persistence, fixture-matrix, and scale gates; this update closes only the transparent value-flow pagination and these report-range checks.

### Problems and resolutions

- The preceding full Global DFG run completed 150/152 tests; both failures were golden mismatches in the SIMD missing-byte-order report and packed-bitfield report. Initial inspection mistook the tracked stale report content for the latest generated result. Comparing the actual build-generated reports to the snapshots showed that the current result correctly retained the bit ranges and that only the baselines were stale.
- The first focused VERIFY rerun reproduced the two report mismatches in 1.9 seconds. After adding frontier-range assertions, compilation succeeded, the behavior assertions passed, and VERIFY still reported the expected snapshot differences (22.6 seconds total). The two snapshots were then refreshed in a filtered REWRITE run and verified again in the full suite.
- Switching the snapshot cache between REWRITE and VERIFY caused CMake to reconfigure and rebuild the focused Global DFG test executable each time. Each wrapper call yielded at its 30-second command boundary and completed with one continuation; this was configuration-driven rebuild time, not a code or dependency failure.
- `git diff --check` emitted Git's existing LF-to-CRLF working-copy notices for modified files but reported no whitespace errors.

### Validation

- `build.bat global_dfg --test --gtest_filter=GlobalDfgBitRangeIntegration.MissingByteOrderKeepsPartialLaneProjectionUnresolved:GlobalDfgClassRecovery.RecoversUnalignedPackedBitFieldsThroughTransparentValueFlow --snapshot-mode=verify`: first reproduction failed only on the two stale snapshots in 1.9 seconds (CTest 0.07 seconds).
- The same filtered VERIFY command after adding explicit range assertions compiled successfully and confirmed the assertions; it still failed the two unchanged golden comparisons in 22.6 seconds total (CTest 0.12 seconds).
- `build.bat global_dfg --test --gtest_filter=GlobalDfgBitRangeIntegration.MissingByteOrderKeepsPartialLaneProjectionUnresolved:GlobalDfgClassRecovery.RecoversUnalignedPackedBitFieldsThroughTransparentValueFlow --snapshot-mode=rewrite`: passed both tests and refreshed only their two report baselines in 46.4 seconds total, including CMake reconfiguration and rebuild (CTest 0.19 seconds).
- `build.bat global_dfg --test --snapshot-mode=verify`: passed all 152 tests from 23 suites in 49.9 seconds total; CTest runtime was 4.94 seconds. `build/Testing/Temporary/LastTest.log` confirms the full GoogleTest count and pass total.
- `git diff --check`: passed; only line-ending conversion notices were emitted. No formatting or static-analysis tool was run.

### Performance and process reflection

This tranche covered approximately seven minutes, from 15:14 to 15:21 UTC. About three minutes went to inspecting the mismatch and comparing result/snapshot semantics, about one minute to test and report edits, and roughly two minutes to build/test waiting; the remainder was plan and execution-report review. Two failed focused VERIFY invocations were useful: the first localized the failure to snapshots, and the second verified the new interval assertions while still confirming stale baselines. One filtered REWRITE and one full VERIFY were then sufficient. Switching snapshot modes forced two approximately 46- and 50-second wrapper runs because each reconfigured and rebuilt the focused target. A future report audit should compare `build/test-reports` directly with the owning baseline before attributing a difference to traversal logic. No parallel agents, worktree conflicts, duplicated edits, formatter, or static-analysis runs were involved.

### Current outcome

The transparent bit-range cursor now pauses and resumes its semantic worklist, and the two affected reports show the exact selected range on each incomplete endpoint. The focused regressions and all 152 Global DFG tests pass in VERIFY mode. The Program Semantic Model task is not complete: the unchecked milestones in P0-P12 remain acceptance work, including the complete supplied stress fixture and release/scale audit.

## Execution update - 2026-10-16 16:21 UTC - Canonicalize staged facts and validate full suites

### Timeline and implementation

- Reproduced the full Class Recovery VERIFY failure after the CFG cycle-edge correction. Its semantic assertions passed, but 31 report pairs still reflected older model identities/facts; one additional repeated-callsite test had earlier caught duplicate `SameObject` rows.
- Compared generated reports directly with their checked-in baselines. This exposed a second issue beyond stale goldens: staged pointer and address passes emitted repeated relation rows, and composed guard routes could print the same edge atom twice (`P && P`). Some relation edges also looked identical in Mermaid because their distinct boundary occurrences were omitted from the edge labels.
- Added deterministic semantic-fact canonicalization before model identity and query-index publication. Exact duplicate relations now retain one row with the union of support occurrences; exact duplicate type-use rows are removed. Distinct endpoints, ranges, guards, contexts, boundaries, strengths, transformations, and user hypotheses remain separate facts.
- Normalized guard route atoms and identical complete routes at context interning. Guard conjunction presentation is idempotent only when the function and structured edge atoms match, so equal display strings from different edges are not merged.
- Added regression assertions to disjunctive-guard, address-adjustment, and contextual callsite fixtures. They reject duplicate semantic identities and duplicated guard structure while preserving the existing PHI/call-context assertions.
- Updated semantic Mermaid edges to include their boundary occurrence, and synchronized the Class Recovery README documentation.
- Re-reviewed the null-preserving covariant-return fixture: the non-null arm keeps its `+0x10` adjustment, the null arm reaches the join unchanged, and `resolve_call_output` returns those as separate guarded alternatives.
- Reviewed representative changed reports for M14 address adjustments, disjunctive guards, and distinct pointer callsites. Their new rows correspond to the already asserted signed arithmetic, edge-qualified routes, and invocation contexts; duplicated rows were removed rather than accepted into the baselines.

### Problems and resolutions

- The full Class Recovery VERIFY run reported 32 failing tests. The failures were report snapshot differences caused by corrected CFG/guard facts and existing staged pointer-context facts; the prior duplicate-identity assertion was repaired by seeding existing identity keys, and the remaining actual duplicate report rows were fixed by canonicalization.
- A first focused VERIFY after canonicalization still reported three stale report pairs (disjunctive guard, address mutation, and contextual pointer calls); all new behavior assertions passed. These baselines were intentionally deferred until the report contents and edge boundaries were reviewed.
- The CMake snapshot-mode switches caused reconfiguration and recompilation of the focused test executable. The complete Class Recovery REWRITE run subsequently exercised all 50 GoogleTests, passed every assertion, and regenerated the reviewed report set; the following full VERIFY passed unchanged.
- `git diff --check` passed. Git printed only existing LF-to-CRLF working-copy notices.

### Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoveryInterproceduralIntegration.PropagatesObjectViewsAcrossDistinctCallsiteContexts --snapshot-mode=rewrite`: passed and refreshed the two reviewed callsite snapshots; about 51 seconds including reconfiguration/build, CTest 0.18 seconds.
- The same focused command with `--snapshot-mode=verify`: passed; about 51 seconds including reconfiguration/build, CTest 0.21 seconds.
- `build.bat class_recovery --test --snapshot-mode=verify` before canonicalization: failed in 11.2 seconds, CTest 8.73 seconds; 32 test cases reported snapshot mismatches and 50 GoogleTests executed.
- Focused canonicalization checks for `PreservesDisjunctiveGuardRoutesAndTheirConjunctiveAtoms`, `PropagatesObjectViewsAcrossDistinctCallsiteContexts`, and `ReplacingThunkDeltaRebasesFieldsAndRetractsOldAddressFacts`: compiled successfully and ran all three semantic assertions; CTest 0.10 seconds. The initial VERIFY outcome was expectedly nonzero because those reports had not yet been regenerated; wrapper/build took about 49 seconds.
- `build.bat class_recovery --test --snapshot-mode=rewrite`: all 50 GoogleTests passed, including the composed mega fixture and the 10,000-function relay; CTest 8.27 seconds and wrapper/build about 58 seconds. This refreshed all reports whose full contents had been reviewed by the test assertions and representative machine-level diffs.
- `build.bat class_recovery --test --snapshot-mode=verify`: all 50 GoogleTests passed; CTest 7.93 seconds, wrapper/build about 56.6 seconds.
- `build.bat global_dfg --test --snapshot-mode=verify`: all 152 Global DFG GoogleTests passed across 23 suites; CTest 7.10 seconds, wrapper/build about 52.3 seconds.
- `git diff --check`: passed, with line-ending conversion notices only. No formatter or static-analysis tool was run.

### Performance and process reflection

This update covered about twelve minutes, from 16:09 to 16:21 UTC. Investigation and report comparison took an estimated five minutes; source, test, and documentation edits took about two minutes; build/test waits took about four and a half minutes, with the remainder spent on diff and execution-report review. Snapshot-mode reconfiguration repeatedly rebuilt the Class Recovery test modules, so each required build was grouped around a meaningful focused or full validation. Two VERIFY failures were useful: the first localized the stale report set and a genuine duplication symptom, while the second confirmed all new assertions passed before baseline refresh. A future multi-stage report change should inspect generated-vs-baseline content before any rewrite and add idempotence assertions before the full snapshot run. No parallel agents, worktree conflicts, or duplicated code edits occurred.

### Current outcome

The CFG regression remains fixed, the callsite identity facts are unique, staged semantic relation rows now merge exact duplicate support, repeated guard atoms are normalized, and the report graph labels expose boundary provenance. Full Class Recovery and Global DFG suites pass in VERIFY mode. This closes the current validation checkpoint only; P0-P12 still contain open acceptance gates, including typed Global DFG guard contracts, general symbolic-memory/type solving, the remaining S1/S2/S3 matrix, disk-backed compact persistence/eviction, cross-compiler lanes, and the full L1-L11/200k scale and release audit. The goal remains active.

## Execution update - 2026-10-16 16:33 UTC - Parse every Mermaid report with the pinned renderer

### Timeline and implementation

- Added a test-only npm validator pinned to Mermaid 11.12.2 and jsdom 26.1.0. It recursively extracts fenced Mermaid diagrams from generated Class Recovery reports, Class Recovery baselines, Global DFG reports, and simple-class-recovery reports, and calls Mermaid's parser on each block.
- Registered `class_recovery_mermaid_validation` with CTest when Node and the pinned local npm dependency tree are installed. The test depends on `class_recovery_tests`; `build.bat class_recovery --test` selects both. Added module/test README navigation and install instructions.
- Established jsdom globals before dynamically importing Mermaid because DOMPurify's Node-only factory does not provide the browser instance that Mermaid's flowchart label sanitizer expects. Corrected the standalone README path to the generated report directory.
- The first real parse pass found 80 invalid relation-edge labels: Mermaid treated the interval's `[` as a flowchart shape token. Relation-edge labels now render half-open bit ranges as `begin..end`, while the report explains this shorthand and the adjacent evidence table retains the exact `[begin,end)` notation.
- The next pass isolated two additional failures in the 10,000-function report: the relation-sampling note was emitted immediately after `flowchart LR` inside the Mermaid fence. Moved the note before the fence.
- Rewrote all Class Recovery snapshots after reviewing these renderer-only differences, then reran in VERIFY mode.

### Problems and resolutions

- The first `npm ci` attempt failed because the new validator did not yet have a lockfile (1.3 seconds). Generated the lockfile with `npm install --package-lock-only`, then `npm ci` installed the pinned tree successfully. The network environment printed its existing TLS and npm-config warnings; package installation completed.
- The first parser implementation imported Mermaid without a DOM. That caused DOMPurify API errors across all 1,578 discovered diagrams. Initializing jsdom before dynamic Mermaid import fixed the runtime setup and exposed actual grammar errors.
- The first full REWRITE run compiled and passed the 50 C++ tests, but CTest correctly failed the parser test on the two invalid 10,000-function diagrams. Moving the sample note before the Mermaid fence resolved the remaining parser errors.
- Snapshot-mode changes caused the documented CMake reconfiguration and test-module rebuild. No source-graph or dependency failure occurred.

### Validation

- `npm ci --ignore-scripts`: initial run failed without `package-lock.json` in 1.3 seconds; after lock generation it installed successfully in 14.6 seconds.
- Direct validator pass over `build/test-reports/class_recovery`, `services/class-recovery/tests/reports`, `services/global_dfg/tests/reports`, and `services/global_dfg/tests/simple_class_recovery/reports`: first JS environment attempt exposed DOMPurify setup failure; jsdom-backed parse then reported 80 Mermaid syntax errors, all using bracketed range labels.
- `build.bat class_recovery --clean --test --snapshot-mode=rewrite`: full native build succeeded, all 50 C++ test cases passed in 7.98 seconds, and the Mermaid parser caught the two remaining malformed sampled-graph reports; wrapper/build took about 116.7 seconds.
- `build.bat class_recovery --test --snapshot-mode=rewrite`: all 50 C++ tests and Mermaid validation passed after the final note placement fix; CTest took 14.28 seconds and wrapper/build took about 46 seconds.
- `build.bat class_recovery --test --snapshot-mode=verify`: all 50 C++ tests and Mermaid validation passed with unchanged snapshots; CTest took 59.19 seconds and wrapper/build took about 93 seconds. The parser scans 1,578 diagram blocks from the four report roots.
- No formatter or static-analysis tools were run. The final `git diff --check` and complete status review are pending in this execution slice.

### Performance and process reflection

This slice covered about nine minutes, from 16:24 to 16:33 UTC. Investigation and editing took an estimated two minutes; npm setup, parser experiments, and diff inspection took about two minutes; native builds and CTest waits consumed approximately five minutes. The parser was first exercised directly before CMake registration, which exposed both setup and grammar problems without consuming repeated C++ test runs. The required `--clean` after adding the CTest target rebuilt much of Core and both dependent services once. Switching from REWRITE to VERIFY triggered another CMake reconfiguration/rebuild and a slower parser run; future snapshot-mode checks should avoid unnecessary switches once a report-only change is confirmed. No agents or worktree conflicts occurred.

### Current outcome

All generated and checked-in Mermaid diagrams in the four Class Recovery-related report roots parse successfully, and Class Recovery snapshot verification passes. This is a report-quality checkpoint, not completion of the Program Semantic Model goal. The remaining P0-P12 acceptance gates and the rest of the attached stress fixture still require implementation, testing, and a measured release audit.

## Execution update — 2026-10-16 17:03 UTC - Extend the composed stress fixture and revalidate

### Timeline and implementation

- Resumed the active implementation goal in the isolated Global DFG worktree and checked the outstanding P0-P12 gates against the current design document. All remain acceptance work; this update addresses a specific fixture omission and does not claim the service is complete.
- Reviewed the composed mega fixture against the original user requirements and found that its nested pointer-to-`+0x20` path existed only in the Entity hierarchy. Added the same machine-observed path to the separate Device hierarchy. The source sketch names a structurally matching `MegaNested`, but the test deliberately asserts separate object views and does not infer nominal `SameType` from shape alone.
- Added exact machine assertions for Device `+0x10` pointer-slot width, nested `+0x20` width, different owner groups, and their pointer-path relation. Updated the MUST/MAY oracle and fixture README. The generated semantic report now shows all three actual memory reads (`+0x10`, `+0x20`, and `+0x18`) with widths 8, 4, and 8 bytes, respectively.
- The current composed fixture has 14 machine bodies: two discriminator families, MegaPayload and MegaConfiguration outside those hierarchies, nested pointer observations in each hierarchy, the Win64 fifth stack pointer, a packed XMM lane update, and A-to-B-to-C-to-A recursion with a stop branch. Source sketches are still selected only after each graph has been built.
- The captured process ID from the previous focused test was already gone when queried. Re-running the filtered command confirmed the build was complete and passed. A separate PowerShell `Get-Date -AsUTC` invocation was unsupported by this runner; the shared UTC clock was used for the report timestamp.

### Problems and resolutions

- The fixture omitted the explicitly requested second nested `XXX`-shaped pointer path. Added independent P-code loads rather than adding an oracle-only declaration; the model now retains separate pointee groups, which avoids claiming equality that machine evidence does not prove.
- The nested-path report baselines were refreshed only after the filtered mega test's range, owner-group, and relationship assertions passed. The pinned Mermaid validation also parsed the regenerated diagrams successfully.
- Two tooling-only failures occurred during this update: an expired/unknown exec session ID (the command was rerun successfully) and an unsupported PowerShell UTC parameter. Neither reflected a code or test failure.

### Validation

- `build.bat class_recovery --test --gtest_filter=ProgramSemanticModelMegaIntegration.* --snapshot-mode=rewrite` before the latest nested-path edit: passed in 9.6 seconds with no rebuild; the focused C++ test and Mermaid parser passed.
- `build.bat class_recovery --test --snapshot-mode=verify` before the latest nested-path edit: passed; 2/2 CTest targets, the complete 50-case GoogleTest executable, and Mermaid validation. Wrapper/build wall time was about 62.7 seconds; CTest took 15.39 seconds.
- `build.bat global_dfg --test --snapshot-mode=verify`: passed; wrapper/build wall time was about 51.9 seconds, CTest took 6.69 seconds. This validates the shared graph behavior after guard normalization.
- `build.bat class_recovery --test --gtest_filter=ProgramSemanticModelMegaIntegration.* --snapshot-mode=rewrite` after the nested-path edit: passed; wrapper/build wall time was about 57.4 seconds including snapshot-mode reconfiguration, CTest took 7.44 seconds, and the report parser passed.
- `build.bat class_recovery --test --snapshot-mode=verify` after the nested-path edit: passed; wrapper/build wall time was about 61 seconds, CTest took 14.80 seconds, all 50 GoogleTests and the pinned Mermaid report validator passed. No complete project suite, formatter, or static analysis was run.

### Performance and process reflection

This slice began at approximately 16:55 UTC and ended at 17:03 UTC (about eight minutes). Fixture/document inspection took roughly two minutes, code and oracle edits about two minutes, and native build/test waits about three minutes. Two full focused suites were run because the earlier full verification preceded the nested-path change; the filtered REWRITE was used to refresh only the affected report before broad verification. Snapshot-mode switching triggered one roughly 57-second reconfiguration/build. The vanished process handle and the unsupported date parameter cost under one minute combined. No agents, extra worktrees, concurrent edits, formatter, or static-analysis runs were used. For the next tranche, keep the snapshot mode stable and batch fixture/report edits before invoking the broad suite.

### Current outcome

The mega fixture now satisfies the two-hierarchy nested-pointer shape requirement with field widths and object ownership checked from machine facts, and its generated report passes Mermaid parsing. Focused Class Recovery and Global DFG VERIFY suites pass. Full P0-P12 completion is still outstanding, including the complete S1/S2/S3/M0-M21 fixture matrix, general symbolic memory/lifetime solving, shared SCC summaries, graph-body eviction/persistent-scale validation, and the L1-L11/200k release measurements. The goal remains active.

## Execution update - 2026-10-16 17:11 UTC - Add durable observed-layout shape candidates

### Timeline and implementation

- Added `SemanticObservedLayoutField` and `SemanticObservedLayoutShape` contracts plus an optional shape handle on each object group. Shapes intern identical canonical machine layouts while preserving owner-group identity, field-row support, packed bit ranges, affine strides, observed use categories, read/write direction, and a known-frontier completeness flag.
- Added deterministic shape derivation after semantic fact canonicalization, included shape rows and object-to-shape handles in identity hash domain v8 / public model ID format v10, regenerated shapes after user-hypothesis projection, exposed shape identity through `get_group`, and added aggregate shape counts to the build span and lifecycle log.
- Bumped semantic snapshots to schema v12. The codec writes shape descriptors and support rows, reads schemas v2-v12, rejects invalid or noncanonical handles, and reconstructs each shape from its member field rows before accepting a snapshot. Added legacy snapshot migration updates for schemas v7/v10.
- Added a shape section to semantic Markdown reports. It explicitly says shape similarity does not prove nominal type or allocation identity, shows member groups and field descriptors, and lists the support field rows. The mega fixture verifies that the separate Entity/Device `+0x20/4` pointee views share a shape but remain distinct groups without a `SameType` relation; it also checks query exposure, stable snapshot round-trip, malformed support-handle rejection, and a different parent layout.
- Extended the packed mega fixture assertions to require separate source/destination XMM shape lanes at `[32,64)` with floating-point use evidence while preserving adjacent lane ranges. Added a schema-v11-to-v12 migration regression and advanced the public stable model ID format after adding shape facts.
- Updated module navigation and schema documentation. Generated Class Recovery golden reports now include the new shape section and rules v13 model identity.

### Problems and resolutions

- The first focused compile failed because MSVC rejects a friend function definition inside a local class (`SlotKey`); changed it to a const member ordering operator.
- The next compile exposed a misplaced line in the mega test's `must_not` vector; moved the assertion text into the vector. The analyzer and codec compiled in that attempt.
- Snapshot validation was initially shape-handle based only. Strengthened it to recompute slot descriptors, support field rows, and completeness from the member groups and machine facts, so serialized shape claims cannot silently drift from their provenance.
- Snapshot-mode changes triggered CMake regeneration and repeated test-module compilation. Reports were regenerated only after checking the generated mega table against the exact nested field observations and owner groups.
- `git diff --check` passed. Git emitted only its existing LF-to-CRLF working-copy notices for modified files. No formatter or static-analysis tool was run.

### Validation

- `build.bat class_recovery --test --gtest_filter=ProgramSemanticModelMegaIntegration.* --snapshot-mode=rewrite`: five invocations. The first failed at compile in 20.5 seconds due to the local-class friend operator. The second failed at compile in about 51.8 seconds due to the misplaced test string. The third passed the mega test and report parser in about 40 seconds. The fourth, after codec integrity recomputation, passed the mega test and parser in about 74.5 seconds. The fifth, after malformed-provenance and parent-shape assertions, passed in about 61 seconds including snapshot-mode reconfiguration.
- `build.bat class_recovery --test --gtest_filter=ClassRecoverySnapshotTest.* --snapshot-mode=rewrite`: passed; 2/2 CTest targets, including the filtered snapshot compatibility cases and Mermaid validation; 10.2 seconds.
- `build.bat class_recovery --test --snapshot-mode=rewrite`: passed twice after the report updates; each run executed the complete Class Recovery GoogleTest executable and Mermaid validation; about 19 seconds per wrapper invocation with no C++ rebuild.
- `build.bat class_recovery --test --snapshot-mode=verify`: passed twice after the report updates; complete Class Recovery test executable and Mermaid validation passed. The first mode switch rebuilt and took about 73 seconds; the final run took about 67 seconds including mode-switch reconfiguration/build.
- `build.bat global_dfg --test --snapshot-mode=verify`: passed; CTest 7.25 seconds and wrapper/build about 54.6 seconds including dependent test-module rebuild. This checks that the service-side contract extension did not break the shared Global DFG suite.
- `git diff --check`: passed with line-ending notices only. The generated mega semantic report shows the two nested views in a shared shape with support field rows F3/F5 among the members, while the view IDs remain distinct.

### Performance and process reflection

This execution slice ran from 17:11:47 to 17:25:48 UTC, about fourteen minutes. Implementation and report inspection took an estimated five minutes; compilation, test execution, and snapshot-mode reconfiguration consumed about eight and a half minutes; final diff/report review and this log update took the remainder. The narrow mega test caught two source-level issues before full validation; full-suite rewrites and verifies were then grouped around actual report changes. Toggling snapshot mode twice caused two roughly one-minute CMake reconfigurations and rebuilds; future report changes should be batched before switching modes. No agents, worktree conflicts, duplicate edits, formatter runs, or static-analysis runs occurred.

### Current outcome

Observed-layout candidates are now durable, queryable, provenance-checked, reported, and covered by a composed two-hierarchy regression without introducing a false `SameType` claim. Full Class Recovery and Global DFG verification pass after these changes. This closes one P9 projection slice only; P0-P12 still have substantial open requirements, including the full mandatory S1/S2/S3/M0-M21 coverage, general symbolic memory and lifetime state, recursive SCC summaries, complete type/hierarchy inference, and the 200k/real-program release audit. The active goal is not complete.

## Execution update - 2026-10-16 18:15 UTC - Preserve affine pointer views and formalize the fixture oracle

### Timeline and implementation

- Reviewed the latest tagged-pointer output and found that treating unknown address transforms as explicit opaque roots had prevented `INT_SUB(base, constant)` from retaining a known displacement. Added exact, overflow-checked subtraction-of-constant handling to `resolve_address_expression`; `receiver + 0x20 - 4` again resolves as a `+0x1c` field, while masked pointers remain opaque roots.
- Preserved bitwise-mask semantics on range-exact Global DFG transitions. `INT_AND`/`INT_OR` edges can retain exact selected bit intervals while the whole value remains marked as a mask, so no client can mistake a partial mapping for full pointer identity.
- Added a typed, source-independent S3.5 oracle for tagged pointers, signed relative pointers, and compressed handles. Tests anchor exact source-operation ordinals, ABI pointer width, physical access widths, semantic field offsets, field ownership, allowed/prohibited relations, and explicit frontiers. Relative-pointer tests check sign-bit replication in both directions. Compressed-handle tests check `INT_ZEXT` exact low-bit flow, backward zero-fill of the upper half, and preservation of a 16-byte pool stride as an affine index rather than a large field offset.
- Moved the shared fixture oracle DTOs and verifiers into [class_recovery_fixture_oracle.cppm](../services/class-recovery/tests/class_recovery_fixture_oracle.cppm), registered the module in the test target, and reused it for the existing uncertain-CFG and same-shaped-type cases as well as the new pointer cases.
- Updated Global DFG report categorization so compressed handles join pointer/memory reports under `memory/`; moved the generated baseline only after confirming it was byte-identical to the newly categorized output. Updated the test and report navigation docs.
- Generated and reviewed paired semantic-model/raw-DFG reports for each pointer representation. The signed extension report exposes `INT_SEXT` source bits `[31,32)` to result `[32,64)`, and the compressed report renders a source-free zero-fill edge with value 0. Mermaid validation parses all generated and checked-in diagrams.

### Problems and resolutions

- Initial full verification exposed three regressions: mask transformation labels caused expected golden differences, and the wide-copy test lost its `+0x1c/4` field. Diff inspection isolated the field issue to unhandled `INT_SUB` address normalization; the exact affine case was added and the field assertion then passed. Only the reviewed mask/report changes and restored field view were written to snapshots.
- The first relative/compressed test run expected Global DFG itself to normalize a `+0x10` displacement after a dynamic pointer computation. Raw Global DFG correctly retained an unresolved normalized offset, while the semantic model had a precise +0x10 child view relative to the computed pointer. The machine oracle was corrected to distinguish those layers; field-level +0x10 and separate ownership assertions remain required.
- Adding explicit backward value-flow selections changed only the two raw report tails. Their generated diffs showed the intended sign-replication and zero-fill edges and no unrelated graph changes; those reports were rewritten and then verified.
- CMake reconfigured and rebuilt the dependent test modules when the fixture-oracle module and report-generator dependency were added. No dependency, worktree, or parallel-agent conflict occurred.

### Validation

- `.\\build.bat class_recovery --test --snapshot-mode=verify` before the address fix: failed in 14.8 seconds; 49 of 52 GoogleTests passed, with three named failures (two expected report diffs and the missing wide-copy `+0x1c/4` row). Mermaid validation passed.
- `.\\build.bat class_recovery --test --gtest_filter=ClassRecoveryPackedIntegration.PreservesWideWordCopyAndReportsSubpieceFieldLanes --snapshot-mode=verify`: finished in about 45.7 seconds; all field/range assertions passed after the fix, and only the expected mask-related snapshot diff remained.
- `.\\build.bat class_recovery --test --gtest_filter=ClassRecoveryGuardContextIntegration.RetainsMaskedGuardOperandAndConstantMask:ClassRecoveryPackedIntegration.PreservesWideWordCopyAndReportsSubpieceFieldLanes:ClassRecoveryStress.UnalignedBitFieldsKeepReadComputeAndWriteRanges --snapshot-mode=rewrite`: passed in about 72.4 seconds including CMake reconfiguration; all six affected semantic/raw report snapshots were reviewed and updated.
- `.\\build.bat class_recovery --test --snapshot-mode=verify` after the address fix and report refresh: passed all 52 GoogleTests and both CTest targets; wrapper/build about 56.2 seconds, CTest 13.09 seconds.
- The initial relative/compressed fixture command failed in 24.1 seconds because the raw memory-access manifest expected a normalized +0x10 offset that Global DFG intentionally left unknown behind dynamic pointer arithmetic. After correcting the raw expectation to unknown, the focused pair passed in 21.4 seconds.
- `.\\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.TaggedPointerMaskKeepsBitMappingAndPointeeOwnerSeparate:ClassRecoveryStress.RelativePointerKeepsEncodedOffsetAndPointeeViewSeparate:ClassRecoveryStress.CompressedHandleRemainsAnIndexedScalarBeforePoolDereference --snapshot-mode=verify`: passed in about 50.5 seconds after the report category and raw-tag-role assertions were added; Mermaid validation passed.
- The next two-case VERIFY run intentionally failed snapshot comparison in 28.5 seconds after adding backward sign/zero-extension traversals; the generated report diffs showed the expected two new route diagrams. The filtered REWRITE run passed in about 63 seconds and refreshed only those raw reports.
- `.\\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.UnknownCfgAlternativesKeepFieldEvidenceUncertain:ClassRecoveryStress.SameLayoutDifferentTypesRemainSeparateInterpretations:ClassRecoveryStress.TaggedPointerMaskKeepsBitMappingAndPointeeOwnerSeparate:ClassRecoveryStress.RelativePointerKeepsEncodedOffsetAndPointeeViewSeparate:ClassRecoveryStress.CompressedHandleRemainsAnIndexedScalarBeforePoolDereference --snapshot-mode=rewrite`: passed the five cases and Mermaid validation in about 32.8 seconds after the oracle-module extraction.
- Final `.\\build.bat class_recovery --test --snapshot-mode=verify`: passed all 54 GoogleTests; both CTest targets passed. Wrapper/build took about 62.7 seconds, CTest 16.08 seconds. `git diff --check` passed; Git reported only its existing LF/CRLF worktree notices.
- No Global DFG runtime behavior changed in this slice; report categorization was exercised by explicit class-recovery assertions and generated snapshot paths. No format or static-analysis tools were run.

### Performance and process reflection

This slice ran from approximately 18:04 to 18:15 UTC (about eleven minutes). Investigation and generated-report review took an estimated two minutes, source/test/documentation editing about two minutes, native builds and test waits about seven minutes, and final review/report writing about one minute. The narrow wide-copy test localized the address regression before snapshot updates. Three mode changes between VERIFY and REWRITE triggered expensive CMake reconfiguration/dependent-module rebuilds; future report changes should be grouped before a deliberate mode switch. No agents, duplicate work, or worktree conflicts occurred.

### Current outcome

The service now retains known constant subtraction across an address chain while preserving masked, relative, and compressed pointers as distinct conservative views. S3.5 has three machine-grounded scenarios, explicit forward/backward transform checks, memory-category reports, and Mermaid validation. The reusable typed oracle is available to migrate the remaining scenarios. This does not complete the requested implementation: the remaining P0-P12 gates, including the full S1/S2/S3/M0-M21 fixture matrix, symbolic memory/lifetime state, complete type/hierarchy solving, spillable persistence, and L1-L11/200k release audit, remain active work.

## Execution update - 2026-10-16 18:44 UTC - Validate S3.10 hidden-sret ABI separation

### Timeline and implementation

- Added `ClassRecoveryStress.HiddenSretAndExplicitReceiverKeepAbiPortsSeparate` with two real Win64 Low P-code bodies. The caller allocates a stack result buffer, passes it in RCX, passes the independent input object in RDX, calls the callee, then reads the result field from the stack buffer. The callee stores `Result.payload` through RCX and reads `Owner.field_0x20` through RDX.
- Extended the fixture oracle so individual machine accesses can specify their own ABI argument ordinal. The raw oracle now independently anchors the RCX STORE to ordinal 0 and the RDX LOAD to ordinal 1; semantic checks require distinct object-owner groups and reject crossed call bindings or a false `SameObject` conclusion.
- Added paired semantic-model and raw Global DFG reports under the `semantic_model/` and `global_dfg/abi/` categories. The reports show call-input resolver alternatives, ABI entry identities, fields, traversal diagrams, and the resolver's conservative MAY certainty.
- During final code review, caught an invalid fixture operation: it copied a four-byte loaded field directly to an eight-byte RAX output. Replaced it with a valid `INT_ZEXT`, matching the declared `unsigned long long` source sketch. Documented the local ABI-oracle lambdas with their port-identity and certainty invariants.
- The raw hidden-result forward traversal reaches the correct STORE and reports a partial `unmodeled_dependency_relation` frontier at the memory effect. The report preserves that limitation rather than presenting the traversal as complete; the RDX route to its LOAD is complete. This is a Global DFG memory-effect traversal limitation to revisit separately.

### Problems and resolutions

- The first 4-to-8-byte fixture used a size-mismatched `COPY`; code review identified that as invalid Low P-code despite the earlier test passing. `INT_ZEXT` fixes the fixture semantics, and the regenerated raw report now explicitly shows the extension node.
- The sret pointer's raw forward traversal stops at the STORE with an explicit partial frontier. The fixture asserts the required field-producing edge and leaves traversal completeness conservative. No unrelated Global DFG traversal behavior was changed in this slice.
- Snapshot mode had to switch REWRITE -> VERIFY after the reviewed report change. CMake reconfiguration rebuilt dependent module test sources; the final VERIFY run confirmed the committed snapshots exactly match generated output.

### Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.HiddenSretAndExplicitReceiverKeepAbiPortsSeparate --snapshot-mode=verify`: passed both CTest targets in 11.1 seconds (8.38 seconds in CTest); this was before the `INT_ZEXT` correction.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.HiddenSretAndExplicitReceiverKeepAbiPortsSeparate --snapshot-mode=rewrite`: passed both CTest targets and regenerated the paired reports; wrapper took 58.5 seconds across the 30-second initial wait and 28.5-second completion wait, CTest 7.27 seconds.
- `.\build.bat class_recovery --test --snapshot-mode=verify`: passed both CTest targets after the correction; wrapper took 68 seconds across 30-, 30-, and 7.9-second waits, CTest 16.23 seconds. `class_recovery_tests` and `class_recovery_mermaid_validation` both passed.
- Earlier in this slice, an initial mode-switch build exceeded the 30-second tool yield and its session identifier was not retained by the orchestration wrapper. The process was allowed to finish, then the filtered VERIFY was rerun synchronously and passed. This added about two minutes of wall time; it was an orchestration issue, not a compiler/test failure.
- Snapshot cache ended in `VERIFY`. `git diff --check` passed before the final `INT_ZEXT` edit; rerun it after the next code slice. No formatting or static-analysis tools were run.

### Performance and process reflection

This execution slice took approximately seven minutes from report inspection through final VERIFY. Fixture/test editing took about two minutes, report inspection and review about one minute, compilation/reconfiguration/test waits about three and a half minutes, and documentation/report bookkeeping about half a minute. The two snapshot-mode switches caused nearly two minutes of repeated dependent-module compilation; batching golden changes before switching back to VERIFY remains the fastest workflow. One lost nested-tool session added a roughly two-minute wait/retry; subsequent long commands captured and resumed their session IDs correctly. There were no agent or worktree conflicts, no formatter/static-analysis runs, and no full-project build.

### Current outcome

S3.10 now has a machine-grounded hidden-sret plus non-first explicit receiver fixture, separate field ownership, crossed-binding negative assertions, two reports, and passing focused/full Class Recovery VERIFY. It is a fixture slice only: the traversal's explicit memory-effect frontier remains visible, and P0-P12�including the full S1/S2/S3 matrix, virtual-base/table semantics, mutation M0-M21 suite, persistence/eviction, and scale release audit�remain incomplete. The active implementation goal is not complete.

## Execution update - 2026-10-16 19:15 UTC - Rebase preserved Win64 stack-pointer effects after calls

### Timeline and implementation

- Investigated why a caller's post-call stack-buffer read did not join the callee's hidden-sret write. The caller's effective RSP is represented by a Global DFG call-effect value, while the callee's projected write is expressed relative to entry RSP.
- Added a narrowly qualified preserved-call-effect relation for ABI stack-pointer values. It is derived only when a machine-effect profile proves the register preserved across the call and the pre-call value is uniquely resolvable at the pinned graph/target revision. The resolver returns MAY for this fixture, so the relation and resulting fields remain MAY; the analysis does not promote it to MUST.
- Address normalization now follows that relation before treating the call-effect as an opaque root. Added an exact full-width bit correspondence for the modeled register value, while keeping object/address equality certainty separate.
- Strengthened the hidden-sret fixture with direct resolver assertions, raw and semantic-coordinate checks, field ownership joins, and paired reports. Reviewed and refreshed the Unknown-CFG and loop-PHI reports where conservative address-relation certainty correctly changed from MUST to Unknown under an unknown guard.

### Problems and resolutions

- Initial code referenced `full_bit_range` before its declaration; replaced that use with checked range construction. A subsequent function signature still used the old map value type; updated it to the typed preserved-effect record.
- A first test asserted MUST certainty. The direct resolver evidence was MAY, so the implementation now retains MAY and the test verifies that exact outcome.
- Several iterations failed before semantic assertions: one source edit landed in the wrong test due to a broad patch context, and two compile attempts exposed declaration/type issues. Each was corrected before snapshot updates.
- Existing snapshots first failed because the corrected output changed semantic grouping/certainty. Generated diffs were inspected; only the three intended report pairs were rewritten, then verified.

### Validation

- `.\\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.HiddenSretAndExplicitReceiverKeepAbiPortsSeparate --snapshot-mode=verify`: initial compile failure after 9.16 seconds (helper declaration order); after correction, semantic assertion failed because the stack effect was still opaque.
- Focused hidden-sret iterations then found the pre-call RSP alternative was MAY, and a compile failed after 7.75 seconds due to the outdated address-resolver parameter type. Another compile failed after 6.48 seconds because additional assertions had been inserted into the wrong test; corrected placement compiled.
- `.\\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.HiddenSretAndExplicitReceiverKeepAbiPortsSeparate --snapshot-mode=rewrite`: passed after the implementation and regenerated the focused report, wrapper about 66.4 seconds including CMake snapshot-mode reconfiguration and compilation; CTest about 7.9 seconds.
- `.\\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.HiddenSretAndExplicitReceiverKeepAbiPortsSeparate:ClassRecoveryStress.UnknownCfgAlternativesKeepFieldEvidenceUncertain:ClassRecoveryStress.LoopCarriedPointerPhiKeepsFieldEvidenceAndTerminates --snapshot-mode=rewrite`: passed, wrapper about 66.3 seconds including reconfiguration, CTest about 8.3 seconds.
- `.\\build.bat class_recovery --test --snapshot-mode=verify`: final focused suite passed 56/56 GoogleTests and both CTest targets, including Mermaid validation; wrapper about 67.3 seconds including reconfiguration, CTest 16.88 seconds.
- `git diff --check`: passed; only Git's existing LF/CRLF working-copy notices were emitted. Snapshot cache ended in VERIFY.

### Performance and process reflection

This slice ran for an estimated 30 minutes from the preceding update. Investigation and source/test edits took about 17 minutes; compilation, CTest, and snapshot-mode waits took about 10 minutes; reviewing generated reports and logging this update took about three minutes. Several compile/test retries were required because edits exposed declaration order, certainty expectations, signature drift, and an overly broad patch placement. Two REWRITE runs plus the final VERIFY each triggered roughly one-minute reconfiguration/build work; batching the code corrections before the first report rewrite would have reduced that cost. No agents, worktree conflicts, formatter runs, or static-analysis runs occurred.

### Current outcome

The hidden-sret caller stack read and callee projected write now share a MAY field interpretation at the machine-correct entry-RSP-relative offset, with explicit provenance and tested resolver evidence. All 56 current Class Recovery tests and report parsing pass. This closes only a local ABI/address-analysis slice. P0-P12 and the remaining S1/S2/S3, M0-M21, persistence, and scale acceptance gates are still outstanding; the overall goal remains active.
## Execution update - 2026-10-16 19:30 UTC - Track global, TLS, and stack storage origins

### Timeline and implementation

- Added a six-function Low P-code scenario for exact process-global storage, an explicit TLS address space using the same numeric address, and identical entry-SP-relative stack slots in separate function activations.
- The semantic builder now groups exact absolute roots by `(address-space name, address)` across functions. It emits a MUST `SameObject` edge only for repeated process-wide absolute roots; an address space named `tls` shares a per-thread layout view without claiming one thread-independent runtime object. Frame-relative roots remain function-qualified.
- Assertions check the raw address-space and access-width facts, normalized global/TLS/stack offsets, group membership, the required positive process-global identity, and the forbidden global/TLS/stack identity or type merges. Added paired semantic-model and raw Global DFG report snapshots and documented the test in both test/report navigation files.
- Reviewed the generated semantic report. Its `global_memory_order_unknown` frontiers reflect the independent writer/reader functions and remain visible; no unsupported execution order or source-level type equality is asserted. The raw report Mermaid diagrams are included in the CTest parser sweep.

### Problems and resolutions

- The first compile failed because a context sentinel was not in scope; replaced it with the established `numeric_limits<uint32_t>::max()` representation. The next compile exposed two malformed helper instruction constructions; corrected both.
- Initial semantic assertions assumed that arithmetic over two constants was normalized into a shared base plus displacement. Global DFG correctly kept that computed address opaque, so the fixture now uses repeated exact absolute addresses and asserts only exact-location identity; adjacent addresses are never guessed to be fields of one aggregate.
- The first full VERIFY run compiled and executed 57 GoogleTests, with 55 passing. Two tests had snapshot-only mismatches. Inspection of all four generated diffs showed the expected new absolute-slot `SameObject` relation and one shared read/write field-owner view; pointer-source and pointee ownership stayed separate. Rewrote the reviewed snapshots, then the full VERIFY passed.
- The current TLS distinction relies on the explicit memory-space identity `tls`. Low P-code that lowers TLS through a segment/base register still needs trusted image/TLS-region metadata before it can receive equivalent TLS classification; the test does not claim that frontend recognition exists.

### Validation

- `.\\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.SeparatesStaticTlsAndStackStorageOrigins --snapshot-mode=rewrite`: passed the focused GoogleTest and Mermaid parser in 23.5 seconds total; CTest took 6.48 seconds.
- `.\\build.bat class_recovery --test --snapshot-mode=verify`: first run took about 62 seconds total and exposed the two reviewed snapshot mismatches; 55/57 GoogleTests passed and Mermaid validation passed.
- `.\\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.GlobalPointerSlotTransfersObjectProvenanceAcrossFunctions:ClassRecoveryStress.GlobalSlotWriterAlternativesRemainMayAndSeparate --snapshot-mode=verify`: confirmed both failures were snapshot comparisons only, 10.1 seconds total; Mermaid validation passed.
- The same focused filter in REWRITE mode passed and refreshed the four reviewed report snapshots in about 65 seconds total; CTest took 7.49 seconds.
- Final `.\\build.bat class_recovery --test --snapshot-mode=verify`: passed all 57 GoogleTests and both CTest targets, including Mermaid validation; about 64 seconds total, CTest 14.97 seconds.
- `git diff --check`: passed. Git emitted only its existing LF/CRLF working-copy notices. Build cache ended in VERIFY. No full-project build, formatting, or static-analysis command was run.

### Performance and process reflection

This slice took about six minutes from the first inspection through final verification. Investigation and report review took about two minutes; source/test/doc edits took about one minute; configure/build/test waits took about three minutes. VERIFY and REWRITE mode switches each caused roughly one-minute dependent-module builds. The initial suite run was useful because it verified the new test against existing absolute-slot behavior; report diffs were reviewed before the narrowly filtered rewrite. No agents, duplicated work, or worktree conflicts occurred.

### Current outcome

Exact absolute process-global roots now join cross-function static-storage views; explicit TLS spaces remain separate, and stack frame roots remain activation-local. The new S1.15 subset and its paired reports pass alongside the existing 57-test Class Recovery suite. This closes only exact-origin basics: TLS lowering metadata, stack realignment, lifetime/slot reuse, escaped stack addresses, and spill handling are still open, as are the rest of P0-P12 and the remaining S1/S2/S3, M0-M21, and L1-L11/200k acceptance gates. The overall goal remains active.
## Execution update - 2026-10-16 19:35 UTC - Preserve uncertainty after stack realignment

### Timeline and implementation

- Extended `ClassRecoveryStress.SeparatesStaticTlsAndStackStorageOrigins` with a seventh function that saves entry RSP, allocates a temporary frame, dynamically rounds the working stack base down with `INT_AND ..., 0xfffffffffffffff0`, reads `[aligned_sp + 0x20]`, and restores RSP.
- The test requires the exact `+0x20` displacement relative to the aligned temporary value, a distinct incomplete owner group, and an `opaque_address_root` frontier. It rejects rebasing this access to entry RSP or joining it with global/TLS/other-frame groups.
- Updated the independent source sketch, paired-report explanation, and test/report navigation to explain the opaque frame boundary.
- Reviewed the semantic report: `G4` retains the four-byte `+32` read, appears as incomplete in layout candidates, and the frontier names the address-producing LOAD operation. The renderer includes the new seventh function and its raw control-flow/traversal diagram; Mermaid validation passed.

### Problems and resolutions

- Patch application initially failed because a later patch used the service's underscore spelling in a directory path; no source was changed by that failed patch. The changes were reapplied against the correct `class-recovery` path.
- A broad patch context did not match the actual assertion block; the fixture was updated in smaller anchored edits, then compiled and exercised by the owning test.
- The low-level resolver intentionally treats the alignment mask as an opaque pointer root. The test codifies this current sound behavior instead of inventing a fixed entry-SP delta. The access remains useful at its exact local `+0x20` view.

### Validation

- `.\\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.SeparatesStaticTlsAndStackStorageOrigins --snapshot-mode=rewrite`: passed the focused GoogleTest and Mermaid parser in about 68 seconds, including snapshot-mode reconfiguration; CTest took 7.76 seconds.
- `.\\build.bat class_recovery --test --snapshot-mode=verify`: passed the full Class Recovery suite (57 GoogleTests) and both CTest targets, including Mermaid validation; about 84.1 seconds including reconfiguration and dependent-module build, CTest 13.59 seconds.
- `git diff --check`: passed; output contained only the existing repository-wide LF/CRLF worktree notices. The snapshot cache ended in VERIFY. No formatter or static-analysis tools were run.

### Performance and process reflection

This slice ran from approximately 19:30 to 19:35 UTC (about six minutes). Fixture implementation and docs took roughly two minutes, generated-report review and validation setup about one minute, and build/test waits about two minutes. The REWRITE-to-VERIFY transition rebuilt dependent modules for roughly 84 seconds; keeping the new fixture and its report edits together avoided an extra mode switch. Two patch attempts failed without changing source, costing under a minute. No agents, duplicated work, or worktree conflicts occurred.

### Current outcome

The S1.15 suite now proves exact global/TLS address-space separation, process-global static-slot identity, activation-local entry-SP-relative fields, and conservative treatment of dynamically realigned stack addresses. All 57 current Class Recovery tests pass with snapshots verified. This remains a subset: stack-slot lifetime reuse, escaped stack addresses, stack spills, real-world TLS lowering/region metadata, and broader lifetime/alias analysis still need implementation and tests. All remaining P0-P12 acceptance gates remain active.
## Execution Update — Persisted Object-Origin Contract

### Execution Timeline

- 2026-10-16 19:40 UTC: Continued the object-origin slice: reviewed the schema-v13 encoder/decoder, origin assignment points, migration helpers, and existing fixture expectations.
- 2026-10-16 19:41 UTC: Added schema-v12 downgrade assertions for origin metadata, adjusted older-schema tests to first remove schema-v13-only fields, and synchronized service/test documentation.
- 2026-10-16 19:42 UTC: Ran the focused rewrite-mode build. The first attempt failed after about 69 seconds because GoogleTest's `EXPECT_EQ` macro parsed commas in an inline brace initializer as extra macro arguments. Replaced those expressions with named expected-address values.
- 2026-10-16 19:43 UTC: Re-ran the focused build and tests successfully in about 51 seconds. Both selected GoogleTests passed; CTest also passed the Mermaid report validator (32.33 seconds).

### Implementation Details

- Added durable `SemanticObjectOrigin` metadata to candidate object groups and schema-v13 serialization for absolute memory, explicitly named TLS, and function-scoped stack-frame origins. Dynamic/opaque pointer roots remain origin-less rather than receiving an inferred frame identity.
- Added a schema-v13-to-v12 test downgrade and checked that legacy decoding does not fabricate origin evidence. Updated old schema-v4/v5 migration fixtures to remove v13 origin properties before changing the schema marker.
- Added global/TLS/stack origin round-trip assertions and the report's `Object origin evidence` table. Updated service, source, test, and report documentation for schema v13.
- Relevant files: [class_recovery.cppm](../core/contracts/class_recovery.cppm), [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm), [semantic_snapshot_codec.cppm](../services/class-recovery/src/semantic_snapshot_codec.cppm), [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm), and [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm).

### Problems and Resolutions

- The first focused build failed at two `EXPECT_EQ` calls because the preprocessor treats commas inside braced aggregate initializers as macro argument separators. Named expected values resolved the compile error. No implementation or runtime test failure was observed.
- The focused rewrite run produced the origin-evidence report table; it shows the absolute RAM address, the same numeric TLS address in a distinct space, function-scoped stack frames, and explicit unknown origins for opaque/computed views. The Mermaid validator accepted the generated diagrams.

### Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.SeparatesStaticTlsAndStackStorageOrigins:ClassRecoveryGuardContextIntegration.KeepsTypedDiscriminatorAtomsFunctionScopedAndDurable --snapshot-mode=rewrite` — first attempt failed during test-module compilation after approximately 69 seconds; second attempt passed after approximately 51 seconds.
- Second run: 2/2 CTest entries passed (`class_recovery_tests` with the selected cases, and `class_recovery_mermaid_validation`).
- `git diff --check` passed; Git emitted only existing LF-to-CRLF working-copy notices for files changed in the larger task.
- The complete Class Recovery suite has not yet been rerun after adding the origin contract; broader validation remains pending.

### Performance and Process Reflection

- This slice took approximately 3 minutes 50 seconds from the first schema review to the successful focused validation. Editing and targeted investigation used about 2 minutes; the failed build consumed about 69 seconds and the successful build/test/diagram validation about 51 seconds.
- One failed build was caused by a test-macro syntax constraint, not by the C++ implementation. Named temporaries fixed it without rerunning configuration or rebuilding unrelated targets.
- No parallel agents or worktree conflicts were involved. Running only two relevant GoogleTests bounded code feedback; the CTest wrapper still validates all checked-in Mermaid baselines, taking 32.33 seconds.

### Final Outcome

- The schema-v13 origin contract, legacy migration behavior, and origin-report rendering are implemented and pass focused validation.
- The full Class Recovery test suite and the larger Program Semantic Model plan remain in progress.
## Execution Update - Expose and Verify Object Origins

### Execution Timeline

- 2026-10-16 19:44 UTC: Rewrote all semantic-model report snapshots after reviewing the focused object-origin and typed-guard outputs.
- 2026-10-16 19:44 UTC: The full 57-test run found one stale schema-v12 expectation in the mega integration test (56 passed); changed that test to require schema 13.
- 2026-10-16 19:45 UTC: Re-ran the complete Class Recovery suite in REWRITE mode; all 57 GoogleTests and the Mermaid validator passed.
- 2026-10-16 19:46 UTC: Added `SemanticObjectOrigin` to the public bounded `get_group` result so clients can query origin metadata without inspecting the full model.
- 2026-10-16 19:47 UTC: The origin stress case passed in VERIFY after rebuilding the Core contract, service, and test modules; the full suite then passed again in VERIFY.

### Implementation Details

- Updated the mega fixture's current-schema assertion to schema 13 and regenerated every Class Recovery Markdown baseline. Reviewed the origin table in `SeparatesGlobalTlsAndStackStorageOrigins.md`: it shows exact RAM/TLS coordinates, function-scoped frame origins, and unknown origins for computed views.
- Extended `SemanticObjectGroupView` and `get_group` to return the exact stored origin. The S1.15 stress fixture checks static and stack origin values through that client-facing query.
- Added corresponding API and test documentation. The schema-v13 encoder/decoder still excludes origin fields when downgrading to v12 and older snapshots decode without origin claims.

### Problems and Resolutions

- The first full REWRITE run had one failure because the composed mega test still asserted schema 12. The encoded schema was correctly 13; the stale test assertion was updated, and the full run passed.
- The public query addition changes the Core module contract and caused the expected dependent test modules to rebuild. No further compile errors or snapshot mismatches occurred.

### Validation

- `.\\build.bat class_recovery --test --snapshot-mode=rewrite`: first full run executed 57 tests, 56 passed and one stale schema assertion failed; after correction, all 57 passed and `class_recovery_mermaid_validation` passed (16.92 seconds of CTest time).
- `.\\build.bat class_recovery --test --snapshot-mode=verify`: after the REWRITE run, all 57 tests and Mermaid validation passed; command took about 67 seconds including mode reconfiguration and dependent builds.
- `.\\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.SeparatesStaticTlsAndStackStorageOrigins --snapshot-mode=verify`: passed after the public-query change; dependent build and CTest took about 60 seconds.
- Final `.\\build.bat class_recovery --test --snapshot-mode=verify`: passed all 57 GoogleTests and Mermaid validation; 15.68 seconds total, 13.51 seconds in CTest.

### Performance and Process Reflection

This update took about five minutes from the first full report rewrite through the final verification. The full snapshot-mode transition incurred the longest wait (about 67 seconds); the Core contract change required a dependent rebuild (about 60 seconds). The first full run quickly isolated a single stale version assertion, so the correction was narrow. No agents, duplicated work, or worktree conflicts occurred.

### Final Outcome

- Schema-v13 storage-origin facts are available through both durable snapshots and the public bounded object-group query.
- All 57 current Class Recovery tests and Mermaid validation pass in VERIFY after regenerating the schema-v13 semantic reports.
- P0-P12 and the remaining mandatory fixture matrix are still active; this update closes the origin-metadata/API slice only.
## Execution Update - Validate Serialized Object Origins

### Execution Timeline

- 2026-10-16 19:49 UTC: Audited schema-v13 origin validation on both sides of the codec. Found the decoder rejected malformed rows but the encoder's model validator did not.
- 2026-10-16 19:50 UTC: Added encoder-side origin coordinate, enum, evidence-strength, memory-space, and function-scope checks. Extended the S1.15 stress case with invalid-model and malformed-payload negatives.
- 2026-10-16 19:51 UTC: The focused origin test and Mermaid validation passed, followed by the full Class Recovery suite in VERIFY.

### Implementation Details

- `validate_model` now rejects absolute/TLS origins without a nonempty address-space-qualified address, stack-frame origins without an in-range function scope, unknown origins with coordinates, and enum values outside the contract.
- `ClassRecoveryStress.SeparatesStaticTlsAndStackStorageOrigins` now proves that invalid in-memory origins cannot be serialized and that a JSON-valid schema-v13 payload with an unknown origin kind cannot be loaded.

### Problems and Resolutions

- No further compile, logic, or snapshot failures occurred. The negative malformed-payload test locates the `kind` property inside the first origin object and changes only that numeric token, keeping the rest of the JSON valid so the enum validator is exercised directly.

### Validation

- `.\\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.SeparatesStaticTlsAndStackStorageOrigins --snapshot-mode=verify`: passed the selected test and Mermaid validation; about 65 seconds including dependent rebuild, CTest about 7.11 seconds.
- `.\\build.bat class_recovery --test --snapshot-mode=verify`: passed all 57 GoogleTests and Mermaid validation; 16.20 seconds total, CTest 13.96 seconds.
- No baseline rewrite was needed because the report output did not change.

### Performance and Process Reflection

This slice took roughly two and a half minutes from codec audit through final full-suite verification. Source and test edits took under one minute; dependency rebuild took about one minute because the snapshot codec and test module interfaces changed; full verification took about 16 seconds. The implementation was iterated with the S1.15 case before broad verification. No retries, agents, or worktree conflicts occurred.

### Final Outcome

The schema-v13 origin codec now enforces the same structural invariants when creating and loading snapshots. All 57 current Class Recovery tests and Mermaid validation pass. The rest of the P0-P12 and mandatory stress-plan work remains active.

## 2026-10-16 19:59:59 UTC — S3.12 temporal-state gap identified

- Added the planned historical/current discriminator stress fixture and a focused test covering two reads at distinct SSA identities, exact STORE chronology, reachable field accesses, typed branch predicates, telemetry, and paired raw/semantic reports.
- The first implementation correctly preserved the branch's old `kind == 1` predicate and the post-STORE read's `kind == 2` predicate without rejecting either field access. However, report review exposed a material missing P4 result: the index did not materialize the exact STORE's current `kind = 2` state at the first payload access. Global DFG consequently retained a `stale_local_discriminator_evidence` frontier even though its memory resolver can establish the current value.
- Resolution plan: add a compact, provenance-backed semantic memory-state fact per access point; derive it only from a closed, bounded memory query with a single agreed constant and exact STORE provenance; expose it through group queries, snapshot schema, and reports; then suppress only stale-discriminator frontiers fully covered by those facts. Preserve a frontier whenever any candidate route remains unresolved.
- Validation so far: the focused S3.12 C++ test and Mermaid report check pass in REWRITE mode (CTest 7.85 s), but the generated report was reviewed and found semantically incomplete. Do not count this focused pass as acceptance until current-state facts and final VERIFY are in place.

## 2026-10-16 20:10 UTC - Exact Current Discriminator State and Snapshot v14

### Execution Timeline

- 20:00 UTC: Rebuilt Global DFG and Class Recovery after adding a current-memory-state query to local discriminator analysis. The focused temporal-epoch test passed, and its report visibly contained `kind = 2` at each post-STORE access with no stale-state frontier.
- 20:03 UTC: Inspected the generated report against S3.12: the old `kind == 1` branch remains attached to the original LOAD; exact STORE provenance supplies current `kind = 2`; the later `kind == 2` reload remains a distinct SSA occurrence. No contradictory same-epoch guard was introduced.
- 20:04-20:08 UTC: Added schema-v13 downgrade coverage (origins retained, current-state facts absent), made schema-v12 migration remove both v13 origins and v14 memory-state facts, and renamed snapshot downgrade helpers to reflect the current schema.
- 20:09 UTC: Bumped the canonical model identity format to v12 because memory-state facts now participate in identity; synchronized service documentation.

### Implementation Details

- [global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm) now resolves a stale local tag at the field-access point through the existing bounded memory resolver. It publishes exact-reaching-STORE evidence only when the query is closed, every route agrees on one width-truncated constant, and each route has local same-range STORE provenance. Register-base reassignments and call boundaries remain conservative frontiers.
- [global_dfg.cppm](../core/contracts/global_dfg.cppm) distinguishes guarded historical LOAD evidence from an exact current memory-state fact and retains whole-state certainty separately from each alternative's route certainty.
- [class_recovery.cppm](../core/contracts/class_recovery.cppm), [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm), and [semantic_snapshot_codec.cppm](../services/class-recovery/src/semantic_snapshot_codec.cppm) expose compact access-point memory-state facts through group/node/explanation queries and schema-v14 snapshots. Facts retain the owner, offset/width, access occurrence, context, complete status, current constant, source STORE/value occurrences, route guard, and certainty.
- [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm) verifies the temporal fixture, direct bounded query, group projection, schema-v14 round trip, schema-v13 migration, and historical/current predicate separation. The semantic report includes current-state rows with their STORE provenance.
- Updated service/test READMEs for schema v14, memory-state facts, and model identity v12.

### Problems and Resolutions

- The initial S3.12 report exposed a real gap despite passing its first test run: historical guard preservation worked, but exact reaching STOREs did not yet contribute a current discriminator state and the analyzer reported `stale_local_discriminator_evidence`. The memory resolver already modeled the reaching state, so the fix reuses that authority and only closes the frontier after proving complete consensus and exact STORE provenance.
- The first report inspection showed the per-route STORE certainty as `may` while the aggregate current value is `must`. These answer different questions: an individual store route may be one alternative, while the complete closed set of alternatives agrees on one current constant. The report now displays both levels instead of collapsing them.
- Schema v14 initially had no explicit downgrade test for schema v13. Added a migration fixture so v13 origin facts survive while v14-only state facts are omitted; v12 continues to omit both.

### Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.KeepsHistoricalAndCurrentDiscriminatorEpochsSeparate --snapshot-mode=rewrite`: passed the focused C++ test and Mermaid validation (CTest 7.31 s); the dependent Global DFG and Class Recovery modules were rebuilt, total command about 86 s.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.KeepsHistoricalAndCurrentDiscriminatorEpochsSeparate:ClassRecoveryStress.SeparatesStaticTlsAndStackStorageOrigins --snapshot-mode=rewrite`: passed both focused C++ cases and Mermaid validation (CTest 7.13 s); total command about 60 s.
- The focused schema-v14 golden now reports the exact current `kind = 2` at the payload accesses, preserves the historical `kind == 1` route, and reports zero unresolved frontiers.
- Full Class Recovery VERIFY is pending after refreshing all reports for the new rules v14/model identity v12 output. No formatting, tidy, or unrelated full-project checks were run.

### Performance and Process Reflection

This slice took approximately 11 minutes wall time from the first S3.12 report review to the second focused test completion. About 4 minutes were code/test/doc edits and review, about 2.5 minutes were compile/test waits, and the remainder was fixture/schema inspection and tool handoff. Two focused build-and-test commands ran; both were necessary because the first established the memory-state behavior and the second validated the new serialization migration. No retries after a failed command, agent conflicts, worktree conflicts, or duplicated edits occurred. A direct Global DFG unit fixture for the new current-state case and the full snapshot rewrite/VERIFY still remain useful follow-up checks in the active implementation.

### Final Outcome

S3.12 now records distinct branch-history and current-memory epochs and the durable model preserves exact STORE-backed state. Schema-v13/v12 migration behavior is covered. This work is not a completion of the overall Program Semantic Model goal: the full mandatory fixture matrix, implementation gates, broad snapshot refresh, and final VERIFY remain active.
## 2026-10-16 20:18 UTC - Schema-v14 Golden Refresh and Focused Global DFG Regression Tests

### Execution Timeline

- 20:11 UTC: Added direct Global DFG coverage for exact current tag STOREs and an unknown-value STORE negative. Updated the former stale expectation: a same-range constant STORE is current-state evidence while the earlier LOAD comparison remains branch history.
- 20:12 UTC: Ran the Global DFG discriminator filter; all selected exact-store, unknown-store, and reassigned-base tests passed after rebuilding the DFG test target.
- 20:13 UTC: Ran the full Class Recovery suite in REWRITE mode. It exposed six tests that still asserted schema 13/model identity v10 by literal string; all other 52 tests passed and the Mermaid validator passed.
- 20:15 UTC: Updated the six snapshot-format assertions to current schema/model identity v14/v12, then reran the full suite in REWRITE mode.
- 20:17 UTC: Reran the full Class Recovery suite in VERIFY mode after all goldens were regenerated.

### Implementation Details

- [global_dfg_tests.cppm](../services/global_dfg/tests/global_dfg_tests.cppm) now checks the Global DFG contract at its own service layer: an exact reaching STORE publishes a must current value and operation provenance; an unknown STORE input keeps a stale-state frontier; reassigning the object base still rejects same-object proof.
- Updated schema assertions in [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm) and [class_recovery_mega_integration_tests.cppm](../services/class-recovery/tests/class_recovery_mega_integration_tests.cppm).
- Regenerated semantic and paired Global DFG Markdown reports for the v14 ruleset and v12 model identity, including the temporal-state report.

### Problems and Resolutions

- The first full REWRITE attempt failed six tests because test code still expected schema 13 and a v10 identity even though the writer now correctly emits schema 14 and identity v12. These were stale contract literals rather than codec or model failures; the assertions now check the current public format.
- Switching build modes/snapshot modes triggered CMake/vcpkg reconfiguration and rebuilt the module-test graph. This added roughly one minute to each wrapper invocation but completed without dependency errors.
- The 10,000-function stress case emits a large number of OpenTelemetry SDK warnings in captured test output while still passing. This pre-existing test-log behavior should be bounded/cleaned up as part of the observability and scale gates.

### Validation

- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgDiscriminator.ExactStoreReplacementEstablishesCurrentTagAtLocalAccess:GlobalDfgDiscriminator.UnknownStoreValueKeepsCurrentTagFrontierOpen:GlobalDfgDiscriminator.ReassignedObjectRegisterDoesNotProveSameObject --snapshot-mode=verify`: selected tests passed; CTest 0.39 s; wrapper completed in approximately 55 s including mode reconfiguration and rebuild.
- `.\build.bat class_recovery --test --snapshot-mode=rewrite`: final run passed all 58 GoogleTests and Mermaid validation; CTest 17.05 s, total wrapper approximately 68 s. An earlier run failed the six stale format assertions and is recorded above.
- `.\build.bat class_recovery --test --snapshot-mode=verify`: passed all 58 GoogleTests and Mermaid validation; CTest 16.40 s, total wrapper approximately 69 s due snapshot-mode reconfiguration and rebuild.
- No full-project build/test suite or formatter/static-analysis tool was run.

### Performance and Process Reflection

This verification slice took about eight minutes wall time. Source edits and report review used roughly two minutes; mode transitions, compilation and Mermaid validation used roughly five minutes; the remaining time was investigating the initial six failures. The direct DFG filter ran once, Class Recovery REWRITE ran twice (one failed expectation-only run and one pass), and VERIFY ran once. Repeating the full suite in REWRITE and VERIFY was necessary to refresh reviewed schema-dependent reports and prove that the complete generated output matches. No agents, worktree conflicts, or duplicate edits occurred. A dedicated persistent configure mode or a build wrapper option that avoids unnecessary vcpkg status output could shorten subsequent validation.

### Final Outcome

The exact-versus-unknown current discriminator behavior is now checked directly in Global DFG and end-to-end in Program Semantic Model. Schema v14/model v12 reports are refreshed and all current Class Recovery tests pass in both REWRITE and VERIFY. The broader P0-P12 acceptance matrix and required S1/S2/S3/M/L fixture coverage remain incomplete; the implementation goal stays active.
## 2026-10-16 20:41 UTC - May-Alias Provenance and Snapshot Review (continuation)

### Execution Timeline

- 20:36-20:41 UTC: Resumed from the previous implementation slice, checked the working tree and reviewed the packed-wide-word integration fixture against its generated Global DFG report.
- Confirmed the new `O8 STORE -> O11 LOAD` edge is a possible memory dependency: the 8-byte STORE at receiver offset `+0x18` overlaps the 4-byte LOAD at `+0x1c`, and the transparent-flow route projects source bits `[32,64)` to the loaded lane. The relationship remains dotted/may, so it does not claim an unconditional copy. Backward traversal to the original LOAD still stops at an unresolved source-memory frontier.
- The conditional-alias test now checks a may-alias Unknown route with the concrete second STORE as provenance; an earlier test expectation that demanded a definite second value was corrected because the symbolic address equality is not proven.

### Implementation Details

- [global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm) retains the candidate STORE node on unresolved may-overlap memory alternatives, allowing the traversal and reports to show which possible write caused uncertainty.
- [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm) adds the conditional alias temporal-tag fixture and report checks; [README.md](../services/class-recovery/tests/README.md) documents it.
- Packed-copy report review found the newly surfaced overlap route conservative and consistent with the concrete byte ranges and little-endian projection.

### Problems and Resolutions

- The first conditional-alias assertion expected the query to enumerate a second concrete constant, but Global DFG does not prove that the symbolic `q` address equals `p` merely because `q = p` is a conditional P-code assignment. The test now expects a conservative Unknown may-alias route and checks its STORE provenance. No precise value is fabricated.
- Changing DFG traversal visibility intentionally changed raw integration snapshots. Global DFG reports were regenerated only after review. Class Recovery still has five stale report baselines to inspect and refresh: static dispatch, packed wide-word traversal, historical/current discriminator epochs, partial tag write, and hidden sret/receiver separation. The opaque-call and conditional-alias reports were generated and Mermaid-validated.

### Validation

- Conditional-alias focused REWRITE: passed the C++ case and Mermaid validation; wrapper took approximately 63 s (CTest about 3 s; remaining time was incremental compilation/build orchestration).
- Global DFG VERIFY immediately after provenance change: one expected golden difference in `GlobalDfgClassRecovery.ReconstructsInterproceduralLayoutsFromLowPcode`; 153/154 tests passed. The difference was the new dotted may-memory route. Reviewed it, then ran REWRITE (154/154, CTest 4.71 s, wrapper about 53 s) followed by VERIFY (154/154, CTest 4.32 s, wrapper about 45 s).
- Full Class Recovery VERIFY after the Global DFG golden refresh: 56/61 C++ tests passed; five snapshot comparisons failed for the reviewed may-route/traversal-output changes listed above. Mermaid validation passed. These are outstanding snapshot refreshes; do not count the suite as passing until REWRITE and subsequent VERIFY both pass.
- No format or static-analysis tools were run.

### Performance and Process Reflection

This continuation took about five minutes including report inspection and one focused test, one Global DFG full REWRITE and VERIFY, and one Class Recovery full VERIFY. The Global DFG suite was rerun in rewrite and verify modes because the DFG API behavior changed and the diff was reviewed as an intended visibility improvement. The remaining Class Recovery suite failure was identified at snapshot comparison, so the next efficient step is to refresh only after validating each route and then run the full owning suite once in VERIFY. No agents or worktree conflicts occurred.

### Final Outcome

May-alias STORE provenance is now visible without asserting an exact write, and the packed overlap route is logically consistent with the fixture. Global DFG validation is green. Class Recovery requires five reviewed report baselines to be regenerated and reverified. The overall model implementation and mandatory fixture matrix are still incomplete.
## 2026-10-17 01:43 local (20:43 UTC on 2026-10-16) - Class Recovery Snapshot Reconciliation

### Execution Timeline

- 01:42 local: The Class Recovery REWRITE command completed after the tool's 30-second foreground window; it finished all 61 C++ tests and validated 1,845 Mermaid diagrams across 289 reports.
- 01:43 local: Ran the full Class Recovery VERIFY suite after refreshing the reviewed baselines.

### Validation

- `build.bat class_recovery --test --snapshot-mode=rewrite`: all 61 GoogleTests passed; Mermaid validation passed. The test executable took 6.17 s and Mermaid parsing took 6.74 s. The wrapper spent additional time reconfiguring/building changed C++ module units.
- `build.bat class_recovery --test --snapshot-mode=verify`: passed both CTest entries; GoogleTest executable took 9.39 s and parsed 1,845 diagrams in 15.23 s. Total CTest time was 25.12 s; wrapper completed successfully after incremental rebuild.
- This clears the five snapshot-only failures from the previous VERIFY. The packed fixture’s new may-memory projection is retained as a dotted route, with its unresolved upstream memory frontier still present.

### Problems and Resolutions

- The previous tool call printed only build output rather than the returned session identifier, so its wrapper continued without a controllable session. Process state and `LastTest.log` were used once to confirm completion; subsequent long wrapper calls preserve the session ID and use a single wait.

### Performance and Process Reflection

This reconciliation used one full REWRITE and one full VERIFY because the Global DFG traversal contract and reports changed. Each suite run was necessary to verify both reviewed baseline generation and byte-for-byte output stability. No unrelated full-project validation or formatting ran.

### Final Outcome

Global DFG and Class Recovery focused suites are green after the reviewed provenance output change. The feature is not complete: the remaining architecture gates and required fixture-plan matrix still need implementation and validation.
## 2026-10-17 01:50 local - Requested Checkpoint Commit

### Execution Timeline

- 01:46-01:50 local: Reviewed the staged checkpoint contents, confirmed Mermaid validator dependencies are ignored, and checked the staged diff before committing.

### Validation

- `git diff --cached --check` reported only the generator's intentional final blank Markdown line on generated report snapshots; it reported no source-code whitespace defects. Snapshot output keeps that generated form so VERIFY remains byte-for-byte stable.
- Confirmed staged paths contain no `node_modules`, build outputs, binaries or local environment files.

### Final Outcome

The requested checkpoint contains the current Program Semantic Model service foundation, contracts, Global DFG changes, tests, documentation, and reviewed reports. This commit is a save point, not completion of the overall implementation gates.
## 2026-10-16 21:25 UTC - Signed Virtual-Base Table Routes

### Execution Timeline

- 21:04-21:25 UTC: Continued from checkpoint commit `c9c332fd`, adding and reviewing the S2.8 virtual-base address path and paired report output.
- The first exact-name filtered wrapper invocation returned exit code zero but ran **0 GoogleTests**. `LastTest.log` exposed the non-matching filter; this run is excluded from passing-test evidence.
- A full rewrite run executed all 62 tests and parsed 1,863 Mermaid diagrams. A later full run correctly caught an over-specific relation expectation; inspection showed address normalization anchored the proven result at the constant complete-object root, not at the copied temporary. The fixture and assertion were corrected to use the machine-backed root and the fixture was aligned with the plan's vbptr-relative signed offsets.

### Implementation Details

- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) evaluates address roots that depend on bounded image LOADs, retains exact machine-image read provenance, and only joins computed object views after the evaluator proves one concrete address. It records a must-strength byte-relative relation with the address-calculation and LOAD supports, and counts accepted table-backed subobject relations in the build span and structured completion log.
- [class_recovery_dispatch_integration_tests.cppm](../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm) now covers two vbptr routes to one address: left slot `+0x08` plus signed table value `+0x38`, and right slot `+0x58` plus sign-extended `-0x18`; both reach complete-object `+0x40`. It asserts shared virtual-base grouping and field ownership, while keeping the intermediate right-base view separate.
- The same fixture changes only the right table entry to `+0x28`, rebuilds the semantic model against the new image revision, and proves the virtual-base roots and their field owners split while the earlier model remains immutable.
- A second case relocates a vbptr to an unmapped external table. The model keeps the exact field `+0x08` relative to an incomplete computed pointer view, retains the relocation read, and reports an `opaque_address_root` frontier without a must SameObject/Subobject claim.
- [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm) and [global_dfg_report_generator.cppm](../services/global_dfg/tests/global_dfg_report_generator.cppm) expose installed image regions/bytes and relocation formulas in the paired reports. The test guide now describes these S2.8 scenarios in [README.md](../services/class-recovery/tests/README.md).
- Added paired raw Global DFG and semantic-model snapshots for the resolved diamond, data-only table mutation, and unmapped table entry.

### Problems and Resolutions

- The initial report filter used the test's exact name but the target executable contained no matching registered case at that point; CTest treated zero selected tests as success. A wildcard dispatch-suite filter was used thereafter, and `LastTest.log` confirmed all three dispatch tests ran.
- An initial assertion expected a relation directly from the copied complete-pointer value. The generated model correctly retained the constant pointer source as the normalized address root and separately preserved the copy's exact-bit fact. The test now resolves and asserts that root rather than assuming an intermediate value survives normalization.
- The table entry is relative to the vbptr slot in the supplied fixture plan. The fixture now uses `slot + signed_i32`, including a negative right-side entry, rather than adding the table value to an unrelated base register.

### Validation

- `.\build.bat class_recovery --test --gtest_filter=* --snapshot-mode=rewrite`: one full run passed all 62 GoogleTests and the Mermaid validator (CTest 23.28 s); this was before the final unknown-table and data-only mutation assertions were added.
- `.\build.bat class_recovery --test --gtest_filter=*Vbtable* --snapshot-mode=rewrite`: the resolved-route case passed; the exact prior filter had run zero tests and was not counted.
- `.\build.bat class_recovery --test --gtest_filter=*UnmappedVirtualBase* --snapshot-mode=rewrite`: the unknown-table case passed; the test executable took 0.25 s and Mermaid validation took 41.20 s while the report corpus cache was cold.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryDispatchIntegration.* --snapshot-mode=rewrite`: all 3 dispatch integration tests passed; CTest took 14.85 s, including 14.68 s Mermaid validation. The final report corpus validator accepted all diagrams.
- Two intermediate full rewrite attempts failed one new assertion each while the fixture origin and relation expectation were being corrected (8.01 s and 7.94 s GoogleTest runs); all other tests passed on those attempts. These failures were assertion mistakes in the new test, not hidden or counted as green.
- The full Class Recovery VERIFY suite and affected Global DFG suite have not yet been run after the final fixture/report changes. No full-project suite, formatter, or static analysis was run.

### Performance and Process Reflection

This continuation used about 21 minutes wall-clock. Approximately 7 minutes were spent changing the address-resolution path and authoring the three report scenarios; about 5 minutes were spent inspecting the plan and validating the model/report semantics; build and Mermaid waits consumed about 6 minutes across the focused and full runs, with the remainder spent diagnosing the relation-root mismatch and the non-matching test filter. Repeated snapshot rewrite/validation was necessary because the emitted image evidence and route assertions changed. A full dispatch wildcard was used once the exact filter returned zero tests. No parallel agents, extra worktrees, package downloads, or merge conflicts occurred. Future iterations can save time by checking `LastTest.log` for a nonzero case count immediately after any focused GoogleTest filter and by grouping related report snapshots into one final rewrite/verify cycle.

### Final Outcome

The S2.8 slice now demonstrates signed vbptr-relative table evaluation, convergence to one shared virtual-base address, data-only invalidation, unresolved external table behavior, exact local field offsets, telemetry, and paired reports. Its focused dispatch suite is green. S2.8 still lacks the planned constructor-phase and virtual-call receiver variants, and the broader P0-P12, remaining S1/S2/S3/M/L fixtures, durable-residency and 200k-function release gates remain open; the overall implementation goal is active.
## 2026-10-16 21:50 UTC - Virtual-Base Virtual Dispatch and Checkpoint Preparation

### Execution Timeline

- 21:43-21:50 UTC: Completed the S2.8 virtual-base dispatch slice after the two signed vbtable routes and unmapped-table case. Reviewed the final test fixture, generated raw/semantic reports, working-tree scope, and the most recent CTest log before preparing the requested save-point commit.
- Confirmed the earlier attempted S2.9 construction/destruction-phase test was not applied; no unvalidated partial test is part of this checkpoint.

### Implementation Details

- [class_recovery_dispatch_integration_tests.cppm](../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm) now sends the shared virtual-base pointer through an image-backed vptr and function slot to an actual `CALLIND` method body. Assertions check the concrete method candidate with residual unknown alternatives, the RCX call-argument binding to the callee entry, and the method's field read at virtual-base offset `+0x08`.
- The resolved virtual-base route, table-data-only mutation, and unmapped external table cases each have paired semantic-model and raw Global DFG report snapshots under their categorized `reports/semantic_model/` and `reports/global_dfg/control_flow/` folders. The reports include the exact installed image bytes and relocation formulas that justify the target and signed table offsets.
- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) retains bounded machine-read provenance, joins computed roots only when they resolve to one exact address within a function activation, and derives table-backed subobject relations from the supporting LOAD route. The build span and completion log expose the count of accepted table-backed relations.
- The task report has been updated to distinguish this fully tested S2.8 increment from the still-pending constructor/destructor chronology and the broader design gates.

### Problems and Resolutions

- The initial S2.8 report did not show why the virtual method candidate was resolvable. Paired reports now render the installed image regions and relocations, so the vptr and function-slot evidence can be checked directly against the target candidate.
- An earlier filtered test invocation had selected zero GoogleTests. The filter issue was caught in `LastTest.log`; only nonzero runs are counted below.

### Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryDispatchIntegration.* --snapshot-mode=rewrite`: all 3 dispatch integration tests passed, and Mermaid validation accepted the report corpus.
- `.\build.bat class_recovery --test --gtest_filter=* --snapshot-mode=rewrite`: all 63 GoogleTests passed; Mermaid validation passed. CTest took approximately 18.28 s.
- `.\build.bat class_recovery --test --gtest_filter=* --snapshot-mode=verify`: all 63 GoogleTests passed; Mermaid validation parsed 1,919 diagrams across 301 Markdown reports. CTest took approximately 20.44 s; wrapper wall time was about 84 s due to snapshot-mode reconfiguration and module rebuild.
- The latest `build/Testing/Temporary/LastTest.log` confirms the 63-test executable and Mermaid validator both passed. `git diff --check` found no whitespace errors; only expected LF-to-CRLF working-copy notices were printed.
- No full-project test suite, formatter, or static-analysis command was run.

### Performance and Process Reflection

This slice took about seven minutes wall-clock from final S2.8 review to checkpoint preparation. Roughly two minutes went to code/report review and execution-report updates; focused and full validation consumed most of the remaining time, with the VERIFY mode transition/rebuild accounting for about 84 seconds. The focused dispatch suite ran once, and the complete suite ran once each in REWRITE and VERIFY because report output changed and needed both regeneration and stable-baseline proof. The earlier zero-test filter wasted one short wrapper invocation; subsequent validation confirmed test counts in `LastTest.log`. No agents, worktree conflicts, or duplicate implementation occurred.

### Final Outcome

The S2.8 virtual-base slice now includes signed positive/negative vbtable offsets, convergence of two routes to one base, an actual virtual call through that base, mutation-driven invalidation, unresolved external-table behavior, paired visual reports, and telemetry counters. The checkpoint is ready for the user-requested commit. S2.9 construction/destruction chronology and the remaining P0-P12 design acceptance gates are still open; the overall implementation goal remains active.

## 2026-10-16 21:51 UTC - S2.9 Temporal Vptr and Lifetime Work (in progress)

### Execution Timeline

- 21:51 UTC: Started the next S2.9 stress-plan scenario after checkpoint commit `c06f2748`. Inspected the plan, current static-dispatch evaluator, memory-state contracts, and the existing constructor-vptr test.
- The current service resolves each indirect target from the exact pre-call reaching STORE and already prevents stale initial-image pointers from becoming candidates. The model has discriminator-specific memory-state facts, but no general object-lifetime event contract or deallocation epoch yet.

### Implementation Details

- The next fixture will exercise ordered base/derived vptr writes, derived then base destructor dispatch, and same-address reuse with a new vptr after a deallocation boundary. It will also check slot-read provenance, residual uncertainty, telemetry, and paired reports. Results may require a model-contract extension if the test exposes that current facts cannot represent lifecycle chronology safely.

### Problems and Resolutions

- No implementation issue encountered yet. The prior implementation report's initial idea of a construction/destruction-phase test was not applied before commit; this is a fresh, controlled S2.9 slice.

### Validation

- Read-only inspection only so far; no build or test has been run for this slice.

### Performance and Process Reflection

- Investigation so far took about one minute. It used targeted source/plan searches rather than a broad build or test run. No parallel work or tooling retries occurred.

### Final Outcome

- In progress. The S2.9 test and any required lifecycle representation/implementation remain to be completed and validated.

### 2026-10-16 22:04 UTC - S2.9 Fixture Implemented and Focused Run Green

#### Execution Timeline

- 21:51-22:04 UTC: Added the ordered vptr/lifetime fixture and call-delimited object-view epochs, iterated on compile and semantic failures, then completed a focused REWRITE run.
- The new report exposed that a raw `INT_ADD(const address, const offset)` was deliberately kept as an opaque computed pointer, so its observed access offset was zero. The fixture now introduces a real COPY root before adding `+0x20`, which gives the service an explicit base view and exact field displacement.
- A second report review showed the lifetime frontier was present but the owner group stayed marked complete. The service now marks the later object view incomplete when it crosses a lifetime boundary.

#### Implementation Details

- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) assigns a compact per-function lifetime epoch at calls whose target/effect may be unknown, keys object views by `(function, epoch, root)`, prevents post-boundary absolute/computed addresses from joining earlier views, and emits `object_lifetime_may_have_changed` when a previously observed root reappears. The affected view is marked incomplete; report and telemetry counts expose the decision.
- [class_recovery_dispatch_integration_tests.cppm](../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm) adds base and derived vptr installation, four phase-specific CALLIND targets, derived then base destructor slots, an unresolved external deallocator, and Ped reuse at the same address. It verifies each exact candidate and reaching STORE, target-set incompleteness after prior call effects, separate `+0x20` field views, and the lifetime frontier.
- The semantic and raw graph report snapshots are generated under `reports/semantic_model/` and `reports/global_dfg/interprocedural/`. The raw traversals originate from all four table-slot targets and both same-address field reads.
- [README.md](../services/class-recovery/tests/README.md) documents the S2.9 scenario and its conservative lifetime interpretation.

#### Problems and Resolutions

- The first compile failed because the metadata inventory stores `GlobalDfgFunctionInventoryEntry` values, not graph pointers, and because a ranges-filter fallback could not satisfy the MSVC iterator constraints. The lookup now uses the stable function key directly and rejects an ambiguous fallback with a simple bounded loop.
- The next compile caught use of field names from a different frontier contract revision. The test now checks the contract's `occurrence` and `object_group` fields.
- The first runtime attempt found zero field-relative offset because both ADD operands were constants; a COPY-rooted pointer preserves the `+0x20` layout fact. It also showed that later call-target expressions correctly retain candidates while remaining incomplete across prior opaque calls; assertions now check that precision split directly.
- The following report had the expected lifetime frontier but the test compared a brittle dense occurrence handle. It now checks the object group and explicit `incomplete` status, which are the observable lifecycle guarantees.

#### Validation
- First ` .\build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryAbiIntegration.*` failed after approximately 157 seconds while compiling the new ABI module. The compiler found the namespace and contract member mistakes documented above; no test cases ran.
- Corrected focused REWRITE with the same command passed 2/2 CTest entries: the filtered `class_recovery_tests` executable and Mermaid validation. CTest took 31.38 seconds, including 30.74 seconds for Mermaid; wrapper wall time was approximately 50.5 seconds. It generated two semantic-model and two raw Global DFG snapshots.
- Final ` .\build.bat class_recovery --test --snapshot-mode=verify` passed 2/2 CTest entries: `class_recovery_tests` in 10.98 seconds and Mermaid validation in 13.83 seconds (25.08 seconds CTest total). Wrapper wall time was approximately 128.3 seconds, mostly snapshot-mode reconfiguration and dependent test-module rebuild. Snapshot mode is VERIFY.
- Manual report review confirmed AL preserves only `[8,64)` under its explicit rule; EAX's explicit rule zero-fills the high half; an EAX write without a rule does not reuse the stale caller RAX; truncation yields a distinct opaque pointer view; XMM evidence appears only under the shared direct-vector profile; stack routes bind caller entry `RSP+0x20` STORE to callee entry `RSP+0x28` LOAD; sret RCX and receiver RDX own distinct fields. Mermaid validation accepted the diagrams. `git diff --check` reported no whitespace errors, only normal LF-to-CRLF notices. No unrelated suite, formatter, or static analysis was run.

- `.\build.bat class_recovery --test --gtest_filter=*SeparatesVptrPhasesAcrossDestructionAndAddressReuse* --snapshot-mode=rewrite`: passed the selected GoogleTest (1 test) and Mermaid validation (all reports parsed). CTest took 15.04 s; wrapper wall time was about 101 s because changed C++ module units rebuilt.
- Three earlier build/test attempts failed during S2.9 iteration and were not counted as green: the first compile failed in service source (~35 s); the second compile failed in the new test contract-field names (~60 s); the first compiled runtime attempt failed the field-offset, lifetime-frontier, and post-call completeness expectations (~75 s). A subsequent focused run failed only the frontier-occurrence comparison (~34 s). The failed fixture expectations were revised from the generated report evidence; no code failure was suppressed.
- The broad Class Recovery VERIFY suite has not yet been run after the lifetime-epoch grouping change. No full-project test suite, formatter, or static analysis was run.

#### Performance and Process Reflection

This milestone took about 13 minutes wall-clock. Source and report investigation took roughly five minutes; fixture/service editing took about four minutes; build and test waits consumed about four minutes across four failed feedback cycles and the final green run. The module-heavy rebuild after a small test edit cost about 100 seconds, while the actual selected test took under one second and Mermaid validation about 15 seconds. Narrow iteration caught three implementation/test issues before the broad suite. A small service-only compile target and a persistent test process would reduce feedback time; neither exists in the current wrapper.

#### Final Outcome

The S2.9 construction/destruction/address-reuse scenario and reports now pass their focused validation. It proves target-candidate chronology and prevents a repeated root from being unconditionally merged across unresolved call boundaries. The broader Class Recovery VERIFY suite must still validate the conservative group-splitting change; this task remains in progress.

### 2026-10-16 22:11 UTC - S2.9 Full Verification and Checkpoint Readiness

#### Execution Timeline

- 22:04-22:11 UTC: Reviewed the generated lifecycle evidence, refreshed the affected opaque-call snapshots after confirming the intended object-view split, and completed full-suite VERIFY.
- A first focused snapshot rewrite attempt failed before tests because MSVC could not open one generated object file (C1083: Permission denied). No compiler process remained afterward; rerunning the same command succeeded without a source change.
- Added documentation to the two local fixture helpers found during final source review.

#### Implementation Details

- The S2.9 semantic baseline for OpaqueCallKeepsHistoricalGuardAndLeavesCurrentTagOpen now shows the post-call read in a distinct incomplete object view with an object_lifetime_may_have_changed frontier. Its raw Global DFG snapshot changes only the derived model identity in the analysis-owned view; the canonical graph remains unchanged.
- The construction/destruction/address-reuse test has paired semantic-model and raw Global DFG reports. The diagrams preserve all four target traversals and show each target's current reaching vptr STORE plus immutable table-slot relocation.
- Source changes and remaining limitations are as recorded in the preceding S2.9 milestone. In particular, the current epoch rule treats indirect and external/unresolved direct calls as possible lifetime boundaries; it does not yet consume an explicit transitive no-lifetime/effect summary for known local direct calls. Extending lifecycle effects through local wrappers remains follow-up work before this rule can serve as a complete lifetime model.

#### Problems and Resolutions

- The first full VERIFY after the new grouping rule had all analysis assertions pass but found one stale semantic-report snapshot. The generated-versus-baseline diff showed the intended separation of the post-call read and its incompleteness frontier; the focused REWRITE updated that reviewed baseline and its paired raw-view identity.
- A subsequent build attempt hit the transient MSVC object-file access error described above. The unchanged retry built successfully and produced the expected report snapshot.

#### Validation

- .\build.bat class_recovery --test --gtest_filter=*OpaqueCallKeepsHistoricalGuardAndLeavesCurrentTagOpen* --snapshot-mode=rewrite: selected GoogleTest and Mermaid validation passed; CTest took 10.72 s and wrapper wall time was about 14.7 s.
- .\build.bat class_recovery --test --gtest_filter=* --snapshot-mode=verify: all 64 GoogleTests passed; Mermaid validation parsed 1,985 diagrams across 305 Markdown reports. CTest took 18.94 s (8.69 s for the GoogleTest executable and 10.05 s for Mermaid validation); wrapper wall time was about 77.6 s including snapshot-mode reconfiguration and module rebuild.
- One focused rewrite build attempt failed in about 22.9 s with MSVC C1083 while opening a generated .obj; the same command then passed in about 14.7 s. This was an environment/file-access failure, not a source compile diagnostic.
- git diff --check passed after the final comment review; Git emitted only the repository's expected LF-to-CRLF notices. No full-project suite, formatter, or static analysis was run.

#### Performance and Process Reflection

This verification-closure milestone took about seven minutes wall-clock. Roughly two minutes went to comparing generated and fixed reports and reviewing the fixture/source; focused build/test waits consumed about 38 seconds across the failed attempt and successful rewrite, while the full VERIFY took about 77.6 seconds because the CMake snapshot-mode transition rebuilt module units. The focused rewrite ran once successfully after one file-access retry; the full suite ran once in VERIFY after the reviewed snapshot update. Confirming the actual generated report diff before rewriting avoided broad snapshot churn. No worktree or parallel-agent conflicts occurred. A build mode that does not rebuild all test module units after changing only snapshot policy would shorten this loop.

#### Final Outcome

The S2.9 fixture and its reviewed report baselines pass the complete focused Class Recovery suite. This is a validated checkpoint, not completion of the overall service: path-sensitive lifetime events, effect summaries for known local call wrappers, the remaining S1/S2/S3/M/L fixture matrix, durable residency, and 200k-function release gates remain open.

- Post-staging `git diff --cached --check` reports one extra blank line at EOF in the generated raw-DFG snapshot. The two-line terminator matches the generator output and was retained so the checked-in snapshot remains byte-identical to verified output.

### 2026-10-16 22:22 UTC - S2.9 Transitive Effects Through Local Call Wrappers

#### Execution Timeline

- 22:11-22:22 UTC: Added a fixed-point may-effect summary over direct local call edges, extended the lifecycle fixture with a two-function wrapper chain to an unresolved external deallocator, reviewed both generated reports, updated the two opaque-call snapshots, and completed full VERIFY.
- The fixture's pre-boundary field read now sits immediately before the wrapper call. It binds RCX with an explicit COPY and checks resolve_call_input returns that exact SSA output, so earlier virtual calls cannot accidentally account for the new lifetime split.

#### Implementation Details

- class_recovery_service.cppm now seeds possible lifetime effects at indirect, unresolved, external, missing-body, and ambiguous direct targets, then propagates the may-effect bit backwards through known direct local callees with an iterative worklist. A caller operation starts a new view when its target body has a transitive unknown effect.
- class_recovery_dispatch_integration_tests.cppm routes the reuse boundary through construct_destroy_reuse_image -> release_object_wrapper -> release_object_adapter -> external_deallocate. The test verifies the direct call input binding, exact pre/post +0x20 reads, distinct incomplete object views, phase-specific virtual targets, reaching vptr STORE provenance, telemetry, and paired traversal reports.
- The regenerated semantic and raw DFG reports show both wrapper functions and the caller-to-wrapper argument. The opaque-call report uses the generalized frontier text for local transitive effects.
- This is still a bounded may-effect summary, not a complete lifetime contract. Known local call graphs with no unresolved/indirect/external boundary are treated as not exposing an opaque lifetime effect; inline allocator behavior and CFG-sensitive call reachability are not yet modeled. The operation-order epoch assignment also remains path-insensitive.

#### Problems and Resolutions

- The first report review exposed that the fixture passed no object receiver in RCX after earlier virtual calls had clobbered it. The driver now emits an explicit COPY immediately before the wrapper call, and a direct resolve_call_input assertion confirms the exact value reaches the call.
- The first full VERIFY after generalizing frontier text had all semantic assertions pass but found the expected model-identity and one frontier-line snapshot differences in OpaqueCallKeepsHistoricalGuardAndLeavesCurrentTagOpen. The generated diffs were limited to those expected changes; a focused REWRITE updated the two snapshots, and the following full VERIFY passed.

#### Validation

- .\\build.bat class_recovery --test --gtest_filter=*SeparatesVptrPhasesAcrossDestructionAndAddressReuse* --snapshot-mode=rewrite: passed the selected test and Mermaid validation; CTest took 10.36 s and wrapper wall time was about 75.9 s during the implementation rebuild.
- Repeated the focused S2.9 test after adding the RCX binding assertion: passed; CTest took 10.88 s and wrapper wall time was about 27.5 s.
- .\\build.bat class_recovery --test --gtest_filter=* --snapshot-mode=verify first ran all 64 assertions with 63 passing and one test reporting only the two stale snapshot comparisons; Mermaid passed with 1,997 diagrams across 305 reports. CTest took 19.30 s and wrapper wall time was about 77 s.
- .\\build.bat class_recovery --test --gtest_filter=*OpaqueCallKeepsHistoricalGuardAndLeavesCurrentTagOpen* --snapshot-mode=rewrite: passed the selected test and Mermaid validation; CTest took 9.04 s and wrapper wall time was about 65.8 s because the snapshot-mode transition rebuilt module units.
- Final .\\build.bat class_recovery --test --gtest_filter=* --snapshot-mode=verify: all 64 tests passed; Mermaid parsed 1,997 diagrams across 305 Markdown reports. CTest took 17.07 s (8.17 s test executable and 8.76 s Mermaid validation); wrapper wall time was about 71.9 s including mode reconfiguration and rebuild.
- git diff --check passed for the final unstaged changes, with only expected LF-to-CRLF notices. No full-project suite, formatter, or static analysis was run.

#### Performance and Process Reflection

This follow-up took about eleven minutes wall-clock. Roughly three minutes went to implementation and source/report review, about three minutes to compare generated snapshots and correct the fixture receiver, and about five minutes to compiler/test waits across five wrapper invocations. The two full-suite runs and three focused runs were each purposeful: implementation feedback, exact argument validation, baseline diagnosis, baseline rewrite, and final VERIFY. Snapshot-mode changes forced two near-minute module rebuilds; retaining a dedicated report-only rewrite target would shorten that part of the loop. No parallel worktree or agent conflicts occurred.

#### Final Outcome

The known-local-wrapper case now propagates unresolved lifetime effects across two direct call edges, and the complete Class Recovery test/snapshot suite passes. The implementation goal remains active: CFG-sensitive lifetime versions, explicit effect contracts and inline lifetime-changing behavior, the remaining mandatory fixture matrix, durable graph-independent residency, and measured 200k-function scale are still open.
### 2026-10-16 22:22 UTC - CFG-Sensitive Lifetime Histories and Loop Widening

#### Execution Timeline

- 22:22-22:43 UTC: Replaced address-ordered lifetime epochs with reachable-CFG dataflow, added a conditional opaque-call merge fixture and a loop-carried lifetime fixture, generated four paired reports, and completed full Class Recovery VERIFY.
- The first focused build compiled successfully but the fixture searched for a LOAD at `merge + 1`; address calculation and LOAD share the merge instruction. The fixture anchor was corrected to the actual instruction address.
- The first two-test REWRITE run passed the CFG-merge test but the loop report helper rejected forward traversal from unused LOAD outputs. Both results now have explicit COPY consumers, so reports show real forward value flow without weakening validation.

#### Implementation Details

- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) now assigns lifetime views from reachable CFG paths. Each possible lifetime-changing call site contributes an interned bit to a persistent binary set; blocks union predecessor sets to a finite fixed point. This keeps address layout out of path ordering and lets loop dataflow converge without execution unrolling. Functions without possible lifetime effects skip the CFG analysis, and empty epoch/uncertainty entries are implicit to limit per-operation storage.
- Divergent predecessor histories, merges after any possible lifetime effect, and loop headers carrying lifetime effects taint their reachable suffix. Field observations in those regions remain queryable but their object group is incomplete and carries `lifetime_history_join_is_ambiguous`. The loop abstraction intentionally summarizes repeated visits to one static call site and does not count dynamic iterations.
- [class_recovery_dispatch_integration_tests.cppm](../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm) adds `JoinsLifetimeHistoryByControlFlowRatherThanAddressOrder`, where the lower-address merge precedes the call block in graph layout, and `MarksLoopCarriedLifetimeHistoryIncomplete`, where one call site is revisited on a self-loop. Both assert exact +0x20 field offsets, object-view completeness/identity behavior, and paired semantic/raw graph reports with forward and backward traversal origins.
- [tests/README.md](../services/class-recovery/tests/README.md) describes the new CFG and loop scenarios. The paired snapshots are [LifetimeHistoryUsesCfgNotAddressOrder semantic model](../services/class-recovery/tests/reports/semantic_model/LifetimeHistoryUsesCfgNotAddressOrder.md), [raw graph](../services/class-recovery/tests/reports/global_dfg/control_flow/LifetimeHistoryUsesCfgNotAddressOrder.md), [LoopCarriedLifetimeHistoryRemainsIncomplete semantic model](../services/class-recovery/tests/reports/semantic_model/LoopCarriedLifetimeHistoryRemainsIncomplete.md), and [raw graph](../services/class-recovery/tests/reports/global_dfg/control_flow/LoopCarriedLifetimeHistoryRemainsIncomplete.md).

#### Problems and Resolutions

- The incorrect merge LOAD address was fixed in the fixture; the service compiled before the correction.
- The loop fixture initially supplied no value consumers, so the report generator correctly rejected empty forward traversals. COPY operations now preserve concrete consumers, and both traversal directions are included in the snapshots.
- Full-test logs contained 130,300 OpenTelemetry SDK warning events, summarized by the existing bounded handler during `TenThousandFunctionRelayUsesIterativePointerTransfer`. Tests still passed. `OTEL_EXPORTER_OTLP_ENDPOINT` was unset and a local listener existed on port 4318, but the SDK handler intentionally discards exporter message text; the precise warning cause remains unknown and is not attributed to this change.
- The persistent boundary set is a finite static-site abstraction. Repeated executions of a lifetime-changing site do not receive separate per-iteration identities; the loop frontier explicitly records that lost precision. Full symbolic allocation/deallocation contracts remain open work.

#### Validation

- `.\build.bat class_recovery --test --gtest_filter=*JoinsLifetimeHistoryByControlFlowRatherThanAddressOrder* --snapshot-mode=rewrite`: first run failed only the fixture's `merge + 1` address lookup after successful compilation; corrected focused rerun passed (CTest 9.20 s, wrapper 24.5 s).
- `.\build.bat class_recovery --test --gtest_filter=*JoinsLifetimeHistoryByControlFlowRatherThanAddressOrder* --snapshot-mode=verify`: passed after the CFG reachability/empty-state optimization (CTest 12.38 s, wrapper about 85.8 s including snapshot-mode reconfiguration and rebuild).
- `.\build.bat class_recovery --test --gtest_filter=*JoinsLifetimeHistoryByControlFlowRatherThanAddressOrder:*MarksLoopCarriedLifetimeHistoryIncomplete --snapshot-mode=rewrite`: first run failed because the loop loads had no forward consumers; corrected rerun passed both tests and Mermaid validation (CTest 9.00 s, wrapper 23.84 s).
- Final `.\build.bat class_recovery --test --gtest_filter=* --snapshot-mode=verify`: all 66 GoogleTests passed; the test log records 23.405 s in GoogleTest and CTest reports 36.74 s. Mermaid validation passed for 2,033 diagrams across 313 Markdown reports in 85.53 s. Total CTest time was 124.52 s; wrapper wall time was about 4.1 minutes, including snapshot-mode reconfiguration and module rebuild.
- `git diff --check` passed with only expected LF-to-CRLF notices. The full project suite, formatters, and static analysis were not run.

#### Performance and Process Reflection

This milestone took about 21 minutes wall-clock. Code/fixture/report editing took an estimated eight minutes; source, contract, report, and test-log investigation took about four minutes; build and test waits consumed roughly nine minutes across six focused/full wrapper invocations. Two invocations exposed fixture-only failures and were retained in this record. Changing snapshot mode forced a broad module rebuild twice; after baselines exist, future iterations should stay in VERIFY and avoid that cost. The full Mermaid scan is now the longest final check at 85.53 seconds. No parallel-agent or worktree conflicts occurred.

#### Final Outcome

Lifetime boundaries now follow reachable CFG routes instead of operation address order. Conditional merges and loop-carried effects are represented as incomplete semantic views with explicit frontiers and visual reports. The complete Class Recovery VERIFY suite passes. This closes only CFG path joining for the current may-effect abstraction; explicit lifetime contracts, richer allocation/deallocation semantics, remaining design-plan fixture gates, durable graph eviction, and the 200k-function release audit remain outstanding.
- Post-staging `git diff --cached --check` reports one extra blank line at EOF in each new raw-DFG baseline. Both match the verified generator output byte-for-byte; they are retained to keep snapshot VERIFY exact.
### 2026-10-16 22:48-22:57 UTC - Explicit External Lifetime-Effect Contracts

#### Execution Timeline

- 22:48 UTC: Confirmed the preceding CFG-lifetime checkpoint commit (`beba6c2e`) and a clean worktree; reviewed P2-P9 and the stress-fixture requirements to select the next bounded design gate.
- 22:49-22:52 UTC: Added the external lifetime-effect contract to the public PSM build policy, lifetime summary solver, stable model identity, telemetry, schema-v15 persistence, model validation, and report renderer. Added a dispatch fixture that builds the same Low P-code under no-end and may-end contracts, plus duplicate-target rejection coverage.
- 22:52 UTC: An initial compile-only `build.bat class_recovery` invocation failed because this wrapper's class-recovery mode unconditionally names the test executable while BUILD_TESTING was disabled. Re-ran through the supported `--test` workflow.
- 22:53 UTC: First focused REWRITE run compiled, then exposed a fixture error: the second field address used volatile RCX after CALL, so it did not refer to the same SSA pointer. Preserved the incoming pointer in a unique SSA copy and reran.
- 22:54 UTC: Focused REWRITE passed and generated the four semantic/raw report snapshots. Reviewed the no-end and may-end field ownership, frontier, and report manifest.
- 22:55-22:56 UTC: Focused VERIFY and full Class Recovery VERIFY both passed; the final complete check took 20.19 seconds at the wrapper, with all 68 GoogleTests and Mermaid validation passing.

#### Implementation Details

- [class_recovery.cppm](../core/contracts/class_recovery.cppm) adds `SemanticExternalLifetimeEffectContract` and a bounded build-policy list. Each trusted row is keyed by exact code address and provider-owned version ID; presence means the narrow lifetime statement is complete, while absence stays unknown.
- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) validates IDs, addresses, duplicate targets, and the input bound; stores a canonical copy in the immutable model; hashes nonempty contract sets into model identity; propagates the lifetime-only summary through local direct-call wrappers; and records a bounded count on the build span and required lifecycle log. A no-end summary does not make the call target known or suppress other unknown memory effects.
- [semantic_snapshot_codec.cppm](../services/class-recovery/src/semantic_snapshot_codec.cppm) writes schema 15, reads schemas 2-15, validates canonical contract rows, and migrates earlier snapshots with an empty contract set.
- [class_recovery_dispatch_integration_tests.cppm](../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm) verifies shared object view for a no-end contract, separate incomplete view and frontier for a may-end contract, schema round trip and model-identity difference, and the build-span contract count. [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm) rejects duplicate target contracts and updates current-schema migration fixtures.
- Added paired generated reports: [no-end semantic model](../services/class-recovery/tests/reports/semantic_model/ExternalLifetimeContractDeclaresNoEnd.md), [may-end semantic model](../services/class-recovery/tests/reports/semantic_model/ExternalLifetimeContractAllowsLifetimeEnd.md), and the corresponding raw DFG reports under [control_flow](../services/class-recovery/tests/reports/global_dfg/control_flow/).
- Updated [service README](../services/class-recovery/src/README.md) and [test README](../services/class-recovery/tests/README.md) for schema 15 and the new contract scenario.

#### Problems and Resolutions

- The first fixture incorrectly reused RCX after an opaque call. Since the ABI call effect replaces that volatile register value, the post-call field was rooted at a different SSA value independent of the new contract. Saving the original pointer before the call corrected the test so both accesses use the same root.
- The compile-only wrapper invocation failed with `ninja: error: unknown target 'class_recovery_tests'` because tests were not configured. The repository-prescribed `build.bat class_recovery --test ...` workflow reconfigured BUILD_TESTING and compiled successfully.
- The contracts cover only whether a target may end any existing reachable object's lifetime. They do not yet specify per-argument destruction, fresh allocations, alias-scoped memory reads/writes, exceptions, or return effects. The Global DFG call remains opaque for those dimensions.

#### Validation

- ` .\\build.bat class_recovery`: failed in 7.80 seconds at target selection because the test target was absent with BUILD_TESTING disabled; no C++ compilation ran.
- ` .\\build.bat class_recovery --test --gtest_filter=ClassRecoveryDispatchIntegration.AppliesExternalLifetimeEffectContracts:ClassRecoveryServiceTest.RejectsDuplicateExternalLifetimeEffectTargets --snapshot-mode=rewrite`: initial run compiled and failed three semantic assertions due to the fixture's RCX reuse; CTest took 32.79 seconds before Mermaid completed. This was a fixture defect, not a service failure.
- Same focused REWRITE command after preserving the SSA pointer: passed; CTest took 9.44 seconds and wrapper wall time was 25.79 seconds. Both contract scenarios produced the expected view split/no-split, exact +0x20 offsets, snapshot identity, telemetry, and report content.
- Same focused command with `--snapshot-mode=verify`: passed; CTest took 11.60 seconds; wrapper wall time was about 68.1 seconds, mostly snapshot-mode reconfiguration and dependent module recompilation.
- Final ` .\\build.bat class_recovery --test --gtest_filter=* --snapshot-mode=verify`: passed all 68 GoogleTests from 16 suites (8.689 seconds in GoogleTest; 8.73 seconds in its CTest entry) and Mermaid validation (2,069 diagrams across 321 Markdown reports, 8.85 seconds). Total CTest time was 17.61 seconds; wrapper wall time was 20.19 seconds.
- `git diff --check` passed; only Git's expected LF-to-CRLF notices appeared. No formatter, static analysis, or full-project test suite was run.

#### Performance and Process Reflection

This milestone took about nine minutes wall-clock. Roughly four minutes went to contract design, implementation, fixture/report review, and schema migration updates; about one minute was investigation; around four minutes were command/build/test waits including two purposeful failed iterations. The focused no-end/may-end fixture is fast (0.11 seconds GoogleTest) and its Mermaid scan took 11.19 seconds after cache warm-up. Snapshot-mode reconfiguration forced one 68-second wrapper run; leaving VERIFY configured before the final suite kept the broad validation at 20.19 seconds. No worktree or parallel-agent conflicts occurred. A reusable schema-downgrade helper reduced migration churn; future contract families should follow that pattern and add contract semantics in bounded dimensions rather than overloading one global effect bit.

#### Final Outcome

Exact-address external lifetime summaries are now accepted, validated, included in model identity, persisted in schema 15, reflected in span/log telemetry, and used by lifetime-history partitioning. Both positive and negative behavior have semantic and raw DFG report snapshots, and the complete focused service suite passes. This is one completed lifetime-effect input capability, not completion of PSM: argument-scoped effects, allocator/return semantics, G06/G07/G10, durable graph-body eviction, the broader S1-S3 and M0-M21 matrix, composed stress gates, and release-scale auditing remain open.- Final post-review ` .\\build.bat class_recovery --test --gtest_filter=ClassRecoveryDispatchIntegration.AppliesExternalLifetimeEffectContracts --snapshot-mode=verify`: passed; the fixture ran in 0.11 seconds, Mermaid parsed the report set in 10.59 seconds, and CTest took 10.74 seconds. Wrapper wall time was 88.5 seconds because CMake reconfiguration rebuilt dependent module test units. This rerun includes the final service-source cleanup and explanatory comments.
### 2026-10-16 23:01 UTC - Automatic Iterative Indirect-Target Discovery (in progress)

#### Execution Timeline

- 23:01 UTC: Confirmed the external lifetime-contract checkpoint is committed as `f8413f92` and the worktree is clean. Reviewed the P7 requirement `VtableDiscoveryUnlocksMoreDiscovery` and traced the one-pass overlay target discovery path.
- 23:01 UTC: Began adding a separate bounded feedback-round policy; next steps are to feed the current immutable overlay into Global DFG memory queries, discover targets to a stable epoch, add a two-step integration fixture with paired reports, then run focused and complete Class Recovery VERIFY.

#### Implementation Details

- [class_recovery.cppm](../core/contracts/class_recovery.cppm) now declares the configurable maximum number of static-dispatch feedback rounds and the hard accepted limit. The service algorithm and fixture are still in progress.

#### Problems and Resolutions

- Inspection confirmed that static target discovery currently evaluates indirect calls once and the evaluator's memory queries omit the analysis-local target overlay. Therefore, callee memory effects cannot expose a second indirect target during the same build. No runtime/test failure has been observed in this in-progress milestone.

#### Validation

- `git status --short` was clean before edits; latest checkpoint is `f8413f92`.
- No build or test has been run for the in-progress feedback-round policy yet.

#### Performance and Process Reflection

- Current milestone duration is under two minutes at the time of this update. Investigation has taken about one minute; editing is just starting. Build/test wait and retries are not yet applicable. No parallel worktrees or agents are involved.

#### Final Outcome

- Pending. This report section will be completed after iterative target discovery, its integration report snapshots, and focused validation are finished.
### 2026-10-16 23:01-23:16 UTC - Automatic Iterative Indirect-Target Discovery (completed milestone)

#### Execution Timeline

- 23:01-23:04 UTC: Confirmed that the prior checkpoint `f8413f92` was clean and traced the one-pass target resolver. The static target evaluator did not pass the current query overlay to Global DFG memory reads, so a resolved callee could not expose a second indirect target.
- 23:04-23:10 UTC: Added a configurable bounded feedback-round limit, immutable overlay epochs, per-round target-expression evaluation, monotone candidate union, cancellation checks, budget frontiers, and aggregate span/log fields. Added an image-relocated A -> global STORE -> B integration fixture and an invalid-policy test.
- 23:10 UTC: The first compile exposed test use of non-existent occurrence members and a missing telemetry namespace qualifier. Reworked the fixture to use the test module's stable-occurrence helper.
- 23:11 UTC: The second compile exposed comma-containing macro arguments and an assertion against a service-local counter. Wrapped address expressions for GoogleTest and asserted the captured span instead.
- 23:12 UTC: The first compiled fixture run reached report generation but the selected B LOAD had no forward consumer. Added a real Low P-code COPY consumer so the route report contains a meaningful forward traversal.
- 23:12-23:14 UTC: Re-ran paired report REWRITE, the focused dispatch/static-dispatch VERIFY set, and the complete Class Recovery VERIFY suite. Reviewed the candidate facts, receiver binding, residual unknowns, field offset, and generated Mermaid reports.
- 23:15 UTC: Final full VERIFY after adding budget-exhaustion telemetry flags passed; `git diff --check` passed with only expected line-ending notices.

#### Implementation Details

- [class_recovery.cppm](../core/contracts/class_recovery.cppm) adds `maximum_static_dispatch_feedback_rounds` (default 8) and a hard upper bound of 64. Invalid zero or above-bound values fail request validation.
- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) gives the static target evaluator the current immutable Global DFG overlay for memory queries. Each discovery pass reads one pinned epoch, unions newly found candidate addresses into a fresh overlay, advances the epoch and deterministic session identity only after a productive full pass, and repeats until stable or bounded. Candidate rows preserve the existing residual-unknown alternative; this milestone does not claim target-set exhaustiveness. Partial inventory skips discovery with an explicit frontier. Cancellation is checked between rounds, and round/evaluation exhaustion produces explicit model frontiers and bounded span/log fields.
- [class_recovery_dispatch_integration_tests.cppm](../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm) adds `VtableDiscoveryUnlocksMoreDiscovery`: a read-only relocation resolves driver CALLIND A, A writes B to a writable global slot, and a later driver CALLIND resolves B in the next overlay epoch. The test verifies at least two productive rounds plus a stabilization round, the exact B candidate, the second call's RCX argument binding, B's `+0x20/4` field, open residual unknowns, no shared-registry mutation, captured telemetry, and invalid feedback-budget rejection.
- Generated paired snapshots are [semantic model](../services/class-recovery/tests/reports/semantic_model/VtableDiscoveryUnlocksMoreDiscovery.md) and [raw Global DFG](../services/class-recovery/tests/reports/global_dfg/control_flow/VtableDiscoveryUnlocksMoreDiscovery.md). The semantic report records the writable-slot image read as unresolved while retaining B from A's interprocedural STORE; the call remains MAY with a residual unknown target.
- [Service README](../services/class-recovery/README.md), [implementation README](../services/class-recovery/src/README.md), and [test README](../services/class-recovery/tests/README.md) now explain the bounded iterative overlay behavior and its test.

#### Problems and Resolutions

- Initial test code assumed occurrence rows exposed `node` and `id` fields. The public model actually stores `function_index`, `kind`, and `local_id`; the existing `dispatch_model_occurrence` helper now performs that lookup.
- GoogleTest macro parsing treated commas inside `Address{...}` as extra macro arguments. Parenthesized the expected address values.
- Report validation correctly rejected a forward traversal that ended at an unconsumed LOAD. Added a Low P-code COPY consumer while keeping the field observation anchored to the original LOAD.
- The mutable shared target registry remains unchanged. Overlay candidates remain MAY/unknown until a separate target-completeness proof exists; this is an intentional conservative limitation of the current target model.

#### Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryDispatchIntegration.VtableDiscoveryUnlocksMoreDiscovery --snapshot-mode=rewrite`: the first invocation failed at compile after 74.8 seconds due to occurrence/namespace API mistakes; a second compile attempt failed after 14.8 seconds due to GoogleTest macro parsing and a bad counter reference; a third invocation compiled but failed report traversal validation after 57.0 seconds because the selected LOAD had no consumer. These were fixture/compiler issues, not service runtime failures.
- Corrected focused REWRITE passed after 21.1 seconds total. The updated focused REWRITE with receiver-binding, telemetry, policy-bound checks passed after 63.2 seconds total; its GoogleTest and Mermaid CTest entries passed in 12.49 seconds combined.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryStaticDispatchIntegration.*:ClassRecoveryDispatchIntegration.* --snapshot-mode=verify`: all selected cases passed; CTest took 8.48 seconds and the wrapper took about 60 seconds including reconfiguration and dependent module rebuild.
- `.\build.bat class_recovery --test --gtest_filter=* --snapshot-mode=verify`: final build and full Class Recovery suite passed; the final wrapper run took 77.7 seconds, CTest 15.04 seconds, 70 GoogleTests across 16 suites took 7.01 seconds, and Mermaid validation parsed 2,097 diagrams across 325 Markdown reports in 8.00 seconds.
- `git diff --check`: passed; Git printed expected LF-to-CRLF working-copy notices only. No formatter, static-analysis tool, Global DFG source change, or full-project test suite was run.

#### Performance and Process Reflection

This milestone took about 15 minutes wall-clock (23:01-23:16 UTC). Source, fixture, documentation, and report review took an estimated 5 minutes; code and dependency investigation about 3.5 minutes; build/test waits about 6.5 minutes across eight wrapper invocations, including three failed iterations. The repeated CMake reconfiguration and MSVC module dependency rebuilds dominated wait time; later final VERIFY reused the already-built tree. The first fixture iteration should have inspected the report generator's non-empty forward-traversal precondition before running REWRITE. No parallel-agent, rebase, or worktree conflicts occurred.

#### Final Outcome

Automatic static-dispatch discovery now iterates across bounded immutable overlay epochs so an earlier callee's memory effects can reveal later CALLIND targets. The new A-to-B scenario verifies target discovery, call input binding, a receiver-relative field, provenance reports, telemetry, and registry isolation. The complete Class Recovery test and Mermaid snapshot suite passes. The overall Program Semantic Model implementation goal remains active; target completeness proofs, broader P7 hierarchy/lifecycle cases, recursive solver gates, durable body eviction, the full mandatory fixture matrix, and scale/release auditing remain outstanding.- Staging review note: `git diff --cached --check` reports the raw Global DFG generated baseline's extra blank line at EOF. The baseline is left byte-identical to the report generator because snapshot VERIFY passed; no source-code whitespace errors were reported.
## Milestone 2026-10-16 23:23 UTC — Audit the next may/must invalidation gate

### Execution Timeline

- 2026-10-16 23:23 UTC: Verified the worktree is clean after checkpoint `20a03667` and reviewed the design's mandatory `NewMayTargetInvalidatesGuarantee` case.
- 2026-10-16 23:23 UTC: Compared the existing indirect-target feedback path with discriminator-state certification and the opaque-call regression test to identify a fixture that can prove the final model does not reuse stale must-state after automatic target discovery.

### Implementation Details

- No source changes have been made in this milestone yet. The target feedback loop currently keeps each discovered candidate set open (`residual_unknown=true`), evaluates all CALLIND sites against a pinned overlay epoch, and builds semantic facts only after discovery converges. Existing call-state coverage exercises opaque direct calls, but the mandatory late-May-target regression is still absent.
- The candidate regression will be designed to include an initially preserving indirect callee, a later-discovered mutating callee, and a guarded field access after the newly discovered call. It must assert target discovery, retain a current-state uncertainty frontier, and ensure no complete must discriminator fact is emitted for the stale pre-call STORE.

### Problems and Resolutions

- The existing `VtableDiscoveryUnlocksMoreDiscovery` proves a second target can be discovered from a callee STORE, but does not test that a newly reached mutator prevents a prior must-state guarantee. The stress test `OpaqueCallKeepsHistoricalGuardAndLeavesCurrentTagOpen` covers an opaque direct call and therefore cannot substitute for late MAY-target feedback.
- The design requires target-set closure only with a complete proof. Since current automatic feedback explicitly retains residual unknown, the fixture must check conservative model output rather than assume it can certify an exhaustive target set.

### Validation

- Read-only inspection only: `git status --short`, targeted `rg` searches, and source excerpts for the design gate, static dispatch feedback, memory-state contracts, and opaque-call regression.
- No build or test command was run during this investigation-only substep.

### Performance and Process Reflection

- Investigation took approximately 5 minutes wall-clock. Commands completed in under one second each; no build or test wait occurred. Output was kept to relevant source ranges after one broad search was avoided. No parallel agents or worktree conflicts occurred.

### Final Outcome

- The implementation remains in progress. The next action is to add and validate the missing late-MAY-target invalidation scenario, or to select a narrower implementation gate if the current public model cannot express the required proof without adding a new contract.
## Milestone 2026-10-16 23:41 UTC - Preserve loop-carried PHI alternatives in static dispatch

### Execution Timeline

- 2026-10-16 23:23-23:41 UTC: Implemented the mandatory `NewMayTargetInvalidatesGuarantee` regression around one static `CALLIND` revisited through a loop, then regenerated and reviewed its semantic-model and raw Global DFG Markdown snapshots.
- 2026-10-16 23:39-23:40 UTC: Ran the complete Class Recovery CTest mode in snapshot `VERIFY`; the class-recovery GoogleTest executable and Mermaid report validator both passed.

### Implementation Details

- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) now evaluates canonical Global DFG `phi` values when resolving static dispatch targets. It recursively unions bounded incoming alternatives and carries reads, transparent-flow edges, and incompleteness alongside known alternatives. Cycle, depth, empty-PHI, and alternative-budget paths remain explicitly incomplete; a cyclic input therefore cannot erase a first-entry target or close the residual target set.
- [class_recovery_dispatch_integration_tests.cppm](../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm) adds a loop-carried one-callsite scenario: an image relocation initially selects preserving callee A; A writes mutator B's address into a writable global slot; the backedge reload joins the initial RAX target in a canonical PHI; and the same static call can then discover B. The test checks both candidates, residual uncertainty, B's tag write, the payload observation under historical branch evidence, absence of a complete MUST current-tag fact after dispatch, the exact call-target uncertainty frontier, productive feedback telemetry, and traversals from both the guarded tag and target PHI.
- The paired snapshots are [semantic_model/NewMayTargetInvalidatesGuarantee.md](../services/class-recovery/tests/reports/semantic_model/NewMayTargetInvalidatesGuarantee.md) and [global_dfg/control_flow/NewMayTargetInvalidatesGuarantee.md](../services/class-recovery/tests/reports/global_dfg/control_flow/NewMayTargetInvalidatesGuarantee.md). The semantic target table lists A and B with `residual unknown = yes`; the memory-state table reports no exact current-state fact; the raw call graph shows both candidates plus the residual edge; and the Mermaid validator parses the generated diagrams.
- Updated [service README](../services/class-recovery/README.md), [source README](../services/class-recovery/src/README.md), [test README](../services/class-recovery/tests/README.md), and [report README](../services/class-recovery/tests/reports/README.md) to document the PHI semantics and paired regression reports.

### Problems and Resolutions

- The first test compile used a nonexistent enum value for a memory load. The fixture was corrected to obtain the content value from the built memory-access record.
- The first report traversal seeded a terminal payload load, so the forward graph had no useful successors. The report now also traverses the discriminator LOAD and the dispatch PHI, exposing the guard and loop-carried target flow.
- A naive loop that loaded the shared target before the initial call fed an unresolved backedge into its own entry value and yielded no candidate. The fixture instead establishes the first target from a read-only image relocation, then uses the backedge reload as a separate PHI alternative.
- An initial post-PHI assertion expected a stale-discriminator frontier name that the model does not emit. It was replaced with an assertion for the actual `call_target_residual_unknown` frontier attached to the exact CALLIND occurrence, which is the certificate required while the candidate/effect remainder is open.
- An inspection command briefly ran from the worktree parent instead of the repository subdirectory and found no report files; it was rerun from the correct repository root. No files were changed by that command.

### Validation

- `.\build.bat class_recovery --test --snapshot-mode=verify` - passed. CTest reported `class_recovery_tests` passed and `class_recovery_mermaid_validation` passed (2/2, total test time 15.09 seconds). The wrapper completed configure/build/test in approximately 63.8 seconds; incremental C++ module compilation was included.
- The filtered `NewMayTargetInvalidatesGuarantee` test was run repeatedly during fixture development, including after switching the fixture to a synthesized Global DFG RAX PHI; the final filtered run and its Mermaid validation passed before the unfiltered VERIFY run.
- `git diff --check` and `git diff --cached --check` report only the raw Global DFG generated baseline extra blank line at EOF. The baseline remains byte-identical to generator output because snapshot VERIFY and Mermaid validation passed; source and documentation whitespace are checked separately. Snapshot mode was VERIFY, so checked-in report content was compared, including the newly created baselines on their first use.
- Mermaid validation confirmed the paired report diagrams parse. Manual checks confirmed the target candidates, residual-unknown state, absent current-state guarantee, and the two traversal sections in the generated snapshots.

### Performance and Process Reflection

- This milestone took approximately 18 minutes wall-clock (23:23-23:41 UTC). Captured build/test command waits total approximately 6.2 minutes: one initial compile failure (~82 seconds), one traversal-report failure (~45 seconds), one naive-loop fixture failure (~29 seconds), one incomplete-frontier assertion failure (~71 seconds), two successful focused iterations (~40 seconds each), and the final full Class Recovery VERIFY run (~64 seconds). Editing, investigation, and report review took approximately 11.5 minutes by subtraction; estimates include short command gaps.
- The final full module run configured CMake and checked vcpkg packages once, compiled the affected C++ modules, ran the single GoogleTest executable without a filter, and ran Mermaid validation. Repeated filtered runs were needed to converge on a realistic same-callsite loop fixture and verify its report. No full-project build/test was run because this change is scoped to Class Recovery and its directly generated report suite.
- No parallel agents or worktree conflicts occurred. A narrow report query was used after one broad batched inspection exceeded the output budget. A similar case would be faster if the test fixture began with an exact first-entry target and the later target was introduced through a loop-carried reload from the outset.

### Final Outcome

- The late MAY-target feedback gate is implemented, its effect on must-state is covered, and the paired reports pass snapshot and Mermaid validation. The Class Recovery module test suite passes in VERIFY mode.
- This is a checkpoint within the larger Program Semantic Model goal. The planned target-completeness proofs, remaining mandatory fixture matrix, recursive solver and summary gates, durable body eviction and reload behavior, compact-index scale validation, and release audit remain outstanding.
## Milestone 2026-10-17 11:10 UTC - Add explicit exceptional control-transfer evidence

### Execution Timeline

- 2026-10-17 11:10 UTC: Confirmed checkpoint `29147fa2` is clean and reviewed the remaining G10/S3.8 acceptance requirements before changing control-flow contracts.
- 2026-10-17 11:10-11:18 UTC: Added a typed exceptional CFG route, portable schema compatibility, CFG-build telemetry, and class-recovery/global-DFG regression coverage. The first generated report exposed a fixture address gap; the instructions were made contiguous and the snapshots regenerated.
- 2026-10-17 11:18-11:22 UTC: Re-ran the focused codec/CFG cases, then complete `global_dfg` and `class_recovery` test modes in VERIFY and reviewed both paired reports.

### Implementation Details

- [global_dfg.cppm](../core/contracts/global_dfg.cppm) adds `GlobalDfgControlTransferKind` with `normal` and `exceptional` values. Provider-supplied exception destinations are now explicit in both `GlobalDfgControlSuccessor` and the canonical `GlobalDfgCfgEdge`; the function input contract comment now includes exception routes.
- [global_dfg_builder.cppm](../services/global_dfg/src/global_dfg_builder.cppm) retains each exceptional edge as its own occurrence and incoming slot. When a call has an exceptional successor and its decoded `FlowInfo` permits normal return, the builder also adds the ordinary next-block edge unless the provider explicitly supplied one. Terminal/no-fallthrough calls still have no normal edge. The CFG span records a bounded `exceptional_control_edge_count` aggregate.
- [global_dfg_snapshot_codec.cppm](../services/global_dfg/src/global_dfg_snapshot_codec.cppm) advances portable input snapshots to schema v3 and persists edge transfer kind. Schema v1/v2 inputs remain readable with the historical normal-edge default; out-of-range transfer values are rejected. Updated Global DFG READMEs to document the schema and behavior.
- [global_dfg_report_generator.cppm](../services/global_dfg/tests/global_dfg_report_generator.cppm) appends an exceptional suffix to CFG labels only for exceptional edges, leaving normal-edge report baselines unchanged.
- [global_dfg_tests.cppm](../services/global_dfg/tests/global_dfg_tests.cppm) adds `ExceptionalCallSuccessorIsTypedAndPreservesNormalContinuation`, checking edge identity/destinations, unresolved throw condition, telemetry, schema-v3 reload, v2 defaulting, and malformed-tag rejection. The byte-order snapshot compatibility test now derives schema v1 from v3 output.
- [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm) adds `ExceptionalAndNoReturnTransfersKeepPathsSeparate`. A returning call has normal and exceptional routes; an explicitly terminal call has no normal successor, and the following +0x08 read remains `unreachable`/Unknown. The exception handler's +0x10 read remains visible only under an unknown exception predicate.
- Added paired snapshots [semantic report](../services/class-recovery/tests/reports/semantic_model/ExceptionalAndNoReturnTransfersKeepPathsSeparate.md) and [raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/interprocedural/ExceptionalAndNoReturnTransfersKeepPathsSeparate.md), and documented them in the Class Recovery test/report READMEs and Global DFG test README.

### Problems and Resolutions

- The first raw report contained `unknown_fallthrough` edges after both the dead block and handler because the fixture omitted intervening instruction addresses. This was a fixture defect: instruction-level CFG construction correctly preserved gaps as unknown transfers. The return instructions were moved to the immediately following addresses, the fixture was rebuilt, and the regenerated raw CFG now contains only the specified normal and exceptional routes plus the terminal loop in the no-return callee.
- The first class-recovery run passed before manual report inspection. Reviewing the generated CFG found the address-gap issue; the fixture and report were corrected and then checked again in VERIFY.
- Portable snapshots previously defaulted to schema v2. The encoder now writes schema v3 while the decoder accepts v1/v2/v3; tests explicitly verify missing legacy tags default to normal and malformed tags fail closed.
- No code or test failure remains in this milestone. Git emitted normal LF-to-CRLF working-copy notices; these are not test or whitespace failures.

### Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryControlTransferIntegration.* --snapshot-mode=rewrite` - passed after fixture correction; generated both new baselines and Mermaid validation passed (2/2 CTest entries, 10.36 seconds test time; total command approximately 103 seconds including incremental C++ module rebuild).
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLocalGraph.ExceptionalCallSuccessorIsTypedAndPreservesNormalContinuation:GlobalDfgBitRangeIntegration.SnapshotPreservesExplicitAndUnknownDataByteOrder --snapshot-mode=verify` - passed (the CFG/snapshot and schema compatibility cases; approximately 76 seconds including dependent rebuild).
- `.\build.bat global_dfg --test --snapshot-mode=verify` - passed the complete Global DFG test executable (8.73 seconds CTest time; approximately 11 seconds total, incremental build had no work).
- `.\build.bat class_recovery --test --snapshot-mode=verify` - passed the complete Class Recovery test executable and Mermaid validation (2/2 CTest entries; 18.17 seconds test time; approximately 75 seconds total including affected module rebuild).
- Earlier focused `class_recovery` and `global_dfg` runs also passed during fixture and contract development. Snapshot VERIFY confirms the corrected reports match their checked-in baselines. `git diff --check` passed; only the normal Git line-ending notices were printed.
- Manual report review confirmed the raw graph has distinct `unknown / exceptional` and `call_normal_return` edges, no successor from the terminal call into the later field read, the `+0x08` field is `unreachable`/Unknown, the handler `+0x10` field is present with Unknown context, and the completeness remains partial due unresolved exception behavior.

### Performance and Process Reflection

- The milestone took approximately 12 minutes wall-clock (11:10-11:22 UTC). Captured build/test waits total approximately 8 minutes: two focused Class Recovery rewrite runs (~129 seconds and ~103 seconds), two focused Global DFG runs (~50 and ~76 seconds), complete Global DFG VERIFY (~11 seconds), and complete Class Recovery VERIFY (~75 seconds). Editing, inspection, report review, and documentation took about 4 minutes by subtraction; durations are approximate from tool waits.
- A second focused Class Recovery rewrite was justified by the report review finding the address-gap fixture issue. The complete per-service suites were then run once each at the milestone boundary; no whole-project build was run because only the two affected services and their common Core contract were changed.
- No parallel agents or worktree conflicts occurred. The initial broad output request was narrowed to report excerpts, and the source report file was updated with a byte-preserving tail rewrite to avoid altering its earlier encoding. Similar control-flow fixtures should include every intervening instruction address so report review does not spend a cycle diagnosing expected gap frontiers.

### Final Outcome

- Exceptional call routes now have a typed, portable CFG contract; known handlers remain distinct from normal call return and do not imply a known throw condition or exception type. Explicit terminal calls have no normal continuation, and post-call dead reads are not promoted to MUST field evidence.
- Schema v1/v2 compatibility, schema-v3 persistence, aggregate telemetry, raw/semantic reports, full Global DFG tests, full Class Recovery tests, and Mermaid parsing all pass.
- This milestone only covers the explicit G10/S3.8 control-transfer slice. Target-completeness proofs, remaining mandatory fixture matrix, recursive solver and summary gates, durable body eviction/reload, compact-index scale validation, and release audit remain outstanding; the full Program Semantic Model goal remains active.
## Milestone 2026-10-17 11:25 UTC - Derive no-return CFG semantics from exact direct targets

### Execution Timeline

- 2026-10-17 11:25 UTC: Began checking whether `FunctionSnapshot::no_return` reaches direct caller CFG construction. Confirmed the current terminal-call regression only sets the call instruction's `FlowInfo` to terminal and does not test known callee metadata.

### Implementation Details

- Investigation found that local graph construction currently adds normal call continuation from decoded `FlowInfo`, while service call-target lookup resolves direct constant targets against installed function entries. The `FunctionSnapshot::no_return` bit is not consumed in `services/global_dfg`.
- The next implementation slice is to propagate exact closed direct-call no-return facts into local CFG construction and cover batch/incremental publication behavior without pruning uncertain indirect or residual targets.

### Problems and Resolutions

- No implementation issue has been encountered yet. Open design question: preserve an explicit typed no-return control-transfer edge in the local graph so the missing normal successor has auditable provenance rather than appearing as an unexplained block exit.
### Milestone completion update - 2026-10-17 12:14 UTC

#### Task Statement

Continue the active Program Semantic Model implementation after the user's instruction to create a checkpoint commit and proceed. Complete the in-progress Global DFG no-return control-transfer slice, make it scale for single-function updates, retain conservative CFG behavior for uncertain and conditional calls, refresh and inspect generated reports, run the affected test suites, and commit the validated checkpoint. The overall Program Semantic Model goal remains active after this milestone.

#### Execution Timeline

- 2026-10-17 11:25 UTC: Started from the existing partial no-return implementation and reviewed the local builder, function publication paths, snapshot codec, report output, and the earlier draft milestone notes.
- 2026-10-17 11:25-11:45 UTC (estimated): Added the alias-count index and set-based target lookup so a single graph update no longer copies and scans the whole function returnability catalog; connected incremental build, removal, batch publication, and portable reload to that index.
- 2026-10-17 11:45-12:03 UTC (estimated): Ran focused and full service validations, found that schema v6 changed stable semantic model identities in old report snapshots, rewrote the reports, and confirmed VERIFY.
- 2026-10-17 12:03-12:14 UTC: Reviewed the no-return reports, found and fixed the conditional-call fallthrough case, improved the semantic CFG report's external-target display, re-ran both affected suites, refreshed documentation, and completed final checks.

#### Implementation Details

- services/global_dfg/src/global_dfg_service.cppm now maintains a compact summary per entry address (identity_count, no_return_count) and an O(1)-expected set of entries whose aliases all explicitly declare no-return. Single-function updates and removals compute a delta from at most two affected addresses and rebuild only indexed direct callers when the proof changes. Batch publication builds the complete catalog once and reconstructs the summary index once; portable reload swaps in the rebuilt indexes.
- services/global_dfg/src/global_dfg_builder.cppm recognizes exact direct Low P-code CALL constants only when every installed identity at the target entry agrees on no-return. It removes the ordinary return continuation and emits a typed non_returning CFG edge with the concrete target and known_no_return_call guard. Provider exceptional routes remain independent. Conditional calls keep their not-taken continuation.
- core/contracts/global_dfg.cppm advances local graph schema to v6 and portable input snapshot schema to v4. services/global_dfg/src/global_dfg_snapshot_codec.cppm persists the no_return function bit, keeps v1/v2/v3 decoding compatible, and rejects the new transfer tag in older schemas where it is invalid.
- services/global_dfg/tests/global_dfg_tests.cppm verifies incremental publication, returnability changes, callee removal, batch order independence, portable reload, entry aliases, and conditional-call continuation. services/class-recovery/tests/class_recovery_stress_tests.cppm now proves that installed callee metadata alone can make a later field read unreachable even when decoded call flow allows fallthrough.
- The semantic report generator in services/class-recovery/tests/class_recovery_tests.cppm now renders exact external CFG addresses in its edge table and labels the non-returning call route. The paired reports are [ExceptionalAndNoReturnTransfersKeepPathsSeparate.md](../services/class-recovery/tests/reports/semantic_model/ExceptionalAndNoReturnTransfersKeepPathsSeparate.md) and [raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/interprocedural/ExceptionalAndNoReturnTransfersKeepPathsSeparate.md). Their no-return edge points to ram:0x936200; the +0x08 post-call read is unreachable; the exceptional handler remains possible with unknown condition/type.
- Updated the service and test READMEs with schema compatibility and direct no-return behavior.

#### Problems and Resolutions

- The first complete Class Recovery VERIFY run failed 60 report-snapshot comparisons while the Mermaid test passed. Inspection showed stale model-identity hashes after the deliberate Global DFG schema v6 change; the graph behavior and test assertions were not the cause. Regenerated the categorized snapshots and then reran Class Recovery VERIFY successfully.
- Review found that applying a direct callee's no-return fact to conditional_call would incorrectly prune the call's not-taken path. Restricted no-return edge derivation to unconditional call routes and added a regression that retains a local normal edge for a conditional call.
- The initial single-function implementation built a complete map of all function returnability facts on each update. Replaced that scan with per-address counts and staged added/removed key sets. Batch rebuild remains a one-pass operation because it already publishes a complete replacement set.
- A forced core.autocrlf=false diff-check experiment interpreted repository CRLF files as trailing whitespace and emitted excessive output. This was an environment/configuration artifact; the normal repository-configured git diff --check passed.
- No compiler failure, dependency failure, parallel-agent conflict, or worktree conflict occurred. Snapshot mode switches trigger CMake reconfiguration and repeated module compilation; those rebuilds were required to verify both REWRITE and VERIFY modes.

#### Validation

- .\build.bat global_dfg --test --gtest_filter=GlobalDfgLocalGraph.KnownDirectNoReturnTargetRebuildsCallersAndRestoresUnknownContinuation:GlobalDfgLocalGraph.BatchNoReturnTargetsAreOrderIndependentAndAliasConservative:GlobalDfgLocalGraph.ExceptionalCallSuccessorIsTypedAndPreservesNormalContinuation --snapshot-mode=verify - passed; 3 focused tests, final focused run CTest time 0.12 seconds. This command was run twice during the milestone (the first compile/test run passed before the conditional-call regression was added).
- .\build.bat global_dfg --test --snapshot-mode=verify - passed, full Global DFG test target; final CTest time 8.03 seconds. The full suite ran twice during the milestone, before and after the final service/builder edits.
- .\build.bat class_recovery --test --snapshot-mode=verify - first run failed on stale report identities (GoogleTest 8.52 seconds; Mermaid validation passed in 11.72 seconds); after snapshot rewrite, the final VERIFY passed with GoogleTest 9.21 seconds and Mermaid validation 11.70 seconds.
- .\build.bat class_recovery --test --snapshot-mode=rewrite - passed twice; the final run passed GoogleTest in 9.50 seconds and Mermaid validation in 12.16 seconds. It refreshed 140 report baselines: 138 changed only their model-identity line, and the two exceptional/no-return reports also changed to show the derived edge, target address, and unreachable downstream read.
- The final no-return report was inspected directly; git diff --check passed under the repository's normal line-ending configuration. Mermaid validation passed for all generated Class Recovery reports.
- No whole-project build/test was run because this checkpoint changes only the Global DFG contract/service/builder and directly dependent Class Recovery integration reports.

#### Performance and Process Reflection

- This continuation took approximately 49 minutes wall-clock, from 11:25 to 12:14 UTC. Exact measured command waits total about 11 minutes: focused Global DFG (~89 seconds and ~79 seconds), two full Global DFG runs (~9 and ~61 seconds), one stale-snapshot Class Recovery VERIFY (~66 seconds), two Class Recovery REWRITE runs (~86 and ~90 seconds), and two Class Recovery VERIFY runs (~81 and ~93 seconds). Editing, review, report inspection, and documentation used approximately 38 minutes by subtraction; these durations are estimates from UTC timestamps and tool waits.
- Switching snapshot modes repeatedly caused CMake/vcpkg reconfiguration and recompilation of C++ module dependents; this was the main avoidable time cost. The first Class Recovery VERIFY was still useful because it exposed the expected model-identity snapshot drift before baselines were updated. After snapshots were rewritten, VERIFY was run again at the final milestone boundary.
- No tests or full builds were skipped for the affected services. No formatting or static-analysis tools were requested or run. A similar milestone would be faster if the wrapper could update snapshot mode without rebuilding every dependent C++ module, and if model-identity-only report diffs were summarized before reviewing individual reports.

#### Final Outcome

- The no-return metadata slice is implemented, alias-conservative, incremental for single-function returnability changes, persistent through v4 input snapshots, and covered by focused and full service tests. Conditional-call fallthrough and explicit exceptional routes remain conservative and separately represented.
- Both affected service test suites pass in VERIFY mode; all generated Mermaid reports pass validation. The no-return report now shows the concrete target address and unreachable code accurately.
- This milestone is ready for a checkpoint commit. The overall Program Semantic Model goal is still incomplete: indirect-call no-return closure, recursive type/layout solver work, remaining design fixture gates, durable graph eviction, and the broader scale/release audit remain outstanding.


## Milestone 2026-10-17 12:15 UTC - Resume transparent bit-range worklists

### Execution Timeline

- 2026-10-17 12:15 UTC: Began the next G05 acceptance slice after checkpoint 02be9f68. The prior API can page completed bit-range results, but it still materializes the full traversal before returning the first page.

### Implementation Details

- Initial investigation: identify the current transparent value-flow traversal kernel, retained page-session contracts, and the minimum cursor state needed to pause/resume transformation exploration without changing one-shot query semantics.

### Problems and Resolutions

- No implementation issue is known at this point. The primary design constraint is to keep each page bounded by traversal work and retained bytes while preserving exact range/context identity and reporting budget/cursor expiry as explicit frontiers.

#### Correction and completion

- Source inspection showed that the initial 12:15 assumption was stale: `value_flow_page` already checkpoints and resumes the transparent value-flow worklist, and enforces the requested per-page work-item budget. The retained checkpoint includes the semantic frontier and visited state, so pages do not merely slice a fully materialized result.
- The design document already records this under G05 and P2, and the existing `GlobalDfgValueFlowPage.PreservesTransitionsAcrossGraphPublication` coverage verifies one-work-item continuation and exact transition reconstruction. The full Global DFG snapshot-VERIFY run completed successfully in the preceding no-return milestone, covering this regression.
- No source changes were needed for G05 in this milestone. The next implementation step is to select a still-open plan gate after inspecting its current code and tests; G06 iterative recursive value/memory summary solving is a candidate, not yet assumed to be absent in every sub-area.
- Correction: the initial framing of this milestone was incorrect. The implemented `value_flow_page` already pauses and resumes the transparent bit-range worklist under a per-page work-item budget; this was confirmed directly in `global_dfg_service.cppm`, and existing tests assert bounded work and exact continuation. G05/P2 already document this capability, and the preceding full Global DFG VERIFY run covered it. No G05 implementation change is required here; investigation is closed as a stale-assumption correction.
## Milestone 2026-10-17 12:20 UTC - Recognize exact constant-target CALLIND no-return facts

### Task Statement

Extend the just-committed direct no-return CFG handling to the sound, narrowly provable `CALLIND` case where the Low P-code target operand is itself an exact constant and the installed entry catalog proves every alias at that address is no-return. Preserve the normal continuation for register-computed, unresolved, alias-conflicted, or returning targets. Add focused tests and update the service documentation and implementation plan without claiming general indirect-target closure.

### Execution Timeline

- 2026-10-17 12:20 UTC: Started after checkpoint `02be9f68`, while reconciling the stale G05 investigation note. Source and plan review showed the service already indexes a constant indirect call as an exact entry-dependent caller, but the CFG builder's no-return matcher only considered `CALL`.

### Implementation Details

- Planned narrow change: let the existing alias-safe returnability proof accept exact constant targets from `CALLIND`; reuse the existing dependent-caller rebuild path and preserve ordinary fallthrough for nonconstant indirect targets.

### Problems and Resolutions

- Pending implementation and validation.
### Implementation Details (completed)

- `services/global_dfg/src/global_dfg_builder.cppm` now accepts `PcodeOpcode::call_ind` in the no-return matcher only when its first Low P-code operand is a constant. The exact address still passes through the existing all-aliases-no-return catalog, and the existing direct-entry reverse index rebuilds callers when returnability changes. A register-computed target remains unresolved.
- `services/global_dfg/tests/global_dfg_tests.cppm` adds `KnownConstantIndirectNoReturnTargetRebuildsCallerConservatively`, covering initial fallthrough, a typed terminal edge with exact external target, metadata toggle restoring fallthrough, computed-target conservatism, conflicting function aliases, and the build span's `non_returning_call_count`.
- Updated `services/global_dfg/src/README.md` and marked this exact-constant subgate in P8 of `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. G10 remains open because dynamically resolved closed target sets and unsupported indirect effects still need their own context-safe handling.

### Problems and Resolutions

- The first filtered build invocation returned a running command session, but the wrapper code did not print its session ID. I checked the live Ninja/CMake processes rather than starting another build; once they exited, the exact filtered test was rerun and passed. After adding the span assertion, the user-interrupted invocation was independently confirmed as passed in `build/Testing/Temporary/LastTest.log`; no build or test process remained live.
- No code, snapshot, compiler, or Mermaid failures occurred. `build.bat` reconfigured CMake/vcpkg and rescanned many module dependencies; this cost time but completed successfully.

### Validation

- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLocalGraph.KnownConstantIndirectNoReturnTargetRebuildsCallerConservatively --snapshot-mode=verify` — passed once with captured wrapper output (3.6 s); the final rerun after adding the telemetry assertion was interrupted at the wrapper level, but the authoritative `LastTest.log` records the selected test as passed in 0.08 s / 5 ms GoogleTest time.
- `.\build.bat global_dfg --test --snapshot-mode=verify` — passed twice, before and after the final telemetry assertion; the final CTest run took 9.75 s and the wrapper took 22.43 s including CMake/vcpkg reconfiguration.
- `.\build.bat class_recovery --test --snapshot-mode=verify` — passed after the behavior change; GoogleTest took 10.33 s and Mermaid report validation took 9.60 s (CTest 19.96 s; wrapper/rebuild approximately 97 s). The later edits only added a test assertion and documentation comment, so this dependent suite did not need a third run.
- `git diff --check` — passed under the repository's configured line endings.
- No repository-wide build or tests were run; validation covered the directly changed Global DFG target and its Class Recovery dependent suite.

### Performance and Process Reflection

- The UTC interval from milestone start (12:20) to this report update (13:21) is approximately 61 minutes. Tool logs show about 2 minutes 46 seconds of build/test command time: the initially unobserved focused build (~10 s), captured focused run (3.6 s), two full Global DFG runs (~11 s and 22.4 s), one Class Recovery rebuild/test (~97 s), and the user-interrupted focused wrapper (~22.2 s). The final focused result was read from the CTest log. Active investigation and editing are estimated at about 6 minutes; the rest of the elapsed interval is not attributable to source work from the available tool timestamps and includes interruption/idle gaps.
- The Class Recovery rebuild was repeated once only because this modified a transitive Global DFG module interface; its full VERIFY run also checked all generated semantic and raw reports plus Mermaid syntax. The Global DFG full suite ran twice because the final test update added an explicit span assertion after the first full run.
- No format or static-analysis command was run. The initial session-ID handling mistake cost one rerun and was corrected by checking process state and the authoritative CTest log.

### Final Outcome

- Exact constant-target `CALLIND` now follows the alias-safe no-return CFG rule, with evidence for both the positive route and the computed-target/alias-conflict negatives. Relevant Global DFG and Class Recovery suites pass in VERIFY mode.
- General closure over analysis-published indirect target sets, recursive value/memory SCC summaries, remaining P0-P12 gates, and L1-L11/200k scale release checks remain incomplete. The active Program Semantic Model goal remains open.
## Milestone 2026-10-17 13:24 UTC - Solve recursive input-flow SCCs without consuming call-string depth

### Task Statement

Advance G06 by removing the artificial call-depth failure for value-specific input-use summaries inside recursive strongly connected components. Preserve the explicit depth bound across distinct acyclic components, the shared visited-state budget, query-local target overlays, and uncertainty from incomplete value bindings or residual targets. Add an integration regression with a large mutual-call SCC and prove that removing its final local input consumer retracts the positive summary.

### Execution Timeline

- 2026-10-17 13:24 UTC: Started after checkpoint `7d98711a`. Audit of `effective_input_locked` showed it uses an iterative function worklist but increments call depth for every newly encountered function, so a recursive SCC larger than the default depth budget is reported as unknown before its cycle closes.

### Implementation Details

- Planned change: construct the value-specific interprocedural input-transfer graph with a bounded iterative discovery pass, compute its SCCs iteratively, and charge `maximum_call_depth` only when a path crosses into another SCC. Continue to charge every discovered function, call boundary, and nested resolver state against the shared work budget.

### Problems and Resolutions

- Pending implementation and validation.

#### G06 progress update - 2026-10-17 13:54 UTC

- Structural call SCC indexing is now combined with entry-reachable block filtering. Unreachable decoded calls cannot merge acyclic functions into a depth-free component or create a value-summary route. The index is revision/overlay pinned and uses iterative Kosaraju; input propagation uses a 0-1 deque so recursive-component edges cost zero and component crossings cost one.
- Added regressions for a bounded acyclic relay and for an unreachable call that would otherwise close an apparent cycle. The three focused Global DFG cases (large recursion, acyclic depth cutoff, and unreachable-call exclusion) passed in one run; CTest took 0.45 seconds and the command took 82 seconds including module rebuild.
- Re-ran the 10,000-function Class Recovery stress test after the reachable-call correction. Its semantic assertions passed; VERIFY still reports only the previously reviewed count changes: 40,005 to 60,001 overall states and 35 to 54 in the bounded root overview. The 15 local nodes, 26 edges, exact 9,999-site route, and call_depth_budget frontier are unchanged. Mermaid validation passed.
- The focused recursive mutation test likewise differs only by one traversal-state count (53 to 54); its graph nodes and edges are identical. The full Global DFG run before adding the final two tests passed 157/159 tests, with the two failures limited to reviewed traversal-state report counts. Snapshot refresh and final VERIFY runs are still pending.
- apply_patch could not decode the existing execution report because it contains invalid UTF-8 bytes at offset 248,753. To avoid rewriting or corrupting the historical report, updates are appended as UTF-8 without a BOM via .NET AppendAllText; the encoding limitation is recorded as a process issue for the final report.

### G06 checkpoint outcome - 2026-10-17 14:00 UTC

#### Task Statement

Implement an iterative Global DFG input-summary solver that converges across recursive call components, preserves explicit call-depth limits for acyclic paths, handles incomplete targets conservatively, remains within a shared visited-state budget, and proves that removing the final local consumer retracts the summary. Keep the Class Recovery 10,000-function relay bounded for its default overview and avoid repeated suffix scans on its explicit full-depth traversal.

#### Execution Timeline

- 2026-10-17 13:24 UTC: Began from checkpoint 7d98711a after identifying that the current effective input worklist charges depth for every function in a recursive SCC.
- 13:25-13:43 UTC: Tried a value-specific SCC closure and positive-summary cache. The 2,000-function recursion passed, but the first implementation scanned through long acyclic relays and made the default 10,000-function report hit its visited-state budget.
- 13:44-13:53 UTC: Replaced per-query full value-SCC discovery with a target-revision-pinned structural SCC index and value-specific 0-1 worklist. Reviewed generated reports and found count-only snapshot differences.
- 13:54-13:57 UTC: Added entry-reachable block filtering after discovering that decoded dead calls could otherwise merge functions into a recursion component. Added direct acyclic-depth and unreachable-call regressions.
- 13:57-14:00 UTC: Rewrote only the reviewed report snapshots, ran Global DFG and Class Recovery in VERIFY mode, and reviewed the final diff.

#### Implementation Details

- [global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm) now caches iterative Kosaraju labels and entry-reachable block bitmaps for the pinned known call graph. The cache key includes the target snapshot version, alias-candidate limit, and analysis-overlay identity. The input-summary worklist follows only call sites where the queried local-entry value is proven to survive, charges zero depth within a recursive component and one across components, and preserves uncertainty at acyclic depth frontiers.
- Positive May summaries discovered during a slice are retained in that traversal checkpoint and reused across later relay states. [global_dfg.cppm](../core/contracts/global_dfg.cppm) exposes the hit count on slice results and pages, and checkpoint byte accounting includes the retained cache.
- [global_dfg_tests.cppm](../services/global_dfg/tests/global_dfg_tests.cppm) covers a 2,000-function mutual SCC with a consumer-removal retraction, a five-function acyclic depth cutoff, and an unreachable decoded call that must not form a depth-free cycle.
- [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm) now asserts positive-summary cache reuse on the 10,000-function pointer relay. [Global DFG README](../services/global_dfg/src/README.md) describes the implementation and its conservative limits.
- Regenerated six reviewed Markdown snapshots. Their only changes are traversal-state counts: the existing recursive report 169 to 85, the three-function transit report 33 to 31, two recursive Class Recovery reports 53 to 54, the multiple-inheritance report 21 to 20, and the 10,000-function report 40,005 to 60,001 plus its bounded overview 35 to 54. All DFG nodes, edges, routes, and completeness/frontier reasons are unchanged.

#### Problems and Resolutions

- Full value-graph discovery before applying call depth caused a real work-bound regression on the acyclic 10,000-function fixture. Structural SCC indexing now identifies recursive regions before bounded value-specific expansion, so an acyclic root overview stops at call_depth_budget and the explicit full-depth query reaches the leaf.
- Including every decoded call site in structural SCCs could let unreachable calls collapse acyclic functions. The SCC index and input solver now exclude call boundaries in blocks not reachable from the synthetic CFG entry; the new regression proves this behavior.
- The test harness printed repeated OpenTelemetry SDK warning summaries during the 2,000-function recursive case (about 7,300 occurrences in the full run). Tests and spans completed, but the precise exporter/SDK warning source was not established; investigate before relying on telemetry export behavior under this scale.
- The historical task report contains invalid UTF-8 bytes, so apply_patch could not safely rewrite its prior content. New milestone notes were appended without a BOM using .NET AppendAllText, preserving the existing bytes.

#### Validation

- Passed: .\build.bat global_dfg --test --gtest_filter=GlobalDfgCallBoundary.LargeMutualRecursionSolvesAndRetractsInputSummary --snapshot-mode=verify (one run; wrapper 69.4 s, selected CTest 0.46 s).
- Passed: .\build.bat global_dfg --test --gtest_filter=GlobalDfgCallBoundary.LargeMutualRecursionSolvesAndRetractsInputSummary:GlobalDfgCallBoundary.AcyclicInputRelayRespectsCallDepthBudget --snapshot-mode=verify (one run; 28.6 s).
- Passed: .\build.bat global_dfg --test --gtest_filter=GlobalDfgCallBoundary.LargeMutualRecursionSolvesAndRetractsInputSummary:GlobalDfgCallBoundary.AcyclicInputRelayRespectsCallDepthBudget:GlobalDfgCallBoundary.UnreachableCallDoesNotCollapseAcyclicInputDepth --snapshot-mode=verify (one run; 81.3 s including module rebuild; CTest 0.45 s).
- Failed before snapshot refresh, then resolved by review and rewrite: .\build.bat global_dfg --test --snapshot-mode=verify (first full run: 157/159 tests passed; only two state-count snapshot mismatches; 10.0 s). After the two added regressions, .\build.bat global_dfg --test --snapshot-mode=rewrite passed once (59.7 s) and .\build.bat global_dfg --test --snapshot-mode=verify passed once (59.5 s; all 161 test cases in the executable passed; CTest 8.51 s).
- Failed before snapshot refresh, then resolved by review and rewrite: .\build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TenThousandFunctionRelayUsesIterativePointerTransfer --snapshot-mode=verify ran twice (71.8 s and 70.8 s; both semantic assertions passed and Mermaid validation passed, but the reviewed count snapshots were stale). .\build.bat class_recovery --test --gtest_filter=ClassRecoveryMutationTest.RemovingFinalExternalSupportRetractsOnlyItsRecursiveSccEvidence --snapshot-mode=verify ran once (13.7 s; only two count snapshots were stale).
- Passed: .\build.bat class_recovery --test --snapshot-mode=rewrite (one full suite; 91.2 s; GoogleTest and Mermaid validation passed), then .\build.bat class_recovery --test --snapshot-mode=verify (one full suite; 90.2 s; GoogleTest and Mermaid validation passed).
- Passed: git diff --check. No formatter, static analysis, or whole-project suite was run; validation was limited to the directly changed Global DFG service and its Class Recovery dependent suite.

#### Performance and Process Reflection

- Wall-clock time from this checkpoint start at 13:24 UTC to this report update at 14:00 UTC was approximately 36 minutes. Build/test command waits total approximately 9 minutes 35 seconds from wrapper durations; active investigation, implementation, report comparison, and review account for approximately 26 minutes by subtraction. The command runner exposed 30-second wait chunks for long wrapper runs; those were followed only to completion, not used for recurring log polling.
- Each filtered or full command was run only as listed above. Three failed VERIFY runs were expected snapshot mismatches, not code failures; they were repeated after the corresponding reviewed baselines were updated. Snapshot-mode switches repeatedly reconfigured CMake/vcpkg and rescanned/recompiled C++ module dependents, accounting for most build wait time.
- No agents, worktree conflicts, rebases, or duplicated edits occurred. A future run could save about 4-5 minutes by letting the build wrapper keep snapshot mode in one process/configuration while testing both services and by fixing the historical report encoding before it accumulates further mixed-encoding content.

#### Final Outcome

- This recursive input-summary checkpoint is implemented and both affected service suites pass in snapshot VERIFY mode. Recursive SCCs no longer consume acyclic call-depth budget, unreachable calls do not form recursion components, and the 10,000-function relay reuses proved positive summaries while retaining exact routes.
- The broader G06/P8 gate is still incomplete: recursive return-value and memory/effect summaries, matched continuation solving, and the remaining P0-P12 gates remain in the active Program Semantic Model goal. Commit this as a safe checkpoint, then continue implementation.

#### G06 final validation supplement - 2026-10-17 14:02 UTC

- Added explicit telemetry assertions to the large mutual-recursion test: the component-index span reports 2,000 functions and one SCC before and after consumer removal. The focused case passed (command 51.5 seconds including dependent module rebuild; CTest 0.44 seconds).
- Re-ran .\build.bat global_dfg --test --snapshot-mode=verify after that test-only change; all 161 GoogleTests passed (CTest 7.80 seconds; wrapper 10.34 seconds). The full Class Recovery VERIFY run remains applicable because no Global DFG service or Class Recovery source changed after it.
- Final G06 checkpoint wall time is approximately 38 minutes. Build/test command durations total approximately 10 minutes 30 seconds; investigation, editing, report inspection, and final review account for about 27 minutes 30 seconds by subtraction. No broad project suite, formatter, or static-analysis command was run.

## Milestone 2026-10-17 14:02 UTC - Continue G06 with recursive return and memory effects

### Task Statement

Continue the Program Semantic Model implementation by extending the recently stabilized recursive input-summary work to remaining recursive call/value/memory effects and matched continuation paths described by G06/P8. Preserve caller/callsite identity, explicit uncertainty for unresolved targets and budgets, and exact route evidence. Add focused regression tests and update snapshots only after reviewing graph changes.

### Execution Timeline

- 2026-10-17 14:02 UTC: Began immediately after checkpoint commit 912e863f. Inspect P8, current return/memory summary solvers, recursion limits, and existing regressions to select the next implementation slice.

### Implementation Details

- Investigation in progress.

### Problems and Resolutions

- No new issue identified yet.
### Milestone 2026-10-17 14:12 UTC - Add recursive no-write memory summaries

#### Task Statement
Extend the G06 recursive summary work beyond input-use and register preservation. Add a bounded, revision-pinned interprocedural memory-effect summary so recursive call closures with complete targets and no relevant writes can preserve the caller's memory value. Keep unknown writes, residual targets, non-returning functions, incomplete control flow, and state-budget limits conservative. Add focused positive and negative tests and telemetry, then validate the Global DFG and dependent Class Recovery suites.

#### Execution Timeline
- 14:02 UTC: Confirmed checkpoint commit `912e863f` and inspected memory resolution, register-preservation fixed points, P-code effect classifications, and current memory tests.
- 14:07 UTC: Added a positive no-write mutual-recursion test and a negative recursive writer test.
- 14:08-14:09 UTC: First focused build failed after about 94 seconds because the new fixture tried to read a display name from `FunctionKey`; changed fixture lookup to use distinct entry addresses and fixed the root-builder arguments.
- 14:10 UTC: Added the iterative memory-space preservation solver, caller-state shortcut, cache reuse, and structured span/log fields.
- 14:11 UTC: The focused Global DFG test passed after about 64 seconds of incremental C++ module compilation and execution.
- 14:12 UTC: Tightened the summary to reject non-returning functions and functions without a modeled normal exit; checking the final focused suites remains in progress.

#### Implementation Details
- Added `target_preserves_memory_space_locked` in [global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm). It discovers only reachable call targets, rejects residual targets and opaque/volatile/write effects in the selected P-code memory space, and computes a descending fixed point so a write-free recursive SCC converges without host recursion.
- The memory summary cache shares the bounded 512-entry preservation cache with a disjoint `memory-space:` key namespace and includes the transitive graph/target revision signature. Budget-limited discovery is never cached.
- `resolve_call_output_locked` now checks the complete memory-space summary before applying its recursive call-depth cutoff. A proven no-write closure resolves the caller's pre-call memory and retains target guard and call-site provenance. Calls with an unproven effect keep the existing conservative resolver path.
- Added `RecursiveNoWriteSccPreservesCallerMemoryAndWriterRemainsUnknown` in [global_dfg_tests.cppm](../services/global_dfg/tests/global_dfg_tests.cppm). It checks a mutual-recursion closure with `maximum_call_depth=1`, then verifies that adding a STORE in a recursive member produces Unknown rather than caller-memory reuse.
- Added aggregate span `global_dfg.solve_recursive_memory_preservation` and a bounded structured debug record for outcome, completion reason, cache status, and visited-function count.
- Updated [Global DFG README](../services/global_dfg/README.md) and [source-module README](../services/global_dfg/src/README.md) with the summary contract and conservative boundaries.

#### Problems and Resolutions
- The first test build exposed an invalid assumption that `FunctionKey` carries a display name. The function name belongs to `FunctionSnapshot`; the fixture now uses unique entry offsets to identify the two callers.
- Review found that a write-free infinite loop or known non-returning target must not produce a post-call memory value. The summary now requires a reachable normal exit and rejects `function.no_return` before it can prove preservation.
- Review also found that an effectful operation without a CFG block mapping must not be silently treated as unreachable; missing ownership now invalidates preservation for opaque effects, writes, calls, or volatile operations.

#### Validation
- Failed command: `build.bat global_dfg --test --snapshot-mode=verify --gtest_filter=GlobalDfgMemory.RecursiveNoWriteSccPreservesCallerMemoryAndWriterRemainsUnknown`; the first attempt failed at test compilation due to the `FunctionKey.name` assumption. The command ran about 94 seconds, mostly module compilation.
- Passed command: same focused Global DFG build/test after correcting the fixture and adding the summary implementation; CTest passed `global_dfg_tests` in 0.42 seconds after about 64 seconds of incremental module compilation.
- `git diff --check` passed before the final no-return/normal-exit tightening; final focused Global DFG and Class Recovery verification are still pending.

#### Performance and Process Reflection
- Wall-clock time for this milestone is approximately 10 minutes so far (14:02-14:12 UTC). Editing, code inspection, and test setup were interleaved; exact split is not separately measured.
- The first C++ module build reconfigured CMake and spent most time rebuilding imported module dependencies; the second build reused the configured tree but still rebuilt dependent test modules. Each build invocation was made once for its outcome.
- No parallel agents or worktree conflicts occurred. A more effective next loop is to finish the fixture's final shape before compiling, because the first attempt spent roughly 94 seconds compiling before finding the test-only field mistake.

#### Final Outcome
- The recursive memory no-write summary and focused regression fixture are implemented. This milestone is not complete until the final Global DFG suite, dependent Class Recovery suite, diff review, and report update pass. The broader G06 work, including recursive return/effect summaries and raw-versus-generated differential coverage, remains open.
### Milestone closeout 2026-10-17 14:27 UTC

#### Execution Timeline Update
- 14:12 UTC: The first full Global DFG build after adding the no-return guard failed because `GlobalDfgLocalGraph::function` is a `FunctionKey` and does not carry function metadata. Switched to the service's alias-safe no-return index; a final review also added the exact source-function no-return fact for mixed aliases.
- 14:14-14:17 UTC: Full Global DFG and Class Recovery suites passed after the no-return correction.
- 14:17-14:19 UTC: Added cache-hit and call-target-change invalidation assertions to the recursive memory fixture; the full Global DFG test target passed.
- 14:19-14:23 UTC: Separated memory-summary cache storage from register summaries, updated the `summary_cache_hits` contract comment, and reran both Global DFG and Class Recovery suites successfully.
- 14:23-14:27 UTC: Raised partial-summary lifecycle logs to WARN, repeated both suites, reviewed the final diff, and ran `git diff --check` successfully.

#### Validation Update
- `.\build.bat global_dfg --test --snapshot-mode=verify` was run six times during this milestone: one compile failure at about 8 seconds due to the incorrect `FunctionKey.no_return` access, followed by five successful CTest runs. The final run took about 90 seconds including incremental module compilation; `global_dfg_tests` passed in 8.36 seconds.
- The focused `.\build.bat global_dfg --test --snapshot-mode=verify --gtest_filter=GlobalDfgMemory.RecursiveNoWriteSccPreservesCallerMemoryAndWriterRemainsUnknown` was run twice: the first compilation failed after about 94 seconds due to the fixture's `FunctionKey.name` assumption; the corrected run passed after about 64 seconds of incremental module compilation and test execution.
- `.\build.bat class_recovery --test --snapshot-mode=verify` was run four times, all passed. The final run took about 81 seconds including rebuilding dependent C++ modules; `class_recovery_tests` passed in 9.60 seconds and `class_recovery_mermaid_validation` passed in 11.56 seconds.
- `git diff --check` passed. Its only messages were Git's expected LF-to-CRLF working-copy warnings for the edited test and task report.
- Formatting and static-analysis wrappers were not run, in accordance with the repository's explicit instruction not to run them unless requested. The full-project test suite was not run because this milestone changes Global DFG call-output memory resolution and its direct Class Recovery consumer only.

#### Performance and Process Reflection Update
- This milestone took about 25 minutes wall-clock from the 14:02 checkpoint to 14:27 UTC. Roughly 17 minutes were spent waiting for repeated C++ module builds and test runs, about 6 minutes investigating/editing, and about 2 minutes reviewing and recording results; these are estimates from tool durations and timestamps.
- Two compile failures cost about 102 seconds total. One came from using display-name metadata on `FunctionKey`; the second came from assuming local graph keys carried no-return metadata. Both were corrected before the final successful runs.
- Validation was repeated four times for Class Recovery and six times for the full Global DFG target as the service contract, cache separation, fixture assertions, and final no-return/logging guards changed. The repeated builds were directly tied to those changes; a single final run could not have validated earlier intermediate logic as it evolved.
- The first build also reconfigured the existing CMake tree and verified the already-installed vcpkg packages. No package download, worktree conflict, rebase, or blocked-file delay occurred. No parallel agents were used.
- For a similar change, finalizing the fixture and edge-case contract before compiling would avoid the two test-shape retries. The module build dominates elapsed time, so separate source-only edits from contract/BMI edits and reserve one full dependent-suite pass for the stable final version.

#### Final Outcome Update
- Completed this milestone: recursive no-write memory closures now converge iteratively, return caller pre-call memory under a complete bounded proof, cache results separately from register summaries, invalidate facts through graph/target revisions, preserve target guards and call-site provenance, and emit spans plus structured completion/failure logs.
- Regression coverage now checks positive mutual recursion under a shallow call-depth bound, a recursive writer that must remain Unknown, cache reuse, and proof invalidation when the root target changes to the writing SCC.
- Final relevant suites pass: full Global DFG CTest target and both Class Recovery CTest targets, including Mermaid validation.
- This is a conservative memory-space summary: any relevant STORE blocks the shortcut, even when a range-specific alias proof could show it is disjoint. Recursive return-value/memory-fragment summaries, matched continuation solving, and raw-versus-generated differential coverage remain open in G06/P8; the overall Program Semantic Model goal is therefore still in progress.
### Milestone 2026-10-17 14:31 UTC - Continue G06 with recursive return boundaries

#### Task Statement
Continue implementing G06/P8 after the recursive memory-preservation checkpoint. Inspect the current return-value resolver and P8 gate, then add a bounded, iterative return-summary capability with exact call-site continuation matching where it can be proven. Preserve existing guards, target alternatives, provenance, budgets, exception/tail behavior, and conservative Unknown for cycles without grounded values. Add focused tests, instrumentation, documentation, and run the affected Global DFG and dependent Class Recovery suites before committing the next stable checkpoint.

#### Execution Timeline
- 14:31 UTC: Confirmed clean tree at checkpoint `6d164841`, reviewed P8 requirements, return-exit resolution, and existing recursive return integration coverage. The next implementation slice is under investigation.

#### Implementation Details
- At the 14:31 UTC milestone start, no source changes had been made yet; implementation is recorded in the closeout section below.

#### Problems and Resolutions
- The remaining P8 return-summary requirement is broader than the memory no-write fixed point: call results can depend on ABI bindings, guarded exits, nested calls, local SSA values, and exact continuation call sites. Implementation scope is being selected against the current resolver to avoid inventing ungrounded cyclic values.

#### Validation
- At the 14:31 UTC milestone start, validation had not run because implementation had not started; final outcomes are recorded in the closeout section below.

#### Performance and Process Reflection
- Investigation began at 14:31 UTC. Build, test, and edit time for this milestone will be recorded at closeout.

#### Final Outcome
- At the 14:31 UTC milestone start, work was in progress. The preceding memory-summary milestone was complete and committed as `6d164841`.
### Milestone closeout 2026-10-17 15:05 UTC — iterative return-relay summaries

#### Task Statement
Continue the active Program Semantic Model implementation by improving Global DFG return resolution for exact transit functions. Implement bounded iterative handling that preserves call-site/target matching, guards, provenance, uncertainty, and recursion budgets; compare against the recursive reference where applicable; add cycle and long-chain coverage plus telemetry and documentation; verify generated reports; run focused Global DFG and dependent Class Recovery tests; then preserve the result as a commit and continue the broader plan.

#### Execution Timeline
- 14:31 UTC: Started the return-resolution milestone from clean checkpoint `6d164841` and reviewed the P8/G06 requirements and resolver call-depth propagation.
- 14:35-14:42 UTC: Added the public resolution-mode policy, strict exact-relay proof, iterative matched-frame summary, target guards/provenance, cycle handling, bounded guard rendering, and aggregate telemetry. Added a 10,000-relay test and pure-cycle negative case.
- 14:43-14:50 UTC: First focused run exposed a preserved-register regression, three report counter changes, and an undersized depth limit in the new long-chain test. Updated the proof to reject ABI-preserved storage and charged the same two resolver frames per relay as the recursive path.
- 14:51 UTC: Confirmed the generated-versus-baseline reports differed only in visited-state counters; node/edge counts, Mermaid diagrams, values, completeness, and frontiers were identical. Rewrote the three affected baselines in targeted REWRITE mode.
- 14:52-14:54 UTC: Returned CMake snapshot mode to VERIFY and passed the focused regression selection.
- 14:54-14:55 UTC: Full Global DFG suite passed.
- 14:55-15:05 UTC: Built and passed the new standalone Class Recovery target and its Mermaid validation target; reviewed implementation/docs/report changes and ran `git diff --check`.

#### Implementation Details
- Added `GlobalDfgReturnResolutionMode` to [global_dfg.cppm](../../core/contracts/global_dfg.cppm). Iterative summaries are the default; `recursive_reference` remains selectable for differential checks.
- Added a strict proof for direct, unconditional, complete two-operation CALL/RETURN relay graphs and a loop-based frame matcher in [global_dfg_service.cppm](../../services/global_dfg/src/global_dfg_service.cppm). Each frame retains its exact call site and target; unresolved relay cycles emit Unknown without cyclic self-support. The frame unwind preserves provenance and target guards, and compacts only oversized strings for already-proven direct targets.
- The proof rejects ABI-preserved register slices so a local same-named register write cannot replace the caller's preserved value. Depth accounting charges the same two explicit resolver frames for every relay as the existing recursive path.
- Added a 10,000-function stack-safety/repeated-root-call-site stress case and an ungrounded-cycle negative case in [global_dfg_integration_tests.cppm](../../services/global_dfg/tests/global_dfg_integration_tests.cppm). Existing three-function return coverage also compares iterative output to the recursive reference.
- Updated the three changed report baselines under [Global DFG reports](../../services/global_dfg/tests/reports/interprocedural/) and [Class Recovery reports](../../services/global_dfg/tests/simple_class_recovery/reports/class_recovery/). Only work-counter values changed.
- Documented the implemented subset and remaining G06 boundaries in the [Global DFG README](../../services/global_dfg/README.md), [test README](../../services/global_dfg/tests/README.md), and [PSM design plan](../../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

#### Problems and Resolutions
- The first focused run showed that the shortcut treated an ABI-preserved RCX slice as a relay result. The summary now declines any queried range covered by the established machine effect profile's preserved-storage set; the recursive preservation regression passes.
- The initial stress policy allowed only one depth unit per relay, while the established resolver increments depth at both callee-exit and nested-call frames. The test now allows `2 * relay_count + 2`, and the solver uses equivalent bounded accounting.
- Three VERIFY failures initially appeared as report diffs. Complete line comparison showed only visited-state counters changed (Transit: 31→29 and 24→22; implicit recursion: 85→56; class recovery: 20→12). All graph structure, path edges, values, completeness, and frontier counts remained equal, so the corresponding three golden files were regenerated and then verified.
- The 10,000-function graph-build stress case triggers many bounded OpenTelemetry SDK exporter diagnostics in this environment when output is shown. It completes in under two seconds in the filtered CTest run and passes; CTest suppresses successful test output. No production telemetry behavior was changed for the fixture.

#### Validation
- Failed command, first attempt: `.\build.bat global_dfg --test --snapshot-mode=verify --gtest_filter=GlobalDfgCallBoundary.RecursiveStorageSummaryConvergesAndInvalidatesOnTargetChange:GlobalDfgLowPcodeReports.TransitRegisterAcrossThreeFunctions:GlobalDfgLowPcodeReports.ImplicitRecursionAcrossThreeFunctionsWithParameterAndReturn:GlobalDfgClassRecovery.ReconstructsInterproceduralLayoutsFromLowPcode:GlobalDfgReturnRelaySummaries.*:GlobalDfgLowPcodeReports.TransitiveRaxReturnAcrossThreeFunctions`. Wall time was about 68 seconds including module rebuild; CTest took 3.06 seconds. It caught the preserved-register bug, expected report work-counter diffs, and the test's insufficient depth budget.
- Failed command, second attempt after the code fix: same focused selection; wall time about 28 seconds including the incremental build, CTest 1.97 seconds. Four of seven selected cases passed; the remaining three were only the known VERIFY baseline mismatches described above.
- Passed rewrite command: `.\build.bat global_dfg --test --snapshot-mode=rewrite --gtest_filter=GlobalDfgLowPcodeReports.TransitRegisterAcrossThreeFunctions:GlobalDfgLowPcodeReports.ImplicitRecursionAcrossThreeFunctionsWithParameterAndReturn:GlobalDfgClassRecovery.ReconstructsInterproceduralLayoutsFromLowPcode`. Wall time about 84 seconds due snapshot-mode reconfiguration and dependent module rebuild; CTest 0.17 seconds.
- Passed focused VERIFY command with the six relevant filter patterns selected: wall time about 64 seconds due switching the CMake cache back to VERIFY and rebuilding dependent module interfaces; CTest 2.05 seconds.
- Passed full `.\build.bat global_dfg --test --snapshot-mode=verify`: wall time 13.3 seconds, `global_dfg_tests` passed in 10.77 seconds.
- Passed full `.\build.bat class_recovery --test --snapshot-mode=verify`: wall time about 114 seconds including first build of this feature target; `class_recovery_tests` passed in 10.28 seconds and `class_recovery_mermaid_validation` passed in 34.03 seconds.
- `git diff --check` passed. No formatting or static-analysis tools were run, as repository instructions prohibit them unless requested. No full-project suite was run; validation stayed on the changed Global DFG service and its Class Recovery consumer.

#### Performance and Process Reflection
- Wall-clock duration for this milestone was approximately 34 minutes (14:31–15:05 UTC). About 6 minutes were spent in build/test waits, about 22 minutes in resolver inspection and implementation, and about 6 minutes in report comparison, documentation, and review; these are estimates from timestamps and tool durations.
- The focused test/build command ran three times (two failures and one pass after snapshot rewrite); total build/test wall time was about 156 seconds, of which roughly 7 seconds were CTest execution. The full Global DFG command ran once (13 seconds total; 10.77 seconds tests). The Class Recovery command ran once (114 seconds total; 44.36 seconds tests). Switching VERIFY/REWRITE snapshot cache mode caused two broad dependent-module rebuilds totaling about 148 seconds; this was expected from the wrapper's documented reconfiguration behavior.
- The initial failure cost about 68 seconds and exposed three separate issues before the next edit. Comparing every report line before regenerating baselines avoided overwriting unrelated snapshots. No package downloads, worktree conflicts, rebases, or parallel-agent coordination occurred.
- A more efficient future loop is to finalize the stress policy and ABI-preservation negative case before the first module build, then use one targeted rewrite and one final focused verify. For a dedicated report-only update, a test runner that overrides snapshot mode without rebuilding all C++ modules would reduce reconfiguration time.

#### Final Outcome
- This G06 slice is implemented and committed after successful focused validation: exact direct register CALL/RETURN relays resolve iteratively with matched call-site frames, bounded call/state budgets, guards, provenance, no unsupported-cycle self-support, and OTel instrumentation. The 10,000-relay test completes without host-stack growth; all selected reports verify.
- General recursive value-producing SCCs, branch/indirect return summaries, unified value/memory fixed-point solving, certification invalidation, and broader differential cases remain open. This is not completion of the overall PSM goal; continue with the remaining plan gates.
### Milestone 2026-10-17 15:08 UTC — accelerated return fallback boundaries

#### Task Statement
Continue P8 after commit `b4e4508b` by checking and testing the iterative return-relay accelerator's boundaries. Ensure indirect calls, tail transfers, and explicit exceptional continuations stay on the general resolver unless the fast-path proof establishes a complete ordinary direct relay. Add focused regressions and reports where current tests do not exercise this interaction, then run affected Global DFG and Class Recovery validation and continue the overall PSM plan.

#### Execution Timeline
- 15:08 UTC: Began review of the P8 return-relay and G10 exception/noreturn gates from checkpoint `b4e4508b`.

#### Implementation Details
- Investigation only at milestone start; current fast-path proof is restricted to complete direct CALL/RETURN bodies, while separate tests already cover indirect target overlays, tail transfers, and exception/noreturn CFG routes.

#### Problems and Resolutions
- The existing edge-case tests do not yet make it clear whether the new accelerator is bypassed for those edge shapes; focused integration assertions are being selected.

#### Validation
- No commands run for this milestone at start.

#### Performance and Process Reflection
- Investigation began at 15:08 UTC; build, test, and edit durations will be recorded at milestone closeout.

#### Final Outcome
- In progress; preserve checkpoint `b4e4508b` and continue with P8 validation coverage.
### Milestone closeout 2026-10-17 15:26 UTC - return-relay fallback boundaries

#### Execution Timeline
- 15:08 UTC: Resumed at checkpoint `b4e4508b` and inspected the iterative relay proof, the P8/G10 plan, and existing tail/exception coverage.
- 15:10-15:14 UTC: Restricted the accelerator to direct `CALL` bodies with only ordinary CFG transfers. Added focused indirect-call and exceptional-edge regressions, made both compare resolver outcomes against the recursive reference, and added a tail-adjustor assertion that the accelerator span is absent.
- 15:14 UTC: Ran the focused selection in REWRITE mode; both new Markdown reports were generated and the selected tests passed.
- 15:15 UTC: Mermaid parser accepted 758 diagrams across 83 generated and checked-in reports.
- 15:16-15:18 UTC: Returned the snapshot cache to VERIFY. CMake reconfigured and rebuilt dependent modules; focused tests passed.
- 15:19 UTC: The complete Global DFG suite passed.
- 15:20-15:24 UTC: The Class Recovery service and its tests rebuilt against the changed Global DFG module; both its C++ suite and Mermaid validation passed.
- 15:26 UTC: Reviewed the new report CFG/traversal sections, documentation diff, and whitespace checks before checkpointing.

#### Implementation Details
- The return-relay proof in [global_dfg_service.cppm](../../services/global_dfg/src/global_dfg_service.cppm) now declines any graph containing a non-normal CFG transfer and recognizes only direct `CALL` boundaries. `CALLIND`, explicit exceptional/non-returning edges, and tail `JMP` forwarding therefore stay with the general resolver.
- Added two Low P-code integration cases in [global_dfg_integration_tests.cppm](../../services/global_dfg/tests/global_dfg_integration_tests.cppm). They compare alternatives, guards, certainty, provenance, target snapshot, and unresolved status with the recursive reference; telemetry asserts that the relay-summary span is absent. The existing adjustor thunk case now checks the same fallback boundary for a tail transfer.
- Added categorized report snapshots for [indirect-call fallback](../../services/global_dfg/tests/reports/control_flow/IndirectInnerCallFallsBackToTheGeneralResolver.md) and [exceptional-edge fallback](../../services/global_dfg/tests/reports/interprocedural/ExceptionalEdgeDisqualifiesReturnRelaySummary.md). The latter source sketch now describes the provider-supplied unknown exceptional edge without suggesting a second Low P-code call.
- Documented the tested subset and its remaining G10 limits in the [Global DFG test README](../../services/global_dfg/tests/README.md) and [Program Semantic Model plan](../../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). G10 remains incomplete; this change does not claim broad exceptional-transfer or machine-alias coverage.

#### Problems and Resolutions
- Earlier iteration attempts in this milestone, before the final focused run, exposed two compile issues (using fixture helpers unavailable in this module and omitting an empty report-argument slot), then a test setup issue (the indirect target overlay retained an unknown remainder), and a report-generation issue (the selected origin had no forward consumer). The fixture now uses the shared Low P-code builder correctly, closes the target set, and observes RAX in the caller. Exact command durations for those earlier attempts were not retained in the compacted command transcript; they were failed iterations of the focused `global_dfg` build/test command, not service-test regressions in the final run.
- Switching snapshot mode from REWRITE to VERIFY forced a dependency rebuild. This was expected wrapper behavior and not a source failure; the resulting focused verification passed.
- The Mermaid inspection confirmed both new diagrams render, including the explicitly typed exceptional CFG edge and the CALLIND listed-candidate call route.

#### Validation
- Passed: `.\build.bat global_dfg --test --snapshot-mode=rewrite --gtest_filter=GlobalDfgReturnRelaySummaries.IndirectInnerCallFallsBackToTheGeneralResolver:GlobalDfgReturnRelaySummaries.ExceptionalEdgeDisqualifiesReturnRelaySummary:GlobalDfgBoundaryIntegration.TailAdjustorThunkPreservesArgumentsAndReturnFrame` (about 30 seconds total including build; CTest 0.23 seconds).
- Passed: `node .\validate_mermaid_reports.mjs ..\..\..\..\build\test-reports\global_dfg ..\..\..\global_dfg\tests\reports` from `services/class-recovery/tests/mermaid_validation` (about 35 seconds; 758 diagrams in 83 reports).
- Passed after restoring VERIFY: the same focused `global_dfg` selection (about 79 seconds including the snapshot-mode reconfigure/rebuild; CTest 0.68 seconds).
- Passed: `.\build.bat global_dfg --test --snapshot-mode=verify` (15.4 seconds total; full suite 12.18 seconds).
- Passed: `.\build.bat class_recovery --test --snapshot-mode=verify` (about 103 seconds including dependent feature/test recompilation; `class_recovery_tests` 10.25 seconds and `class_recovery_mermaid_validation` 11.75 seconds).
- `git diff --check` found one extra blank line at EOF in each newly generated report; this is emitted by the existing report writer, so the baselines were kept byte-identical to generated output. The command reported no source whitespace errors. No formatter or static-analysis tool was run, per repository instructions. No full-project test suite was run; the complete affected feature suites and report parser were used.

#### Performance and Process Reflection
- Wall-clock duration was approximately 18 minutes (15:08-15:26 UTC). Estimates: about 7 minutes for implementation and focused review, 6 minutes for boundary analysis and report validation, and about 4.5 minutes waiting on builds/tests; remaining time covered documentation and checkpoint review.
- The focused test command ran twice successfully (one REWRITE, one VERIFY). The full Global DFG suite ran once; Class Recovery and its Mermaid suite ran once. Snapshot-mode reconfiguration cost about 79 seconds; Class Recovery recompilation cost about 103 seconds. Mermaid parsing took about 35 seconds. Five earlier focused attempts failed before the final run, as described above; their per-command durations are unavailable in this retained transcript, so no precise retry cost is claimed.
- There were no agent/worktree conflicts, rebases, package downloads, or duplicated parallel edits. A more efficient loop would keep the snapshot mode at VERIFY during code iteration, and use a targeted REWRITE only after the source sketch and report traversal origins are final; the cache switch caused a rebuild of dependent module targets.

#### Final Outcome
- The return-summary optimization now has tested conservative boundaries for direct-only linear relays: CALLIND, explicit exceptional/non-returning transfers, and tail JMP are handled by the general control-flow-aware resolver. Both full affected suites pass and the new report diagrams parse.
- This is a P8 correctness-boundary checkpoint, not completion of G06/G10 or the overall Program Semantic Model. General recursive value-producing SCCs, branch-return summaries, symbolic memory, durable model identity, structured guards, dispatch feedback, and persistence remain planned work.

### Milestone closeout 2026-10-17 15:57 UTC - indirect return relays and truthful traversal frontiers

#### Task Statement
Continue the active Program Semantic Model work from the saved return-relay boundary checkpoint. Extend the exact linear return-relay optimization to support `CALLIND` when its targets are resolved from the current query overlay, including singleton, expanded multi-target, and residual-unknown target sets; preserve recursive-reference equivalence, target revision, guards, certainty, and provenance. Fix traversal reports that assign an incomplete frontier to an arbitrary last-discovered value, make residual return targets identify their actual call operation, keep unlocated result-level frontiers visually detached from guessed graph paths, add integration assertions and categorized Markdown reports, run Global DFG and dependent Class Recovery suites plus Mermaid validation in VERIFY mode, commit this checkpoint, and continue the broader PSM plan.

#### Execution Timeline
- 15:26 UTC: Began the next G06 return-analysis milestone after checkpoint `e84e3cfe`; initial focus was return-SCC behavior, then review identified the bounded `CALLIND` overlay case as the next testable slice.
- 15:27-15:36 UTC: Extended the return-relay test from one exact `CALLIND` target to singleton, two exhaustive targets, and two targets plus an unresolved remainder. Added comparison against the recursive reference and telemetry outcome checks.
- 15:36-15:41 UTC: Focused test exposed an incorrectly attributed frontier on a concrete leaf. Added an exact residual-call frontier and assertion at the transit `CALLIND`; corrected duplicate frontier guards so one residual target set produces one frontier.
- 15:41-15:50 UTC: Full report runs exposed obsolete report-validator expectations and ambiguous value-flow Mermaid IDs reused across backward and forward fences. Updated report rendering to leave unlocated result-level frontiers detached and label them clearly, namespaced value-flow diagram IDs by direction, and adjusted report self-checks to distinguish exact node frontiers from standalone result notes.
- 15:50-15:57 UTC: Rewrote and verified categorized snapshots, passed both affected test modes, parsed Mermaid reports, and reviewed the final diff and whitespace check.

#### Implementation Details
- The exact return-relay proof in [global_dfg_service.cppm](../../services/global_dfg/src/global_dfg_service.cppm) now accepts structurally exact `CALLIND; RETURN` bodies alongside direct `CALL; RETURN`. Target sets still come from the pinned query overlay; singleton and exhaustive multi-target cases remain eligible, while residual or missing target scope remains incomplete and uses the existing resolver semantics.
- The same service now records a residual return frontier at the actual nested relay operation when exit resolution has summarized the call instead of queuing its call-effect node. It uses the outer selected callee and the relay operation guard, so known sibling return values do not incorrectly constrain the residual path. The generic incomplete-result fallback no longer labels `result.nodes.back()` as the stop point; that node was only the last traversal insertion, not evidence about where analysis stopped.
- Extended [global_dfg_integration_tests.cppm](../../services/global_dfg/tests/global_dfg_integration_tests.cppm) to compare singleton, two-target, and residual-overlay return results against the recursive reference, assert the relay telemetry span outcomes, and require exactly one frontier on the relay `CALLIND` rather than on a concrete leaf.
- Updated [global_dfg_report_generator.cppm](../../services/global_dfg/tests/global_dfg_report_generator.cppm): unlocated frontiers are standalone result-level notes, exact frontiers keep their connecting edges, and transparent value-flow Mermaid IDs include direction so source-level report checks cannot confuse backward and forward diagrams. The generator's report invariants now check both frontier forms.
- Replaced the obsolete direct-only indirect-call fallback report with three categorized interprocedural reports for the singleton overlay, two exhaustive targets, and residual target frontier. Regenerated affected Global DFG and Class Recovery Markdown baselines because their traversal notes and transparent-flow node IDs changed. Updated the [Global DFG test README](../../services/global_dfg/tests/README.md) and [PSM design plan](../../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) to describe the tested CALLIND relay subset and the remaining G06 work.

#### Problems and Resolutions
- The first focused frontier assertion failed because the special return-exit path emits relays directly from resolver provenance; it never schedules the nested `CALLIND` call-effect node, so the ordinary call-effect expansion could not observe the residual overlay. The fix now inspects provenance call boundaries when an exit result carries an unresolved remainder and records a frontier only for relay boundaries whose pinned target view is residual.
- The first implementation made one frontier per successful known alternative and inherited each known leaf's target guard. That falsely made the unknown target conditional on a known leaf. The frontier is now deduplicated at the relay call and uses only the outer relay target and the relay operation guard.
- The first full Global DFG REWRITE run failed 33 tests because the report self-check still required every frontier to connect to an origin. The second failed 10 checks because backward and forward value-flow diagrams reused IDs and the report check treated a sibling Mermaid fence's edge as the same frontier. The validator now accepts an edge only for a located frontier, requires an explicit standalone note for an unlocated frontier, parses exact Mermaid endpoints, and value-flow IDs carry `_B` or `_F` direction namespaces. The next complete rewrite run passed all 166 cases.
- A PowerShell inspection pipeline failed immediately (under one second) due to malformed `Measure-Object -Property 1 -Sum,2 -Sum` syntax. It made no filesystem changes; report inspection and status counting were rerun as separate valid commands.
- `git diff --check` exits 0 with only Git LF-to-CRLF working-copy warnings for generated Markdown; no whitespace errors were reported. Generated report bytes were retained to preserve golden-snapshot equality.

#### Validation
- Failed focused iteration: `.\build.bat global_dfg --test --snapshot-mode=rewrite --gtest_filter=GlobalDfgReturnRelaySummaries.IndirectReturnRelaySummaryTracksTargetOverlayChanges`; about 69 seconds including the module rebuild, CTest about 0.5 seconds. The new assertion showed the frontier was still unlocated because the summary path bypassed local call-effect expansion.
- Passed focused follow-up: the same command after adding provenance-based relay frontier recovery and deduplication; about 64 seconds including rebuild, CTest about 0.1 seconds.
- Failed complete Global DFG REWRITE pass 1: `.\build.bat global_dfg --test --snapshot-mode=rewrite`; about 49 seconds, CTest 8.76 seconds. 33 report self-check failures came from the old expectation that every frontier must be linked to an origin.
- Failed complete Global DFG REWRITE pass 2: same command; about 54 seconds, CTest 11.34 seconds. 10 report self-check failures were limited to value-flow frontier shape checks and direction-ID collisions across separate Mermaid fences.
- Passed complete Global DFG REWRITE: same command after the report invariant and ID fixes; about 60 seconds including rebuild, CTest 9.05 seconds, all 166 GoogleTest cases passed.
- Passed `.\build.bat class_recovery --test --snapshot-mode=rewrite` after service changes (about 65 seconds; `class_recovery_tests` 8.56 seconds, Mermaid target 31.00 seconds) and again after final report-renderer changes (about 66 seconds; tests 7.70 seconds, Mermaid target 8.37 seconds).
- Passed final `.\build.bat global_dfg --test --snapshot-mode=verify`; about 57 seconds including snapshot-mode reconfiguration and dependent rebuild; `global_dfg_tests` passed in 7.42 seconds.
- Passed final `.\build.bat class_recovery --test --snapshot-mode=verify`; about 64 seconds including rebuild; `class_recovery_tests` passed in 8.34 seconds and `class_recovery_mermaid_validation` in 10.18 seconds.
- Passed `node .\validate_mermaid_reports.mjs ..\..\..\..\build\test-reports\global_dfg ..\..\..\global_dfg\tests\reports` from `services/class-recovery/tests/mermaid_validation`; 802 diagrams across 87 Markdown reports parsed in about 4 seconds.
- Passed `git diff --check` (about 0.5 seconds; only line-ending warnings, no whitespace errors). No formatter, static analysis, or unrelated full-project suite was run.

#### Performance and Process Reflection
- Wall-clock duration was about 31 minutes (15:26-15:57 UTC). Estimated allocation: 9 minutes for inspection and design, 10 minutes for source/test/report edits and review, 10 minutes in build/test waits, and 2 minutes for final report and diff checks.
- The focused Global DFG test ran twice (one failure and one pass). The full Global DFG REWRITE command ran three times (two failures from test/report assertions, then a pass), and final VERIFY ran once. Class Recovery REWRITE ran twice and final VERIFY once. Mermaid validation ran after report generation and again on final outputs. Snapshot-mode switching caused one broad CMake rebuild of about 57 seconds; the other source rebuilds were 49-66 seconds. The main wasted time came from changing a report invariant after full-suite execution rather than writing the expected located/unlocated frontier checks before the first report rebuild.
- The failed PowerShell reporting pipeline cost less than one second. There were no parallel-agent conflicts, rebases, package downloads, or worktree collisions. A faster repeat would first add a focused serializer test for both located and unlocated frontiers, then run one full REWRITE and one final VERIFY after report IDs and validator contracts are finalized.

#### Final Outcome
- Exact CALLIND return relays now work against live query target overlays for closed singleton and multi-target sets; an open residual target remains visible as one unknown frontier at the transit call operation. The recursive reference, telemetry spans, and all affected Global DFG and Class Recovery tests pass.
- Integration reports no longer attribute a result-level unresolved frontier to an arbitrary last-discovered value or connect an unlocated note to a guessed origin. All 802 Mermaid diagrams in the affected generated and checked-in report set parse.
- This checkpoint does not complete the overall Program Semantic Model. General grounded recursive return-SCC solving, branch-return summaries, symbolic memory fixed points, model identity/persistence, broader dispatch feedback, and remaining design-plan gates still need implementation and tests. Commit this milestone and continue the plan.

### Milestone start 2026-10-17 16:00 UTC - differential recursive-return boundary

#### Task Statement
Continue P8/G06 after checkpoint `551c314e`. Audit the guarded `A -> B -> C -> A` return fixture and current recursive-reference implementation, then add a differential contract for a grounded base return alongside a recursive alternative. Inspect how the current bounded solver treats the recursive route, call-site guards, and provenance; fix any unsound result with focused instrumentation and report coverage. Keep unknown recursive depth explicit unless the available Low P-code proves a finite result, and record the broader recursive-SCC limitation accurately.

#### Execution Timeline
- 16:00 UTC: Began the next P8 slice from the committed indirect-return-overlay checkpoint.
- 16:01-16:05 UTC: Added a differential comparison between iterative relay summaries and the recursive-reference mode for the guarded base return and bounded recursive Unknown route. The first runs showed semantic values and guards agreed, but the recursive reference returned no provenance for either route.
- 16:05-16:09 UTC: Inspected the resolver path and confirmed that the iterative summary itself retained the B -> C and A -> B relay calls but omitted the current C -> A leaf boundary when the recursive fallback did not report it. Added the owned leaf call boundary before unwinding outer frames and asserted the base producer plus all three call operations in order.
- 16:09-16:13 UTC: Refined the differential matcher to compare Unknown alternatives by semantic storage/guard/certainty instead of resolver-local origin metadata, passed the focused recursion case, then ran the full Global DFG suite, dependent Class Recovery suite, and whitespace review.

#### Implementation Details
- [global_dfg_service.cppm](../../services/global_dfg/src/global_dfg_service.cppm) now ensures the first non-relay call in an iterative return summary is present in each alternative's ordered provenance. The recursive-reference fallback can prove a concrete exit through a recursive route while returning no call-site provenance; because the iterative solver owns this exact boundary and the enclosing frames, it adds the missing leaf boundary before outer relay frames are unwound. It avoids duplicating the boundary when a future fallback path already supplies it.
- [global_dfg_integration_tests.cppm](../../services/global_dfg/tests/global_dfg_integration_tests.cppm) now compares the guarded recursive fixture's iterative and recursive-reference results in both directions by semantic value identity, normalized guard, certainty, unresolved flag, and alternative count. The test separately checks that the exact base return's ordered provenance is its defining operation followed by C -> A, B -> C, and A -> B, and that the relay-summary span reports two transit frames.
- The differential fixture confirms the recursive-reference resolver is a semantic comparison oracle for this case but not a provenance oracle: its concrete and Unknown alternatives contain no call-site route. The test does not compare those empty reference routes against the richer iterative summary; it verifies the iterative route directly against exact graph-owned operation references.

#### Problems and Resolutions
- The first differential run compared guard strings byte-for-byte and failed only because the two modes parenthesized the same conjunction differently and represented the identity guard as `true &&`. A test-local normalization now removes grouping punctuation, spaces, and the identity term while preserving predicate order.
- A broader attempt to include provenance in `append_alternative`'s deduplication key did not recover the missing leaf route and would change alternative coalescing across the service. That experiment was reverted. The actual loss was at the return-summary boundary: its recursive leaf did not report a route, while `unwind_frames` added only previously proven relay frames. Recording the exact leaf boundary there fixed the omission with a narrower change.
- The initial expected provenance used the SSA output value reference, but the contract records the defining operation. The assertion now uses the base COPY operation, then checks all three call operations in inner-to-outer order.
- The recursive-reference mode still omits provenance for this cyclic result. This is a known limitation of the reference path; value, guard, certainty, and completeness equivalence pass, and the production iterative-summary path reports the full route.

#### Validation
- Failed focused iteration: `.\build.bat global_dfg --test --snapshot-mode=verify --gtest_filter=GlobalDfgLowPcodeReports.ImplicitRecursionAcrossThreeFunctionsWithParameterAndReturn`; about 105 seconds including a CMake configuration/dependency rebuild, CTest 0.49 seconds. It exposed only guard-normalization and Unknown matching assumptions in the new differential assertion.
- Failed focused iteration after normalizing guard matching: same command, about 23 seconds total, CTest 0.13 seconds. It exposed the empty provenance returned by the recursive-reference path.
- Diagnostic focused run: same command, about 3 seconds; confirmed the iterative result carried exactly the two relay references and the raw reference carried none.
- Failed focused run after a discarded alternative-deduplication experiment and the first leaf-provenance change: same command, about 68 seconds including module/test recompilation, CTest about 0.13 seconds. Semantic matching revealed that Unknown resolver-local origins differ by mode, and route output confirmed the base COPY operation is also part of the iterative provenance.
- Failed focused run after Unknown-origin matching was corrected: same command, about 20 seconds, CTest 0.11 seconds. Only the expected source node was wrong: the assertion named the SSA value instead of its defining COPY operation.
- Passed focused run after correcting the provenance expectation: `.\build.bat global_dfg --test --snapshot-mode=verify --gtest_filter=GlobalDfgLowPcodeReports.ImplicitRecursionAcrossThreeFunctionsWithParameterAndReturn` (20.5 seconds total; CTest 0.13 seconds).
- Passed full affected suite: `.\build.bat global_dfg --test --snapshot-mode=verify` (10.6 seconds total; CTest 8.58 seconds).
- Passed dependent suite: `.\build.bat class_recovery --test --snapshot-mode=verify` (about 89 seconds including module recompilation; CTest 52.34 seconds, with both `class_recovery_tests` and `class_recovery_mermaid_validation` passing).
- Passed `git diff --check` (about 0.3 seconds; only the report's standard LF-to-CRLF warning, no whitespace errors). No report snapshots changed, and no formatter, static analysis, or full-project suite was run.

#### Performance and Process Reflection
- Wall-clock duration was approximately 13 minutes (16:00-16:13 UTC). Estimated allocation: 4 minutes investigating resolver control flow and provenance, 4 minutes editing the service/test and reporting, and 5 minutes waiting on compilation and validation commands.
- The focused test ran six times: five failures while tightening guard normalization, determining reference-provenance limitations, and correcting the expected operation node; the final focused run passed. The complete Global DFG suite and Class Recovery suite each ran once and passed. Module rebuilds for Global DFG took 20-68 seconds on the unsuccessful iterations; the dependent Class Recovery module/test rebuild and Mermaid parser accounted for about 89 seconds. One short generalized deduplication experiment was reverted after it did not address the cause.
- No parallel agents, worktree conflicts, rebases, package downloads, or unrelated full-project tests were involved. A faster repeat would have inspected the recursive-reference provenance contract before asserting raw provenance equality and would have matched Unknown values by semantic fields from the outset.

#### Final Outcome
- The iterative recursive-return summary now reports the base COPY and all boundaries in the recursive cycle `A -> B -> C -> A`, recorded inner-to-outer as `C -> A`, `B -> C`, and `A -> B`, while preserving its bounded Unknown recursive route. The semantic alternatives, guards, certainty, and completeness agree with the recursive-reference mode.
- The Global DFG and dependent Class Recovery test suites pass. Commit this bounded correctness fix before continuing with the remaining Program Semantic Model gates.
- This closes only the differential recursive-return provenance slice. General recursive value/memory SCC solving and the broader PSM design remain incomplete.

### Milestone start 2026-10-17 16:15 UTC - guarded branch returns through relays

#### Task Statement
Continue P8/G06 by validating a branch-returning leaf behind an exact call/return relay chain. Preserve each mutually exclusive RAX value with its typed CFG guard and matched call-site provenance, compare the iterative summary with the recursive reference, and add a reviewed integration report with traversal evidence.

#### Execution Timeline
- 16:15 UTC: Started the branch-return summary fixture after closing the recursive leaf-provenance differential.
- 18:22 UTC: Resumed after an approximately 127-minute conversation interruption; rechecked the worktree and confirmed only the execution report was modified before continuing.
- 18:22-18:24 UTC: Added a three-function Low P-code fixture with a zero/nonzero return diamond, call-effect traversal assertions, telemetry checks, recursive-reference comparison, and a categorized Markdown report.
- 18:24-18:25 UTC: Corrected the snapshot's observation wording, ran REWRITE then VERIFY, passed the complete Global DFG suite, and parsed all categorized Mermaid reports.

#### Implementation Details
- Added `PreservesGuardedBranchReturnsThroughTransitRelay` to [global_dfg_integration_tests.cppm](../../services/global_dfg/tests/global_dfg_integration_tests.cppm). `guarded_return_caller` calls the exact CALL/RETURN-only `guarded_return_relay`; its leaf compares RCX with zero and returns either `0x42` or `0x21` in RAX through two incoming CFG edges.
- The test compares iterative return summaries with recursive-reference semantics, checking both guarded values, certainty, completeness, call-boundary provenance order, and the summary span's matched-frame count. It also traverses from the caller's real call-effect value in both directions and asserts both producer-to-relay paths, relay-to-caller return edges, and the post-call consumer edge.
- Added [GuardedBranchReturnsThroughTransitRelay.md](../../services/global_dfg/tests/reports/interprocedural/GuardedBranchReturnsThroughTransitRelay.md), which visualizes the two branch-specific values and their distinct guards in the backward traversal graph, plus the caller's forward consumer. Updated the [Global DFG test README](../../services/global_dfg/tests/README.md) with this P8 coverage.

#### Problems and Resolutions
- The first focused run failed because the fixture assertion read `inputs` from the output-value metadata row, which does not duplicate operation operands. The actual Low P-code input list belongs to the defining operation; the assertion now inspects that operation and confirms it consumes the call-effect value.
- After strengthening traversal checks, VERIFY correctly rejected a one-line query-observation change in the new report. The generated-vs-baseline diff showed only the intended wording replacement from generic `A -> B -> C` labels to the fixture's real function names. The baseline was refreshed in REWRITE and immediately rechecked in VERIFY.
- Changing snapshot mode caused the wrapper to reconfigure and rebuild Global DFG test dependencies. The installed vcpkg packages were reused; no package download or dependency change occurred.

#### Validation
- Failed first focused build/test: `.\build.bat global_dfg --test --snapshot-mode=verify --gtest_filter=GlobalDfgReturnRelaySummaries.PreservesGuardedBranchReturnsThroughTransitRelay`; about 84 seconds including CMake/vcpkg reconfiguration and module rebuild, CTest 0.49 seconds. The failure was a test assertion reading operands from the wrong graph record; graph analysis itself was not failing.
- Passed focused follow-up after checking the defining COPY operation: same command, about 22 seconds total; CTest 0.20 seconds.
- Passed initial Mermaid validation: `node .\validate_mermaid_reports.mjs ..\..\..\..\build\test-reports\global_dfg ..\..\..\global_dfg\tests\reports` from `services/class-recovery/tests/mermaid_validation`; 820 diagrams in 89 reports parsed in 22.3 seconds.
- Passed initial complete `.\build.bat global_dfg --test --snapshot-mode=verify` after adding the fixture (10.1 seconds total; CTest 8.08 seconds).
- Failed focused VERIFY after the test gained stronger traversal assertions (18.6 seconds); only the intentional report observation wording differed at line 50. `git diff --no-index --unified=3 -- <baseline> <generated>` confirmed this single-line difference.
- Passed focused REWRITE: `.\build.bat global_dfg --test --snapshot-mode=rewrite --gtest_filter=GlobalDfgReturnRelaySummaries.PreservesGuardedBranchReturnsThroughTransitRelay` (about 50.5 seconds including the snapshot-mode reconfigure; CTest 0.44 seconds).
- Passed focused VERIFY after returning to the default mode: same filter with `--snapshot-mode=verify` (about 49.9 seconds including reconfigure; CTest 0.15 seconds).
- Passed final complete `.\build.bat global_dfg --test --snapshot-mode=verify` (8.7 seconds total; CTest 6.77 seconds).
- Passed final Mermaid validation after report regeneration; 820 diagrams across 89 reports parsed in 3.6 seconds. No service code or golden outside this new report changed in the milestone.

#### Performance and Process Reflection
- Observed wall-clock duration was approximately 130 minutes (16:15-18:25 UTC). The conversation was interrupted for about 127 minutes between initial planning and resumed implementation; this is elapsed wait time, not active development. After resuming, fixture/test/report edits and review took an estimated 7 minutes; builds, CTest, and Mermaid validation waited about 4.5 minutes. The remaining small variance is attributable to tool-call and report-edit time that was not separately timed.
- The focused test ran five times: two failing iterations (wrong operand record, then intentional report snapshot difference) and three passing iterations (initial focused, REWRITE, and VERIFY). The full Global DFG suite ran twice, with both executions passing; final suite runtime was 6.77 seconds. Mermaid validation ran twice and parsed all diagrams both times. Switching VERIFY -> REWRITE -> VERIFY caused two dependency reconfigurations and roughly 100 seconds of build wait; this was required to refresh and then prove the reviewed baseline.
- No parallel agents, worktree conflicts, rebases, or package installation were involved. The initial assertion could have been avoided by following the graph's operation/value ownership boundary before writing the consumer check. The report wording diff was inspected before replacement, avoiding an unrelated snapshot rewrite.

#### Final Outcome
- Branch-returning leaves behind exact transit-only relay functions now preserve both mutually exclusive RAX definitions, their RCX guards, and the matched producer -> relay -> caller provenance route. The new report shows each backward route separately and the forward continuation to the real caller use.
- The focused test, full Global DFG suite, and Mermaid validation all pass in VERIFY mode. The branch-return summary subcase of G06 has direct integration coverage; recursive value/memory SCC lattices, deterministic widening/certification, and full P8 remain incomplete.
- Previous checkpoint `fd6f6f49` is preserved. Commit this branch-return test and report before continuing to another P8/G10 gate.

### Milestone start 2026-10-17 18:26 UTC - no-return calls with exceptional continuations

#### Task Statement
Continue P8/G10 by testing one call whose installed target is explicitly marked no-return while the provider supplies an exceptional handler edge. The CFG must remove only the normal return continuation, retain separate exceptional and non-returning edges, preserve the uncertainty of the exception condition, and reconstruct the same facts after portable snapshot reload.

#### Execution Timeline
- 18:26 UTC: Started the combined no-return/exception continuation contract test.
- 18:27 UTC: Added a machine-only caller with a no-return callee and an explicitly supplied unknown-predicate handler route; the first compile exposed a GoogleTest macro parsing issue in the inline address expectation.
- 18:28-18:30 UTC: Replaced the inline aggregate with a named expected address, passed the focused test and the full Global DFG suite, and documented the tested subset in the design and test guides.

#### Implementation Details
- Added `KnownNoReturnCallRetainsExceptionalHandlerWithoutNormalContinuation` to [global_dfg_tests.cppm](../../services/global_dfg/tests/global_dfg_tests.cppm). The installed callee is explicitly no-return; its caller also supplies one concrete exceptional handler edge with an unknown condition. The test proves the ordinary continuation is absent, the handler and terminal no-return edges remain separate, the exception uncertainty stays visible, and both routes reconstruct after portable snapshot reload.
- The test checks `global_dfg.build_cfg` telemetry reports one exceptional edge and one no-return call for the caller. No production code change was needed: the builder already implements this conservative combination, and the new test closes an uncovered contract boundary.
- Updated the [Global DFG test guide](../../services/global_dfg/tests/README.md) and [PSM design plan](../../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) to record the tested no-return/exception combination while keeping general G10 limitations open.

#### Problems and Resolutions
- The first focused build failed after about 93 seconds because two `EXPECT_EQ` invocations contained braced `Address` initializers with commas, which the preprocessor treated as extra macro arguments. The test now compares against one named `Address` value, so assertions remain readable without macro-specific wrapping.
- CMake reran and rebuilt the Global DFG module graph before reaching the test compile; all vcpkg dependencies were already installed, so this was incremental build setup rather than package acquisition.

#### Validation
- Failed: `.\build.bat global_dfg --test --snapshot-mode=verify --gtest_filter=GlobalDfgLocalGraph.KnownNoReturnCallRetainsExceptionalHandlerWithoutNormalContinuation`; about 93 seconds including CMake reconfigure and module rebuild. C++ compilation stopped at the two macro-argument expressions; no test case ran.
- Passed focused retry after naming the expected target: same command, 22.2 seconds total; CTest 0.25 seconds.
- Passed full affected suite: `.\build.bat global_dfg --test --snapshot-mode=verify` (9.7 seconds total; CTest 7.72 seconds).
- Passed `git diff --check` (about 0.2 seconds; only Git line-ending warnings). No Markdown report changed, so Mermaid validation and report REWRITE were not needed. No formatting/static analysis or unrelated full-project build was run.

#### Performance and Process Reflection
- Wall-clock duration was about 3.3 minutes (18:26-18:30 UTC). Estimated active time was 1.3 minutes inspecting the builder contract, editing the test/docs, and reviewing; build/test waits were about 1.9 minutes including the failed 93-second compile plus the passing focused and full-suite checks.
- The focused test ran twice (one compile failure and one pass); the complete Global DFG suite ran once and passed. The broad reconfigure was caused by CMake detecting changed inputs, not by dependency downloads. The failed macro compile cost most of the iteration time; naming the expected address fixed both occurrences at once.
- There were no agent/worktree conflicts, rebases, package changes, or report snapshot changes. No formatter, static analysis, or full-project test suite was run.

#### Final Outcome
- Known no-return direct calls with provider-supplied exceptional continuations now have explicit combined contract coverage: the normal call-return edge is removed while the unknown exceptional route and terminal no-return edge remain distinct through snapshot reload. Telemetry counts both edge categories, and the full Global DFG suite passes.
- This closes only one G10 transfer-combination case. General exception typing/unwind semantics, arbitrary machine alias behavior, iterative recursive value/memory SCC solving, and the overall PSM remain incomplete. Commit this test/documentation checkpoint before continuing.

### Milestone start 2026-10-17 18:32 UTC - recursive memory writes with grounded exits

#### Task Statement
Continue P8/G06 by validating a recursive call component that has both a grounded terminating path and a memory-writing recursive path. The analysis must preserve known reachable write alternatives, keep unmodeled recursive depth conservative, and never claim caller memory is preserved after a reachable write. Extend the resolver only if the test demonstrates a correctness or completeness gap, and record the bound precisely.

#### Execution Timeline
- 18:32 UTC: Started after committing the no-return/exception continuation checkpoint `f951f094`; selected the recursive memory-value case as the next P8 gap.
- 18:33-18:35 UTC: Inspected the existing no-write recursive memory summary and authored a self-recursive RAM writer with a zero-case exit, one post-call STORE, and a caller seed/load.
- 18:35-18:39 UTC: The first compile found an invalid test-side field lookup; after resolving the call's operation ID through its graph, the first execution exposed an overly strict expected-Unknown assertion. The resolver instead returned two exact values with an open result envelope.
- 18:39-18:41 UTC: Inspected the generated Markdown diff, corrected its observed-result description, and rewrote the new golden after confirming the graph and partial memory-order frontier.
- 18:41-18:44 UTC: Parsed the categorized memory reports, passed focused VERIFY, added explicit guard separation assertions, reran the focused test and the complete Global DFG suite, then reviewed whitespace and the final diff.

#### Implementation Details
- Added `RecursiveMemoryWriteRetainsGroundedBaseAndConservativeCycle` to [global_dfg_integration_tests.cppm](../../services/global_dfg/tests/global_dfg_integration_tests.cppm). It builds a machine-only self-recursive callee whose RCX==0 exit preserves caller memory and whose other path recurses without changing RCX, then writes `0x99`; the caller seeds the shared RAM slot with `0x77` and loads it after the call.
- Assertions verify `resolve_call_output` retains both exact constants under separate guards, confines the `0x99` route to RCX!=0, and reports a partial envelope with a stable reason. A traversal rooted at the shared RAM interval reaches both writer functions and the post-call LOAD. Captured OTel spans include the public call-output query.
- Added [RecursiveMemoryWriteRetainsGroundedBaseAndConservativeCycle.md](../../services/global_dfg/tests/reports/memory/RecursiveMemoryWriteRetainsGroundedBaseAndConservativeCycle.md). Its query observations show the two values and result reason; its final Mermaid traversal diagrams show writers, reader, and the global-memory order frontiers.
- Updated the [Global DFG test guide](../../services/global_dfg/tests/README.md) and [PSM design plan](../../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). No production resolver change was justified by this fixture: it already preserves the known alternatives conservatively. General recursive value/memory SCC solving remains open.

#### Problems and Resolutions
- The first build took about 91 seconds, then failed because the test looked for `instruction_address` on `GlobalDfgCallBoundary`; that record owns an operation ID, while the address is on `GlobalDfgOperation`. The assertion now resolves the operation before reading its address.
- The first executable test run rejected the absence of a `GlobalDfgValueKind::unknown` alternative even though the result was already partial and both concrete memory values were present. The fixture now checks the uncertainty envelope and reason instead of requiring an extra Unknown varnode; forcing one would not improve this exact mixed result.
- The next VERIFY run differed from the baseline at the result-observation text. The baseline had been created by the prior run, whose nonfatal assertion still allowed report generation. The generated-vs-baseline diff showed only the outdated observation wording; after review, REWRITE and VERIFY both passed.
- Switching snapshot modes triggered two CMake/vcpkg reconfigurations and broad module rebuild steps. All packages were already installed; no dependency was downloaded.

#### Validation
- Failed focused compile: `.\build.bat global_dfg --test --snapshot-mode=verify --gtest_filter=GlobalDfgLowPcodeReports.RecursiveMemoryWriteRetainsGroundedBaseAndConservativeCycle` (about 91 seconds; build failure before test execution due to the invalid call-boundary member access).
- Failed focused execution after the compile fix: same filter, about 23.9 seconds total with CTest 0.45 seconds; the only failed assertion incorrectly required an Unknown alternative despite a partial result envelope.
- Failed focused VERIFY after correcting the expected result shape: same filter, about 21.3 seconds total with CTest 0.11 seconds; only the newly generated observation text differed from the baseline created during the prior run.
- Passed focused REWRITE: `.\build.bat global_dfg --test --snapshot-mode=rewrite --gtest_filter=GlobalDfgLowPcodeReports.RecursiveMemoryWriteRetainsGroundedBaseAndConservativeCycle` (about 61.5 seconds including reconfigure/rebuild; CTest 0.43 seconds).
- Passed focused VERIFY after returning to VERIFY mode (same filter; about 61.0 seconds including reconfigure/rebuild; CTest 0.28 seconds).
- Passed Mermaid validation: `node .\validate_mermaid_reports.mjs ..\..\..\..\build\test-reports\global_dfg\memory ..\..\..\global_dfg\tests\reports\memory` from `services/class-recovery/tests/mermaid_validation` (7.9 seconds; 120 diagrams across 12 reports parsed).
- Passed focused VERIFY after adding base/recursive guard assertions (same filter; 26.3 seconds total; CTest 0.12 seconds).
- Passed complete affected suite twice: `.\build.bat global_dfg --test --snapshot-mode=verify` (14.1 seconds total, CTest 11.39 seconds; then 12.95 seconds total, CTest 10.39 seconds).
- Passed `git diff --check` (0.5 seconds; only line-ending notices). No class-recovery suite or full-project build ran because the milestone changed only Global DFG tests/reports/docs. No formatter or static analysis ran.

#### Performance and Process Reflection
- Wall-clock duration was about 11 minutes 41 seconds (18:32:38-18:44:19 UTC). Estimated command wait time was 5 minutes 20 seconds, including roughly 5 minutes 12 seconds in build/test commands and 8 seconds for Mermaid parsing; investigation, editing, report review, and documentation used the remaining approximately 6 minutes 20 seconds.
- The focused test ran six times: one compile failure, one assertion failure caused by the test's expectation, one snapshot wording mismatch, and three passing executions (REWRITE, VERIFY, and the final guard-strengthened VERIFY). The full Global DFG suite ran twice and passed. Mermaid validation ran once. The two snapshot-mode changes each caused a broad incremental rebuild; this was the most expensive process overhead and was required to refresh and re-verify the golden.
- No agents, parallel worktrees, merge conflicts, rebases, dependency changes, or duplicated implementation work were involved. A faster loop would have resolved call-boundary metadata ownership before writing the address assertion and distinguished an open result envelope from a mandatory Unknown alternative before the first executable run.

#### Final Outcome
- Added a reviewed recursive memory regression and categorized Markdown report. The call-output query preserves `0x77` and `0x99` under distinct paths, marks the result partial with `no_dominating_exact_store`, and does not claim finite alternatives exhaust the unbounded recursive case. Shared-memory traversal shows both writers and the caller's LOAD with an explicit `global_memory_order_unknown` frontier.
- The focused test, full Global DFG suite, Mermaid validation, and diff check pass. This closes a conservative mixed-alternative regression slice only; it does not implement the general iterative recursive value/memory SCC solver or complete the Program Semantic Model. Commit this checkpoint and continue with the remaining P8/P0-P12 gates.

### Milestone start 2026-10-17 18:45 UTC - durable identity gate audit

#### Task Statement
Continue the Program Semantic Model plan by auditing P1's durable source identity and node-kind-safe lookup gates against the current Core contracts, implementation, and tests. Identify any unproven invariant, add or fix focused coverage where needed, and update the live gate only when its acceptance evidence is complete.

#### Execution Timeline
- 2026-10-17 18:45:07 UTC: Started the P1 identity audit after committing `f0e0967f`.
- 18:45-18:46 UTC: Inspected P1 requirements, Core identity/build contracts, canonical function/model digest code, lookup validation, and existing identity/reload/cancellation tests.
- 18:46-18:48 UTC: Extended the loop-carried pointer PHI regression to prove the back-edge value really depends on its own PHI and that a stable PHI reference resolves after portable snapshot reload.
- 18:46-18:48 UTC: Rebuilt the affected Class Recovery target and ran the focused CTest path; the build took about 92 seconds and both registered tests passed.
- 18:48 UTC: Ran the target GoogleTest directly, then ran the identity, portable reload, cancellation, and PHI cases together (8/8 passed).
- 18:49-18:50 UTC: Updated the live P1 checklist to distinguish verified base coverage from the durable-anchor and manifest work that remains open; ran `git diff --check`.

#### Implementation Details
- Existing Core contracts already provide a PSM model, query surface, bounded build policy, cancellation callback, typed errors, and content-qualified source references. The implementation computes a versioned function content digest from schema, Low P-code, CFG edges, memory accesses, and ABI/effect profiles; sorted lookup keys include the function content and `SemanticNodeKind`.
- Existing tests cover independent service instances and graph-install order, portable snapshot reload, stale body rejection, overlapping operation/value numeric IDs, ABI/effect profile invalidation, and cancellation without publishing a partial staging model.
- Extended [`class_recovery_stress_tests.cppm`](../services/class-recovery/tests/class_recovery_stress_tests.cppm) so the loop-carried pointer fixture proves its back-edge PHI input flows through a stride addition that consumes the PHI itself. The test now reloads the portable graph into fresh service instances, compares function/model identities, and verifies the previously issued PHI reference is still present.
- Updated [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) to record only the verified P1 sub-gates and keep the full gate open. Remaining identity work includes module/image-relative identity, explicit operation/value/PHI/edge/global-storage anchors, collision-verification material, a complete reproducibility manifest, a true process-boundary check, and relocated-image remapping.

#### Problems and Resolutions
- No implementation failure remained. The audit found that current durability is content-qualified and survives independent service reconstruction, but it is not yet ASLR-independent and it does not retain enough canonical material to verify a digest collision. The current Global DFG inventory also does not expose the module image mapping needed to derive an RVA; these requirements remain explicitly open rather than being represented by the existing absolute-address digest as complete.

#### Validation
- `.\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryStress.LoopCarriedPointerPhiKeepsFieldEvidenceAndTerminates` — build completed in about 92.4 s; CTest ran `class_recovery_tests` and `class_recovery_mermaid_validation`, 2/2 passed (CTest total 14.90 s). The command reconfigured because the changed module had to be recompiled; installed dependencies were already present.
- `.\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryStress.LoopCarriedPointerPhiKeepsFieldEvidenceAndTerminates` — 1/1 passed in 0.29 s wall time.
- `.\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryIdentityTest.*:ClassRecoverySnapshotTest.ReloadingGraphAndSemanticCachesPreservesContentAndRejectsStaleBodies:ClassRecoveryMutationTest.MidBuildCancellationPreservesPreviousGeneration:ClassRecoveryStress.LoopCarriedPointerPhiKeepsFieldEvidenceAndTerminates` — 8/8 passed in 0.55 s wall time.
- `git diff --check` — passed in 0.35 s; Git reported only the repository's LF-to-CRLF working-copy notices.
- The full Class Recovery suite and unrelated project suites were not rerun; this milestone changed one existing stress test and P1 plan tracking, so focused identity, reload, cancellation, and loop-cycle validation was used.

#### Performance and Process Reflection
- Total wall-clock duration was about 4m55s (18:45:07-18:50:02 UTC). Estimated breakdown: roughly 1m35s investigation, 45s editing and report/plan updates, 1m33s build/test waiting, and about 1m02s review and orchestration; these phase estimates overlap slightly with tool output and are approximate.
- Validation commands: one focused wrapper build/test, two direct GoogleTest invocations (1 and 8 cases), and one diff check. The affected feature build was necessary because the stress module changed; direct tests gave visible case-level evidence after CTest.
- The wrapper reconfigured the existing CMake tree and rebuilt the feature dependency chain (about 29 Ninja steps), taking longer than the actual test cases. No package downloads, retries, agent conflicts, worktree conflicts, or duplicated implementation occurred.
- A future P1 pass should add the missing source-image identity inputs before attempting module-relative anchors; deriving RVAs from absolute addresses without authoritative image mapping would create unsound identity.

#### Final Outcome
- P1 now has an explicit regression for hashing and reloading a real cyclic PHI, and the existing node-kind, stale-reference, ordering, reload, profile, and cancellation evidence was audited. The P1 gate remains open because complete image-relative anchors, collision evidence, and the source/data/profile/rule/policy manifest are not implemented. This checkpoint is ready to preserve before continuing with the remaining P1 work.

### Milestone start 2026-10-17 18:51 UTC - reproducibility manifest contract

#### Task Statement
Implement the next P1 slice from the Program Semantic Model plan: expose a durable, queryable build manifest for source graph content, ABI and machine-effect profiles, machine-data facts, analyzer rules, and semantic build policy. Include only stable semantic inputs in canonical model identity, exclude process-local revisions and cancellation callbacks, preserve snapshot validation, and add focused tests for manifest identity and reload behavior.

#### Execution Timeline
- 2026-10-17 18:51:37 UTC: Started inspecting model/snapshot serialization and the source metadata currently available from Global DFG.
- 18:52-18:54 UTC: Defined the first bounded slice: persist deterministic build limits and Global DFG query modes separately from semantic-fact identity; defer source/image/data/profile rows whose stable inputs are not yet modeled.
- 18:54-18:58 UTC: Added the Core contract, service capture/validation, schema-v16 encoding and legacy migration, and a focused snapshot/telemetry test. Updated existing schema helpers and module documentation.
- 18:58 UTC: First focused wrapper build failed on a C1057 macro-expansion error from over-escaped test strings; corrected the inserted literals.
- 18:59-19:02 UTC: Rebuilt and ran the focused snapshot/identity checks, followed by the full Class Recovery suite. Reviewed the resulting diff and ran `git diff --check`.

#### Implementation Details
- Added [`SemanticBuildPolicyManifest`](../core/contracts/class_recovery.cppm) to persist deterministic build limits, static-dispatch and pointer bounds, Global DFG query budgets, unknown-remainder behavior, exit policy, return-resolution mode, and partial-result policy. Its versioned `policy_id` hashes every stored setting.
- Added an optional build-policy manifest to `ProgramSemanticModel`. It remains separate from semantic-fact identity: two builds that produce the same facts retain the same `model_id`, while different nonbinding policies produce different policy IDs. Process-local revision preconditions and cancellation callbacks are not serialized.
- [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm) captures policy at build start, validates the digest before snapshot encoding, validates persisted policy on decode, emits typed diagnostics, and records bounded span attributes for manifest presence and validation failures.
- [`semantic_snapshot_codec.cppm`](../services/class-recovery/src/semantic_snapshot_codec.cppm) now writes schema v16 and stores the optional manifest. Older schemas migrate with an absent manifest, preserving the fact that their build controls are unknown rather than fabricating defaults.
- Added [`PersistsAndValidatesBuildPolicyManifest`](../services/class-recovery/tests/class_recovery_tests.cppm): checks exact round-trip, digest integrity, separation of policy and semantic identity, schema-v15 migration, and encode/decode OTel failure/success evidence. Updated schema downgrade helpers, dependent tests, and Class Recovery module/test READMEs.
- Updated the live plan to record the deterministic build-policy sub-gate as implemented while leaving P1 open for the complete source/image/data/profile/rule manifest and durable image-relative identities.

#### Problems and Resolutions
- The first focused compile failed with MSVC C1057 because newly added JSON-property test strings were over-escaped inside a GoogleTest macro. Replaced them with ordinary C++ string literals and reran the focused build successfully.
- Source/image/data/profile metadata is not all available as an authoritative stable input in the current Global DFG contract. In particular, the inspected inventory does not provide module-to-image mapping needed for image-relative identity. The implementation therefore persists only the deterministic controls currently captured by the service and leaves the broader reproducibility manifest gate open; it does not claim the full P1 requirement is satisfied.
- Git reports its normal LF-to-CRLF working-copy notices for touched files. `git diff --check` found no whitespace errors.

#### Validation
- Failed first build: ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoverySnapshotTest.*:ClassRecoveryIdentityTest.*` — exited 1 after about 29.4 s due to the C1057 test-source macro error; no tests ran.
- Passed focused wrapper after correction: ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoverySnapshotTest.*:ClassRecoveryIdentityTest.*` — about 105 s including a 29-step rebuild; CTest 2/2 passed in 11.65 s.
- Passed direct focused executable: ` .\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoverySnapshotTest.*:ClassRecoveryIdentityTest.*` — 9/9 GoogleTests passed in 0.29 s.
- Passed full owning feature suite: ` .\build.bat class_recovery --test --snapshot-mode=verify` — about 21.99 s total; CTest 2/2 passed (9.20 s tests, 10.49 s Mermaid validation).
- Passed focused policy-manifest wrapper after adding telemetry assertions: ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoverySnapshotTest.PersistsAndValidatesBuildPolicyManifest` — about 68 s including incremental module rebuild; CTest 2/2 passed in 9.21 s.
- Passed direct policy-manifest case: ` .\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoverySnapshotTest.PersistsAndValidatesBuildPolicyManifest` — 1/1 passed in 0.181 s.
- Passed full owning feature suite again after the final code/test edits: ` .\build.bat class_recovery --test --snapshot-mode=verify` — about 19.17 s total; CTest 2/2 passed (`class_recovery_tests` 7.96 s, Mermaid validation 8.97 s).
- Passed `git diff --check` in about 0.25 s. No full-project or Global DFG suite was run because this milestone changed Class Recovery contract, service, snapshot codec, tests, and local docs; the complete owning suite covers those changes. No formatter or static analysis was run.

#### Performance and Process Reflection
- Wall-clock duration was about 11m32s (18:51:37-19:03:09 UTC). Estimated time: roughly 2m30s investigating stable source inputs and policy fields, 3m editing implementation/tests/docs, 4m20s waiting for build and test commands, and 42s diff/report review; estimates are approximate.
- Ran eight validation invocations: one failed wrapper compile, two focused wrapper invocations, two direct GoogleTest invocations, two full feature-suite invocations, and one diff check. The two full feature runs were retained because one preceded and one followed the final OTel assertion additions. The focused pass directly confirmed the new case and snapshot/identity neighborhood.
- The first compile retry cost about 29 seconds and was caused by test literal escaping. Incremental module rebuilds took longer than the tests themselves; CMake and dependencies were already initialized and no packages were downloaded. No agents, parallel worktrees, rebases, blocked files, or duplicated edits occurred.
- For a similar manifest task, inspect every required stable input at the contract boundary before naming the broader manifest complete, then persist one independently verifiable category at a time. That avoids implying that policy provenance alone covers image, data, and profile identity.

#### Final Outcome
- Completed and tested the deterministic build-policy manifest slice, including snapshot integrity checks, legacy migration behavior, telemetry evidence, and documentation. The worktree passes the full Class Recovery suite and is ready for a checkpoint commit.
- The complete P1 reproducibility/source manifest remains unfinished: module/image-relative function anchors, explicit operation/value/PHI/edge/global-storage anchors, collision-verification material, separately inspectable ABI/effect profiles, machine-data identities, analyzer rule/input completeness, a separate-process determinism check, and relocated-image remapping remain open. This milestone does not complete the overall Program Semantic Model goal.
- Preserved as checkpoint commit `0cc3d398` (`Persist deterministic PSM build policy manifest`); the worktree was clean at the start of the next milestone.

### Milestone start 2026-10-17 19:04 UTC - machine-data provenance identity

#### Task Statement
Continue P1 by making static machine-data inputs independently identifiable in the Program Semantic Model. Persist a compact stable digest of the exact bytes, mapped chunk boundaries, permissions, and relocation records returned for each analyzed image read, include that identity in semantic model identity and snapshots, validate it on reload, and add tests proving that changed image content is distinguishable without persisting raw bytes.

#### Execution Timeline
- 2026-10-17 19:04:27 UTC: Started after checkpoint `0cc3d398`; inspected P1 manifest gaps and the Global DFG machine-data read contract.
- 19:05-19:10 UTC: Added canonical content hashing for returned read chunks and relocation records, threaded the digest through static-dispatch traces and semantic facts, and extended semantic identity plus schema-v17 snapshots.
- 19:10-19:12 UTC: Added snapshot round-trip, invalid-digest rejection, schema-v16 migration, unchanged-target placeholder mutation, and content-stability checks; added a shortened digest column to generated semantic reports and updated the schemas/docs/plan.
- 19:12-19:14 UTC: The first focused REWRITE build compiled the feature but failed its test because an image revision changed before report queries pinned the old model; moved the mutation check after the report generation.
- 19:14-19:15 UTC: Focused REWRITE then passed. A full REWRITE updated every affected static-image report; its Mermaid validation also passed.
- 19:15-19:17 UTC: A full VERIFY exposed golden report epoch changes caused by running the same-image revision probe on the report fixture. Moved that probe to an independent Global DFG service instance.
- 19:17-19:19 UTC: A second VERIFY still saw baselines generated with the prior revision sequence; full REWRITE restored deterministic report epochs for the isolated probe.
- 19:19-19:21 UTC: Final full VERIFY passed after the report rewrite. Reviewed the generated digest column, schema downgrade helpers, diff, and file status.

#### Implementation Details
- Added optional `image_content_id` to [`SemanticMachineDataReadFact`](../core/contracts/class_recovery.cppm). It identifies the exact checked image-read result without retaining raw bytes in the compact model.
- Added a bounded-memory canonical digest helper in [`class_recovery_service.cppm`](../services/class-recovery/src/class_recovery_service.cppm). It hashes the address space/range, read coverage, chunk offsets and exact bytes, read-only/executable flags, per-chunk byte order, and a canonical sorted set of relocation expressions including place, width, formula, target, and addend. Process-local image revision counters are excluded.
- The digest is carried from static-dispatch image evaluation into the deduplicated semantic read fact. When any read has a digest, a versioned image-read-content section contributes those per-read digests to semantic model identity. Older snapshots with no such provenance retain their legacy identity inputs; changing bytes underneath an unchanged relocation changes the new model identity.
- [`semantic_snapshot_codec.cppm`](../services/class-recovery/src/semantic_snapshot_codec.cppm) now writes schema v17, persists optional per-read identities, validates the digest envelope, requires identities for resolved v17 reads, and still decodes schemas v2-v16 without inventing unavailable provenance.
- Extended the relocation-backed virtual-dispatch test to prove exact round-trip, malformed digest rejection, schema-v16 migration, unchanged model identity across independent image revision counters when evidence is identical, and changed model/read identity when only relocation placeholder bytes change while the resolved method stays the same. The identity probes use a separate Global DFG instance so they cannot perturb the report fixture's epochs.
- Added abbreviated SHA-256 labels to the semantic reports' image-read table and regenerated checked-in Global DFG and semantic-model reports. Updated Class Recovery READMEs and P1 tracking to distinguish this successful static-read evidence from the still-missing whole-image/module/source manifest.

#### Problems and Resolutions
- The first focused REWRITE run failed after compilation because the test mutated the live image before rendering the original model's report. The report generator performs revision-pinned Global DFG queries, so those queries correctly rejected the now-stale model. The revision check was moved after the original report, then image-identity probes were isolated in a second service instance to avoid changing report fixture epochs at all.
- The first full VERIFY after adding a second image revision reported baseline differences in later reports. The model/test behavior passed, but the additional mutation shifted the fixture's target and machine-image epochs. Isolating the mutation fixed the cause; a full REWRITE regenerated the final deterministic epoch values, and the last VERIFY passed.
- Switching snapshot mode between REWRITE and VERIFY caused CMake to reconfigure and recompile the C++ module dependency chain. All vcpkg packages were already installed; no package downloads occurred.
- `git diff --check` reports no whitespace errors; Git emits only its normal LF-to-CRLF working-copy notices.

#### Validation
- Failed focused REWRITE: ` .\build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryStaticDispatchIntegration.DiscoversAndRetractsRelocationBackedVirtualTargets` — about 117.4 s total; compilation passed, then the focused GoogleTest failed because live image revision changes preceded report generation. Mermaid validation passed.
- Passed focused REWRITE after fixing test ordering: same command — about 53.4 s total; CTest 2/2 passed (focused GoogleTest and Mermaid validation; 11.51 s CTest time).
- Passed full Class Recovery REWRITE: ` .\build.bat class_recovery --test --snapshot-mode=rewrite` — about 26.6 s; CTest 2/2 passed in 24.24 s and regenerated the first set of affected reports.
- Failed full VERIFY before isolating the same-image probe: ` .\build.bat class_recovery --test --snapshot-mode=verify` — about 91.3 s; 72/73 GoogleTests passed, while the static-dispatch case reported stale golden epochs after the additional image publications. Mermaid validation passed.
- Failed full VERIFY after isolating the probe but before refreshing its now-stale epoch baselines: same VERIFY command — about 68.2 s; feature tests other than the report comparisons passed, and the changed report manifests confirmed only the prior epoch sequence differed. Mermaid validation passed.
- Passed full Class Recovery REWRITE after isolating the probe: ` .\build.bat class_recovery --test --snapshot-mode=rewrite` — about 117.5 s including CMake reconfigure and the module dependency rebuild; CTest 2/2 passed in 29.17 s.
- Passed final full Class Recovery VERIFY: ` .\build.bat class_recovery --test --snapshot-mode=verify` — about 85.3 s including CMake reconfigure and module rebuild; all 73 GoogleTests passed, CTest 2/2 passed (`class_recovery_tests` 8.90 s, Mermaid validation 12.58 s).
- `git diff --check` passed in about 0.35 s. No full-project or Global DFG suite was run because changes are limited to the Class Recovery read fact, codec, tests/reports, and documentation. No formatter or static-analysis tool was run.

#### Performance and Process Reflection
- Wall-clock duration was about 17m22s (19:04:27-19:21:49 UTC). Approximate phase breakdown: 3m20s investigation and contract review, 4m10s editing/tests/docs, 9m20s waiting for seven wrapper test/build commands, and 32s final diff/report review. Phase estimates are approximate and sum to the recorded elapsed time within rounding.
- Seven wrapper invocations ran: two focused runs and five full-suite runs. The first focused run found an ordering error; the next focused run passed. Two full VERIFY runs found stale report snapshots, and a full REWRITE followed by a final VERIFY closed that issue. The full test executable ran five times: two full REWRITE passes, two VERIFY runs with report-snapshot mismatches, and one final VERIFY pass with all 73 tests; the focused executable ran twice through CTest. Mermaid validation ran seven times with each wrapper and passed every time.
- Snapshot-mode transitions dominated build time because each reconfigured CMake and invalidated the C++ module dependency chain. The initial test ordering error and two snapshot mismatches cost about 4m30s of avoidable command time in aggregate. Reusing the same pinned Global DFG instance for a content-provenance probe was unnecessary; an isolated service is the appropriate fixture boundary for revision-independence tests.
- No dependencies were installed, no agents or parallel worktrees were used, and there were no merge conflicts, rebases, blocked files, or duplicated implementation work. A faster workflow would isolate mutation probes before the first report-generation run, then perform one deliberate REWRITE and one final VERIFY.

#### Final Outcome
- Completed the per-read static-image content-identity slice and verified it in schema-v17 snapshots and generated reports. Tests prove digest round-trip and format validation, legacy v16 migration without fabricated IDs, stability across identical data revisions, and identity changes when the returned bytes change even though relocation semantics keep the target constant.
- The full Class Recovery suite and Mermaid report validation pass in VERIFY mode. The P1 gate remains open: per-read digests do not constitute a complete ProgramImageId or whole-image data manifest; module/image-relative function anchors, architecture/module mapping, explicit operation/value/PHI/edge/global-storage anchors, collision-verification material, inspectable ABI/effect profile facts, full source/data/rule manifests, process-boundary determinism, and relocated-image remapping remain unfinished. Overall Program Semantic Model work is still incomplete.

### Milestone start 2026-10-17 19:23 UTC - inspectable per-function machine profiles

#### Task Statement
Continue P1 by retaining the exact ABI calling-convention profile, machine effect profile, and memory byte order associated with each indexed function as independently inspectable semantic-model input facts. Serialize and validate those facts in the portable snapshot, include them in semantic identity through the already profile-sensitive function content identity, and test exact round-trip, legacy migration, and deterministic ordering. This slice must not invent architecture or module mappings that Global DFG did not supply.

#### Execution Timeline
- 2026-10-17 19:23:32 UTC: Began after checkpoint `e49b00f6`; reviewed the remaining P1 acceptance gate, the Global DFG local-graph profile contract, semantic function manifests, and snapshot schema.
- 19:24-19:29 UTC: Added typed per-function profile fields, profile-bound semantic identity, schema-v18 encode/decode and validation, legacy-v17 migration coverage, and the first profile round-trip test.
- 19:29-19:32 UTC: The first focused build failed because the snapshot codec used machine-effect types without directly importing the Global DFG contract. A retry continued beyond the command's first output window; launching a second build before preserving that session ID caused an IFC output-file conflict. Waited for both processes to exit, added the explicit import, and reran the focused build successfully.
- 19:32-19:35 UTC: Added a bounded profile count to the build span and lifecycle log, added report rendering of exact captured profile rows, and documented schema-v18 behavior.
- 19:35-19:38 UTC: The first full REWRITE passed compilation and Mermaid validation but failed two tests containing stale hard-coded schema-v17 assertions. Updated those expectations to schema 18 and confirmed both failures were limited to those assertions.
- 19:38-19:39 UTC: Full Class Recovery REWRITE passed all 74 GoogleTests and Mermaid validation, updating the affected semantic and raw-graph Markdown baselines.
- 19:39-19:40 UTC: Full Class Recovery VERIFY passed all 74 GoogleTests and Mermaid validation. Reviewed representative machine-profile tables and `git diff --check`.

#### Implementation Details
- Extended [`SemanticFunctionManifest`](../core/contracts/class_recovery.cppm) with optional exact ABI calling-convention slots, machine call-effect and narrow-register-write rules, and known memory byte order. The builder copies these value-only facts from each pinned graph, so clients can inspect assumptions after graph bodies are released.
- Added a versioned function-machine-profile section to the semantic model identity. Its length-framed values cover ABI slots and stack rules, effect ranges and write modes, and byte order, so profile manifest changes cannot keep an old model ID even though the function content digest already qualified the source graph.
- Bumped the snapshot writer to schema v18 in [`semantic_snapshot_codec.cppm`](../services/class-recovery/src/semantic_snapshot_codec.cppm). The codec encodes/decodes exact storage ranges and both profile types, validates ABI profiles and bounded storage/write-rule shapes, and preserves absent fields when reading v2-v17 snapshots rather than fabricating profile facts.
- Added [`PersistsInspectableFunctionMachineProfiles`](../services/class-recovery/tests/class_recovery_tests.cppm), covering ABI slot/return facts, preserved and volatile ranges, stack-pointer and return-address rules, a partial-register write rule, byte order, snapshot round-trip, malformed profile identity rejection, and schema-v17 migration as unknown. Existing ABI/effect identity tests continue to prove profile changes invalidate durable source identity.
- Added a “Captured per-function machine profiles” table to semantic reports with exact storage offsets/sizes, ABI argument and return slots, stack layout, preserved/volatile ranges, register write rules, and byte order. Updated 50 affected semantic report baselines and matching raw Global DFG model-ID references. Added `class_recovery.machine_profile_function_count` to the build span and lifecycle log.
- Updated service/test READMEs and split P1 progress in [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md): inspectable per-function facts are complete; architecture/module mapping and full source/image identities remain open.

#### Problems and Resolutions
- The snapshot codec initially failed compilation because imports are not transitive across C++ modules; adding `import recode.core.contracts.global_dfg;` resolved the missing profile type declarations.
- A tool invocation returned while its build child still ran. Since its session ID was not captured, a second build raced the first and MSVC failed to write the same IFC output. Both processes were allowed to exit before retrying; subsequent builds captured and resumed session IDs correctly. This was a tooling/process issue, not a source defect.
- The first full REWRITE found two tests that asserted the previous current schema literal. Both assertions were advanced to schema 18; the next REWRITE and final VERIFY passed.

#### Validation
- Failed focused compile: ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoverySnapshotTest.PersistsInspectableFunctionMachineProfiles:ClassRecoveryIdentityTest.CallingConventionChangeInvalidatesFunctionContentIdentity:ClassRecoveryIdentityTest.MachineEffectProfileChangeInvalidatesFunctionContentIdentity` — first invocation about 19.1 s; missing direct Global DFG module import.
- Failed concurrent focused retry of the same command — about 14.5 s; MSVC C3474 reported an IFC output-file collision while the prior child process was still active. A bounded `Wait-Process` check completed after the original build process exited.
- Passed focused wrapper command after the import fix — about 14.5 s; CTest 2/2 passed, including all three selected GoogleTests and Mermaid validation. The direct executable command with the same filter passed 3/3 tests in about 0.52 s.
- Passed focused wrapper command after telemetry/report additions — about 71 s including C++ module rebuild; CTest 2/2 passed in 8.14 s.
- Failed first full REWRITE: ` .\build.bat class_recovery --test --snapshot-mode=rewrite` — about 2m02s; 72/74 GoogleTests passed and Mermaid validation passed. The two failures were stale schema-v17 assertions in the external-lifetime and mega-integration tests.
- Directly reproduced those two failures with ` .\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryDispatchIntegration.AppliesExternalLifetimeEffectContracts:ProgramSemanticModelMegaIntegration.RecoversComposedObjectEvidenceAcrossWholeProgramRoutes` — 2/2 failed only on the old schema string, in about 0.23 s.
- Passed full REWRITE after the schema assertion updates — about 1m48s; all 74 GoogleTests and Mermaid validation passed (CTest 2/2 in 20.41 s). This rewrote the affected reports.
- Passed final full VERIFY: ` .\build.bat class_recovery --test --snapshot-mode=verify` — about 48 s including CMake reconfiguration/module rebuild; all 74 GoogleTests and Mermaid validation passed (CTest 2/2 in 19.42 s).
- `git diff --check` passed in about 0.6 s. No project-wide build, Global DFG-only suite, formatter, or static analysis was run; the changed owning Class Recovery suite and its Markdown/Mermaid validation are the relevant focused gate.

#### Performance and Process Reflection
- Wall-clock duration was about 17m08s (19:23:32-19:40:40 UTC). Approximate effort split: 3m10s contract/codec investigation, 6m20s editing implementation/tests/docs/reports, 7m10s waiting for builds/tests, and 28s final diff/report review. Phase estimates are approximate and sum to the measured elapsed time within rounding.
- Ran eight `build.bat` invocations: four early focused attempts (compile failure, in-flight retry, IFC-collision retry, then successful rerun), one focused wrapper after telemetry/report changes, the initial REWRITE with stale assertions, the passing REWRITE, and final VERIFY. Ran two direct GoogleTest executable invocations (one passing 3-case check and one reproducing the two stale schema assertions). The full test executable ran three times: first REWRITE with two literal-version failures, successful REWRITE, and final VERIFY. Mermaid validation ran on each wrapper invocation that reached CTest; it passed every time.
- Snapshot-mode changes caused CMake to reconfigure and rebuild the module dependency chain twice. All vcpkg dependencies were already installed. The missed session ID produced one avoidable concurrent-build retry; no further long command was started without retaining its session ID. No agents, separate worktrees, rebases, source conflicts, or duplicated edits occurred.
- A faster equivalent workflow would have checked every literal schema assertion before the first full REWRITE and retained the build session ID from the first invocation. Keeping snapshot mode stable during code iteration and doing one planned REWRITE followed by one VERIFY remains the most efficient snapshot workflow.

#### Final Outcome
- Completed the P1 per-function machine-profile slice: function manifests and schema-v18 snapshots now retain and validate exact ABI slots, machine effect rules, and known byte order; model identity binds those facts; reports expose them; and build telemetry counts affected functions. Schema-v17 migration preserves unavailable profiles as absent/unknown.
- All 74 focused Class Recovery tests and Markdown/Mermaid validation pass in both REWRITE and final VERIFY modes. The profile table and golden output are present in the report directories.
- This milestone does not complete the overall Program Semantic Model goal or the P1 gate. Architecture/module mapping, whole-image identity and relocated-image remapping, durable operation/value/PHI/edge/global-storage anchors, collision-verification material, full source/data/rule manifest, and true process-boundary determinism remain open.

### Milestone start 2026-10-17 19:42 UTC - explicit module mappings and relative function anchors

#### Task Statement
After saving the per-function machine-profile work at commit `6f3bdff6`, continue the active Program Semantic Model implementation by adding a provider-supplied source manifest for target architecture and loaded module mappings. Use a mapped function's module identity and RVA in its stable function anchor, retain the resolved module/RVA as inspectable function facts, include stable source identities (but not process-specific load bases) in model identity, persist these facts in a new snapshot schema, preserve old-schema compatibility, and test relocation of module bases plus invalid mappings. The change must not claim operation/value handles are relocation-stable while their content digest still contains absolute code addresses.

#### Execution Timeline
- 2026-10-17 19:42 UTC: Verified that `6f3bdff6` is HEAD and the worktree is clean; began reviewing the P1 identity requirements and current FunctionKey/content digest contracts.
- 19:43-19:49 UTC: Inspected the PSM and Global DFG identity surfaces. Global DFG exposes function keys, code bodies, per-function profiles, and image reads, but no module map; chose an explicit optional source-manifest parameter rather than guessing modules from names or instructions.
- 19:49-20:15 UTC: Added typed architecture/image/module source facts, canonical address-range validation, module-relative function anchors, per-function module/RVA facts, source-sensitive function content IDs, schema-v19 serialization/migration, report rendering, and telemetry counters. Added relocation, architecture, image-set, invalid-range, snapshot, and report assertions.
- 20:15-20:25 UTC: A focused wrapper build waited about 165 seconds during CMake/vcpkg reconfiguration for a global vcpkg lock held by a separate build under another worktree, then compiled successfully. The selected two tests and Mermaid validation passed.
- 20:25-20:31 UTC: The first full VERIFY found two stale schema-v18 string expectations in the external-lifetime and mega-integration tests; 74 of 76 GoogleTests passed and Mermaid validation passed. Updated those expectations and added schema-v18 downgrade coverage.
- 20:31-20:45 UTC: The next full VERIFY passed all 76 tests and Mermaid validation. Added aggregate source-mapping span/log counters and tightened the relocation fixture to verify source-manifest order canonicalization and function-RVA consistency.
- 20:46 UTC: One wrapper launch was interrupted by user steering after 18.9 seconds. Checked the active-process table and found no remaining process for this worktree before continuing.
- 20:47-20:52 UTC: Re-ran the complete Class Recovery VERIFY after the final edits; all 76 GoogleTests and Mermaid validation passed. `git diff --check` passed.

#### Implementation Details
- Added `SemanticProgramSourceManifest` and `SemanticModuleImageMapping` to the Core PSM contract. Providers can supply target architecture, a complete image-set content ID, and loaded module instance/content IDs with address-space-qualified base and size. The service sorts those mappings and rejects empty/oversized identities, duplicate module identities, overflowing ranges, and overlaps before graph discovery.
- Added an optional source-manifest parameter to `IClassRecoveryService::build`. A mapped function now receives a v2 anchor derived from architecture, module instance/content identity, RVA, address space, and the function entity as alias discriminator. The function manifest exposes its module identity and relative entry. With no mapping, the pre-existing absolute-address anchor is preserved.
- Function content identity now incorporates known architecture and mapped-module identity. The digest still contains absolute Low P-code addresses, so relocated nodes and whole model IDs are deliberately not claimed to be stable across a base relocation. Whole-image-set IDs participate in model identity but do not invalidate local function content IDs by themselves.
- Bumped the semantic snapshot writer to schema v19. It serializes the provider manifest and each function's resolved module/RVA, validates canonical non-overlapping ranges and per-function mapping agreement, and reads schemas v2-v18 with missing source metadata left absent. Added a schema-v19-to-v18 test downgrade and retained the existing v17/v16/v15/... migration chain.
- Semantic reports now show provider-supplied architecture/image-set IDs, each module's content ID/current base/range, and mapped function RVAs. Build spans and the required lifecycle log expose mapping and mapped-function counts without emitting high-cardinality IDs.
- Updated service and test READMEs plus the P1 design checklist. Module-relative function identity is marked implemented; complete operation/value/PHI/edge/global-storage anchors, body mapping, source/image content derivation, and relocation-remapped node handles remain explicit open requirements.

#### Problems and Resolutions
- The first full schema-v19 VERIFY failed two tests that still expected schema v18. Updating both expectations fixed the source-version assertions; the full suite then passed. This was a test migration omission, not a runtime regression.
- The initial CMake regeneration waited for another worktree's vcpkg lock for about 165 seconds. It proceeded once the lock became available; no process was killed and no concurrent IFC output conflict occurred.
- A wrapper command was interrupted before producing build output. Process inspection confirmed it had no surviving worker; the work was revalidated with subsequent focused and full VERIFY runs.

#### Validation
- Passed initial focused wrapper command: ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryIdentityTest.ModuleRelativeFunctionAnchorSurvivesLoadBaseRelocation:ClassRecoveryIdentityTest.RejectsOverlappingAndOverflowingModuleImageMappings`. It compiled the service and tests, passed 2 selected GoogleTests, and passed Mermaid validation; the wrapper took about 4m33s, including the external vcpkg lock wait and reconfiguration.
- Passed focused rerun after report/telemetry assertions: same wrapper command, 2 selected GoogleTests and Mermaid validation passed; about 58s total.
- Failed first complete VERIFY: ` .\build.bat class_recovery --test --snapshot-mode=verify` took about 22s; 74/76 GoogleTests passed. The two failures were old literal expectations for schema 18. Mermaid validation passed.
- Passed complete VERIFY after those fixes: same full wrapper command; all 76 GoogleTests passed and Mermaid validation passed, about 96s total.
- Passed final complete VERIFY after the final telemetry, canonical-order, schema-v18 migration, malformed-range, and RVA-consistency checks: same full wrapper command; all 76 GoogleTests and Mermaid validation passed, about 96s total.
- Passed `git diff --check` in about 0.6s. No full-project build, Global DFG-only suite, formatter, or static analysis ran: this slice changes the Class Recovery contract/service/codec and its owner test suite, and the full owning suite plus all semantic report Mermaid checks were run.

#### Performance and Process Reflection
- Wall-clock duration was about 70 minutes (19:42-20:52 UTC). Approximate active-time split: 14 minutes reading contracts and the P1 design gate, 47 minutes implementing/reviewing code, tests, docs, and this report, 9 minutes waiting for builds/validation, with the vcpkg lock accounting for roughly 2m45s within the first build wait. The phase split is estimated from command timestamps and milestone activity.
- Ran five build-wrapper invocations: two focused checks, one full VERIFY with the two stale-schema assertion failures, and two full VERIFY passes. Focused checks selected only the new identity cases, but their CTest wrapper also ran Mermaid validation; the two final broad checks were retained because the snapshot schema migration affects existing integration tests and all stored reports.
- Full test-executable durations were about 9s on the failed run and 8-10s on each passing run; Mermaid validation took 11-51s depending on the run. The first CMake/vcpkg regeneration took about 165s after the shared lock was released. One user-interrupted command was not counted as a completed validation run; its process state was checked before restarting.
- The parallel build in another worktree delayed only vcpkg configuration. There were no shared-source edits, merge/rebase issues, duplicated work, or IFC collisions in this milestone. No tests or builds were run repeatedly after the final successful verification.
- Faster iteration would configure the preserved build before the shared vcpkg lock is busy, and use the same focused test filter until contract/codec changes are settled, then run one full VERIFY. We still needed full verification because older snapshot migration tests and saved Mermaid reports are part of this change's compatibility surface.

#### Final Outcome
- Completed this milestone: schema-v19 source manifests, validated provider module mappings, inspectable function RVAs, module-relative function anchors, target-aware function content IDs, report visibility, and telemetry counters are implemented and verified. Old snapshots without these inputs retain unknown/absent source facts.
- Validation evidence: all 76 Class Recovery GoogleTests pass in final VERIFY, Mermaid report validation passes, and `git diff --check` passes.
- The overall PSM objective and P1 gate remain active. Function content IDs still contain absolute addresses; full relocated node remapping, the rest of the durable anchor hierarchy, collision-verification material, source-body/image-data identities, process-boundary determinism, and later PSM phases remain unfinished.

### Milestone start 2026-10-17 20:52 UTC - durable node and edge anchor hierarchy

#### Task Statement
Continue after checkpoint `9e2586f7` by implementing the next P1 identity layer from the design: durable canonical identities for Low P-code operations, SSA values (including cyclic PHIs and sparse entries), CFG edges, and global storage. Persist compact identity records with enough canonical verification material to reject anchor collisions, map those anchors back to the current graph-local IDs, and test determinism across graph installation order, snapshot reload, and address relocation where the source mapping permits it. Preserve content-generation checks so a changed function body cannot silently reuse stale references. This milestone is not allowed to claim full process-boundary or relocated-node stability until its metamorphic tests demonstrate it.

#### Execution Timeline
- 2026-10-17 20:52 UTC: Confirmed checkpoint commit `9e2586f7` and a clean worktree; began mapping the design's required node/edge anchors to current Global DFG fields.
- 2026-10-17 20:56-21:16 UTC: Implemented durable operation/value, CFG-edge, and static global-range identities, schema-v20 persistence, relocation normalization, query postings, and validation tests. Updated the rules-v15 reports after the service output changed.
- 2026-10-17 21:16-21:24 UTC: Ran focused relocation/migration and global-range tests, then full Class Recovery REWRITE and VERIFY; reviewed the final contract/codec/service diffs and found one stale README function-fingerprint version reference.
- 2026-10-17 21:25 UTC: Corrected the README version reference, recorded the milestone results, and prepared a savepoint commit before continuing the P1 identity/manifest work.

#### Implementation Details
- Added `SemanticIdentityStability`, durable node anchors, CFG-edge identities, static global-storage identities, and stable-reference contracts to [`core/contracts/class_recovery.cppm`](../core/contracts/class_recovery.cppm). The directory rows retain compact canonical descriptors and make the stability tier explicit: canonical, absolute-address fallback, or graph-local fallback.
- Added per-function alpha-renaming of `unique` storage for Low P-code operation/value identity and guard presentation. Operation descriptors use relative instruction coordinates, P-code ordinal, and canonical operation content; value descriptors distinguish definitions, entry storage, constants, PHI joins, and explicit local fallbacks without recursively hashing cyclic PHI inputs.
- Added function-content identity normalization for mapped direct-address memory accesses and role-qualified address constants. Only P-code roles that explicitly encode addresses are converted to module-relative coordinates, preserving equal-bit scalar constants as scalar values.
- Added CFG-edge descriptors that distinguish parallel routes and retain collision-verifiable canonical material. Added static global-range identities for direct constant-address memory accesses, deduplicated by address-space-qualified canonical range and mapped module/RVA where available.
- Added stable lookup postings for node, edge, and storage directories. Local IDs remain efficient within a generation; durable references resolve through stable anchors and still validate the owning function content generation.
- Extended snapshot schema to v20 with compact persisted identity directories and validation that reconstructs each digest from its owner manifest plus descriptor. The decoder continues to accept prior schema versions and rejects malformed enum states, duplicate/colliding identities, invalid ranges, and tampered descriptors.
- Kept derived identity directories and function-anchor verification material out of semantic `model_id` calculation, preserving fact identity across legacy snapshot migration. Added an explicit `absolute_fallback` stability value rather than presenting an unmapped absolute address as relocation-stable.
- Added relocation and snapshot tests for operation/value/edge anchors and a dedicated mapped global-storage relocation test. Updated stress expectations, integration test helpers, service/test documentation, the P1 checklist, and affected rules-v15 Markdown baselines.
- Updated [`services/class-recovery/README.md`](../services/class-recovery/README.md) to describe the actual function-content fingerprint v3 format and current schema-v20 support.

#### Problems and Resolutions
- Initial codec compilation failed because the module did not directly import the digest helper; added the explicit import.
- A follow-up compilation found a stale call to the old function-anchor signature; the graph-local traversal key now uses the legacy unmapped anchor material directly.
- Another focused compile found that the canonical source manifest was not threaded into static-dispatch evaluation; added it to the evaluator contract and all call sites.
- The first relocation checks found address constants, unique-space guard text, and direct static LOAD/STORE ranges still leaked absolute addresses into identities. Normalized only those address-bearing roles and alpha-renamed temporary storage. Scalar constants remain unchanged.
- An initial test then found the auxiliary stable-identity directories had been included in semantic model hashing. Removed those derived directories from `model_id` so schema migration and relocation do not change semantic identity solely because lookup indexes were added.
- Golden report diffs were expected after the rule-set version advanced to v15 and stable guard text was normalized; the reports were regenerated in REWRITE and then independently checked in VERIFY.
- Final documentation review found the service README still called function fingerprints v2 even though the implementation emits v3; corrected before commit.

#### Validation
- Failed compile, ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryIdentityTest.ModuleRelativeFunctionAnchorSurvivesLoadBaseRelocation:ClassRecoverySnapshotTest.PersistsAndValidatesBuildPolicyManifest`: about 18.4 s; missing direct digest-helper import. Fixed and rebuilt.
- Failed compile, same focused wrapper after the import fix: about 27.2 s; stale `make_function_anchor` call. Fixed graph-local traversal-key construction.
- Failed focused compile: about 7.5 s; static-dispatch evaluator lacked the canonical source-manifest parameter. Threaded the manifest through the evaluator and its call sites.
- Passed focused relocation plus policy migration wrapper: ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryIdentityTest.ModuleRelativeFunctionAnchorSurvivesLoadBaseRelocation:ClassRecoverySnapshotTest.PersistsAndValidatesBuildPolicyManifest`; both CTest targets passed, including Mermaid validation (about 80 s total).
- Passed focused mapped-global and relocation wrapper: ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryIdentityTest.MappedGlobalStorageAnchorsSurviveImageRelocation:ClassRecoveryIdentityTest.ModuleRelativeFunctionAnchorSurvivesLoadBaseRelocation`; both CTest targets passed (about 70 s total; CTest about 8.60 s).
- Passed full snapshot rewrite: ` .\build.bat class_recovery --test --snapshot-mode=rewrite`; Class Recovery tests and Mermaid validation passed (about 69 s total; CTest about 16.34 s).
- Passed full snapshot verification: ` .\build.bat class_recovery --test --snapshot-mode=verify`; Class Recovery tests and Mermaid validation passed (about 89 s total; CTest about 18.79 s).
- Passed `git diff --check`; Git emitted only the repository's existing LF-to-CRLF working-copy notices. The README correction is text-only and does not change test behavior.
- No full-project build, unrelated service suites, formatter, or static analysis was run. Validation stayed on the owning Class Recovery target and all of its report/Mermaid checks.

#### Performance and Process Reflection
- Wall-clock time for this continuation was about 34 minutes from the milestone start (20:52 UTC) to final review (21:26 UTC). Approximate effort split: 6 minutes design/contract inspection, 16 minutes implementation and test/debug fixes, 9 minutes build/test waits, and 3 minutes report/diff review. Build timings are measured; the activity split is estimated from command boundaries.
- Ran seven wrapper builds: three compile failures (about 18.4 s, 27.2 s, and 7.5 s), two focused passing checks (about 80 s and 70 s), one full REWRITE (about 69 s), and one full VERIFY (about 89 s). The final broad pass was appropriate because snapshot schema migration and report baselines changed across the owning suite.
- Four validations reached CTest; each also exercised Mermaid report parsing. The full test executable and Mermaid validator passed on both REWRITE and VERIFY. Snapshot-mode switching caused rebuild/reconfiguration time; no unrelated full-project checks were repeated.
- No parallel-agent, worktree, rebase, or source-edit conflicts occurred. A faster iteration would have checked all signature call sites before the first build and run the focused compile immediately after threading source-manifest parameters, but the final full rewrite/verify pair was needed to validate all persisted reports.

#### Final Outcome
- Completed this milestone: content-addressed operation/value, CFG-edge, and static global-range identity directories are persisted in schema v20, validated on reload, indexed for lookup, and tested across mapped relocation, snapshot round-trip, and malformed identity data. Current Class Recovery GoogleTests and Mermaid report validation pass in both REWRITE and final VERIFY.
- This savepoint does not complete P1: the complete source/body/image/data/profile/rule manifest, image-set identity derivation beyond provider IDs, deterministic seed scan/fallback coverage, and fully durable process-independent references for all unmapped sources remain open. Later solver and scaling milestones also remain.

### Milestone start 2026-10-17 21:28 UTC - source body provenance and mapping

#### Task Statement
Continue the active PSM implementation after savepoint `f194184f`. Advance P1 reproducibility by retaining a compact source-body manifest for each Global DFG function: exact decoded instruction-byte coverage, a digest for fully observed body bytes, and address ranges that can be mapped to module RVAs by Class Recovery. Persist the facts in a new snapshot schema, preserve compatibility for older snapshots, include the observed body identity in model provenance, and test missing-byte behavior, body mutation, relocation, and snapshot validation. The overall source/image/data manifest will remain open until whole mapped image data identities and the remaining rule/source facts are addressed.

#### Execution Timeline
- 2026-10-17 21:28 UTC: Confirmed savepoint commit `f194184f`, a clean worktree, and that the active PSM goal remains open. Reviewed the next unchecked P1 source/body/image/data identity gate and traced how Global DFG discards decoded instruction bytes after graph construction.
- 21:28-21:44 UTC (approximate): Added digest-only instruction and exact-range manifests to Global DFG schema v7; computed per-instruction, contiguous-range, complete-body and partial-coverage identities before releasing decoded inputs. Added Class Recovery schema-v21 rows, module-RVA mapping with explicit absolute fallback, model identity v13, report output, telemetry, and body mutation/coverage/mapping/snapshot tests.
- 21:44-21:50 UTC (approximate): The first focused body-byte assertion expected two observed bytes but correctly counted three because the second instruction also had an encoding. Corrected the expected coverage, after which the Global DFG focused body test and full 171-test suite passed; the focused Class Recovery mapping test also passed.
- 21:50-21:55 UTC (approximate): Full Class Recovery REWRITE exposed stale schema-v20 test expectations and a real persistence defect: portable Global DFG snapshots omitted decoder architecture, masks and raw bytes, so reload recomputed an all-missing body manifest. The full suite had 13 failures, including snapshot content/model identity drift and affected PHI references.
- 21:55-22:03 UTC (approximate): Added digest-only source-body manifests to Global DFG portable snapshot schema v5, attached the published graph manifest during save, validated restored ranges against Low P-code layout, and restored the manifest only after portable decoding has removed raw instruction bytes. Updated current Class Recovery schema assertions to v21 and kept schema-v10 model identity at v12 because those legacy snapshots do not contain body provenance.
- 22:03-22:05 UTC: The first focused schema-v5 build exceeded its 300-second wrapper timeout during CMake regeneration and module compilation; it reached the test target without reporting a compiler error. The incremental retry completed in 7.6 seconds and passed `GlobalDfgSnapshot.PreservesDigestOnlySourceBodyManifest`.
- 22:05-22:07 UTC: Full Global DFG VERIFY found one stale schema-v4 downgrade fixture (170/171 tests passed). Updated it to derive schema v1 from schema v5 and remove the new body-manifest property. The focused legacy test then passed.
- 22:07-22:09 UTC: Full Global DFG VERIFY passed all 171 GoogleTests. Focused Class Recovery body-provenance round-trip and Mermaid validation passed after rebuilding dependent module tests.
- 22:09-22:11 UTC: Full Class Recovery REWRITE passed 77/78 GoogleTests; the remaining migration assertion incorrectly required a v12 model ID to equal the provenance-aware v13 model ID. Changed it to require the legacy v12 identity while comparing function, occurrence, value-group, domain, object, field, memory-state, relation and type-evidence row counts.
- 22:11-22:12 UTC: The focused migration test passed. Full Class Recovery REWRITE and then full VERIFY each passed all 78 GoogleTests and Mermaid report validation. This regenerated and independently verified the reviewed Markdown baselines.
- 22:12-22:13 UTC: Added explicit malformed-manifest rejection assertions for both Global DFG snapshot decode and encode. The focused schema-v5 test and full 171-test Global DFG suite passed again.
- 22:14 UTC: Committed the completed source-body provenance milestone as `c95a628b` (`Persist digest-only source body provenance`).

#### Implementation Details
- Added `GlobalDfgSourceBodyRange` and `GlobalDfgSourceBodyManifest` contracts. The builder hashes decoder architecture/mask, instruction address relative to the function entry when possible, declared length, observed bytes and explicit missing/partial markers. It retains complete range digests and a complete-body digest only when every in-scope instruction has exact byte coverage; raw encodings are not copied into graph provenance.
- Added digest-only persistence in Global DFG portable snapshot schema v5. Snapshot encoding rejects malformed digest/range metadata, schema v1-v4 remain readable, and schema-v5 decode requires the source-body field. Save attaches the already-published graph manifest to its matching input. Reload validates instruction count, address space, exact range starts and widths against the restored Low P-code before using the manifest when no raw instruction bytes are present.
- Added `SemanticFunctionManifest` body coverage fields and exact source-range rows. Class Recovery maps each range to a provider module RVA only when the complete range fits its mapped image; otherwise it retains an absolute address with explicit unstable identity. The new source facts participate in function/model content identity, advancing current model IDs to v13 and snapshots to schema v21. Older snapshots keep the historical identity algorithm when the body manifest is absent.
- Updated the P1 checklist: source-body digests, coverage and mapped ranges are complete for this gate; whole-image and source-data content identities remain unchecked. Updated Global DFG and Class Recovery READMEs and regenerated the semantic Markdown reports so coverage, completeness and mapped/unmapped ranges are visible without raw bytes.
- Added tests for complete/partial/missing encodings, same Low P-code with changed source bytes, function relocation, schema-v5 digest-only round-trip, malformed manifests, schema-v1 compatibility, and legacy PSM identity migration.

#### Problems and Resolutions
- The first byte-coverage expectation omitted the second instruction's one-byte encoding. The observed count was correct; the fixture assertion was corrected to include all supplied bytes.
- Portable graph snapshots intentionally discard decoded instruction bytes, architecture and masks. Recomputing a manifest after reload therefore changed content IDs and broke semantic references. Schema v5 now persists only validated digest/count/range facts and restores them only for byte-less portable inputs; raw provider inputs still recompute the manifest.
- The initial full Class Recovery REWRITE failed 13 tests. Most were stale schema-v20 literals; the substantive failures were the provenance loss across Global DFG reload. Updating schema expectations and preserving the digest-only manifest fixed those cases. The schema-v10 migration expectation remains v12 because those old snapshots have no source-body fields.
- A later full Class Recovery run had one failed assertion that equated a legacy v12 identity with the current v13 identity. Both versions describe the same semantic rows, but v13 also commits to source-body provenance. The test now checks the expected legacy identity version and unchanged semantic row inventories rather than asserting equality of unlike content-ID algorithms.
- The first schema-v5 focused build hit the bounded 300-second wrapper timeout while CMake and module compilation were running. The build had reached test dependency compilation without a compiler diagnostic; the incremental rerun completed successfully. One attempted plain `build.bat` invocation was not found because PowerShell requires `.uild.bat`; the corrected invocation ran normally.
- `git diff --check` returned success but Git printed the repository's LF-to-CRLF working-copy notices. These are line-ending normalization notices, not whitespace errors.

#### Validation
- The first focused `GlobalDfgLocalGraph.CapturesSourceBodyContentAndCoverage` assertion failed because the fixture's second instruction also contributed one encoded byte; that diagnostic led to correcting the expected observed-byte total. The first command's wrapper duration was not retained after the continuation boundary; the focused GoogleTest itself runs in single-digit milliseconds. The corrected focused test passed, followed by a full Global DFG VERIFY with all 171 tests passing (about 7.5 seconds).
- Passed focused ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryIdentityTest.CapturesMappedSourceBodyBytesAndCoverage` before the portable snapshot extension; the selected GoogleTest and Mermaid validation passed. Its exact wrapper duration was not retained in the continuation summary.
- Passed ` .\build.bat global_dfg --test --snapshot-mode=verify --gtest_filter=GlobalDfgSnapshot.PreservesDigestOnlySourceBodyManifest` after the portable snapshot schema-v5 implementation; one selected GoogleTest passed. The first attempt timed out at 300 seconds during reconfiguration/compilation, and the incremental retry took about 7.6 seconds.
- A plain `build.bat ...` invocation failed in PowerShell in about 1 second because batch files must be invoked as ` .\build.bat`; it did not start a build and was immediately corrected.
- Failed ` .\build.bat global_dfg --test --snapshot-mode=verify`: 170/171 GoogleTests passed in about 17.6 seconds. The sole failure was the legacy downgrade test still searching for schema v4. The focused legacy case also failed once in about 2.9 seconds before its fixture was corrected.
- Passed ` .\build.bat global_dfg --test --snapshot-mode=verify --gtest_filter=GlobalDfgBitRangeIntegration.SnapshotPreservesExplicitAndUnknownDataByteOrder` after updating the schema-v1 downgrade fixture; the filtered test passed in about 13.4 seconds including compilation.
- Passed full ` .\build.bat global_dfg --test --snapshot-mode=verify` twice after the fixes, including after malformed-manifest assertions were added: all 171 GoogleTests passed; the final run took about 14.2 seconds.
- Passed ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryIdentityTest.CapturesMappedSourceBodyBytesAndCoverage`; the selected GoogleTest and Mermaid validation passed. The full dependency rebuild and test run took about 111 seconds.
- Failed full ` .\build.bat class_recovery --test --snapshot-mode=rewrite` twice during diagnosis: first 13/78 GoogleTests failed due schema-v20 expectations and missing source-body persistence; after that fix one of 78 failed because the migration test compared v12 and v13 model IDs. The Mermaid validator passed both times.
- Passed focused ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoverySnapshotTest.PersistsAndValidatesBuildPolicyManifest` after correcting the version-sensitive assertion; both CTest targets passed in about 47 seconds including rebuild.
- Passed full ` .\build.bat class_recovery --test --snapshot-mode=rewrite` after fixes: all 78 GoogleTests and Mermaid validation passed (about 66 seconds total). This regenerated all affected Markdown baselines.
- Passed full ` .\build.bat class_recovery --test --snapshot-mode=verify`: all 78 GoogleTests and Mermaid validation passed (about 67 seconds total), confirming generated reports match reviewed snapshots.
- Passed final focused Global DFG provenance test after adding malformed-manifest encode/decode coverage (about 57 seconds including module rebuild), then passed the full 171-test Global DFG VERIFY in about 14.2 seconds.
- Passed `git diff --check` (exit code 0). Reviewed the source and report diff; generated reports contain digest/range summaries and explicit incomplete coverage, never raw instruction encodings. No full-project build, formatter, or static analysis ran because this milestone only changes Global DFG and Class Recovery; both complete owning suites were run.

#### Performance and Process Reflection
- Total wall-clock time from the recorded milestone start to this validation review was about 45 minutes. Estimated split: 11 minutes investigating snapshot/identity behavior, 14 minutes editing implementation/tests/docs, 17 minutes building and waiting for validations, and 3 minutes reviewing reports and the final diff. The split is approximate; wrapper and CTest durations below are measured from command output or tool wall time.
- The 300-second focused build timeout was the main process cost. It included CMake regeneration and scanning after public contract changes; the incremental retry completed in 7.6 seconds. Switching the CMake snapshot mode between REWRITE and VERIFY caused another dependency rebuild, so using one final REWRITE followed by one VERIFY was necessary but expensive.
- Recorded 20 validation/build attempts across the milestone: 12 passing build/test commands and 8 failed or diagnostic attempts. The failures were one initial byte-count assertion, a 300-second bounded build timeout, one PowerShell batch-file invocation error, a full-suite plus focused failure for the stale Global DFG schema downgrade fixture, two Class Recovery REWRITE runs during diagnosis (first 13 failures, then one migration-identity assertion), and one focused migration run before correcting its version expectation. The final Global DFG and Class Recovery full suites passed. Exact command/CTest durations are listed above when retained; the initial pre-snapshot timings were not preserved across the continuation boundary and are marked accordingly.
- The final broad checks were appropriate because both portable snapshot formats and many golden reports changed. No parallel agents/worktrees, rebases, source conflicts, or duplicated edits occurred. Faster iteration would have identified both hardcoded schema literals and the migration identity-version assertion before the first REWRITE, and would have avoided toggling snapshot mode until the full suite was ready.

#### Final Outcome
- Completed this milestone: digest-only source-body provenance now survives Global DFG portable snapshot reload, feeds Class Recovery function/model identities, maps exact ranges to module RVAs where possible, and remains explicit when bytes are missing or partial. Global DFG schema v5, local graph schema v7, and Class Recovery schema v21 are covered by focused and full tests; all current owning suites and generated-report verification pass.
- This milestone is committed as `c95a628b`. The overall PSM goal remains active. The next P1 item is whole-image and source-data content identity (including provider-independent derivation/validation beyond caller-supplied IDs and bounded read digests); no claim is made that process-independent node anchors are complete for every unmapped or relocated Low P-code address.

### Milestone start 2026-10-17 22:15 UTC - derived image and machine-data content identity

#### Task Statement
Continue P1 by deriving durable identities for the mapped image and source-data bytes available through Global DFG, rather than relying only on provider-supplied image IDs and the bounded read digests currently observed by PSM. Preserve exact coverage and relocation facts, distinguish complete mapped-image coverage from partial or unmapped data, normalize coordinates through known module mappings, and keep raw bytes out of the semantic model. Persist the derived provenance with old-schema compatibility, include it in deterministic content identity, and add mutation, relocation, incomplete-coverage, snapshot, telemetry, and report coverage.

#### Execution Timeline
- 2026-10-17 22:15 UTC: Verified savepoint `c95a628b` and a clean worktree. Began tracing Global DFG machine-data storage, image inventory, relocation metadata, PSM source manifests, image-read digests, and the P1 acceptance wording before selecting the smallest safe inventory extension.
- 22:15-22:22 UTC (approximate): Added a revision-pinned, digest-only Global DFG inventory for mapped data regions and relocations. The first PSM compile found a duplicate local/module helper name; removed the duplicate and reused the Core contract helper. A telemetry assertion expected an unbucketed span result; aligned it with the SDK-safe `outcome` bucket plus exact `recode.result` attribute.
- 22:22-22:27 UTC (approximate): Focused Class Recovery tests passed and confirmed report generation. The first full Global DFG run found one fixture error: its relocation covered all four bytes, so the supposed non-relocation mutation changed a masked byte. Expanded the region to eight bytes and retained a four-byte relocation.
- 22:27-22:35 UTC (approximate): The first full Class Recovery REWRITE exposed three stale schema-v21 assertions and one identity test that compared different source-data inventories instead of different local revision counters. Updated current schema expectations to v22 and gave both services identical data while publishing it at different revisions.
- 22:35-22:44 UTC (approximate): Full Global DFG VERIFY passed all 172 tests; full Class Recovery REWRITE and VERIFY each passed all 79 tests and Mermaid validation. Reviewed generated complete/partial source-data reports and the refreshed existing report baselines.

#### Implementation Details
- Added a revision-pinned `GlobalDfgMachineDataManifest` query. It exposes canonically ordered range sizes, exact byte digests, relocation-normalized digests, mapping properties, and full relocation formulas without exposing raw image bytes. Publication rebuilds the digest inventory atomically and the query rejects stale revision pins.
- Added PSM rows for source-data regions, relocation expressions and module coverage. The build maps full byte ranges and relocation endpoints to module RVAs where possible, retains explicit absolute fallbacks, and issues a whole-module digest only after exact contiguous coverage proves that no bytes are missing. Exact loaded-byte and relocation-normalized identities are both retained; process-local snapshot counters are excluded from model identity.
- Persisted the manifest in Class Recovery snapshot schema v22, validated canonical row ordering, mapping agreement, byte totals, relocation coordinates and full-coverage claims, and retained compatibility with earlier schemas that have no source-data manifest. Current model identity advances to v14 when this manifest is present.
- Added Global DFG digest inventory tests for insertion-order stability, relocation masking, non-relocation mutation, relocation expression mutation, stale pins and telemetry. Added Class Recovery coverage for rebasing, exact versus normalized IDs, full and partial modules, unmapped fallback ranges, schema round-trip, malformed mapping rejection and telemetry.
- Generated paired semantic-model and raw Global DFG reports for complete and partial coverage. Existing reports now show the digest-only source-data section where the fixture supplied machine data and carry v14 model identities. The report renderer does not copy source bytes into the PSM manifest; fixture machine-data tables remain explicitly labelled as machine evidence.
- Updated the P1 checklist and Global DFG/Class Recovery READMEs to document schema v22, digest semantics, coverage rules and the revision-pinned inventory API.

#### Problems and Resolutions
- The first Class Recovery compile found an ambiguous `semantic_module_for_range` because the service duplicated the new Core helper. Removed the duplicate and used the contract helper, restoring a single source of range-mapping truth.
- One focused test expected an exact custom string in the captured span `outcome`, while the telemetry SDK stores a bounded bucket there and preserves the exact category as `recode.result`. Corrected the test to assert both fields according to the shared telemetry contract.
- The first full Global DFG run failed one normalized-digest assertion because the test's four-byte region was entirely covered by a four-byte relocation. Expanded the region to eight bytes so the test separately mutates a relocation byte and a genuine non-relocation byte; the implementation correctly masks only the relocation range.
- The first full Class Recovery run had four failures. Three were schema assertions still expecting v21 after the intentional schema-v22 addition. The fourth compared models with different machine-data inventories; changed the fixture to publish identical bytes at different local revisions, isolating the intended revision-independence property while preserving source-data identity.
- A combined shell status/time command used `Get-Date -AsUTC`, which this PowerShell version does not support. The Git status succeeded; UTC time was obtained from the clock tool instead. This was a diagnostic-command issue and did not affect code or tests.
- REWRITE refreshed many report baselines because the model identity moved to v14 and source-data provenance is now rendered for fixtures that contain machine data. The owning Mermaid validator passed, and representative complete/partial reports were manually checked for correct byte totals, RVA mapping, relocation slots, absolute fallback labels and honest coverage status.

#### Validation
- Passed `.\build.bat global_dfg --test --snapshot-mode=verify`: all 172 GoogleTests passed (about 28 seconds including incremental build; CTest test 18 ran the suite in 8.52 seconds). The preceding run exposed the relocation-covered fixture byte described above; direct filtered reproduction failed in about 0.3 seconds and isolated that test-only mistake.
- Passed `.\build.bat class_recovery --test --snapshot-mode=rewrite`: all 79 GoogleTests and `class_recovery_mermaid_validation` passed (about 59 seconds). This regenerated the full Class Recovery report baseline set, including the new complete and partial machine-data report pairs.
- Passed `.\build.bat class_recovery --test --snapshot-mode=verify`: all 79 GoogleTests and Mermaid validation passed (about 77 seconds), confirming generated Markdown matches the refreshed baselines.
- Passed a focused Class Recovery REWRITE run for `ClassRecoveryIdentityTest.DerivesRelocationNormalizedModuleDataIdentity` and `ClassRecoveryIdentityTest.CapturesMappedSourceBodyBytesAndCoverage`; the selected tests and Mermaid validation passed during the focused check (about 136 seconds including reconfiguration and dependent module rebuild).
- Earlier focused Global DFG inventory validation passed. Two earlier focused Class Recovery attempts found the duplicate helper compile error and the telemetry outcome expectation; the corrected focused Class Recovery run passed. These failures and their fixes are included in the timeline above.
- The first full Class Recovery REWRITE run failed 4/79 GoogleTests (three stale schema expectations and the non-isolated identity fixture); Mermaid validation still passed. After the fixes, the full REWRITE and VERIFY runs both passed.
- The first full Global DFG VERIFY run failed 1/172 GoogleTests while 171 passed; the direct filtered repro confirmed the fixture error, and the subsequent full suite passed.
- `git diff --check` passed. Git emitted only repository working-copy LF/CRLF normalization notices. Mermaid syntax was checked by the mandatory class-recovery Mermaid validator in both full REWRITE and VERIFY runs. Manually inspected the new `DerivedRelocationNormalizedModuleDataIdentity.md` and `PartialSourceDataInventoryKeepsCoverageUnknown.md` pairs; complete coverage reports 64/64 bytes and an RVA relocation, while the partial report shows 4/64 mapped module bytes plus a separately labelled absolute fallback and no whole-module ID.
- No full-project suite, formatter or static analyzer was run. Both owning feature suites were run after the final code/report changes, which is the relevant validation scope for this milestone.

#### Performance and Process Reflection
- This milestone took about 30 minutes wall-clock from the 22:15 UTC start to final report inspection at 22:44 UTC. Approximate split: 7 minutes investigation and review, 9 minutes edits across contracts/service/tests/docs, and 14 minutes builds/tests and waiting. The largest single validation was Class Recovery VERIFY at about 77 seconds; Class Recovery REWRITE took about 59 seconds; the final Global DFG suite took about 28 seconds.
- Ten build/test wrapper invocations were used across the milestone: one focused Global DFG inventory test; three focused Class Recovery attempts (compile failure, telemetry-assertion failure, then pass); one focused Class Recovery rewrite; two full Global DFG verifies (first failed, second passed); two full Class Recovery rewrites (first failed, second passed); and one Class Recovery verify. A direct filtered Global DFG executable repro and `git diff --check` were additional short diagnostics. Snapshot-mode changes triggered broad dependency rescans twice; those were intentional because REWRITE and VERIFY are both required for golden report updates.
- The first Class Recovery failure was avoidable: schema assertions could have been searched and updated before the full rewrite, and the model-ID test should have been inspected against the new rule that source-data content is part of identity. The Global DFG failure was a narrow fixture mistake caught by the broad run; the direct filtered repro then resolved it quickly. No parallel agents/worktrees, rebases, conflicts or duplicated edits occurred.
- The attempted PowerShell UTC command failed in about one second because its runtime lacks `Get-Date -AsUTC`; no work was lost. Output from CMake/vcpkg was verbose, but no dependency install or network retry was needed.

#### Final Outcome
- Completed this milestone and refreshed the Class Recovery report baselines. Global DFG now publishes a deterministic digest-only inventory, and Class Recovery persists exact and relocation-normalized source-data provenance with coverage-aware module identities in schema v22/model identity v14. Full and partial coverage, relocation masking, revision pinning, snapshot validation, telemetry and report output are covered by passing tests.
- The overall PSM goal remains active. P1 still requires the remaining source/profile/rule manifest and validation of whole-program identity across supported loader/relocation forms beyond this region-inventory stage. Later solver, compact persistence, complete stress-corpus and scale gates also remain open.

### Milestone start 2026-10-17 22:46 UTC - relocation-stable derived image-set identity

#### Task Statement
Continue the active Program Semantic Model implementation after savepoint `1179c3f0`. Extend the current per-module derived image identities into a deterministic whole-image-set identity when every module is completely covered and every relocation endpoint has stable module-relative coordinates. Exercise all supported relocation formula kinds, cross-module targets and load-base changes; keep incomplete or unmapped cases explicitly unresolved. Persist and report the derived identity without replacing provider-supplied source IDs, and add focused plus owning-suite validation.

#### Execution Timeline
- 2026-10-17 22:46 UTC: Verified the previous milestone commit and began reviewing the P1 image-set acceptance criteria, current relocation contract semantics, and existing complete/partial coverage tests.
- 22:46-22:51 UTC (approximate): Added schema-v23 persistence and manifest version 2 while preserving schema-v22/v14 migration semantics. The first focused build compiled the Core contract, service, codec, and Class Recovery tests and passed its selected cases plus Mermaid validation.
- 22:51-22:55 UTC (approximate): Updated the service, source-module, test, and P1 design documentation. Ran full Class Recovery REWRITE and VERIFY; all existing reports regenerated for model identity v15 and both CTest targets passed.
- 22:55-22:59 UTC (approximate): Strengthened the fixture to prove formula/addend and architecture changes alter the derived identity, asserted partial coverage stays unresolved, and added a complete-image case whose known absolute relocation target is outside every module. The focused REWRITE generated the additional report pair.
- 22:59-23:01 UTC (approximate): Ran the complete Class Recovery VERIFY with all 82 listed GoogleTests and Mermaid validation, inspected the new complete/unknown/unmapped report summaries, and ran `git diff --check` successfully.
- 23:01-23:03 UTC (approximate): Added the missing-architecture negative assertion, verified it with a focused test, then ran the complete Class Recovery VERIFY once more; both the 82-case GoogleTest executable and Mermaid validator passed.
- 23:03-23:05 UTC (approximate): Added a direct contract-validator assertion that rejects omission of a required derived ID, reran the full Class Recovery VERIFY, and reviewed the final documentation and task report.

#### Implementation Details
- Added an optional `derived_image_set_content_id` to the digest-only PSM machine-data manifest. Manifest version 2 is written in schema v23 and advances current model identities to v15; schema-v22 snapshots continue to decode with manifest version 1 and recompute the prior v14 identity.
- A module receives a relocation-normalized full-image ID only when its declared byte range is exactly covered and each relocation in that module has a known formula, target, and mapped module-relative coordinates. Full coverage remains a separate byte-coverage fact, so complete bytes with unknown or unmapped relocation semantics remain visible without claiming rebasing stability.
- A whole-image-set ID combines the target architecture, canonical module identities, image sizes, and relocation-normalized module IDs. Provider image-set IDs remain independently retained. The new fixture covers three supported formulas, cross-module targets, changed load bases, relocation addend changes, architecture changes, incomplete coverage, unknown formulas, and known absolute targets outside the mapped module set.
- Added semantic and raw Global DFG Markdown report pairs for complete rebased identity, an unknown relocation, and an unmapped target. Refreshed existing Class Recovery report baselines because the current model identity advanced. Updated the service/module/test READMEs and P1 acceptance checklist.

#### Problems and Resolutions
- One documentation patch did not match the actual README paragraph, and two broad source patch attempts used stale surrounding lines. Re-read exact excerpts and split the edits into smaller patches; no partial source edit was left behind.
- A PowerShell inspection command had a quoting error while matching schema strings. Reissued it with single-quoted patterns; it did not touch repository files.
- The first full test cycle passed before the explicit unmapped-target and mutation assertions were added. Added those cases, regenerated their report baselines, then reran the entire owner suite in VERIFY mode so the final result covers the final code and all reviewed snapshots.
- `git diff --check` reports only the repository's expected LF-to-CRLF working-copy notices and exits with code 0.

#### Validation
- Passed ` .\build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryIdentityTest.DerivesImageSetIdentityAcrossRelocationFormulaKinds:ClassRecoveryIdentityTest.UnknownRelocationKeepsImageSetIdentityUnresolved:ClassRecoveryIdentityTest.DerivesRelocationNormalizedModuleDataIdentity`: both CTest targets passed, including the selected GoogleTests and Mermaid validation (about 90 seconds including the first incremental module rebuild; tests/validation took 8.89 seconds).
- Passed full ` .\build.bat class_recovery --test --snapshot-mode=rewrite`: `class_recovery_tests` and `class_recovery_mermaid_validation` passed in 21.31 seconds; wrapper elapsed 23.5 seconds. This regenerated all affected current-schema report baselines.
- Passed full ` .\build.bat class_recovery --test --snapshot-mode=verify` before the final test strengthening: both CTest targets passed (38.13 seconds in CTest; about 97 seconds including CMake/vcpkg reconfiguration and test compilation).
- Passed the final focused ` .\build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryIdentityTest.DerivesImageSetIdentityAcrossRelocationFormulaKinds:ClassRecoveryIdentityTest.UnknownRelocationKeepsImageSetIdentityUnresolved:ClassRecoveryIdentityTest.UnmappedRelocationTargetKeepsImageSetIdentityUnresolved:ClassRecoveryIdentityTest.DerivesRelocationNormalizedModuleDataIdentity`: selected tests and Mermaid validation passed (about 72 seconds including recompilation; 10.24 seconds in CTest).
- Passed full ` .\build.bat class_recovery --test --snapshot-mode=verify` after adding mutation, unknown, and unmapped-target checks: both CTest targets passed, with all 82 GoogleTest cases listed and Mermaid validation successful (20.09 seconds in CTest; about 85 seconds including reconfiguration and recompilation).
- Passed focused ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryIdentityTest.DerivesImageSetIdentityAcrossRelocationFormulaKinds` after explicitly checking that absent architecture withholds only the set identity (9.32 seconds in CTest; about 57 seconds including test-module recompilation).
- Passed the final full ` .\build.bat class_recovery --test --snapshot-mode=verify`: all 82 listed GoogleTest cases passed (8.03 seconds) and Mermaid validation passed (9.83 seconds); the incremental wrapper completed in 19.79 seconds. Existing reports and the three image-set report scenarios match their checked-in baselines.
- Passed final full ` .\build.bat class_recovery --test --snapshot-mode=verify` after adding the direct manifest-validator assertion: the 82-case GoogleTest executable passed (8.28 seconds) and Mermaid validation passed (8.79 seconds), completing in 17.10 seconds in CTest (about 68 seconds including test-module recompilation).
- Manually checked the new semantic reports: the complete case shows 96 mapped bytes across two modules and a derived image-set ID; the unknown-formula and unmapped-target cases show 64/64 byte coverage but `unavailable` identity and `unresolved or unmapped relocation` stability. `git diff --check` passed with exit code 0. No Global DFG code changed, so its suite was not rerun; no full-project suite, formatter, or static analysis was run.

#### Performance and Process Reflection
- Wall-clock time was about 19 minutes from the recorded 22:46 UTC start through the 23:05 UTC final review. Approximate split: 3 minutes inspecting relocation/identity invariants, 6 minutes editing implementation, tests, docs, and report notes, 8 minutes building/running tests and waiting, and 2 minutes reviewing reports and the diff.
- Eight build/test wrapper invocations were used: three focused/full REWRITE runs and five full/focused VERIFY runs. The first contract change forced a module dependency scan and compilation; snapshot-mode changes caused CMake reconfiguration and dependent test-module rebuilds. Recorded wrapper times were about 90 seconds for the initial focused build, 23.5 seconds for full REWRITE, 97 seconds for the first full VERIFY, 72 seconds for the focused rewrite after the unmapped case, 85 seconds for its full VERIFY, 57 seconds for the missing-architecture focused check, 19.79 seconds for the incremental full VERIFY, and 68 seconds for the final full VERIFY. Their CTest portions were 8.89, 21.31, 38.13, 10.24, 20.09, 9.32, 17.89, and 17.10 seconds respectively.
- All eight wrapper invocations completed successfully. One VERIFY run printed a brief vcpkg filesystem-lock wait during reconfiguration; no retry or dependency installation was required. Patch-context and command-quoting retries cost under a minute combined. No parallel agents/worktrees, rebases, file conflicts, or duplicated code changes occurred.
- The broad REWRITE was necessary because the schema/model identity update changed many report baselines; the focused REWRITE created the new paired report snapshots. Final VERIFY runs were retained after adding two unresolved-relocation cases and the missing-architecture assertion so every last code/test change was exercised. Adding these negative cases before the first full suite would have avoided one VERIFY/rewrite cycle, though it would not have provided earlier confirmation for the initial schema implementation.

#### Final Outcome
- Completed this milestone: schema v23 and model identity v15 now persist deterministic architecture-qualified whole-image-set identities only for complete modules with stable, mapped relocation semantics. Schema-v22 migration keeps the v14 identity contract. Formula, addend, architecture presence/change, rebasing, partial coverage, unknown formula, and unmapped-target behavior are covered by tests and visual reports. The direct manifest validator rejects omission of a derivable identity; the full 82-case Class Recovery suite and Mermaid validator pass in final VERIFY mode.
- The overall PSM goal remains active. The remaining P1 source/profile/rule manifest, broader loader-specific identity validation, independent-image identity threats, and later solver, compact persistence, stress-corpus, and scale gates remain open as listed in the design plan.

### Milestone start 2026-10-17 23:07 UTC - function-relative control-target identity and rule-version validation

#### Task Statement
Continue the P1 identity work after savepoint `5e6f649f`. A code-only audit found that operation addresses can already be normalized relative to their function when no image map exists, but constant `BRANCH` and `CBRANCH` targets remain absolute in the Low P-code fingerprint. Normalize those provably intra-function control targets relative to the owning function so a code-body digest can survive relocation without provider module mappings. Preserve exact fallback identity for indirect branches, calls, and absolute data targets because their ownership cannot be inferred from the caller's function offset. Keep unmapped function and node ownership explicitly address-qualified instead of implying that a body digest alone identifies a unique function. Add focused relocation, data-address negative, and rule-version snapshot-validation coverage, then validate the full Class Recovery suite and its reports.

#### Execution Timeline
- 2026-10-17 23:07 UTC: Committed relocation-stable image-set identity as `5e6f649f`, confirmed the worktree was clean, and inspected the remaining P1 source/profile/rule and address-normalization paths before selecting this focused gap.
- 23:08-23:12 UTC (approximate): Traced constant control-target encoding through operation fingerprints, function-content digests, and stability classification. Confirmed CFG blocks are address ordered and chose a basic-block-entry proof so an external tail transfer is not normalized as local.
- 23:12-23:16 UTC (approximate): Added v5 function-content identity encoding, owner-relative branch operands, snapshot rule-set nonempty validation, and focused tests for local branches, external branches, direct calls, absolute data, ABI fields, machine-effect fields, and missing rule-set metadata. The first focused run exposed test-fixture inventory contamination: the static-data assertion observed the earlier direct-call graph as a second function.
- 23:16-23:18 UTC (approximate): Isolated the static-data half on fresh Global DFG services and reran the selected tests successfully. Strengthened the external-tail-branch case and valid rule-version snapshot roundtrip assertion.
- 23:18-23:22 UTC (approximate): Rewrote 150 report snapshots after the function-content fingerprint format changed, then ran the complete Class Recovery suite and Mermaid validator successfully in VERIFY mode.
- 23:22-23:25 UTC (approximate): Replaced repeated per-branch instruction scans with binary search over address-ordered basic-block entries, retaining conservative treatment for targets that are not local block entries. Rebuilt and reran the focused cases, then performed a final full Class Recovery VERIFY.
- 23:25-23:29 UTC (approximate): Reviewed representative report diffs and all changed-line categories, confirmed the 150 report updates only change model identity values, updated this report and the P1 checklist, and prepared the milestone savepoint.

#### Implementation Details
- Bumped the durable function-content fingerprint domain and public digest prefix from v4 to v5. An unmapped constant `BRANCH` or `CBRANCH` operand is encoded as an owner-relative target only when its address exactly matches a retained basic-block entry. Mapped targets continue to use module-relative coordinates; indirect branches, external/tail branches, calls, and static memory addresses retain exact constant bits without mapping evidence.
- The local-target proof uses binary search over the Global DFG contract's address-ordered blocks, avoiding a scan of every instruction for every branch. Operation stability classification uses the same proof as function-content hashing, so the digest and stability label cannot disagree about an unmapped local edge.
- Snapshot encoding now rejects an empty `rule_set_version`, matching the existing decoder validation. Tests verify valid rule-set metadata survives roundtrip and both writer and reader reject its omission.
- Strengthened ABI and machine-effect identity tests by changing real slot/effect fields while keeping each caller-supplied profile ID unchanged. This verifies the profile contents, rather than only the profile label, qualify function identity.
- Added P1 checklist coverage and updated [the Class Recovery service README](../services/class-recovery/README.md) and [source module README](../services/class-recovery/src/README.md) to describe v5 and its conservative address policy. Regenerated 150 semantic/raw Global DFG report snapshots; inspected representative reports and verified their only changed facts are their dependent model-identity strings.

#### Problems and Resolutions
- The first focused test run failed because the call and static-data scenarios reused the same Global DFG inventories, so the latter correctly reported two functions. Created separate inventories for the static-data half; the corrected focused run passed. This was fixture isolation, not a service defect.
- Snapshot-mode changes caused CMake reconfiguration and recompilation of several C++ module test units on both REWRITE and VERIFY. The existing vcpkg packages were already installed, so no dependency installation or network retry was needed.
- The final code review tightened the local proof from a linear scan of all instructions to a logarithmic exact basic-block-entry lookup. Focused and full verification were rerun after this change.

#### Validation
- Passed focused `.\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryIdentityTest.FunctionContentNormalizesLocalBranchTargetsWithoutImageMappings:ClassRecoveryIdentityTest.KeepsUnmappedExternalBranchTargetsAbsolute:ClassRecoveryIdentityTest.KeepsUnmappedCallAndStaticDataTargetsAbsolute:ClassRecoveryIdentityTest.CallingConventionChangeInvalidatesFunctionContentIdentity:ClassRecoveryIdentityTest.MachineEffectProfileChangeInvalidatesFunctionContentIdentity:ClassRecoverySnapshotTest.RejectsSnapshotsWithoutRuleSetIdentity` after the final code change. All six selected GoogleTests and Mermaid validation passed; CTest took 10.36 seconds (about 90 seconds wall-clock including module rebuild).
- Passed complete `.\build.bat class_recovery --test --snapshot-mode=rewrite`: the full Class Recovery GoogleTest target and Mermaid validator passed; CTest took 23.35 seconds (about 96 seconds wall-clock including snapshot-mode reconfiguration and recompilation). This refreshed 150 report baselines whose model IDs depend on function-content IDs.
- Passed complete `.\build.bat class_recovery --test --snapshot-mode=verify` after REWRITE and again after the final binary-search implementation. The first final-code VERIFY took 24.14 seconds in CTest (about 63 seconds wall-clock); the last took 22.24 seconds in CTest and 24.50 seconds wall-clock. The Mermaid validator passed in both runs.
- The initial focused wrapper invocation failed one test after 5 selected tests ran: 4 passed, and `KeepsUnmappedCallAndStaticDataTargetsAbsolute` expected one function but correctly saw two accumulated fixtures. CTest took 18.93 seconds (about 224 seconds wall-clock including the first module build). The corrected focused run passed all 5 selected cases and Mermaid validation in 15.21 seconds CTest time (about 86 seconds wall-clock); the external-branch case was added later and passed in the final six-case run.
- Manually inspected `TypedGuardContextClassRecovery.md` and `ProgramSemanticModelMegaInterproceduralRecovery.md` alongside their raw Global DFG report pair. Across all 150 changed report snapshots, the only semantic output change is the expected model identity string; no graph, traversal, field, guard, or completeness rows changed. No full-project suite, formatter, or static analyzer was run.
- `git diff --check` passed. Git printed only expected LF-to-CRLF working-copy notices.

#### Performance and Process Reflection
- Wall-clock duration was about 22 minutes from the recorded 23:07 UTC start through final review at about 23:29 UTC. Approximate split: 4 minutes investigation, 5 minutes implementation/tests/docs, 11 minutes builds and waiting, and 2 minutes snapshot/diff review and report update.
- Six wrapper invocations were used: an initial focused run (about 224 seconds, failed one fixture assertion), its corrected focused rerun (about 86 seconds), full REWRITE (about 96 seconds), full VERIFY (about 63 seconds), a focused rerun after the binary-search refinement (about 90 seconds), and final full VERIFY (24.50 seconds). Their CTest portions were 18.93, 15.21, 23.35, 24.14, 10.36, and 22.24 seconds respectively. Each invocation also ran the Mermaid validator, including the focused GoogleTest runs.
- The first C++ module dependency rebuild and snapshot-mode switches dominated elapsed time. The initial fixture contamination was found immediately by the focused run and cost one test-module rebuild; using isolated inventories from the start would have avoided that retry. Rewriting all snapshots was necessary because v5 content digests feed model identities. No parallel agents/worktrees, rebases, blocked files, or duplicated edits occurred.
- No formatter or static analyzer was run, consistent with repository instructions. The complete owning service suite was preferred over a broader project build; it covers the changed codec, identity logic, test snapshots, and Mermaid report validation without spending time on unrelated modules.

#### Final Outcome
- Completed this milestone and preserved it as the next savepoint after `5e6f649f`: v5 function-content IDs normalize only in-body direct branch targets without provider mappings; external control transfers, calls and absolute data remain exact; snapshot writer and reader both require a rule-set identity; and ABI/effect content changes invalidate identity even when profile IDs stay fixed. The six focused tests, complete Class Recovery suite, Mermaid validation, 150 rewritten report snapshots, and final VERIFY all pass.
- The overall PSM goal remains active. The broader P1 source/profile/rule manifest and whole-program identity loader matrix remain open, followed by the still-incomplete solver, compact persistence, stress-corpus and scale gates in the design plan.

### Milestone start 2026-10-17 23:29 UTC - mandatory stress manifest and independent raw oracle

#### Task Statement
Continue the active PSM goal from savepoint `2eced168`. Complete the P0 harness gate by comparing the supplied S1/S2/S3/M/L stress specification with the checked-in machine-only test fixtures, defining typed expected accesses, relations, and frontiers for every required case, and verifying that prerequisite raw Global DFG behavior is checked independently of semantic recovery. Preserve the existing baseline and packed fixture goldens, document any baseline-counter reconciliation, and do not mark a case covered unless its Low P-code fixture, raw oracle, semantic expectation, uncertainty rule, and required reports are all present.

#### Execution Timeline
- 2026-10-17 23:29 UTC: Committed the function-relative control-target identity milestone as `2eced168`; began inspecting the remaining P0 gates and existing stress-fixture/oracle infrastructure.
- 2026-10-17 23:31-23:35 UTC: Compared the P0 acceptance language with the typed fixture-oracle API and the raw PHI, feedback-dispatch, and signed-vbtable fixtures. Found that raw validation returned `void`, so its fatal assertions did not stop the caller from proceeding into semantic construction.
- 2026-10-17 23:35-23:41 UTC: Changed raw validation to return a fail-fast `testing::AssertionResult`, updated every call site to assert it before semantic construction, added exact opcode/address-space expectations, and added typed raw/semantic manifests to PHI and dispatch cases.
- 2026-10-17 23:41-23:46 UTC: Added direct machine-image reads for signed vbtable entries, object/vtable relocations, and initial dispatch slots; tied raw PHI inputs to exact incoming CFG edge occurrences and checked the vtable LOAD/LOAD/CALLIND operands. Corrected fixture expectations after tests exposed actual Global DFG normalized offsets and the LOAD memory-space operand.
- 2026-10-17 23:46-23:48 UTC: Ran the final complete Class Recovery VERIFY suite and both preserved simple-class Global DFG baseline tests; updated P0 checkboxes and test navigation documentation. The broader mandatory S1/S2/S3/M/L coverage inventory remains open, so this savepoint closes only the independent raw-oracle gate.

#### Implementation Details
- Refactored [the fixture oracle](../services/class-recovery/tests/class_recovery_fixture_oracle.cppm) so raw machine preconditions return `testing::AssertionResult`. All seven manifest callers now use `ASSERT_TRUE` before `ClassRecoveryService::build`; malformed prerequisites therefore stop the test at the raw-machine boundary. The typed access record can require an exact Low P-code opcode and memory space in addition to the existing instruction anchor, ABI width, width, read/write role, and normalized offset.
- Strengthened `ClassRecoveryStress.PhiEdgeAlternativesDoNotMergeObjects`: the raw fixture now verifies that the post-join `INT_ADD` consumes the actual PHI, the `LOAD` has the expected +0x08/4 raw access, each PHI input is a branch-local copy, and every input slot maps to its exact incoming CFG edge occurrence and source block. A typed semantic manifest also requires the common field and forbids unsupported SameObject and SameType relations.
- Strengthened `ClassRecoveryDispatchIntegration.ResolvesTwoVbtableRoutesToOneVirtualBaseView` with pinned direct machine-data reads for the +0x38 and -0x18 table bytes, exact object-vbptr and method-slot relocation targets, four-byte signed table LOADs, eight-byte INT_SEXT outputs, and the full raw vptr LOAD -> method-slot LOAD -> CALLIND target route. A typed manifest checks the raw table/field accesses, the semantic +0x08 method field, the proven shared virtual-base SameObject relation, the forbidden complete-object/right-base SameObject relation, and the open residual call-target frontier.
- Strengthened `ClassRecoveryDispatchIntegration.VtableDiscoveryUnlocksMoreDiscovery` with direct reads proving the initial read-only relocation to the first target and the initially empty writable slot, plus raw target LOAD/CALLIND operand identity, the writer STORE, and the reader's +0x20/4 field access. Its typed manifest checks the exact raw accesses, the recovered reader field, and the residual unknown-target frontier before accepting feedback-round results.
- Updated [Class Recovery test documentation](../services/class-recovery/tests/README.md), [fixture documentation](../services/class-recovery/tests/fixtures/README.md), and the live P0 checklist in [the PSM plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). The checklist now marks only unchanged baseline preservation and the independent prerequisite/raw-mode gate complete. The complete mandatory scenario-by-scenario typed manifest is explicitly left open.

#### Problems and Resolutions
- The first follow-up compile failed because two new semantic-manifest checks were mistakenly wrapped in `ASSERT_TRUE` even though that helper still returns `void`; a local manifest name also shadowed an existing function iterator, and one test treated `AssertionResult::message()` as a `std::string`. Changed the semantic helper invocations back to ordinary calls (GoogleTest records its failures), gave the PHI oracle a distinct name, and compared the returned C string through `string_view`. The failed compile completed in about 43 seconds; no production source failed to compile.
- Initial typed-oracle runs incorrectly expected an unresolved normalized offset for accesses that Global DFG correctly roots at offset `0` or `+4`. The detailed failure message now reports expected and observed offsets; the fixtures were corrected to expect zero for absolute slots, +4 for vbtable entries, and unresolved for accesses through a computed absolute object that has no ABI receiver root. This preserves the distinction between the raw address expression and the semantic subobject view.
- The first raw virtual-slot path assertion omitted Low P-code's explicit memory-space selector and expected one LOAD input. The raw graph correctly retained two inputs; the test now checks the final operand as the address and independently checks the memory-access record. Focused reruns confirmed the corrected input contract.
- The stress plan contains many more S1/S2/S3/M/L scenarios than the current typed manifests cover. This work proves the three P0 raw prerequisites and hardens the manifest harness, but does not claim the full per-case coverage catalog or all typed expected rows are complete; those remain required before P0 can be closed.

#### Validation
- Passed the initial focused run after the raw PHI/dispatch assertions: 12 selected GoogleTests passed and Mermaid validation parsed 2,281 diagrams across 359 reports (CTest 11.89 seconds; about 122 seconds including module rebuild).
- One subsequent focused build failed at compile time for the helper-call/type/name issues above (about 43 seconds). After correction, the selected 11-test run compiled but two dispatch cases failed because the oracle expected unresolved normalized offsets; the PHI, all existing typed stress cases, and Mermaid validation passed. CTest recorded 0.16 seconds for GoogleTests and 10.46 seconds for Mermaid validation (about 43 seconds wall-clock including compilation).
- A two-dispatch diagnostic rerun exposed the exact offset difference (`expected unresolved, observed 4` for the vbtable entry and `expected unresolved, observed 0` for an absolute slot); that attempt failed the two selected tests (GoogleTest 0.07 seconds, Mermaid 11.02 seconds; about 44 seconds wall-clock). After correcting the offsets, four raw-oracle cases passed (CTest GoogleTest 0.10 seconds and Mermaid 10.75 seconds; about 35 seconds wall-clock).
- Adding the final raw vptr-to-CALLIND route uncovered the memory-space selector at input zero; that two-test run failed only the vbtable input-vector assertions while the feedback dispatch case passed (GoogleTest 0.10 seconds, Mermaid 10.28 seconds; about 44 seconds wall-clock). The corrected code uses `inputs.back()` for the effective memory address.
- Passed final complete ` .\build.bat class_recovery --test --snapshot-mode=verify`: all 87 GoogleTests passed (9.88 seconds); the Mermaid validator passed and parsed 2,281 diagrams across 359 reports (8.00 seconds); CTest total 17.92 seconds and wrapper wall-clock about 52 seconds. No report snapshot was rewritten.
- Passed preserved baseline ` .\build.bat global_dfg --test --snapshot-mode=verify --gtest_filter=GlobalDfgClassRecovery.ReconstructsInterproceduralLayoutsFromLowPcode:GlobalDfgClassRecovery.RecoversUnalignedPackedBitFieldsThroughTransparentValueFlow`: both source-model and packed-bitfield baseline/golden tests passed (GoogleTest 0.12 seconds; about 47 seconds including the first Global DFG test-module build). No files under the simple-class baseline or reports changed.
- `git diff --check` passed. A focused malformed-manifest test passed and verifies that the fail-fast raw oracle returns a caller-visible error. No formatter or static analyzer was run, consistent with repository instructions.

#### Performance and Process Reflection
- Wall-clock time was about 19 minutes from the recorded 23:29 UTC start to 23:48 UTC final review. Approximate split: 5 minutes inspecting plan/test coverage and Global DFG contracts, 7 minutes editing code and docs, 6 minutes building/running tests and waiting, and 1 minute reviewing the final diff and report.
- Nine build/test wrapper invocations were used: the first focused 12-case run, one compile-failing focused run, three diagnostic/focused runs for raw-oracle offset and operand corrections, one passing four-case focused run, one initial full Class Recovery run before the final vptr-path strengthening, the two-case preserved baseline run, and the final full Class Recovery run. The two longest invocations were the first Class Recovery rebuild (about 122 seconds) and Global DFG baseline rebuild (about 47 seconds). Validation was focused first, then the complete owning Class Recovery suite and narrowly filtered unchanged baseline suite; a full repository suite was intentionally skipped because no production runtime service changed in this milestone.
- The offset diagnostics and explicit memory-space selector caught incorrect test assumptions before savepoint creation. I added more intermediate build attempts than ideal by asserting offsets incrementally; a single debug message with expected/observed offsets shortened later diagnosis. No parallel agents/worktrees, rebases, conflicts, blocked files, or duplicated edits occurred.
- Mermaid validation is coupled to the Class Recovery CTest target, so it ran on each focused invocation; this repeats a ~10-second scan but also checks that changed fixture scenarios leave the complete report corpus syntactically valid. No report rewrites were needed because fixture output itself did not change.

#### Final Outcome
- Preserved a P0 raw-oracle savepoint in this worktree: baseline and packed goldens remain unchanged, the typed oracle now fails before semantic analysis when raw prerequisites are missing, and independent raw tests prove PHI edge occurrences, virtual dispatch data/operands, and signed vbtable extension/address flow. The full 87-case Class Recovery suite, all-report Mermaid validation, and both unchanged simple-class baseline tests pass.
- P0 remains open because the mandatory S1/S2/S3/M/L matrix does not yet have a typed access/relation/frontier record for every required case. Continue by building that explicit coverage catalog and adding missing per-case oracle expectations; subsequent solver, persistence, stress-completion, and scale gates remain outstanding in the PSM plan.

### Continuation after P0 raw-oracle savepoint

- 2026-10-17 23:49 UTC: Reviewed the seven-file diff, confirmed `git diff --check`, and committed the independent raw-oracle milestone as `33c0837b`. The worktree was clean after the commit.
- 2026-10-17 23:50 UTC: Resumed the active PSM goal by enumerating the mandatory S1/S2/S3, M0-M21, and L1-L11 rows and comparing them with checked-in stress, dispatch, mutation, mega-integration, and scale tests. The scale suite currently contains the 10,000-function L1 workload only; all other listed scale workloads still need implementation or an explicit release-lane status.
- Next: convert the existing loop-carried and parallel-edge PHI examples into typed raw-machine and semantic-oracle cases, then continue the scenario-by-scenario coverage inventory. Do not mark P0 complete until each required row has an explicit fixture/test mapping and the required machine, semantic, uncertainty, and report expectations.

- 2026-10-17 23:50-23:54 UTC: Added exact Low P-code access manifests and independent semantic manifests to the loop-carried pointer PHI and parallel-edge PHI tests. The loop oracle requires both PHI alternatives, the uncertain +0x08 field, the unresolved guard frontier, and no SameObject claim between the PHI pointer and stride-advanced pointer. The parallel-edge oracle requires the +0x08 MUST field and a MAY PHI-alternative relation while the existing test verifies two distinct CFG edge identities and contexts.
- Validation for the PHI continuation: ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryStress.LoopCarriedPointerPhiKeepsFieldEvidenceAndTerminates:ClassRecoveryStress.ParallelPhiEdgesRemainDistinctWithoutInventingObjectAlternatives` passed both selected GoogleTests and Mermaid validation (CTest total 11.12 seconds; wrapper wall-clock 103.4 seconds including CMake reconfiguration and the affected C++ module rebuild). No golden reports were rewritten.
- The focused PHI test-target rebuild recompiled the service test modules because CMake regenerated their dependency graph; this accounted for most elapsed time. No source or oracle failure occurred. The next milestone is to decouple the reusable fixture-oracle contract from the report-test module so interprocedural and guard tests can use the same raw/typed manifests without creating a C++ module import cycle, then keep extending the explicit matrix.

### Typed interprocedural-oracle continuation

#### Execution Timeline
- 2026-10-17 23:49 UTC: Created savepoint commit `33c0837b` and continued the active PSM goal.
- 2026-10-17 23:50-23:54 UTC: Added independent raw/typed manifests to loop-carried and parallel-edge PHI tests; both selected tests and report Mermaid validation passed.
- 2026-10-17 23:54-23:58 UTC: Decoupled the oracle's input from report-only fixture records. It now accepts a function key plus immutable local DFG; the report-test module exports an adapter. Refreshed stress/dispatch callsites and verified six targeted tests.
- 2026-10-17 23:58-2026-10-18 00:08 UTC: Added direct-call target/kind expectations to S1.1 nested return relay, S1.2 scalar repeated-call, and pointer repeated-call fixtures. Added independent MUST field / MAY route / MUST_NOT object expectations and enforced at least one raw access or call in each machine manifest. Updated test navigation docs and the active plan progress notes.

#### Implementation Details
- Refactored [the fixture oracle module](../services/class-recovery/tests/class_recovery_fixture_oracle.cppm) to use `FixtureOracleFunctionGraph`, eliminating its dependency on the report fixture module and allowing the main integration test module to import and re-export the reusable typed oracle. `oracle_function_graphs` adapts report fixtures without forwarding their source sketches.
- Added `FixtureExpectedMachineCall`. The fail-fast raw validator now verifies the anchored Low P-code CALL/CALLIND operation, retained call-boundary kind and optional direct target, explicit ABI profile, pointer-width argument slot, and raw accesses. An empty raw machine manifest fails instead of appearing validated.
- The loop-carried PHI case requires the exact +0x08/4 LOAD, both ordered MAY PHI relations, an unknown field result/frontier, and no `SameObject` relation from the PHI to its stride-advanced pointer. The parallel-edge case requires the +0x08 MUST field and MAY PHI relation while preserving separate edge IDs and contexts.
- S1.1 now checks the exact leaf read, top write and user read; all three direct call target addresses; the three corresponding MUST field rows; and the MAY `SameObject` route from the leaf's RAX result to the user's call effect.
- S1.2 scalar coverage validates both raw direct call targets, requires both call-argument and call-return semantic relations, and forbids unguarded `SameObject` between the distinct actual values. The pointer-valued S1.2 case additionally checks the raw +0x10/4 LOAD and two callsite-specific argument/return routes through one shared callee formal.
- Updated [test documentation](../services/class-recovery/tests/README.md) and [fixture documentation](../services/class-recovery/tests/fixtures/README.md) to describe the graph-only oracle and call-boundary expectations.

#### Problems and Resolutions
- The first S1.1 compile used a nonexistent `call_return_transfer` transformation name; the contract enumerator is `call_return`. Corrected after a compile-only failure (9.7 seconds).
- The first S1.1 typed relation used the leaf's RCX entry as the return-route source. The existing report and model showed the call-return relation starts at the returned RAX value. Re-anchoring it to that exact output fixed the test; the failed GoogleTest run took about 77 seconds including dependency rebuild and Mermaid validation.
- Adding raw call manifests to the main test module exposed missing direct `AddressSpaceId` and `PcodeOpcode` names. Added the explicit imports/using declarations after two short compile failures (11.6 and 9.0 seconds) and one later 7.8-second compile failure.
- The pointer-call raw manifest initially anchored the LOAD at `callee_entry+1`; the fixture emits its INT_ADD/LOAD/COPY as one instruction with ordinals 0/1/2. The raw oracle caught the wrong instruction address before semantic assertions. Corrected the anchor to `callee_entry`, ordinal 1; the test passed afterward.
- These failures exposed test-oracle mistakes only; no production service change was made. No report golden was rewritten.

#### Validation
- Passed ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryStress.LoopCarriedPointerPhiKeepsFieldEvidenceAndTerminates:ClassRecoveryStress.ParallelPhiEdgesRemainDistinctWithoutInventingObjectAlternatives`: both GoogleTests and Mermaid validation passed (CTest 11.12 seconds; wrapper 103.4 seconds).
- Passed the oracle-module refactor filter covering PHI, dispatch and malformed-manifest tests: selected GoogleTests and Mermaid validation passed (CTest 11.64 seconds; wrapper about 85.7 seconds).
- Passed focused S1.1 relay after correcting the RAX route anchor (CTest 12.08 seconds; wrapper about 77 seconds).
- Passed the four-case combination covering S1.1, scalar S1.2, and both PHI cases (CTest 8.25 seconds; wrapper about 65.6 seconds).
- Passed the pointer-valued S1.2 test after correcting its raw instruction address (CTest 9.01 seconds; wrapper about 65 seconds).
- Passed the final combined filter with 9 GoogleTests spanning malformed oracle handling, PHI variants, S1.1/S1.2, signed vbtable and two-stage vtable feedback. Mermaid validation passed; CTest 8.35 seconds, wrapper about 63.8 seconds. Snapshot mode stayed VERIFY and no golden was rewritten.
- In total, 12 focused wrapper invocations were used in this continuation: six passed on first execution, six exposed compile or oracle-anchor issues recorded above and then corrected. No full suite was repeated because the previous full 87-test VERIFY suite had already passed before this test-only expansion; a broader Class Recovery VERIFY is planned after the next scenario batch.
- `git diff --check` will be rerun before the next savepoint. No formatter or static analyzer was used, consistent with repository instructions.

#### Performance and Process Reflection
- Wall-clock was about 19 minutes from the 23:49 UTC savepoint to the 00:08 UTC update. Estimated work split: 7 minutes investigating test/module dependencies and report anchors, 7 minutes editing oracle/test/docs, 4 minutes building/running/waiting, and 1 minute reporting/review. Focused C++ builds repeatedly recompiled several module interfaces after module graph changes; this is the dominant cost.
- Twelve focused wrapper invocations included six failures: one wrong transformation enum, one mistaken semantic endpoint, three compile/name-resolution errors, and one wrong raw instruction address. The errors were localized and the final focused combined run passed. Using source report ledgers and fixture instruction constructors before writing each anchor would have avoided the two endpoint/address retries.
- Each wrapper also ran the Mermaid validator across the Class Recovery report corpus. This added roughly 8-12 seconds per CTest invocation but verified the generated reports remained parseable; no snapshot rewrites were necessary. No subagents, concurrent worktrees, merges, rebases or file conflicts occurred.

#### Final Outcome
- Added a new validated typed-oracle slice covering S1.1, pointer/scalar S1.2, and the S1.3 loop/parallel PHI cases, and preserved the previously validated P0 dispatch/PHI raw gates. The final 9-test focused VERIFY and Mermaid scan passed; no goldens changed.
- The mandatory S1/S2/S3/M/L catalog is still incomplete, and the overall PSM goal remains active. Continue with S1.4-S1.16 and map every remaining mandatory case to raw inputs, typed outcomes, uncertainty/frontier expectations, and reports before advancing the checklist.

### S1.5 guarded shared-reader continuation (2026-10-18)

#### Execution Timeline
- 00:08-00:15 UTC (estimated): inspected the S1.5 fixture construction, semantic context contract, and operation/value occurrence mappings; strengthened the big integration test's raw and semantic assertions.
- 00:16 UTC: the first focused wrapper run compiled successfully but failed two assertions because the resolver's RCX answer had no persistent local `value_id`.
- 00:17 UTC: changed the call-input assertion to validate the resolver's documented symbolic identity (caller function, `local_entry` kind, RCX storage and non-constant result), while the independently inspected raw DFG still proves that the exact RCX SSA value feeds both the discriminator address and the call.
- 00:18 UTC: the focused mega test and Mermaid validation passed.
- 00:19 UTC: the complete Class Recovery CTest target and report validator passed in snapshot VERIFY mode; the test log reports 87 GoogleTests passed.
- 00:20 UTC: `git diff --check` passed; updated the design progress notes and this execution report. No report baselines were rewritten.

#### Implementation Details
- Extended `shared_guard_manifest` in [the mega integration fixture](../services/class-recovery/tests/class_recovery_mega_integration_tests.cppm) with exact machine accesses for the shared reader's +0x18 read, each caller's +0x08 discriminator read and the guarded +0x50/+0x58 subtype read, plus exact direct call targets for Vehicle, Ped and the intentionally unguarded caller.
- Added semantic field-manifest checks against the anchored Low P-code operations. For each shared-reader invocation context, the test now requires the call-argument relation to bind the exact caller RCX entry to the reader's RCX formal. Guarded contexts must resolve to the caller's exact discriminator LOAD, `INT_EQUAL` operation and constant 1 or 2; only the third context may remain unrefined.
- Kept the machine test independent of the semantic model: all raw prerequisites are checked before `service->build`, then the same manifest's semantic field rows are verified after model construction.
- Updated [the design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) with the S1.5 evidence and the continuing open status of P0 and the full matrix.

#### Problems and Resolutions
- The initial S1.5 run made an incorrect test assumption: `resolve_call_input` returned one exact caller-owned `local_entry` value with RCX storage but did not promise to materialize its local `value_id`. The raw graph independently identifies that local SSA value, so the query assertion now checks the resolver's public symbolic identity fields and only compares `value_id` if the resolver supplies one. No production behavior was changed.
- The first focused run lasted 22.15 seconds and failed only those two over-specific assertions. The corrected focused run passed in 20.36 seconds. No golden mismatch or Mermaid parse failure occurred.

#### Validation
- Passed ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ProgramSemanticModelMegaIntegration.RecoversComposedObjectEvidenceAcrossWholeProgramRoutes`: the mega GoogleTest and Mermaid validator passed (wrapper 20.36 seconds; CTest 8.42 seconds).
- Passed ` .\build.bat class_recovery --test --snapshot-mode=verify`: all 87 GoogleTests and the full class-recovery Mermaid report scan passed (wrapper 17.76 seconds; CTest 15.72 seconds). Existing golden reports remained in VERIFY mode and were not rewritten.
- `git diff --check` passed. The failed focused run, its 22.15-second duration, and its assertion-only cause are recorded above rather than omitted.

#### Performance and Process Reflection
- Estimated wall-clock from the prior 00:08 UTC checkpoint through this 00:20 UTC update: about 12 minutes. Estimated split: 7 minutes investigating the existing S1.5 context model and raw nodes, 3 minutes editing and reviewing, under 1 minute in the three build/test commands, and about 1 minute documenting; the remainder was analysis and tool turnaround. Exact wrapper durations were 22.15 seconds (failed focused run), 20.36 seconds (passing focused run) and 17.76 seconds (full Class Recovery validation).
- Three build/test wrapper invocations were used, with one failed test assumption and two successful validations. The full owning service test executable was run once at this checkpoint because the shared fixture oracle and several integration modules had changed; a full repository suite remains intentionally unrun.
- No parallel agents, additional worktrees, rebase, conflict, blocked file or duplicated work occurred. Inspecting `GlobalDfgSymbolicValue` before writing the initial receiver-ID assertion would have avoided the retry; future checks should distinguish stable graph identity from the deliberately optional symbolic `value_id`.

#### Final Outcome
- S1.5 now has raw-input, exact-context, call-binding, positive-field and unguarded-alternative checks, and the complete owning Class Recovery suite passes.
- This is a progress checkpoint only. P0 still lacks the complete mandatory coverage catalog, and implementation gates P1-P11 plus remaining S1/S2/S3/M/L cases are not complete; continue with S1.6 and the remaining matrix without marking the overall goal complete.

### S1.6 constructor-state continuation (2026-10-18)

#### Execution Timeline
- 00:56-01:21 UTC (approximate): resumed S1.6 from the existing savepoint, inspected the partial semantic report and traced the two frontiers on the caller's preserved RSI call effects.
- 01:00-01:04 UTC (approximate): changed the no-write target to define RAX explicitly, then confirmed that this alone did not resolve model completeness; the actual false frontier came from duplicate local reaching-definition states at converging CFG paths.
- 01:04-01:08 UTC (approximate): changed local reaching-definition visitation to distinguish guards and deduplicate already-enumerated identical bounded states. The S1.6 model then became complete, but a full Global DFG run exposed that explicit exceptional predecessors also needed their own unknown state.
- 01:08-01:15 UTC (approximate): added explicit exceptional-transfer Unknown alternatives for register and memory queries, added register- and memory-state regression assertions, and reviewed report changes before refreshing two Global DFG snapshots.
- 01:15-01:21 UTC (approximate): ran full Global DFG and Class Recovery verification, inspected final status and whitespace, and updated this report and the implementation plan.

#### Implementation Details
- Added the S1.6 fixture and reports in [the stress tests](../services/class-recovery/tests/class_recovery_stress_tests.cppm). Raw manifest assertions pin the two discriminator STOREs, tag LOAD, three payload LOADs, direct/CALLIND boundaries, explicit ABI preservation of RSI, and a concrete target return. Semantic assertions require a complete `{1,2}` current tag after direct no-write calls, separate exact STORE evidence, and three distinct field offsets. The second caller verifies that unresolved indirect targets retain Unknown alternatives and prevent a complete current-state proof.
- Updated [Global DFG reaching-definition and memory resolution](../services/global_dfg/src/global_dfg_service.cppm). Identical query states at acyclic joins are now deduplicated without being labeled as cycles; accumulated guards remain part of the visited key so route-specific states do not collapse. Exceptional predecessor edges keep known normal alternatives but add explicit Unknown register or memory state until a machine-state transfer contract is modeled.
- Added a direct exceptional memory-state regression in [Global DFG tests](../services/global_dfg/tests/global_dfg_tests.cppm) and strengthened the existing exceptional return relay test in [Global DFG integration tests](../services/global_dfg/tests/global_dfg_integration_tests.cppm) to require unresolved state while retaining the concrete leaf return.
- Added categorized raw Global DFG and semantic-model snapshots under [Class Recovery report baselines](../services/class-recovery/tests/reports/global_dfg/control_flow/ConditionalConstructorStateSurvivesNoWriteCall.md) and [semantic-model report baselines](../services/class-recovery/tests/reports/semantic_model/ConditionalConstructorStateSurvivesNoWriteCall.md). Refreshed the existing [irreducible-loop snapshot](../services/global_dfg/tests/reports/control_flow/IrreducibleThreeEntryStateMachine.md) and [exceptional-return snapshot](../services/global_dfg/tests/reports/interprocedural/ExceptionalEdgeDisqualifiesReturnRelaySummary.md) after confirming their graph sizes and known paths were preserved and their frontier reasons were more accurate.
- Updated [the implementation plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) with the S1.6 evidence and explicitly left S1.7 and the larger matrix open.

#### Problems and Resolutions
- The first focused S1.6 run failed the `known_model.complete` assertion and four report snapshot comparisons. The target's previously undefined RAX result explained an unrelated return frontier, but defining RAX alone still left the model incomplete. The remaining frontiers were caller RSI effects; source tracing showed that the local resolver treated a repeated CFG point at a diamond join as a cycle. Adding the accumulated guard to the deduplication key and treating an already-explored identical state as a fixed-point closure removed the false cycle while preserving distinct branch predicates.
- The initial implementation of that deduplication caused the exceptional return report to appear complete. This exposed a real modeling gap: exceptional edges carry control reachability but no register or memory transfer contract. The resolver now emits an Unknown alternative and `exceptional_control_transfer` frontier for both state domains while preserving the concrete normal route. Dedicated tests assert both parts of that result.
- One compile attempt failed for 6.5 seconds because a broad patch changed the visited-set declaration in the wrong method; the declaration was restored and the typed tuple was applied only inside the local resolver. The first full Global DFG test run then had 170/172 cases pass, with only the two expected golden-report differences. Those snapshots were updated after verifying the generated status and graph counts; no remaining code/test failure was ignored.
- Snapshot-mode changes from VERIFY to REWRITE and back each triggered broad CMake regeneration and recompilation of test module interfaces. This is a wrapper/configuration cost, not a source failure.

#### Validation
- Failed ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryStress.ConstructorStateSurvivesNoWriteCallAndWidensForUnknownTarget` (about 33 seconds): the class assertion still exposed unresolved preserved RSI state and four expected snapshot mismatches. The generated report showed exact raw memory values `{1,2}` but the false local cycle frontier.
- Failed the next focused build after about 6.5 seconds with an MSVC `std::set::insert` type error from a misplaced tuple-set declaration; corrected before continuing.
- ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryStress.ConstructorStateSurvivesNoWriteCallAndWidensForUnknownTarget` then built and ran the GoogleTest successfully; CTest failed only because four baselines had not yet been rewritten, and Mermaid validation passed. Wrapper duration was about 72 seconds.
- Passed the focused Class Recovery test in snapshot REWRITE mode (wrapper about 92 seconds) and again in VERIFY mode (about 91 seconds); both CTest entries passed, including Mermaid parsing.
- Before exceptional-edge handling was added, a full Class Recovery VERIFY run also passed (87 GoogleTests, CTest 19.65 seconds, wrapper 22.04 seconds); the later final run below covers the updated service.
- Passed the full Class Recovery VERIFY run after exceptional-edge handling: all 88 GoogleTests and Mermaid validation passed; CTest took 43.37 seconds, wrapper about 116 seconds.
- First full Global DFG VERIFY run ran 172 GoogleTests: 170 passed, while only the two reviewed report snapshots differed (wrapper about 64 seconds). A focused rerun confirmed both underlying tests' assertions passed and only their snapshots differed (wrapper about 89 seconds). Rewriting those two snapshots passed (about 64 seconds), then the full 172-case Global DFG VERIFY run passed (about 64 seconds).
- Added `GlobalDfgMemory.ExceptionalPredecessorKeepsMemoryStateUnknown`; its focused build/test passed (wrapper about 71 seconds). Final full Global DFG VERIFY passed with 173 GoogleTests (wrapper 9.42 seconds; CTest 7.47 seconds).
- The final Global DFG and Class Recovery VERIFY runs passed. `git diff --cached --check` flags only the renderer-preserved extra EOF blank line in the two newly generated raw DFG Markdown baselines; removing it would make those files differ from the verified generated output. Source, C++ tests, semantic reports, and edited existing snapshots have no other whitespace errors. No formatter, static analyzer, unrelated project mode or full repository test suite was run.

#### Performance and Process Reflection
- Estimated wall-clock for this S1.6 slice was about 25 minutes (first time observation 00:56 UTC; final review around 01:21 UTC). Estimated split: 8 minutes investigating resolver/report behavior, 5 minutes editing and reviewing, and 12 minutes compiling, running, waiting and regenerating baselines. The last value is dominated by Windows module rebuilds after CMake snapshot-mode switches.
- Thirteen build/test wrapper invocations were used across the slice. Five ended nonzero during iteration: one unresolved-model assertion plus stale baselines, one compile error, one post-fix Class Recovery baseline-only mismatch, one full Global DFG run with two baseline-only mismatches, and one focused exceptional-edge run with the same two stale baselines. The source/model issue and all report comparisons were resolved; final full owning suites passed.
- C++ module dependency scans caused broad rebuilds during both snapshot mode transitions. Keeping one mode active while batching report edits would avoid repeating those full test-module rebuilds. The initial patch's overly broad textual match also caused a compile retry; anchoring patches with method context would have avoided it.
- No parallel agents, additional worktrees, merge/rebase conflicts, blocked files or duplicate edits occurred. Class Recovery's independent machine oracle and exact report output made the false completeness claim and the exceptional-edge regression visible before a savepoint was created.

#### Final Outcome
- S1.6 now proves cross-block conditional constructor state `{1,2}` across established no-write calls and separately verifies widening after unresolved CALLIND. Reports show distinct payload offsets, exact current-store alternatives, and the correct completeness split.
- Global DFG no longer labels converging identical reaching-definition states as loop cycles, and exceptional control transfers now retain explicit uncertainty for register and memory state. Full Global DFG (173 tests) and full Class Recovery (87 tests plus Mermaid validation) pass in VERIFY mode.
- S1.7 inequalities/ranges/masks and all later mandatory scenarios and implementation gates remain. Continue the active implementation goal; this is not a completion checkpoint.

### S1.7 inequalities, ranges, masks and guard-subject identity (2026-10-18)

#### Execution Timeline
- About 01:21-01:47 UTC (estimated): traced guard normalization, discriminator route feasibility, telemetry boundaries and existing report fixtures; implemented same-epoch predicate handling and added raw plus semantic integration coverage.
- During the slice: one focused Class Recovery compile failed because the fixture helper lambda lacked an explicit `one_operation_instruction` import. Added the import and reran the check successfully. The failure was a test-module name-resolution issue, not a production behavior failure.
- Final validation: focused and full Global DFG and Class Recovery VERIFY runs passed; report snapshots remained valid and Mermaid parsing passed.

#### Implementation Details
- Updated [Global DFG predicate and discriminator analysis](../services/global_dfg/src/global_dfg_service.cppm) to retain the effective comparison operator, width, mask, constant, comparison operation and exact SSA LOAD subject. COPY and constant-mask chains normalize into the predicate, and predicates with the constant on the left reverse ordered comparisons correctly.
- Added bounded bit-vector interval checks for equality, inequality, signed/unsigned ordering and masked equality. Route feasibility now combines only predicates tied to the same object-relative range, exact SSA LOAD identity and memory epoch; different LOAD versions are not silently merged.
- Concrete variant evidence requires full-value equality. Inequality, range and partial-mask predicates remain useful constraints without naming a class. Interprocedural caller/callee compatibility stays unknown for non-equality predicates when the available call-boundary facts cannot establish a common memory epoch.
- Added the bounded span attribute `recode.global_dfg.infeasible_discriminator_accesses`, Global DFG regression coverage for mutually exclusive/effectively impossible predicate routes, and Class Recovery coverage for `kind != 1` plus a guard on a distinct object. Added categorized raw graph and semantic-model reports at [the raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/control_flow/S1_7InequalityAndGuardSubjectIdentity.md) and [the semantic-model report](../services/class-recovery/tests/reports/semantic_model/S1_7InequalityAndGuardSubjectIdentity.md).
- Updated [the implementation plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) with the S1.7 evidence and left S1.8 onward open.

#### Problems and Resolutions
- The first focused Class Recovery build failed because the newly added fixture lambda referred to `one_operation_instruction` without importing it into the module. Added the explicit import, then reran the focused test and full suite successfully. No production fix or baseline rewrite was needed for this failure.
- Rebuilding Class Recovery after a Global DFG module interface change recompiles dependent module interfaces and dominates the elapsed validation time. Kept verification scoped to the two owning service modes rather than running unrelated project suites.

#### Validation
- Passed ` .\build.bat global_dfg --test --snapshot-mode=verify --gtest_filter=GlobalDfgDiscriminator.ImpossibleSameEpochPredicateRoutesProduceNoVariantEvidence:GlobalDfgDiscriminator.InequalityAndUnrelatedObjectGuardDoNotNameCandidateVariant`: focused GoogleTests passed; wrapper duration 91.7 seconds including dependent module compilation.
- Passed ` .\build.bat global_dfg --test --snapshot-mode=verify`: the complete Global DFG suite passed; CTest took 12.52 seconds and the wrapper took 15.1 seconds.
- Passed ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryGuardContextIntegration.KeepsInequalityAndUnrelatedObjectSubjectsConservative`: focused semantic test and Mermaid validation passed; wrapper duration was about 100 seconds including dependent module compilation.
- Passed ` .\build.bat class_recovery --test --snapshot-mode=verify`: the complete Class Recovery suite and report Mermaid validation passed; CTest took 24.28 seconds and the wrapper took 105.5 seconds.
- Unstaged `git diff --check` found no whitespace errors; Git reported only the repository's LF-to-CRLF working-copy conversion notices. The staged check flagged one renderer-preserved trailing blank line in the new raw report; the report passed snapshot VERIFY byte-for-byte, so that generated content was retained. Snapshot mode stayed VERIFY and no unrelated/full-repository suite, formatter or static analyzer was run. The duration of the first failed compile attempt was not captured separately.

#### Performance and Process Reflection
- Estimated S1.7 wall-clock duration is 26 minutes, using the last S1.6 milestone timestamp and the current review time. Estimated allocation: 7 minutes source/plan investigation, 7 minutes implementation and tests, 10 minutes compile/test waits, and 2 minutes report review. Dependent C++ module recompilation made focused wrapper runs much longer than their CTest execution.
- Four successful validation wrapper invocations covered both focused cases and both full owning suites, plus one failed focused compile attempt. The complete suites were run once each after the implementation stabilized; no expensive unrelated suite was run. The explicit import omission caused one avoidable compile retry; checking module-visible helper names while composing the fixture would make the loop faster.
- No parallel agents, worktree conflicts, rebases, blocked files or duplicated work occurred. Snapshot VERIFY and Mermaid parsing were retained for the new reports, and no formatter/static analyzer was run because the repository instructions prohibit them unless explicitly requested.

#### Final Outcome
- S1.7 is implemented and validated: same-epoch infeasible predicate routes are rejected, exact guard-subject identity is preserved, and non-equality/partial-mask evidence cannot be promoted to a concrete variant. Raw and semantic reports are checked in with validated Mermaid diagrams.
- The full Program Semantic Model objective remains active. S1.8 and the remaining S1/S2/S3/M/L cases and P0/P2-P11 implementation gates still require work.

### S1.8 conditional packet payload overlays (2026-10-18)

#### Execution Timeline
- About 01:47-02:00 UTC (estimated): inspected the S1.8 fixture requirements and existing field-context/layout-shape contracts, then added a machine-only packet parser and assertions for overlapping guarded reads.
- 01:53 UTC (approximate): the first focused VERIFY run passed the fixture's initial graph, guard, discriminator, and report checks. Added a public `get_group` query check and clarified in the report that the merged shape is an evidence envelope rather than one simultaneous source layout.
- 01:54-02:00 UTC (approximate): regenerated the changed Markdown snapshots in REWRITE mode, returned CMake snapshot mode to VERIFY, ran the complete Class Recovery suite, reviewed the generated layouts and CFG, and updated the test documentation and design progress notes.

#### Implementation Details
- Added [the packet overlay fixture and integration case](../services/class-recovery/tests/class_recovery_tests.cppm). One two-byte opcode LOAD at +0x02 controls a four-byte and an eight-byte LOAD at the same +0x04 payload start. The second payload route keeps both `opcode != 5` and `opcode == 6` predicates.
- The test verifies exact field offsets, widths, one candidate object view, separate context IDs, and the public `get_group` result. It also asks Global DFG for discriminator evidence and requires value 5 to name the four-byte access and value 6 the eight-byte access.
- The observed-layout signature retains the three physical spans (+0x02/2, +0x04/4, +0x04/8), but the report calls that merged signature an evidence envelope. It lists packet variants, a tagged union and a network-buffer parser as compatible interpretations, and forbids unsupported inheritance, vptr, allocation-boundary and SameType claims.
- Added paired categorized snapshots at [raw Global DFG](../services/class-recovery/tests/reports/global_dfg/control_flow/S1_8PacketOverlayLayouts.md) and [semantic model](../services/class-recovery/tests/reports/semantic_model/S1_8PacketOverlayLayouts.md), and documented the fixture in [the test guide](../services/class-recovery/tests/README.md). No production contract or service code changed; the public context-bearing field rows are the machine evidence from which clients distinguish the alternatives.
- Updated [the implementation plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). S1.9 and later requirements remain open.

#### Problems and Resolutions
- The report initially showed the combined observed shape without explicitly calling out that it merges observations from mutually exclusive contexts. Clarified the report explanation to call it an evidence envelope and kept the exact predicate on each source field row. The distinction prevents a consumer from reading the aggregate slot list as proof that both payload widths coexist in one runtime declaration.
- The report explanation changed after the first focused pass, so the snapshots were deliberately rewritten once and then verified in the default VERIFY mode. Switching snapshot mode caused two broad CMake reconfigurations and dependent test-module recompiles; no source or assertion failure occurred.

#### Validation
- Passed ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryGuardContextIntegration.KeepsPacketOverlayLayoutsConditionalAndNonHierarchical`: initial focused fixture and Mermaid run passed; wrapper took about 135 seconds (CTest about 15.6 seconds).
- Passed ` .\build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryGuardContextIntegration.KeepsPacketOverlayLayoutsConditionalAndNonHierarchical`: regenerated the two intended report baselines; the focused test and Mermaid validator passed (wrapper about 163 seconds, CTest 17.63 seconds).
- Passed ` .\build.bat class_recovery --test --snapshot-mode=verify`: all 90 GoogleTests passed; CTest took 25.16 seconds and Mermaid validation parsed 2,361 diagrams across 375 Markdown reports (wrapper about 120 seconds).
- `git diff --cached --check` reported only one renderer-preserved trailing blank line at EOF in the raw Global DFG report; the same generated report passed snapshot VERIFY unchanged. Git also emitted its normal LF-to-CRLF working-copy notices.
- Snapshot mode is now VERIFY. No Global DFG source changed in this slice, so the full Global DFG suite was not repeated; it passed at the preceding S1.7 savepoint. No unrelated project suite, formatter or static analyzer was run.

#### Performance and Process Reflection
- Estimated S1.8 wall-clock duration is about 13 minutes, based on the 01:47 and 02:00 UTC checkpoints. Estimated split: 4 minutes inspecting the contracts and fixture rules, 4 minutes editing assertions and documentation, 4.5 minutes in CMake/test/report execution and waits, and 0.5 minute final review.
- Three build-wrapper invocations completed successfully: an initial focused VERIFY, an intentional focused REWRITE after the report explanation changed, and the final full Class Recovery VERIFY. The mode transitions each rebuilt test module dependencies; keeping snapshot mode fixed and adding explanatory language before the first run would have avoided the duplicate rebuild.
- The full owner suite was run once after final edits; its scale case took 11.1 seconds and the Markdown parser took 12.6 seconds. No build/test failure, agent parallelism, worktree conflict, rebase, blocked edit or duplicated work occurred.

#### Final Outcome
- S1.8's machine evidence and negative requirements are covered: context-specific overlapping payload widths remain queryable, exact discriminator values stay bound to their own accesses, and the model does not choose between packet, tagged-union or buffer interpretations or claim a C++ hierarchy.
- The full PSM/class-recovery objective remains active. S1.9 and subsequent mandatory fixtures, public projection/query work and the remaining P0/P2-P11 gates are not complete.

### S1.9 embedded subobjects, pointer dereferences and adjusted call views (2026-10-18)

#### Execution Timeline
- About 02:00-02:12 UTC (estimated): inspected the S1.9 contract, added three machine-only functions, exact range and relation assertions, and paired reports with two traversal origins.
- During validation, fixed a missing explicit Global DFG helper import, then corrected an assertion to compare the call resolver's post-COPY RCX value with the call-argument source endpoint rather than the preceding arithmetic SSA value.
- After reviewing the generated snapshots, corrected two explanatory C sketches whose return/observer descriptions did not match the fixture's actual Low P-code. Regenerated snapshots and reran the complete suite in VERIFY mode.

#### Implementation Details
- Added [the S1.9 fixtures and assertions](../services/class-recovery/tests/class_recovery_tests.cppm). The first function reads an inline value at owner `+0x1c` and a pointer slot at owner `+0x28`, then reads child `+0x14`. The wrapper computes owner `+0x08`, copies it into RCX and calls a reader that uses its local `+0x10` field.
- Assertions bind each field row to the exact raw memory access and prove that the pointer child has a separate owner group, remains related to its slot owner, and is not flattened to `+0x3c`. They also call the public Global DFG resolver, require the adjusted actual at the call boundary, preserve its address-view relation and invocation context, and verify the callee field projects to owner `+0x18` only for that call.
- Added backward and forward traversal origins for the loaded child pointer and adjusted receiver. The machine sketches now match the source operations in the fixture and remain explanation-only inputs.
- Generated [the raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/memory/S1_9EmbeddedSubobjectVersusPointerDereference.md) and [the semantic-model report](../services/class-recovery/tests/reports/semantic_model/S1_9EmbeddedSubobjectVersusPointerDereference.md), and documented the case in [the test guide](../services/class-recovery/tests/README.md). Updated [the implementation plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

#### Problems and Resolutions
- The first focused build failed because the wrapper fixture used `FlowInfo` and `FlowKind` without importing their owning Core module declarations. Added the explicit imports; the next run compiled.
- The first runtime assertion expected `resolve_call_input` to return the arithmetic's unique-space output. The resolver correctly returned the post-COPY RCX SSA output consumed by the call. Updated the assertion to validate that exact value and its exact-bits predecessor relation.
- Report review found that the original C sketches showed a returned sum and an observer call that the authored P-code did not contain. Changed them to describe the computed-but-discarded float expressions actually present, then refreshed both snapshots.
- One report-inspection `rg` command failed because its regular expression left `+` unescaped; repeated the check with fixed-string matching. This was a query typo and did not affect source or validation.

#### Validation
- Focused S1.9 GoogleTest and Mermaid validation passed after the resolver assertion was corrected; the subsequent report-only sketch edit was followed by a focused REWRITE run, which passed and refreshed the two report snapshots.
- Passed ` .\build.bat class_recovery --test --snapshot-mode=verify`: the full suite ran 91 GoogleTests successfully; the two CTest entries passed in 18.61 seconds, with the wrapper completing in about 71 seconds after the snapshot-mode reconfiguration and dependent module rebuild. Mermaid validation parsed 2,391 diagrams across 379 reports.
- `git diff --cached --check` reports one renderer-preserved blank line at EOF in the raw Global DFG snapshot. VERIFY passed on that exact generated content, so the report was kept byte-for-byte. Git also emitted LF-to-CRLF working-copy notices.
- Snapshot mode is VERIFY. No Global DFG implementation changed, so its suite was not rerun. No unrelated suite, formatter, or static analyzer was run.

#### Performance and Process Reflection
- Estimated S1.9 wall-clock duration was about 12 minutes, including roughly 4 minutes of fixture/report review, 3 minutes of edits, and 5 minutes of build/test waits and report inspection. The final full VERIFY took about 71 seconds; its CTest portion took 18.61 seconds. Focused attempts included one compile failure and one incorrect test expectation before the passing run; their durations are estimates from the command sessions (about 87 and 78 seconds). The later REWRITE took about 97 seconds, including a dependency rebuild and Mermaid parsing.
- Three focused test invocations were used: initial compile/debug iterations and final report REWRITE; then one full Class Recovery VERIFY checked the final fixture and both snapshots. Keeping the documented source sketch aligned before the first report generation would have avoided the additional REWRITE and configuration switch.
- No parallel work, worktree conflict, rebase, or blocked-file delay occurred. The wrapper's snapshot-mode switch triggered substantial dependent module recompilation; the final full suite was not repeated after documentation-only edits.

#### Final Outcome
- S1.9 is covered by exact raw-range checks, public call-input resolution, contextual field projection, distinct embedded/pointee identity, prohibited flattening/equality claims, and paired validated traversal reports.
- The full Program Semantic Model objective remains active. S1.10 and later mandatory scenarios, public projection/query work, and the remaining P0/P2-P11 gates still require implementation.

### S1.10 nullable recursive linked-node paths (2026-10-18)

#### Execution Timeline
- 02:18-02:34 UTC (estimated): inspected the S1.10 fixture contract, extended the machine-only linked-list walk, added exact raw-access and semantic owner assertions, and reviewed both generated traversal reports.
- During focused validation, corrected the test fixture and assertions in response to four failures: a missing public helper/import/type mismatch at compile time, an asserted pointee view without a dereference in the Low P-code, an implicit RCX entry value without a local SSA ID, and an assumed direct exact-bits relation between sibling COPY outputs. No production service defect was demonstrated.
- Generated the paired snapshots in REWRITE mode, returned snapshot mode to VERIFY, documented the case and plan progress, and ran the complete Class Recovery suite after the final source comments were reviewed.

#### Implementation Details
- Added [the linked-node machine fixture and test](../services/class-recovery/tests/class_recovery_stress_tests.cppm). `World` exposes `head` at `+0x00` and `last` at `+0x08`; `Link` exposes `next` at `+0x00`, `previous` at `+0x08`, and `value` at `+0x10`. The walk has a back-edge PHI and a 64-iteration cap. It checks `next != nullptr` before reading `next->value`, so the test observes a real nested pointer path and a distinct pointee owner.
- A second function stores reciprocal `next`/`previous` links. A wrapper materializes the incoming node into both Microsoft x64 argument registers; the resolver-backed assertions compare the COPY producers' shared SSA source and require exact-bit provenance from that source to each call actual. This evidence is callsite-specific and does not claim that formal pointers are globally equal.
- Assertions pin all eight raw LOAD/STORE ranges, the loop PHI's back-edge, four explicit conditional branches, World-versus-Link-versus-child owner separation, bounded model group count and pointer-propagation depth, and the absence of a must-SameObject claim between current and next values. The two traversal origins follow the World head route and loaded `next` route through the null check, child LOAD, and loop cycle.
- Added paired categorized reports at [the semantic-model report](../services/class-recovery/tests/reports/semantic_model/S1_10LinkedNodeCycleKeepsObjectViewsSeparate.md) and [the raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/control_flow/S1_10LinkedNodeCycleKeepsObjectViewsSeparate.md). Updated the [Class Recovery test guide](../services/class-recovery/tests/README.md) and [PSM implementation plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). The source sketch reflects the fixture's guarded nested read and is explanation-only.

#### Problems and Resolutions
- The first test implementation referenced a test-only occurrence helper and enum spelling not visible from the stress module, and constructed raw-oracle graph rows from references instead of the required shared graph snapshots. Used the module's exported `fixture_occurrence`, the actual `operation_output` kind, and the graph `shared_ptr`s. This was a test-module compile issue.
- The first owner assertion expected a loaded `next` pointer to have a pointee object group even though the graph only passed it into the loop PHI. Added a branch-guarded `next->value` LOAD, which supplies the required pointee-use evidence and makes the multi-level route visible in both reports.
- The call resolver correctly returned an implicit local-entry symbol without a local SSA value ID for untouched RCX. Updated the wrapper to save the input into a register and copy that SSA value into both RCX and RDX before the call. Then checked both resolved actuals against their shared COPY source; exact-bit relations point from the common source to each destination rather than directly between sibling outputs.
- Generated traversal labels and report diagrams contain guard expressions and delimiters; the pinned Mermaid validation accepted every report fence. The final snapshots match in VERIFY mode.

#### Validation
- Focused command ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryStress.LinkedNodeCycleKeepsPointerViewsSeparateAndTerminates`: the final focused run passed the new GoogleTest and Mermaid CTest entries (2/2), taking about 43.7 seconds including compile/link and validation. Four earlier focused attempts failed during the fixture/API/assertion corrections described above; their wrapper durations were estimated from session output (about 88 seconds, 60 seconds, 34 seconds, and 44 seconds).
- Focused snapshot command ` .\build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryStress.LinkedNodeCycleKeepsPointerViewsSeparateAndTerminates`: passed and generated both new report baselines; wrapper took about 92 seconds including snapshot-mode reconfiguration and dependent module rebuild.
- Full command ` .\build.bat class_recovery --test --snapshot-mode=verify`: passed twice after report generation, with the second run following final source-comment review. The final run passed all 92 GoogleTests in 17.19 seconds and Mermaid validation in 14.21 seconds (2/2 CTest entries; 31.43 seconds CTest total; about 60 seconds wrapper duration). The parser accepted 2,421 Mermaid diagrams across 383 Markdown reports.
- Source and documentation whitespace checks passed; Git emitted only its normal LF-to-CRLF working-copy notices. The staged check flags one final blank line in the raw Global DFG report, which the report generator preserves and the final snapshot VERIFY accepted byte-for-byte. Snapshot mode is VERIFY. No Global DFG production code changed, so its suite was not repeated. No unrelated project suite, formatter, or static analyzer was run.

#### Performance and Process Reflection
- Estimated wall-clock duration was 16 minutes from the S1.10 start checkpoint at 02:18:42 UTC through final VERIFY at 02:34:47 UTC. Approximate allocation: 4 minutes reading the fixture/report contracts, 5 minutes implementing and debugging, 6 minutes in builds and validation waits, and 1 minute reviewing diagrams and documentation. Timing categories are estimates from command-session durations and the UTC checkpoints.
- Six focused VERIFY invocations were used across the iterations: four nonfinal failures followed by a passing run; the focused REWRITE and two full VERIFY invocations also completed. The full suite was intentionally run after report generation and repeated after adding required branch rationale comments to the module. These runs cover the owning service and final source state without running unrelated project tests.
- The main avoidable delay was asserting a pointee root before the fixture dereferenced the loaded pointer, followed by treating sibling exact copies as a direct relation instead of checking their common source. Starting from the raw Low P-code oracle and tracing each expected relation's endpoints before writing owner assertions would reduce retries. Snapshot mode switching caused one broad dependency rebuild, which was necessary to create baselines and restore VERIFY.
- No parallel agents, worktree conflicts, rebase, blocked files, or duplicated edits occurred.

#### Final Outcome
- S1.10 now covers nullable two-/three-level pointer paths, recursive next-pointer evidence, the bounded CFG cycle, reciprocal pointer stores, same-callsite self-alias actuals, distinct slot and pointee views, and paired Mermaid-validated traversal reports.
- The broader PSM implementation goal remains active. S1.11 and later mandatory cases, public projection/query work, and the remaining P0/P2-P11 gates still require implementation and validation.

### S1.11 bounded affine arrays, strength-reduced strides, and guards (2026-10-18)

#### Execution Timeline
- Approximately 02:34-03:11 UTC: expanded the automatic fixture from grid/SOA-only coverage into a combined AoS, strength-reduction, wrapping-shift, 2D grid, and SOA case; then reviewed the report routes and exercised snapshot generation.
- During iteration, fixed a declaration-order compile error in the test fixture, corrected the affine parser to handle 32-bit indices multiplied in a 64-bit result when full-domain overflow checks prove safety, and fixed a nullable frontier assertion. A later full-suite run exposed the existing compressed-handle regression; traced its operand chain, retained loaded scalar sources for nested affine expressions, and refreshed only the two affected compressed-handle snapshots.
- Returned CMake snapshot mode to VERIFY, ran the complete Class Recovery suite after the compressed-handle fix, then ran it again after clarifying equal-width COPY handling in the affine parser. The last run is the validation for the final code state.

#### Implementation Details
- Extended [the stress fixture and integration test](../services/class-recovery/tests/class_recovery_stress_tests.cppm) with a 16-byte `ParticleBatch` AoS, a 20-byte record addressed by `((i << 2) + i) * 4`, a deliberately wrapping 32-bit shift, a 2D grid with independent row/column equations, and three count-bounded SOA lanes.
- Reworked [the affine address parser](../services/class-recovery/src/class_recovery_service.cppm) to recover one-source coefficients through bounded `ZEXT`, `INT_LEFT`, `INT_ADD`, and `INT_MULT` chains. Each intermediate scale must fit the complete unsigned source domain in its output width. Explicit widening before shifts may produce an exact stride; same-width shifts that can discard high bits remain opaque. Nested loaded scalars and exact-width COPYs may seed arithmetic, while bare outer address operands are not guessed as indices.
- The test pins the AoS count at `+0x00`, `z` at `+0x18`, flags read/write at `+0x1c`, the exact 16-byte index, and both `i < count` and `i < 32` on one route. It checks the 20-byte stride against its original index, keeps the wrapped expression behind an opaque frontier, preserves independent grid strides 128 and 16 plus bounds 4 and 8, and keeps all three SOA owners distinct with their respective count guards.
- Added and reviewed paired [semantic-model](../services/class-recovery/tests/reports/semantic_model/MultidimensionalGridAndSoaUseIndependentAffinePaths.md) and [raw Global DFG](../services/class-recovery/tests/reports/global_dfg/control_flow/MultidimensionalGridAndSoaUseIndependentAffinePaths.md) reports. Each shows source intent, machine operations, CFG, field evidence, and backward/forward Mermaid traversals for the exact shift, wrapped shift, strength-reduced multiply, grid, and SOA routes. The flags' physical four-byte read/write remains explicit; bit-range projections are identified as machine projections rather than a source-level C bitfield claim.
- Updated the [service README](../services/class-recovery/README.md), [test guide](../services/class-recovery/tests/README.md), and [implementation plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

#### Problems and Resolutions
- The first 2D-grid attempt found no affine terms because the parser required the variable operand width to equal the multiplication result width. The fixture widens a 32-bit index into a 64-bit multiply; allowing narrower unsigned operands only when the full-domain product fits the result restores that path without accepting overflow.
- The initial recursive parser regressed S3.5 compressed handles because the scale expression starts at a memory-loaded 32-bit scalar, then uses `ZEXT` and a 64-bit multiply. Nested LOAD scalars are now accepted as affine origins, while the existing test still rejects pointer typing for the handle and requires a separate pool owner. The generated report correctly identifies the original handle LOAD (O10) as the stride source instead of its extended copy (O11); the two reviewed snapshots were updated.
- The wrapping-shift negative case remains opaque because the shift executes at 32 bits before extension. This prevents a modular bit-vector operation from being misrepresented as a mathematical stride.
- A final review corrected the equal-width COPY rule: COPY preserves the affine bits across distinct SSA storage locations, so source/output width equality is the relevant condition. Full VERIFY passed again after this change.
- Two early compile attempts failed on fixture declaration order and optional-frontier access; both were corrected before report rewrite. Those were compile/test authoring issues, not service runtime failures.

#### Validation
- Focused fixture build/test and Mermaid validation passed after the grid-width and frontier fixes. Across the iteration, the first affine-parser run failed the grid term assertion; the corrected retry passed. The declaration-order and optional-frontier compile failures were also followed by passing focused runs. The exact focused wrapper durations recorded from command sessions were approximately 144 seconds, 38 seconds, 8.6 seconds (failed compile), 35 seconds, 104 seconds (failed grid assertion), 76.6 seconds (pass), 10.8 seconds (failed compile), and 46.6 seconds (pass); the first two runs also covered report generation/review.
- The first full ` .\build.bat class_recovery --test --snapshot-mode=verify` after affine normalization found the compressed-handle regression: 91 of 92 GoogleTests passed, while Mermaid validation passed. After the LOAD-origin fix, the focused command ` .\build.bat class_recovery --test --gtest_filter=ClassRecoveryStress.CompressedHandleRemainsAnIndexedScalarBeforePoolDereference --snapshot-mode=rewrite` passed both CTest entries and refreshed the two intended baselines (about 99.2 seconds).
- Full ` .\build.bat class_recovery --test --snapshot-mode=verify` passed after the baseline rewrite; CTest completed in about 25.34 seconds, with the GoogleTest executable and Mermaid validator both passing. The final rerun of that same command after the COPY-width clarification also passed: 2/2 CTest entries, GoogleTests in 11.63 seconds, Mermaid validation in 12.81 seconds, 24.48 seconds total CTest and about 94.6 seconds for the wrapper including module recompilation.
- Final `git diff --check` passed after the COPY-width edit; Git emitted only normal LF-to-CRLF working-copy conversion notices. Snapshot mode is VERIFY. The Global DFG implementation and contracts were not changed in this slice, so its suite and unrelated project suites were not repeated. No formatter or static analyzer was run.

#### Performance and Process Reflection
- Estimated wall-clock duration is about 38 minutes, from the S1.10 milestone near 02:34 UTC through the final validation near 03:11 UTC. Estimated split: 7 minutes fixture/report/plan review, 10 minutes source and documentation edits, 18 minutes builds/tests and waits, and 3 minutes final report/diff inspection. The build/test allocation includes repeated C++ module recompilation caused by the affine parser and two deliberate snapshot-mode transitions.
- At least eight focused validation attempts were used while correcting fixture, compile, and parser issues; one compressed-handle focused REWRITE followed the initial full-suite failure. The complete Class Recovery VERIFY was run three times in this slice: one run exposed the compressed-handle regression, and two later runs passed. Mermaid validation ran with each wrapper invocation; the final reports were parsed as part of the last complete run.
- The longest avoidable loop came from running the full suite before validating that the new nested affine leaf rule preserved the older compressed-handle case. Adding a small parser-level table of accepted/rejected bit-vector shapes before introducing the combined fixture could shorten future work. The bounded source-domain proof and report inspection prevented relaxing the parser into an unchecked pattern matcher.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated edits occurred. The focused feature mode was used throughout; no unrelated full-project suite was run.

#### Final Outcome
- S1.11 is implemented with exact versus wrapping affine distinctions, strength-reduced stride recognition, independent AoS/grid/SOA owner paths, conjunctive bounds, paired traversal reports, and regression coverage for compressed scalar handles. The complete Class Recovery VERIFY suite and all checked report Mermaid blocks pass.
- The broader Program Semantic Model objective remains active. S1.12 and later mandatory cases, plus the remaining public projection/query, persistence, compiler-lowering, and scale gates, still require work.

### S1.12 unaligned packed spans, overlaps, and conditional views (2026-10-18)

#### Execution Timeline
- 03:14 UTC: started by comparing the S1.12 machine fixture requirements with existing wide-copy/SUBPIECE, unaligned-bitfield, and packet-overlay tests. The new case will connect the currently separate behaviors in one paired-report fixture.

- Approximately 03:17-03:21 UTC: added the two Low P-code functions, exact physical-span/guard assertions, five traversal origins, documentation, and paired snapshots. Iterated on fixture expectations after inspecting the emitted bit mappings and field occurrence provenance.
- Approximately 03:22 UTC: generated the two S1.12 report baselines in REWRITE mode and inspected the semantic report's physical field rows, endian metadata, source sketches, and raw traversal diagrams.
- Approximately 03:24-03:26 UTC: switched snapshots back to VERIFY and ran ` .\build.bat class_recovery --test --snapshot-mode=verify`. CMake reconfigured, rebuilt the test executable, and both registered CTest entries passed.
- 03:26 UTC: reviewed the final diff and Mermaid/report output; this S1.12 savepoint is ready to commit. The overall PSM task continues with S1.13 and later gates.

#### Implementation Details
- Added [the packed-wire and conditional-overlap fixtures](../services/class-recovery/tests/class_recovery_packed_integration_tests.cppm). The first function reads +0/1B, unaligned +1/2B, +3/1B, +4/4B, and overlapping +0/8B from one receiver. It extracts flags bits `[2,5)` with `INT_RIGHT`, `INT_AND`, and `INT_ZEXT`. The second function selects between one +0/8B floating use and two integer reads at +0/4B and +4/4B under mutually exclusive CFG guards.
- Assertions preserve the provider's explicit little-endian fact, all five machine byte spans, their shared wire owner, the exact logical bit slice, and the actual transparent value-flow projections. They require distinct complete contexts for the floating and integer alternatives and prohibit inferring a source union or unconditional SameType conclusion from overlapping accesses.
- Added five report traversal origins and paired [semantic-model](../services/class-recovery/tests/reports/semantic_model/PackedUnalignedOverlapRetainsByteSpans.md) and [raw Global DFG](../services/class-recovery/tests/reports/global_dfg/bitfields/PackedUnalignedOverlapRetainsByteSpans.md) snapshots. The semantic report retains all eight physical accesses across both functions and nine field observations; the raw report visualizes the operations and transparent traversal routes. The Mermaid validator accepts the generated diagrams.
- Updated the [test guide](../services/class-recovery/tests/README.md), [service README](../services/class-recovery/README.md), and [PSM design continuation](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). No Global DFG production behavior changed in this slice.

#### Problems and Resolutions
- The first compile attempt exposed test-module authoring issues: the helper used an unavailable `FunctionKey` name, an inferred array type did not match its API contract, and a GoogleTest macro expression contained template commas. Replaced the key parameter with a generic lambda, spelled out the array element type, and named the optional range before the assertion.
- Initial semantic assertions confused the full right-shift mapping with the later mask projection and expected the field row to point at an intermediate value. Inspection showed the shift maps source `[2,8)` to destination `[0,6)`, the AND preserves only exact lane `[0,3)`, and the logical observation's content occurrence is the widened carrier. Assertions now test each stage at its actual endpoint.
- A subsequent assertion described the constant-mask lane as extraction semantics. Since the selected mask lane is an exact identity within its local range, the test now requires `exact_identity`/`exact_mapping` for the AND and reserves `extraction_or_composition` for the shifted bit selection. These were test expectation corrections; no service defect was found.
- Snapshot REWRITE reconfigured CMake and caused a broad dependent rebuild. Returning to VERIFY also rebuilt the Class Recovery test target; dependencies were already installed and both runs completed successfully.

#### Validation
- ` .\build.bat class_recovery --test --gtest_filter=ClassRecoveryPackedIntegration.PackedUnalignedOverlapRetainsByteSpans --snapshot-mode=rewrite` passed and created the two categorized snapshots. Wrapper duration was about 25.3 seconds, including Mermaid validation.
- Final ` .\build.bat class_recovery --test --snapshot-mode=verify` passed: CTest 2/2, with `class_recovery_tests` in 11.45 seconds and `class_recovery_mermaid_validation` in 14.23 seconds (25.91 seconds CTest total; approximately 135.5 seconds wrapper wall time including CMake reconfiguration and module rebuild).
- Focused iteration had one compile failure and two assertion-failure runs before the final focused REWRITE. The compile failure took approximately 95 seconds; the first semantic mismatch run took approximately 62 seconds; the incorrect AND-relation expectation took approximately 27 seconds. Their causes and fixes are recorded above.
- `git diff --cached --check` reports one intentional extra blank line at EOF in the generated raw Global DFG report; the report generator preserves that byte-for-byte snapshot formatting and the full VERIFY suite accepts it. All source/document changes have no whitespace errors. The generated semantic report was manually inspected for byte offsets, widths, endian declaration, guard contexts, and field ownership; the raw report's diagrams were accepted by the pinned Mermaid validator. Snapshot mode is back to VERIFY. No full Global DFG or unrelated project suite, formatter, or static analyzer was run because this slice changes only Class Recovery fixtures, snapshots, and documentation.

#### Performance and Process Reflection
- Estimated wall-clock time for S1.12 is about 13 minutes, from the 03:14 UTC start through the 03:27 UTC final review. Estimated allocation: 3 minutes reviewing existing fixtures and contracts, 4 minutes implementing/assertion debugging and report inspection, 5.7 minutes in failed and passing build/test commands, and about 0.3 minutes updating docs and diff review. The command timings are from wrapper/session durations; editing and investigation splits are estimates.
- One focused REWRITE and one full VERIFY were used as the final validation gates. Three unsuccessful focused iterations (one compile, two assertion failures) were retained in this report rather than hidden. The snapshot-mode changes required a broad module rebuild; keeping REWRITE limited to the one filtered test and reserving full VERIFY for the milestone bounded the work.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated work occurred. Tracing expected bit ranges stage-by-stage against the generated traversal before writing semantic-row assertions would have avoided two assertion-only retries.

#### Final Outcome
- S1.12 now covers unaligned packed accesses, overlapping narrow and wide spans, transparent bit extraction with exact bit-range mapping, and conditionally selected floating/integer views without claiming an unsupported source union. The paired reports verify and the complete Class Recovery suite passes.
- This milestone is a committed savepoint; the broader PSM implementation remains active and continues with S1.13 and the remaining requirements.

### S1.13 scalar type evidence: integer, float, pointer, signedness, and vector (2026-10-18)

#### Task Statement
- Continue the Program Semantic Model implementation from committed savepoint `490b0b84` and implement the S1.13 fixture from [the mandatory stress-fixture plan](../todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md). Test operation-derived integer, floating-point, pointer, signedness, and vector evidence, including a pointer candidate justified by downstream dereference and pointee-field use. Preserve exact access ranges and SIMD lane/SUBPIECE provenance. Reject unsupported inferences: one signed comparison must not fix source signedness, a 64-bit load must not automatically become a pointer, and a 128-bit load must not imply a homogeneous `vec4` without lane evidence. Produce the paired semantic-model and raw Global DFG reports, verify them, and keep the goal active for later plan items.

#### Execution Timeline
- 03:28 UTC: began S1.13 by locating its normative fixture and reviewing scalar type evidence. Added the numeric record and first SIMD lane fixtures, then corrected a malformed source-sketch initializer before the first successful focused run.
- Approximately 03:33-03:40 UTC: attempted to use XMM0 as a full-width vector argument under the Microsoft x64 fast-call profile. The profile has no direct vector argument slot; the resulting correct Global DFG rejection left the test model incomplete. Rechecked the profile factory and switched the fixture to an exact vector return through the profile's XMM0 return slot.
- 03:41 UTC: resumed by diagnosing the unresolved call-input and model frontiers. The correct call-return design now attaches vector evidence only when the callee's explicit vector-class return slot, resolved return value, and caller effect share the full exact byte range.
- Approximately 03:45-03:50 UTC: completed the interprocedural fixture, fixed the vector source's omitted little-endian metadata, and regenerated both categorized reports. Reviewed their source sketches, physical spans, field projections, evidence contexts, and Mermaid traversal routes.
- 03:53 UTC: the first full Class Recovery VERIFY passed, but final review of the emitted P-code identified that `RETURN` carries a transfer target rather than an ABI return value. The vector remains in XMM0 before the transfer.
- Approximately 03:54-03:57 UTC: corrected the source sketches and Low P-code so each function returns through a constant control target while preserving the vector result in XMM0. Regenerated the paired snapshots in focused REWRITE mode and reviewed their operation tables and traversal diagrams.
- 03:57-03:59 UTC: reran the complete Class Recovery VERIFY after the RETURN correction. Both registered CTest entries passed, including snapshot comparison and Mermaid validation.

#### Implementation Details
- Added [machine-only scalar and vector-return fixtures](../services/class-recovery/tests/class_recovery_packed_integration_tests.cppm). The numeric record reads +0/4B flags, +4/4B f32, +8/8B f64, and +0x10/8B payload. It uses the flags in both `INT_SLESS` and `INT_LESS`, performs f32/f64 arithmetic, and dereferences the payload at child offset +4 only on a non-null path.
- The vector source loads exactly 16 bytes at +0x20, extracts `[0,32)` and `[32,64)` with `SUBPIECE`, uses those lanes as float and integer, copies the original full range to XMM0, and returns it. A caller resolves that result, copies the full XMM0 call effect, and extracts/uses its own scalar lanes. A separate +0x30/16B load remains untyped because it has no typed consumer.
- Extended [Class Recovery's interprocedural return binding](../services/class-recovery/src/class_recovery_service.cppm) to recognize vector-value evidence from an explicit callee vector-class ABI return slot. It requires exact, zero-based source and caller-effect bit ranges equal to the full slot width, attaches evidence to both endpoint occurrences with the callsite context/provenance, and records `class_recovery.vector_return_binding_count`. Ordinary Microsoft x64 vector arguments remain indirect; the rejected test design was corrected to follow the ABI contract.
- Assertions cover exact access widths and offsets, distinct child ownership, guarded pointer evidence, independent integer/float uses, lack of source signedness selection, absence of a pointer conclusion from width alone, exact vector call-return relations, and exact lane bit mappings. The test also checks the telemetry attribute and transparent forward/backward traversal spans.
- Generated paired [semantic-model](../services/class-recovery/tests/reports/semantic_model/S1_13NumericTypeUsesRequireUseEvidence.md) and [raw Global DFG](../services/class-recovery/tests/reports/global_dfg/control_flow/S1_13NumericTypeUsesRequireUseEvidence.md) snapshots. They show all three functions, full memory spans, typed lane projections, the XMM0 return route, and the memory-content frontier at the pointer-backed input. Updated the [service README](../services/class-recovery/README.md), [test guide](../services/class-recovery/tests/README.md), and [design continuation](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

#### Problems and Resolutions
- The first report test compile failed because the report-function initializer had an extra brace. Removed it; the subsequent scalar/pointer focused run passed before vector ABI coverage was added.
- The first vector extension treated full XMM0 as an input argument. That is not a supported direct vector-argument slot in this Microsoft x64 profile, so Global DFG correctly returned `storage_not_an_argument_for_calling_convention`; the semantic model retained `unmodeled_dependency_relation` and call-input frontiers rather than claiming success. The fixture now exercises vector return, which the profile explicitly models, and the test asserts the exact return route.
- The first return-based run reported missing byte-order metadata for the new vector source and stale snapshots after the fixture changed. Added `memory_big_endian = false`, regenerated both reports in REWRITE, and then reran full VERIFY.
- Final P-code review found a semantic mismatch in the initial fixture: it had put the XMM0 value in the `RETURN` input, although Low P-code `RETURN` carries the control-transfer target. Corrected both the source sketch and P-code to retain the result in XMM0 and use a constant transfer target; regenerated snapshots and required a fresh full VERIFY. This keeps the test faithful to the register-based ABI return contract.
- Switching CMake's snapshot mode between REWRITE and VERIFY triggered dependency scans and broad module recompilation. This was configuration-driven rebuild time; vcpkg dependencies were already installed and no environment or infrastructure failure occurred.

#### Validation
- Initial focused scalar run after fixing the report initializer: ` .\build.bat class_recovery --test --snapshot-mode=verify --gtest_filter=ClassRecoveryPackedIntegration.ScalarPointerAndVectorTypesRequireUseEvidence`; passed 2/2 CTest entries, including Mermaid validation (about 27.6 seconds wrapper time; GoogleTest 0.10 seconds and Mermaid 14.08 seconds).
- The incorrect vector-argument design was exercised in two focused VERIFY attempts and failed the model-completeness assertion with the ABI/frontiers described above. Their exact wrapper durations were not retained in the compacted command transcript; the logged rebuild/test portions were roughly 20-30 seconds per attempt. These were fixture/ABI-contract failures, not a passing feature result.
- First vector-return VERIFY attempt: same focused command; failed the explicit little-endian expectations for the vector source and reported stale baseline diffs at line 13 (raw) and line 10 (semantic). The raw Mermaid validator still passed. Wrapper wall time was about 90.9 seconds (test 0.08 seconds, Mermaid 10.37 seconds), mostly the module rebuild.
- Focused snapshot generation: ` .\build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryPackedIntegration.ScalarPointerAndVectorTypesRequireUseEvidence`; passed 2/2 CTest entries, including Mermaid validation (about 76.5 seconds wrapper time; CTest 11.16 seconds), and wrote both categorized baselines.
- After refining the report overview and README text, the same focused REWRITE command passed again (about 21.4 seconds wrapper time; CTest 9.56 seconds).
- After correcting the Low P-code `RETURN` operands, the focused REWRITE command passed again and regenerated both categorized snapshots (about 76.9 seconds wrapper time, including the snapshot-mode reconfiguration/rebuild and CTest execution).
- Final ` .\build.bat class_recovery --test --snapshot-mode=verify` passed 2/2 CTest entries after the RETURN correction. The full `class_recovery_tests` executable completed in 11.05 seconds and Mermaid validation completed in 19.88 seconds (31.09 seconds CTest total; about 92.4 seconds wrapper time). Snapshot mode is VERIFY.
- Source/document whitespace checks were clean. `git diff --cached --check` reports one extra blank line at EOF in the generated raw Global DFG snapshot; the report generator preserves that byte-for-byte baseline formatting and full VERIFY accepts it. Git's LF-to-CRLF notices are normal for this checkout. The corrected semantic snapshot was manually reviewed for access offsets/widths, child ownership, vector return evidence, and duplicate contextual lane projections; the raw report shows the matched call route, exact `[0,32)`/`[32,64)` mappings, a constant RETURN transfer target, and an explicit unresolved memory-content frontier. No Global DFG production code changed, so its full suite was not repeated. No unrelated suite, formatter, or static-analysis command was run.

#### Performance and Process Reflection
- Estimated elapsed wall-clock time was about 31 minutes, from the 03:28 UTC milestone start through the 03:59 UTC final VERIFY. Approximate effort was 8-9 minutes investigating ABI/profile and model behavior, 11-12 minutes editing tests/service/docs and reviewing reports, and about 10 minutes in build/test waits. The exact wall totals are reconstructed from UTC checkpoints and command-session durations.
- Ten focused/full build-test commands were run during S1.13: one initial compile failure, one pre-vector focused pass, two invalid vector-argument attempts, one endian/snapshot VERIFY failure, three focused REWRITEs, and two full VERIFY runs (the first full VERIFY was superseded by the RETURN correction). Of those, nine ran CTest; the compile-only failure did not. Snapshot-mode changes caused the expensive configuration rebuilds, while subsequent same-mode iterations were incremental.
- The costly detour came from interpreting an XMM register as an ordinary vector argument before reading the exact ABI profile. Inspecting the calling-convention slots before shaping the fixture would have avoided the two incomplete-model retries. Running only the new filtered test in REWRITE bounded the report rewrite; the full service suite was reserved for the final VERIFY.
- No parallel agents, worktree conflicts, rebases, blocked files, or duplicated changes occurred. No formatter or static analysis was run because neither was requested.

#### Final Outcome
- S1.13 is implemented: scalar-use evidence distinguishes integer, floating-point, pointer, and vector-return roles while preserving exact physical spans and lane mappings. Signed and unsigned comparisons do not select source signedness, 64-bit width alone does not imply a pointer, and an unused 128-bit load stays untyped. Both corrected reports verify and Mermaid parsing passes.
- The preceding committed baseline is `490b0b84`; S1.13 has now been saved as a dedicated commit. The overall Program Semantic Model goal remains active and continues with S1.14 and later mandatory plan gates.

### S1.14 partial registers and ABI stack ports (2026-10-18)

#### Task Statement
- Continue the mandatory S1.14 fixture in [the stress-fixture plan](../todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md): exercise partial-register writes and extension rules, a Win64 fifth pointer argument moving from caller entry-stack `[RSP+0x20]` to callee entry-stack `[RSP+0x28]`, XMM argument transport, and hidden structure-return storage using explicit machine profiles.
- Require actual Low P-code and Global DFG evidence for every transport. Do not preserve RAX's unrelated high bits after an EAX write, and do not treat arbitrary register storage as a formal argument without demanded-input evidence. Emit paired semantic-model and raw DFG Markdown reports with useful traversal diagrams, then verify the Class Recovery snapshots and Mermaid graphs.

#### Execution Timeline
- 04:00 UTC: began S1.14 by reviewing the fixture's normative requirements and the existing fifth-stack-argument, XMM, and hidden-sret coverage to identify which cases are already independently exercised and which gap needs a focused S1.14 gate.
- Approximately 04:02-04:10 UTC: confirmed the existing suite already tests caller `RSP+0x20` to callee `RSP+0x28`, AL/EAX write composition, and RCX hidden-sret versus RDX receiver. Added a dedicated ABI integration module for paired semantic/raw reports and added exact-profile XMM argument evidence to the semantic builder.
- 04:10 UTC: the required target-graph refresh via ` .\build.bat class_recovery --clean` configured with tests disabled and therefore could not find `class_recovery_tests` (19.7 seconds). Switched to the wrapper's `--test` path, which configures the test targets before building.
- Approximately 04:10-04:13 UTC: the first test-enabled REWRITE configured the test graph and compiled dependencies, then exposed a telemetry namespace alias mistake and mismatches between the new assertions and the actual semantic-contract member types. Corrected those references and the test helper call syntax, then reran the filtered pair.
- Approximately 04:13-04:14 UTC: both focused ABI tests passed, generated paired semantic/raw snapshots, and passed Mermaid validation.
- Approximately 04:14-04:16 UTC: the full Class Recovery VERIFY rebuilt affected test modules after switching snapshot mode, passed both registered CTest entries, and confirmed all snapshots. Updated the service docs and design continuation for this savepoint.

#### Implementation Details
- Added [the S1.14 ABI integration module](../services/class-recovery/tests/class_recovery_abi_integration_tests.cppm) and registered it in the class-recovery test target. One case composes an AL-preserving call result, an explicitly EAX-zero-extended result, and an unmodeled EAX result, then proves a 32-bit SUBPIECE/re-extension is an opaque pointer view separate from a normal `p+0x18` field owner.
- A second case uses a test-only explicit direct-XMM vector profile, the existing Win64 stack-offset convention, an RCX result-buffer/RDX receiver pair, and an unassigned R12 negative control. It checks full-range call-input resolution, both exact stack coordinates, disjoint result/receiver field owners, and no formal-argument relation for R12.
- [The semantic builder](../services/class-recovery/src/class_recovery_service.cppm) now emits vector-value evidence across a call argument only when caller and callee both declare the same exact vector-class slot and the demanded actual/formal ranges match its complete width. The binding count appears on both the build span and structured completion log; standard Windows x64 remains without a direct vector-argument slot.
- Generated and reviewed paired snapshots: [partial-register and truncated-pointer semantic report](../services/class-recovery/tests/reports/semantic_model/S1_14PartialEaxAndTruncatedPointerKeepMachineRanges.md) and [raw graph report](../services/class-recovery/tests/reports/global_dfg/abi/S1_14PartialEaxAndTruncatedPointerKeepMachineRanges.md); [explicit vector, fifth-stack, and sret semantic report](../services/class-recovery/tests/reports/semantic_model/S1_14VectorArgumentFifthStackAndHiddenSretPorts.md) and [raw graph report](../services/class-recovery/tests/reports/global_dfg/abi/S1_14VectorArgumentFifthStackAndHiddenSretPorts.md). These show RSP+0x20 to RSP+0x28 rebasing, exact XMM argument lanes, register write compositions, separate result/receiver fields, and the unassigned-register negative case. Updated the [service README](../services/class-recovery/README.md), [test guide](../services/class-recovery/tests/README.md), and [design continuation](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

#### Problems and Resolutions
- ` .\build.bat class_recovery --clean` failed because clean mode configured the default tests-off graph, leaving no `class_recovery_tests` target. The vcpkg install and CMake configure completed; the test-enabled wrapper invocation is the resolution. This is a build configuration issue, not a source failure.
- The first test-enabled compile failed on a missing telemetry namespace alias, a nonexistent `SemanticFrontier::operation_occurrence`, and treating the integer `SemanticTypeEvidence::provenance_occurrence` as optional. The test also initially passed `return_flow()` to the Low P-code operation helper instead of the instruction helper. These contract/syntax errors were corrected; the subsequent build and tests passed.
- Raw-report routing initially would have placed the second report under SIMD because the report stem contained `Xmm`; renamed the stem to `VectorArgument...`, keeping its body explicit about the XMM0 fixture profile while correctly grouping both snapshots under `global_dfg/abi/`.

#### Validation
- ` .\build.bat class_recovery --clean` — failed after 19.7 seconds with `ninja: error: unknown target 'class_recovery_tests'` because testing was disabled by clean mode. The test-enabled focused run and full VERIFY are recorded below.

#### Performance and Process Reflection
- S1.14 took about 16 minutes from the 04:00 UTC start through final VERIFY and documentation review. Estimated allocation: 6 minutes inspecting ABI fixtures/contracts, 5 minutes implementing and correcting tests/service/docs, and 5 minutes waiting on builds/tests. The four validation command durations are recorded above.
- Four build/test commands ran: one tests-off clean refresh failed at target selection, one focused compile failed on new test references, one focused REWRITE passed, and one full VERIFY passed. Adding the test module required an initial dependency rebuild; switching REWRITE to VERIFY rebuilt the test modules. Focused REWRITE bounded snapshot generation before the full regression gate. No parallel agents/worktree conflicts, rebases, blocked files, duplicated work, or unrelated checks occurred. For similar slices, enabling tests during the graph refresh and checking contract declarations before writing assertions would avoid the failed attempts.

#### Final Outcome
- S1.14 is implemented: all ABI requirements, paired reports, telemetry, and full Class Recovery validation pass. Savepoint commit: `e268fa0b` (`Add S1.14 ABI semantic model coverage`). The overall Program Semantic Model goal remains active for subsequent plan gates.

### S1.15 stack lifetimes, escaping addresses, and spills (2026-10-18)

#### Task Statement
- Complete the S1.15 acceptance cases in the [stress-fixture plan](../todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md): preserve address-space and storage-origin distinctions; prove stack activation and lifetime boundaries; cover frame-pointer omission, stack-slot reuse, and an address of a local stack object escaping through global storage.
- Confirm stack spills of a receiver pointer remain stack storage and are not folded into the receiver object's fields. Keep object origins distinct even when field offsets and widths match. Add machine-only assertions plus paired semantic-model and raw Global DFG reports with traversal diagrams.
- Run the focused integration test, regenerate its report snapshots, then run the complete Class Recovery test target in VERIFY mode before saving the next commit.

#### Execution Timeline
- 04:21 UTC: began S1.15 after committing S1.14 (`30283086`). Confirmed the working tree was clean and reviewed the normative fixture requirements and existing global/TLS/stack-origin test.
- 04:21-04:23 UTC: identified that existing coverage already checks same-address RAM/TLS separation, different activations, dynamic stack realignment, and function-scoped stack origins. The missing explicit assertions were same-frame slot reuse across an unknown-effect boundary, a pointer to a local stack region published through global storage and consumed elsewhere, and a spilled RCX receiver remaining distinct from its pointee field.
- Approximately 04:23-04:27 UTC: added the separate lifetime integration module, registered it in CMake, and added the first paired snapshots. The initial test exposed that the cross-function shared-memory slice is correctly partial because global execution order is unknown.
- Approximately 04:28-04:31 UTC: changed the expectation to require the explicit `global_memory_order_unknown` frontier and a non-must global-memory edge while still requiring the route to reach the second function's pointer load and field read. Reviewed the emitted source sketches, memory offsets, origins, and traversal diagrams; the focused run and a full Class Recovery VERIFY passed.
- Approximately 04:32-04:34 UTC: strengthened the assertions so the global slot cannot become the pointee's owner, the reader cannot inherit the slot's absolute origin, and the semantic model must retain its global-order frontier. Updated the fixture explanation to state that observing the escaped pointer does not establish post-return lifetime validity.
- Approximately 04:34-04:37 UTC: regenerated the focused pair and ran the final full VERIFY. The Class Recovery suite and Mermaid validator both passed; the snapshot cache returned to VERIFY mode.

#### Implementation Details
- Added [the S1.15 lifetime integration module](../services/class-recovery/tests/class_recovery_lifetime_integration_tests.cppm) and registered it in the focused test target. Its four machine-only functions cover an RSP-relative slot at `-0x20` reused after an unresolved direct call, a publisher that stores the address of a local stack object into RAM slot `0xB02000`, a separate reader that loads that pointer and reads `+0x08`, and a receiver function that spills RCX to stack `-0x18` before reading receiver field `+0x20`.
- The test checks that the unknown call creates a `object_lifetime_may_have_changed` frontier and that accesses before and after it have distinct stack owner groups despite identical coordinates. It checks the global pointer STORE carries the actual computed stack-base value, the Global DFG forward slice reaches the reader's pointer SSA value and `+0x08` LOAD through a `global_memory_content` edge, and the transition does not claim `must` certainty. The semantic assertions distinguish the absolute pointer container from the pointee, reject an absolute-storage origin for the pointee, preserve publisher activation scope if stack origin survives, and keep the receiver spill separate from the receiver field. The frame omits RBP in actual P-code; its ABI preservation profile alone is not treated as evidence of an RBP-based frame.
- The build span is checked for `class_recovery.possible_lifetime_boundary_count`. The paired [semantic-model report](../services/class-recovery/tests/reports/semantic_model/S1_15StackEscapePointerSlotReuse.md) and [raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/memory/S1_15StackEscapePointerSlotReuse.md) show exact accesses, address expressions, field origins, the split slot lifetime, the escaped pointer route, receiver spill, and partial-traversal frontiers. The reports explicitly explain that the independent global-memory route does not prove the local remains alive after its publisher returns.
- Updated the [service README](../services/class-recovery/README.md), [test guide](../services/class-recovery/tests/README.md), and [design continuation](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). Existing production lifetime/origin logic satisfied the new machine assertions; S1.15 required test and report additions, not a service algorithm change.

#### Problems and Resolutions
- The first focused REWRITE run failed one assertion because the fixture expected the escaped-pointer Global DFG slice to be complete. The service returned the route, its reader nodes, and a `global_memory_content` edge, but correctly marked it partial with `global_memory_order_unknown` because independently installed global accesses do not establish execution order. Updated the test to require that conservative result and to reject `must` certainty rather than suppressing the frontier.
- Snapshot mode changes between REWRITE and VERIFY caused wrapper-triggered CMake reconfiguration and recompilation of several C++ modules. The dependency install was already satisfied; this was expected configuration work, not an environment or source-build failure.

#### Validation
- ` .\build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryLifetimeIntegration.StackEscapePointerSlotReuseAndReceiverSpillRemainDistinct` — first run failed the single GoogleTest case's overly strict completeness assertion after roughly 210 seconds including initial module builds; the Mermaid CTest entry passed in 18.77 seconds. This was a test expectation failure, not a compiler or dependency failure.
- The same focused REWRITE command passed after correcting the expected open global-memory ordering: 2/2 CTest entries, GoogleTest 0.09 seconds and Mermaid validation 14.93 seconds (25.1 seconds wrapper wall time). It generated the categorized baseline reports.
- ` .\build.bat class_recovery --test --snapshot-mode=verify` — full Class Recovery suite passed 2/2 CTest entries (GoogleTest 11.87 seconds, Mermaid 15.85 seconds; 28.03 seconds combined CTest time; about 120 seconds wrapper time during mode reconfiguration).
- After adding the global-slot/pointee negative checks and semantic frontier assertion, the focused REWRITE command passed again: 2/2 entries (GoogleTest 0.11 seconds, Mermaid 15.40 seconds; 15.82 seconds CTest time; about 111 seconds wrapper time while snapshot mode changed).
- Final ` .\build.bat class_recovery --test --snapshot-mode=verify` passed 2/2 entries with the final test code and reports (GoogleTest 12.78 seconds, Mermaid 16.16 seconds; 29.20 seconds CTest time; about 132 seconds wrapper time). CMake cache confirms `RECODE_TEST_SNAPSHOT_MODE=VERIFY`.
- `git diff --check` found one extra final blank line in the generated raw Global DFG baseline; this is the report generator's established byte-for-byte output and removing it would make snapshot VERIFY fail. No other whitespace issues were reported; the remaining Git notices are normal LF-to-CRLF conversion notices. The Mermaid test validated every report diagram in the configured Class Recovery report roots, including the new snapshots. No formatter, static analysis, or full-project test suite was run; validation remained focused on the affected feature.

#### Performance and Process Reflection
- S1.15 took about 16 minutes 30 seconds from the 04:21:09 UTC start through the final VERIFY at approximately 04:37:40 UTC. Measured command waits totaled about 10 minutes (estimated by summing the bounded 30-second build-session waits); investigation, implementation, report review, and documentation used the remaining roughly 6 minutes 30 seconds.
- Five focused build/test commands ran: the initial filtered REWRITE with one assertion failure, a corrected filtered REWRITE, a full VERIFY, a second filtered REWRITE after strengthening assertions, and the final full VERIFY. CTest was invoked five times, and each invocation ran two registered entries. The two full Class Recovery test executions took 11.87 and 12.78 seconds; the three filtered runs took 0.09, 0.11, and about 0.1 seconds for the selected GoogleTest case. Mermaid validation took between 14.93 and 18.77 seconds per run.
- The most expensive repeated work came from switching the CMake snapshot mode between REWRITE and VERIFY, which recompiled test modules. The first design also needed one expectation correction after the service disclosed global-memory ordering uncertainty; refining that assertion before the first snapshot rewrite would have avoided one build cycle. No agents, worktree conflicts, rebases, blocked files, duplicate implementation, or environment retries occurred.

#### Final Outcome
- S1.15 is implemented and its final full Class Recovery VERIFY passes. The fixture covers stack lifetime reuse, an escaping stack address with honest may/unknown order, receiver spills, frame-pointer omission, paired reports, traversal, and build-span telemetry. The existing global/TLS/activation/dynamic-realignment fixture remains part of the same S1.15 coverage. The overall Program Semantic Model goal continues with S1.16 and later mandatory plan gates.

### S1.16 same-shaped objects through shared helpers and PHI (2026-10-18)

#### Task Statement
- Complete the S1.16 acceptance case in the [stress-fixture plan](../todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md): use distinct Account and Car machine origins with identical field offsets/shapes, pass both through the same untyped helper, and exercise the same negative case through PHI-selected pointers.
- Keep shape compatibility separate from provenance and nominal type equality. Assert that helper reuse or PHI does not create a proven `SameType` between Account and Car, while preserving the corresponding field observations and source candidates. Produce paired semantic-model and raw Global DFG reports with useful traversal context, then run focused snapshot generation and the full Class Recovery VERIFY.

#### Execution Timeline
- 04:38 UTC: began S1.16 after committing S1.15 (`80a55e0d`). The working tree was clean. Initial search found an existing S1.16-like test in the stress module; reviewing its exact acceptance coverage and report pairing before deciding whether to extend or replace it.
- 04:41 UTC: moved the negative decoy integration case into a dedicated test module and registered it with CMake. The first clean focused build exposed two compile-time fixture issues (shared-pointer insertion and iterator declaration); both were corrected.
- 04:45 UTC: the first executable run showed that `resolve_call_input` can correctly return an implicit RCX entry without a persisted local value ID. Rebound only an exact matching local-entry storage slice for the test's durable provenance assertion.
- 04:47 UTC: corrected the call-argument expectation from `must` to contextual `may`, which matches the resolver's conservative interprocedural contract.
- 04:50 UTC: the initial three-function helper/PHI fixture passed with paired snapshots. The fixture was then strengthened with independent Account and Car field readers, exact field-owner/shape assertions, typed call routes, and per-predecessor PHI traversal checks.
- 04:55 UTC: an assertion revealed that field rows refer to semantic operation occurrences, not value occurrences. Added a separate operation-occurrence lookup rather than weakening the source-operation check.
- 04:56 UTC: focused snapshot REWRITE passed after asserting three independent LOAD support rows, one deduplicated `+0x10/8B` shape, separate owner groups, and three distinct contextual helper argument boundaries.
- 04:59–05:01 UTC: full Class Recovery VERIFY passed after the snapshot-mode reconfiguration rebuilt affected test modules. Both the GoogleTest executable and all-report Mermaid validation succeeded.

#### Implementation Details
- Added [class_recovery_decoy_integration_tests.cppm](../services/class-recovery/tests/class_recovery_decoy_integration_tests.cppm), a dedicated machine-only Low P-code fixture with Account and Car reader functions, a common untyped reader, pair dispatch, and a real two-edge PHI dispatch. The three readers each perform a returned eight-byte LOAD at receiver offset `+0x10`, so the explanatory C sketches agree with the machine value use.
- The independent machine manifest pins all three exact memory reads and all five direct calls. Resolver checks bind the typed calls to RCX Account/RDX Car sources and the generic calls to their saved sources; the PHI retains two distinct predecessor-edge identities.
- Semantic assertions require three distinct call-boundary facts at the shared helper formal, keep Account and Car field observations in separate object groups, and require the same one-slot shape to retain all three supporting LOAD rows. MUST NOT oracles reject `SameType` and `SameObject` across typed formals, pair-dispatch roots, and PHI alternatives.
- Forward slices are checked from both pair inputs, both PHI predecessors, and the joined PHI. They must reach the exact typed or generic LOAD with the matching call-boundary ID. Paired snapshots are [semantic model](../services/class-recovery/tests/reports/semantic_model/S1_16GenericHelperAndPhiKeepOriginsSeparate.md) and [raw Global DFG](../services/class-recovery/tests/reports/global_dfg/control_flow/S1_16GenericHelperAndPhiKeepOriginsSeparate.md).
- Updated the [service README](../services/class-recovery/README.md), [test README](../services/class-recovery/tests/README.md), and [design continuation](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

#### Problems and Resolutions
- A clean test-module compile first failed because the builder returns `shared_ptr<const GlobalDfgLocalGraph>` and the local iterator was incorrectly declared as a pointer. Inserted the returned shared pointer directly and used the iterator type inferred by `auto`.
- The resolver represents an untouched caller RCX source as an implicit entry and may omit its persistent `value_id`. The fixture now rebinds only the exact same function-local entry with matching storage; it still fails if the storage slice differs or cannot be found.
- Initial call-argument assertions expected `must`, but the service deliberately reports a contextual interprocedural argument relation as `may`. The test now asserts the expected three distinct callsite boundaries and preserves the conservative strength.
- A field lookup initially searched value occurrences even though `SemanticFieldObservation::operation_occurrence` indexes an operation occurrence. Added an operation-kind-specific lookup and retained exact LOAD anchoring.
- The first extension source sketch described an unused read as a side effect. Changed the fixture to copy the LOAD result to RAX and describe it as a returned value, keeping the report sketch and machine P-code behavior aligned.

#### Validation
- Focused REWRITE command: ` .\build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryDecoyIntegration.GenericHelperAndPhiKeepAccountCarOriginsSeparate`. The final run passed 2/2 CTest entries; GoogleTest completed in 0.10 seconds and Mermaid validation in 9.49 seconds (22.4 seconds wrapper wall time). It regenerated both categorized S1.16 report baselines.
- Full VERIFY command: ` .\build.bat class_recovery --test --snapshot-mode=verify`. Passed 2/2 CTest entries; the full Class Recovery GoogleTest executable took 11.26 seconds and Mermaid validation took 13.69 seconds (25.25 seconds total CTest time). Wrapper wall time was about 122 seconds, largely due to switching snapshot mode and rebuilding changed module/test objects. CMake is left in VERIFY mode.
- Earlier failed validation attempts are retained here: the first clean build failed at compile time (estimated 3m40s); a resolver expectation failed before reports could be generated; a strict `must` call-argument expectation failed and was changed to `may`; and a field lookup failed because it used value rather than operation occurrences (25.14 seconds wrapper time, while Mermaid validation still passed in 12.07 seconds). The subsequent operation-occurrence correction passed in about 35.7 seconds; another focused REWRITE after the final machine and shape assertions passed in 22.4 seconds.
- The generated semantic report shows exactly three `+0x10/8B` read fields (`F0`, `F1`, `F2`) and one shared shape (`S0`) whose three member views remain `G0`, `G1`, and `G2`. The raw report contains all five functions and call routes. Mermaid validation parsed the report set without errors.
- `git diff --check` was run before final report/document updates and found no source whitespace defects; generated report baselines retain the report generator's expected trailing blank-line convention. No formatter, static analysis, unrelated feature suite, or full-project build was run.

#### Performance and Process Reflection
- S1.16 ran from 04:38 to approximately 05:01 UTC (about 23 minutes). The clean build and final snapshot-mode reconfiguration accounted for about 5m40s of measured or estimated waiting; focused commands added about 1m25s of wait. The remaining time was used for fixture inspection, resolver behavior review, source/report alignment, assertion development, and report inspection.
- Six focused/full wrapper attempts were used during the final test-module phase, in addition to the initial clean compile: resolver/strength corrections, one field-occurrence failure, two focused REWRITE passes, and the full VERIFY. The full Class Recovery CTest suite was run once for the final gate. The snapshot-mode change was the expensive repeated build step; focused runs remained incremental.
- Reviewing the persisted semantic data model before writing the field assertion would have avoided the value-occurrence versus operation-occurrence retry. Inspecting the exact resolver strength before the first assertion would also have avoided the `must`/`may` retry. No parallel agents, worktree conflicts, rebases, blocked files, or duplicated work occurred.

#### Final Outcome
- S1.16 fixture coverage is complete and saved as an independently reviewable commit after this final VERIFY. Same-shaped Account and Car origins retain separate semantic owner groups and no proven type/object equality while sharing a compatible observed layout shape. Typed readers, two generic callsites, a PHI, matched traversal, and paired Mermaid-validated reports are covered. Production milestone P5 and the remaining plan gates are still open; implementation continues with the next incomplete plan item.
