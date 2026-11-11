# Execution Report: Global Variable Qualified Name

## Task Statement

In a separate worktree, fix global-variable naming so Global Search shows the canonical name used by generated source and the listing. The user reports two cases:

- In the `dev:extension:real:ready` profile, a variable such as `engine::Entity::vftable` remains under the old `engine` prefix in Global Search after the `engine` namespace was renamed to `e`. The first screenshot shows Global Search results with `engine::*::vftable`, while `globals/default.h` shows `namespace e { namespace Entity { ... vftable ... } }`.
- In the `dev:extension:real:migration` profile, Global Search shows `engine::Ped::vftable`, but the listing and generated `globals/default.h` show `__7Ped_engine_6B` at the selected address.

Trace the source of both discrepancies and correct Global Search so namespace changes are reflected and an address-backed global displays the same preferred symbol name as generated source. The user specifically asks where the prefix comes from and says it should not appear for the migration case when it is only an alias/prefix.

## Execution Timeline

- 2026-11-10 21:02:02 UTC: Began the task and created this report.
- Approximately 21:02-21:05 UTC: Verified the backend/frontend checkout paths and disk space, checked the shared multi-repository workspace, and created the paired worktree with scripts/create_agent_worktree.bat global-variable-name-fix (4.7 seconds).
- Approximately 21:05-21:14 UTC: Traced Global Search from the frontend RPC boundary through search/global and the SQLite symbol page, and compared its alias selection with generated-global source selection.
- Approximately 21:14-21:16 UTC: Implemented preferred global-name selection and Webview refresh notifications for local namespace and symbol renames.
- Approximately 21:16-21:20 UTC: Installed the existing frontend dependencies from cache and ran frontend checks. The first rpc_compile build session stopped returning a usable process ID before its completion could be confirmed.
- Approximately 21:20-21:22 UTC: Re-ran the focused native RPC compile; it completed successfully in approximately 112.6 seconds.
- Approximately 21:22-21:26 UTC: Ran dev:extension:real:ready. Frontend and backend builds completed and the Extension Development Host started successfully; total command duration was approximately 201.5 seconds.
- Approximately 21:30-21:45 UTC: Reviewed the final diff, removed unrelated formatter changes, rebuilt the final native RPC target, and rechecked TypeScript and formatting status.
- 2026-11-10 21:45:22 UTC: Completed the final diff review and updated this report. Times other than the exact start/end and command durations are approximate.

## Implementation Details

- [runtime/rpc/service/search.cppm](../runtime/rpc/service/search.cppm): For the bounded symbol-search page, Global Search gathers unique global addresses and performs one set-oriented symbols_of_kind_in_address_ranges lookup. It selects the preferred alias using the same data-type, primary-symbol, source-priority, and stable-ID precedence as generated source. It resolves the selected symbol's namespace by stable NamespaceId, retains the matched alias ID and timestamp for cursor stability, and displays the preferred symbol's comment.
- The extra lookup handles at most 30 addresses per page (the first page defaults to 5). SQLite uses the existing symbols_by_kind_address composite index. The query returns at most 16,384 aliases and reports an error if that existing per-request cap is exceeded; memory and work are bounded by the requested page and aliases at those addresses, not by unrelated project functions, instructions, or references.
- [extension/src/extension.ts](../../re-vscode/extension/src/extension.ts) and [extension/src/writeOperationNotifications.ts](../../re-vscode/extension/src/writeOperationNotifications.ts): Local source/renameNamespace and source/renameSymbol mutations now opt in to Webview write-completion notifications. Global Search already reruns its query on that notification, so namespace edits replace stale result names.
- Root cause for the migration discrepancy: backend search matched symbol aliases, then address-deduplicated by event recency. Generated source uses a different canonical-alias ordering, which allowed search to label an address engine::Ped::vftable while source emitted __7Ped_engine_6B.
- Root cause for the ready discrepancy: local source renames did not request a Webview refresh. A fresh backend lookup resolves the current namespace path, but the prior result page stayed visible because the UI received no completion notification.
- No schema or persisted-project format changes were made.

## Problems and Resolutions

