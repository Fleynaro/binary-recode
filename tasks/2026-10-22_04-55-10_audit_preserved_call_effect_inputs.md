# PSM Continuation: Audit Preserved Call-Effect Input Lifetime

## Task Statement

Continue the Program Semantic Model / Class Recovery implementation after checkpoint `8c0e225d`. Audit the sparse per-function `preserved_call_effect_inputs` staging map, identify every consumer and its last-use boundary, and determine whether its storage can be released or represented more compactly without changing stack-pointer call-effect facts, certainty, deterministic results, cancellation, or budget behavior. If a safe reduction is available, add focused behavior/telemetry coverage, update documentation and the PSM design ledger, run focused and complete Class Recovery VERIFY checks, commit the checkpoint, and continue toward the full PSM objective.

## Execution Timeline

- 2026-10-22 04:55:10 UTC - Started the next P2 staging-lifetime audit after checkpoint `8c0e225d`.
- 2026-10-22 04:57 UTC - Traced all resolver-map references. The final read is in pointer-adjustment candidate discovery; later pointer relation construction uses the copied candidates, and memory-state projection starts afterward.
- 2026-10-22 04:58 UTC - Added an explicit swap-based release at that boundary, lifecycle span/log counters, documentation, PSM ledger entry, and regression assertions in the existing ABI-preserved RSP fixture.
- 2026-10-22 05:00 UTC - The first focused VERIFY build caught that `telemetry::Span` has no `reset()` method. The release span now uses `std::optional<telemetry::Span>`, matching nearby lifecycle instrumentation; the initial build took about 46 seconds including CMake/vcpkg reconfiguration and stopped at that compile error.
- 2026-10-22 05:02 UTC - The corrected focused VERIFY build compiled the changed service and stress-test modules and passed both registered checks. The selected GoogleTest executable completed in 0.09 seconds and Mermaid report validation completed in 21.33 seconds; total wrapper time was about 106 seconds because CMake rebuilt dependent module units.
- 2026-10-22 05:02 UTC - The full Class Recovery VERIFY command completed without rebuilding and passed both registered checks: the full Class Recovery test executable (13.13 seconds) and Mermaid report validation (20.97 seconds), 34.13 seconds reported total CTest time.

## Implementation Details

`FunctionWork::preserved_call_effect_inputs` is populated only after an exact pre-call stack-pointer resolver result is validated. All map reads are through `resolve_address_expression` and its recursive calls, with outer-stage callers at address/memory projection, caller-binding receiver resolution, and the pointer-adjustment candidate scan. The last direct caller is the scan ending immediately before construction of pointer-adjustment relation indexes. After that scan, candidate `AddressAdjustment` values and semantic exact-bit facts already contain everything needed; no later source reference reads the map.

The map is now swapped with an empty map after its final scan, before the subsequent whole-program relation and memory-state projections. The release span/log report exact function/row counts, zero remaining rows, release strategy, last consumer, and a deliberately scoped estimate of bucket-pointer plus key/value payload bytes (excluding node links and allocator metadata). The existing hidden-sret/receiver test already exercises an RSP call effect with a resolver-produced MAY alternative and exact 64-bit relation; it now also checks release ordering and telemetry while retaining those semantic assertions.

## Problems and Resolutions

The first README patch used stale surrounding wording and did not apply; the sections were re-read and the documentation was applied against their current text. The first focused build exposed the span-lifetime API mismatch described above; it was corrected to the module's optional-span pattern. No known implementation or repository-state issue remains.

## Validation

`git diff --check` passed before validation. The focused run `services/class-recovery/build.bat --test --snapshot-mode=VERIFY --gtest_filter=ClassRecoveryStress.HiddenSretAndExplicitReceiverKeepAbiPortsSeparate` was attempted twice. Attempt 1 failed at compilation because `telemetry::Span::reset()` is not a member (about 46 seconds, no tests); after converting the span to `optional<Span>`, attempt 2 passed compilation and both selected registered checks (about 106 seconds total; GoogleTest 0.09 seconds, Mermaid 21.33 seconds). The complete feature run `services/class-recovery/build.bat --test --snapshot-mode=VERIFY` then passed all 2 registered CTest entries: the unfiltered Class Recovery executable (13.13 seconds) and Mermaid report validation (20.97 seconds); CTest reported 34.13 seconds total. Final diff review and commit are pending.

## Performance and Process Reflection

Total wall-clock from 04:55:10 to the last check at 05:02:15 was about 7 minutes 5 seconds. Investigation/editing and documentation took approximately 3 minutes 59 seconds; validation commands consumed about 3 minutes 6 seconds. The focused wrapper ran twice (about 46 seconds on the failed compile and 106 seconds on the successful run); the full wrapper ran once (about 34.7 seconds). The second focused run rebuilt 27 dependent C++ module/test units after the initial compile failure; the full run did no rebuild. Tool waiting was limited to the command runner's 30-second maximum yields, with one short completion poll per long command. No worktree, agent, or duplicated-edit conflicts occurred. The earlier context-mismatched documentation patch cost one short retry. A future such slice is faster if the wrapper's selected module dependencies are built before the change and the telemetry span type is checked before coding.

## Final Outcome

Implementation, telemetry, regression assertions, documentation, focused validation, and full Class Recovery VERIFY are complete. The only intentional limitation is that the memory estimate excludes implementation-specific unordered-map node links and allocator metadata. Commit remains as the final action for this checkpoint.
