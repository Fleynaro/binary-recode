# Trace Analysis Service Implementation

## Task Statement

In a separate worktree, design and implement a new trace-analysis service under `services` that is independent of any particular trace provider. WinDbg Time Travel Debugging (TTD) is the only provider in this milestone, but the service must use core contracts so other trace formats can be added without moving trace-specific behavior into it. Keep heavy searching, function analysis, basic-block analysis, and statistics collection out of the Win TTD adapter. The adapter should provide a small boundary for supplying executed-instruction events, with appropriate filtering, batching, concurrency, cancellation, and error reporting.

Collect invocation statistics at function and basic-block granularity. Store core statistics in compact, JSON-serializable entities, with rows such as `[[address, call_count], ...]` for large collections, and support JSON deserialization. Add fast set-style operations for large sparse data, at least intersection and subtraction (`A - B`), and define the smallest useful algebraic basis and count-preservation rules. Add tests for contracts/providers, function and BB statistics, JSON round trips and compactness, Boolean operations, edge cases, scale-shaped data, and performance/resource behavior.

Account for binaries with approximately 200,000 functions, 10 million instructions, and 500,000 references, with trace statistics potentially containing over one million keys. The output must support durable file storage and diff testing across captured actions. Prepare a detailed Markdown plan, review and correct it before implementation.

The user later clarified that function-level and BB-level rows have the same address/count shape. A function entry corresponds to the first instruction of its entry basic block, and Boolean operations must be allowed across those result collections. The origin belongs to the analysis result fields; it must not restrict reuse or set algebra.

## Execution Timeline

- 2026-10-26 11:35:01 UTC — Started the task, created the goal, and began the required separate paired worktree workflow.
- 2026-10-26 11:35 UTC — Inspected worktree tooling and confirmed unrelated unstaged changes in the primary checkout; left them untouched.
- 2026-10-26 11:35 UTC — Ran `scripts\\create_agent_worktree.bat trace-analysis-service`; it created backend `C:\RE\wt\trace-analysis-service\\re` and paired frontend checkout in 5.3 seconds.
- 2026-10-26 11:35–11:44 UTC — Inspected core trace-analysis placeholders, TTD callbacks/SDK, service and test CMake conventions, vcpkg modules, and Microsoft's Replay sample. Found no existing statistics collector; existing call-return callbacks are for debugger stepping.
- 2026-10-26 11:44–11:47 UTC — Wrote and reviewed [trace-analysis-plan.md](2026-10-26_11-35-01_trace-analysis-plan.md) before implementation, including provider/service responsibilities, invocation semantics, JSON format, algebra, index/buffer bounds, scale estimates, tests, and known limits.
- 2026-10-26 11:49 UTC — Incorporated the user's address-set clarification: removed granularity from reusable statistics values, retained function/BB origin in the result fields, and planned a generic standalone-set JSON shape.
- 2026-10-26 11:54 UTC — First `build.bat trace_analysis --test` compile found a missing `OperationContext` module import; added the explicit import.
- 2026-10-26 11:54 UTC — The next compile found MSVC C++ module error C2129 from instantiating `nlohmann::json_sax` inside an inline exported module. Re-reviewed the plan and replaced that dependency with an internal schema-specific streaming parser, keeping bounded input memory and strict validation.
- 2026-10-26 11:55 UTC — Focused trace-analysis build and tests passed with compact streaming JSON, concurrent batch aggregation, cross-granularity set algebra, and scale-shaped cases.
- 2026-10-26 11:56 UTC — Initial native TTD adapter build/test passed against the checked-in `.run` fixture.
- 2026-10-26 11:58–12:00 UTC — Reviewed TTD worker lifetime and fixed final partial-batch draining: run-owned buffers are now released after replay; a generation-tagged TLS pointer cache avoids per-instruction locks and stale worker state.
- 2026-10-26 12:00–12:04 UTC — Added module and test READMEs, updated core/service/TTD documentation and port evidence, expanded parser edge cases, and repeated focused validation.
- 2026-10-26 12:04 UTC — Built and tested the TTD target with the Replay SDK disabled in a separate temporary build directory; fallback compilation and preflight behavior passed.
- 2026-10-26 12:05 UTC — Rebuilt and tested the native TTD configuration after shared request validation changed; the fixture tests passed without skipping.
- 2026-10-26 12:06 UTC — Ran direct filtered TTD-provider and one-million-row set-operation tests; both passed.
- 2026-10-26 12:08 UTC — Final review — Checked `git diff --check`, task-local worktree status, module documentation/navigation, all local Markdown links, and the plan/report for stale implementation assumptions.

## Implementation Details

