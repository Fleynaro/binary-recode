# Agent Rules

## Project Direction

- This project is based on a port of Ghidra, but it is an independent implementation with its own architecture and feature priorities.
- The primary objective is binary lifting: reimplementing analyzed binaries as new, readable source code while preserving their behavior.
- Treat Ghidra compatibility as a foundation for analysis capabilities, not as the final scope. Do not optimize the project merely for patching, inspecting, or reproducing Ghidra behavior; build toward the larger end-to-end lifting and reimplementation goal.

## Performance and Resource Budgets

- Backend optimization must balance execution speed with RAM consumption. Do not trade an unbounded or unmeasured amount of RAM for speed by loading whole datasets, indexes, or intermediate results into memory.
- Evaluate scalability against a large-binary planning baseline of approximately 200,000 functions, 10 million instructions, and 500,000 references, as well as any other relevant project data. These figures are practical scale checks, not hard limits; estimate how data volume, peak memory, and runtime grow, and extrapolate the design to this scale before choosing an approach.
- Keep persistent and queryable analysis data in the SQLite projection. Design SQL for the actual access patterns: select only required columns and rows, avoid repeated per-item queries and unnecessary full scans, and add or adjust indexes that support measured query and ordering patterns without creating excessive write or disk overhead. Inspect query plans or benchmark representative workloads when query efficiency is uncertain.
- Project opening and initialization must not perform a project-wide walk of functions, instructions, references, or other large datasets, followed by costly sorting or materialization, to build a large transient RAM index. For example, do not traverse millions of instructions at open time to construct a sorted in-memory listing or address map, even if later lookups would be faster. Use persistent SQLite indexes for lookup and ordering, and maintain them as projected records change rather than reconstructing a large RAM index from every row on each open. Keep initialization limited to essential project metadata and explicitly bounded working sets; when broad derived work is unavoidable, make it incremental and keep it off the interactive open path where correctness permits.
- This is not a blanket prohibition on RAM indexes. Small or sparse in-memory indexes are acceptable when the source data examined, construction time, and retained memory are all bounded and documented. Do not hide a long project-wide scan behind a compact final index; consider both the work needed to build it and the memory it retains.
- Serve code listing and other large views on demand. Use an indexed SQLite query to locate the bounded chunk for the requested address or range, then fetch the symbols, function details, and other annotations needed for that chunk with joins or other bounded set-oriented queries. Do not load the full listing to answer a viewport request and do not issue an unbounded query or one query per displayed row. Keep chunk and prefetch sizes explicit and bounded.
- RAM use for bounded working sets and caches is allowed when it improves performance, including chunked instruction data. For every such cache or retained working set, define and document a concrete size or memory budget, its growth behavior, and an eviction or release policy so unused data does not accumulate. Consider peak concurrent work as well as the size of a single cached item.
- Disk space may be exchanged for speed or lower RAM use, for example through SQLite projection data or bounded on-disk intermediates, but keep the resulting storage growth reasonable and account for cleanup and lifecycle behavior.
- Before adopting an optimization, state the expected speed benefit and its RAM and disk costs at the large-binary baseline. Prefer measured results or defensible estimates over assumptions, and include focused validation for both performance and resource bounds when the change affects them.
- For changes to project opening, SQLite lookup paths, or large views, validate cold-open latency and peak memory at representative scale. Inspect `EXPLAIN QUERY PLAN` and measure the bounded chunk query when needed to confirm that SQLite uses the intended index and returns only the requested data.

## Fast Project Opening

- Opening an existing project must make it ready for normal use within 10 seconds, including required initialization. Treat 10 seconds as the maximum end-to-end open time, not an average or aspirational target; validate against representative large projects at the planning baseline of approximately 200,000 functions, 10 million instructions, and 500,000 references.
- Reuse the already prepared SQLite projection as the primary source for project data. Opening an existing project must not reread and reparse the raw binary, replay all project history, rebuild the projection, or bulk-hydrate all functions, instructions, references, and other entities into RAM when the SQLite data is already usable. Initial binary import and analysis are separate workflows and must not be hidden in the existing-project open path.
- Keep synchronous opening work to the essential metadata, database setup, and bounded data required for the project to become interactive. Use SQLite indexes and on-demand queries for other data; continue optional broad or expensive work incrementally after the project is ready. Small or sparse RAM structures remain acceptable when their construction and memory costs are bounded under the resource-budget rules above.
- Measure open time from the user's open request until the project can answer core requests and serve its initial bounded view. When changing the open path, record stage timings and validate the 10-second maximum; do not claim the project is ready while required initialization still blocks ordinary use.

## Fast, Incremental Backend RPC Operations

