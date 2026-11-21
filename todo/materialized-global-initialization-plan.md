# Plan: Binary-Initialized, Linkable Materialized Globals

## Goal

Materialized C++ must reproduce the initial contents of recovered global objects from the project’s mapped binary memory. The declared type determines how those bytes are interpreted. Pointer values must be rebound to the corresponding function or data object in the generated program so the linked executable points into its own image, rather than retaining a stale address from the source binary.

The work supports the larger ReCode goal: turn analyzed binaries into readable C++ that compiles, links, starts with the correct global state, and can be run. The first concrete case is the `engine::Ped::vftable` at `0x14000c348` and the constructor `FUN_140001ED0`.

## Current State and Evidence

- [`GeneratedGlobalSymbol`](../core/domain/generated_global_symbol.cppm) carries a global’s stable ID, name, type ID, address space, address, and extent. It does not carry initial bytes or a resolved initializer.
- [`GeneratedSourceTextBuilder::render_global_file`](../services/source_materialization/src/text_builder.cppm) renders global declarations as `inline <type> <name>{};`. It can include the global’s generated type headers, but it has no initializer value or dependencies on target functions/data.
- Runtime already has the project’s typed symbols/catalog in [`backend_source_rpc_globals.cppm`](../runtime/rpc/backend_source_rpc_globals.cppm), bounded reads of mapped project memory through [`ProjectSession::read_project_memory`](../runtime/project/project_session.cppm), and address-aware [`Reference`](../core/domain/reference.cppm) rows. [`IProjectQuery::references_from_pages`](../core/contracts/project_query.cppm) already reads bounded outgoing-reference pages for a batch of exact source addresses, backed by existing SQLite source/target indexes. Imported initialized blocks are represented as memory regions and stored bytes; see [`MemoryRegion`](../core/domain/memory_region.cppm). The core domain also has loader-neutral [`Relocation`](../core/domain/relocation.cppm) facts.
- The checked-in analysis report for [`FUN_140001ED0`](../tests/integration/reports/native-function-report-generation/FUN_140001ED0.md) already renders `engine::Ped::vftable`, while the user sees a raw `0x14000c348` in the migration profile. This means the work must first locate the divergence in the migration data/artifact/materialization path and preserve the existing analysis-profile behavior. A broad text replacement of numeric literals would be unsafe.
- The read-only source build currently treats global headers as inline definitions and compiles them directly; see [`recode_materialized_sources.cmake`](../sdk/patch/recode_materialized_sources.cmake). That build path must change if definitions move to generated translation units.

## Design Principles

1. **Binary bytes are authoritative for value; the current type is authoritative for interpretation.** Never infer an initializer from a variable name or use `{}` merely because the bytes were not passed to the renderer.
2. **Resolve addresses into the reconstructed program.** For a pointer into a recovered function/global, emit a reference to the generated declaration so the linker supplies the new address. Do not preserve the source binary’s absolute VA when the target belongs to the recovered image.
3. **Use identity and address facts, not names alone.** Resolve through stable function/global identities and address-space-aware indexes. Use the project’s current source-facing name only after identity resolution.
4. **Fail visibly on incomplete knowledge.** Preserve compileable output where possible, but record a typed diagnostic and mark the initializer incomplete when bytes, layout, target identity, or pointer compatibility cannot be established. Strict executable validation must reject unresolved required initializers instead of silently substituting null or zero.
5. **Keep initialization static and deterministic where possible.** Prefer C++ constant initializers and link-time relocations. Use generated startup fixups only for cases that cannot be represented as a valid static initializer, and only with a proven ordering contract before recovered entry code executes.
6. **Recompute from current revisions.** Initializer output depends on memory contents, type/layout, symbol identity/name, function signature, and generated file ownership. A type edit must not reuse an initializer rendered for an earlier type.
7. **Do bounded work.** Resolve and render one requested global shard at a time, batch address lookups, and keep only that shard’s bytes/IR in memory. Project opening must not enumerate all globals or read the entire data image to prepare initializers.

## Recommended Architecture

```mermaid
flowchart LR
    B[Mapped binary bytes and relocation facts] --> R[Runtime: bounded global snapshot]
    T[Current type graph] --> R
    A[Indexed function and global address lookups] --> R
    R --> P[Source service: typed initializer plan and diagnostics]
    P --> H[Global declaration headers and source maps]
    P --> D[Per-shard global definition translation units]
    H --> G[Materialized project build]
    D --> G
    G --> X[Compile, link, initialize, and run]
    M[Type, symbol, function, or memory change] --> I[Source impact index and task queue]
    I --> R
```

