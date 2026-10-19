# Remove the Function Metadata Decompilation Fallback

## Task Statement

Remove the synchronous decompilation fallback used to obtain a missing function signature. When no signature is already known, report a zero-parameter `void()` signature. After the change, relaunch the integrated real-ready extension session with `pnpm run dev:extension:real:ready` from the matching frontend worktree.

## Execution Timeline

- 2026-10-19 18:12:31 UTC — Created this report in the `storage-scaling` backend worktree. The preceding latency-investigation report was already untracked and was preserved.
- 18:12–18:16 UTC — Inspected all `effective_function_signature` callers and the frontend metadata contract. Confirmed the signature helper was the synchronous decompile fallback, and the real-ready script targets the paired `storage-scaling/re-vscode` checkout.
- 18:14–18:16 UTC — Removed decompilation from signature lookup, added an ephemeral `void()` metadata prototype for unknown signatures, and added bounded signature-status telemetry. Renamed the shared callback to `known_function_signature` so trace snapshot code also does not decompile to fill missing ABI data.
- 18:16 UTC — Ran `scripts/setup_multi_workspace.bat`; it created the missing paired workspace file without cloning or replacing either checkout. The paired frontend checkout is `../re-vscode` relative to this worktree.
- 18:17–18:21 UTC — Ran `pnpm run dev:extension:real:ready` from `../re-vscode`. Frontend compilation succeeded, the existing backend `build` directory was reused for the RPC build, packaging completed, and the script started the real backend plus a ready-mode Extension Development Host. The full command wall time is estimated at about four minutes from the tool session intervals; extension packaging reported 43 seconds for package installation.
- 18:21 UTC — Re-ran `git diff --check` in both worktrees and confirmed there are no remaining `effective_function_signature` references under `runtime/rpc`.

## Implementation Details

The shared signature resolver now returns only signatures already present in the canonical function snapshot. [BackendService::function_metadata](../runtime/rpc/backend_service.cppm) emits `void function_name()` and a temporary zero-parameter prototype when that lookup is empty; it does not persist the placeholder or claim a prototype fingerprint. The metadata operation has a bounded `rpc.function.metadata` span with known/default-void outcome attributes.

The trace-test snapshot context now uses the known-signature callback and fails quickly when a target has no analyzed prototype. The paired frontend contract comment documents the default void prototype. The signature parser remains available for generated-source workflows that explicitly recover source artifacts.

## Problems and Resolutions

The paired `.code-workspace` file was missing, so the ready-mode launcher could not use the initialized multi-repository workspace metadata. Running the repository's `scripts/setup_multi_workspace.bat` created it without changing either checkout's source. The real-ready build then completed normally. The frontend bundler emitted its existing large-chunk warning, and npm/Node emitted environment warnings about `msvs_version` and disabled TLS verification; none prevented compilation, packaging, or launch.

## Validation

`git diff --check` passed in both worktrees. `rg "effective_function_signature" runtime/rpc` returned no matches. `pnpm run dev:extension:real:ready` completed with exit code 0: frontend build passed, backend RPC build completed successfully in `RelWithDebInfo`, extension packaging completed, and the real backend and ready-mode Extension Development Host started. The launcher reported the target workspace as the storage-scaling frontend checkout. No test suite was run; the user asked for the change and relaunch, not tests. The frontend build reported a non-fatal JS chunk-size warning. npm's `msvs_version` warning and Node's TLS verification warning were environmental and non-fatal.

## Performance and Process Reflection

Task wall time was 9 minutes 9 seconds (18:12:31–18:21:40 UTC). Investigation and implementation took about four minutes (18:12–18:16, estimated from the milestone timestamps); workspace setup took under one minute. The single requested real-ready command took about four minutes, estimated from the tool session intervals; its package-install step reported 43 seconds. Frontend compilation was a few seconds; the backend RPC build performed an incremental 372-target Ninja graph and took most of the launch wait. The command was started once and resumed through four bounded 30-second-or-less session reads because the tool returned a live session while compiling; no tests or separate build commands were run. The existing `build` directory was reused. For a similar change, the main time saver would be having the paired workspace file initialized before launch; no code retry or duplicated work occurred.

## Final Outcome

The synchronous decompilation fallback is removed from function metadata and trace-test signature lookup. Unknown metadata signatures now use an ephemeral zero-parameter `void()` prototype. The frontend contract documents this behavior. The requested `dev:extension:real:ready` launch succeeded and left the ready-mode Extension Development Host available. No tests were run. Remaining limitation: `void()` is intentionally a display/default metadata assumption when no ABI is known; it is not stored as canonical function state and has not been separately runtime-RPC tested in this task.
