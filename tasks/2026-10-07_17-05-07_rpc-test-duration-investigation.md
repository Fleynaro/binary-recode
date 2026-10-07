# RPC Integration Test Duration Investigation

## Task Statement

Explain the main reason the recently observed test runs take a long time. Inspect the RPC integration-test fixture and the failing cases, do not rerun tests, and distinguish measured evidence from inference.

## Execution Timeline

- **2026-10-07 17:05 UTC** - Read the RPC integration fixture, the eight slow RPC cases, backend `source/tree` dispatch/materialization, and recorded full-suite/focused-run durations. No tests were run.
- **2026-10-07 17:05 UTC** - Summarized the primary runtime cost and limits of the diagnosis.

  Read-only commands included `rg -n -C 4` over the eight test names, `Get-Content ... | Select-Object -Skip 690 -First 100` for fixture setup, `Get-Content ... | Select-Object -Skip 210 -First 35` for RPC dispatch, and slices around backend source-tree preparation and artifact cache misses. `rg -n -C 2 'source/tree'` located test call sites.

## Implementation Details

- Read [`runtime/rpc/tests/backend_service_integration_tests.cppm`](../runtime/rpc/tests/backend_service_integration_tests.cppm), especially the shared fixture setup and `ensure_analyzed()` implementation, plus the selected source-map/prototype/type-rendering cases.
- Read [`runtime/rpc/backend_service.cppm`](../runtime/rpc/backend_service.cppm), including `source/tree` dispatch, source-tree generation, batch decompilation, and per-function generated-artifact cache misses.
- Read the existing CTest log and task report for measured test durations. No production code or tests were changed.

## Problems and Resolutions

- **The broad RPC test target is slow, but its individual steps do not currently emit a duration breakdown for analysis versus source generation.** Source inspection shows that fixture analysis is shared once per test suite, while default `source/tree` requests are synchronous and can batch-decompile pending functions. The selected tests call `source/tree` around source edits and generated-file assertions. This identifies the main cost path, but the logs do not prove how much of each case's wall time belongs to one specific endpoint.
- **Focused RPC tests can be much slower than ordinary unit tests.** These cases exercise a real PE-backed backend, native project analysis/decompilation, RPC mutations, and generated source artifacts. Their end-to-end nature is intentional, but using source-tree-wide synchronous work for checks that often need one function is an expensive test design choice.

## Validation

- Read-only source inspection and prior test-log review only.
- No build or tests were run, as requested.
- `git diff --check` passed for tracked changes; a PowerShell `Select-String` scan found no trailing whitespace in this new untracked report.

## Performance and Process Reflection

- **Elapsed time:** about 1 minute 31 seconds, based on the UTC clock from task start through final validation.
- **Time distribution:** approximately 75 seconds reading source and recorded output; approximately 16 seconds documenting conclusions. No build/test wait occurred.
- **Commands:** three batched read-only source/log inspections; no validation command was run more than once.
- **Efficiency:** fixture sharing and backend materialization paths were inspected first, which ruled out the likely assumption that every test reruns native project analysis. A future timing trace should separately record suite setup, first analysis, each `source/tree` request, number of cache misses/decompiles, and mutation-triggered regeneration.

## Final Outcome

- The measured slow cases exercise end-to-end RPC source generation backed by native decompilation. Source inspection points to synchronous `source/tree` materialization of pending functions on cache misses as the main likely cost path. Analysis is shared once within the fixture suite and therefore is not rerun for every selected case.
- The available logs do not include endpoint-level spans for the 8 focused failures, so exact per-operation attribution is not established. The evidence supports the source-generation/decompilation path as the main cause, but does not prove that every second was spent in the decompiler.
- No code or test changes were made. Focused timing instrumentation or narrower fixture source-tree generation would be a future optimization task.