### Runtime snapshot and address resolution

Extend the bounded source-materialization input with an immutable initializer snapshot for the requested shard. It should contain only the facts required by the pure renderer:

- stable global ID, current type ID/revision, address space/address, storage size, and whether the range is initialized/file-backed;
- a bounded byte window for each selected global (or chunked access for a large object), plus the byte order, pointer width, and image/relocation context from the active compiler specification and loader;
- the current type closure, including array extent/element type, aggregate field offsets/bit ranges, enum representation, pointer target type, and function-definition signature;
- outgoing reference rows from each typed pointer-slot address, retaining source/target spaces, target entity, kind, origin, primary flag, location kind, external status, and provenance;
- resolved targets for pointer slots, keyed by their slot offset and expected pointer role, with a stable function/global/external identity and optional interior-object offset;
- source ownership/header paths needed for the referenced target declarations, and a diagnostic when resolution is partial or ambiguous.

Walk the selected type graph to find pointer storage slots and batch their exact addresses through IProjectQuery.references_from_pages; page beyond its 64-row per-source limit when needed. Treat a suitable reference originating at that typed slot as the primary destination evidence. Prefer its stable target_entity; otherwise resolve its target address through indexed function-entry/global-range lookups. This reuses the existing reference projection and avoids a new per-pointer query or a project-wide xref map. Filter by slot address, typed pointer role, address space, ReferenceKind, ReferenceLocationKind, ReferenceOrigin, source_reference, and provenance so an instruction’s read/call XREF to the same object is never mistaken for stored pointer contents. Use primary and explicit user/imported provenance to arbitrate multiple rows; conflicting equally credible rows are an error, not a name-based tie-break.

Read the selected global’s bytes using the existing project-memory path as the value source for scalars and as a consistency check for pointer slots. Normalize them with relocation facts before comparing them with a reference target; a reference may identify the intended symbolic destination even when the stored bytes reflect a loader-applied base relocation. If a reference row directly identifies the target entity, use that identity to emit the address expression. When no suitable slot reference exists, fall back to decoding pointer-width bytes and exact indexed address lookup. If reference and normalized bytes disagree, retain neither arbitrarily: report stale/inconsistent evidence and mark the initializer incomplete. Preserve address-space identity and apply loader addend rules. Use names only for presentation after identity is resolved.

If a slot’s type is an ordinary object pointer, prefer a compatible data object; if it is a function pointer, resolve a compatible function declaration. For opaque pointer types, combine slot references, relocation/value evidence, and exact indexed symbols; if function and data interpretations remain possible, report ambiguity rather than guessing. Resolve known imported functions only through the existing imported-API model or another explicit external-symbol contract.

### Typed initializer planning

Add a pure service-level initializer planner/lowerer in `services/source_materialization`. Keep runtime queries and project lifecycle out of that service. The planner consumes the bounded snapshot and emits a structured initializer tree plus dependency records and diagnostics; a separate formatter produces C++ tokens. Keep recursive type traversal cycle-safe and validate every read against the global extent and child layout.

Interpret values as follows:

- **Integers, booleans, and enums:** decode the exact width and signedness in target byte order. Use an enumerator when the value matches one exactly; otherwise use a cast to the declared underlying type/value so the source remains valid.
- **Floating-point values and arrays:** decode according to the declared element type, not an integer-width guess. Preserve exact finite values, negative zero, infinities, and NaN bit patterns; test emitted values by comparing their stored bytes after execution. A `float[4]` is four float elements, not one 128-bit integer.
- **Arrays:** walk declared element count and stride. Respect flexible/unknown-bound arrays and do not read past the known storage extent. If a bound is unavailable, preserve available bytes only with an explicit incomplete-layout diagnostic.
- **Structures and nested aggregates:** recurse by field offset and size, including arrays of structures and pointers nested several levels deep. Do not interpret padding bytes as fields. Preserve recovered overlapping/union layouts and bitfields; select an active union member only when evidence makes it unambiguous, otherwise use a compiler-verified raw representation or mark the value unresolved.
- **Pointers:** emit `nullptr` for a verified zero value. Emit `&qualified_function` for a resolved function target and an address expression naming the resolved global or exact subobject for a data target. For interior references, prefer a path such as an array element or field when the current type graph proves that path; otherwise use a checked byte-offset expression that the selected C++ compiler accepts as static initialization. Never emit a stale original-image VA for an in-image target.
- **Zero-fill and missing data:** distinguish zero-initialized storage (for example, a loader-created zero-fill region) from a readable initialized data range. A proven zero-fill object may use value initialization. A declared initialized object whose bytes are unavailable or short must produce a diagnostic, not silently become `{}`.
- **Unsupported or ambiguous bytes:** retain a byte-exact fallback only where the C++ object representation and generated type layout make it valid. Otherwise mark the initializer unsupported and prevent strict executable validation from claiming success.

