# Runtime Tests

[`CMakeLists.txt`](CMakeLists.txt) registers the runtime GoogleTest executable. The complete backend build and test workflow is available through the root [`../../build.bat`](../../build.bat) wrapper with `all --test`.

- [`runtime_tests.cppm`](runtime_tests.cppm) covers worker trace-context restoration, event replay, project-model currentness, persistence recovery, and trigger coalescing.
- [`analysis_input_tests.cppm`](analysis_input_tests.cppm) covers bounded analyzer inputs, deterministic work keys, safe result reuse, concurrent coalescing, failure, and cancellation.
- [`external_input_currentness_tests.cppm`](external_input_currentness_tests.cppm) verifies artifact digest and decoder identity checks.
- [`event_history_description_tests.cppm`](event_history_description_tests.cppm) verifies bounded event-history summaries and payload handling.

Standalone telemetry identity, W3C extraction, and span-scope contracts are owned by [`../../observability/cpp/tests`](../../observability/cpp/tests/README.md). Fixed reports used by current tests are listed in [`reports/README.md`](reports/README.md).
