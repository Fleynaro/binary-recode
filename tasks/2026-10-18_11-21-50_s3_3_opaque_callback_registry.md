# S3.3 Opaque Callback Registry and Context Propagation

## Task Statement

Continue the Program Semantic Model implementation after the committed S3.2 savepoint. Implement the S3.3 callback-through-opaque-library scenario from the mandatory class-recovery stress fixture plan. Model a `CallbackUser` with an `id` and `payload`; register a callback and its context through an opaque external library; and make the callback read `payload` only under an `event == 1` guard. Without an explicit callback/registry relation, preserve the unknown external boundary. When a separately installed callback-edge hypothesis is supplied, propagate only the supported context pointer binding and event guard. Do not assume the library executes callbacks immediately or bind every registered context to every callback. Add focused Low-P-code integration tests, paired categorized Markdown reports, required telemetry/log assertions, documentation, and focused plus complete Class Recovery validation. Commit the validated S3.3 savepoint, then continue to the next planned gate toward completing the full Program Semantic Model plan.

## Execution Timeline

- 2026-10-18 11:21:50 UTC: Started S3.3 from S3.2 commit `bef27ac2`.
- 11:25-11:35 UTC (approx.): Reviewed the S3.3 acceptance criteria, callback and direct-call binding paths, durable relation identity, and snapshot codec. Chose a separate asynchronous environment contract so callback registration does not imply a synchronous call edge.
- 11:29-11:45 UTC (approx.): Added the public callback contract, distinct capture/event relation kinds, scoped service validation and relation construction, schema-v25 persistence, telemetry, integration fixture, and paired report generation.
- 11:45-11:53 UTC (approx.): Debugged callback event origins and test assumptions. The dispatcher fixture now has a durable Low-P-code use of the event entry. Tests resolve function indexes by `FunctionKey`, rather than relying on input order, and select the contract-bearing build span.
- 11:53-11:57 UTC (approx.): Added schema-v25 downgrade coverage, report and service documentation, and the S3.3 design-plan continuation entry. Fixed a looping JSON-key scan in the test-only downgrade helper after the first migration regression run exposed it.
- 11:58-12:00 UTC: Completed the entire Class Recovery test target and Mermaid validation. At that point 111 GoogleTests passed and the validator parsed 3,554 diagrams across 485 reports.
- 12:02 UTC: Committed the validated S3.3 savepoint; implementation continues with S3.4.

## Implementation Details

- Added `SemanticExternalCallbackRelationContract` to [the Class Recovery contracts](../core/contracts/class_recovery.cppm). It selects one exact opaque registration CALL, one later dispatch CALL, the installed callback body, and the ABI slices for callback pointer, captured context, event value, and callback entries.
- Added `external_callback_capture` and `external_callback_event` relation kinds. The service resolves the registered callback pointer before emitting the relations. Each relation retains hypothesis strength, an exact full-width bit mapping, the provider contract ID, and both relevant boundary-call supports. Only context capture feeds pointer-view propagation; event transfer stays a separate value relation.
- Added bounded request-shape checks and graph-local validation for call references, direct opaque boundaries, ABI register slots, callback entries, and width compatibility. An explicit contract can add a possible asynchronous relation but does not close opaque call effects or invent a synchronous call frame.
- Added schema 25 encoding and decoding for the callback relation kinds and contract IDs. Older schema readers remain accepted without fabricating callback facts. Snapshot regression helpers now downgrade callback-free schema-25 models safely and reject erasing nonempty callback contract IDs.
- Added [the opaque-callback integration test](../services/class-recovery/tests/class_recovery_opaque_callback_integration_tests.cppm). It registers the callback twice with different contexts, checks the default unknown behavior, then scopes one contract to the first registration and one dispatch. It checks the callback pointer selection, context and event ranges, guarded payload field, telemetry attributes/log, and schema round-trip.
- Added paired reports: [explicit-contract semantic model](../services/class-recovery/tests/reports/semantic_model/S3_3OpaqueCallbackCallsiteExplicitContract.md), [unknown-boundary semantic model](../services/class-recovery/tests/reports/semantic_model/S3_3OpaqueCallbackCallsiteUnknownBoundary.md), and the matching [explicit-contract raw graph](../services/class-recovery/tests/reports/global_dfg/interprocedural/S3_3OpaqueCallbackCallsiteExplicitContract.md) and [unknown-boundary raw graph](../services/class-recovery/tests/reports/global_dfg/interprocedural/S3_3OpaqueCallbackCallsiteUnknownBoundary.md). The semantic report shows separate asynchronous edges and contract identity; the raw reports retain only local DFG/CFG and opaque call boundaries.
- Updated [service documentation](../services/class-recovery/README.md), [test documentation](../services/class-recovery/tests/README.md), and the [Program Semantic Model plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). S3.4 remains the next planned adversarial case.

## Problems and Resolutions