- Every user-facing RPC read/GET and mutation must be designed for low latency at any binary size: target an average server-side response below 1 second and enforce a hard maximum of 3 seconds per request, including database work, mutation work, and response construction. Treat these as requirements, not aspirations; if an operation cannot meet them, redesign it as a bounded or paginated request or return promptly with an asynchronous task identifier.
- Request-path work must depend on the requested or directly affected records, not on the total number of project entities. Explicitly do not traverse, sort, or materialize a project-wide set of functions, instructions, references, symbols, or artifacts in an RPC handler. Assume any such set may contain millions of entities; design indexed SQLite access with bounded result sizes so ordinary requests do not have a hidden O(N) walk.
- Keep GET/read requests selective and bounded: use SQLite indexes for the requested key, address, range, or ordering; select only needed columns and rows; and require pagination, cursors, range limits, or another bounded response contract for collections. Do not answer a small request by loading or sorting the complete dataset, and avoid one query per returned entity.
- Apply each mutation incrementally. Update only the changed SQLite projection rows, their necessary index entries, and directly affected cache entries. Do not scan or reprocess the whole binary, rebuild indexes globally, invalidate every cache, or regenerate every artifact in response to a local edit.
- Track dependencies of derived records and artifacts so a change such as a function parameter's data type invalidates or regenerates only outputs whose inputs actually changed. Preserve unchanged artifacts and state. Keep the transaction and synchronous invalidation scope limited to the changed records and their directly affected dependents.
- If required follow-on work would exceed the 3-second request limit, enqueue it through the existing task queue/background worker and return promptly with its operation/task identifier. Process legitimate broad work in bounded incremental batches with progress and recovery; do not use background execution to conceal an avoidable global rebuild after a local change.
- For every new or changed user-facing RPC read or mutation, document its expected cost in terms of requested/affected records and the indexes it uses. Validate average latency below 1 second and every response within 3 seconds using representative small and large binaries, including the large-binary planning baseline (approximately 200,000 functions, 10 million instructions, and 500,000 references). Inspect query plans and workload/latency evidence to confirm cost does not grow with unrelated project entities; explain and fix any violation rather than accepting it as unavoidable.

## Task Execution Reports

- Every agent must create and maintain an English Markdown execution report for every non-trivial task, including investigation-only, implementation, debugging, review, and documentation tasks.
- Small `chore` tasks do not require an execution report when they are limited to deleting obsolete files, making minor text or configuration adjustments, or applying similarly narrow maintenance changes with no substantive behavior or architecture impact. If the scope expands beyond such a small maintenance change, the normal reporting requirements apply.
- Create the report at the beginning of the task under `tasks/`. Use the UTC start timestamp followed by a filesystem-safe task slug as the filename: `tasks/YYYY-MM-DD_HH-mm-ss_<task-slug>.md`. Use the actual task start time, keep the timestamp unchanged, and choose a short descriptive slug. The timestamp must be precise enough to keep reports chronologically sortable when multiple tasks start on the same day.
- Create and maintain the report only in the current worktree. Do not duplicate it in the main checkout or any other worktree.
- Do not postpone report creation until the task is complete. Update the report throughout the work and make the final update before reporting completion. If the `tasks/` directory does not exist, create it as part of starting the report.
- The report's `Task Statement` must be written in clear English. When the user's original statement is not English, translate it and lightly edit or reorganize it for clarity and professional readability; do not translate mechanically or add assumptions. Preserve every requirement, constraint, acceptance criterion, and expected outcome. The original wording may be included as an additional quoted context section when useful, but it is not a substitute for the polished English statement.
- If the original task statement includes screenshots, inspect them and describe their relevant visible content in the report as text, including any task wording shown inside the images. Identify the source explicitly, for example: "The user attached a screenshot showing/stating ...". Do not rely on the screenshots alone as a record of the task.
- Every report must contain these sections:
  - `Task Statement`: the complete initial task, requirements, constraints, and expected outcome.
  - `Execution Timeline`: chronological milestones, decisions, commands, and meaningful implementation steps, with relative or absolute timestamps where useful.
  - `Implementation Details`: what changed or was investigated, why the approach was selected, and links to relevant repository files using relative Markdown references.
  - `Problems and Resolutions`: each encountered problem, its symptoms and root cause when known, the attempted approaches, and the resolution or remaining limitation.
  - `Validation`: builds, tests, scripts, static analysis, and manual checks, including exact commands, results, and links to relevant logs or reports when available.
  - `Performance and Process Reflection`: a factual self-review of development speed and workflow efficiency.
  - `Final Outcome`: completed requirements, intentionally omitted work, remaining risks, and follow-up work.
- The `Performance and Process Reflection` section is mandatory and must quantify, whenever applicable: total wall-clock duration; time spent editing, investigating, building, and waiting; each test/build duration; how many times each test or validation command was run; whether a full or focused check was used and why; time lost to retries, setup, environment, or tooling; parallel-agent/worktree conflicts, rebases, blocked files, or duplicated work; and concrete changes that would make a similar task faster.
- Optimize for fast feedback. Prefer the narrowest relevant build, test, or static-analysis command during iteration, avoid rerunning long full-project checks after every small edit, and reserve broader validation for appropriate milestones or the final verification. The report must explicitly explain any expensive command run repeatedly or any validation intentionally skipped.
- Record failed commands and their durations rather than hiding them. Distinguish code failures from environmental, dependency, infrastructure, and parallel-worktree issues. If timing cannot be measured exactly, mark it as an estimate and state how it was obtained.
- Keep reports factual and concise enough to remain useful for future process optimization. Never include secrets, credentials, or machine-specific values that should not be committed.

