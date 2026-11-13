# Local and Interprocedural Memory Fragment Composition

## Task Statement

Continue the Program Semantic Model implementation from checkpoint `36c7a07d`. Investigate and implement the next
planned current-memory requirement, prioritizing exact composition of caller-local partial STOREs with nested
interprocedural STORE fragments. Preserve path certainty, bit-range provenance, call-route context, and unresolved
alternatives; update Global DFG only where its resolver contract must change. Add focused regression tests and paired
reports, telemetry for changed aggregate boundaries, English source comments and module documentation, and validate
the relevant feature. If the design plan identifies a higher-priority successor requirement, record the decision and
follow the plan. This is one increment of the larger active goal and must not be reported as completing the entire
Program Semantic Model.

## Execution Timeline

- 2026-10-20 13:28:21 UTC - Started after checkpoint `36c7a07d` and reviewed P4/G07. The plan still leaves general byte/bit epochs, symbolic aliasing, strong/weak updates, lifetime, and call clobbers open. Selected the reproducible caller-partial plus nested-callee composition boundary.
- 2026-10-20 13:34 UTC - Added a caller-seeded dword, relay one-byte overwrite, and nested leaf two-byte overwrite fixture. The first focused run reproduced `unknown_call_or_memory_history` on the final load; GoogleTest failed in 0.08 seconds while Mermaid validation passed. Reconfiguration and compilation of 57 targets took about 152 seconds.
- 2026-10-20 13:39 UTC - Inspected the resolver alternatives and found the entry remainder is emitted alongside a sparse memory map on the same caller state. A diagnostic focused compile then failed in about 5.4 seconds because newly added test code used unqualified `memory_space` and `storage`; qualifying these helper names fixed the compile error.
- 2026-10-20 13:41 UTC - Updated nested call composition to pair the explicit uncovered-entry marker with its sparse map, while retaining independent Unknown alternatives. The focused Class Recovery test passed (GoogleTest 0.09 seconds; Mermaid validation 17.15 seconds; CTest 17.27 seconds; wrapper/build wall time about 126 seconds).
- 2026-10-20 13:43 UTC - Ran the focused Global DFG nested-stack-address regression; its CTest passed in 0.16 seconds (registered test 0.11 seconds; wrapper/build wall time about 85 seconds). It also checks that an unresolved residual target stays Unknown.
- 2026-10-20 13:45 UTC - Ran the full Class Recovery VERIFY suite. Both registered CTest entries passed: `class_recovery_tests` in 14.43 seconds and Mermaid validation in 23.31 seconds (37.77 seconds total; wrapper/build wall time about 142 seconds). The run generated the new paired golden reports.
- 2026-10-20 13:46 UTC - Reviewed the new semantic report: one complete MUST state, source bit ranges `[24,32)`, `[0,8)`, and `[8,24)`, reconstructed value `0x11aabb88`, and two complete call hops. Added test/service documentation and the dated P4/G07 plan continuation. `git diff --check` passed.

## Implementation Details

- [global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm) now recognizes two resolver records as one state when a sparse `memory_result` with `memory_reaches_entry` is paired with the matching uncovered-entry Unknown. The path-aware form must have the same guard; the straight-line probe's generic `unknown` guard is accepted only with `partial_memory_byte_coverage`. Only these boundary markers are skipped during nested composition. Other Unknown effects remain, and caller-level unresolved remainder state is retained unless it consists solely of the recognized entry-coverage conditions.
- [class_recovery_memory_state_route_tests.cppm](../services/class-recovery/tests/class_recovery_memory_state_route_tests.cppm) parameterizes the existing three-function memory fixture and adds `ComposesCallerRelayAndLeafFragmentsAcrossNestedRoute`. Its raw query asserts one complete path with three components and two call hops. The semantic assertions check MUST certainty, three provenance source rows, exact bit mappings, little-endian constant `0x11aabb88`, snapshot round-trip, complete invocation routes, and the aggregate source-fragment span attribute.
- The test generates [a raw Global DFG report](../services/class-recovery/tests/reports/global_dfg/control_flow/InterproceduralCallerRelayLeafFragmentsComposeOneRead.md) and [a semantic model report](../services/class-recovery/tests/reports/semantic_model/InterproceduralCallerRelayLeafFragmentsComposeOneRead.md). The semantic report's independent oracle records the three disjoint byte ranges and expected reconstructed value.
- [Class Recovery test documentation](../services/class-recovery/tests/README.md), [Global DFG service documentation](../services/global_dfg/README.md), and the [Program Semantic Model design](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) now describe the case. The design explicitly keeps broad P4/G07 work open.

