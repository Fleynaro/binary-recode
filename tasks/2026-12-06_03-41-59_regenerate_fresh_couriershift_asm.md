# Regenerate Fresh CourierShift MASM Sources

## Task Statement

Regenerate every `.asm` file, and only `.asm` files, in the fresh CourierShift project to check whether materialization is stable. Compare the regenerated outputs with the committed versions. An empty diff means the generated files are stable.

## Execution Timeline

- 2026-12-06 03:41 local: Confirmed the target project is `C:\RE\projects\courier-shift-fresh-20261206`; the project contains 6,318 `.asm` and 136 `.inc` files. Identified the supported backend agent entry point as `runtime/rpc/rpc-agent.bat`.
- 2026-12-06 03:42 local: Discovered the main-checkout backend (`op_29551a3833dde0a23ae43b18c373bbc7`) and used `workspace/load` to confirm the open project root is the fresh project, with 6,041 functions and ready analysis state.
- 2026-12-06 03:45–03:49 local: Started `taskQueue/regenerateAllSources` with `{"masmOnly":true}`. Coordinator task 26455, run 29870, completed with result `all_masm_artifacts_complete` in 4 minutes 6 seconds.
- 2026-12-06 03:50 local: Compared the generated tree against Git. No `.asm` file changed; `.inc` also had no diff. Queue status had zero failed/pending/running/retry-wait tasks.

## Implementation Details

- The target is the fresh CourierShift project; do not modify the previously validated project.
- Used the backend's complete MASM-only source-regeneration coordinator. The RPC contract's MASM-only mode regenerates function MASM companions and PE-section MASM parts, including supporting `.inc` parts; it does not regenerate `.h` or `.cpp` files. The endpoint's `sourcePaths` option is limited to 128 selected function/section paths per request and is not a whole-project `.asm`-only selector.
- Preserve the committed `.asm` baseline so the post-regeneration diff is meaningful.

## Problems and Resolutions

- The RPC offers a full MASM-only mode, not a separate all-`.asm`-excluding-`.inc` mode. Used the supported full MASM mode and verified that `.inc` contents remained unchanged as well. No C++ headers or sources were regenerated.
- The coordinator spent its early phase in `retry_wait` with zero function completion progress while scanning/staging bounded source-layout pages. Tempo showed source-layout page spans and no `status=error` spans; the same durable run then completed successfully.

## Validation

- Initial inventory: 6,318 `.asm` and 136 `.inc` files. The target project has a Git baseline commit containing only `.asm` and `.inc` files.
- `runtime\\rpc\\rpc-agent.bat discover`: selected live main backend instance `op_29551a3833dde0a23ae43b18c373bbc7` (PID 68596, worktree `C:\\RE\\re`).
- `workspace/load {"functionLimit":0}` confirmed project ID `migration-project-989607835139800`, root `C:\\RE\\projects\\courier-shift-fresh-20261206`, `functionCount=6041`, `analysisStatus=ready`.
- `taskQueue/regenerateAllSources {"masmOnly":true}` returned task ID 26455; latest run 29870 completed as `all_masm_artifacts_complete`. Task history showed no failed MASM generation tasks; final decompilation queue counts showed 0 failed, 0 pending, 0 running, and 0 retry-wait.
- Tempo search for `{ span.recode.operation_id = "op_15db31f06cea1c09084d24b55397653e" && status = error }` returned no traces. The coordinator trace showed bounded `task_queue.decompile_all.source_layout_page` work.
- `git diff --name-only -- '*.asm'` returned 0 paths and `git diff --quiet -- '*.asm'` returned exit code 0. Overall tracked diff was empty; 6,318 `.asm` and 136 `.inc` files remain present.

## Performance and Process Reflection

- Start time: 2026-12-06 03:41 local.
- Initial discovery and file inventory took approximately 2 seconds. No build or tests are planned; validation is regeneration completion and a Git comparison.
- Total task duration through validation was approximately 9 minutes. Full regeneration took 4 minutes 6 seconds. Initial RPC discovery/validation took under 10 seconds; an FTS task-name query took about 40 seconds and was replaced with a bounded task-kind query. The first full status inspection showed a normal coordinator yield state; Tempo and later task history confirmed completion. No builds or tests were run because the requested acceptance check is source stability.

## Final Outcome

- Full supported MASM-only regeneration completed for the fresh project. Git reports an empty diff for all `.asm` files, so generated ASM output is stable against the committed baseline. The supporting `.inc` files also remained unchanged. The old validated project was not touched.
- Limitation: the current RPC API does not provide a whole-project filter that regenerates `.asm` while excluding `.inc`; the full MASM-only coordinator is the closest supported operation and does not regenerate `.h` or `.cpp`.
