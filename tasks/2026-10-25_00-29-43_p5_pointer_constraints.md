# PSM P5 Pointer-Target Constraint Increment

## Task Statement

Continue implementing the complete Program Semantic Model objective in the active worktree. Reinspect the P5 plan and current pointer/type model, identify a concrete unmet requirement about pointer targets, variance, or recursive constraints, implement the next sound behavior with regression coverage and required telemetry, and validate the focused Class Recovery feature. Preserve the full objective; this increment does not declare P5 or the overall plan complete.

## Execution Timeline

- 2026-10-25 00:29:43 UTC: Started by auditing the current pointer inclusion, points-to, type-use, and recursive type-graph paths.
- 2026-10-25 00:31 UTC: Confirmed that field-slot `type_assignability` is persisted and type capabilities propagate independently, but regular type-graph queries currently expose neither covariance nor contravariance between represented pointee candidates. Chose to add bounded, provenance-linked query edges for those directional shape constraints; these will remain distinct from runtime points-to/value flow and nominal equality.
- 2026-10-25 00:35 UTC: Added the query contract and first synthetic read/write variance cases. The initial compile found a test-only telemetry capture accessor mismatch; corrected it to use `DiagnosticCaptureScope::logs()`.
- 2026-10-25 00:42 UTC: Added explicit work, candidate-scan, and output bounds, then expanded tests for mixed mutable use, open-target certainty, sibling-context rejection, non-capability and lower-bound negatives, and zero-budget rejection.
- 2026-10-25 00:50 UTC: Focused graph tests and the complete Class Recovery plus Mermaid validation suites passed after the final source change. Scoped `git diff --check` returned exit code 0.

## Implementation Details

Added a bounded query-time representation of pointee shape constraints induced by pointer-valued field-slot assignability.
Read-only pointee requirements emit stored-target to loaded-target covariance; write-only requirements reverse the
edge; mixed use emits both directions. The result records relation, stored/loaded points-to, and capability-evidence
indexes, compatible context, weakest certainty, variance, and each target-set openness flag. It requires both target
views to be present in the regular graph and does not add a value-flow or equality relation. Type constraints remain
separate from field/points-to edges and recursive-layout SCC calculation.

Added `maximum_type_constraints` to `SemanticRegularTypeGraphQuery`. The maximum contract value is 16,384; relation
posting scans stop after 16 times the selected constraint budget, while candidate combinations and returned rows stop
at the selected budget. Query-local staging is bounded by the graph edge limit, the existing type-evidence limit, and
the relation-scan cap (at most 262,144 compact relation handles, about 1 MiB before vector overhead). No durable PSM
row or snapshot encoding changed because these variance edges are computed by the bounded query and are not stored as
model facts.

Updated [the service README](../services/class-recovery/README.md), [the test README](../services/class-recovery/tests/README.md),
and the P5 progress entry in [the design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).
Regression coverage lives in
[class_recovery_regular_type_graph_tests.cppm](../services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm).

## Problems and Resolutions

The existing relation is a type constraint rather than proof that two pointer values are runtime-identical. The query therefore exposes bounded shape constraints and does not reuse pointer inclusion propagation or synthesize `same_type`/`exact_bits`.

The first filtered build failed because the new test called nonexistent `DiagnosticCaptureScope::records()`. The compiler identified the mismatch; changing the assertion to `logs()` fixed it. There were no source compilation, test, Mermaid, environment, or infrastructure failures after that correction. Git emitted line-ending conversion warnings for files already configured as LF in this Windows worktree; `git diff --check` reported no whitespace errors.

## Validation

- `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryRegularTypeGraph.*` — run 1 built the service but failed compiling the test due to the incorrect capture accessor (184.1 seconds); runs 2-5 passed after successive bounded-logic and regression updates (21.6, 145.5, 16.2, and approximately 180.7 seconds). The last run followed the final relation-scan memory-bound refactor; its CTest target passed in 0.27 seconds.
- `services/class-recovery/build.bat --test` — run twice; both passed 2/2 CTest targets. Final run: `class_recovery_tests` 36.28 seconds and `class_recovery_mermaid_validation` 19.32 seconds, CTest total 55.62 seconds. The earlier complete run also passed (37.26 and 39.09 seconds respectively) before the final scan-storage refactor.
- `git diff --check -- <changed paths>` — exit code 0; no whitespace errors. Git printed only LF-to-CRLF conversion notices.
- No formatting or tidy command was run because repository instructions require explicit user request for those tools.

## Performance and Process Reflection

Total wall-clock duration was about 21 minutes 41 seconds (00:29:43–00:51:24 UTC). Approximately 11 minutes 20 seconds were spent waiting for build/test commands, about 3 minutes investigating the existing contracts and query paths, about 5 minutes editing code/tests/docs, and the remainder on reviewing results and maintaining this report; stage splits other than command runtimes are estimates from the timeline.

The focused wrapper was run five times: once failed at compile time, then four times passed. The first 184-second attempt and later 145- and 181-second focused attempts rebuilt many C++ module dependents after contract/source interface changes. The full Class Recovery/mermaid workflow was run twice; it took 76.38 seconds on the first run and 55.62 seconds on the final run. Repeated cascading module rebuilds accounted for most avoidable wait. No subagents, parallel worktrees, conflicts, or duplicated implementation were involved. A faster iteration would finish the public contract and test fixture edits before the first build, run one filtered build, then reserve one full suite run for the final code state.

## Final Outcome

This increment is implemented and validated. Read and write pointee variance, mutable two-way constraints, context/certainty handling, telemetry, explicit work limits, and regression coverage are present. The full Program Semantic Model goal remains active: recursive structural-constraint solving, interprocedural guarded polymorphic nested-field closure, and the rest of P5's test gate remain unfinished. The worktree contains substantial pre-existing changes; nothing was staged, reverted, or committed.
