# Trace Analysis Service

This C++23 service computes dynamic function-entry and basic-block-entry counts over replayable execution traces. The analysis implementation depends only on portable core values and contracts; it does not name a trace format, debugger SDK, database, RPC, or frontend. The current Win TTD provider streams raw executed instruction addresses into this service.

## Behavior and data

- [`trace_analysis_service.cppm`](trace_analysis_service.cppm) validates the image catalog and executable ranges, maps streamed instruction addresses to supplied function-entry and basic-block-leader RVAs, and returns canonical sorted rows. The same address/count value type is used for both levels, so callers may run Boolean operations across function and BB result sets when their SHA-256 image identities match.
- A function count records each execution of its cataloged entry instruction. A basic-block count records each execution of its leader instruction. When the analyzed CFG is canonical, the function entry and its entry-block leader are the same address and therefore occur in both result collections. These counts are entry hits, not opcode-level call classification.
- The service keeps output rows and an optional page-bucket lookup, not an event history. The lookup is capped at 32 MiB; it falls back to binary search over sorted catalogs when the populated page index exceeds that budget. Counts use relaxed atomic references because provider batches may arrive concurrently and out of order.
- [`trace_analysis_json.cppm`](trace_analysis_json.cppm) writes compact, deterministic JSON to streams and parses the fixed versioned schema incrementally with a fixed 64 KiB input buffer. Complete analysis documents use `{"v":1,"i":"<sha256>","f":[[rva,count],...],"b":[[rva,count],...]}`. Standalone reusable sets use the same metadata and `"r":[[rva,count],...]`. Rows contain only an address and positive count; no DOM or input-sized temporary JSON string is created by stream APIs.
- `difference(A, B)` and `intersection(A, B)` are linear merges over sorted rows and preserve A's counts. `set_union(A, B)` also uses a linear merge and keeps the larger count for matching addresses. Results are address sets; the origin collection does not constrain them. All three require matching image SHA-256 identities. Symmetric difference is expressible as `union(A, B) - intersection(A, B)`; complement is undefined without a finite address universe.

## Module navigation

- Parent service index: [`../README.md`](../README.md).
- Core address/count domain values: [`../../core/domain/trace_analysis.cppm`](../../core/domain/trace_analysis.cppm).
- Provider-neutral analyzer and instruction-batch contracts: [`../../core/contracts/trace_analysis.cppm`](../../core/contracts/trace_analysis.cppm).
- Child [`tests`](tests/README.md) documents fake-provider, JSON, set-algebra, concurrency, and large-set validation.
- Current TTD provider and its native replay tests: [`../debugger/win_ttd/README.md`](../debugger/win_ttd/README.md).
- [`CMakeLists.txt`](CMakeLists.txt) defines `ReCode::TraceAnalysis`, linked to `ReCode::Core` and `ReCode::Std`. These service modules do not import or directly link a trace SDK or JSON library; Core currently links `nlohmann_json` for unrelated payloads.
- [`../CMakeLists.txt`](../CMakeLists.txt) includes this directory in the services build, and [`../../build.bat`](../../build.bat) provides `trace_analysis` as the focused test/build mode.

## Build and validation

From the repository root, run:

```powershell
build.bat trace_analysis --test
```

The Win TTD adapter has a separate build and fixture suite:

```powershell
build.bat ttd_replay --test
```

Those commands use the repository CMake/vcpkg/Ninja workflow and the configured `RelWithDebInfo` default. The generic suite does not require Win TTD or Windows APIs; the TTD suite skips its native cases when the optional replay runtime is unavailable.

## Scale and cost

Catalog normalization costs O(F log F + B log B) to sort/deduplicate function and BB addresses. For E streamed instruction events, page-indexed lookup costs O(log P + log Fp + log Bp) per event (Fp/Bp are candidates on that page); if the index exceeds its cap, lookup falls back to O(log F + log B). Set operations are O(A+B) for A/B rows. The service retains O(F+B+P) state and no per-event history; P is capped at a 32 MiB index. At the planning baseline of 200,000 functions and up to 10 million instructions/basic blocks, output rows can use about 163 MiB and the input RVA catalogs about 78 MiB while they are converted; 64 TTD workers use about 8 MiB of 16,384-address buffers. The conservative application-owned upper bound is under 282 MiB before vector capacity slack at that 64-worker example; catalog vectors are released before page-index creation and replay. The TTD worker count is scheduler-controlled and buffer RAM grows by 128 KiB per active callback worker.

Trace replay is a bulk operation and is not exposed as a synchronous RPC in this change. A future RPC must enqueue it through the background task queue and return a task identifier.