## Problems and Resolutions

- **False unresolved memory history after complete byte coverage.** The nested resolver returned a sparse caller-state map and a paired Unknown for bytes outside that map. The composer treated the marker as an independent path and permanently marked the caller read incomplete even though caller, relay, and leaf fragments covered every queried byte. Pairing by guard (or the narrowly defined generic-guard plus byte-coverage reason) fixes the false frontier. A later uncovered range still produces a new incomplete result.
- **Diagnostic test compile error.** The first diagnostic version referred to test helpers without their `recode::services::global_dfg::tests` qualification. The focused compilation reported both missing names; the test now uses the qualified helpers and the focused and full builds passed.
- **A duplicate equivalent predicate was noticed during final review.** Removed the redundant repeated boolean check; this does not alter the already-tested behavior.
- **Scope remains intentionally bounded.** This change does not implement symbolic points-to aliasing, general memory epochs, strong/weak updates, stack activation identity, or opaque-call clobber solving. Those remain P4/G07 work.

## Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryMemoryStateIntegration.ComposesCallerRelayAndLeafFragmentsAcrossNestedRoute` — first run reproduced the bug (GoogleTest failure in 0.08 seconds; Mermaid report validation passed; full build/reconfigure took about 152 seconds). After the fix, the focused test passed (GoogleTest 0.09 seconds; Mermaid 17.15 seconds; CTest 17.27 seconds; wrapper/build about 126 seconds).
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgLowPcodeReports.CallsiteNestedStackAddressTranslationComposesPartialByteFragments` — passed; one registered CTest entry in 0.16 seconds (test 0.11 seconds; wrapper/build about 85 seconds).
- `.\build.bat class_recovery --test --snapshot-mode=verify` — passed both registered CTest entries: Class Recovery tests in 14.43 seconds and Mermaid report validation in 23.31 seconds, 37.77 seconds total (wrapper/build about 142 seconds). This verified the complete generated report set against snapshots and created the two new snapshots under the repository's first-use VERIFY behavior.
- `git diff --check` — passed after documentation and source review.
- One focused diagnostic compilation failed before validation because of the test-helper qualification error described above; it took about 5.4 seconds and was fixed before the passing runs.
- The full repository suite was not run. The focused Global DFG regression and full affected Class Recovery suite cover the changed resolver path and generated-report parser.

## Performance and Process Reflection

- Wall-clock work ran from 13:28:21 UTC to about 13:47 UTC (approximately 19 minutes). Estimated active time was 7 minutes: about 3 minutes investigating resolver behavior and reviewing reports, 2 minutes editing and documentation, 1 minute reviewing the diff, and 1 minute on validation setup. Build and test waits consumed about 8 minutes across the initial 152-second reconfigure/build, the 5.4-second failed diagnostic compile, and three passing wrapper runs of about 126, 85, and 142 seconds; the remaining time was tool and report review overhead. These durations are estimates from command output and milestone timestamps.
- The focused Class Recovery test was run twice (one expected reproduction failure and one pass); the Global DFG regression was run once; the full Class Recovery VERIFY suite was run once. No broad all-project build or unrelated tests were run. Rebuilding all dependent C++ modules was necessary because the shared Global DFG implementation changed and Class Recovery consumes it; the final full feature suite was reserved for the checkpoint.
- One compile retry was caused by unqualified test helpers, not by the toolchain. No agent, worktree, merge, or shared-file conflicts occurred. The preserved build avoided a clean rebuild.
- For a similar task, first add a minimal resolver-only probe that prints paired value kind/detail/guard fields, then add the semantic fixture; this would have exposed the paired-boundary representation earlier and avoided one failed integration run. Keeping the focused target before the full feature VERIFY run limited repeated broad compilation.

## Final Outcome

- Completed this increment: caller, relay, and nested leaf byte fragments now compose into one exact complete memory value when they cover the requested range; the matching entry-remainder marker no longer creates a false Unknown, while independent Unknown effects remain explicit. Added the regression test, snapshot round-trip assertions, OTel coverage, two reports, and synchronized documentation.
- Relevant focused and full Class Recovery validation passed. The wider Program Semantic Model implementation goal remains active. P4/G07 still requires general symbolic memory epochs, alias-aware updates, lifetime/activation modeling, and opaque-call effect coverage.