The reviewed design is implemented in this worktree. The domain types and contracts are in [`core/domain/trace_analysis.cppm`](../core/domain/trace_analysis.cppm) and [`core/contracts/trace_analysis.cppm`](../core/contracts/trace_analysis.cppm). The core exposes one `TraceInvocationStatistics` address/count type with an image SHA-256; function and BB results use this same type, and no granularity tag blocks mixed Boolean operations. Addresses are image-relative RVAs, sorted and unique, with positive `uint64_t` counts.

The new independent service is documented in [`services/trace_analysis/README.md`](../services/trace_analysis/README.md):

- [`trace_analysis_service.cppm`](../services/trace_analysis/trace_analysis_service.cppm) validates the catalog, maps provider batches to function-entry and BB-leader rows, counts concurrent events using aligned atomic references, and performs linear merge operations. Its optional page-bucket lookup is capped at 32 MiB and falls back to binary search; it never retains the full trace event list.
- [`trace_analysis_json.cppm`](../services/trace_analysis/trace_analysis_json.cppm) writes compact `v/i/f/b` analysis JSON and a standalone generic `v/i/r` set format. Stream APIs parse/write without a DOM or input-sized temporary string; the parser uses a fixed 64 KiB read buffer. Parsing rejects unknown/duplicate fields, invalid versions, malformed rows, unordered/duplicate addresses, zero counts, overflow, and trailing content.
- `difference(A,B)` and `intersection(A,B)` preserve A's counts; `set_union(A,B)` uses the maximum count for overlapping addresses. All require the same image SHA-256 and support mixing function and BB-origin rows. Symmetric difference can be derived from union/intersection; complement requires a finite universe and is not defined here.
- [`tests/trace_analysis_tests.cppm`](../services/trace_analysis/tests/trace_analysis_tests.cppm) covers fake providers, entry-hit semantics, duplicate normalization, concurrent batches, cancellation/errors, cross-origin operations, JSON, and one-million-row operations.

The provider contract allows concurrent, out-of-order bounded batches of raw executed instruction addresses. [`services/debugger/win_ttd/trace_analysis_provider.cppm`](../services/debugger/win_ttd/trace_analysis_provider.cppm) owns only a dedicated TTD Replay cursor, executable-range execute watchpoints, 16,384-address batches (128 KiB per worker), cancellation, and error/timing translation. TTD segment callbacks flush partial buffers; a final drain after `ReplayForward` prevents losing worker tails. Function/BB mapping, counting, JSON, and Boolean operations stay in the generic service. [`trace_analysis_provider_tests.cppm`](../services/debugger/win_ttd/tests/trace_analysis_provider_tests.cppm) validates streaming against the repository fixture.

Build registration is in [`services/trace_analysis/CMakeLists.txt`](../services/trace_analysis/CMakeLists.txt), [`services/CMakeLists.txt`](../services/CMakeLists.txt), the TTD service CMake, and root [`build.bat`](../build.bat). Focused commands are `build.bat trace_analysis --test` and `build.bat ttd_replay --test`. Documentation was updated in the core domain/contracts, service indexes, TTD README, and TTD port-evidence page. No RPC or frontend path was added.

## Problems and Resolutions

- The primary checkout had unrelated working-tree changes. Created the required paired worktree with the repository script and made all task edits only under `C:\RE\wt\trace-analysis-service\\re`.
- The first focused build failed at `trace_analysis_service.cppm` because the service used `OperationContext` without importing its module. Added `import recode.core.contracts.operation;`.
- The second focused build failed with MSVC C2129 in `nlohmann::json_sax`, whose inline template referenced a library-internal static helper unavailable to consumers of the exported C++ module. Rather than mask that API defect by adding a header include to each consumer, replaced it with a fixed-buffer schema-specific streaming parser and removed the service's JSON-library link dependency. Added tests for field reordering, whitespace, ASCII escapes, duplicate keys, malformed escapes, trailing commas, truncated documents, leading zeros, exponents, and uint64 overflow.
- A TTD lifetime review found the final worker segment might not receive a continuity callback, and TLS event buffers could outlive the scan. Changed storage to run-owned buffers, a generation-tagged TLS cache, per-segment flushing, and a post-replay final drain.
- Two exploratory `rg` commands using PowerShell wildcard path arguments (`services/*/CMakeLists.txt` and `core\\*.cppm`) failed because PowerShell did not expand those paths for ripgrep; reran the inspections against explicit files. Each failed in under a second and did not affect code or validation.
- One broad `apply_patch` attempt did not match the source context after earlier edits; reapplied the change by replacing the parser module in a clean patch.
- CMake emitted line-ending warnings for the two rewritten core `.cppm` files (`LF will be replaced by CRLF`); builds and `git diff --check` passed. No runtime/test failure remains.

## Validation

