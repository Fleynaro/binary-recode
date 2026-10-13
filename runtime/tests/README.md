# Runtime Tests

[`CMakeLists.txt`](CMakeLists.txt) registers the runtime GoogleTest executable.
The complete backend build and test workflow is available through the root
[`../../build.bat`](../../build.bat) wrapper with `all --test`.

- [`runtime_tests.cppm`](runtime_tests.cppm) covers worker trace-context
  restoration alongside event replay, hypothesis support, project-model
  currentness, persistence recovery, and trigger coalescing.
- [`call_target_currentness_tests.cppm`](call_target_currentness_tests.cppm)
  verifies that currentness paging retains the exact call-site scope.
- [`analysis_input_tests.cppm`](analysis_input_tests.cppm) covers bounded
  analyzer inputs, deterministic work keys, safe result reuse, concurrent
  coalescing, failure, and cancellation.
- [`external_input_currentness_tests.cppm`](external_input_currentness_tests.cppm)
  verifies artifact digest and decoder identity checks.
- [`hypothesis_report_contract_tests.cppm`](hypothesis_report_contract_tests.cppm)
  checks stable rendering and support-graph invariants for generic hypothesis
  events.
- [`hypothesis_durability_tests.cppm`](hypothesis_durability_tests.cppm)
  exercises partial persistence failure, lost acknowledgements, subscriber
  failures, retry, and replay.
- [`event_history_description_tests.cppm`](event_history_description_tests.cppm)
  verifies bounded event-history summaries and payload handling.

The standalone telemetry identity, W3C extraction, and span-scope contracts
are owned by [`../../observability/cpp/tests`](../../observability/cpp/tests/README.md).
Fixed reports used by current tests are listed in
[`reports/README.md`](reports/README.md). The focused inventory of retained
hypothesis coverage is in [`HYPOTHESIS_TEST_LEDGER.md`](HYPOTHESIS_TEST_LEDGER.md).