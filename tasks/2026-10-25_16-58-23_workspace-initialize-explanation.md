# Task Statement

Explain what the `workspace/initialize` RPC does and whether it runs each time a project is opened or only when a project is created. Trace the backend behavior and frontend call sites, then answer clearly in Russian.

# Execution Timeline

- 2026-10-25 16:58:23 UTC — Started repository investigation; searched backend RPC dispatch, service implementation, API docs, and task history for `workspace/initialize`.
- 2026-10-25 16:58–16:59 UTC — Traced the VS Code `reconcileWorkspace` caller, its startup and workspace-folder triggers, and the separate project-create/migration store actions. Confirmed backend initialization behavior from `ProjectRpcService`.
- 2026-10-25 16:59:15 UTC — Completed source review and finalized the explanation; no product code was changed.

# Implementation Details

- Backend [project.cppm](../runtime/rpc/service/project.cppm#L142) validates the optional descriptor, opens the described project only when no project is already open, then invokes the source-tree callback and returns its generated tree/progress result. If a project is already open, the RPC reuses it.
- Frontend [extension.ts](../../re-vscode/extension/src/extension.ts#L2343) calls this RPC while reconciling the current workspace. Reconciliation runs after backend startup at [line 2425](../../re-vscode/extension/src/extension.ts#L2425) and when workspace folders change at [line 2398](../../re-vscode/extension/src/extension.ts#L2398).
- Project creation is a separate path: [store.ts](../../re-vscode/webview/src/state/store.ts#L735) calls `project/create` followed by `workspace/load`; migration calls `project/migrate` and then `workspace/load`. The RPC reference is in [API.md](../runtime/rpc/API.md#L107).

# Problems and Resolutions

- Two exploratory commands initially mixed paths from the backend and frontend checkouts, producing path-not-found errors (about 0.5–0.6 seconds each). Re-ran the searches from the correct checkout roots and obtained the needed call sites; no investigation remained blocked.

# Validation

- Read-only source review only; no build or tests were needed for this explanatory question.
- `rg -n "workspace/initialize|workspace.initialize|workspace_initialize|initialize.*workspace" .` from `C:\RE\re` — completed in about 1.2 seconds; located dispatch, service, API reference, and test/history references.
- `Get-Content ... project.cppm/API.md` plus `rg` over the frontend — completed in about 0.9 seconds; confirmed the backend semantics and identified the extension call site.
- `rg -n ...` over the frontend from `C:\RE\re-vscode` — completed in about 0.5 seconds; an initial mixed-checkout search also emitted two expected path errors for backend-only files.
- `Get-Content ... extension.ts` from the backend checkout — failed in about 0.6 seconds because the frontend file is in the sibling checkout; corrected by reading from `C:\RE\re-vscode`.
- Final targeted line-number searches in both checkouts — completed in about 0.5 seconds and confirmed the source references used above.

# Performance and Process Reflection

- Total wall-clock duration: approximately 52 seconds (16:58:23–16:59:15 UTC).
- Investigation and source reading took about 50 seconds; report editing took about 2 seconds. No build/test time or waiting time.
- Each validation command was run once. Only focused text searches and source excerpts were used, which were sufficient for this read-only question.
- About 1.1 seconds were spent on two incorrect-checkout path attempts. Starting with the paired checkout path map or keeping backend/frontend searches separate would avoid that retry.
- No agents, worktrees, conflicts, or duplicated implementation work.

# Final Outcome

- Explained that `workspace/initialize` is a workspace-open/reconciliation and generated-source-tree initialization RPC, not a project-creation-only RPC. The extension calls it on backend startup when a project marker is present and on workspace-folder changes. Project creation and migration use their own RPCs; initialization can subsequently run when that workspace is opened/reconciled.
- No remaining work or code changes.
