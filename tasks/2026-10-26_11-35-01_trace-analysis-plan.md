# Plan: Independent Trace Analysis and Function/Basic-Block Statistics

## Goal and Acceptance Criteria

Add a provider-independent trace-analysis service under `services` that collects function-entry and basic-block-entry execution counts, stores the results as compact JSON, reads that JSON incrementally, and supports fast set algebra for diff testing. Win TTD is the first provider. It must supply raw executed-instruction addresses through a small contract; it must not own address-to-function/block mapping, aggregation policy, serialization, or set operations.

Acceptance criteria:

- Core contracts separate the generic analysis service from the trace instruction provider.
- The provider contract streams every matching executed instruction in bounded batches, allows provider-internal parallel delivery, defines callback concurrency and error/cancellation behavior, and accepts bounded executable-address filters.
- The Win TTD provider uses the Replay API's indexed execute-watchpoint path and multi-segment replay callbacks. It does only trace lifecycle, range filtering, event collection/buffering, cancellation, and error translation.
- The generic service maps instruction addresses against caller-supplied analyzed function and basic-block entry catalogs and returns both statistics. No per-instruction project/RPC/SQLite lookup is performed.
- Durable keys are stable across ASLR: rows contain module-relative addresses, while the statistics carry a binary SHA-256 identity.
- JSON is compact and deterministic, with two-integer rows, version/image metadata, strict validation, and stream-based read/write so production callers need not materialize a full JSON DOM/string.
- Difference, intersection, and union run in linear time over canonical sorted rows. Function-entry and BB-entry statistics use the same address/count value type and can be mixed in these operations when image identity matches. Membership is based on key presence; count-preservation rules are explicit.
- Tests cover generic service behavior with a fake provider, real TTD provider replay when the checked-in TTD runtime is available, serialization, malformed input, set operations, concurrency, cancellation, and million-row-scale behavior.
- Documentation describes ownership, semantics, API cost, large-binary estimates, build/test commands, and limitations. The original backend-only phase does not add frontend/RPC; a separate follow-up integrates the service through thin layers.

## Findings from Repository Reconnaissance

1. The existing [`core/domain/trace_analysis.cppm`](../core/domain/trace_analysis.cppm) and [`core/contracts/trace_analysis.cppm`](../core/contracts/trace_analysis.cppm) define only an unused, function-only analyzer shape. There are no service consumers or current statistics collectors.
2. [`services/debugger/win_ttd/win_ttd.cppm`](../services/debugger/win_ttd/win_ttd.cppm) uses `SetCallReturnCallback` for debugger Step Over/Out. Those callbacks are not a generic trace-statistics implementation.
3. [`services/debugger/win_ttd/GHIDRA_PORT.md`](../services/debugger/win_ttd/GHIDRA_PORT.md) already points to Microsoft's `TraceAnalysis.cpp` as the future instruction-profiling extension point.
4. The pinned Replay SDK provides `AddMemoryWatchpoint`, `SetMemoryWatchpointCallback`, `SetThreadContinuityBreakCallback`, `SetReplayProgressCallback`, and `ReplayForward`. Microsoft's sample demonstrates an execute watchpoint across executable addresses, parallel replay segments, per-thread raw event buffering, and bounded progress/segment consolidation. It collects coverage ranges; this task will adapt only its provider-side event-delivery mechanics and keep all statistics logic in ReCode's new generic service.
5. CMake already uses C++23 modules, vcpkg, and GoogleTest; `nlohmann_json` exists for other core payloads, but this service's fixed compact schema does not need a direct dependency on it. `build.bat` has focused modes for TTD and services but no trace-analysis mode.
6. The checked-in TTD replay fixture and tests live in `services/debugger/win_ttd/tests`; test targets skip native replay when the optional API/runtime is unavailable.