## Command Timeouts

- Run potentially long commands synchronously with a finite timeout whenever the command runner supports it. This applies to builds, tests, package operations, scripts, and commands that wait on external services; choose a timeout that allows normal completion while bounding how long the agent waits.
- Do not use asynchronous execution followed by repeated status checks, log polling, or sleeps as the routine way to run commands. Repeated polling consumes tokens and adds unnecessary steps, especially for tests; synchronous execution with a timeout is the default.
- If the command runner cannot apply a timeout, or applying one would require substantial or fragile setup, run the command directly and accept the risk that it may hang. Do not introduce asynchronous polling merely to avoid that risk.
- Use asynchronous execution only when synchronous execution is unavailable for a concrete reason and the task genuinely requires continuing while the command runs. If used, keep status checks to the minimum needed and avoid recurring polling loops.

## C++ Project Documentation

- The C++ project developed alongside Ghidra is a separate project, even though it resides in the same repository. Document it in its own directories, not in `/docs`.
- Whenever a new C++ module is created, meaning a new directory or subdirectory, create an English `README.md` in that directory.
- Each C++ module `README.md` must comprehensively describe the module and include relative references to its source files, parent and child directories, configuration, dependencies, build scripts, and tests. Documentation must provide in-place navigation through the module hierarchy.
- Whenever a Ghidra Java feature is ported to `NEW`, create an English `GHIDRA_PORT.md` in the corresponding C++ feature/module directory alongside `README.md`. This file is mandatory porting evidence and must provide a detailed account of the port: the original Ghidra sources and behavior studied, functionality transferred, functionality not transferred, and the specific reasons for every omission or deviation. It must also document port-specific design decisions, compatibility mappings, preserved invariants, known limitations, potential limitations and risks, temporary migration dependencies, unsupported cases, behavioral differences, and any follow-up work required. Do not describe an incomplete port as equivalent to the original; clearly mark each area as complete, partial, intentionally different, or pending, and update `GHIDRA_PORT.md` whenever the implementation, tests, dependencies, or port status changes.
- `GHIDRA_PORT.md` must contain relative references to the relevant original Ghidra Java/C sources, corresponding C++ source files, tests, build configuration, and related documentation. Keep the document in the same module hierarchy as the code it describes; do not place port-specific C++ documentation in `/docs`.
- Keep every C++ module `README.md` synchronized with its code. Update related documentation whenever the module's structure, behavior, interfaces, configuration, workflow, or dependencies change.

## Environment Variables

The project uses environment variables. Keep this table up to date.

