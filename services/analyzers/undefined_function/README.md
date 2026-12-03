# Undefined Function Coverage

This analyzer finds reference-supported function candidates in executable memory and persists their reachable bodies
as undefined functions. It uses a bounded control-flow graph to select an entry with Ghidra's simple-block rule first
and its isolated-entry rule second. A final linear pass groups residual consecutive fallthrough instructions into
low-confidence coverage-only owners only when the entry-reference policy permits them. With the default strict option,
reference-free components remain unowned; this avoids turning padding bytes into functions. The analyzer does not claim
that every executable byte has been disassembled or that every fallback body matches a source-level function boundary.

## Behavior and algorithm

1. The analyzer runs at `INT32_MAX` scheduler priority. Its event callback only defers work; finalization runs after
   stronger discovery analyzers have completed and created their functions.
2. Candidate entries come from indirect call/jump targets and address-valued data references that point at decoded,
   executable, currently unowned instructions. The persisted-project pass reads these candidates using the pinned
   project query; same-run instructions and references overlay the pinned snapshot.
3. `build_candidate_graph` traverses executable instruction starts that are unowned or owned only by existing undefined
   functions. Concrete-function-owned code remains a boundary. This preserves Ghidra's shared cold-tail behavior when
   a previous undefined function already claimed the tail, while excluding ordinary functions. The graph reads
   instruction and control-flow reference pages in bounded batches. The uncovered-instruction staging intentionally
   omits already-owned code, so when a candidate reaches an undefined-owned node the graph fetches only that node's
   instruction from the pinned `ProjectQuery`; sequential predecessors use the corresponding bounded look-behind
   range. Direct calls mark possible isolated entries but are not traversed into a candidate body.
4. `find_function_using_simple_block_model` performs Ghidra's reverse predecessor walk, ignoring call and indirect
   edges when proving an entry. If it finds no source-less block, `find_function_using_isolated_block_model` builds the
   multiple-entry component, identifies source-less/call-target entries, and selects the isolated body containing the
   candidate.
5. With the default-on `undefined_function_require_entry_reference` option, the analyzer then requires an
   qualifying incoming reference to the exact entry selected above. Computed call/jump references qualify; a data
   reference qualifies only when its source lies outside executable memory and is not a decoded instruction (for
   example, a pointer in `.rdata`).
   Sequential `fallthrough`, direct-flow, scalar, and executable-code data references do not prove a function
   boundary. The latter can represent code that materializes its next PC as data, so it is not independent evidence
   for a new entry. The analyzer checks the current-run index first, then reads persisted references in set-oriented
   SQLite pages of at most 64 rows for batches of at most 32 entries, continuing past non-qualifying rows when
   necessary. An xref to the original interior candidate does not qualify when the block model selected an earlier
   entry. The RPC analyzer catalog exposes this as `requireEntryReference`, and the VS Code dialog lets users disable
   this confidence filter. The same gate applies to the first instruction of a residual coverage fallback. The
   persisted Listing scan already gathers reference-backed starts into a sorted address list, so this adds no
   per-instruction database query.
6. ReCode stores all reachable body instruction extents as the function body. Before the write, context rejects an
   already-owned entry and any overlap with a concrete function. A body may overlap another undefined function's body,
   matching Ghidra's isolated model for shared code. Persisted ownership is classified through a bounded indexed query
   over body ranges and the existing SQLite `is_undefined` flag; same-run owners use the live page index.
7. The residual coverage pass walks ordered Listing instructions and groups only adjacent instructions connected by
   fallthrough. It stops at existing owners, terminal flow, discontinuities, or a 64 KiB body limit. With the default
   strict entry-reference option, a residual component without a qualifying reference at its first instruction is
   deliberately left unowned and counted as uncovered. This prevents padding or isolated bytes from becoming a
   function. If the option is disabled, the analyzer may create a low-confidence `coverage-fallback` owner; it is
   still classified and indexed as an undefined function.
   Trace results distinguish `left_uncovered_without_entry_reference` from actual function-creation failures.

The graph uses instruction starts as vertices as a practical approximation of Ghidra `CodeBlock` starts. It does not
reimplement Ghidra's language-specific block construction or delay-slot rules. Shared bodies are retained only among
undefined functions; concrete function ownership remains exclusive. These differences are detailed in
[`GHIDRA_PORT.md`](GHIDRA_PORT.md).

## Resource bounds and persistence

- Persisted Listing scans use ordered batches of at most 512 instructions. Owner, non-undefined-owner, and
  incoming-reference flag lookups use batches of at most 512 addresses; the two ownership queries use the indexed
  `function_current_by_range_address` ranges, and concrete-owner classification joins the existing current-function
  `is_undefined` flag. Shared undefined-owner instruction reads are limited to addresses encountered in one graph page
  (at most 512); their fallthrough look-behind spans no more than 15 bytes per target. Selected-entry checks use
  set-oriented indexed queries for at most 32 exact entries and pages of at most 64 reference rows, and graph
  reference pages contain at most 64 references.
  Current-run incoming references are resolved from the snapshot index without a query.
- One candidate graph is capped at 65,536 instruction vertices and 262,144 edges. A candidate exceeding either cap is
  not partially persisted; the residual pass can provide a bounded coverage owner only when its entry-reference
  policy permits it.
- A candidate graph is built and released one at a time. Up to 32 resolved function plans are retained only until their
  selected-entry references are checked and their bodies are committed. At the graph vertex cap, the raw body-start
  arrays in one full plan batch are bounded to roughly 16 MiB, plus ranges, vector capacity, and object overhead.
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
- Unit tests for both Ghidra entry-selection algorithms, selected-entry versus interior-candidate evidence,
  default-on filtering, adjacent LEA/RET grouping, idempotence, overlap rejection, pinned-query paging, same-run
  overlays, and residual fallthrough grouping:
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
