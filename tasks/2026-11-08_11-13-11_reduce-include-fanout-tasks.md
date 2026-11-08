# Reduce Include Fan-out Task Overhead

## Task Statement

Reduce the number of lightweight include-refresh tasks created during `decompile_all_functions`, because excessive queue rows, scheduling, and worker coordination add overhead when source-file regeneration itself is relatively cheap. Preserve `regenerate_source_file` as a separate durable task for one physical source file. Inspect whether `decompile_function` already generates and publishes its own `.h/.cpp` output or relies on `regenerate_source_file`, and explain how the reduced task flow works. Implement in the main checkout.

The user attached a Task Queue screenshot showing 258 pending, 10 running, and 120 completed tasks, with many rows labeled “Refresh source includes” and targets under generated function paths such as `generated-source:functions/FUN_...`.

## Execution Timeline

- 2026-11-08 11:13:11 UTC — Confirmed the active checkout is `C:\RE\re` on `main`; began tracing include fan-out admission and pending-file recovery.
- 2026-11-08 — Confirmed `decompile_all_functions` prepares generated layouts in batches of at most 64 functions (up to 128 `.h/.cpp` file identities) before it admits function children. The old path enqueued one include coordinator per changed file identity. Chose to preserve these preparation boundaries, batch their include seeds into one bounded coordinator, and query them set-wise.
- 2026-11-08 — Implemented multi-seed include coordinator payloads with backward-compatible parsing, up to 128 seeds per task, set-oriented reverse lookup, and documentation updates. Preserved the single-seed reverse query path and the existing one-file `regenerate_source_file` task contract.
- 2026-11-08 ~11:43 UTC — First `rpc_compile` build completed. An in-memory `EXPLAIN QUERY PLAN` check showed the original disjunctive cursor predicate was not used as an index range, so changed include lookup to a row-value keyset comparison.
- 2026-11-08 ~11:46 UTC — Incremental `rpc_compile` build completed, and the updated plan showed a covering reverse-index seek with the row-value cursor range.
- 2026-11-08 ~11:51 UTC — A final direct CMake invocation failed because it lacked the Visual Studio developer include environment. The supported `build.bat rpc_compile` wrapper then rebuilt the final source successfully; final `git diff --check` passed on `main`.

## Implementation Details

`decompile_function` children persist artifacts and dependency edges, then publish their own generated source files through the registered `GeneratedSourceTaskPublisher` before the task completes. `regenerate_source_file` is used for other physical files that depend on changed entities or include targets.

The change groups typed include seeds within `prepare_mutation_refresh` into bounded batches of 128. A normal `decompile_all_functions` layout-preparation batch contains at most 64 functions and at most two file identities per function, so it now creates one include coordinator rather than as many as 128. At the 200,000-function planning baseline, if all functions need new layouts, this changes the estimated include-coordinator count from up to about 400,000 to about 3,200 (approximately 125 times fewer); the 200,000 `decompile_function` tasks and any needed one-file regeneration tasks are unaffected. Multiple seeds are serialized in the durable coordinator payload and queried in one indexed SQL statement; each seed CTE reads at most 501 candidates before the query deduplicates matching files. One seed keeps the existing task identity and single-target query for compatibility and minimal work. File dependents continue to be admitted as individual `regenerate_source_file` tasks.

Relevant code: [`runtime/project/project_session.cppm`](../runtime/project/project_session.cppm), [`runtime/decompilation_index/dependency_index.cppm`](../runtime/decompilation_index/dependency_index.cppm). Queue/index behavior is documented in [`runtime/task_queue/README.md`](../runtime/task_queue/README.md), [`runtime/decompilation_index/README.md`](../runtime/decompilation_index/README.md), and [`runtime/project/README.md`](../runtime/project/README.md).

## Problems and Resolutions

The first design pass considered batching seeds only within one mutation. Tracing the actual flow confirmed the bulk decompile layout preparer already mutates source files in bounded 64-function batches, so coalescing at the existing mutation boundary addresses the observed task multiplication without adding a global accumulator or changing the durable queue lifecycle. The first query-plan inspection found that the disjunctive keyset condition scanned the selected index range from its beginning. Replacing it with a row-value comparison produced an indexed keyset seek. A report-update patch initially missed because the PowerShell display had rendered the Unicode quote differently; the report was recreated as UTF-8 and no source change was affected. A direct final CMake invocation lacked the initialized MSVC include environment and failed to resolve the standard `<algorithm>` header; the supported build wrapper restored that environment and compiled the final code successfully.

## Validation

- `git diff --check` — passed in the final review after the code and report edits.
- `build.bat rpc_compile` — passed three times. The first build compiled 396 Ninja steps and took approximately 121 seconds, including CMake configuration; the second incremental build compiled 39 steps and took approximately 67 seconds; the final wrapper build compiled 33 steps and took approximately 63 seconds. These builds did not run tests.
- `cmake --build build --target recode_runtime_project --parallel` — one final narrow-build attempt failed in approximately 0.3 seconds because the direct invocation did not initialize the MSVC developer include paths (`C1083: Cannot open include file: 'algorithm'`). Re-running through `build.bat rpc_compile` succeeded; this was an environment/setup issue, not a source compile error.
- In-memory SQLite `EXPLAIN QUERY PLAN` inspection — passed for a two-target query with a non-empty cursor. It showed `SEARCH d USING COVERING INDEX source_file_dependencies_include_reverse` with `(source_kind,source_id)>(?,?)`; final duplicate grouping uses a temporary B-tree over the bounded candidate rows.
- No test suite or tests were run.

## Performance and Process Reflection

The task took approximately 42 minutes 19 seconds from the report's 11:13:11 UTC start until the 11:55:30 UTC final review. The three successful build waits totaled approximately 251 seconds (about 121, 67, and 63 seconds); the failed direct CMake attempt took about 0.3 seconds. Investigation, editing, documentation, query-plan inspection, and review outside the build waits used approximately 38 minutes 8 seconds; the tooling did not separately time investigation versus editing. The first build was expensive because the existing configuration required a 396-step backend dependency build. The second build followed the query-plan correction, and the third verified the final source after correcting its diagnostic text. The direct CMake retry bypassed required MSVC setup; the wrapper build resolved it. No tests were run. Free space was about 28.0 GB before building and 26.06 GB afterward; the existing build directory was reused, and no ad hoc temporary files were created. Compiler outputs remain in the existing build directory. The implementation adds no persistent rows, migration, or retained RAM index. A maximum coordinator contains 128 typed identities; one SQL page considers at most 128 × 501 = 64,128 candidates, and SQLite uses the reverse index for each keyset-limited target seek. At the baseline, expected source identities are short generated paths, but there was no representative workload benchmark, so actual wall-time improvement is not claimed.

## Final Outcome

Include fan-out task count and index query work are reduced through bounded seed batching while function decompilation and one-file `regenerate_source_file` tasks retain their existing behavior. `decompile_function` already publishes its own generated `.h/.cpp` output before completion. Backend compilation and the index-plan inspection passed. Tests and representative-scale runtime benchmarks were intentionally not run; actual queue-volume and elapsed-time changes on a live `decompile_all_functions` run remain to be observed.