| Variable | Purpose |
|---|---|
| `CMAKE_BUILD_PARALLEL_LEVEL` | Optional limit on concurrent build jobs passed to `cmake --build` by `build.bat`; when unset, the native build tool chooses its default. |
| `CTEST_PARALLEL_LEVEL` | Optional limit on how many registered test executables CTest runs at once through `build.bat`; when unset, CTest chooses its default. |
| `GHIDRA_INSTALL_DIR` | Path to the installed Ghidra software. |
| `GHIDRA_SOURCE_DIR` | Root directory of the original Ghidra source tree used for porting, behavior comparison, and source-level reference. |
| `OTEL_EXPORTER_OTLP_ENDPOINT` | OTLP/HTTP Collector base endpoint; local default is `http://127.0.0.1:4318`. |
| `OTEL_SERVICE_NAME` | Optional service identity override; backend and extension defaults are `recode-backend` and `recode-vscode`. |
| `OTEL_RESOURCE_ATTRIBUTES` | Standard comma-separated OpenTelemetry resource attributes, including `deployment.environment`. |
| `RECODE_DISABLE_TELEMETRY` | Optional backend telemetry kill switch (`1`/`true`/`yes`/`on` disables all backend spans, structured telemetry logs, and metrics before provider startup; defaults to enabled telemetry). Process environment takes precedence over the executable-adjacent `.env`, then the current working directory `.env`; changes take effect after backend restart. |
| `RECODE_LOG_LEVEL` | Minimum structured log severity (`TRACE`, `DEBUG`, `INFO`, `WARN`, `ERROR`); defaults to `INFO`. The backend reads it from the executable-adjacent `.env`, then the current working directory, when it is not set in the process environment. |
| `RECODE_LOG_LEVELS` | Optional comma-separated component severity overrides; the backend reads it from the executable-adjacent `.env`, then the current working directory, when it is not set in the process environment. Components include `analysis`, `analyzer`, `bsim`, `debugger`, `decompiler`, `event_bus`, `event_store`, `function_id`, `pe_loader`, `project`, `rpc`, `rpc.http`, `sleigh`, `source`, `storage`, `telemetry`, and `worker_pool`; for example `analysis=TRACE,decompiler=TRACE`. |
| `RECODE_AUTO_FUNCTION_GENERATION_LIMIT` | Optional nonnegative decimal cap on automatic decompilation task admission; the startup queue admits up to that many functions, `0` disables automatic work, and the literal `None` means unlimited. Explicitly selected functions use the same durable queue at interactive priority. Process environment takes precedence, then the backend executable-adjacent .env, then the current working directory .env; defaults to 0. Backend decompilation tasks publish their own .cpp/.h before completion. Changes take effect after backend restart. Invalid values fall back to 0. |
| `RECODE_DISABLE_PDB` | Optional PDB-disable switch (`1`/`true`/`yes`/`on` disables MSVC CMake compiler and linker PDB output; `0`/`false`/`no`/`off` keeps normal output); process environment takes precedence over the repository root `.env`; defaults to `0`. Takes effect on the next CMake configure/build. The small `recode_runtime_patch_debuggee` and `recode_runtime_patch_test_dll` RPC fixtures always retain PDBs for `RuntimePatchPdbDebuggingCrossesTheInjectedModuleBoundary`; all other targets follow this switch. |
| `RECODE_MIGRATION_SOURCE_PATH` | Optional absolute `.gzf` archive path supplied to the isolated real-migration VS Code launch; when unset, the launcher uses the bundled integration fixture. |
| `RECODE_SQLITE_MMAP_ENABLED` | Optional SQLite mmap switch (`1`/`true`/`on` to enable, `0`/`false`/`off` to disable); process environment takes precedence, then the backend executable-adjacent `.env`, then the current working directory `.env`; defaults to enabled for file-backed projections, and changes take effect after backend restart. Invalid values retain the enabled default. |
| `RECODE_SQLITE_RAM_MODE` | Optional SQLite projection-storage switch (`1`/`true`/`on` to enable, `0`/`false`/`off` to disable); uses a named shared `mode=memory` database for all projection tables, defaults to disabled, and changes take effect after backend restart. The authoritative event log and object files remain on disk; SQLite projection is reconstructed from history after restart. Memory mode uses SQLite's `MEMORY` journal, so it has no file/WAL durability and shared-cache writes wait until pinned readers close. Invalid values retain the disabled default. |
| `RECODE_DECOMPILER_SLOW_STAGE_MS` | Optional process-environment threshold in milliseconds for mandatory WARN records on slow decompiler stages; unset or `0` disables threshold warnings, and values above `600000` are ignored. |
| `RECODE_DECOMPILER_RESTART_AMPLIFICATION_WARN` | Optional process-environment ratio threshold for mandatory WARN records when action-group restarts revisit too many operations; unset or `0` disables warnings, and values above `1000` are ignored. |
| `RECODE_DECOMPILER_TRACE_DETAILS` | Optional process-environment opt-in for expensive successful-rule JSONL and raw-P-Code snapshots; requires `decompiler=TRACE`, defaults to disabled so aggregate spans/counters remain available without serializing every rewrite, and changes take effect after backend restart. Accepted true values are `1`, `true`, `yes`, and `on` (case-insensitive). Raw-P-Code snapshots retain at most 64 KiB per action-pool pass. |
| `RECODE_GZF_DIAGNOSTIC_ARCHIVE` | Optional archive path consumed only by `GzfArchiveReaderTest.LargeArchiveStreamingExtractionDiagnostic` to run extraction-only large-GZF timing; unset during ordinary focused suites. |
| `RECODE_GZF_DIAGNOSTIC_STOP_AFTER_KIND` | Optional `instruction` or `function` stop point for the large-GZF extraction diagnostic; the test cancels after that family completes so individual expensive stages can be timed without materializing the rest of the archive. |
| `GRAFANA_ADMIN_PASSWORD` | Local-only Grafana administrator password used by the Compose bootstrap; provide it through an untracked `.env` file. |
| `GRAFANA_URL` | Grafana MCP endpoint override; local default is `http://127.0.0.1:${GRAFANA_PORT}`. |
| `GRAFANA_PORT` | Loopback Grafana host port for the local Compose stack; defaults to `3001`. |
| `GRAFANA_SERVICE_ACCOUNT_TOKEN` | Dedicated read-only Grafana Viewer token consumed by the local Grafana MCP server; never commit it. |
| `GRAFANA_API_URL` | Container-local Grafana API base URL used only by the read-only MCP-token bootstrap; defaults to `http://grafana:3000`. |
| `GRAFANA_TOKEN_FILE` | Container-local path for the ignored read-only MCP token file; defaults to `/secrets/grafana-mcp-token`. |
| `RECODE_BACKEND_EXECUTABLE` | Optional integration-test override for the native backend executable; defaults to the sibling checkout build output. |
| `RECODE_AUTOMATION_BRIDGE_PORT` | Optional loopback port for the authenticated VS Code workbench MCP bridge; defaults to `47777`. |
| `RECODE_AUTOMATION_WORKSPACE` | Internal path passed from the automation launcher to WDIO for ready-mode workspaces; onboarding mode leaves it unset. |
| `RECODE_RPC_HTTP_HOST` | JSON-RPC HTTP bind host for the native backend or mock Extension Host adapter; defaults to loopback `127.0.0.1`. |
| `RECODE_RPC_HTTP_PORT` | JSON-RPC HTTP bind port; unset or `0` selects an ephemeral port recorded in discovery. |
| `RECODE_RPC_DISCOVERY_DIR` | Optional shared directory for real/mock RPC instance manifests; backend and agent client must use the same directory. |
| `RECODE_RPC_WORKSPACE` | Worktree path written into the RPC discovery manifest; the VS Code extension derives it from the selected backend executable. |
| `TTD_EXE` | Optional path override for the Windows Time Travel Debugging recorder executable; defaults to `ttd.exe` on `PATH`. |