- The first fixture version requested a callback LOAD at `callback_entry + 4`, but the LOAD belongs to the instruction at `+3`; corrected the assertion address.
- The dispatch event was initially an implicit ABI input not materialized as a durable local value, so no valid semantic source occurrence could be attached. Added a Low-P-code COPY that explicitly consumes the event register and retained the service fallback query at the pre-call point. The resulting event edge now begins at a durable caller-side value.
- Initial test assertions assumed `ProgramSemanticModel::functions` followed fixture input order. The model sorts by stable function anchors, so test assertions now look up each function index using its `FunctionKey`. The telemetry scope also captures both default and contracted builds, so the assertion now selects the span that reports a positive callback-binding count.
- The first migration-helper version searched repeatedly from the same JSON-key offset and spun while inspecting schema-v25 relation rows. The focused metadata migration regression exposed this; the scan now advances past each property key. The interrupted test was the agent's own process.
- The first full service run after the schema bump found two unchanged tests still expecting schema 24. Updated those assertions to schema 25; the next complete Class Recovery run passed.
- An initial function-index helper used an unqualified `FunctionKey` and failed to compile. Qualified it as `recode::core::FunctionKey`.
- An early `build.bat --help` invocation was treated as a build argument, because the wrapper's help mode is `help`. This was a command-usage failure and did not affect source state.

## Validation

- `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryOpaqueCallbackIntegration.*`: final focused callback test passed; CTest reported the test executable and Mermaid validation passing (13.48 seconds for Mermaid in that run).
- `.\services\class-recovery\build.bat --test --gtest_filter=ClassRecoveryOpaqueCallbackIntegration.*:ClassRecoveryVirtualFamilyIntegration.ValidatesOptionalItaniumAndMsvcMetadataWhileKeepingMappedDecoyUnknown`: passed after fixing the schema downgrade scan. The callback and v24/v25 metadata migration tests passed; Mermaid validation passed in 14.32 seconds.
- `.\services\class-recovery\build.bat --test`: final complete Class Recovery target passed. GoogleTest ran 111 tests from 26 suites in 11.54 seconds. `class_recovery_mermaid_validation` passed in 16.89 seconds and parsed 3,554 diagrams across 485 Markdown reports.
- The first complete Class Recovery run took 26.3 seconds and failed only two stale `schema:24` expectations in the mega and external-lifetime tests; both were updated, then the complete run above passed.
- One migration-focused run was interrupted after approximately 120 seconds when the test-only JSON scan loop was found; no source test failure was hidden. The helper was corrected and the focused migration pair plus full suite were rerun successfully.
- `git diff --check` reported no whitespace errors. Formatting and clang-tidy were not run because repository instructions prohibit them unless explicitly requested. Global DFG tests were not rerun because this increment consumes, but does not modify, Global DFG; the owning Class Recovery integration target exercises the relevant queries.

## Performance and Process Reflection

- Elapsed wall time from the recorded start through the savepoint commit was approximately 40 minutes and 20 seconds at 12:02 UTC.
- Estimated task time: approximately 14 minutes investigation/review, 13 minutes implementation and documentation, and 11 minutes compilation/test execution and waits. These are estimates reconstructed from the command history.
- The callback-only command `build.bat --test --gtest_filter=ClassRecoveryOpaqueCallbackIntegration.*` was invoked eight times: five test failures exposed fixture/event-source or function-index/span assumptions, one compile attempt exposed an unqualified test-helper type, one invocation had inconclusive output after its session handle was lost, and the final run passed. The successful callback-only run took 21.1 seconds, including 13.48 seconds for Mermaid validation.
- The combined callback/migration command was invoked twice: the first run spent about two minutes in the test-only JSON-key scan loop and was interrupted; the corrected run spent about 90 seconds in a broad incremental test-module rebuild, then passed both CTest entries (0.11 seconds for tests and 14.32 seconds for Mermaid validation).
- The full service command was invoked twice: the first run took 26.3 seconds and failed two stale schema assertions; the corrected run took about 65 seconds including rebuild, 11.54 seconds for 111 GoogleTests, and 16.89 seconds for Mermaid validation. The one-time `build.bat --help` misuse failed after 8.3 seconds. `git diff --check` was run three times and reported no whitespace errors.
- The focused full-service run was justified because the codec schema changed across the service and numerous migration assertions. No agent/worktree conflicts or external dependencies blocked work. Reusing a contract-specific lookup in test helpers and running the migration case immediately after changing the schema would have caught the non-advancing property scan before the broader run.

## Final Outcome

S3.3 implementation, tests, schema compatibility, documentation, paired report snapshots, telemetry assertions, and complete Class Recovery validation are complete and saved in a commit. No S3.3 acceptance criterion remains open. Work continues with S3.4 pool-index/lifetime epochs. The broader Program Semantic Model plan remains active and is not complete.