Primary API references examined: [Microsoft TraceAnalysis.cpp](https://raw.githubusercontent.com/microsoft/WinDbg-Samples/master/TTD/ReplayApi/TraceAnalysis/TraceAnalysis.cpp), [Microsoft Replay API samples](https://github.com/microsoft/WinDbg-Samples/tree/master/TTD/ReplayApi), and Microsoft's [TTD Calls and Memory query documentation](https://learn.microsoft.com/en-us/windows-hardware/drivers/debuggercmds/time-travel-debugging-object-model).

## Responsibility Split and Contracts

### Core domain and contracts

- Refine `core/domain/trace_analysis.cppm` into provider-neutral value types:
  - `TraceInvocationCount { address, call_count }` where `address` is an RVA and `call_count` is nonzero.
  - `TraceInvocationStatistics` with SHA-256 image identity and sorted unique rows; it has no granularity tag so function and BB statistics are interchangeable address sets.
  - `TraceAnalysisStatistics` with function and basic-block statistics; transient scan counts/timings remain a separate analysis result summary.
  - A request with trace path, image SHA-256, trace-specific image base, half-open executable ranges as RVAs, and analyzed function/basic-block entry RVAs.
- Keep the existing `ITraceAnalyzer` boundary but have the new `services/trace_analysis` implementation own general analysis and receive an `ITraceInstructionProvider` by dependency injection.
- Add `ITraceInstructionProvider` in `core/contracts/trace_analysis.cppm`. Its input carries a trace path and bounded absolute virtual-address ranges to inspect. It streams batches of executed instruction start addresses to an `ITraceInstructionBatchSink`; it returns executed-instruction/segment/timing summary data.
- Provider callbacks may be concurrent and out of trace order; the sink contract states this explicitly. A provider must bound its batch size and honor cancellation. A sink error stops enumeration and is returned without throwing across native callbacks.
- The provider exposes no TTD types. The generic service imports no WinDbg, Windows, or TTD types.

### Invocation semantics

- A function count is the number of executed instructions whose address equals a cataloged function entry. This is the dynamic **function-entry hit** count, the provider-neutral observable equivalent used for call statistics. When the CFG catalog is canonical, a function entry is also the first instruction of its entry basic block, so the function key is the same address as that BB key. It includes recursive, indirect, and tail-call entries when execution reaches the entry instruction. It also counts a trace that begins at that entry; it does not claim to classify the control-transfer opcode. Calls into function interiors and unmodeled/external functions are not counted.
- A basic-block count is the number of executed instructions whose address equals a cataloged basic-block leader. Each dynamic visit to that block's first instruction contributes one hit, including loop back-edges. Instructions within a block do not increase the block count.
- The caller supplies analyzed metadata, so the generic service does not infer function or CFG boundaries. Function and block addresses are RVAs for one selected binary image. The TTD provider receives the matching trace's load base and executable ranges. A caller can analyze other images independently; combining multiple image catalogs into one statistics object is a later extension.
- Addresses are sorted and unique. Duplicate catalog addresses are collapsed by the service; the same address can increment both the function and block statistics if it is both kinds of entry. Unknown executed addresses are ignored. Counts are `uint64_t`; overflow fails the operation instead of producing wrapped output.

## TTD Provider Implementation

Add `services/debugger/win_ttd/trace_analysis_provider.cppm` to the existing Win TTD target and implement `ITraceInstructionProvider` there.

- Create and own a dedicated replay engine/cursor for analysis; do not reuse or move the interactive debugger cursor.
- Install execute watchpoints only for the request's normalized executable ranges. If no ranges are supplied, reject the request rather than silently replaying the whole 64-bit address space.
- Set the memory-watchpoint event mask and replay forward from the trace start. Use the TTD continuity callback to flush the current worker's bounded raw-address batch and the replay progress callback for cancellation/error stop handling.
- Keep one state-owned raw buffer per replay worker, capped at 16,384 instruction addresses (128 KiB at 8 bytes/address); a tiny thread-local generation/pointer cache avoids a lock in the per-instruction hot path. Flush synchronously at capacity and segment boundaries, then flush every worker's final partial batch after `ReplayForward` returns. The run owns/releases all buffers, so no address storage survives a scan and the final segment cannot be lost. Batch delivery may be concurrent and unordered.
- Let the TTD replay scheduler provide its internal parallelism; do not create a second pool or a project-wide in-memory index. The high-frequency native watchpoint callback only appends the executed address, checks a cheap bounded flush threshold, and asks TTD to stop if cancellation/error has been recorded.
- Translate Replay API failures, cancellation, incomplete replay, and sink failures to existing `core::Result` diagnostics. Catch all exceptions at native callback boundaries.
- The provider does not count functions/blocks, sort addresses, query analyzed-project metadata, serialize JSON, or perform Boolean operations.

## Generic Analysis Service and Resource Design

Add `services/trace_analysis` with a generic service module, JSON module, CMake target, focused tests, and comprehensive English README.

- Validate image SHA-256, half-open executable ranges, RVA/base arithmetic, and that all cataloged function/block entry RVAs lie within the executable filter.
- Normalize function and block catalogs to sorted unique RVAs. Prepare output rows with zero counts, then enumerate raw instruction addresses through the provider.
- Use an immutable page-bucket index for event-to-catalog lookup when it fits a 32 MiB budget (at 24 bytes per bucket, at most 1,398,101 populated pages). The index stores function/block row slices per page and reduces each event lookup from a global search over up to 10.2 million rows to a page lookup plus small in-page searches. If the populated-page count exceeds that budget, fall back to direct binary search over the sorted catalogs; this keeps memory bounded and makes the speed/RAM tradeoff explicit.
- Update row counts through aligned `std::atomic_ref<uint64_t>` values because TTD can deliver batches concurrently. Use relaxed atomics; callback order is irrelevant. After replay completes, compact zero-count rows and return sorted canonical vectors. No event list or per-instruction query is retained.
- Catalog normalization costs O(F log F + B log B) to sort and deduplicate unsorted inputs. With a page index, event lookup is O(log P + log Fp + log Bp) per event, where Fp/Bp are target entries on that address page; fallback lookup is O(log F + log B). Set algebra over A and B rows costs O(A+B). Retained memory is O(F+B+P), where P is populated pages indexed (capped at 1,398,101 for the 32 MiB page index). At the planning baseline of 200,000 functions and 10 million instructions, B is at most 10 million; preallocated result rows cost at most about 163 MiB (16 bytes × 10.2 million), request catalogs add at most about 78 MiB while being converted (8 bytes × 10.2 million), the dense page index is capped at 32 MiB, and TTD raw batches use 128 KiB per active replay worker (e.g. 8 MiB at 64 workers). Thus the conservative application-owned upper bound is below 282 MiB at the stated 64-worker example before vector capacity slack; catalog buffers are released before page-index creation and replay. The fallback adds no page-index allocation. Actual private bytes and large-trace replay runtime were not measured on the available fixture. No SQLite projection or persistent index is added.
- Cost: O(E × lookup) time for E executed instruction events and O(F+B+P) retained memory, where F is functions, B is basic blocks, and P is populated pages indexed (capped at 1,398,101 for the 32 MiB page index). At the planning baseline of 200,000 functions and 10 million instructions, B is at most 10 million; preallocated result rows cost at most about 163 MiB (16 bytes × 10.2 million), request catalogs add at most about 78 MiB while being converted (8 bytes × 10.2 million), the dense page index is capped at 32 MiB, and TTD raw batches use 128 KiB per active replay worker (e.g. 8 MiB at 64 workers). Thus the application-owned peak working set is estimated below 282 MiB at the stated 64-worker example before vector capacity slack; catalog buffers are released after conversion. The fallback adds no page-index allocation. These are defensible bounds for the selected structures; actual private bytes and replay runtime will be measured on available fixtures. No SQLite projection or persistent index is added.
- Full trace replay is a bulk operation and may take longer than the user-facing RPC 3-second limit. This change adds no RPC; any later RPC integration must enqueue it through the existing background task queue and return an operation identifier.

## JSON and Set Algebra

### JSON format and large-file behavior

Use a versioned compact document with image identity once and two-number rows:

```json
{"v":1,"i":"<64 lowercase SHA-256 hex>","f":[[4096,3],[8192,17]],"b":[[4096,3],[4104,3]]}
```

- `f` means function-entry hits and `b` means basic-block-entry hits in a complete analysis result. A standalone generic set (including a Boolean-operation result) uses `{"v":1,"i":"<64 lowercase SHA-256 hex>","r":[[address,count],...]}`. Both are `address -> count` collections; granularity is a label supplied by the containing analysis result, not a restriction on the reusable set type. Addresses are image-relative RVAs; counts are unsigned JSON integers. No row repeats names, image IDs, or field names.
- `write_statistics(std::ostream&, ...)` writes compact JSON directly from sorted vectors. `read_statistics(std::istream&)` uses a bounded-state schema-specific streaming parser and appends validated rows without constructing a document DOM. String helpers are convenience APIs; files can be streamed through standard file streams.
- Version 1 requires `f` and `b` for a complete analysis document or `r` for a standalone set, a valid image digest, exactly two unsigned integers per row, strictly increasing addresses, and positive counts. Reject unknown/duplicate fields, floats, negatives, duplicate/unsorted keys, unsupported versions, malformed/trailing JSON, and values outside `uint64_t`.
- Each compact JSON row uses 5–43 bytes for `[address,count]` before the row separator (up to 44 bytes for non-final rows when both uint64 values use 20 digits); the exact size depends on decimal digit counts. Therefore one million total rows occupy about 5–44 MB plus the short document header, and 10 million rows about 50–440 MB. Stream output avoids a second full-size JSON string; input parsing retains only output rows plus a fixed 64 KiB read buffer, not a DOM duplicate. No temporary disk index is required.

### Boolean operations

Implement direct linear merge functions for `difference(A,B)`, `intersection(A,B)`, and `union(A,B)`. Each operation requires matching image SHA-256 but deliberately does not require matching function/BB origin. The returned value is a generic address set; source granularity is only the meaning attached to the `functions` and `basic_blocks` fields of a newly analyzed result. Membership is defined by address presence (all canonical counts are positive), not by comparing counts.

- Difference and intersection preserve A's `call_count` for retained rows.
- Union keeps keys from either input; on overlap it records `max(A.count, B.count)` so membership and merged metadata are deterministic and union remains commutative.
- Time is O(|A|+|B|), result memory O(|output|), and no hash table or project scan is needed. A function-entry set can be intersected with or subtracted from a BB-entry set directly because both are `address -> count` rows. Symmetric difference can be derived from union minus intersection. Complement is not provided because there is no finite universe in the request.
- With two one-million-row inputs and a one-million-row output, raw vector storage is about 48 MB (16 bytes/row) plus allocator slack; inputs are borrowed and remain immutable.

## File-Level Implementation Sequence

1. Update this plan with completed findings, exact API shapes, baseline estimates, and review checklist. Do not code until the checklist is complete.
2. Update `core/domain/trace_analysis.cppm` and `core/contracts/trace_analysis.cppm` with compact statistics/request/summary types and the provider/sink contract.
3. Add `services/trace_analysis/CMakeLists.txt`, `trace_analysis_service.cppm`, `trace_analysis_json.cppm`, tests, and `README.md`; register it in `services/CMakeLists.txt` and focused `build.bat trace_analysis` mode.
4. Add `trace_analysis_provider.cppm` to `services/debugger/win_ttd`; implement replay setup, bounded concurrent raw-event batches, filters, cancellation, and result/error translation only.
5. Extend Win TTD tests with a real-fixture provider test and update `services/debugger/win_ttd/README.md` and `GHIDRA_PORT.md` to replace the future-profiling note with the implemented responsibility split.
6. Run `build.bat trace_analysis --test`, then `build.bat ttd_replay --test`. Use only the focused commands unless compile/test evidence requires broader checks.
7. Record exact commands, durations, outcome, test count, available limitations, and measured/estimated scale costs in the execution report. Review `git diff` for accidental changes before finalizing.

## Validation Matrix

- **Core/service correctness:** fake provider emits known instruction batches; verify function-entry hits, basic-block hits, duplicate normalization, unknown-address behavior, overlapping function/block entry, empty trace, filter construction, cancellation, source errors, and concurrent batch counts.
- **JSON:** exact compact bytes for a small fixture, round trip for function and BB stats, stream read/write, malformed fields/types/versions/ordering/duplicates/zero/overflow/trailing content, and a large row-array case without DOM parsing.
- **Algebra:** empty and disjoint/intersecting sets, count semantics, source compatibility failures, derived symmetric difference, address zero and `UINT64_MAX` keys, and one-million-row linear operations.
- **TTD adapter:** open the checked-in `.run`, stream non-empty executed-instruction batches through the provider, enforce the requested code range when supplied, exercise bounded cancellation, and verify provider builds without native TTD support.
- **Original backend phase:** `build.bat trace_analysis --test` and `build.bat ttd_replay --test`. The follow-up also runs `build.bat rpc --test`, focused frontend validation, and the paired ready-mode VS Code launcher.

## Risks and Mitigations

- Function-entry execution is a provider-neutral observable proxy for a call; it intentionally does not decode the initiating CALL or classify all transfers. The semantics are explicit in API/docs and tests.
- Trace gaps, incomplete traces, synthetic instructions, and non-executable address spaces may mean not every static catalog key appears. Unknown addresses are ignored; trace/provider failures are not returned as successful partial statistics.
- The native watchpoint callback is extremely frequent. It performs only address append and bounded-batch delivery; generic analysis runs on bounded batches, has no per-event allocation, and uses a page-local lookup when that index fits the 32 MiB budget.
- TTD's maximum internal worker count is SDK-controlled and not set through the pinned API. Per-worker batch memory is fixed at 128 KiB and documented as linear in concurrent replay workers; validation will record the actual test host's scale where available.
- Multi-module aggregation, symbol/PDB-based function discovery, and dynamic boundary discovery are not part of v1. The caller supplies a catalog for one binary image; the provider is format-independent at its contract boundary.
- Huge JSON convenience strings can duplicate memory by design; production file callers should use stream APIs. Parser output itself necessarily retains the resulting statistics rows.
- No representative 200k-function/10m-instruction real trace fixture is currently checked in. Unit tests will use scale-shaped synthetic inputs, while TTD integration verifies real callback delivery on the existing fixture; large-trace performance remains estimated unless a suitable local trace is present.

## Plan Self-Review and Corrections Before Implementation

The research draft had several design gaps; they are resolved here before coding:

1. **Provider/service boundary was initially too vague.** The final contract makes the provider emit only bounded batches of raw executed instruction addresses; mapping, aggregation, JSON, and algebra live in the independent service. The provider's run-owned per-worker buffers are explicitly mechanical back-pressure, not analysis.
2. **Raw absolute addresses would make durable diffs unstable under ASLR.** The model now stores RVAs with a SHA-256 image identity and passes the trace-specific load base separately to the provider.
3. **Counting function-call callbacks alone cannot cover basic blocks and does not port to other providers.** The service instead counts function-entry and BB-leader instruction hits from one provider-neutral execution stream and documents the exact observable semantics.
4. **A full sorted in-memory event list or per-row lookup/query would either grow with trace length or violate latency requirements.** The provider streams fixed-size batches; the service keeps only bounded lookup structures and output counters. No SQLite/RPC query occurs per instruction.
5. **A full DOM serializer/parser would add an avoidable duplicate allocation for million-row files.** The final plan requires direct stream output and streaming input, with compact versioned arrays and strict canonical validation. During implementation, MSVC module compilation exposed that instantiating the header-only `nlohmann::json_sax` parser from an inline exported module leaked a library-internal static helper reference to module importers (C2129). The plan is corrected to use a small schema-specific streaming parser instead; this avoids a DOM, keeps the module API self-contained, and removes the service's JSON-library dependency. Recheck arbitrary field order, whitespace, malformed escapes/tokens, integer overflow, duplicates, and trailing content.
6. **A naïve global hash index could consume several hundred MiB.** The final plan uses a page-local lookup capped at 32 MiB and falls back to sorted lookup when the executable span is unusually large. Output-row and per-worker buffer costs are explicitly bounded/estimated.
7. **Set operation counts and function/BB compatibility were ambiguous.** The final plan defines membership by address, retains A's counts for A-filtering operations, uses max count for union overlaps, and allows cross-granularity operations while requiring the same image identity.
8. **The trace workflow could be mistakenly added to a synchronous RPC.** The final scope adds no RPC; future integration must use the background task queue because full-trace scans can exceed three seconds.
9. **A second memory pass found the request address vectors coexist briefly with prepared result rows.** The estimate was corrected to include about 78 MiB of input RVAs at baseline, for an estimated application-owned peak below 282 MiB at the documented 64-worker example, before vector capacity slack.
10. **The user clarified that function and BB results are interchangeable address sets.** Granularity was removed from the reusable statistics value; only the analysis result's `functions` and `basic_blocks` fields describe origin. Boolean-operation results are generic sets and can be serialized independently.
11. **A review of TTD worker lifetime found that final partial batches need an explicit drain.** Worker buffers are now owned by one replay invocation and referenced through a single-entry TLS cache; all buffers are flushed only after `ReplayForward` returns. This prevents losing the final worker tail and avoids retaining per-run event buffers in persistent TTD worker threads.

## Plan Review Checklist

- [x] Exact existing trace-analysis state and TTD fast path located; current code vs future feature distinguished.
- [x] Existing module/build/test/JSON conventions incorporated.
- [x] Function-entry and basic-block hit semantics defined precisely, including known omissions.
- [x] Provider owns only TTD access/event delivery; generic service owns mapping, counts, JSON, and set operations.
- [x] Streaming, fixed batch size, concurrency, cancellation, per-worker memory, and final-buffer draining are defined.
- [x] Compact versioned JSON schema, validation policy, and large-file behavior are specified; a compiler-discovered module-boundary hazard is addressed with an internal streaming parser.
- [x] Difference/intersection/union semantics and complexity are specified.
- [x] Baseline time/RAM/disk costs and an index budget/fallback are stated.
- [x] Focused build/test commands and native fixture strategy are identified.
- [x] Self-review weaknesses were corrected before implementation begins.

## Follow-up Plan: RPC and VS Code Workflows

The user extended the scope after the provider-neutral service plan was reviewed: expose collection and operation-plan execution in `recode/traces`, while keeping all trace parsing, persisted-statistics JSON parsing, set evaluation, and output writing in backend services.

1. Add three typed RPC methods: `traceAnalysis/collect`, `traceAnalysis/executePlan`, and `traceAnalysis/task`. Admission/status stay bounded; one backend worker serializes long trace replay and AST evaluation, limits pending/retained task records, cancels project-scoped collection when the project closes, and lets project-independent AST plans finish.
2. For collection, validate a finalized `.run` under the active project's `recode/traces`, ask for `function` or `bb` from VS Code, and write `stats-<granularity>-<trace-stem>.json` beside the trace. Both origins remain the same address/count set and operations may mix them when image identity matches.
3. Create `.trace-ast.json` files beside traces and add a context command to run them. The compact v1 grammar supports a `file` leaf, a directory or glob `files` group, and nested `diff`, `intersect`, and `union`; relative paths resolve from the AST directory, and omitted output defaults beside the plan. `diff` is binary; `intersect`/`union` may reduce grouped inputs.
4. Keep extension code to selection, save/open behavior, one-second progress polling, and bounded DTO validation. Keep RPC code to validation, queue admission/status, and service delegation. The backend service remains responsible for AST deserialization, glob expansion, set algebra, and atomic output writing.
5. Add focused frontend and RPC/service tests, update both module READMEs and the RPC API reference, run focused builds/tests, check both worktree diffs, and launch `pnpm run dev:extension:real:ready` from the paired frontend checkout.

Follow-up self-review addresses likely gaps: unsaved AST editor content must be saved before backend execution; queued tasks must be polled at a fixed interval to avoid a busy loop; plans must not be cancelled on unrelated project close; and the operation DTO must not embed large statistics arrays. Collection remains project-bound while plan execution remains usable without an open project. RPC admission/status cost is independent of binary scale; worker cost is proportional to the selected trace/catalog or expanded statistics inputs and stays off the interactive request path.

## Review Decision

The plan was rechecked after the first service build exposed an MSVC C++ module incompatibility in the JSON-library SAX template and after a later TTD callback review identified the final-worker-buffer edge case. The adjusted streaming parser keeps the same bounded memory and strict schema guarantees; the invocation-owned buffers guarantee a final drain and release; both decisions are reflected in implementation and validation. This corrected plan remains consistent with the user's independence, Win TTD-only provider for now, function and basic-block detail, compact durable JSON, cross-granularity set operations, and required tests; with repository C++/CMake/vcpkg/module conventions; and with `AGENTS.md` scale, bounded-memory, and RPC guidance. Continue implementation under this corrected plan.
