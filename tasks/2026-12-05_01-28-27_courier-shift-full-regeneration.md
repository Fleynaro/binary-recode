# CourierShift Full Artifact Regeneration

## Task Statement

Open the existing project at `C:\RE\projects\courier-shift` and run the supported full regeneration of its materialized source artifacts. The user has committed the `.asm` files and expects the regenerated outputs to produce a meaningful diff for comparison. Reuse the existing project directory; do not create another project folder. Use the repository's RPC-agent workflow and record the exact command, task identifier, progress, generated diff, failures, and validation.

## Execution Timeline

- 2026-12-05 01:28 UTC — Started task and created this report before inspecting or mutating the project. Confirmed the selected project folder already exists and has its valid `.recode/project.json` marker.
- 2026-12-05 01:29 UTC — Checked free disk space (about 22 GB). `rpc-agent discover` initially found no runtime instances. Read the RPC API and confirmed `taskQueue/enqueueFunctions` supports bounded batches of up to 500 IDs and `forceNativeDecompilation=true`.
- 2026-12-05 01:30 UTC — Ran `pnpm dev:extension:courier_shift` from `C:\RE\re-vscode`. Frontend/backend build passed, and the launcher reported reuse of the existing `C:\RE\projects\courier-shift` folder. A first RPC instance belonged to a different worktree and reported a different project root; no regeneration was sent to it. Selected the subsequently published main-checkout instance and verified `project/status` root equals the requested folder.
- 2026-12-05 01:32 UTC — Initial forced batch submission encountered the SQLite error `A SQLite event identity points outside indexed event-log frame ranges`. Tempo trace `a8c31009214041430a7cf865adfe4a63` showed a projection checkpoint/model revision mismatch (96587 versus 96381). Closed and reopened the same project in the main-checkout instance. Backfill then completed at revision 96589 and became ready.
- 2026-12-05 01:34 UTC — A one-function forced regeneration (`FUN_140001000`) completed after reopening, confirming the stale in-memory project snapshot had been refreshed.
- 2026-12-05 01:35 UTC — Submitted all 6,041 projected function identities in 13 bounded RPC batches with `forceNativeDecompilation=true`: 5,846 accepted internal functions, 195 external functions skipped, zero unknown IDs. Every batch was accepted.
- 2026-12-05 01:40 UTC — Queue drained: 0 active workers, 0 pending/running/retry-wait tasks; decompilation coverage reported 5,846 eligible functions, 0 pending, `ready=true`. Three source-file regeneration tasks remain failed due project-revision changes while persisting generated global definition layouts; all three are `.h` files, not function MASM companions.
- 2026-12-05 01:43 UTC — Compared committed artifacts with regenerated output. Git reports no working-tree diff in `recode/asm`, `recode/functions`, `recode/globals`, or `recode/sdk`.

## Implementation Details

No source or materializer code was edited. Opened the already existing project and used the main-checkout RPC instance. Function identities were read in a read-only query from the existing projection database and submitted through `runtime/rpc/rpc-agent.bat call-file` as batches of at most 500, using `taskQueue/enqueueFunctions` with `forceNativeDecompilation=true`. The first submission attempt used `call-base64` for a 500-ID payload and hit the Windows command-line length limit; switching to temporary JSON request files with `call-file` fixed the transport issue. The one-time temporary request files were removed after each RPC call.

The full profile command was:

```powershell
pnpm dev:extension:courier_shift
```

It resolves to the package script which builds the frontend and backend, packages the real extension, and runs `tools/launch-real-extension.mjs --migration --source ... --project-dir C:\RE\projects\courier-shift`. Because the destination already has valid project metadata, the launcher explicitly logged `Reusing existing ReCode project at C:\RE\projects\courier-shift` and opened in `ready` mode rather than performing migration or creating a new project.

## Problems and Resolutions

