# Restore Decompiled Function Artifacts

## Task Statement

The user ran the project and found no decompiled functions in the generated files. Decompiled outputs are expected under `recode/functions`, but that directory/content is absent. Diagnose the current runtime path and fix it so a normal successful decompilation persists the expected per-function artifacts. Avoid duplicate expensive decompilation. Add regression coverage and validate the focused path.

## Execution Timeline

- 2026-10-06 07:58:58 UTC: Started the regression investigation and created this report before repository exploration.
- 2026-10-06 ~08:04 UTC: Traced VS Code `GeneratedSourceController.initialize()` to RPC `source/tree`; confirmed tree generation batches function decompilation before materializing `recode/functions`.
- 2026-10-06 ~08:10 UTC: Reproduced batch failure in `GeneratedSourceMapsResolveFunctionsAndTypes`. Candidate completion treated strict graph publication failure as fatal to otherwise valid C decompilation, causing the tree operation to return before its all-function directory/file publication.
- 2026-10-06 ~08:17 UTC: Changed graph-publication failure to a non-fatal per-function diagnostic on `Decompilation`; retained native C, emitted a structured warning, and exposed the diagnostic through `decompiler/candidateGet`. Added filesystem assertions for the `recode/functions` directory and every listed source/header.
- 2026-10-06 ~08:26 UTC: The source-tree integration test passed and verified physical output files. Candidate RPC coverage then exposed an obsolete strict revision-increase assertion: normal `decompiler/get` now publishes the graph bundle first, so subsequent candidate retrieval can be idempotent at the same revision. Updated the assertion to accept equal revisions and confirmed repeat candidate retrieval remains stable.
- 2026-10-06 08:34:14 UTC: Formatting, static analysis, frontend contract validation, both focused RPC tests, and final diff checks completed.

## Implementation Details

The source-tree path is initiated by [`GeneratedSourceController.initialize()`](../../re-vscode/extension/src/generatedSource.ts), which calls RPC `source/tree`. The RPC prepares artifacts for the entire function set before [`GeneratedSourceTreeService`](../runtime/rpc/service/source/tree.cppm) publishes files. Candidate decompilation completion previously propagated every strict graph-publication error as a failed decompilation task. One function with a Low-Pcode storage operand rejected by graph validation therefore failed the batch and prevented all function files, including creation of `recode/functions`.

[`core/domain/decompilation.cppm`](../core/domain/decompilation.cppm) now carries an optional non-fatal `graph_hypothesis_diagnostic`. [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm) preserves successful native C when candidate graph publication fails, logs a warning, and records that diagnostic instead of returning a failed task. Successful graph publication still commits before the result completes. [`runtime/rpc/service/functions.cppm`](../runtime/rpc/service/functions.cppm) serializes the diagnostic in `decompiler/candidateGet`, and the paired [`CandidateDecompilerDocument`](../../re-vscode/contracts/src/index.ts) contract was updated. `source/tree` continues with valid C artifacts, so an invalid graph no longer suppresses every generated function file.

[`BackendServiceIntegrationTest.GeneratedSourceMapsResolveFunctionsAndTypes`](../runtime/rpc/tests/backend_service_integration_tests.cppm) now verifies that the source-tree response corresponds to an actual `recode/functions` directory and that each reported function `.cpp` and `.h` exists. [`BackendServiceIntegrationTest.FunctionAndDecompilerQueriesExposeNativeFacts`](../runtime/rpc/tests/backend_service_integration_tests.cppm) verifies the successful candidate response uses a null graph diagnostic and tolerates idempotent graph publication when ordinary function decompilation already committed it. [`runtime/rpc/API.md`](../runtime/rpc/API.md), RPC test documentation, core/project README files, and the frontend type contract describe the non-fatal diagnostic.

## Problems and Resolutions

