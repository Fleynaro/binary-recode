# P5 Guarded Polymorphic Field Constraints

## Task Statement

Continue implementing the complete Program Semantic Model / Class Recovery service specified by `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` and `todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md`. Preserve the entire objective: Global DFG contracts and extensions, standalone service, telemetry, automatic whole-program analysis, compact durable fact indexing with provenance and bounded memory, and every required unit, integration, scale, and fixture test. Advance the still-open P5 requirement for polymorphic call bindings and context-qualified field-slot constraints. Inspect the current implementation first, make one substantive end-to-end improvement with focused tests and documentation, and keep the overall goal active until all plan gates pass.

## Execution Timeline

- 2026-10-25 01:58:09 UTC: Began this continuation and created this report before inspecting current implementation state.
- 2026-10-25 02:00–02:08 UTC (approx.): Inspected the type-constraint pass, call-projection provenance, schema/rule compatibility, existing synthetic guard tests, and paired report generation. Chose a narrow direct-call rule: permit one unguarded helper field read to relate to a same-caller guarded field observation only when the exact full-width receiver binding and complete typed caller DNF both match.
- 2026-10-25 02:08–02:14 UTC (approx.): Added the bounded exact call-argument lookup, guard-formula partitioning, route-scoped MAY assignability, telemetry, integration fixture, report, and rule-set v36 compatibility updates. Added a focused zero-token-budget regression. The first focused build completed after approximately four minutes; its selected CTest target passed.
- 2026-10-25 02:14–02:20 UTC (approx.): Reviewed the generated semantic and raw Global DFG reports. Tightened the test oracle to require the exact caller function for each discriminator constant, and expanded Mermaid to show both CALL/receiver-binding routes and the two conditional type constraints. Updated service/test documentation and the design continuation note. A broad documentation patch missed stale context and was split into smaller patches; no partial patch was applied.
- 2026-10-25 02:20-02:25 UTC: The focused REWRITE build and both selected tests passed (1/1 CTest; 145 ms GoogleTest time; about 177 seconds wall clock including recompilation). A full service VERIFY ran 241 GoogleTests and Mermaid validation: 133 report-comparison assertions failed because snapshots still declared rules.v35 while generated reports correctly declared rules.v36; the P5 integration and synthetic tests passed. Mermaid validation passed, parsing 4,983 diagrams across 700 Markdown reports in 112.53 seconds. This is stale expected output, not a parser failure.
- 2026-10-25 02:25 UTC: Starting full Class Recovery REWRITE to refresh all affected report snapshots before a final VERIFY.
- 2026-10-25 02:28 UTC (approx.): The unconstrained REWRITE compile failed with MSVC C1060 heap exhaustion on four unrelated large test modules. Repeated the same target with `CMAKE_BUILD_PARALLEL_LEVEL=1`; serialized REWRITE passed all 241 GoogleTests and Mermaid validation (2/2 CTest targets; 153.81 seconds total CTest time).
- 2026-10-25 02:59 UTC: Serialized final VERIFY completed successfully (241 GoogleTests plus Mermaid validation; 2/2 CTest targets; 206.64 seconds CTest time). Targeted `git diff --check` exited 0 with only repository LF/CRLF conversion warnings. Generated and golden semantic report hashes match for the new fixture, and no Class Recovery report still declares rules.v35.

## Implementation Details

The shared field-slot pass now canonicalizes complete typed DNF formulas within a caller and groups a direct projected
helper read with a caller-local guarded observation only when: the helper source field itself is unguarded and direct;
the caller object view is exact; a full-width `call_argument` relation binds the actual receiver to a helper root at
that callsite; and the two caller-side formulas match, including predicate occurrence and CFG-edge identity. The
result stays MAY `type_assignability` for STORE-to-LOAD, carries field and call-binding provenance, and creates no
`ExactBits` or `SameType` relation. Different callers, sibling guards, transitive guarded projections, partial bindings,
and guarded helper sources remain excluded. Rule set v36 records the changed derivation semantics; snapshot schema
stays v52 because no durable row encoding changed.

The temporary lookup scans at most 2,000,000 relation rows and retains 1,000,000 exact call-binding tuples (16 MiB
tuple payload). Guard-formula canonicalization inspects at most 1,000,000 64-bit tokens (8 MiB payload). The index and
candidate budgets mark the model incomplete when exhausted; container and allocator overhead is explicitly not
presented as a strict RSS bound. Aggregate OTel span attributes and a lifecycle log report candidates, formula tokens,
binding scans/index rows, and truncation.

The new Low-P-code integration fixture has two callers with different discriminator constants and value types writing
the same `+0x10` field before calling one reader. It checks one separate conditional assignability edge per callsite,
exact receiver provenance, no sibling leakage, and telemetry. Its Mermaid diagram now shows both calls and bindings.
The test oracle was also tightened so the `type == 1` context is verified against the float caller graph and `type == 2`
against the integer caller graph; graph-local value IDs alone are insufficient to disambiguate functions.

