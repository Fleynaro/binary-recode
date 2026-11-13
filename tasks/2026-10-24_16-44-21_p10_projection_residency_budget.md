# P10 Projection Residency Budget

## Task Statement

Continue implementing the complete Program Semantic Model and Class Recovery objective in the current worktree. Advance P10 from occurrence-count staging limits toward explicit, measurable byte-residency control for detached Global DFG projections. Inspect current build-policy identity and snapshot compatibility, graph projection storage, and existing telemetry. Implement the next coherent bounded-memory step with clear partial/strict semantics, focused tests, accurate documentation, and a task report. Do not describe a projection-local byte limit as a whole-process RSS bound; keep the overall objective active until every requirement in the design and supplied stress plan is verified.

## Execution Timeline

- 2026-10-24 16:44:21 UTC: Created this report before inspecting implementation state.
- 2026-10-24 16:45–16:48 UTC (approx.): Inspected P10 status and the graph release lifecycle. Confirmed occurrence limits are checked before projection copies, while release telemetry exposed several disjoint estimates without one combined tracked subtotal.
- 2026-10-24 16:48 UTC (approx.): Added aggregate capacity accounting and regression assertions, then documented the exact scope and exclusions. One initial documentation patch failed because its context did not match; reapplied against a narrower stable anchor.
- 2026-10-24 16:49–16:51 UTC (approx.): Ran the focused class-recovery build/test command. The service and test modules compiled, then the residency CTest target passed.
- 2026-10-24 16:54 UTC: Reviewed documentation, test result, and whitespace checks; finalized this report. A PowerShell `Get-Date -AsUTC` attempt failed because this shell version lacks that parameter; UTC time was obtained from the clock tool instead.

## Implementation Details

- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) now reconstructs `tracked_graph_staging_capacity_bytes` from disjoint CFG-block, memory-access, and remaining graph-vector capacity estimates, plus the still-live `FunctionWork` descriptor buffer and unique-storage alpha-slot arena. The stage span, enclosing span, and lifecycle log report the components and subtotal.
- Remaining graph-vector estimates include the nested effect-profile, ABI-profile, and operation-guard map storage tracked by this release lifecycle.
- [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm) checks that the components add up across release stages and that no detached graph projection remains before guard normalization.
- [README.md](../services/class-recovery/README.md) and the [P10 design](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) document that this is a tracked capacity subtotal, not a configured byte cap, complete heap estimate, or RSS measurement.

## Problems and Resolutions

- A first README patch used stale line wrapping and failed context verification. Reapplied the change using a stable adjacent declaration as the anchor.
- The PowerShell command `Get-Date -AsUTC -Format 'yyyy-MM-dd HH:mm:ss UTC'` failed (`Get-Date` does not support `-AsUTC` in this shell). Used the clock tool for UTC timestamps.
- The existing worktree contains many unrelated in-progress changes from the larger objective. They were left untouched; this task added only its focused implementation, regression, documentation, and report updates.
- The estimate excludes dynamic strings, allocator metadata, shared guard-route payloads, leased Global DFG bodies, and semantic-model tables. It is therefore useful for lifecycle visibility but does not enforce total residency.

## Validation

- `services/class-recovery/build.bat --test --gtest_filter=ClassRecoveryResidencyTest.*` — passed; build completed and CTest reported `class_recovery_tests` 1/1 passed, 0.10 seconds test time, 0.13 seconds CTest total. The command took approximately 149.2 seconds wall-clock including compilation and four continuation waits after the runner's initial 30-second yield. It rebuilt the service and test executable because project inputs had changed.
- `git diff --check -- services/class-recovery/src/class_recovery_service.cppm services/class-recovery/tests/class_recovery_tests.cppm services/class-recovery/README.md todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` — passed with no whitespace errors. Git emitted only the existing LF-to-CRLF working-copy notices.
- No full class-recovery suite or repository-wide suite was run: the focused residency test directly covers the changed metric relationship, and the wrapper still had to recompile the service test executable. Formatting and clang-tidy were not run because they were not requested.

## Performance and Process Reflection

- Total elapsed task time: approximately 9 minutes 53 seconds, from 16:44:21 to 16:54:14 UTC.
- Approximate time allocation: 3 minutes investigation, 1 minute 50 seconds editing, 2 minutes 29 seconds build/test (including build waiting), and 2 minutes 34 seconds final review/reporting.
- The focused build/test command ran once and passed. Its roughly 149-second duration was dominated by recompiling the large C++ module test executable; the filter constrained executed tests, not compilation scope.
- One documentation patch attempt and one timestamp command failed for the mechanical reasons above; neither affected source behavior. The final whitespace check ran once and passed.
- No agents, concurrent worktrees, rebases, or file conflicts were involved. For a similar task, checking likely patch anchors before applying and using the clock tool directly would avoid the two small command retries. A preconfigured object target or smaller residency test executable would reduce the rebuild cost, but was outside this task's scope.

## Final Outcome

Completed measurable accounting and a regression for a tracked graph-staging capacity subtotal. This improves observability of the simultaneous staging components but does not yet impose a byte budget. Whole-build residency, all fact/payload coverage, solver and cache budgets, source-body eviction equivalence, disk/cancellation rollback gates, and representative 200,000-function resource and throughput validation remain open. P10 and the overall Program Semantic Model/Class Recovery goal remain active and incomplete.
