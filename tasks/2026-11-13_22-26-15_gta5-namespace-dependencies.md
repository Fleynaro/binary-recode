# Investigate GTA5 Namespace Dependencies

## Task Statement

In the currently running `dev:extension:gta5` profile, the Entity Dependents view returns no dependent source files for the namespace `GASMouseProto`, even though the opened generated header visibly declares that namespace. Investigate the cause, including the frontend behavior, and use `rpc-agent.bat` to inspect the live profile if useful. Identify what is wrong and, if the cause is fixable in this task, implement and validate the correction.

## Execution Timeline

- 2026-11-13 22:26 UTC: Started by recording the task and locating dependency UI/backend/RPC entry points.
- 2026-11-13 22:27 UTC: `rpc-agent.bat discover` found one live backend in `C:\RE\re` (instance `op_9f6f40ee853fbd53427ed96fb4670c8a`, PID 38004). Queried `source/dependents` and `function/dependents` for the exact namespace name.
- 2026-11-13 22:28 UTC: Queried `source/file/get` for the visible header path. Confirmed `globals/default_0012.h` is the registered file (`global-shard.default_0012`) and owns 1,000 global declaration members. Compared live responses with frontend handling, materialization edge extraction, API semantics, and focused tests.
- 2026-11-13 22:29 UTC: Removed temporary RPC parameter files and completed this investigation report. No code or live project state was changed.

## Implementation Details

Investigation only; no source implementation was changed. The frontend sends `source/dependents` and `function/dependents` in parallel with `{ entityKind: "namespaceId", entityName: "GASMouseProto", limit: 100 }`. The backend resolves the name successfully to stable namespace ID `namespace-112185-23312`. Its source response is empty, with `pendingSourceFiles: 0` and `incompleteSourceFiles: 0`; its function response has `coverage: "unknown"`, `complete: false`, and no functions. Thus the empty UI is reflecting the live backend response; this is not a stale result or failed name resolution in the form.

The open file resolves through `source/file/get` to `globals/default_0012.h`, file ID `global-shard.default_0012`, with 1,000 global declaration members. The source materializer already extracts namespace reverse edges from each bounded global input in [materialization_service.cppm](../services/source_materialization/src/materialization_service.cppm#L1646). Tests cover that generated files index namespaces used by declarations and that the SQLite reverse lookup returns a physical file for a namespace edge in [materialization_service_tests.cppm](../services/source_materialization/tests/materialization_service_tests.cppm#L921) and [decompilation_index_runtime_tests.cppm](../runtime/tests/decompilation_index_runtime_tests.cppm#L786).

The most consistent diagnosis is stale persisted source-dependency snapshots in this existing GTA5 project: the file exists and is published, but its persisted reverse-edge set predates (or otherwise missed) namespace edges. Publication replaces a file's edge snapshot, but ordinary lookup does not reconstruct it from source text. A global `incompleteSourceFiles` value of zero only says there are no files currently marked pending/incomplete by publication status; it does not establish that older snapshots contain every edge required by today's extractor. This is consistent with the documented development-data behavior: source snapshots created before a dependency change do not receive new edges until normal regeneration, and no compatibility backfill is provided. The frontend displays the backend list as-is and only warns when the global pending/incomplete counts are positive; see [DependentFunctionsViewer.tsx](../../re-vscode/webview/src/components/DependentFunctionsViewer.tsx#L155) and [DependentFunctionsViewer.tsx](../../re-vscode/webview/src/components/DependentFunctionsViewer.tsx#L704). The RPC contract and existing tests define namespace-path resolution and source reverse-index lookup in [API.md](../runtime/rpc/API.md#L259) and [backend_service_project_tests.cppm](../runtime/rpc/tests/integration/backend_service_project_tests.cppm#L3048).

An additional live signal is that `function/dependents` reports `coverage: "unknown"`; its empty function list must not be interpreted as complete coverage. This is separate from the source-file reverse index and further indicates that the project has not completed/populated all dependency facts expected by the current implementation.

## Problems and Resolutions

- Initial PowerShell timestamp command used an unsupported `Get-Date -AsUTC` option; the UTC timestamp was obtained from the clock tool instead.
- Calling the batch wrapper with inline single-quoted JSON lost the quotes at the PowerShell/batch boundary (`Invalid JSON primitive: namespaceId`). Used `call-file` with temporary JSON inputs, then deleted them.
- One exploratory `source/file/get` response was very large (1,000 members; console output truncated). It still exposed the needed indexed path, identity, and ownership evidence; no need to retain or parse the full response.

## Validation

Read-only live RPC checks, using `runtime\rpc\rpc-agent.bat`:

- `runtime\rpc\rpc-agent.bat discover` — passed in about 0.9 s; found the running backend in `C:\RE\re`.
- `source/dependents` with namespace name `GASMouseProto` — passed in about 0.8 s; resolved to `namespace-112185-23312`, returned no `sourceFiles`, `pendingSourceFiles: 0`, and `incompleteSourceFiles: 0`.
- `function/dependents` with the same selector — passed in about 0.8 s; resolved to the same ID, returned no functions with `coverage: "unknown"` and `complete: false`.
- `source/file/get` with `relativePath: "globals/default_0012.h"` — passed in about 1.4 s; returned the indexed file identity/path and 1,000 global members, including the relevant namespace globals. Output was truncated by the command runner because of response size.
- Static source/test inspection confirmed that materialization records namespace IDs from global declaration inputs and that source reverse-index lookup returns those physical files when such edges have been published.
- No builds/tests were run because no code changed. No mutation RPCs were issued and the running GTA5 project was not modified.

## Performance and Process Reflection

Wall-clock duration was about 3 minutes (22:26–22:29 UTC). Investigation and live read-only calls took about 2 minutes; report/cleanup about 1 minute. The first timestamp command failed in under one second due to unsupported PowerShell syntax. The first inline JSON RPC command failed in under one second because batch argument parsing stripped quotes; the `call-file` retries succeeded. The `source/file/get` response was larger than useful for the investigation and was truncated by the runner. Four live calls were made, all reads; no builds or tests were run because this was an investigation-only task. No agents, worktree conflicts, or duplicate work occurred. Similar work can avoid the inline JSON retry by using `call-file` from the outset and can request only metadata when a file has a large membership list.

## Final Outcome

The frontend is sending the correct request and accurately reflects the live RPC response. The GTA5 project's persisted source dependency snapshot for `globals/default_0012.h` lacks the namespace reverse edge that current source materialization is designed to publish. Since the snapshot index is treated as authoritative and `incompleteSourceFiles` does not detect old-but-current snapshots missing newly required edges, the UI reports “No indexed dependent source files” without a coverage warning. The precise reason the current project's file snapshot missed the edge (it predates the namespace-edge extractor or was not republished after that extractor changed) cannot be distinguished from these read-only APIs alone; either way, the fix is to regenerate/republish affected generated source files so their dependency snapshots are recomputed, or recreate the development project. No project mutation was made. A product-level follow-up could expose per-file semantic dependency coverage/version so the UI does not present stale reverse-index emptiness as conclusive.
