# Backend Test Path Performance - Execution Log

## Task Statement

Try to shorten the slow backend test paths by adding concurrency inside the operations exercised by the tests, rather than running GoogleTest or CTest cases concurrently. Measure the relevant path, preserve report contents and ordering, keep temporary work bounded, and run focused validation. Report the measured progress and any remaining bottleneck.

## Execution Timeline

- 2026-10-23 22:21:03 UTC - Started from the reported slow full-backend run and traced the report RPC and generated-source cache.
- Inspected prior timing evidence: the previous full backend suite took 1,807.34 seconds and passed 62/64 tests; `recode_runtime_rpc_tests` hit its 1,800-second CTest timeout. The named-export report integration case took about 1,201 seconds and failed after a 10-minute durable decompilation wait.
- Added bounded parallel report rendering and cache synchronization; built the RPC target and ran a focused cache test.
- Compared serial and parallel report generation on the 356-function integration fixture. The first serial-control experiment exposed a fallback bug because it emitted only one report; fixed it and repeated a full 356-report run.
- Replaced copied instruction/P-Code rows with immutable references and passed snapshot function indices directly, then ran the final four-worker report test.
- 2026-10-23 23:07:05 UTC - Completed focused validation and recorded the outcome. Elapsed wall time: approximately 46 minutes 2 seconds.

## Implementation Details

- [`runtime/rpc/service/functions.cppm`](../runtime/rpc/service/functions.cppm) now renders up to four function reports concurrently, limited by hardware concurrency. Results are consumed in entry-address order. A fixed worker window bounds the estimated in-flight instruction count to 16,384; an oversized function can run alone. The worker threads inherit the active telemetry context, and the RPC span records the worker count and instruction budget.
- Report listing now sorts compact instruction indices and retains pointers into the immutable RPC snapshot instead of building a tree of copied instruction objects. Existing P-Code vectors are formatted in place; only legacy instructions that lack P-Code invoke the decode callback. The report path passes each function's snapshot index directly, avoiding repeated entry-address lookups and full-instruction fallbacks for duplicate function entries.
- [`runtime/rpc/service/source/generated_source_repository.cppm`](../runtime/rpc/service/source/generated_source_repository.cppm) now protects its artifact map, LRU list, cache accounting, and global-symbol snapshot because report workers can access them together. The artifact factory still runs outside the lock.
- [`runtime/rpc/service/backend_source_rpc.cppm`](../runtime/rpc/service/backend_source_rpc.cppm) protects the recovered-signature memo used by concurrent report workers.
- [`runtime/rpc/tests/unit/generated_source_repository_tests.cppm`](../runtime/rpc/tests/unit/generated_source_repository_tests.cppm) adds a concurrent independent-artifact publication test.
- The instruction-count budget bounds temporary report work, not the final JSON response: an unbounded request for 200,000 functions still produces a response proportional to all report Markdown. One exceptionally large function can also exceed the normal per-window estimate while running alone.

## Problems and Resolutions

- The generated-source repository and recovered-signature memo had mutable shared state with no synchronization. Added narrow mutexes around cache operations; artifact generation remains outside the repository lock to avoid serializing decompilation.
- The first one-worker control run returned after one function because its serial fallback did not iterate the selection. The generated summary showed 1 report instead of 356, so that run was discarded as an invalid performance comparison. The fallback was corrected to render every selected function before the valid serial rerun.
- The focused native report test still fails its existing oracle comparison at `FUN_14000B400.md`, line 56. The final run generated all 356 reports; the test failure is a golden-content mismatch, not a report-count or ordering failure. The snapshot was not changed as part of this performance task.
- The test output contains thousands of summarized OpenTelemetry SDK warnings. The handler intentionally suppresses the SDK's free-form messages, so their exact cause was not established here.
- The long named-export RPC case waits on durable decompilation for a single function. Multi-report rendering does not parallelize that one-function request; its 10-minute timeout remains outside the demonstrated speedup.

## Validation

