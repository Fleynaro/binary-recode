# Program Semantic Model Memory-State G07 Increment

## Task Statement

Continue the Program Semantic Model implementation from checkpoint `b01a94cf`. Review remaining P4/G07 memory-state requirements and coverage, select and fix a concrete correctness gap with a focused regression test, and preserve exact source-to-memory provenance, invocation and path context, and explicit uncertainty for aliases, clobbers, or incomplete paths. Generate and inspect paired Global DFG and semantic-model Markdown reports for the report-generating integration fixture. Update design and module documentation, validate affected features, and keep the broader Program Semantic Model goal active until all planned requirements are complete.

## Execution Timeline

- 2026-10-20 13:47:22 UTC — Started the increment after commit `b01a94cf` and reviewed remaining P4/G07 criteria and memory-state coverage.
- 2026-10-20 13:50 UTC — Selected a gap: caller memory plus mutually exclusive callee CFG partial writes were not covered together. The planned fixture seeds a dword in the caller and lets two callee branches overwrite different bytes.
- 2026-10-20 13:53 UTC — Reproduced the gap. Resolver output had two correct, composed branch maps, but also one path-aware caller-entry Unknown per branch. Root cause was call-output composition matching only the legacy generic entry remainder and not pairing branch-local remainder markers under their normalized guards.
- 2026-10-20 14:02 UTC (approx.) — Added guard-matched entry remainder suppression and the interprocedural branch-write regression. An initial assertion expected the caller LOAD backward slice to include callee STORE operations; inspection showed the current slice contract only includes local memory sources. Replaced that assertion with checks of local seed provenance and callee branch-condition traversal, and added an explicit interprocedural byte-route diagram to the semantic report.
- 2026-10-20 14:07 UTC (approx.) — Corrected the semantic report summary: a complete MUST fact with different guarded constants must say “complete alternatives,” not label the first alternative as the unique must value. Rewrote the two pre-existing snapshots affected by this renderer correction.
- 2026-10-20 14:10 UTC (approx.) — A rebuild hit MSVC C1128 after the report summary helper used an extra `std::set` in the already large test module. Replaced it with `std::ranges::all_of`; subsequent compile and tests passed.
- 2026-10-20 14:14 UTC — Full Class Recovery snapshot VERIFY passed. Started the focused Global DFG regression.
- 2026-10-20 14:16:05 UTC — Focused Global DFG regression passed; final diff and report review underway.

## Implementation Details