1. The first generated-source integration run failed inside the batch because graph publication was part of the decompilation task's fatal result. Strict DFG validation rejected a raw Low-Pcode storage operand; a concurrent publication revision race was also observed during reproduction. The batch stopped before writing any function files. Graph publication is now best-effort for completed C, with a diagnostic and structured warning; the separate graph-publication serialization/rebase path remains in place.
2. The first rebuild after the diagnostic change failed to compile because telemetry's severity enumerator is `warning`, not `warn`. Updated the call to `telemetry::Severity::warning`; the subsequent RPC build passed.
3. The first candidate RPC regression run failed an assertion requiring `publishedRevision` to be strictly greater than the candidate-list revision. Since `decompiler/get` now publishes graph hypotheses during its same completion, the candidate request correctly reused that bundle without another revision. Changed the test to require a non-decreasing revision and retained its graph-ID/idempotence assertions.
4. `tidy.bat core --check` cannot resolve the existing MSVC module `recode.core.struct_field` when checking `struct_field_validation.cpp`. MSVC/CMake builds and the RPC integration executable successfully compile the changed core/runtime modules. Runtime tidy passes while skipping module consumers.

## Validation

All build/test commands were synchronous with finite timeouts.

- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.GeneratedSourceMapsResolveFunctionsAndTypes`: invoked three times. The initial reproduction failed in the generated-source batch (duration estimate ~80 s; its detailed log was not retained), one intermediate invocation stopped at the `warn` compile error, and the final test passed. Final RPC integration CTest duration was 271.58 s (271.84 s total CTest time). The test confirms `recode/functions` exists and every reported function source/header path is a regular file.
- `build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.FunctionAndDecompilerQueriesExposeNativeFacts`: invoked twice. First run failed after 80.73 s on the stale strict-revision expectation; after updating the assertion, it passed in 84.17 s (84.38 s total CTest time).
- `pnpm --filter @recode/contracts typecheck`: passed.
- `pnpm exec prettier contracts/src/index.ts --check`: passed.
- `format.bat runtime` and `format.bat core`: passed, formatting 202 and 192 files respectively.
- `tidy.bat runtime --check`: passed, analyzing 2 translation units and skipping 200 MSVC module consumers.
- `tidy.bat core --check`: failed on `struct_field_validation.cpp` because clang-tidy cannot resolve `recode.core.struct_field` from the MSVC module build; all module consumer files are skipped by the wrapper.
- `git diff --check` in both backend and frontend worktrees: passed; Git reported only the repository's normal LF-to-CRLF conversion notices.
- Full `build.bat all --test` was not run; the two focused RPC integration cases cover the source-tree and candidate-decompilation contracts. The source-tree test is deliberately long because it decompiles the integration binary's function set.

## Performance and Process Reflection

Wall-clock duration was 35 minutes 16 seconds, from 2026-10-06 07:58:58 UTC to 08:34:14 UTC. Approximate effort: 8 minutes tracing frontend/backend source-tree flow, 8 minutes implementation and contract/test updates, 16 minutes builds and integration-test waits, and 3 minutes formatting/report review; phase boundaries overlap slightly and are estimated from tool timestamps.

The focused source-tree test ran once to a final pass and took 271.58 seconds; the candidate RPC test ran twice, with one 80.73-second assertion failure and one 84.17-second pass. One intermediate rebuild exposed a compile-time enum-name mistake and was rerun after correction. Formatting wrappers process whole modules; all code edits were grouped before one final format pass per affected module. No parallel agents, worktrees, rebase conflicts, or duplicated decompilation requests were introduced. Native decompilation remains parallel; only graph publication is separated from its fatal success contract. Full-project tests were intentionally skipped in favor of the real source-tree integration path, which is itself the expensive regression scenario.

## Final Outcome

Successful decompilations now remain usable even when strict graph export fails, so source-tree generation can materialize `recode/functions` and its per-function `.cpp`/`.h` files instead of aborting the entire batch. The graph failure remains visible as `graphHypothesisDiagnostic` from candidate decompilation and as a structured warning. Both focused RPC tests, frontend contract typecheck/format validation, and source formatting passed. The known clang-tidy/MSVC-module limitation remains; actual native decompilation failures unrelated to graph publication are still fatal to the batch.
