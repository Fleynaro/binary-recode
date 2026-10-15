# Create Project Replay Failure and Retired Hypothesis Kinds

## Task Statement

Investigate the frontend error reported while creating a project, correlated with operation ID `op_2f167de7-48f7-470c-a64b-63a726124333`. Trace the operation through backend logs and OpenTelemetry spans, identify the cause, and fix it in the code. The user clarified that `StructFieldHypothesis` is no longer a needed event and asked to remove the obstacle instead of preserving its obsolete payload schema as an active workflow. New writes of this kind must stop; existing project history must still replay sufficiently for project creation to proceed.

## Execution Timeline

- 2026-10-15 09:54 UTC: Created this report and began locating telemetry and the live backend operation.
- 2026-10-15 09:56 UTC (approx.): Confirmed the live backend had TRACE logging configured from `.env`; selected its explicit instance and correlated the create-project operation with trace `8da5690d3623e6a0acf2aa0eecb84ceb`.
- 2026-10-15 09:58 UTC (approx.): Loki/Tempo evidence showed project recovery processing a 28,044-event log and failing on `HypothesisRecorded` sequence 15854. The diagnostic was "A structure-field payload has an unknown schema or missing fields."
- 2026-10-15 10:00 UTC (approx.): Git history showed that `StructFieldHypothesis.v1` kept its durable kind/version while its payload contract changed from eight fields to five, making existing rows fail the new strict decoder.
- 2026-10-15 10:03 UTC: Applied the user's direction to retire `StructFieldHypothesis.v1` and its dependent `TypeAggregateHypothesis.v1` workflow, while retaining opaque replay for history references.
- 2026-10-15 10:06 UTC: Added event-codec and registry regressions, and updated the domain/test-ledger documentation.
- 2026-10-15 10:07 UTC: Core focused build/tests passed. The first runtime build found an extra closing brace in the replaced test; removed it and the focused runtime test passed.
- 2026-10-15 10:09 UTC: The full runtime target suite exposed one event-history test that still wrote a new StructField event. Converted that test to use the retained FunctionBody kind for the same support-description coverage.
- 2026-10-15 10:11 UTC: Full `core` and `runtime` target test suites passed after the fixture update. A final core-interface change triggered another dependent rebuild and verification pass.
- 2026-10-15 10:20 UTC: Built the backend and RPC targets successfully from the current checkout; final diff check passed.

## Implementation Details

- [`core/domain/hypothesis.cppm`](../core/domain/hypothesis.cppm) now classifies StructField and TypeAggregate as retired/history-only kinds. Existing event writers already reject history-only kinds, so new durable writes are blocked.
- [`core/events/hypothesis_events.cppm`](../core/events/hypothesis_events.cppm) no longer applies the retired TypeAggregate payload decoder during historical event verification.
- [`runtime/hypotheses/hypothesis_store.cppm`](../runtime/hypotheses/hypothesis_store.cppm) no longer applies the removed StructField or TypeAggregate typed decoders during replay. Canonical identity, ID, and owner-reference validation remain in place; historical derivations can preserve their IDs and premises.
- [`core/tests/event_codec_tests.cppm`](../core/tests/event_codec_tests.cppm) verifies new writes fail with `unsupported`, while legacy StructField and TypeAggregate event bytes remain readable. A generic hypothesis round-trip test now uses a non-retired kind.
- [`runtime/tests/runtime_tests.cppm`](../runtime/tests/runtime_tests.cppm) replaces the active TypeAggregate support test with replay coverage for the old eight-key StructField payload and a dependent aggregate recipe, asserting both remain hidden and ineligible.
- [`runtime/tests/event_history_description_tests.cppm`](../runtime/tests/event_history_description_tests.cppm) now uses the retained FunctionBody kind to verify typed support-event descriptions after StructField writes are retired.
- [`core/domain/README.md`](../core/domain/README.md) and [`runtime/tests/HYPOTHESIS_TEST_LEDGER.md`](../runtime/tests/HYPOTHESIS_TEST_LEDGER.md) now describe these kinds as retired durable records.
- Built the updated backend executable at [`build/recode-backend.exe`](../build/recode-backend.exe). The currently live frontend backend is in another dirty worktree and was left running; its process must be restarted with the rebuilt executable for the UI to pick up the change.

## Problems and Resolutions