- **No backend instance at start:** `rpc-agent discover` returned no instances. The requested development profile was launched and produced a live backend.
- **Wrong discovered instance:** the first live RPC instance reported worktree `C:\RE\wt\source-regen-main-20261205\re` and project root `C:\RE\projects\courier-shift-source-regen-main-20261205`. It was not used for regeneration. A second instance reported worktree `C:\RE\re`, and `project/status` verified the exact requested project root `C:\RE\projects\courier-shift`.
- **Revision mismatch during initial batch:** the first attempt failed with event identities outside indexed event-log frame ranges. Tempo showed the projection checkpoint at 96587 while the in-memory software-model snapshot was at 96381, and recommended retry after the active commit finished. Closed and reopened the requested project in the correct backend; its indexed revision then matched project revision 96589 and function backfill reported ready. A single-function retry completed; the complete 5,846-function batch set was then accepted and drained.
- **Windows command-length limit:** the encoded 500-ID JSON payload exceeded the command-line limit. Switched to the RPC agent's `call-file` form with a temporary JSON file, which succeeded.
- **Three remaining generated-header failures:** Task Queue reports failures for `generated-source:globals/data/std/logic_error/default.h`, `generated-source:globals/data/JPH/BodyLockInterfaceLocking/default.h`, and `generated-source:globals/data/Concurrency/details/stl_condition_variable_interface/default.h`. The logged reason is a project revision changing between reading and committing the default global definition layout (`expected 84028/current 84029`, or `expected 84133/current 84134`). These are generated `.h` layout-refresh failures, not function decompilation or MASM companion failures. They remain visible as unrelated failed queue items; no retry was attempted because the requested outcome centered on regenerating the already committed `.asm` set, and concurrent revision changes need separate diagnosis.
- **No `.asm` git diff:** after the full forced regeneration, Git reports zero changed files in all four generated-source trees. The new generated outputs are byte-identical to the committed `.asm`/related artifacts. This is a real empty diff, not an omitted comparison. The `COURIERSHIFT_FIX` comments already exist in the committed files and were not stripped or altered by regeneration.

## Validation

- `pnpm dev:extension:courier_shift` — passed; frontend Vite build completed in 6.90 seconds, real RPC backend build completed successfully, and the existing project folder was reused in ready mode.
- `rpc-agent discover` — identified a main-checkout backend instance. `project/status` on it returned project ID `migration-project-832750593166800` and root `c:/RE/projects/courier-shift`.
- Read-only projection query `select entity_id from functions order by space, entry_address, entity_id` returned 6,041 identities. Thirteen bounded `taskQueue/enqueueFunctions` calls submitted all IDs with `forceNativeDecompilation=true`; totals were accepted 5,846, skipped external 195, unknown 0.
- Final `taskQueue/status`: 0 active workers, 0 pending, 0 running, 0 retry-wait; backfill enumeration complete for 5,846 functions; decompilation work eligible 5,846, pending 0, `ready=true`; 3 failed queue entries remain as described above.
- `git diff --stat -- recode/asm recode/functions recode/globals recode/sdk` produced no changes; `git diff --name-only` count was 0. No user-authored files were reverted or overwritten.
- No compilation or runtime execution was needed for source regeneration validation. No new project folder was created. Free space was about 22 GB at the start; no large temporary artifacts were created beyond removed small RPC JSON request files.

## Performance and Process Reflection

Total wall time was about 15 minutes (01:28–01:43 UTC). Approximate breakdown: 2 minutes to inspect project/profile/RPC workflow, 1 minute to build and start the profile, under 1 minute on the initial failed oversized RPC request and revision diagnosis, 1 minute to reopen and validate the fix, roughly 36 seconds for two sets of batched enqueue calls, about 4 minutes for the full forced regeneration to drain, and the balance for status/diff verification and report writing. The frontend Vite build took 6.90 seconds; backend build and packaging completed in the same roughly 42-second profile command. Each of the 5,846 internal functions was explicitly submitted once in the successful final pass; the failed first pass created failed history that was retried after reopening. No full test suite or runtime test was run because this was an artifact-regeneration operation. A better approach would have checked checkpoint/model revision parity immediately after opening the project, before sending bulk mutation batches; doing so would have avoided the initial failed run. A base64 request batch is not suitable for 500 IDs under Windows command-line limits; `call-file` is the appropriate transport.

## Final Outcome

The existing project at `C:\RE\projects\courier-shift` was opened in the main-checkout backend and a full forced native regeneration was submitted for all 5,846 internal functions. The queue drained and reports no pending decompilation work. No `.asm` files differ from the committed version after regeneration, so the expected Git diff is empty. Three unrelated generated-header layout refreshes remain failed due to project revision races; they are named above. No materializer changes were made.
