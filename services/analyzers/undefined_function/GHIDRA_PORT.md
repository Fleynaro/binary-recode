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
| Reachable body construction | **Intentionally extended** | Ghidra's `UndefinedFunction` object is transient and initially has a one-address body. ReCode stores the discovered instruction extents because its product invariant requires decoded executable instructions to belong to persistent functions. |
| No nested or overlapping function bodies | **Stricter ReCode invariant** | Ghidra's isolated model allows overlapping/shared code bodies. ReCode rejects an inferred candidate if its entry is already owned or any proposed body range intersects an existing function. This avoids nested ownership and preserves one owner per instruction. |
| Function persistence and database integration | **Intentionally different** | The pass writes ReCode domain events and SQLite projection rows; it does not use Ghidra `ProgramDB` or Ghidra runtime classes. The Ghidra helper itself does not persist the transient object. |
| Full residual instruction coverage | **ReCode-specific** | After semantic candidates, ReCode groups remaining consecutive decoded executable instructions connected by fallthrough. These low-confidence `coverage-fallback` owners are persisted as ordinary (`undefined=false`) coverage owners; they guarantee ownership of already-decoded instructions without presenting reference-free one-byte gaps as inferred Undefined Functions. They are excluded from the Undefined search category, orange listing styling, and undefined source directory. Undecoded bytes remain outside the guarantee. |
| Search/listing/source classification | **Implemented in ReCode** | An explicit `undefined` flag separates these functions from internal/import/export categories, is indexed in SQLite, colors listing headers orange, and selects `recode/functions/undefined/...` output paths. These are ReCode presentation and materialization requirements, not behavior of the Ghidra helper. |

## Bounds, invariants, and known limitations

- One candidate graph is capped at 65,536 instruction vertices and 262,144 edges. A graph that reaches either cap is
  discarded rather than creating a partial inferred body; residual coverage may later own the remaining instructions.
- Listing and owner lookups are processed in pages of at most 512 addresses, and control-flow reference pages are at
  most 64 references. Sequential x86 fallthrough predecessors are derived with a 15-byte look-behind when no explicit
  reference exists.
- Existing persisted owners and same-run function bodies are both checked before creation. Exact body ranges—not only
  entry addresses—must not intersect another function. If a body cannot be created without overlap, the analyzer
  reports the uncovered instruction as a creation failure instead of silently nesting it.
- The candidate address list is capped by the 500,000-reference planning baseline (about 4 MiB of raw addresses).
  Peak memory for one graph at both configured caps is estimated at roughly 30–60 MiB including map, vector, and
  temporary endpoint containers; this has not been measured on a maximum-size graph. The containing legacy
  `AnalysisContext` still retains project analysis state, so total process RAM is not bounded by this module alone.
- This port does not reproduce Ghidra's exact `SimpleBlockModel` instruction grouping, delay slots, external blocks,
  reference iterator behavior, or shared-body representation. Those differences can change candidate roots and bodies;
  ReCode's tests cover the selected rules and known fixtures, not full behavioral equivalence.
- Analysis and persisted search use ReCode's pinned `ProjectQuery`/SQLite projection. No Ghidra `ProgramDB` is linked or
  required. The `undefined` event/index contract is the current development project format; previously created local
  development databases may need recreation when they lack the current projection schema.

## Focused tests and follow-up

[`tests/undefined_function_coverage_tests.cppm`](tests/undefined_function_coverage_tests.cppm) covers ordinary-root
selection while ignoring calls and indirect jumps, rejection of source-less cycles by the simple model, isolated-entry
body splitting at another call entry, LEA-to-RET fallthrough grouping, overlap rejection, idempotence, bounded project
pages, and merging pinned persisted state with same-run instructions/references. Build and run with
`cmake --build build --target analyzer_undefined_function_tests` and
`ctest --test-dir build -R "^analyzer_undefined_function_tests$" --output-on-failure`.

The next parity improvement, if needed, is to replace instruction-start vertices with a query-backed basic-block
abstraction that follows the target processor's exact flow semantics. This should be evaluated against the Ghidra
fixtures and the no-PDB versus PDB body-range comparison; the current module must continue to enforce ReCode's
non-overlap and decoded-instruction ownership invariants.
