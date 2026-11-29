# Undefined Function Coverage

This analyzer assigns durable ReCode function ownership to decoded instructions in executable memory that are not
already owned by a function. For reference-supported candidates it uses a bounded control-flow graph to select an
entry with Ghidra's simple-block rule first and its isolated-entry rule second, then persists the reachable body as an
undefined function. A final linear pass groups any remaining consecutive fallthrough instructions into low-confidence
coverage-only function owners. Those residual owners have `undefined=false`: they ensure decoded instruction coverage,
but are not claimed as inferred functions and stay out of the Undefined search category, orange listing treatment, and
undefined source folder. The analyzer does not claim that every executable byte has been disassembled or that every
fallback body matches a source-level function boundary.

## Behavior and algorithm

1. The analyzer runs at `INT32_MAX` scheduler priority. Its event callback only defers work; finalization runs after
   stronger discovery analyzers have completed and created their functions.
2. Candidate entries come from indirect call/jump targets and address-valued data references that point at decoded,
   executable, currently unowned instructions. The persisted-project pass reads these candidates using the pinned
   project query; same-run instructions and references overlay the pinned snapshot.
3. `build_candidate_graph` traverses only executable, unowned instruction starts. It reads instruction and control-flow
   reference pages in bounded batches and derives sequential fallthrough predecessors with an x86 maximum-instruction
   length look-behind. Direct calls mark possible isolated entries but are not traversed into a candidate body.
4. `find_function_using_simple_block_model` performs Ghidra's reverse predecessor walk, ignoring call and indirect
   edges when proving an entry. If it finds no source-less block, `find_function_using_isolated_block_model` builds the
   multiple-entry component, identifies source-less/call-target entries, and selects the isolated body containing the
   candidate.
5. ReCode stores all reachable body instruction extents as the function body. Before the write, context checks reject
   an existing function entry and any exact body-range overlap with persisted or same-run functions.
6. The residual coverage pass walks ordered Listing instructions and groups only adjacent instructions connected by
   fallthrough. It stops at existing owners, terminal flow, discontinuities, or a 64 KiB body limit. These
   `coverage-fallback` owners are stored with `undefined=false`, closing decoded-instruction coverage without putting
   unsupported one-byte gaps into the semantic Undefined Functions category.

The graph uses instruction starts as vertices as a practical approximation of Ghidra `CodeBlock` starts. It does not
reimplement Ghidra's language-specific block construction, delay-slot rules, or overlapping/shared-body model. This
difference is intentional and is detailed in [`GHIDRA_PORT.md`](GHIDRA_PORT.md).

## Resource bounds and persistence

- Persisted Listing scans use ordered batches of at most 512 instructions. Owner and incoming-reference flag lookups
  also use batches of at most 512 addresses; graph reference pages contain at most 64 references.
- One candidate graph is capped at 65,536 instruction vertices and 262,144 edges. A candidate exceeding either cap is
  not partially persisted; the residual pass can still provide a bounded coverage owner.
- Candidate target addresses are deduplicated and retained as a `uint64_t`-class address vector. At the 500,000
  reference planning baseline this is about 4 MiB, excluding vector capacity overhead. The graph is built and released
  one candidate at a time. A graph at both hard caps is estimated to require roughly 30–60 MiB of temporary memory,
  depending on map/vector allocator overhead; this is a conservative engineering estimate, not a measured peak.
- The analyzer does not create a second project-wide instruction or owner map. It does still use the current legacy
  `AnalysisContext`, whose instruction and reference state is proportional to loaded analysis state; this module does
  not claim bounded total RAM for the existing legacy analysis pipeline.
- The persistent `undefined` flag is carried by function snapshots/events and projected in SQLite. The index
  `function_current_by_undefined` supports category filtering without hydrating all function snapshots. At 200,000
  functions the added index is O(function count); its storage cost is expected to be in the tens of megabytes, with
  the exact value dependent on SQLite page density and identifier lengths.
- Project reads are pinned to the current SQLite projection through `ProjectQuery`; the analyzer does not use Ghidra
  `ProgramDB`.

## Module navigation

- Parent analyzer registry, built-in registration, and shared analyzer infrastructure:
  [`../CMakeLists.txt`](../CMakeLists.txt), [`../analyzer_builtin.cpp`](../analyzer_builtin.cpp), and
  [`../shared/README.md`](../shared/README.md).
- This module's build target, dependencies, and CTest registration: [`CMakeLists.txt`](CMakeLists.txt).
- Analyzer implementation, bounded graph model, query traversal, finalization, and coverage fallback:
  [`src/undefined_function_coverage.cppm`](src/undefined_function_coverage.cppm).
- Unit tests for both Ghidra entry-selection algorithms, adjacent LEA/RET grouping, idempotence, overlap rejection,
  pinned-query paging, same-run overlays, and residual fallthrough grouping:
  [`tests/undefined_function_coverage_tests.cppm`](tests/undefined_function_coverage_tests.cppm).
- Function data contract and persistent undefined classification:
  [`../../../core/domain/function.cppm`](../../../core/domain/function.cppm),
  [`../../../core/events/function_events.cppm`](../../../core/events/function_events.cppm), and
  [`../../../runtime/storage/README.md`](../../../runtime/storage/README.md).
- Original Ghidra behavior, port status, tests, and limitations: [`GHIDRA_PORT.md`](GHIDRA_PORT.md).

The implementation depends on `ReCode::AnalyzerShared`, which supplies `AnalysisContext`, project query integration,
the analyzer lifecycle, and telemetry. The test target also uses `ReCode::AnalyzerTestSupport`. Configure the root CMake
build with tests enabled, build `analyzer_undefined_function_tests`, then run
`ctest --test-dir build -R "^analyzer_undefined_function_tests$" --output-on-failure`.
