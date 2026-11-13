# Program Semantic Model Guard-Conjunction Solver

## Task Statement

Continue the Program Semantic Model implementation in the `global-isolated-dfg` worktree, focusing only on high-value gaps in the design plan. Investigate and repair the regression surfaced by the full class-recovery suite: interprocedural projected field constraints lose their guarded context when caller and callee guards are represented as a conjunction. Preserve function-local predicate namespaces, keep propagation conservative when a context cannot be mapped safely, add focused regression coverage, and validate the affected tests without needlessly repeating the expensive full suite.

## Execution Timeline

- 2026-11-04 06:59:24 UTC — Resumed after the broad Class Recovery suite exposed many failures, mostly stale report snapshots plus functional guarded-field propagation failures. Prioritized the guarded interprocedural cluster because it can incorrectly omit or admit field-slot type constraints.
- Investigation — Traced projected-field conjunction contexts, per-function guard namespaces, guard-field lookup, and affine array-index identities across exact ABI call bindings. A guard LOAD can precede the branch that guards a field, so its context ID can legitimately differ from the field read's context.
- Implementation — Added exact invocation-context recovery for projected rows, strict handling for complete empty identity routes, location-based guard-field rebasing with exact provenance/bit geometry, and per-hop affine scalar-index substitution through unique full-width ABI bindings. Ambiguous or unsupported paths remain conservative and observable.
- Validation — Removed temporary deep-dump diagnostics from tests while retaining the pre-existing concise projection trace. Rebuilt in snapshot REWRITE and VERIFY modes, ran the six targeted regressions in each mode, reviewed twelve regenerated paired report snapshots, and ran the categorized Mermaid validator.
- 2026-11-04 08:25:10 UTC — Focused semantic and report checks passed. The full Class Recovery suite was not rerun; this checkpoint is limited to the six directly affected guard-projection regressions and report syntax validation.

## Implementation Details

