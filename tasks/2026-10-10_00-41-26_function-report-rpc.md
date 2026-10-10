# Function Report RPC Generator

## Task Statement

Implement an RPC method that generates one Markdown report per function, with content as close as feasible to the existing Ghidra oracle reports so that individual reports can later be compared directly. The method must accept an optional list of function IDs; when the list is omitted, it must generate reports for all local project functions. It must also accept an optional limit, such as ten functions, and preserve the PyGhidra script's function order. Each report must be named `FUN_<address>.md` even when the function has a name and must include function information, low P-code, and decompiled C. Add a focused integration test using the `BackendServiceIntegrationTest` fixture that generates ten function reports under a new directory in `runtime/rpc/tests/reports/` and writes a practical summary for human inspection; the summary is not a comparison target. Calling-convention support may remain incomplete.

## Execution Timeline

- 2026-10-10 00:41:26 UTC — Task start. Began reviewing RPC guidance, API definitions, backend report inputs, and integration-test setup.
- 2026-10-10 — Added the report request/response contract, RPC dispatch route, report renderer, low-P-code retrieval, and aggregate telemetry; documented the API and extension TypeScript contract.
- 2026-10-10 — Added a focused `BackendServiceIntegrationTest` that analyzes the integration fixture, requests ten reports, checks ordering and explicit ID selection, and writes the reports plus summary into the dedicated report directory.
- 2026-10-10 — Ran the focused RPC build/test workflow repeatedly while refining assembly text, stable memory-space rendering, memory-block state, and code-fence whitespace normalization. Each build completed successfully.
- 2026-10-10 01:06:00 UTC — Completed the final report and repository checks. Total elapsed wall time from task start: approximately 24 minutes 34 seconds.

## Implementation Details

- Added `function/reports/generate` to the real backend dispatcher and function RPC service. Requests may omit `functionIds` to select every local function, may provide a unique non-empty ID list to select a subset, and may provide a positive `limit`. Results use ascending entry-address order, exclude external functions, and apply the limit after selection. The response includes the function IDs, names, addresses, instruction and P-code counts, and complete Markdown for each function. See [the RPC method reference](../runtime/rpc/API.md), [the function service](../runtime/rpc/service/functions.cppm), and [the dispatcher](../runtime/rpc/backend_service.cppm).
- The renderer emits the named heading (`Function <name> at <address>`), function metadata and body ranges, intersecting memory blocks, original-instruction and P-code operation counts, collapsible low P-code, and a C code block. Code fences expand safely around embedded backticks and remove trailing line padding so generated Markdown remains clean for comparison. Per-report P-code is sourced from the stored operation sequence where available, with decoding as a fallback.
- Added an aggregate child span and a bounded debug summary with counts and output bytes; no report contents are logged. Updated the RPC method catalog, [API documentation](../runtime/rpc/API.md), [RPC module README](../runtime/rpc/README.md), and the frontend [TypeScript RPC contract](../../re-vscode/contracts/src/index.ts).
- Added the integration test [FunctionReportGenerationWritesTenOracleStyleFiles](../runtime/rpc/tests/backend_service_integration_tests.cppm). It runs the analyzer catalog applicable in the test environment, calls the RPC for ten functions, checks ascending order and explicit-ID selection, and writes ten address-named reports plus a human-readable summary to [the report directory](../runtime/rpc/tests/reports/native-function-report-generation). The summary records the binary, architecture, image range, backend version, analyzer selection/defaults, function count, and generated file links. `pdb-msdia` is omitted because its machine-registered DIA COM requirement is covered separately.

## Problems and Resolutions

