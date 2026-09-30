# Agent Rules

## Project Direction

- This project is based on a port of Ghidra, but it is an independent implementation with its own architecture and feature priorities.
- The primary objective is binary lifting: reimplementing analyzed binaries as new, readable source code while preserving their behavior.
- Treat Ghidra compatibility as a foundation for analysis capabilities, not as the final scope. Do not optimize the project merely for patching, inspecting, or reproducing Ghidra behavior; build toward the larger end-to-end lifting and reimplementation goal.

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
| `GHIDRA_INSTALL_DIR` | Path to the installed Ghidra software. |
| `GHIDRA_SOURCE_DIR` | Root directory of the original Ghidra source tree used for porting, behavior comparison, and source-level reference. |
| `OTEL_EXPORTER_OTLP_ENDPOINT` | OTLP/HTTP Collector base endpoint; local default is `http://127.0.0.1:4318`. |
| `OTEL_SERVICE_NAME` | Optional service identity override; backend and extension defaults are `recode-backend` and `recode-vscode`. |
| `OTEL_RESOURCE_ATTRIBUTES` | Standard comma-separated OpenTelemetry resource attributes, including `deployment.environment`. |
| `RECODE_LOG_LEVEL` | Minimum structured log severity (`TRACE`, `DEBUG`, `INFO`, `WARN`, `ERROR`); defaults to `INFO`. |
| `RECODE_LOG_LEVELS` | Optional comma-separated component severity overrides, for example `decompiler=DEBUG,sleigh=INFO`. |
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

## Runtime RPC Agent Access

