# P5 Recursive Type Constraint Solver Increment

## Task Statement

Continue implementing the complete Program Semantic Model / Class Recovery service described by `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`. The full objective includes required Global DFG extensions and contracts, an independently usable Class Recovery service, OpenTelemetry instrumentation, automatic whole-program analysis, durable compact indexing, and all planned unit, integration, and stress tests described by `RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`. Preserve this scope. Inspect current implementation and plan evidence, then advance the next unfinished P5 requirement by implementing bounded semantic fixed-point behavior for recursive type constraints, preserving alternatives, context and provenance, with tests and telemetry. This increment is not a claim that the complete objective or P5 is finished.

## Execution Timeline

- 2026-10-25 01:05:58 UTC: Started this continuation and created this report before inspecting implementation state.
- 2026-10-25 01:06-01:14 UTC: Audited the actual P5 recursive-type requirements and chose nested pointer-shape equation closure as the next missing behavior. Added query contracts for parent/child constraint dependencies and bounded packed-coordinate inspection.
- 2026-10-25 01:14-01:23 UTC: Implemented finite recursive field-slot decomposition, provenance edges, and a separate equation-SCC classifier. Added nested self-reference, packed-lane mismatch, high-fanout budget tests; updated service/test documentation and plan progress.
- 2026-10-25 01:24-01:31 UTC (estimated): Hardened packed-coordinate checks, reran the focused test, then ran the complete Class Recovery verification suite.
- 2026-10-25 01:34 UTC: Reviewed whitespace checks and finalized this report.

## Implementation Details

- [semantic_regular_type_graph.cppm](../services/class-recovery/src/semantic_regular_type_graph.cppm): changed the regular type graph from a one-level pointer-variance projection into a bounded monotone closure. A child equation is emitted only for matching fields with equal owner-relative offset, byte width, logical interval, and exact packed coordinate mapping. Affine fields are skipped. Regular query-local variables deduplicate recursive equations; separate dependency edges keep each parent, matching fields, points-to pair, content occurrences, capability fact, context, and certainty.
- [class_recovery.cppm](../core/contracts/class_recovery.cppm): extended transient regular type graph results with child-constraint proof dependencies, recursive-equation component IDs, and aggregate closure counts. Added no-copy fixed-row field accessors so a paged field table can check whether an observation is affine or how many packed maps it owns before payload materialization. No durable snapshot/schema or model inference rules changed.
- [class_recovery_regular_type_graph_tests.cppm](../services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm): added a nested `A* -> B*` field constraint that reaches a self-recursive regular equation, a decoy packed pair with equal logical width but different memory coordinates, and repeated points-to alternatives that exhaust the recursive work limit while retaining a finite prefix.
- [service README](../services/class-recovery/src/README.md), [test README](../services/class-recovery/tests/README.md), and [design progress](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) describe semantics and limits.
- Per-query closure work is capped at four times `maximum_type_constraints` (maximum 65,536 units at the contract cap). Packed mapping inspection is capped at 1,048,576 rows, or 16 MiB at 16 bytes per mapping. Canonical node/field route indexes are bounded by the existing graph limits (4,096 nodes and 16,384 edges). The dependency vector is bounded by closure work; temporary ordered-map indexes add implementation-dependent overhead. This is transient query memory, not durable index growth. No performance benchmark has yet been run.

## Problems and Resolutions

- The initial implementation did not yet validate that packed mappings formed canonical, in-bounds field coordinates and fit the associated type evidence. Added exact coordinate and width checks before accepting nested constraints; the hardened focused tests pass.
- The general P5 solver remains incomplete: scalar/aggregate recursive constructors, interprocedural guarded polymorphic instantiation, and affine recursive field closure are not solved by this query-local pointer-shape layer.

## Validation

- `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryRegularTypeGraph.*` - run twice. Initial run passed, CTest target 1/1 in 2.15 seconds; command wall time about 4 minutes 3 seconds because the public contract invalidated many C++ module dependencies. Final run after packed-coordinate hardening also passed, CTest target 1/1 in 0.32 seconds. Its total command wall time was not captured across context compaction; the build recompiled 27 targets.
- `.\services\class-recovery\build.bat --test` - passed; both `class_recovery_tests` (39.26 seconds) and `class_recovery_mermaid_validation` (42.33 seconds) passed, 2/2 CTest targets, 81.62 seconds total CTest time. The command completed successfully in about 82 seconds.
- `git diff --check -- core/contracts/class_recovery.cppm services/class-recovery/src/semantic_regular_type_graph.cppm services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm services/class-recovery/src/README.md services/class-recovery/tests/README.md todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` - passed with no whitespace errors; Git printed only its LF-to-CRLF working-copy notices.

## Performance and Process Reflection

Total wall-clock duration was about 29 minutes (01:05:58-01:34:42 UTC). Investigation/design took about 7 minutes, implementation and documentation about 12 minutes, and build/test waiting about 8 minutes; these phase splits are estimates from milestone timestamps because active edit time was not separately instrumented. The first focused build took about 4 minutes 3 seconds due to public C++ module dependency rebuild. The hardened focused rerun rebuilt 27 targets; its exact command duration was not retained across context compaction, though its CTest case took 0.32 seconds. The final full Class Recovery validation took about 82 seconds, including 81.62 seconds of CTest work. Each focused validation was run once at its respective implementation stage; the full suite was run once at the end. No command failed and no retries were needed. The focused build was preferred during iteration; the full feature suite was reserved for final verification. The global worktree contains many pre-existing/unrelated modifications, so no broad cleanup or commit was attempted. For a similar task, record command start/end timestamps directly and gather the relevant source changes before adding the final verification-hardening pass, which would make the per-phase timing more precise and reduce report reconstruction.

## Final Outcome

This increment is complete: bounded nested pointer-shape equation closure, provenance dependencies, recursive-equation SCC classification, packed-coordinate validation, budget behavior, tests, OTel reporting, and documentation are implemented and passed focused plus full Class Recovery validation. The complete Program Semantic Model objective remains active; the scalar/polymorphic solver gaps listed above and the remaining plan requirements still need implementation.
