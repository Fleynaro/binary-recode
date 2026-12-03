# Ghidra Port Evidence: Undefined Function Coverage

## Original sources studied

The links in this section are relative to the repository root selected by `GHIDRA_SOURCE_DIR` (the original Ghidra
checkout), not to the ReCode checkout.

- [`Ghidra/Features/Base/src/main/java/ghidra/util/UndefinedFunction.java`](Ghidra/Features/Base/src/main/java/ghidra/util/UndefinedFunction.java)
  defines a transient `Function` view. `findFunction` first calls `findFunctionUsingSimpleBlockModel`; only if that
  returns no entry does it call `findFunctionUsingIsolatedBlockModel`. The returned helper object starts with a
  one-address body and does not write a function into the program database.
- [`Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/block/SimpleBlockModel.java`](Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/block/SimpleBlockModel.java)
  defines the basic blocks used by the simple and subroutine models.
- [`Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/block/MultEntSubModel.java`](Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/block/MultEntSubModel.java)
  walks jump/fallthrough destinations and then predecessor sources. A block with no sources or any call source is a
  multiple-entry subroutine entry; when no entry is found it uses the minimum address in the discovered component.
- [`Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/block/IsolatedEntrySubModel.java`](Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/block/IsolatedEntrySubModel.java)
  builds the selected entry's forward jump/fallthrough body and stops when it reaches another entry from the
  multiple-entry model. The model permits code shared between different subroutines.
- [`Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/block/OverlapCodeSubModel.java`](Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/block/OverlapCodeSubModel.java)
  provides the overlapping subroutine-body base behavior used by isolated-entry blocks.
- [`Ghidra/Features/Base/ghidra_scripts/FindInstructionsNotInsideFunctionScript.java`](Ghidra/Features/Base/ghidra_scripts/FindInstructionsNotInsideFunctionScript.java)
  identifies decoded instructions outside all registered function bodies, and
  [`Ghidra/Features/Base/ghidra_scripts/CreateFunctionsFromSelection.java`](Ghidra/Features/Base/ghidra_scripts/CreateFunctionsFromSelection.java)
  skips addresses already returned by `getFunctionContaining` before it creates a function. These scripts are useful
  evidence for the no-existing-owner invariant, but neither is the entry-selection algorithm ported here.
- [`Ghidra/Features/Base/ghidra_scripts/FindUndefinedFunctionsScript.java`](Ghidra/Features/Base/ghidra_scripts/FindUndefinedFunctionsScript.java)
  is a separate heuristic script and explicitly does not guarantee discovery of every undefined function.

## Corresponding ReCode sources

- Graph types and the two entry resolvers: [`src/undefined_function_coverage.cppm`](src/undefined_function_coverage.cppm).
- Analyzer registration and last-priority scheduling: [`../analyzer_builtin.cpp`](../analyzer_builtin.cpp) and
  [`../shared/src/analyzer_manager.cppm`](../shared/src/analyzer_manager.cppm).
- Live function ownership and exact body-overlap checks:
  [`../shared/src/analyzer_context.cppm`](../shared/src/analyzer_context.cppm).
- Persisted function flag and event contract: [`../../../core/domain/function.cppm`](../../../core/domain/function.cppm),
  [`../../../core/events/function_events.cppm`](../../../core/events/function_events.cppm), and
  [`../../../core/events/schema_registry.cppm`](../../../core/events/schema_registry.cppm).
- SQLite projection/index and query-backed category filtering:
  [`../../../runtime/storage/sqlite_projection_store.cppm`](../../../runtime/storage/sqlite_projection_store.cppm),
  [`../../../runtime/storage/sqlite_entity_query.cppm`](../../../runtime/storage/sqlite_entity_query.cppm), and
  [`../../../core/contracts/project_query.cppm`](../../../core/contracts/project_query.cppm).