- Updated `services/global_dfg/src/global_dfg_service.cppm` so call-output composition records normalized guard keys for sparse entry-memory fragments. It drops an uncovered-entry Unknown only when its guard matches a known sparse-fragment guard, or when the legacy generic guard has the explicit partial-byte-coverage reason and a matching entry fragment exists. It continues preserving independent Unknown effects and unresolved call history.
- Added `interprocedural_branching_partial_write_fixture` and `ClassRecoveryMemoryStateIntegration.KeepsInterproceduralBranchWriteAlternativesSeparate` in `services/class-recovery/tests/class_recovery_memory_state_route_tests.cppm`. The caller seeds `0x11223344`; the callee conditionally writes `0x88` at byte 0 or `0x99` at byte 2. The test verifies two complete alternatives (`0x11223388` and `0x11993344`), distinct guards, exactly one callee STORE plus caller seed provenance per path, complete non-overlapping 32-bit source mappings, invocation binding, DFG slices, and bounded resolver-span outcome/count attributes.
- Updated `services/class-recovery/tests/class_recovery_tests.cppm` to show a single “must value” only when all complete alternatives share that constant. Multi-valued facts are summarized as alternatives.
- Added paired reports: [raw Global DFG](../services/class-recovery/tests/reports/global_dfg/control_flow/InterproceduralBranchingPartialWritesRetainAlternatives.md) and [semantic model](../services/class-recovery/tests/reports/semantic_model/InterproceduralBranchingPartialWritesRetainAlternatives.md). The semantic report includes a Mermaid byte-source graph. The renderer correction also updated [unknown-target widening](../services/class-recovery/tests/reports/semantic_model/ConditionalConstructorStateAfterUnknownTargetWidening.md) and [no-write call](../services/class-recovery/tests/reports/semantic_model/ConditionalConstructorStateSurvivesNoWriteCall.md), whose alternatives had previously been summarized with the first branch's value.
- Updated [Class Recovery test docs](../services/class-recovery/tests/README.md), [report index](../services/class-recovery/tests/reports/README.md), [Global DFG docs](../services/global_dfg/README.md), and the [Program Semantic Model design](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

- **Path-aware entry remainder incorrectly kept results unresolved.** Sparse callee maps had already composed with caller bytes, but equivalent branch-local Unknown markers remained. Resolver now pairs only matching normalized-guard entry markers with sparse fragments. Independent Unknown alternatives remain intact.
- **A proposed DFG slice assertion exceeded current behavior.** Caller LOAD backward slices do not currently cross the memory-composition route to callee STOREs. The test now checks the caller seed in its backward slice and the callee condition-to-CBRANCH forward slice; the semantic fact and custom report graph assert/display interprocedural memory provenance. Cross-call memory-aware slice transitions remain a follow-up gap.
- **The report renderer overstated one value.** Complete MUST facts may have multiple guarded values. The summary now says “complete alternatives” unless every alternative has the same constant.
- **MSVC object section limit (C1128) during one compile attempt.** The extra set-based summary check increased sections in a very large test module. Replacing it with a range predicate compiled successfully. This was a compile/toolchain limitation triggered by test-module structure, not a runtime failure.
- **Initial regression attempts failed before the fixes.** The focused branch test first reproduced unresolved memory history and then caught the unsupported cross-call slice expectation. Both failures were resolved as described above.

## Validation

- `.\\build.bat class_recovery --test --gtest_filter=ClassRecoveryMemoryStateIntegration.KeepsInterproceduralBranchWriteAlternativesSeparate` — passed in snapshot REWRITE; GoogleTest 0.07 s, Mermaid validation 17.87 s, total CTest 17.97 s; wrapper approximately 29 s.
- `.\\build.bat class_recovery --test --snapshot-mode=rewrite` — passed: two CTest entries, `class_recovery_tests` 17.19 s and Mermaid validation 22.91 s (total 40.13 s); wrapper approximately 41 s.
- `.\\build.bat class_recovery --test --snapshot-mode=verify` — passed: `class_recovery_tests` 14.05 s and Mermaid validation 20.66 s (total 35.01 s); wrapper approximately 154 s including CMake reconfiguration/module rebuild.
- `.\\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.CallsiteNestedStackAddressTranslationComposesPartialByteFragments` — passed; wrapper 2.56 s, CTest 0.07 s.
- Focused REWRITE also validated Mermaid syntax for the new raw report; full Class Recovery REWRITE/VERIFY validated both new snapshots and the two corrected existing snapshots.
- `git diff --check` — passed.
- The initial failing focused run and the C1128 compile attempt were not separately timed in the retained command output; durations are therefore unavailable rather than inferred. No full-project test suite was run because this increment touched Class Recovery and Global DFG memory composition only.

## Performance and Process Reflection

- Wall-clock duration: approximately 28 minutes 43 seconds (13:47:22–14:16:05 UTC), excluding final commit and continuation.
- Approximate effort: 8–10 minutes investigation and diagnosis; 9–11 minutes implementation and report work; about 4 minutes of successful focused/full test execution; about 2.5 minutes for the VERIFY reconfigure/build overhead; the remainder was compile/test iteration and review. Estimates are based on milestone timestamps and wrapper durations.
- Validation cadence: one focused Class Recovery REWRITE after implementation, one complete Class Recovery REWRITE to refresh/check all snapshots, one complete Class Recovery VERIFY, and one focused Global DFG regression. One additional initial focused Class Recovery run failed during diagnosis. One compile attempt failed with C1128 and was retried after reducing template/module complexity.
- The full Class Recovery suite was run twice at the snapshot milestone because rewriting baselines and then verifying them are separate acceptance checks. No unrelated project suite or formatting tool was run.
- No agent, worktree, rebase, or parallel-edit conflicts occurred. The main process cost was repeated compilation of the large C++ module test target and a first-pass assertion that assumed cross-function memory edges were present in the generic DFG slice API. A narrowly scoped resolver test and earlier inspection of the slice contract would reduce iteration time next time.

## Final Outcome

- Fixed the branch-local interprocedural partial-write composition boundary and added paired, reviewed report snapshots. Semantic reports no longer call one of several distinct guarded values a unique MUST value.
- The affected Class Recovery and Global DFG validations pass.
- The larger Program Semantic Model objective remains active. Open follow-up includes memory-aware cross-call DFG traversal, alias-driven updates, path-sensitive memory epochs, lifetime/escape modeling, opaque effects, and completion of the remaining P4/G07 plan gate.
