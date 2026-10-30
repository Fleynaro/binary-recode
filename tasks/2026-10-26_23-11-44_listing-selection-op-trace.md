# Listing Selection Failure Fix

## Task Statement

Fix operation `op_a75b30ba-f63b-4de3-9f60-b377d4add71c`, which failed while the user selected an instruction in ReCode Listing, preventing the expected instruction data and selection/highlight from loading. Use the attached screenshot as context: it shows the Listing view with a red operation-error banner and repeated instruction rows. Preserve the existing listing behavior and bounded memory policy, validate with focused checks, and launch the integrated frontend after the fix. Do not run e2e tests.

## Execution Timeline

- 2026-10-26 23:11:44 UTC — Started the investigation and reviewed the prior operation/duplicate-row findings in [the listing investigation report](2026-10-26_22-40-00_listing-error-duplicate-investigation.md).
- 2026-10-26 23:12–23:17 UTC (estimated) — Correlated the failed request with the listing cache-admission path. The previous Grafana investigation recorded a `resource_unavailable` failure: a selected range needed about 31.4 MB, but retained listing scopes had consumed the available category budget.
- 2026-10-26 23:17–23:20 UTC (estimated) — Added a bounded transient cache admission class and routed `instructions/get` through it. Kept the process-wide resident cap fixed at 256 MiB.
- 2026-10-26 23:20–23:21 UTC — Ran the focused cache-budget tests; passed in 73.75 seconds.
- 2026-10-26 23:21–23:24 UTC — Ran `pnpm run dev:extension:real:ready` from the frontend checkout. Build and integrated Extension Development Host launch succeeded in 163.02 seconds.
- 2026-10-26 23:24–23:26 UTC — Discovered the live backend with `rpc-agent`; verified project status, loaded a one-function workspace page, and requested an instruction range. Confirmed startup TRACE configuration in Grafana structured metadata.
- 2026-10-26 23:26 UTC — `git diff --check` passed. Total elapsed time was approximately 14 minutes 53 seconds, based on the task start and final validation timestamps.

## Implementation Details

- [`runtime/storage/cache_budget.cppm](../runtime/storage/cache_budget.cppm) adds a 32 MiB bounded-transient reserve. Retained interactive cache growth leaves this reserve available; sequential scans continue to leave their existing 64 MiB reserve. The process-wide resident limit remains 256 MiB. Listing may use the full category limit only for a transient read while the global ledger still enforces the same process limit.
- [`runtime/storage/sqlite_listing_query.cppm](../runtime/storage/sqlite_listing_query.cppm) maps the transient query class into the shared cache ledger. These reads release their temporary scope rather than retaining it in the local interactive LRU.
- [`runtime/rpc/service/functions.cppm](../runtime/rpc/service/functions.cppm) uses `QueryAccessPattern::bounded_transient` for the bounded instruction range fetched by `instructions/get`. This lets instruction selection obtain its listing data even when retained scopes have used the normal interactive cache share.
- [`runtime/tests/cache_budget_tests.cppm](../runtime/tests/cache_budget_tests.cppm) tests both scan/interactive/transient coexistence and the guarantee that retained interactive allocations leave the transient reserve available. Tiny custom test budgets explicitly set the transient reserve to zero where appropriate.
- [`runtime/rpc/API.md](../runtime/rpc/API.md), [`core/contracts/project_query.cppm](../core/contracts/project_query.cppm), and [`runtime/storage/README.md](../runtime/storage/README.md) document the bounded request and cache policy.

## Problems and Resolutions

- The failed Listing request was rejected during shared cache admission: the selected instruction window needed roughly 31.4 MB while retained cache usage left insufficient capacity under the former Listing category cap. The frontend then had no instruction response to use for selection/highlighting. Routing this request through a reserved transient share resolves that specific admission failure without raising the total resident-memory limit.
- An initial `rpc-agent call` attempt to pass inline JSON for `workspace/load` was rejected by command-line quoting. Retried with `rpc-agent call-file`, which returned the expected project data.
- A Loki line filter for the word `dotenv` returned no rows because the setting source is structured metadata rather than log text. A bounded query of the backend startup stream showed `recode_telemetry_global_level_source=dotenv` and `recode_telemetry_component_levels_source=dotenv`.
- The attached screenshot also shows repeated rows. That duplicate-publication issue is covered by the earlier investigation/report and the existing staged changes; this fix addresses the failed instruction-range request that prevented selection from loading.

## Validation

- `.\build.bat runtime --test '--gtest_filter=RuntimeCacheBudget.*'` — passed; CTest reported 1/1 test executable successful, with no failures. Duration: 73.75 seconds. The narrow filter was used to validate the changed cache admission policy without running the full backend suite.
- `pnpm run dev:extension:real:ready` — succeeded; frontend TypeScript/bundle and backend build completed, and the VS Code Extension Development Host launched. Duration: 163.02 seconds.
- `runtime\rpc\rpc-agent.bat discover` — found the live backend for the launched ready-mode session.
- `project/status {}` — returned an open, ready project.
- `workspace/load` with `functionLimit: 1` — returned the integration fixture with 356 functions and the first function summary.
- `instructions/get` for `0x140001000–0x140001010` — succeeded and returned the four expected instructions (MOV, ADD, MOV, RET), including P-code. RPC operation ID: `op_db3b4f7db5fe4f59bfce4e98962f9369`; trace ID: `ee03194132a0a6bbead23a6620891ec7`.
- Grafana startup metadata confirmed TRACE level and component overrides were loaded from `.env`. The successful instruction request is also the live RPC verification of the repaired path.
- `git diff --check` — passed. Git printed only its existing LF-to-CRLF notice for `runtime/storage/README.md`.
- No e2e tests or full backend suite were run.

## Performance and Process Reflection

- Total wall-clock duration: approximately 14 minutes 53 seconds.
- Measured build/test wait: 73.75 seconds for the focused backend check and 163.02 seconds for frontend/backend build plus launch (about 3 minutes 57 seconds combined).
- Estimated remaining time: about 6 minutes investigating the cache failure and reviewing telemetry; about 2 minutes editing code/tests/docs; about 2 minutes live RPC/Grafana verification; the remainder for report/status review and command setup.
- Each focused test/build command was run once. No full suite was repeated. No e2e command was run, consistent with the task constraint.
- One malformed inline-JSON RPC invocation cost less than a second and was immediately replaced by `call-file`. Two narrow Loki line-filter queries returned no matching lines; inspecting the base stream exposed the configuration source in structured metadata.
- No agent delegation, worktree switching, or parallel-worktree conflict occurred. For similar cache-admission bugs, capturing the required scope bytes and remaining budget at the first RPC trace would shorten diagnosis.

## Final Outcome

The selected instruction window now uses a bounded transient cache reserve. The shared resident ceiling remains 256 MiB, and transient scope memory is released after the response. Focused cache tests passed, the integrated frontend launched, and the live RPC returned the selected function's instructions and P-code successfully. The frontend session is running. Visual click/highlight verification was not automated; e2e was intentionally not run. No commit was requested.