- [`semantic_type_constraints.cppm`](../services/class-recovery/src/semantic_type_constraints.cppm) now extracts the unique caller-local invocation context from a projected field's exact call/actual/formal bindings instead of comparing composed context IDs as if they belonged to one function namespace.
- Guard-field lookup matches exact source field, callsite, receiver actual, owner view, and canonical byte/bit geometry. It does not require equal loaded-value occurrences: a discriminator load can happen before the branch that guards a later payload field, and matching storage location is the fact being rebased.
- Affine index terms are normalized after each call hop by substituting a callee formal only through one exact full-width scalar ABI binding in that invocation context. Ambiguous bindings, coordinate mismatches, unsupported predicates, or incomplete routes retain the existing partial frontier rather than producing an unconditional relation.
- Complete service-generated identity contexts (`callsite(...) && (true)`) with complete empty guard routes are treated as neutral formulas. This permits unguarded relay hops to compose while keeping callee-local guard requirements separate from caller authorization.
- Solver spans and structured logs expose bounded conjunction-scope and unsupported-conjunction counters. Guarded-projection frontiers now include the first normalization failure reason.
- The P5 progress log records the exercised proof boundary in [`RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).
- Twelve paired report snapshots were refreshed for the six focused tests under [`reports/global_dfg`](../services/class-recovery/tests/reports/global_dfg) and [`reports/semantic_model`](../services/class-recovery/tests/reports/semantic_model). Semantic reports expose function-scoped conjunction children and preserve mismatch frontiers.

## Problems and Resolutions

- The initial six-test VERIFY run failed at snapshot comparison even though semantic assertions had become satisfied. The reports reflected the new function-neutral conjunction representation and ruleset fingerprint. Rebuilt with `RECODE_TEST_SNAPSHOT_MODE=REWRITE`, rewrote only the twelve reports emitted by these six cases, then rebuilt with VERIFY and confirmed all six snapshots match.
- The first build invocation was malformed by PowerShell/CMD quoting around `VsDevCmd.bat` and exited before compilation. Reissued the build with a single-quoted `/c` command; subsequent builds completed successfully.
- An earlier guard-field lookup required an exact context-ID match. That rejected valid evidence because the discriminator LOAD and guarded target field can have different contexts. Replaced it with exact projection provenance and identical storage geometry; no value identity is inferred.
- A service-generated callsite identity context was rejected because it has a complete empty guard route but a nonempty display predicate. The solver now accepts only the exact `callsite(...) && (true)` spelling, with complete empty routes and the expected function scope.
- Affine guard rows use function-local index occurrence IDs. Comparing those IDs across caller/callee scopes rejected valid same-element routes. Exact full-width ABI substitution now rebases each term at each hop; mismatching `j` callsites still receive no `i`-guarded relation.
- Remaining limitation: only the tested exact and affine guard shapes through up to two call hops are established. General recursive conjunction nesting, unsupported guard operators, ambiguous/non-full-width scalar substitutions, and broader P5 constraint solving remain open.

## Validation

- `cmake -S . -B build -DRECODE_TEST_SNAPSHOT_MODE=REWRITE` — passed (5.52 s).
- `cmd.exe /d /c 'call "C:\Program Files\Microsoft Visual Studio\18\Insiders\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 && cmake --build build --target class_recovery_tests --parallel 4'` in REWRITE mode — passed (about 110.6 s).
- Six-test filter in REWRITE mode — passed, 6/6 (0.27 s): `ComposesGuardedFieldSlotContextAcrossIntermediateRelay`, `PropagatesGuardedFieldConstraintsThroughASharedCalleeByCallsite`, `PropagatesGuardedFieldConstraintsThroughTwoCallProjectionHops`, `RejectsUnconditionalTypeConstraintThroughGuardedIntermediateRelay`, `ProjectsAffineArrayGuardOnlyToMatchingCallsiteIndex`, and `ComposesAffineArrayGuardAcrossTwoCallsiteHopsWithoutCrossIndexLeakage`.
- `cmake -S . -B build -DRECODE_TEST_SNAPSHOT_MODE=VERIFY` — passed (4.73 s).
- Same `class_recovery_tests` build command in VERIFY mode — passed (about 84.5 s).
- Same six-test filter in VERIFY mode — passed, 6/6 (0.23 s); all semantic assertions and regenerated snapshots matched.
- `ctest --test-dir build -R '^class_recovery_mermaid_validation$' --output-on-failure` — passed; full categorized report-corpus Mermaid validation completed in 38.83 s.
- Reviewed the twelve changed snapshots: matching and mismatching callsites retain separate contexts; the two-hop affine report shows exact index rebasing and no cross-index relation; unresolved routes retain an explicit frontier with a reason.
- A full Class Recovery suite was intentionally not repeated. The earlier broad run took about 717 s and reported many snapshot mismatches; this checkpoint targeted the six semantic guard cases plus whole-corpus report syntax to keep feedback focused. Other suite failures are not claimed fixed here.
- A malformed build command failed before compilation in under 1 s and was retried successfully as documented above.
- Scoped `git diff --check` over the implementation, focused test, twelve related snapshots, plan entry, and task report — passed with no whitespace errors. Git printed only its existing LF-to-CRLF working-copy notices.

## Performance and Process Reflection

- Elapsed wall-clock span from task-report creation (06:59:24 UTC) to this final update is approximately 1 h 26 min. Measured command time is about 4 min 05 s: CMake configure 10.25 s, two builds about 195.1 s, six-test runs about 0.50 s combined, Mermaid validation 38.83 s, and the failed shell invocation under 1 s. The builds account for most measured waiting; their individual durations were about 110.6 s and 84.5 s.
- Investigation and source/report editing took an estimated 10–15 min based on the active command timeline. The remaining wall-clock gap is not attributable to a recorded build/test command and includes context continuation or idle time; it is not represented as active coding time.
- One full suite was not repeated: the directly affected code has six focused regressions, and report generation received a separate whole-corpus Mermaid check. Rebuilding twice was necessary because snapshot mode is selected at compile time, not by a runtime switch.
- The initial shell quoting error cost under 1 s and one retry. No parallel-agent/worktree conflicts, rebases, or duplicated implementation occurred. If snapshot mode becomes runtime-selectable without weakening snapshot safety, similar changes could avoid one of the two rebuilds.

## Final Outcome

- Completed this focused P5 guard-conjunction milestone: exact caller/callee guard contexts compose across the exercised direct and two-hop projections, affine indices are rebound per callsite, mismatches remain isolated, and unsupported evidence remains explicit.
- The six directly affected tests pass in both REWRITE and VERIFY modes; all twelve related snapshots were regenerated and validated, and all categorized report Mermaid diagrams parse.
- The overall Program Semantic Model goal remains active. No commit or staging was performed. Full-suite snapshot refresh, broader P5 solving, dynamic recursive stack activation semantics, general memory epochs/clobbers, and large-baseline resource validation remain follow-up work.