- Source classification/path and listing presentation:
  [`../../../runtime/rpc/service/source/generated_source_repository.cppm`](../../../runtime/rpc/service/source/generated_source_repository.cppm)
  and the `recode-vscode` checkout's Global Search and Listing components.
- Tests and build registration: [`tests/undefined_function_coverage_tests.cppm`](tests/undefined_function_coverage_tests.cppm)
  and [`CMakeLists.txt`](CMakeLists.txt).

## Transfer status

| Behavior | Status | ReCode mapping and difference |
|---|---|---|
| Simple-model entry selection | **Implemented as a bounded approximation** | Reverse traversal ignores call and indirect-flow edges and selects a reached vertex with no ordinary predecessor. ReCode graph vertices are instruction starts rather than Ghidra `CodeBlock`s, so language-specific block boundaries are not identical. |
| Isolated-entry model fallback | **Implemented as a bounded approximation** | Builds a jump/fallthrough component, marks source-less and call-target entries, selects an entry whose isolated body reaches the candidate, and falls back to the lowest component address when no entry exists. ReCode omits Ghidra's exact source iterator and block model semantics. |
| Priority of the two models | **Implemented** | ReCode tries the simple model first and invokes the isolated model only if the simple model cannot find an entry, matching `UndefinedFunction.findFunction`. |
| Selected-entry reference requirement | **ReCode-specific confidence filter** | When enabled (default), ReCode requires qualifying incoming evidence at the final entry chosen by either block model after resolving and validating the candidate body. Computed call/jump references qualify. Data references qualify only when their source is outside executable RAM memory and is not a decoded instruction (for example, a pointer table in `.rdata`); this also rejects code-derived next-PC values when PE execute metadata is incomplete. Sequential `fallthrough`, direct-flow, and `scalar` references are excluded. A reference to an interior seed is insufficient if the model selected an earlier entry. The local index is checked first; persisted entries are queried through indexed, set-oriented `ProjectQuery` pages for at most 32 targets and 64 references per target per page, continuing until qualifying evidence is found or the target's references are exhausted. This filter is configurable in the analyzer catalog. |
| Reachable body construction | **Intentionally extended** | Ghidra's `UndefinedFunction` object is transient and initially has a one-address body. ReCode stores the discovered instruction extents to give accepted candidates persistent ownership. The strict default entry-reference policy may intentionally leave unrelated decoded padding uncovered. |
| Shared isolated-model bodies | **Implemented with a ReCode ownership guard** | Ghidra's `IsolatedEntrySubModel` / `OverlapCodeSubModel` allow multiple undefined entries to retain a shared cold-code tail. ReCode follows through previously owned undefined instructions, fetches only those missing staged instruction facts from the pinned query, and permits an inferred body to overlap existing undefined bodies. It still rejects an owned candidate entry and any body overlap with a non-undefined function, preserving exclusive ownership for concrete functions. The persisted check uses indexed body ranges and the current function `is_undefined` flag; same-run ownership uses the live body-page index. |
| Function persistence and database integration | **Intentionally different** | The pass writes ReCode domain events and SQLite projection rows; it does not use Ghidra `ProgramDB` or Ghidra runtime classes. The Ghidra helper itself does not persist the transient object. |
| Full residual instruction coverage | **ReCode-specific, policy-bounded** | After semantic candidates, ReCode groups remaining consecutive decoded executable instructions connected by fallthrough. With the default-on entry-reference option, the first instruction of each fallback component must also have qualifying incoming evidence. A component without it remains unowned and is reported as uncovered; this prevents reference-free padding such as a standalone NOP from becoming a function. When the option is disabled, ReCode may persist a low-confidence `coverage-fallback` owner. It remains marked/indexed as undefined because it was created by this uncertain-function pass, even when the entry-reference confidence gate is disabled. Undecoded bytes remain outside the guarantee. |
| Search/listing/source classification | **Implemented in ReCode** | An explicit `undefined` flag separates these functions from internal/import/export categories, is indexed in SQLite, colors listing headers orange, and selects `recode/functions/undefined/...` output paths. These are ReCode presentation and materialization requirements, not behavior of the Ghidra helper. |

