# Plan Unified Decompilation and Source Regeneration

## Task Statement

Analyze the current task queue and generated-source publication flow, then prepare a detailed English Markdown plan under `todo/` for simplifying it. The proposed design should use stable, parentless `decompile_function` tasks to produce decompilation artifacts and stable, parentless `regenerate_source_file` tasks to materialize one physical source file. The `decompile_all_functions` and dependency fan-out coordinators should share the same phase model: finish required function decompilations first, then deduplicate affected physical source files and regenerate each file once. Treat semantic dependencies and include dependencies as the same kind of source impact, including functions, namespaces, types, globals, and file/include relationships. Keep the design simple, avoid unnecessary queue rows, and cover correctness, lifecycle, failure, retry, movement, and migration implications. The user clarified that old projects do not exist and need no old-project migration support. This is a planning and code-analysis task; do not implement the design. The final response should explain the plan briefly in simple Russian.

## Execution Timeline

- 2026-11-08 12:10:38 UTC - Confirmed the current checkout is the `main` branch and began tracing the existing task handlers, enqueue sites, generated-source publication, and prior source-index plan.
- Traced `decompile_function` request creation and execution, including the `publishGeneratedSource` payload/config path and source-specific artifact completion. Confirmed the backend enables source publication and decompile-all function tasks publish their own output today.
- Traced the shared `source_impact_fanout` handler and mutation admission. Confirmed include-only refreshes use that same handler, while semantic keys, include batches, and explicit file seeds can still create separate coordinator/file requests.
- Reviewed the Source Impact Index schema/query APIs, task queue contracts, related documentation, namespace dependency coverage, and source-file publisher. Kept semantic entity and direct include edges distinct while recommending one common coordinator/worklist.
- Drafted [`../todo/unified-decompilation-and-source-refresh-plan.md`](../todo/unified-decompilation-and-source-refresh-plan.md) with three task kinds, two coordinator scopes, a durable typed-file deduplication worklist, phase ordering, failure/move/recovery behavior, implementation steps, and acceptance/performance criteria.
- Reviewed plan headings, relative links, and trailing whitespace; all four relative file links resolve and no trailing whitespace was found. Confirmed only the report and requested plan are untracked.

## Implementation Details

The plan proposes exactly three task kinds: `decompile_function` for artifact/dependency output only, `regenerate_source_file` for one physical `.h`/`.cpp`, and `source_refresh` for a shared coordinator handler. The coordinator has `all_functions` and `impact` scopes. It completes required decompilation before draining a durable SQLite worklist of distinct typed source-file identities and enqueuing one global file task per identity. Include dependencies share this flow but retain their own indexed edge kind and direct reverse lookup. The worklist avoids an unbounded in-memory file set and deduplicates files discovered through function ownership, semantic keys, and include edges. The existing Source Impact Index remains intact; this is a follow-on scheduling/materialization plan.

## Problems and Resolutions

One PowerShell source-extraction command initially failed because interpolation parsed `$p:` as a drive-qualified variable. It was corrected to `${p}:` immediately; this took less than one second. A couple of broad source excerpts exceeded the tool output limit, so the investigation was narrowed to smaller line ranges and focused symbol searches. No code or plan issue remained unresolved.

## Validation

No builds or tests were run because the requested deliverable is a plan and repository instructions say not to add/run tests unless requested. Validation performed:

- Repeated targeted `rg -n` searches across `runtime/project/project_session.cppm`, `runtime/rpc/backend_service.cppm`, `runtime/rpc/service/backend_source_rpc.cppm`, `runtime/decompilation_index/dependency_index.cppm`, and queue/index README files to trace task requests, handlers, publication options, reverse lookups, namespace keys, and current behavior.
- Focused PowerShell reads of relevant source ranges in `project_session.cppm`, `dependency_index.cppm`, and `backend_source_rpc.cppm` to verify handler sequencing and source publication responsibilities.
- A PowerShell Markdown check over `todo/unified-decompilation-and-source-refresh-plan.md`: all four relative file links resolve and no trailing-whitespace lines were found.
- `git status --short`: only this execution report and the requested plan are untracked.

No compiler, test suite, or benchmark applies to this documentation-only task.

## Performance and Process Reflection

Total wall-clock duration was 20 minutes 51 seconds (12:10:38-12:31:29 UTC). Estimated time: about 13 minutes tracing task/index/source flows, about 7 minutes drafting and refining the plan, and under 1 minute for final Markdown/status checks. No build/test commands were run. Six focused `rg` invocations and several bounded code-range reads were used; two oversized outputs required narrower follow-up reads. One malformed PowerShell read command cost less than one second to correct. There were no agent/worktree conflicts, external waits, or repeated validations. For a similar analysis, starting with a symbol map of enqueue sites and publisher callbacks, then reading only the handler ranges, minimized repeated source extraction; inspecting the cross-cutting direct source publishers was necessary to ensure the plan did not leave a second write path behind.

## Final Outcome

Completed the requested plan at [`../todo/unified-decompilation-and-source-refresh-plan.md`](../todo/unified-decompilation-and-source-refresh-plan.md). It records the current split behavior, recommends one three-kind task model and a shared two-phase coordinator, preserves indexed include/entity semantics, addresses file moves and task failure/recovery, and defines bounded scalability/correctness acceptance criteria. No implementation was made. No old-project data migration is proposed, consistent with the user clarification. The final response should summarize the workflow in simple Russian.