Function pointer targets need the exact generated function declaration included by the definition unit. Require a compatible emitted function-pointer signature and calling convention. When the signature does not match, generate an ABI-safe adapter only when it can be proved behavior-preserving; otherwise emit a diagnostic. Do not hide a mismatch behind an unchecked cast.

### C++ artifact layout

Use declaration headers plus exactly-once definitions:

- Keep `globals/default.h` and the existing shard headers as declaration surfaces, with `extern` declarations and existing `<recode-global>` identity markers for navigation and edits.
- Emit one deterministic `.cpp` beside each global declaration shard, such as `globals/<shard>.cpp`. It includes the declarations and type headers it needs, plus generated function declaration headers for resolved function-pointer targets. Emit each initialized global definition once, with the current value expression.
- Retain stable shard identities and the current 1,000-global shard ceiling from [`GeneratedSourceRepository`](../runtime/rpc/service/source/generated_source_repository.cppm); also impose byte, type-node, pointer-slot, and output-size budgets, because one global may be much larger than the others. If a bounded request exceeds its budget, continue through the existing asynchronous source-refresh/task mechanism instead of blocking an RPC or project-open path.
- Extend generated-source file identity, publication, composition, and build discovery to include these definition units. Map each definition and initializer token back to the owning global or referenced function/global. Ensure F12/Go to Definition can reach the actual generated declaration/definition and Go to Type Definition reaches the emitted type header.
- Keep output ordering and formatting deterministic. Fingerprints must include the current type/layout and memory/relocation revisions, resolved target identities, and emitted include paths.

This split keeps global headers usable by recovered functions without requiring every header consumer to include the function headers needed only by an initializer. It also gives the linker exactly one definition for each global. Update the generated-source CMake target so definition `.cpp` files are compiled and linked in both validation and runnable modes; stop generating duplicate zero-filled storage from parsed headers. Continue compiling headers independently to catch declaration errors.

### Initialization order and runtime fixups

All supported integer/float/aggregate constants and compatible function/global addresses should be emitted as static initializers so the loader performs initialization before recovered code starts. For any expression that requires runtime work, add one explicit generated initializer/fixup routine with a deterministic dependency order. Wire that routine into the generated executable bootstrap in [`recode_materialized_entry.cpp`](../sdk/patch/recode_materialized_entry.cpp) before dispatching recovered entry code. A strict runnable target must reject such fixups if it cannot guarantee they run before any recovered static constructor or entry routine can read the object. Do not rely on unspecified cross-translation-unit initialization order.

## Dependency and Regeneration Plan

Record dependencies for every definition unit on:

- each global identity and the exact memory range/revision supplying its bytes;
- every nested type/field/enum/function-signature identity whose layout or interpretation affected the initializer;
- every referenced function, data global, external symbol, and their emitted declaration paths;
- target ABI/compiler details (pointer width, byte order, calling convention) used to render the expression.

Feed these into the existing source-impact/dependency machinery in [`runtime/decompilation_index`](../runtime/decompilation_index/README.md). Persist a dependency on each pointer-slot source address so replacing/removing its outgoing reference invalidates the initializer even when the bytes are unchanged; if the current dependency taxonomy cannot express that key, add a narrow indexed reference-source facet. A local mutation should enqueue only affected definition/header files and direct include consumers. A memory-byte change invalidates initializers whose address ranges overlap the changed range. A type edit must re-read the same bytes and reinterpret them under the new type. A function/global rename, signature change, or source-owner move must refresh files whose initializer expressions/includes reference it. Preserve generation fencing so an older task cannot publish after a newer type or memory revision.

