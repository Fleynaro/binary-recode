# Execution Report: Namespace Rename Leaves Stale Type Names

## Task Statement

Investigate why renaming the `engine` namespace to `eng` in materialized sources during `dev:extension:real:migration` leaves old `engine` type names inside function bodies. The user emphasizes that function code appears to be regenerated and suspects an old name is still being passed. Inspect recent `tasks/` reports about namespace renaming. Trace the actual operation through Grafana/OpenTelemetry/Tempo when available, or follow the static code path, and explain where the new namespace mapping stops reaching function-body type spellings.

The user attached a screenshot of generated C++ functions whose declarations and member accesses use `eng::Ped`, while constructor casts and other casts/calls inside bodies still contain `engine::Entity` or `engine::Ped`. Red arrows point to the stale `engine::Ped*` and `engine::Entity*` spellings.

## Execution Timeline

- **2026-11-09 10:20:35 UTC** — Started the investigation and created this report before code and trace inspection.
- **10:21–10:23 UTC** — Read the recent namespace task reports and `docs/OBSERVABILITY.md`; verified that Loki and Tempo datasources were healthy and discovered the live backend session.
- **10:13:42.959 UTC (observed from Grafana)** — The user's current `source/renameNamespace` request changed `engine` to `eng` in `migration-project-238138792501900`, committing revision 11828 from 11827. The trace reports `source_refresh_queued`.
- **10:13:43–10:13:46 UTC (observed from task queue)** — Source-refresh coordinator task 1080 ran for revision 11828 and completed with `source_refresh_partial`. Six `regenerate_source_file` tasks at that revision completed, including `classes/Ped/Ped.cpp` and `classes/Ped/Ped.h`.
- **10:24–10:38 UTC** — Queried bounded task queue views and compared the source regeneration and native decompilation paths. No `decompile_function` task was present at revision 11828 in the newest 50-task page; the project-wide decompilation status was already ready at that revision.
- **2026-11-09 10:38:45 UTC** — Confirmed that ProjectTypeSnapshot and QueryTypeProvider preserve the canonical type namespace. Completed the report; no source implementation was changed.

## Implementation Details

This was an investigation-only task. The only repository file created is this execution report.

Inspected the recent reports [Namespace Dependency Impact](2026-11-08_01-39-09_namespace-impact-index.md) and [Namespace Rename Error Investigation](2026-11-08_21-20-50_investigate-namespace-rename-error.md). The dependency-index task added namespace reverse-dependency edges and connected rename to the bounded `source_refresh(scope=impact)` coordinator. It did not add a transformation for old namespace-qualified type tokens already present in native function-body text.

The sparse rename event deliberately leaves canonical project snapshots immutable. `ProjectSession::rename_namespace_path` records the imported/current path mapping; current namespace names are applied at source-rendering boundaries. The generated source text context maps namespaces for rendered declarations and type spellings, and `apply_current_namespace_paths` is called by physical source-file materialization paths.