- `scripts\\show_project_paths.bat` — passed; identified the primary backend and frontend checkouts.
- `scripts\\create_agent_worktree.bat trace-analysis-service` — passed; paired worktree created in 5.3 seconds.
- `build.bat trace_analysis --test` — run 5 times: first failed after 34.5 seconds on the missing module import; second failed after 12.9 seconds on the C++ module/JSON-library issue; third passed after 14.3 seconds; fourth passed in 2.4 seconds with no rebuild; fifth passed after compiling the fixed-buffer parser and expanded tests in 9.8 seconds. The final CTest run passed the registered `trace_analysis_tests` executable in 0.18 seconds.
- `build.bat ttd_replay --test` — native TTD configuration run 3 times: passed in 13.6 seconds, 10.8 seconds, and 10.6 seconds respectively. The final suite completed in 1.59 seconds.
- `build.bat ttd_replay --test` with `TTD_APIS_PACKAGE_DIR` pointed to a nonexistent SDK and `RECODE_BUILD_DIR` set to a separate temporary path — passed in 42.5 seconds. This compiled and tested the no-SDK fallback without changing the native build cache.
- `win_ttd_tests.exe --gtest_filter=WinTtdTraceInstructionProvider.*` — passed 2 tests in 133 ms; the real fixture test ran and did not skip.
- `trace_analysis_tests.exe --gtest_filter=TraceInvocationSets.HandlesOneMillionRowsWithLinearMergeOperations` — passed the one-million-row intersection case in 25 ms in `RelWithDebInfo` (the command completed in 188 ms).
- `git diff --check` — passed. It reported only expected Git line-ending notices for the two rewritten module files.
- PowerShell Markdown-link check over nine task/module documents — resolved all 123 local links.
- No full-project build, benchmark suite, RPC test, or frontend launch was run. The change is backend-only and the focused service/native/fallback builds cover all modified compile targets. The fixture and million-row test do not measure 10-million-event replay latency or process RSS.

## Performance and Process Reflection

- Total wall-clock task duration was about 34 minutes from 11:35:01 UTC through the final review near 12:08 UTC.
- Estimated time: about 9 minutes on repository/SDK reconnaissance; 3 minutes writing and self-reviewing the initial plan; about 15 minutes implementing, reviewing, and documenting; about 2.5 minutes inside focused builds/tests; the remainder was incremental review and report work. Tool call durations were measured; the activity-category split is an estimate from milestone timestamps.
- `build.bat trace_analysis --test` ran five times, including two useful compile failures and one no-op incremental pass. `build.bat ttd_replay --test` ran four times, including native incremental validation and one isolated fallback build. The extra pass after buffer changes caught integration risks; no full build was repeated.
- The first vcpkg/CMake configure in the task restored cached dependencies and took about 30 seconds including the initial module scan; the separate fallback build took 42.5 seconds including its own configure and core compilation. These setup costs were isolated from later incremental runs.
- The million-row set intersection completed in 25 ms on this host; the TTD fixture streamed its instruction callbacks in about 132 ms. No large-binary replay or peak-RSS measurement was available, so those are not presented as scale benchmarks.
- The implementation's scale estimate uses 16-byte output rows: up to about 163 MiB for 10.2 million function/BB keys, about 78 MiB of source RVAs while rows are formed, a 32 MiB page-index cap, and 128 KiB per active TTD callback worker (8 MiB at 64 workers). The conservative sum is below 282 MiB before vector-capacity slack; the page index and raw worker buffers are allocated after source catalog vectors are released. Worker RAM grows linearly with TTD's scheduler-controlled worker count.
- No agents, frontend/backend conflicts, rebases, or duplicated work occurred. The initial header-only JSON choice cost one compile/review cycle; future C++ module work should validate third-party template ownership early and prefer a schema-native parser or non-inline implementation boundary where appropriate.
- A similar task could be faster by first inspecting the module/linkage rules for header-only dependencies and by keeping a reusable build directory for fallback-provider validation. The dedicated `RECODE_BUILD_DIR` kept that fallback check separate without invalidating the native build.

## Final Outcome

Completed in the paired worktree. The provider-independent service and contracts collect function-entry and BB-leader execution counts using one reusable address/count model; compact JSON stream persistence and deserialization are implemented; subtraction, intersection, and union support same-image cross-granularity sets; Win TTD supplies only filtered raw instruction batches through its Replay API; generic, native-fixture, scale-shaped, and fallback tests pass; module and task documentation are updated.

Known limits: one analyzed image per request; function counts are entry-instruction hits, not call-opcode classification; the TTD adapter emits every executed address in requested executable ranges, so replay work is O(events) even though the Replay engine supplies its internal parallelism; the 32 MiB page index falls back to binary search when dense; and large-trace runtime/RSS have not been measured. No RPC/frontend integration was part of this milestone.