If implementation requires a new SQLite projection key/index, update the current schema directly. ReCode has no production projects to preserve: do not add migration or dual-format support solely for older development projects. Document the direct project reset/reimport step in the implementation report if the new schema makes an existing development project unusable.

## Implementation Phases

### Phase 0 — Reproduce and classify the migration discrepancy

1. Start the requested `dev:extension:migration` profile using the bundled migration fixture and record its exact project revision, global identity/name/type at `0x14000c348`, data bytes, function artifact revision, and generated global/function files.
2. Compare those facts with the analysis-profile report. Trace whether the numeric vptr originates in low/high P-code, a stale native function artifact, global identity selection, type propagation, source rewriting, or the generated-source cache. Confirm where `__7Ped_engine_6B` gets its canonical `engine::Ped::vftable` spelling.
3. Add a regression that reproduces both profile paths. Repair the layer that drops the symbol identity; do not globally rewrite every integer equal to an image address.

**Exit gate:** migration and analysis agree on the global identity and named vtable reference, while the raw instruction/p-code address remains available as analysis evidence.

### Phase 1 — Contract, bounded memory reads, and target indexes

1. Add the current initializer snapshot/diagnostic contract to `core/domain/source_materialization_input.cppm` and the result/dependency contract to `source_materialization_output.cppm`.
2. Supply initialized bytes and loader/ABI facts through a bounded runtime adapter. Add or reuse indexed, batch lookups for exact function entries and containing global ranges; verify address-space and relocation semantics for both PE loading and GZF migration.
3. Keep the snapshot request shard-bounded. Do not append whole data-section byte vectors to the long-lived global-symbol cache.

**Exit gate:** service tests can be given immutable bytes/types/resolved targets without runtime or database dependencies; runtime can retrieve only requested ranges and target pages.

### Phase 2 — Typed initializer planner and formatter

1. Implement a pure recursive planner and deterministic C++ formatter in `services/source_materialization`.
2. Cover scalar, enum, float, fixed array, nested structure, union, bitfield, null/function/data pointers, interior pointers, zero-fill, and unresolved cases.
3. Add explicit recursion, byte, pointer-slot, and generated-text budgets. Return diagnostics and exact semantic dependencies with the plan.
4. Confirm emitted address expressions compile under the declared C++23/MSVC target, especially for interior and differently typed object pointers.

**Exit gate:** focused service tests prove byte-equivalent output for supported values and predictable errors for incomplete/ambiguous input.

### Phase 3 — Definitions, maps, and build integration

1. Change global declaration headers to `extern` declarations and produce per-shard definition translation units from the same revision-pinned snapshot.
2. Add typed source maps for global definition and initializer reference tokens; maintain stable global IDs and correct function/type navigation.
3. Add definition files to generated-source publication/ownership and source file discovery. Update `recode_materialized_sources.cmake` to compile exactly one definition per global and remove its synthetic zero-storage generation.
4. Add runnable bootstrap support only for the explicitly classified runtime-fixup cases; keep static initializers as the default.

**Exit gate:** a clean migration-fixture build links without duplicate/missing globals, and the generated source index maps declarations, definitions, target references, and types to their actual files.

### Phase 4 — Incremental invalidation and stale-publication protection

1. Persist initializer input dependencies, pointer-slot reference-source dependencies, and include edges for each generated definition file.
2. Wire global byte, type/layout, symbol, function-signature/name, and owner-path changes to the existing source-impact coordinator.
3. Verify bounded fan-out and revision fencing under concurrent edits; avoid rebuilding unrelated global shards or function bodies.

**Exit gate:** editing one global type regenerates that global’s definition and only affected dependents, with the same bytes reinterpreted under the new type.

### Phase 5 — Migration-profile and executable acceptance

1. Under `dev:extension:migration`, regenerate the bundled GZF fixture and verify all selected globals have valid initialization state or explicit diagnostics.
2. Build the strict materialized-source executable with its declared C++23/MSVC configuration. Run a focused harness that checks scalar/array values, nested pointer values, data pointers to generated globals, function-pointer invocation, and constructor/vtable dispatch.
3. Keep compilation, linking, and runtime behavior as separate checks. A successful compile is not evidence that pointer rebinding or startup state is correct.

**Exit gate:** the fixture executable runs the focused checks successfully; unresolved required initializers fail strict runnable mode with source-linked diagnostics.