- Never hard-code environment-variable values in source code.
- When adding a new environment variable, add it to the table above and document its purpose.
- The original Ghidra sources are always available through `GHIDRA_SOURCE_DIR` when needed. Agents must use them for tasks such as porting functionality from original Ghidra, comparing an existing port against the original implementation, tracing source behavior, or validating compatibility details.

## Multi-Repository Worktrees

- To locate the backend and frontend checkouts, run [`scripts/show_project_paths.bat`](scripts/show_project_paths.bat). The script verifies a sibling `*.code-workspace` file and prints the absolute paths; use the printed frontend path when accessing or modifying the VS Code project.
- Before multi-repository work, ensure the frontend checkout and shared workspace are initialized with [`scripts/setup_multi_workspace.bat`](scripts/setup_multi_workspace.bat). If the frontend is absent, [`scripts/create_agent_worktree.bat`](scripts/create_agent_worktree.bat) offers to run this setup automatically.
- Whenever the user asks to create a new worktree, including for parallel work, agents **must** use [`scripts/create_agent_worktree.bat`](scripts/create_agent_worktree.bat) and must not use Kilo Code's built-in worktree or other single-repository worktree mechanisms. This repository is developed together with a frontend repository, and the custom script creates the isolated backend/frontend pair required for multi-repository tasks.
- Run [`scripts/create_agent_worktree.bat`](scripts/create_agent_worktree.bat) with an optional name; without a name it selects the next available `worker-N` directory under `../../worktrees`. After creation, use the resulting paths and workspace metadata from the script rather than creating or reconstructing the worktree through Kilo Code.
- When the user asks to remove a worktree for a task, agents **must** use [`scripts/remove_agent_worktree.bat`](scripts/remove_agent_worktree.bat) with the worktree name; do not remove the backend/frontend pair manually or through Kilo Code.

## Frontend Change Completion

- When an agent makes any changes in the frontend checkout, after implementing the feature or fix and running the relevant tests, the agent must verify that the checks pass and then launch the integrated frontend session with `pnpm run dev:extension:real:ready` from the frontend checkout. This command compiles the frontend and backend and opens the VS Code window, so the user can use the completed change without starting the session manually.
- Treat a successful launch as part of finishing frontend work. If the command fails or cannot be left running in the environment, report the exact outcome and reason instead of claiming the launch completed.

## Runtime RPC Agent Access

- To discover and control a running real or mock backend started by a VS Code extension host, use [`runtime/rpc/rpc-agent.bat`](runtime/rpc/rpc-agent.bat). This local script replaces an MCP integration for backend JSON-RPC access.
- Agents may test the backend through RPC against a real project using `test_analyzers_integration.exe`. Start the frontend session with `pnpm run dev:extension:real:ready` from the frontend checkout, then discover the live backend instance and use the RPC commands below.
- Run `runtime\rpc\rpc-agent.bat discover` to list live/stale instances, their endpoints, and backend worktree paths. Choose the intended live `instanceId` explicitly when multiple VS Code instances are listed.
- When the cause of a problem is unclear, a backend feature appears not to work (for example, an analyzer, decompiler, or PE loader), or an optimization needs evidence, use a live RPC session to reproduce or exercise the relevant operation on a suitable project. Capture its `recode.operation_id` and `recode.trace_id`, then use the configured read-only Grafana MCP tools to inspect the correlated Loki logs and Tempo spans. Follow the operation through its meaningful stages, use durations and bounded result attributes to identify failures or slow work, and consult [`docs/OBSERVABILITY.md`](docs/OBSERVABILITY.md) for the Grafana MCP query workflow. Prefer this runtime evidence over guessing; do not claim a cause or performance improvement that the logs and spans do not support.
- Before using `rpc-agent` to investigate backend behavior, ensure the selected backend has detailed logging enabled: inspect its worktree `.env` for `RECODE_LOG_LEVEL=TRACE` and TRACE overrides in `RECODE_LOG_LEVELS`, then confirm its startup telemetry record reports `dotenv` or `process_environment` as the logging configuration source. Environment changes only take effect after backend restart; do not assume editing `.env` changes an already-running process.
- Run `runtime\rpc\rpc-agent.bat call <instanceId> <method> [params-json]` to send any documented runtime method. Use `call-file` or `call-base64` for JSON objects with quoted fields because `cmd.exe` can strip nested quotes. Read [`runtime/rpc/API.md`](runtime/rpc/API.md) first; run `runtime\rpc\rpc-agent.bat api` to print it.
- Include `recode.trace_id` and `recode.operation_id` from every failed response when investigating backend telemetry. Never expose discovery bearer tokens.
- When adding or changing runtime RPC methods, follow [`runtime/rpc/AGENTS.md`](runtime/rpc/AGENTS.md) and update the API reference in the same change.