The native type provider does not receive that mapping. `ProjectTypeSnapshot::type_by_id` in [decompiler_service.cppm](../services/decompiler/decompiler_service.cppm#L2419) returns the raw `query->data_type(id)` descriptor. The decompiler builds a C++ qualified type spelling directly from `type.namespace_name + "::" + type.name` at [decompiler_service.cppm](../services/decompiler/decompiler_service.cppm#L3694), and `QueryTypeProvider` is installed without a namespace-path callback at [decompiler_service.cppm](../services/decompiler/decompiler_service.cppm#L7388). A forced native decompile would therefore still see `engine` in the type descriptor.

The function artifact builder rewrites mapped global names and sanitizes identifiers in [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm#L1482). It has a separate pass that qualifies resolved direct calls using `source_qualified_function_name` at [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm#L1719). It has no corresponding pass that remaps namespace components in native decompiler type tokens. Thus the method call can become `eng::Entity::update(...)` while the cast emitted into the same body remains `(engine::Entity*)this_`.

The exact request trace also shows why another source publication did not change that cast: `source/renameNamespace` queued a source-refresh coordinator with `force_native_decompilation=false`. The coordinator regenerated physical `.h`/`.cpp` files from the existing function artifacts. The unchanged canonical type snapshots and saved native body still carry the imported `engine` spelling. Even a future forced native decompilation would need a namespace-aware type provider or output transformation, because the event does not rewrite those canonical type descriptors.

Relevant code: [project_session.cppm](../runtime/project/project_session.cppm), [backend_source_rpc.cppm](../runtime/rpc/service/backend_source_rpc.cppm), [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm), [source_materialization.cppm](../core/domain/source_materialization.cppm), and [API.md](../runtime/rpc/API.md).

## Problems and Resolutions

- A Loki label discovery query using the empty selector `{}` was rejected because Loki requires a selective positive matcher. Retried with `{service_name="recode-backend"}`.
- A line-text search for `source/renameNamespace` returned no entries because `rpc_method` is structured metadata. Switched to `{service_name="recode-backend"} | rpc_method = "source/renameNamespace"`, which located the exact operation and trace.
- A 12-hour Loki query was broader than needed and scanned about 540,000 lines before line filtering. Subsequent checks used a one-hour range or the exact operation ID.
- `rpc-agent.bat` without a mode failed immediately with “missing mandatory parameters: Mode.” A normal `call` invocation also lost JSON quoting through the batch boundary (`Invalid JSON primitive: source_refresh`). Used the documented `call-base64` form for read-only `taskQueue/list`, `taskQueue/runs`, and `taskQueue/status` requests.
- The first Base64 helper attempt used `btoa`, which is unavailable in this execution runtime. Replaced it with a small ASCII Base64 encoder. The initial large task-list response was truncated before JavaScript could parse it; parsing and filtering the bounded response inside PowerShell avoided the truncation.
- `list_tempo_attribute_values` rejected the dotted attribute in its filter expression. It was not needed after the task queue returned the relevant run and file tasks.
- No build or test failure occurred; no implementation edits were needed for this diagnosis.

## Validation

- Grafana datasource health: Loki and Tempo both reported healthy.
- Loki query for structured metadata `rpc_method = "source/renameNamespace"` found operation `op_6c3ac3b7-24b6-4c54-82f9-18bc51348004`; Tempo trace `c8717052d292ad71a3c29e43581cab0c` confirmed `engine` → `eng`, selected file `classes/Ped/Ped.h`, commit revision 11828, and result `source_refresh_queued`.
- The trace's `project.mutation_refresh.enqueue` span reports one source-refresh coordinator, one source-file regeneration seed, no dependent functions enumerated synchronously, and `force_native_decompilation=false`.
- `taskQueue/runs` for source-refresh task 1080 reports requested revision 11828 and result key `source_refresh_partial`. `taskQueue/list` shows six `regenerate_source_file` tasks requested at revision 11828, all completed, including the Ped header and implementation.
- `taskQueue/list` for the newest 50 `decompile_function` tasks returned zero tasks at revision 11828. Tempo searches for `FUN_140002080` and `FUN_140002160` after the rename found no matching native-decompilation traces. `taskQueue/status` showed revision 11828 ready, 356 eligible functions, zero pending functions, and the prior “Decompile all functions” run complete at 356/356.
- Static search confirmed that `apply_current_namespace_paths` has only three call sites in `backend_source_rpc.cppm`, all in source-file materialization. `ProjectTypeSnapshot::type_by_id` reads raw `query->data_type(id)` descriptors, and the native type provider has no current-namespace mapping callback. The function artifact builder qualifies resolved calls but has no type-token namespace rewrite.
- No build or tests were run because this task requested a diagnosis and made no implementation changes. Final `git status --short --branch` showed this report and a separate untracked report, `tasks/2026-11-09_10-26-30_entity-dependents-tabs-navigation.md`; the latter appeared during the investigation and was left untouched. No source files were modified.

## Performance and Process Reflection

- **Wall-clock duration:** 18 minutes 10 seconds, from 10:20:35 to 10:38:45 UTC.
- **Time split (estimate):** about 2 minutes reading prior task reports; 6 minutes correlating the rename and queue run in Grafana/Tempo; 7 minutes tracing source refresh and native type-provider code; 3 minutes recording findings and checking the worktree.
- No builds or tests were run. Successful bounded Grafana and RPC reads took under about 4 seconds each; the live RPC agent discovery took 3.12 seconds. The exact source-refresh and regeneration runs completed within the timestamps recorded above. There was no long-running wait or asynchronous polling.
- No agents or worktrees were used for this investigation, and no source edit conflict occurred. A second task report appeared in the shared worktree while this investigation was active; it was preserved and left untouched. Several exploratory calls were retried after the selector, structured-metadata, JSON-quoting, and output-size issues described above. The broad 12-hour Loki request was the main avoidable cost; starting with the exact structured metadata filter and a one-hour range would be faster.

## Final Outcome

The namespace rename itself succeeded and the dependent physical sources were regenerated. That path did not natively decompile the affected functions: it regenerated files at revision 11828 from existing durable function artifacts, and no `decompile_function` tasks were queued at that revision. More fundamentally, function-body generation has no namespace remapping for type tokens. The new path is used for rendered declarations and resolved direct calls, while native body casts retain the imported type namespace. This explains the screenshot and the apparent mismatch.

The next implementation needs to make existing function-body type tokens respond to the sparse namespace mapping during source regeneration, and decide whether the type-provider mapping should also affect future native output. No fix was implemented in this investigation. The source-refresh run was marked partial, even though the six observed regenerated files completed; the affected file list shows no error, but the coordinator's partial status remains a separate coverage detail to inspect if needed.