### Phase 6 — Scale and resource validation

Measure against approximately 200,000 functions, 10 million instructions, and 500,000 references, plus a stress fixture with large global arrays and many pointer slots. Record per-stage latency, peak RSS, temporary bytes, initializer output size, build time, and task fan-out. Inspect `EXPLAIN QUERY PLAN` for target-address and range lookups. Keep memory proportional to one bounded global shard and its pending address batches, not the total data image or total project symbols. Keep read/mutation RPCs under the project’s average 1-second and hard 3-second targets; make larger work asynchronous with task IDs and progress.

## Test Matrix

| Area | Required case | Acceptance evidence |
| --- | --- | --- |
| Migration regression | `Ped` constructor stores the `Ped` vtable | Generated code names `engine::Ped::vftable`; no raw `0x14000c348` remains in that store; generated vtable entries refer to the correct `Ped` functions; matches the Ghidra oracle screenshot and analysis report. |
| Scalar/array | Signed and unsigned widths, booleans, `float[4]`, double array | Compiles and has the same object bytes as the imported memory. |
| Aggregate | Nested struct → array of pointers → struct → `uint32_t*`, padding, bitfields, overlap/union | Correct field offsets and target values; unresolved union/overlap is diagnosed. |
| Pointer targets | Slot reference with target entity/address, null, exact function/global, interior field/element, external import, missing/conflicting reference, ambiguous/unmapped | Uses a suitable slot-originating reference or byte-decoded fallback; validates against normalized bytes/relocations; emits a symbolic address and include or explicit diagnostic. |
| Edits/invalidation | Change a global type, function name/signature, pointer target name, or owner shard | Correct files regenerate; unrelated shards remain byte-identical; changed type reinterprets current bytes. |
| Navigation | F12/Go to Definition from initializer use and function body; Go to Type Definition from declaration | Resolves to the true generated declaration/definition/type files, with maps and compiler configuration present. |
| Executable | Compile, link, enter bootstrap, verify initialized data and call through a recovered function pointer/vtable | Runtime assertions pass before accepting the executable as behaviorally validated. |
| Scale | Large index cardinalities and pointer-dense globals | Indexed plans, bounded request time/RSS/temp disk, no open-time project walk, asynchronous continuation above request budgets. |

Run the focused source-materialization unit suite first (`build.bat source_materialization --test`), then source/runtime integration coverage (`build.bat rpc --test`) and the migration-profile fixture. Finally run the generated CMake/MSVC executable build and the focused runtime harness. Avoid a full GTA-sized reimport for each implementation iteration; use the fixture for feedback and reserve baseline-scale measurements for a deliberate milestone.

## Risks and Decisions to Validate Early

- GZF-imported and PE-loaded images may present relocation-adjusted bytes differently. Normalize pointer values from the active loader’s address/relocation facts and test both paths before finalizing the contract.
- A recovered union’s active field may not be inferable from bytes and type alone. Preserve exact bytes only when the emitted object model proves that representation valid; otherwise make the limitation visible.
- Function declarations may not match the vtable slot type/calling convention. Require signature compatibility or an ABI-safe adapter; never make a cast hide a wrong call target.
- Interior pointers and aliases may point into an object with a different declared type. Prove the generated address expression is a compile-time relocation where possible. If it needs runtime fixup, require an explicit bootstrap order before claiming startup correctness.
- Moving inline globals to `extern` declarations plus definition TUs changes generated source organization and build discovery. Update editable-header behavior, source ownership/maps, standalone header checks, and SDK compilation together.
- Existing source artifacts may be stale relative to current type/memory revisions. Tie every generated definition to a revision fingerprint and regenerate after the migration fixture is imported/refreshed.
- The user’s final goal of running an executable is broader than compiling a library. Keep a strict runnable target and focused behavior harness; distinguish missing OS imports/entrypoint/ABI support from initializer failures.

## Completion Criteria

The plan is complete when implementation produces type-correct initializers from current mapped bytes; all in-image function/data pointers resolve to generated declarations and link-time addresses; vtables use the correct project functions; type and memory edits regenerate only dependent outputs; source navigation follows actual declarations/definitions; strict C++23/MSVC compile and runtime checks pass on the migration fixture; unresolved inputs are diagnosed; and representative-scale measurements meet the project’s latency, memory, disk, and incremental-work constraints.