- `& .\build.bat rpc` - succeeded twice during the implementation; each build took about 73-75 seconds based on command output and elapsed tool waits.
- `& .\build.bat rpc --test --gtest_filter=RuntimeRpcGeneratedSourceRepository.*` - passed. CTest ran 3 selected targets, all passed; `recode_runtime_rpc_tests` itself took 0.11 seconds and total CTest time was 0.47 seconds. The build/test command took about 110 seconds because the test configuration rebuilt the RPC graph.
- `& .\build.bat integration --test --gtest_filter=NativeFunctionReportGenerationTest.FunctionReportGenerationWritesAllOracleStyleFiles` - run repeatedly while measuring:
  - Initial bounded four-worker run: test body 82.718 seconds; failed at the known line-56 golden mismatch.
  - Four-worker run after removing copied P-Code and instruction rows: test body 86.808 seconds; same golden mismatch.
  - Invalid one-worker experiment: 12.196 seconds, but generated only one report; discarded and fixed before comparison.
  - Correct one-worker control: test body 104.642 seconds; generated all 356 reports and failed at the same golden mismatch.
  - Final four-worker run with direct snapshot indices: test body 92.363 seconds; generated 356 Markdown files and failed at the same golden mismatch.
- The final four-worker run was about 12% faster than the valid serial control (92.4 versus 104.6 seconds). Earlier four-worker timing was 86.8 seconds, so run-to-run variation is material; this is a focused improvement, not a broad full-suite benchmark.
- `git diff --check -- runtime/rpc/service/functions.cppm runtime/rpc/service/source/generated_source_repository.cppm runtime/rpc/service/backend_source_rpc.cppm runtime/rpc/tests/unit/generated_source_repository_tests.cppm` - passed.
- The full backend suite was not rerun: the prior run already took about 30 minutes and timed out one CTest target. No claim is made that the full suite now passes or that the single-function durable-decompilation timeout is fixed.

## Performance and Process Reflection

- Total elapsed wall time was about 46 minutes 2 seconds (22:21:03-23:07:05 UTC). Investigation, editing, and report maintenance took approximately 34 minutes; builds and focused validation consumed roughly 12 minutes. These are estimates from the task timestamps and command/session output.
- Build/test command timings: the two RPC builds took about 73-75 seconds each; the filtered RPC test command took about 110 seconds including rebuild; the full report-test commands took about 96-109 seconds each, with the CTest body timings listed above. The invalid serial experiment took about 14 seconds including CTest.
- The report test was run five times during this task, including one intentionally invalid control that was discarded. Repeated runs were necessary to compare internal concurrency and then verify the final index-based implementation. No full suite was repeated.
- The command runner returned long synchronous builds/tests as sessions after 30 seconds, requiring several bounded output waits. This added interaction overhead; each wait resumed an active command rather than starting a new test.
- No parallel agents or worktree conflicts occurred. A more efficient follow-up would add explicit stage timing around report preparation, generated-source waits, and Markdown formatting, then benchmark against a stable pre-change baseline with telemetry export configured so SDK warning volume does not obscure results.

## Final Outcome

- Implemented bounded, deterministic four-worker report generation with concurrency-safe shared caches and reduced instruction/P-Code copying. The final focused measurement was about 12% faster than the valid serial control on the 356-function report scenario.
- The generated set contains all 356 function reports, but the oracle test remains red on the pre-existing `FUN_14000B400.md` line-56 mismatch. The earlier full-suite RPC timeout and the single-function decompilation wait are not resolved by this change.
- No full backend suite, frontend suite, or E2E suite was run for this focused performance request. Changes remain uncommitted.
- Progress checkpoint at 2026-10-23 23:10 UTC: the focused parallel report run still has the same line-56 `_guard_dispatch_icall_nop` oracle mismatch as the valid serial control. The measured run generated all 356 files; the parallel approach remains about 12% faster in the final comparison, with no evidence from these results that worker ordering/content caused the mismatch. No full backend suite was rerun for this isolated performance change, and it remains uncommitted.
