# Fan-Out Coordinator Generalization Review

## Task Statement

Evaluate the proposal to generalize `dependency_fanout` and `decompile_all_functions` around common coordinator behavior. The user wants fan-out over potentially many functions to expose progress while sharing bounded discovery/admission logic with the all-functions coordinator. Also determine whether a fan-out task is recreated on each request or page under the current implementation, distinguishing stable task rows from execution runs. This is an architecture review; no runtime implementation change was requested.

## Execution Timeline

- 2026-11-02 17:55:15 UTC — Began review and created this report before inspecting the current fan-out and all-functions paths.
- 2026-11-02 17:55:15–17:55:57 UTC — Read fan-out identity, continuation, and mutation enqueue paths; compared them with the persistent all-functions coordinator.
- 2026-11-02 17:55:57 UTC — Completed the recommendation. No runtime files were changed.

## Implementation Details

- No runtime implementation changes. The fan-out task identity is derived from dependency entity kind, stable entity ID, and facet, so repeated requests for the same dependency key reuse a stable task row. Different keys have different stable rows.
- The handler currently admits reverse-dependency results in pages of 500 and enqueues the next cursor as a `dependency_fanout` request with the same stable key. It does not set `persistent=true` or call `yield_task`; the cursor changes the ordinary task payload, so each continuation advances the run under the same task row. A new request for the same key may also create a successor run when its revision/payload changes or `restart_existing_tasks` is true. An identical request can coalesce.
- Unlike `decompile_all_functions`, fan-out does not persist `progress_completed`/`progress_total` or wait for its function tasks. It completes each run after admitting that page; the final run completes after discovery/admission ends. The all-functions coordinator uses a persistent run, bounded pages (2,000), child completion checks, and durable progress.
- Generalizing the coordinator mechanics is sound. Share a bounded paged producer/coordinator helper, while keeping separate page sources, limits, input generations, and domain behavior. For fan-out, specify whether progress reports discovered/admitted functions or functions whose generated output is complete. A useful progress contract can track both. If completion is part of progress, retain a bounded in-flight/member set and do not advance only by cursor without preserving how to check children.
- Preserve mutation pre-append gates around the first admitted page. Remove parent IDs from shared function work inputs. With `parent_task_id=NULL`, parent progress must query the coordinator's own bounded membership/generation data; current parent-scoped `child_counts` will no longer work.
- Avoid computing a total by materializing every dependent function up front. Use an indexed count only if its cost is measured, or show discovered/completed counts and set a final total once enumeration ends. Keep each page and queued child set bounded and expose progress through the existing task status surface.

## Problems and Resolutions

- The first inspection command failed once because PowerShell parsed an incorrectly escaped `rg` regex as path arguments (about 0.5 seconds). Reissued it with PowerShell single-quoted regex; source inspection then succeeded. This was a command quoting issue, not a repository failure.
- The queue retains extensive pre-existing staged/modified files. They were left untouched.

## Validation

- Read-only source inspection; no build or tests run, intentionally, because this is a design question.
- `rg -n 'DependencyFanoutTask|dependency_fanout_deduplication_key|serialize_dependency_fanout_task|execute_dependency_fanout_task|start_decompile_all_functions|task_kind = .*dependency_fanout|task_kind = .*decompile_all_functions|page_limit|parent_task_id|enqueue_mutation_refresh' runtime\project\project_session.cppm runtime\task_queue\sqlite_task_queue.cppm runtime\tests\task_queue_runtime_tests.cppm` — confirmed stable per-key identity, page sizes, parent accounting, and call paths.
- `Get-Content 'runtime\project\project_session.cppm' | Select-Object -Skip 1298 -First 106` — inspected fan-out serialization and per-key identity.
- `Get-Content 'runtime\project\project_session.cppm' | Select-Object -Skip 4095 -First 108` — inspected one-page fan-out execution and continuation enqueue.
- `Get-Content 'runtime\project\project_session.cppm' | Select-Object -Skip 5865 -First 55` — inspected mutation fan-out admission.
- `Get-Content 'runtime\project\project_session.cppm' | Select-Object -Skip 3945 -First 135` — inspected the persistent all-functions coordinator and its progress/wait behavior.

## Performance and Process Reflection

- **Total wall-clock duration:** approximately 42 seconds, from 17:55:15 to 17:55:57 UTC.
- **Investigation and synthesis:** approximately 30 seconds; **report creation/final update:** approximately 10 seconds (estimates from the session timeline).
- **Shell/tool execution:** about 2 seconds for successful read-only commands plus one failed 0.5-second command; all included in wall time.
- **Build/test time:** 0; intentionally omitted for design review.
- **Waiting/retries/setup:** one corrected quoting retry; no external wait, agents, or worktree operations. Existing workspace edits were preserved.
- For a similar question, reading the fan-out identity and enqueue call before its handler immediately distinguishes a reused task row from cursor successor runs.

## Final Outcome

- Fan-out does not create a new stable task row for every request or page. It is keyed by dependency key and reuses that row; page continuations normally create new runs on that row because the cursor changes the payload and the task is not persistent. Repeated identical requests can coalesce, while changed revision/input or force-restart may create another run.
- Reusing the all-functions coordinator pattern is a good fit for progress. Share bounded coordinator mechanics, not necessarily one generic task identity: dependency key and global function scan have different sources and policies. Decide whether fan-out progress ends at admission or at child output completion, and track those counters durably.
- No implementation, build, test, or performance measurement was performed.