## PyGhidra Script Execution

- Every PyGhidra Python script, including test and diagnostic scripts, must be launched through [`scripts/run_ghidra_python.bat`](scripts/run_ghidra_python.bat).
- Use `scripts\run_ghidra_python.bat <script.py> [script arguments...]` from the repository root, or pass the script path relative to the `scripts` directory when invoking the wrapper from another directory.
- Do not launch PyGhidra scripts directly with `python`, `python.exe`, `pyghidraRun`, or `pyghidraRun.bat`; the wrapper is required because it selects and validates the PyGhidra virtual environment and forwards the script arguments consistently.

## C++

- Use `vcpkg` as the package manager for C++ development and builds.
- Do not add third-party C++ dependencies manually when they can be installed and integrated through `vcpkg`.
- Before adding a dependency, check whether the required package and its `vcpkg` integration already exist in the project.
- Use CMake, the project's `CMakeLists.txt`, and Ninja for builds.
- Run builds through the appropriate `build.bat` script rather than invoking an ad hoc build workflow.
- Keep the normal C++ development loop fast: do not delete `build` for ordinary changes, and use the narrowest `build.bat` mode that covers the changed feature.
- `build.bat` defaults to the complete build workflow with tests disabled and the optimized `RelWithDebInfo` configuration. This configuration applies centrally to `all`, `rpc`, `decompiler`, and every module-local wrapper. Use `--config=Release` for maximum optimization or `--config=Debug` for unoptimized debugging. Use the module-local `features/<feature>/build.bat` wrapper or a root mode such as `build.bat observability`, `build.bat hello`, `build.bat sleigh`, `build.bat pe`, `build.bat function_id`, `build.bat decompiler`, or `build.bat analyzer` to incrementally build one feature. Add `--test` to run its tests.
- Intel VTune Profiler is an optional performance tool for profiling GoogleTest runs. Download and install the standalone profiler from [Intel's VTune Profiler download page](https://www.intel.com/content/www/us/en/developer/tools/oneapi/vtune-profiler-download.html) or install it as part of the oneAPI toolkit. Add the `bin64` folder containing `vtune.exe` to `PATH`, or install it at `C:\Program Files (x86)\Intel\oneAPI\vtune\latest\bin64`; CMake checks `PATH` first and then this default Windows location. Run `build.bat <mode> --profile` (for example, `build.bat hello --profile` or `build.bat decompiler --profile`) to build the selected targets, run the selected CTest suite under VTune Hotspots, and export a function-level CSV to `build\vtune\`. Profiling is off by default; `--profile` requires tests to be enabled and does not apply to the `bindings` mode. In a mode that runs GoogleTest executables, add `--gtest_filter=PATTERN` to select test cases; for example, `build.bat decompiler --gtest_filter=DecompilerDatatests.PortedForloop1 --profile`. With this option, CTest selects only GoogleTest entries from the chosen mode. It still starts each selected GoogleTest executable; a binary with no matching case runs zero cases. The filter requires tests to be enabled and is rejected in modes without GoogleTest executables. GoogleTest patterns support `*` and `?`, use `:` between positive patterns, and may add `-` followed by negative patterns. The raw VTune result directory is kept beside the CSV for later inspection. VTune profiles `win_dbg_eng_tests.exe` but does not trace its debuggee child process, leaving that process under DbgEng's control. The equivalent CMake switches are `-DRECODE_ENABLE_VTUNE_PROFILING=ON` and `-DRECODE_VTUNE_GTEST_FILTER=PATTERN`; together they enable the `recode_profile_tests` target with the selected cases. Short test runs may produce few samples, so use a broader test mode when you need a more complete function profile.
- `build.bat all` builds every target and, with tests enabled, runs every registered CTest test. Do not use it as a routine validation step; use the focused feature mode and tests relevant to the current task. Use `--clean` only after toolchain or CMake changes, or when a clean rebuild is specifically required.
- When creating a feature, add its library and executable targets to the appropriate `features/<feature>/CMakeLists.txt`, add a `tests` target registered with CTest, and add or update the feature `README.md` files and source-to-original references in the same change.
- After creating a feature, configure or refresh the preserved build with `build.bat <feature> --clean` only if the target graph changed; then use `build.bat <feature>` for subsequent compile-only edits. Add `--test` to run its tests.
- Before considering a feature complete, run its focused build and the tests that cover the changed behavior. Inspect the test list with `ctest --test-dir build -N` when diagnosing registration. Do not run the full-project build or complete test suite unless the user explicitly requests it.
- Use the MSVC compiler unless the task explicitly requires another compiler.
- Compile with C++23 enabled and use modern C++23 features where they improve correctness, clarity, or maintainability.
- Always use `import std;` for the C++ standard library; do not use `#include` directives for standard library headers.
- Prefer the C++ module system for imports over legacy `#include` directives whenever practical.
- Use the `.cppm` extension for C++ module interface files; do not use `.ixx`.
- Organize C++ classes in a Java-like one-class-per-module layout: each primary class must have its complete declaration and implementation in one dedicated `.cppm` module. Do not split one class across a header, a separate implementation file, or multiple `.cppm` files; place each independent class in its own module and use imports to compose classes.
- The repository wrappers [`format.bat`](format.bat) and [`tidy.bat`](tidy.bat) support these module selectors: `all`, `observability`, `hello`, `sleigh`, `pe`, `function_id`, `decompiler`, or `analyzer`. Each module also provides local wrappers that select its corresponding root module mode. `tidy.bat` defaults to read-only clang-tidy checking; `--fix` explicitly enables fixes.
- Do not run `format.bat`, `tidy.bat`, `clang-format`, or `clang-tidy` unless the user explicitly requests their use. This also applies when changing C++ code. If requested, use the repository wrappers; agents must not pass `--fix` or otherwise apply clang-tidy fixes unless the user specifically requests fixes. Inspect the diff after formatting or fixes.
- When a function must be decompiled from supplied hex bytes, especially while developing or testing a new decompiler feature, use the standalone decompiler CLI rather than coupling the check to test fixtures or GoogleTest. Follow the argument grammar and reproducible examples in [`features/decompiler/cli/README.md`](features/decompiler/cli/README.md), and include the relevant `.sla`, address/range, hex bytes, and provider metadata in the command.

## Feature Telemetry

- Structured OpenTelemetry logs and spans are mandatory deliverables for every feature that introduces or changes runtime behavior. Add them as part of feature development; do not defer instrumentation as follow-up work.
- Instrument meaningful operation, service, RPC, and worker boundaries with spans, and emit structured logs for important lifecycle transitions, outcomes, and failures. Correlate logs and spans with the operation ID and propagate the active context across RPC calls and queued or asynchronous work.
- Record useful bounded attributes, result categories, and sanitized errors. Never include secrets, raw binary contents, or full request/response payloads; do not turn high-cardinality values into indexed labels.
- Instrument aggregate and stage boundaries rather than hot per-item loops. Pure helpers do not need artificial spans or logs when their caller already instruments the meaningful operation.
- Use the shared API in [`observability/cpp/telemetry.cppm`](observability/cpp/telemetry.cppm) and follow [`OBSERVABILITY.md`](docs/OBSERVABILITY.md). Include focused telemetry/context-propagation coverage when the feature changes those contracts or boundaries.

## Code Quality

- Write modern, clear, well-structured code with sound architecture.
- All code, strings, user-facing messages, GUI text, comments, documentation embedded in source code, identifiers, and other project content must be in English.
- Use thorough error handling. Handle every realistic failure point and present users with clear English diagnostics, including recommended remediation steps when applicable.
- Use strong typing and express intent through appropriate types, interfaces, and names.
- Keep code readable and understandable. Avoid unnecessary complexity, unclear abbreviations, and duplication.
- Preserve existing architecture and conventions unless the task explicitly requires changing them.
- Keep changes focused and avoid unrelated refactoring.

## Code Comments and Test Documentation

- Meaningful English comments are a required part of the code, not optional polish or a box-ticking exercise. Do not consider a source change complete until comments have been added and reviewed alongside the implementation.
- Comments must answer why an entity exists, what responsibility it owns, and which contract, constraint, or invariant it protects. Do not merely restate a name, signature, expression, or obvious control flow. A comment that could be copied to an unrelated function without changing its meaning is too generic.
- Every source/module file must begin with a detailed English module-purpose comment, before imports and declarations (after any required license header). Explain the module's role, boundaries, key concepts, and how it fits into its callers or neighboring modules. README documentation complements this in-file description; it never replaces it.
- Every function, method, constructor, destructor, class, struct, enum, and test fixture must have a meaningful English documentation comment immediately before its declaration or definition. This includes private and otherwise apparently self-explanatory code.
- Function and method documentation must explain purpose and document every parameter by name, including its role and relevant constraints. Also document return values, errors, side effects, ownership or lifetime rules, preconditions, postconditions, and important invariants wherever applicable. In C++, use the project's documentation-comment convention (for example, `///` with `@param` and `@return`); keep declarations and out-of-line definitions discoverably documented without duplicating conflicting descriptions.
- Class and struct documentation must explain responsibility, why the type exists, lifecycle or ownership model, important invariants, and intended usage. Document every data member/field. Document every enum type and each enumerator/value, including the meaning of the value and any compatibility or serialization constraint it carries.
- Every test case and test helper must have an English comment explaining the behavior or contract being verified, the relevant setup, and why the assertions matter. Comments must describe the scenario and expected outcome, not merely repeat the test name or assertion.
- Inside function and method bodies, comment meaningful control-flow decisions and non-obvious behavior, especially branches (`if`/`else`, `switch`, early returns, fallbacks, and error paths). Explain why the path exists and what behavior, invariant, compatibility rule, or failure mode it handles. Add comments to non-obvious algorithms, synchronization, platform-specific workarounds, serialization formats, protocol details, and security-sensitive code. Do not mechanically annotate trivial, self-evident statements or every simple branch; avoid noise while making consequential decisions understandable.
- Place documentation comments where the reader encounters them before the related declaration or definition. Keep comments synchronized with the implementation whenever behavior changes.
- Before finalizing a change, explicitly inspect every new or modified module, function, method, parameter, class, struct, enum, field, enumerator, test fixture, test case, helper, and non-obvious branch for a corresponding meaningful comment. Missing or superficial required comments are a validation failure.
- Source-code comments and descriptions must be written in English and explain purpose, constraints, invariants, and non-obvious decisions rather than merely restating the implementation.

## Testing

- Write tests for every new feature and bug fix; do not skip testing as an optional follow-up. Start with fast, focused unit tests and maximize unit-level coverage for behavior that can be exercised in isolation.
- Unit tests have priority during development because they give fast feedback on a narrow behavior. Do not rely only on integration tests when the same behavior can be covered by unit tests.
- Add focused integration tests as complementary coverage for interactions across components, storage, RPC, or other real boundaries that unit tests cannot verify. Use the narrowest integration test that exercises the relevant contract.
- When behavior cannot be tested meaningfully at unit level, state why and cover it at the appropriate integration level. Run the focused tests relevant to the change and report any that could not be run.

## Validation

- Select validation based on the files and behavior changed in the current task. Build only affected targets and run only the tests that cover the changed behavior, including directly dependent integration tests when needed. Do not run the complete project test suite or other unrelated tests unless the user explicitly requests it. If the relevant tests cannot be identified or run, report that limitation and the checks that were completed.
- Do not run formatting or static-analysis tools unless the user explicitly requests them; see the C++ wrapper guidance above.
- Review the final diff for accidental files, hard-coded local values, secrets, non-English content, and missing documentation updates.
- Report validation failures clearly instead of hiding or ignoring them.

### Markdown Golden Reports

- Use the shared test snapshot module in [`tests/report_snapshots.cppm`](tests/report_snapshots.cppm) for checked-in Markdown report snapshots across decompiler, runtime, RPC, project, and architecture integration tests. Write generated artifacts under the build tree and keep reviewed baselines beside the owning test in `reports/`.
- `RECODE_TEST_SNAPSHOT_MODE` is the CMake cache setting. `VERIFY` is the default: compare the complete generated Markdown to an existing baseline, and create a missing baseline on first use. `REWRITE` deliberately replaces baselines with generated output. Normalize line endings but preserve all other report content.
- Select the mode with `cmake -S . -B build -DBUILD_TESTING=ON -DRECODE_TEST_SNAPSHOT_MODE=VERIFY` or `...=REWRITE`. `build.bat` defaults to `VERIFY`; use `build.bat <mode> --test --snapshot-mode=rewrite` to refresh baselines, then omit the option or pass `--snapshot-mode=verify` to return to verification. The wrapper reconfigures when its requested mode differs from the CMake cache; see [`tests/README.md`](tests/README.md) for details.
- When verification fails, inspect the generated-versus-fixed diff and determine whether it demonstrates a logic, ordering, serialization, or runtime behavior regression. Do not blindly switch to rewrite. If a change is expected, review it and rerun the owning test in rewrite mode.

## Review Report Files

- Create every new review report as a new Markdown file inside a `review/` subdirectory in the directory of the reviewed module. Use the filename format `YYYY-MM-DD_HH-mm-ss_{name}.md`, using the UTC task start timestamp and a short descriptive name. For example: `2026-10-01_16-19-42_debugger-review.md`.
- Use only the date-and-time-based filenames described above for new review files; do not create legacy fixed-name review files or overwrite historical reports. Historical reports already in `review/` may be edited to update completion checkboxes or keep their findings accurate; retain unfinished items and remove completed checklist items when consolidating.
- Keep relative Markdown links valid from each report's location after creating or editing it.
- Review reports must include scope, date, reviewer, reviewed commit or diff, assumptions, inspected source and tests, validation performed, and areas not inspected. Use checkboxes to show completion state, with unfinished findings left unchecked.
- Order findings by severity: `critical`, `high`, `medium`, then `low`. Give each finding a stable ID and precise source references. Document evidence, expected and actual behavior, impact, reproduction scenario, root cause, recommended fix, regression risks, and relevant validation.
- Include verified strengths, areas with no findings, validation results, unresolved questions, and residual risks. If there are no findings, explicitly say so for every severity.
- After presenting a review, link the new report and offer to address unresolved critical, high, and medium findings by ID. Do not start those fixes unless implementation is authorized.