- PowerShell resolved fc to the Format-Custom alias, so the first workspace comparison failed. Re-ran the comparison through cmd /c fc. The existing shared workspace differed from its template; setup retained the existing workspace, and paired-worktree creation succeeded.
- Some early path lookups used the wrong repository root or assumed the frontend had a src root. Corrected the paths to the explicit paired worktree locations; these failed reads did not modify source data.
- The first rpc_compile session became unavailable before the runner returned a final status. Re-ran the focused compile and later compiled the final diff; both retry builds succeeded.
- The first whole-file Prettier write changed unrelated lines in extension.ts. Restored those unrelated changes and kept only the rename notification edit. A file-wide Prettier check still reports formatting differences; running the same check against the untouched HEAD version confirmed that the baseline file already fails.
- The first attempt to check the Prettier baseline used PowerShell Set-Content with NoNewline, which flattened the temporary source into one line and made that diagnostic invalid. Removed the temporary file, repeated the comparison with Out-File, confirmed the baseline formatting failure, and removed the temporary comparison files.
- The Extension Development Host launched with non-blocking Vite large-chunk and Node deprecation/TLS warnings. The selected ready profile completed successfully.

## Validation

- Passed: pnpm install --frozen-lockfile in the frontend worktree; 28.8 seconds, 1,513 packages reused from cache, no downloads.
- Passed: pnpm build:contracts and an initial pnpm --filter recode-vscode typecheck run; approximately 6.0 seconds combined.
- Passed: final pnpm --filter recode-vscode typecheck; 2.8 seconds.
- Passed: build.bat rpc_compile in the final backend worktree; the focused native RPC library compiled and linked successfully in approximately 62.2 seconds. A prior retry of the same target also passed in approximately 112.6 seconds.
- Passed: pnpm run dev:extension:real:ready in the frontend worktree; approximately 201.5 seconds. It built the frontend and real backend, prepared the ready fixture, and started the VS Code Extension Development Host.
- Passed: git diff --check in both backend and frontend worktrees.
- Prettier status: pnpm exec prettier --check extension/src/extension.ts extension/src/writeOperationNotifications.ts exited 1 in 1.3 seconds because extension.ts has existing formatting differences. The same check against the untouched HEAD version also fails. The task-specific request block matches the formatter's output; unrelated formatting changes were discarded.
- No unit, integration, or performance tests were added or run. The user asked for a fix, not test execution. The new search work is structurally bounded and uses the forced symbols_by_kind_address index, but latency was not benchmarked against representative small and large projects.

## Performance and Process Reflection

- Total wall-clock duration: 43 minutes 20 seconds, from 2026-11-10 21:02:02 UTC to 21:45:22 UTC.
- Investigation took approximately 9 minutes. Initial implementation took approximately 2 minutes; later source cleanup, final review, and report maintenance took approximately 18 minutes combined. Exact editing and investigation timers were not kept.
- Native compilation and waits accounted for approximately 9 minutes: the first rpc_compile attempt ran for roughly 3 minutes before its session could no longer be recovered; a successful rpc_compile retry took 112.6 seconds; the integrated ready profile took 201.5 seconds; the final rpc_compile took 62.2 seconds. The ready profile built 352 Ninja steps; the final compile rebuilt 188 steps after the source cleanup.
- Dependency install took 28.8 seconds. The first contracts/typecheck sequence took approximately 6 seconds combined, and final TypeScript typecheck took 2.8 seconds. The whole-file Prettier check took 1.3 seconds and failed on pre-existing baseline formatting; the corrected baseline comparison took 1.1 seconds.
- The changed search request adds one set-oriented indexed query for at most 30 exact address ranges, with a 16,384 alias cap. The SQL explicitly selects symbols_by_kind_address; it does not add a per-result query or scan unrelated project entities. No EXPLAIN run or latency/RAM benchmark was performed, so the under-1-second average and 3-second hard response targets remain unmeasured for representative large binaries.
- Free space on C: was about 17.5 GB before the build and 13.4 GB afterward; the build tree was retained for the launched development profile, and temporary comparison files were removed. No agents, parallel worktrees, merge conflicts, or rebases occurred. The required paired worktree was the only task worktree.
- The main process inefficiencies were PowerShell alias/path mistakes, losing the first build session, and running a whole-file formatter that touched unrelated lines. Starting with absolute paths, a durable synchronous build log, and formatter checks before write would shorten a similar task.

## Final Outcome

- Global Search now displays the preferred address-backed global alias used by generated source/listing and resolves its current namespace after a rename. Local namespace and symbol rename operations trigger a Webview refresh.
- The change is in paired worktree C:\RE\wt\global-variable-name-fix, on backend branch re/global-variable-name-fix and frontend branch re-vscode/global-variable-name-fix.
- Native compilation, TypeScript checks, diff checks, and the ready-profile launch succeeded. Tests and representative RPC latency benchmarks remain unrun; the existing 16,384-alias request cap can return an explicit error if one address page exceeds it.