## Bounds, invariants, and known limitations

- One candidate graph is capped at 65,536 instruction vertices and 262,144 edges. A graph that reaches either cap is
  discarded rather than creating a partial inferred body; residual coverage may later own the remaining instructions
  if the entry-reference policy permits it.
- Listing and owner lookups are processed in pages of at most 512 addresses, and control-flow reference pages are at
  most 64 references. When complete uncovered staging omits an already-owned undefined instruction, the CFG reads
  that exact instruction through the indexed Listing query; predecessor recovery reads only its at-most-15-byte x86
  look-behind range. This preserves the bounded staging policy instead of hydrating all existing undefined bodies.
- Resolved candidate plans are retained in batches of at most 32 so selected-entry reference checks use bounded
  set-oriented SQLite queries instead of per-candidate queries. Reference pages contain at most 64 rows per target;
  they continue only when a page contains no qualifying entry evidence and more rows remain. At the
  65,536-instruction graph cap, body-start arrays in one full plan batch are bounded to roughly 16 MiB before vector
  and range overhead.
- Existing persisted owners and same-run function bodies are both checked before creation. Exact body ranges, not only
  entry addresses, must not intersect a non-undefined function. Overlap with undefined owners is permitted to reproduce
  Ghidra shared tails; entry addresses remain unique and cannot lie inside any already-owned body. If a candidate would
  cross a concrete body, creation is rejected instead of nesting a function inside it.
- The candidate address list is capped by the 500,000-reference planning baseline (about 4 MiB of raw addresses).
  Peak memory for one graph at both configured caps is estimated at roughly 30–60 MiB including map, vector, and
  temporary endpoint containers; this has not been measured on a maximum-size graph. The containing legacy
  `AnalysisContext` still retains project analysis state, so total process RAM is not bounded by this module alone.
- The default-on selected-entry xref filter ignores sequential fallthrough and scalar-value relations. It also gates
  residual fallback owners: instructions in components without a qualifying entry reference remain uncovered. This
  deliberate exception to the full ownership goal is required to avoid false function records at unreferenced padding.
- This port does not reproduce Ghidra's exact `SimpleBlockModel` instruction grouping, delay slots, external blocks,
  or reference iterator behavior. Those differences can change candidate roots and bodies. Shared tail ownership is
  covered for undefined functions, but concrete-function bodies remain exclusive by ReCode policy. ReCode's tests cover
  the selected rules and known fixtures, not full behavioral equivalence.
- Analysis and persisted search use ReCode's pinned `ProjectQuery`/SQLite projection. No Ghidra `ProgramDB` is linked or
  required. The `undefined` event/index contract is the current development project format; previously created local
  development databases may need recreation when they lack the current projection schema.

## Focused tests and follow-up

[`tests/undefined_function_coverage_tests.cppm`](tests/undefined_function_coverage_tests.cppm) covers ordinary-root
selection while ignoring calls and indirect jumps, rejection of source-less cycles by the simple model, isolated-entry
body splitting at another call entry, shared-tail retention for two entries, LEA-to-RET fallthrough grouping,
undefined-only body sharing with concrete-owner rejection, idempotence, bounded project pages, rejection of persisted
residual coverage without an entry reference, and merging pinned persisted state with same-run instructions/references.
Build and run with
`cmake --build build --target analyzer_undefined_function_tests` and
`ctest --test-dir build -R "^analyzer_undefined_function_tests$" --output-on-failure`.

The next parity improvement, if needed, is to replace instruction-start vertices with a query-backed basic-block
abstraction that follows the target processor's exact flow semantics. This should be evaluated against the Ghidra
fixtures and the no-PDB versus PDB body-range comparison; the current module must continue to enforce unique entries,
exclusive concrete-function ownership, and decoded-instruction invariants.