- To discover and control a running real or mock backend started by a VS Code extension host, use [`runtime/rpc/rpc-agent.bat`](runtime/rpc/rpc-agent.bat). This local script replaces an MCP integration for backend JSON-RPC access.
- Run `runtime\rpc\rpc-agent.bat discover` to list live/stale instances, their endpoints, and backend worktree paths. Choose the intended live `instanceId` explicitly when multiple VS Code instances are listed.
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
- `build.bat` defaults to the complete build and test workflow. Use the module-local `features\<feature>\build.bat` wrapper, or `build.bat hello`, `build.bat sleigh`, `build.bat pe`, `build.bat function_id`, `build.bat decompiler`, or `build.bat analyzer`, to incrementally build and test one feature. Tests are enabled by default; add `--no-test` only when compilation without tests is required.
- Intel VTune Profiler is an optional performance tool for profiling GoogleTest runs. Download and install the standalone profiler from [Intel's VTune Profiler download page](https://www.intel.com/content/www/us/en/developer/tools/oneapi/vtune-profiler-download.html) or install it as part of the oneAPI toolkit. Add the `bin64` folder containing `vtune.exe` to `PATH`, or install it at `C:\Program Files (x86)\Intel\oneAPI\vtune\latest\bin64`; CMake checks `PATH` first and then this default Windows location. Run `build.bat <mode> --profile` (for example, `build.bat hello --profile` or `build.bat all --profile`) to build the selected targets, run the selected CTest suite under VTune Hotspots, and export a function-level CSV to `build\vtune\`. Profiling is off by default; `--profile` requires tests to be enabled and does not apply to the `bindings` mode. In a mode that runs GoogleTest executables, add `--gtest_filter=PATTERN` to select test cases; for example, `build.bat decompiler --gtest_filter=DecompilerDatatests.PortedForloop1 --profile`. With this option, CTest selects only GoogleTest entries from the chosen mode. It still starts each selected GoogleTest executable; a binary with no matching case runs zero cases. The filter requires tests to be enabled and is rejected in modes without GoogleTest executables. GoogleTest patterns support `*` and `?`, use `:` between positive patterns, and may add `-` followed by negative patterns. The raw VTune result directory is kept beside the CSV for later inspection. VTune profiles `win_dbg_eng_tests.exe` but does not trace its debuggee child process, leaving that process under DbgEng's control. The equivalent CMake switches are `-DRECODE_ENABLE_VTUNE_PROFILING=ON` and `-DRECODE_VTUNE_GTEST_FILTER=PATTERN`; together they enable the `recode_profile_tests` target with the selected cases. Short test runs may produce few samples, so use a broader test mode when you need a more complete function profile.
- Use `NEW\build.bat all` only for an integration check; it builds every target and runs every registered CTest test. Use `--clean` only after toolchain or CMake changes, or when a clean rebuild is specifically required.
- When creating a feature, add its library and executable targets to the appropriate `features/<feature>/CMakeLists.txt`, add a `tests` target registered with CTest, and add or update the feature `README.md` files and source-to-original references in the same change.
- After creating a feature, configure or refresh the preserved build with `NEW\build.bat <feature> --clean` only if the target graph changed; then use `NEW\build.bat <feature>` for subsequent edits. Verify the executable or library target with `NEW\build.bat <feature> --no-test` when a test run is not needed.
- Before considering a feature complete, run its focused build and tests, inspect the test list with `ctest --test-dir NEW\build -N` when diagnosing registration, and run `NEW\build.bat all` for the final full-project build and test pass.
- Use the MSVC compiler unless the task explicitly requires another compiler.
- Compile with C++23 enabled and use modern C++23 features where they improve correctness, clarity, or maintainability.
- Always use `import std;` for the C++ standard library; do not use `#include` directives for standard library headers.
- Prefer the C++ module system for imports over legacy `#include` directives whenever practical.
- Use the `.cppm` extension for C++ module interface files; do not use `.ixx`.
- Organize C++ classes in a Java-like one-class-per-module layout: each primary class must have its complete declaration and implementation in one dedicated `.cppm` module. Do not split one class across a header, a separate implementation file, or multiple `.cppm` files; place each independent class in its own module and use imports to compose classes.
- Format C++ code with `clang-format` and validate it with `clang-tidy` through the repository wrappers [`format.bat`](format.bat) and [`tidy.bat`](tidy.bat), not by invoking the tools with an ad hoc file list. Both scripts default to `all` and accept one module selector: `all`, `hello`, `sleigh`, `pe`, `function_id`, `decompiler`, or `analyzer`. Each module also provides local `format.bat` and `tidy.bat` wrappers that select the corresponding root module mode.
- Run `NEW\format.bat [module]` to format the selected module in place. Agents must run only `NEW\tidy.bat [module] --check` for read-only clang-tidy validation and must not run the fix mode; applying clang-tidy fixes is reserved for the user. Before finalizing C++ changes, format the affected module and run its tidy check, then inspect the diff for unintended formatting or fixes.
- When a function must be decompiled from supplied hex bytes, especially while developing or testing a new decompiler feature, use the standalone decompiler CLI rather than coupling the check to test fixtures or GoogleTest. Follow the argument grammar and reproducible examples in [`features/decompiler/cli/README.md`](features/decompiler/cli/README.md), and include the relevant `.sla`, address/range, hex bytes, and provider metadata in the command.

## Feature Telemetry

- Structured OpenTelemetry logs and spans are mandatory deliverables for every feature that introduces or changes runtime behavior. Add them as part of feature development; do not defer instrumentation as follow-up work.
- Instrument meaningful operation, service, RPC, and worker boundaries with spans, and emit structured logs for important lifecycle transitions, outcomes, and failures. Correlate logs and spans with the operation ID and propagate the active context across RPC calls and queued or asynchronous work.
- Record useful bounded attributes, result categories, and sanitized errors. Never include secrets, raw binary contents, or full request/response payloads; do not turn high-cardinality values into indexed labels.
- Instrument aggregate and stage boundaries rather than hot per-item loops. Pure helpers do not need artificial spans or logs when their caller already instruments the meaningful operation.
- Use the existing API in [`runtime/telemetry.cppm`](runtime/telemetry.cppm) and follow [`OBSERVABILITY.md`](OBSERVABILITY.md). Include focused telemetry/context-propagation coverage when the feature changes those contracts or boundaries.

## Code Quality

- Write modern, clear, well-structured code with sound architecture.
- All code, strings, user-facing messages, GUI text, comments, documentation embedded in source code, identifiers, and other project content must be in English.
- Use thorough error handling. Handle every realistic failure point and present users with clear English diagnostics, including recommended remediation steps when applicable.
- Use strong typing and express intent through appropriate types, interfaces, and names.
- Keep code readable and understandable. Avoid unnecessary complexity, unclear abbreviations, and duplication.
- Preserve existing architecture and conventions unless the task explicitly requires changing them.
- Keep changes focused and avoid unrelated refactoring.

## Code Comments and Test Documentation

- Comments are mandatory, not optional. Do not consider an implementation complete until the required comments have been added and reviewed.
- Every function, method, constructor, destructor, class, struct, and test fixture must have an English documentation comment immediately before its declaration or definition. This includes private and otherwise apparently self-explanatory code.
- Each function or method comment must state its purpose and, where applicable, document parameters, return values, thrown errors, side effects, ownership or lifetime rules, preconditions, postconditions, and important invariants.
- Each class or struct comment must explain its responsibility, lifecycle or ownership model, important invariants, and intended usage.
- Every test case and test helper must have an English comment explaining the behavior or contract being verified, the relevant setup, and why the assertions matter. Comments must describe the scenario and expected outcome, not merely repeat the test name or assertion.
- Add comments to non-obvious algorithms, synchronization, platform-specific workarounds, serialization formats, protocol details, and security-sensitive code. Explain the reason, constraint, or invariant rather than paraphrasing the code.
- Place documentation comments where the reader encounters them before the related declaration or definition. Keep comments synchronized with the implementation whenever behavior changes.
- Before finalizing a change, explicitly inspect every new or modified function, method, class, struct, test fixture, test case, and test helper for a corresponding meaningful comment. Missing required comments are a validation failure.
- Source-code comments and descriptions must be written in English and explain purpose, constraints, invariants, or non-obvious decisions rather than merely restating the implementation.

## Validation

- Before considering a task complete, build the affected targets and run the relevant tests or validation tools.
- Run formatting and static analysis for modified C++ code.
- Review the final diff for accidental files, hard-coded local values, secrets, non-English content, and missing documentation updates.
- Report validation failures clearly instead of hiding or ignoring them.

### Markdown Golden Reports

- Integration tests may use a generated Markdown report as a golden contract. Keep the checked-in baseline under the owning test's `reports/` directory and compare the complete generated text with it, using deterministic ordering and repository-relative paths.
- When a golden Markdown comparison fails, first inspect the generated-versus-fixed diff and determine whether it demonstrates a logic, ordering, serialization, or runtime behavior regression. Do not blindly replace the baseline.
- If the difference is expected and does not demonstrate a program-logic violation, update the fixed Markdown report deliberately, rerun the owning integration test, and document the reason in the change.

## Mandatory Code Review Reporting

- Whenever an agent performs any code review, it must create or update [`REVIEW_REPORT.md`](REVIEW_REPORT.md) directly inside the directory of the reviewed module before completing the review. This requirement applies to `/review` commands, requested reviews, self-reviews, and reviews performed as part of another task. The report must not be placed only at repository root. If a review covers multiple modules, create or update one report in each reviewed module directory and link every report in the final chat response.
- The report must be detailed and self-contained. It must state the review scope, reviewed commit or diff, date, reviewer, applicable assumptions, validation performed, and any files or areas that could not be inspected.
- Use Markdown checkboxes throughout the report for review-status items and remediation tracking. At minimum, include checkboxes for scope confirmation, source inspection, test inspection, validation status, each finding's remediation status, and the final follow-up decision.
- Sort all findings by severity in this exact order: `critical`, `high`, `medium`, `low`. Within each severity group, list findings in descending practical impact and include a stable identifier such as `CRITICAL-001` or `HIGH-001`.
- Every finding must include, at minimum: severity, title, precise relative source reference with file path and line or symbol, affected component, technical evidence, expected behavior, actual behavior, impact, reproduction or failure scenario, root cause, recommended fix, regression risks, and relevant tests or validation. Do not report a concern without an actionable source reference unless the report explicitly marks it as an unverified risk.
- Include a separate section for verified strengths, reviewed areas with no findings, validation results, unresolved questions, and residual risks. Clearly distinguish confirmed defects from assumptions, recommendations, and items requiring user confirmation.
- If no findings exist, explicitly record `No findings` for every severity section and document the review evidence and remaining testing limitations rather than omitting the sections.
- Before sending the final chat response, verify that the module-local `REVIEW_REPORT.md` files exist, are readable, contain the required severity sections and checkboxes, and have relative references to the reviewed sources. The final chat response must contain a direct Markdown link to every applicable module-local report.
- After presenting the report, the agent must offer the user to start fixing the highest-priority findings. The offer must cover findings in `critical`, `high`, and `medium` severity, in that order, and must identify the specific finding IDs proposed for remediation. Do not silently begin those fixes unless the user explicitly authorizes implementation.