- Project recovery rejected a valid historical StructField row because its persistent `StructFieldHypothesis.v1` kind was unchanged even though the payload schema had changed. Resolved by retiring the kind and bypassing its removed typed payload validator during history replay.
- TypeAggregate rows and derivations can depend on StructField IDs. Retiring only StructField would leave typed aggregate replay able to fail on those same old field payloads. Resolved by retiring TypeAggregate alongside it and retaining old aggregate records and recipes opaquely for history linkage.
- The first TraceQL query was malformed and returned HTTP 400; direct Tempo trace retrieval by the known trace ID supplied the needed span evidence. A broad source search also included a nonexistent directory and was rerun over the actual `core`, `runtime`, and `services` trees. Both were read-only retries and took under a second each.
- Existing project data is append-only. The change stops new event writes and hides old records from active reads; it does not rewrite or delete historical log rows.
- The first runtime compilation failed with MSVC C2059/C2143 at the file end because replacing the old aggregate test left one extra `}`. Removed the extra brace; the focused runtime build then succeeded.
- The first unfiltered runtime suite ran 110 cases and found one stale test fixture still calling the newly rejected StructField event writer. Reworked it to exercise the same typed history-description behavior through a retained FunctionBody event; the rerun passed.

## Validation

- Runtime evidence: TRACE source reported as `.env`; operation ID `op_2f167de7-48f7-470c-a64b-63a726124333` correlated to trace `8da5690d3623e6a0acf2aa0eecb84ceb`; recovery failed on event sequence 15854 with the old StructField schema.
- `build.bat core --test --gtest_filter=CoreEventTest.RemovedHypothesisWorkflowsAreReadOnlyHistoricalData:CoreEventTest.RetiredTypeAggregateRecordsRemainReadableHistoricalData`: passed; 1 selected CTest executable, 0.41 s test time, 31.0 s command/build wall time.
- `build.bat runtime --test --gtest_filter=HypothesisStore.RetiredFieldAndAggregateRowsReplayAsOpaqueHistory`: passed; 1 selected CTest executable, 0.15 s test time, 24.8 s command/build wall time.
- First `build.bat core --test`: passed; complete core target suite, 0.05 s test time, 2.3 s command wall time.
- First `build.bat runtime --test`: failed during compilation on the test-brace error after 36.2 s. After that fix, the full run failed one stale StructField event-history fixture (110 cases, 108 passed, 1 skipped, 1 failed; 5.96 s test time, 8.0 s command wall time).
- Second `build.bat runtime --test`: passed; complete runtime target suite, 10.40 s test time, 25.8 s command/build wall time.
- Final `build.bat core --test`: passed; complete core target suite after the final source edits, 1.14 s test time and 41.5 s wall time including dependent module rebuilds.
- Final `build.bat runtime --test`: passed; complete runtime target suite after the final core/runtime module rebuild, 12.63 s test time and approximately 95 s command/build wall time.
- `build.bat rpc`: passed; linked `recode-backend.exe` and RPC targets, with 452 Ninja steps; command/build took approximately 2 minutes.
- `git diff --check`: passed after final source edits.
- Full project test suite: not run; the full affected `core` and `runtime` target suites were run instead.

## Performance and Process Reflection

- Total wall-clock time: approximately 26 minutes from report creation through final backend build and diff review.
- Investigation and telemetry review: approximately 8 minutes. Source/history inspection: approximately 3 minutes. Editing and documentation: approximately 6 minutes. Build/test wall time: approximately 6.5 minutes across all attempts, including the ~2 minute backend link build; two validation attempts failed (one compile typo and one stale test fixture), consuming about 44 seconds in commands before fixes.
- Telemetry retrieval was read-only. The malformed query and corrected source searches cost under one second each; no project history or live backend data was modified.
- No parallel agents or worktrees were used. The active backend belongs to a separate dirty worktree; edits are limited to the current checkout to avoid colliding with unrelated user changes.
- Focused tests provided fast feedback; the complete affected core and runtime suites were run at final verification. The full project suite was skipped because the changed behavior is in the shared event codec and runtime replay layer, both covered by those suites.

## Final Outcome

- New StructField and TypeAggregate hypothesis writes are rejected; previous records and dependent recipes replay opaquely for history linkage and remain hidden from active queries/support.
- Full affected core/runtime test suites passed, the backend linked successfully, and the final diff check passed. The active backend process still needs a restart using the rebuilt executable before the frontend can observe the fix.
- The live frontend backend remains in its prior process and worktree. Restart it with the rebuilt executable to apply the fix in the UI.