- The memory-state projection used by this backend does not expose the loader's initialized flag. For report regions intersecting decoded function instructions, the renderer infers initialization from the owned instruction bytes; the source includes a comment documenting this compatibility limitation.
- Stored low-P-code `LOAD`/`STORE` selectors carried a provider-specific pointer-like value that was not stable between runs. The renderer now uses the address-space name for a deterministic selector such as `LOAD(ram, RSP)`.
- Some saved assembly strings contain only operands. The renderer supplies the mnemonic from the decoded instruction so each report shows complete instruction text.
- The backend does not yet recover the calling convention for these integration-fixture functions, so the generated reports show `unknown`. This was an acknowledged project limitation in the task and remains follow-up work.
- The workspace setup script found an existing frontend checkout whose workspace template differed from the setup template. It retained the existing checkout and completed setup; no frontend workspace files needed changing.
- Several builds printed Ninja/CMake dyndep “Disagreement of the location” diagnostics for the existing `analyzer_pdb_universal` and `analyzer_demangler_microsoft` modules. Ninja continued, compilation/linking succeeded, and the selected tests passed. This was a build-graph diagnostic rather than a failure in the changed RPC code.
- Two documentation patches initially missed their expected context due to wrapped paragraph text; the exact surrounding lines were reread and narrower patches applied. No code or report output was lost.

## Validation

- Command: `.\build.bat rpc --test --gtest_filter=BackendServiceIntegrationTest.FunctionReportGenerationWritesTenOracleStyleFiles` — run five times from the repository root; all five commands exited 0. Measured command durations were approximately 181.3 s, 93.6 s, 94.8 s, 56.5 s, and 95.0 s, for approximately 8 min 41 s total. Each CTest run reported 3/3 passing: the filtered RPC test executable plus the patch SDK test targets. The RPC test suite portions took approximately 16.86 s, 17.20 s, 17.53 s, 16.71 s, and 17.83 s respectively.
- `pnpm --dir contracts run typecheck` (from `C:\RE\re-vscode`) — passed once in approximately 3.74 s.
- `git diff --check` in both repository checkouts — the final working-tree diffs were clean of whitespace errors. Git emitted expected LF-to-CRLF conversion notices for generated Markdown files. A separate check of the already-staged snapshot reported one trailing blank line in the staged copy of `FUN_1400010C0.md`; the current working-tree copy regenerated by the final passing test has no trailing whitespace. The index was left as found.
- Manually inspected the final summary and a sample function report. Confirmed ten `FUN_*.md` files exist, the sample uses the function name in its heading, has no `Comment` row, includes collapsible P-code, and contains no P-code extraction or decompilation failure markers.
- No formatting or static-analysis tool was run because none was requested. The all-functions RPC path was implemented but only the ten-function limit and a two-ID subset were exercised by the focused test; generating all 340 reports was not needed for this task.

## Performance and Process Reflection

Total wall-clock duration was about 24 min 34 s (00:41:26–01:06:00 UTC). The five build/test commands consumed about 8 min 41 s total; their CTest work took about 1 min 26 s in aggregate, already included in that total. The frontend typecheck took 3.74 s. Investigation and repository inspection took an estimated 7.5 minutes, implementation and documentation about 7 minutes, and final report review about 1.5 minutes; those categories were not independently timer-instrumented, so they are estimates from the milestones. Build/test waiting was synchronous except for the command runner's 30-second output windows during the final build; four minimal session resumptions collected its final output.

The five focused builds were intentional: early runs exposed output differences in instruction text, region state and stable P-code formatting, and the last run validated the per-line Markdown whitespace normalization. No test or build failed. The existing dyndep diagnostics and the workspace-template notice were the only environment/tooling friction; no parallel-agent or worktree conflicts occurred. A future run could be faster by batching the report-layout review before the first full integration execution and capturing the build duration in a single local timing log.

## Final Outcome

Implemented and documented `function/reports/generate`; it supports a selected function list or all local functions, an optional limit, stable address ordering, per-function Ghidra-style Markdown, low P-code and C output, and summary telemetry. The integration test generates ten reports and a summary under `runtime/rpc/tests/reports/native-function-report-generation`. The focused C++ workflow passed five times, the extension contract typecheck passed, and the final working-tree whitespace check passed.

Remaining limitations are incomplete calling-convention recovery and the unexercised unbounded all-functions request. The test intentionally excludes `pdb-msdia` because it needs machine-registered DIA COM. The report summary explains this analyzer selection. One staged report snapshot predates the final working-tree normalization and is noted in Validation; the index was not modified during this task.