Relevant files: [type constraints](../services/class-recovery/src/semantic_type_constraints.cppm), [regular graph
integration](../services/class-recovery/tests/class_recovery_regular_type_graph_tests.cppm), [capability
tests](../services/class-recovery/tests/class_recovery_type_capability_tests.cppm), [contract](../core/contracts/class_recovery.cppm),
[service README](../services/class-recovery/README.md), [source README](../services/class-recovery/src/README.md),
[test README](../services/class-recovery/tests/README.md), and [design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

The previous rule required guarded observations to use the same local context row, so caller-local STORE evidence could
not constrain an unguarded field read projected from a shared helper. The direct callsite rule now compares canonical
DNF formulas while keeping function scope, edge identity, receiver binding, and MAY certainty explicit. It intentionally
does not infer general callee-local polymorphic types or merge distinct caller contexts.

The first integration assertion accepted either caller function before looking up a graph-local constant ID. Since
local IDs can overlap between functions, that could validate a context with the wrong caller graph. The assertion now
requires the expected function index for each route. A documentation patch also failed because its context had drifted;
the update was reapplied as smaller, independently matched edits.

## Validation

Focused rewrite command completed after the latest code/test edits:

```text
cmd /c build.bat class_recovery --test --snapshot-mode=rewrite --gtest_filter=ClassRecoveryRegularTypeGraph.PropagatesGuardedFieldConstraintsThroughASharedCalleeByCallsite:ClassRecoveryTypeCapabilityConstraints.KeepsGuardedFieldSlotTypeUseWithinTheExactContext
```

It compiled successfully and passed the selected `class_recovery_tests` CTest target (1/1; both selected GoogleTests
passed, 145 ms total). The generated semantic report shows two route-scoped MAY assignability relations to one static
helper LOAD, with distinct `type == 1` and `type == 2` contexts. Raw Global DFG report generation also completed. The
report's Mermaid diagram validates as part of the service validator.

The first full service VERIFY command was:

```text
cmd /c build.bat class_recovery --test --snapshot-mode=verify
```

It completed in 290.59 seconds with 241 GoogleTests and two CTest targets. The new P5 tests passed. The class-recovery
test target reported 133 report snapshot mismatches because existing expected manifests still used rules.v35/model
identity while current output used rules.v36. The separate Mermaid validator passed in 112.53 seconds and parsed 4,983
diagrams across 700 Markdown reports, including the new report. This led to refreshing the expected snapshots in REWRITE.

The first unbounded REWRITE attempt failed during compilation, before CTest ran:

```text
cmd /c build.bat class_recovery --test --snapshot-mode=rewrite
```

MSVC emitted C1060 (`compiler is out of heap space`) for four large test modules when Ninja compiled them in parallel.
The same command succeeded with a single build job:

```text
cmd /c "set CMAKE_BUILD_PARALLEL_LEVEL=1 && build.bat class_recovery --test --snapshot-mode=rewrite"
```

All 241 GoogleTests and the Mermaid validator passed (2/2 CTest targets; CTest total 153.81 seconds, with 76.84 seconds
for the GoogleTest target and 76.32 seconds for Mermaid validation).

Final verification used:

```text
cmd /c "set CMAKE_BUILD_PARALLEL_LEVEL=1 && build.bat class_recovery --test --snapshot-mode=verify"
```

It passed all 241 GoogleTests, all report snapshot comparisons, and Mermaid validation (2/2 CTest targets; CTest total
206.64 seconds, with 105.71 seconds for the GoogleTest target and 99.80 seconds for Mermaid validation). A scoped
`git diff --check` over the task's source, test, plan, and README files exited 0; Git printed only its normal LF/CRLF
conversion warnings. SHA-256 hashes of the generated and golden `GuardedCallsiteFieldSlotConstraintsRemainPolymorphic`
semantic report are identical. A repository report scan found no remaining `program-semantic-model.rules.v35` manifests.

## Performance and Process Reflection

Total wall-clock duration from the report timestamp to completion was about 62 minutes. This is measured from the task
report start time and final tool timestamp. Roughly 16 minutes went to code investigation, implementation, and docs;
about 34 minutes were spent in compile/test commands; the remaining 12 minutes were report inspection, recovery from
stale snapshots and compiler memory pressure, and updating this execution report. These phase allocations are estimates
from the tool transcript; command-level test durations below are exact CTest output where available.

Validation counts: the focused REWRITE command ran twice in this continuation history (the earlier run from the
previous checkpoint and the latest run); both passed their selected CTest target, and the latest run selected two
GoogleTests. Full Class Recovery VERIFY ran twice: the first took 290.59 seconds and surfaced 133 stale snapshot
comparisons while Mermaid passed in 112.53 seconds; the second passed all 241 GoogleTests and Mermaid in 206.64 seconds.
Full REWRITE ran twice: the parallel attempt failed before tests after about 193 seconds due to four MSVC C1060 heap
errors; serialized REWRITE passed 241 GoogleTests plus Mermaid in 153.81 seconds. `git diff --check` ran twice: once
for the scoped source/test/docs files and once for this final report update; both passed. No full-project build,
formatting, or tidy command was run. Switching snapshot modes caused
CMake reconfiguration and repeated module recompilation; serializing the final two runs avoided the compiler heap
failure. One documentation patch needed to be split after stale context; no parallel-agent or worktree conflicts
occurred.

## Final Outcome

One direct shared-helper guarded field-slot case is implemented, with bounded work, telemetry, a Low-P-code regression,
paired reports, rule compatibility, and documentation. The corrected caller-specific oracle passed; all Class Recovery
tests, report snapshots, and Mermaid diagrams pass after refreshing reports for rules.v36. This is not completion of P5
or the overall Program Semantic Model objective; generalized guarded instantiation, recursive type solving, pointer
variance, broader stress coverage, P10 whole-model residency, and other plan gates remain open.
