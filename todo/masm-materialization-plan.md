# MASM Companion Materialization and Executable Fallback Plan

## 1. Objective

Build a compileable low-level fallback alongside the existing C++ materialization. Generate a read-only `.asm` companion for each generated implementation `.cpp`, mirroring the complete physical file: all owned function definitions and any owned initialized global definitions go into one independently assemblable MASM source file with the same base name. Headers do not get assembly companions, and type declarations are out of scope. The current acceptance goal is valid MASM, an assembled object, and successful linking into the declared executable target; runtime correctness and complete behavioral equivalence are later goals.

The base milestone must link a `.exe` from a deliberate mixture of recovered C++ and MASM objects. Running that executable and proving that it behaves like the original are explicitly deferred. Producing text that parses as MASM is insufficient; the generated file must assemble, and its object must link with the selected project target.

## 2. Repository baseline

The current service is already separated from the RPC layer, but its implementation modules currently live directly under `services/source_materialization/src/`, not under `src/cpp/`. The materializer accepts bounded, caller-supplied inputs and does not query SQLite or publish files itself. Runtime owns revision-pinned queries, source-refresh scheduling, artifact caching, generated-file ownership, and publication.

| Concern | Existing code and implications |
|---|---|
| C++ materialization | [`services/source_materialization/src/materialization_service.cppm`](../services/source_materialization/src/materialization_service.cppm), its sibling renderers, and [`core/contracts/source_materialization.cppm`](../core/contracts/source_materialization.cppm). Move/organize this implementation under `src/cpp/` while preserving its service boundary and current behavior. |
| Bounded renderer inputs and outputs | [`core/domain/source_materialization_input.cppm`](../core/domain/source_materialization_input.cppm), [`core/domain/source_materialization_output.cppm`](../core/domain/source_materialization_output.cppm), and [`core/domain/source_materialized_file.cppm`](../core/domain/source_materialized_file.cppm). Current per-file defaults cap input and output at 64 MiB. |
| File ownership and settings | [`core/domain/generated_source.cppm`](../core/domain/generated_source.cppm) stores `.h`/`.cpp` file identity, kind, ordered members, and file settings. Members can be functions, globals, or types; definition membership is the right basis for what a same-file `.asm` must mirror. |
| Function body and instruction facts | [`core/domain/function.cppm`](../core/domain/function.cppm) stores authoritative function body ranges; `instruction_starts` is only a transient cache. [`core/domain/instruction.cppm`](../core/domain/instruction.cppm) carries bytes, decoded operands, mnemonic, display assembly, and flow facts. |
| References and listing reads | [`core/domain/reference.cppm`](../core/domain/reference.cppm) records source, target, target entity, kind, operand index, and primary status. [`core/contracts/project_query.cppm`](../core/contracts/project_query.cppm) exposes bounded listing range pages (up to 512 instructions) and reference batches; SQLite implementations are in [`runtime/storage/sqlite_listing_query.cppm`](../runtime/storage/sqlite_listing_query.cppm) and [`runtime/storage/sqlite_reference_query.cppm`](../runtime/storage/sqlite_reference_query.cppm). |
| Global bytes and pointer evidence | `SourceMaterializationGlobalInitializer` in [`core/domain/source_materialization_input.cppm`](../core/domain/source_materialization_input.cppm) already carries exact bounded bytes, byte order, zero-fill status, pointer width, resolved pointer targets, and diagnostics. The current global initializer planner renders C++ expressions; MASM must reuse the byte evidence, not the C++ expression renderer. |
| Source refresh and publication | [`runtime/rpc/backend_source_rpc_publication.cppm`](../runtime/rpc/backend_source_rpc_publication.cppm), [`runtime/rpc/backend_service_refresh.cppm`](../runtime/rpc/backend_service_refresh.cppm), [`runtime/rpc/backend_source_rpc_function_artifacts.cppm`](../runtime/rpc/backend_source_rpc_function_artifacts.cppm), [`runtime/rpc/service/source/function_artifact_builder.cppm`](../runtime/rpc/service/source/function_artifact_builder.cppm), and [`runtime/rpc/service/source/generated_source_repository.cppm`](../runtime/rpc/service/source/generated_source_repository.cppm). Keep DB access, revision fencing, queueing, and disk writes in runtime; call both renderers from the existing affected-file refresh path. |
| Persistent generated-file state | [`core/events/generated_source_events.cppm`](../core/events/generated_source_events.cppm), [`core/contracts/project_query.cppm`](../core/contracts/project_query.cppm), and [`runtime/storage/sqlite_projection_store.cppm`](../runtime/storage/sqlite_projection_store.cppm) define the current event/query/projection path. A new per-file assembly setting and artifact readiness must follow this path. |
| Frontend File Layout Editor | [`GeneratedSourceFileLayoutEditor.tsx`](../../re-vscode/webview/src/components/GeneratedSourceFileLayoutEditor.tsx) loads `source/file/get` and saves order/group settings through `source/file/layout/set`; [`GeneratedSourceFileLayout`](../../re-vscode/contracts/src/index.ts) currently has no assembly option. Extend this existing editor and shared wire contract rather than adding a separate dialog or global toggle. |
| Read-only generated-source build | [`sdk/patch/recode_materialized_sources.cmake`](../sdk/patch/recode_materialized_sources.cmake), [`sdk/patch/materialized_sources.json.in`](../sdk/patch/materialized_sources.json.in), and [`sdk/patch/build_materialized_sources.bat.in`](../sdk/patch/build_materialized_sources.bat.in) currently select and compile generated C++ and headers for a Windows/MSVC executable. This is the concrete build integration point for choosing a `.cpp` or its `.asm` alternative. |

## 3. Decisions and invariants

1. **One physical implementation file, one active build variant.** A `.cpp` and its `.asm` define the same functions/globals. The build manifest must include exactly one variant for each logical generated implementation file. Compiling both creates duplicate linker definitions.
2. **Generate by default; use a controlled fallback policy.** Add a persisted `generate_masm` file setting whose default is `true` for `.cpp` and `false` for `.h`. Keep this separate from build selection. The intended default build policy is `auto`: compile C++ first and use its MASM companion only when that exact `.cpp` fails compilation and the companion is current and ready. A per-file `cpp`/`masm` override may be used when the user wants to select assembly for another reason; behavioral validation is not required for the base milestone.
3. **File-level fallback first.** A selected `.asm` replaces the entire physical `.cpp`, including every function and data definition owned by it. It is not a per-function override in the first version. This matches the requested one-to-one companion and avoids partial duplicate definitions.
4. **Use the selected image's decoded instructions and exact references.** Read every instruction boundary in each `FunctionSnapshot::body` range from the pinned Listing snapshot. Do not use C++ decompiler output as the assembly source and do not use a project-wide listing scan. Make an explicit policy decision for user-edited Listing overlays: default to the immutable analyzed image for an “original code” fallback, and only generate from an edited overlay when it is an intentional, separately versioned input.
5. **References are semantic evidence, not text substitutions.** Resolve a target by a reference's exact `target_entity` first, then its exact address plus canonical symbol lookup. Do not replace every number in `Instruction::assembly` that resembles an address. Unresolved or ambiguous references remain numeric only when they are proven literal constants; otherwise mark the artifact non-ready.
6. **No generated assembly includes.** Every `.asm` is a standalone MASM translation unit. It may use MASM `EXTERN` declarations and local aliases, but it must not emit `INCLUDE` or depend on a generated header being parsed by MASM.
7. **Fail closed on unsupported compile/link facts.** Report unsupported instruction forms, incomplete bodies, unknown extents, ambiguous symbols, unresolved names, and unsupported relocations. Keep the C++ companion intact and usable. Only mark a MASM artifact compile-ready when its syntax and required link symbols have passed the declared toolchain checks; this status does not promise runtime equivalence.
8. **Pin MSVC name decoration for the base.** Use the project's MSVC decorated-name convention and the declared MSVC toolset/target architecture as the single initial ABI profile. Do not add GNU/Itanium or other compiler mangling in this milestone. Add another ABI only as a separate future profile.

## 4. Target architecture and service boundaries

Organize the service as requested:

```text
services/source_materialization/
  src/
    cpp/       existing C++ renderer, moved with its public contract preserved
    masm/      instruction lowering, symbol/reference resolver, data renderer, MASM composer
  tests/
    cpp/       existing C++ renderer tests
    masm/      MASM lowering and resolver tests
```

Update [`services/source_materialization/CMakeLists.txt`](../services/source_materialization/CMakeLists.txt), `src/README.md`, service `README.md`, and the test CMake target when these directories are introduced. Each new module directory needs an English README with relative navigation, dependencies, build configuration, and tests. This is a new ReCode backend capability, not a Ghidra Java port, so no `GHIDRA_PORT.md` is needed.

Keep the C++ service's existing database-free contract. Add a focused MASM contract, such as `IMasmMaterializationService`, with typed `MasmMaterializationInput` and `MasmMaterializationOutput` values. Share stable types where their semantics match: `SourceFileIdentity`, `GeneratedSourceFileMember`, function body ranges, `Instruction`, `Reference`, `GeneratedGlobalSymbol`, exact global byte snapshots, project revision, dependency identities, readiness, and diagnostics. Do not force MASM syntax, ABI linker names, or instruction-specific results into C++ text-rewrite contracts.

The MASM input should be a bounded snapshot of exactly one implementation file and include:

- file identity/path/generation, member order, project revision, selected image identity/hash, architecture, bitness, endianness, object format, and ABI profile;
- the current function snapshots for definition members, including their complete body ranges and current source names/namespaces/signatures;
- decoded instructions retrieved in pages for each body range, including bytes, operand widths/kinds, flow, and stable addresses;
- one batched reference set for those instruction addresses, with enough canonical function/global symbol data to resolve each target and exact current C++ linker identity;
- only the initialized global definitions owned by that `.cpp`, with proven byte extent and mapped bytes, zero-fill state, pointer width, relocation/reference evidence, and their address alignment;
- renderer version, strict input/output byte budgets, cancellation, and a dependency snapshot sufficient to invalidate this artifact when any emitted name or target changes.

The output should include a bounded address-to-generated-line map (or equivalent diagnostic mapping) so MASM assembler errors and unsupported operands can be reported against the originating instruction address. Keep this map separate from C++ source maps; do not require debugger-only maps for files that are not selected for editor navigation.

The service renders from these values only. Runtime supplies indexed SQLite lookups and page iteration, controls the task queue, verifies revision/generation fences, persists small artifact metadata, and writes the `.asm` sidecar.

## 5. MASM lowering and reference resolution

### 5.1 Build a real instruction-to-MASM renderer

Implement a deterministic translator over `Instruction::mnemonic`, structured decoded operands, byte widths, flow facts, and references. `Instruction::assembly` is presentation text and may be retained as a comment, but it is not safe input to a string-replacement renderer. The translator must explicitly account for:

- registers, immediates, signed constants, memory base/index/scale/displacement forms, segment overrides, operand/address-size overrides, lock/rep prefixes, and instruction-specific operand widths;
- MASM memory-size qualifiers such as `BYTE PTR`, `WORD PTR`, `DWORD PTR`, and `QWORD PTR` when the decoded form does not make the width unambiguous;
- direct/indirect calls and jumps, conditional branches, returns, stack operations, SIMD/vector instructions, and instruction prefixes supported by the selected assembler version;
- address relocation classes and image-relative vs absolute values, not just rendered hexadecimal operands;
- explicit unsupported status for an invalid/truncated decode or opcode form that the MASM backend does not implement.

Do not implement a broad “unknown instruction → `DB`” fallback as if it were equivalent. Raw bytes can preserve an instruction with no relocatable operands, but cannot by themselves repair an address relocation when code/data moves. A byte-emission fallback is acceptable only for a proven byte-exact, position-independent instruction sequence whose control-flow and relocation semantics remain valid.

### 5.2 Resolve branches, calls, and data through references

Build a temporary per-file index keyed by instruction address and operand index from the bounded instruction/reference snapshot. The resolver should:

- map an intra-function branch target to a deterministic local label only when the target is an exact instruction boundary in that function's body;
- map calls/tail calls to function-entry symbols, including another function in the same `.asm` file, rather than treating them as ordinary local branch labels;
- map data operands to the canonical global/symbol identity at the referenced address, preserving a proven interior offset (`symbol + offset`) and access width;
- emit an `EXTERN` declaration once per distinct external function/global target, using the correct MASM type (`PROC` or data width); do not emit `EXTERN` for definitions in the same `.asm` file;
- resolve imported targets from explicit import/reference metadata; retain their exact import-library/linker spelling instead of inventing a C++ symbol;
- handle duplicate symbols, aliases, function-entry/data overlap, address-space mismatches, references without a concrete target, and jump tables deterministically; ambiguity must be visible and must block “ready for fallback” status.

Generate local labels from a stable function identity and instruction address, not user-facing names alone, so renames cannot create collisions. Ensure case handling and MASM reserved-word collisions are explicit. Symbol aliases used in instructions should be human-readable (`g_health`, `fn_update`) while their linker identities remain exact. A small toolchain spike must verify how the selected MASM version expresses arbitrary decorated names through `EXTERN`, `PUBLIC`, `PROC`, and, if needed, `ALIAS <alias> = <actual-name>`; do not guess MASM quoting or name-token rules.

### 5.3 Match C++ linker identities without `extern "C"`

Do not hand-concatenate decorated names from display names. For this project, the required convention is MSVC's decorated-name ABI for the configured toolset and target architecture. Its decorated names encode scope, parameter types, calling convention, and other ABI information; the exact spelling must match the compiler used for the C++ objects. Build an MSVC-profile linker-name resolver using the best authoritative evidence available:

1. Prefer exact decorated/linker symbol facts recovered from PDB/COFF/import metadata when they are present and known to describe the current project entity.
2. Otherwise derive the current generated C++ symbol from its current name, namespace/linkage, canonical `FunctionSignature` or global declaration facts, and the pinned MSVC ABI using a tested ABI-aware mechanism. Cache the result by entity identity, source/declaration revision, and MSVC toolset/target profile.
3. Never derive or retain a link identity after a rename/type/calling-convention change without recomputation. A function with insufficient ABI facts is not link-substitutable merely because its MASM body assembles.
4. Verify emitted MASM definitions and references against symbols produced by small real C++ fixture objects from the same compiler/toolset using `dumpbin /symbols` (or equivalent). No generated C++ bridge should declare the assembly function `extern "C"`; the MASM external definition must match the C++ decorated symbol directly.

The prohibition on type materialization means MASM does not emit C++ `struct`/`class` declarations. It does not mean type facts can be ignored when they are necessary to compute an MSVC linker name or function calling convention. For the base milestone, insufficient ABI facts block link-ready status; a separately labeled syntax-only preview may still be useful.

## 6. Initialized global definitions

For each global `definition` member owned by the `.cpp`, emit one MASM data definition with the exact name, section, alignment, and extent required by the target object/linker. Reuse exact bytes and pointer-reference evidence from `SourceMaterializationGlobalInitializer`; do not reuse the C++ initializer expression as assembly text.

- Emit data with the smallest clear MASM data directives (`DB`, `DW`, `DD`, `DQ`, or a byte sequence) while preserving every byte and alignment. Emit zero-fill in a zero-initialized section when the target/linker supports the required semantics.
- Replace pointer/address initializer values with symbol relocations plus proven interior offsets where references identify a canonical function/global. Do not freeze preferred virtual addresses into the new executable when a relocatable symbol is available.
- Preserve separate read-only, writable, uninitialized, and thread-local sections only when the analysis and target linker prove the storage class. Keep C++ runtime initialization ownership intact.
- Require a complete size/extent and complete initialized byte snapshot. Unknown-size, flexible, overlapping, or partial globals are diagnostic failures until their storage layout is resolved.
- Initially support only statically initialized data representable as bytes and linker relocations. Dynamic C++ constructors, TLS callbacks, import-address tables, complex loader relocations, and initializer functions require separately designed support; do not synthesize them from type names.
- Do not emit types, macros, C++ includes, or duplicate header-owned inline definitions. The assembly companion mirrors only definitions physically owned by the paired `.cpp`.

## 7. File setting, artifact state, and regeneration

### 7.1 Setting and persistence

Add a `generate_masm` property to generated-file configuration. Set defaults in one canonical file-layout constructor/validator: every `.cpp` implementation defaults on; `.h` files default off and cannot create an assembly companion. Keep generated `.asm` read-only using the same generated-root permissions as `.cpp`.

Frontend support is mandatory, not optional. Add a per-file flag control to the existing File Layout Editor at [`GeneratedSourceFileLayoutEditor.tsx`](../../re-vscode/webview/src/components/GeneratedSourceFileLayoutEditor.tsx). Show the control for implementation (`.cpp`) files only; initialize it from the returned file layout, with new/current implementation files defaulting enabled. Do not make this a global switch: the user must be able to disable assembly for selected `.cpp` files while leaving it enabled for others. Header layouts do not show an enabled control.

Extend [`GeneratedSourceFileLayout`](../../re-vscode/contracts/src/index.ts) with `generateMasm` and a bounded `masmStatus` (`disabled`, `queued`, `current`, or `failed`) plus diagnostics when failed; extend `GeneratedSourceFileLayoutSetRequest` with the setting. Propagate these values through the existing `source/file/get` and `source/file/layout/set` flow, validators in [`rpcClient.ts`](../../re-vscode/webview/src/lib/rpcClient.ts) and [`backendClient.ts`](../../re-vscode/extension/src/backendClient.ts), the [backend mock](../../re-vscode/backend-mock/src/model.cpp), and generated-source contracts. The editor's Save action should send the flag alongside order/group settings using `expectedRevision`, then reload the authoritative layout as it does today. When the user turns generation off, remove the existing sidecar through the generated-file publisher and mark its artifact state disabled; when turned on, enqueue regeneration for that `.cpp` and return promptly with an operation/task identity while the editor shows queued/current/error state. Failed publication must leave the previous setting/artifact state diagnosable rather than silently claiming the sidecar is current.

Update the generated-source event payload/validation, reducer, SQLite projection, project-query DTO, RPC API docs/schema, and focused backend/frontend tests for the setting. ReCode has no production projects to preserve; use the current event/projection contract and do not add a development-project migration path just for this setting. Existing development projects may need recreation; document the direct reset/recreate action in the implementation report when the schema change is made.

### 7.2 Sidecar metadata and freshness

Track MASM readiness separately from C++ content. Add a small artifact-state record keyed by physical source-file identity and artifact kind (`cpp`, `header`, `masm`) with generation, represented project/image revision, renderer/ABI version, digest, readiness, bounded diagnostics, and dependency identities. Do not store a second large copy of `.asm` text in SQLite. A MASM artifact is build-selectable only if its sidecar exists and its generation, digest, ABI profile, and dependency snapshot are current.

Compose C++ and MASM from the same revision-pinned file membership and canonical entity snapshot. Use the existing temp-file/rename publication policy per file, then publish readiness metadata only after the matching file writes succeed. Because two filesystem renames are not one atomic operation, a crash between them must leave an explicitly stale/incomplete artifact state that gets regenerated; never claim an atomic pair swap that the publisher does not provide.

### 7.3 Incremental invalidation

MASM depends on machine code, not just decompiler output. Record dependencies on:

- function body ranges and instruction byte/decode revisions;
- every resolved call/jump/global/import target and the symbol/linker-name facts rendered for it;
- global initializer bytes, relocation targets, and storage extent;
- physical file membership/order, file generation option, target ABI profile, and renderer version.

Extend or reuse the existing source dependency/reverse-impact machinery so a function/global rename refreshes every `.cpp` file whose MASM references that entity, even if its own decompilation did not change. A body or instruction edit refreshes its owning file and dependent assembly outputs as indexed; unrelated project files remain untouched. A stale or incomplete MASM artifact must never be mistaken for the latest fallback.

### 7.4 File Layout Editor interaction

The setting belongs to the physical `.cpp` file, not an individual function member. A grouped implementation file therefore has one flag controlling its one same-basename `.asm` companion. Use the existing editor lifecycle: `source/file/get` initializes the view; `source/file/layout/set` saves the setting with the file's expected revision; the updated layout is re-read after save. Keep generation status visible at file level so users can distinguish disabled, queued, current, and failed MASM output. If the selected file is a header, omit the control because headers do not have MASM companions.

Add focused frontend tests in [`generatedSourceFileLayoutEditor.test.tsx`](../../re-vscode/webview/tests/generatedSourceFileLayoutEditor.test.tsx) for: control shown on `.cpp` and hidden on `.h`; default checked for a new/current `.cpp`; unchecking and re-enabling sends the correct value through `source/file/layout/set`; saving uses `expectedRevision` and reloads backend state; saving/error/pending state is accessible and prevents duplicate writes. Add contract/RPC validator and backend tests for round-trip persistence, defaults, invalid header settings, stale revisions, artifact removal when disabled, and queued regeneration when enabled.


## 8. Build selection and executable integration

An `.asm` source assembles to an object file; it does not become an `.exe` on its own. Extend the generated-source manifest/build target with an implementation policy per logical `.cpp` path: `auto`, `cpp`, or `masm`:

- default to `auto`: attempt the C++ implementation first, then use MASM only for a confirmed compile failure in that exact `.cpp`; enabling generation alone does not change a successful C++ build;
- when `masm` is selected, include the matching `.asm` and exclude its `.cpp` from that target;
- fail configuration with a clear message if MASM is disabled, stale, unsupported, missing, has unresolved required dependencies, or targets a different ABI;
- reject unmatched `.cpp`/`.asm` identities and duplicate variant selections, and record the resolved implementation for each build;
- keep headers selected and compiled as before; selecting assembly does not repair invalid generated headers or unsupported type materialization;
- enable the appropriate MASM language/tool (`ml.exe` for x86, `ml64.exe` for x64) through the supported CMake/MSVC generator and use the same compiler/linker toolset as C++.

The build policy should support `auto`, `cpp`, and `masm` per generated implementation path. In `auto`, first compile the selected C++ translation units with the declared flags, then map diagnostics to the exact top-level `.cpp` inputs. Retry only failed implementation units with a current, ready `.asm` companion; do not fallback when the diagnostic is in a shared header, when the failure is a link error, or when the source-to-diagnostic mapping is ambiguous. Use a two-pass configure/build or an equivalent per-translation-unit driver so one failed compile does not prevent the remaining files from being classified. Record each resolved choice in the build result for reproducibility. Explicit `cpp` and `masm` overrides bypass auto-selection, and `masm` must fail if the companion is stale or unsupported. This is compile-error fallback only; deciding whether a compiling C++ implementation has incorrect behavior is deferred. A C++ header failure remains outside this `.cpp` fallback's coverage.

Update [`sdk/patch/recode_materialized_sources.cmake`](../sdk/patch/recode_materialized_sources.cmake) to discover `.asm` candidates, pair them by stable generated-file identity, and compile exactly the source paths selected by the manifest. Extend [`sdk/patch/materialized_sources.json.in`](../sdk/patch/materialized_sources.json.in) (and its runtime-generated form) to support explicit `.h`, `.cpp`, and `.asm` source selection. The current `pathRules` match path prefixes without filtering by extension, so add an explicit source list and/or extension-aware rule fields; the migration scenario must be expressible without excluding function headers along with function implementations.

The required final manual end-to-end validation is the `dev:extension:migration` profile. Configure its generated-source manifest so that:

- every generated `.h` is selected, including headers under `recode/functions` that declare function signatures;
- every generated `.cpp` outside `recode/functions` remains selected;
- decompiled function implementation files under `recode/functions/**/*.cpp` are excluded;
- the corresponding function files under `recode/functions/**/*.asm` are selected instead.

The migration build must reach a linked `.exe` with this mixed source set. If compilation or linking reports errors, fix the underlying source generation, symbol resolution, assembly lowering, or selection rule and repeat the manual workflow until it passes. Record the final manifest, build result, and remaining unsupported files. Do not make runtime execution or behavioral equivalence a gate for this compileability milestone.

## 9. Runtime latency, memory, and disk budgets

- Run companion generation as part of the existing `source_refresh` worker flow, not synchronously in project open or a user-facing RPC. RPC enqueue/read paths must remain below the repository's 1-second average and 3-second maximum budgets; return the existing operation/task identity when generation continues in the background.
- Fetch instructions for requested body ranges with `ListingQueryRange` pages capped at 512. Batch reference lookup for page-sized instruction-address sets using the indexed `references_projection` source/target keys. Select only fields needed by MASM and avoid one DB query per instruction or one full project scan.
- Keep working memory bounded to one output file plus one instruction page and one bounded reference/symbol batch. Reuse the current 64 MiB per-file materialization limits initially, or revise them only with measured assembler output size and explicit RAM/disk accounting. Do not hold the project instruction set or all assembly files in RAM.
- Work grows with selected function instructions, references, owned globals, and emitted bytes: approximately `O(K + R + G)` for one physical file, plus indexed lookup cost. It must not grow with unrelated functions/instructions. At the planning baseline of 10 million instructions, even 40–80 output bytes per instruction implies roughly 0.4–0.8 GB of `.asm` text before labels/directives; a temp-plus-final publish can briefly double the text footprint, and `.obj` files add more disk. These are planning estimates, not measurements. Measure representative files and total generated size before enabling whole-project pre-generation.
- Do not generate all assembly during project open. Generate only affected files; broad initial assembly creation is an explicit background task with bounded batches, progress, cancellation, and restart recovery.
- Validate `EXPLAIN QUERY PLAN` and indexed reference batching where query plans are uncertain. At the large-binary baseline (about 200,000 functions, 10 million instructions, 500,000 references), measure per-file and batch latency, max RSS, retained cache bytes, generated disk bytes, temporary publish peak, and work after a single rename. Preserve free disk space while creating full-tree artifacts and clean disposable build intermediates.

## 10. Implementation phases and gates

### Phase 0 — Prove the toolchain boundary

Before designing the full renderer, create a tiny uncommitted or focused fixture with a namespaced/overloaded C++ function, a global, an internal branch label, and an external call. Compile the C++ side with the configured MSVC target; create MASM definitions/references using the exact decorated linker names; assemble with `ml`/`ml64`; link both variants; inspect symbols and relocations. Verify the spelling/alias syntax for decorated symbols, MASM `EXTERN`, `PUBLIC`, `PROC`, and any required x64 unwind metadata. Decide the initial architecture profile and the exact global relocation forms. If direct decorated-name matching is not practical with the project's supported toolchain, stop and revise the interoperability design before bulk implementation.

### Phase 1 — Contracts, naming, and pure lowering

Add typed MASM input/output contracts and a standalone `src/masm` service. Implement deterministic labels, target-ABI link-name resolution, reference-to-symbol mapping, and a conservative opcode/operand translator. Unit-test supported cases and diagnostic failures without SQLite or file I/O. Move existing C++ service code into `src/cpp/` without changing its output and update CMake/README navigation.

**Gate:** MASM golden sources assemble with the target assembler; their object symbols match the C++ fixture objects; all unsupported cases fail visibly instead of producing “ready” text.

### Phase 2 — Runtime snapshot capture and globals

Add bounded range-page and batched-reference input assembly in runtime. Capture exact global bytes and relocation evidence for definition members. Add deterministic global section/data rendering for the proven supported subset. Add cancellation and per-file byte/record caps.

**Gate:** an assembly file for a mixed fixture with multiple functions and an initialized global assembles and links in place of its C++ twin, with no duplicate or unresolved symbols.

### Phase 3 — Settings, freshness, and paired publication

Add the per-file `generate_masm` setting with `.cpp=true`/`.h=false` defaults, event/projection/API propagation, MASM artifact-state metadata, and revision-fenced `.asm` publication. Implement the checkbox in the existing File Layout Editor, including accessible default state, save/error handling, and frontend contract tests. Connect the setting to `source_refresh`: enabling queues generation; disabling removes the companion and marks it unavailable. Preserve C++ output when MASM is disabled or unavailable. Add assembly reference dependencies to incremental invalidation and rename handling.

**Gate:** the File Layout Editor loads, changes, and saves the per-file flag through the typed RPC contract; all new `.cpp` files default on and headers have no active control. Verify enabling queues generation, disabling removes/invalidates only that sidecar, renaming refreshes every dependent `.asm`, unrelated files retain their generation/digest, and stale jobs cannot publish over a newer revision.

### Phase 4 — Read-only executable build selection

Extend the build manifest and CMake target to choose one variant per `.cpp`, defaulting to `auto` (C++ first, then MASM for that file on a confirmed source compilation failure). Preserve explicit `cpp` and `masm` overrides. Add support for explicit source lists and extension-aware path rules so the migration profile can exclude only `recode/functions/**/*.cpp`, keep those `.h` files, and include the matching `.asm` files. GTest remains responsible for unit and integration coverage; the full migration profile/build is a manual end-to-end validation and must not be wrapped in GTest.

**Gate:** the manual `dev:extension:migration` workflow produces a linked `.exe` with all headers, all non-function C++ implementation files, and function `.asm` files selected; function `.cpp` files under `recode/functions` are excluded; no source gets both variants. Fix any compile/link errors and rerun until this gate passes. Missing MASM/stale status/MSVC symbol mismatch must fail clearly. Runtime execution is optional follow-up evidence, not a base acceptance condition.

### Phase 5 — Expand coverage and behavior evidence (future)

Expand supported instruction families, relocation classes, imported-call forms, function prolog/unwind metadata, architecture profiles, and data sections from concrete fixture demand. Use differential tests against the original binary or an oracle where available. Keep “behavior-preserving” status scoped to the tested subset and expose per-function/per-file limitations in artifact diagnostics and build output.

## 11. Focused validation matrix

| Layer | Required cases |
|---|---|
| Settings/persistence | `.cpp` defaults MASM on, `.h` defaults off and cannot publish `.asm`; event replay and SQLite projection round-trip; API validation. |
| File Layout Editor | Per-`.cpp` checkbox defaults enabled, can disable/re-enable selected files, is hidden for `.h`, persists through `source/file/layout/set`, uses optimistic revision, reloads state, and shows save/generation errors accessibly. Cover with focused webview component tests plus contract/RPC/backend tests. |
| Instruction translator | Integer and floating operations; operand widths; immediates; base/index/scale and RIP-relative operands; prefixes; direct/indirect call; conditional/unconditional jump; return; SIMD; assembler-reserved identifiers; unsupported/truncated instruction diagnostics. |
| Reference resolver | Branch-to-label; call-to-function; same-file function; cross-file function; global read/write; interior pointer; external import; duplicate aliases; missing/ambiguous reference; address-space mismatch; jump-table target. Assert address literals change only when backed by the matching DB reference. |
| Function coverage | Multiple body ranges; exact instruction boundary; target outside body; overlapping bodies; missing instruction page; duplicate instruction; tail call; function rename and changed signature/calling convention. |
| Global data | Exact byte order and alignment; known full extent; zero-fill; pointer/global/function relocation; interior addend; read-only/writable section; partial/unknown extent and unsupported dynamic initializer. |
| MASM toolchain | Compile every golden `.asm` with the selected `ml`/`ml64`; inspect `.obj` public/undefined symbols and relocations; link against C++ objects; verify x64 unwind metadata for supported prologues. |
| Build selection | Manifest selects C++ or MASM exactly once per physical file; a failed C++ implementation can only swap to its ready paired `.asm`; stale/disabled artifacts fail; headers remain in the normal C++ build. |
| Manifest selection (required now) | Verify explicit `.h`/`.cpp`/`.asm` selection and extension-aware rules; for migration, retain every function `.h`, exclude function `.cpp`, include function `.asm`, and retain non-function `.cpp`. |
| GTest unit/integration | Test settings/event persistence, translation and reference resolution, MASM output, per-file freshness, and source selection helpers at unit/integration scope. Do not launch `dev:extension:migration` from GTest. |
| Manual migration end-to-end (required now) | Launch `dev:extension:migration`, wait for migration/source generation, apply the source selection above, build the materialized executable, fix any compile/link errors, and rerun until it links. Record the selected sources and final result. Do not require executing the `.exe`. |
| Runtime behavior (future) | Execute the mixed `.exe`, exercise known calls/globals, confirm expected output/exit status, and compare covered paths with the original binary/oracle. This is not a compileability milestone gate. |
| Performance/resources | Bounded page and reference batch, expected index use, average RPC admission below 1 second / hard 3 seconds, worker throughput, single-file memory/output cap, large-baseline extrapolation, single-entity rename fanout, on-disk artifact and temp-file footprint. |

## 12. Main risks and explicit limitations

- The original instruction listing may not carry enough relocation, import, or section provenance to produce movable object code. Preserve the original PE image base or add a proper relocation-aware lowering model; never replace an address blindly.
- Reassembling instructions can change instruction lengths and encodings. Symbolic local labels repair direct branch offsets, but do not automatically preserve instruction-pointer-sensitive data accesses, exception scopes, self-inspection, hotpatch layout, checksums, or hand-coded overlap. These are runtime-correctness risks; for the compileability base, require valid assembly/linkage for the supported subset and clearly label unsupported cases without claiming behavioral equivalence.
- C++ link names are ABI/toolset/architecture specific, and a correct name does not prove the original machine-code calling convention matches the recovered C++ prototype. Require ABI evidence; no `extern "C"` bridge may conceal a mismatch.
- x64 Windows unwind metadata is required for some executable/toolchain configurations and is needed for runtime correctness. Determine the minimum metadata needed to link the base target; document unsupported prologues, exception handlers, stack probes, CFG/guard metadata, and security-cookie patterns as limitations, rather than implying that successful syntax assembly proves correct runtime unwinding.
- A per-file fallback replaces every function and global definition in that `.cpp`. For the base, the full file must at least assemble and link against the selected target; runtime fidelity of every member is not promised.
- Invalid C++ headers/types, missing CRT/startup code, missing import libraries, resources, TLS, or incomplete program entry/build metadata can still prevent linking. The initial executable target must define which of these dependencies are supplied by the host build.
- Broad automatic fallback detects compile failure only. Semantic inaccuracy and runtime equivalence are explicitly outside the base acceptance criteria and require later user selection/oracle work.
- Default-on generation increases disk usage and worker time. Use lazy, incremental generation and publish per-file diagnostics; do not claim all projects have valid MASM until every selected artifact reports current/ready.

## 13. Completion criteria

The feature is complete for a declared target profile only when:

1. Every enabled `.cpp` file either has a current, read-only, independently assembled MASM companion or an explicit non-ready diagnostic with the unsupported facts.
2. Its `.asm` represents all supported function/global definitions owned by the same `.cpp`, resolves branch labels and referenced project symbols from the pinned database snapshot, and contains no `INCLUDE` directives.
3. Link identities match the generated C++ declarations under the declared compiler ABI, without `extern "C"` bridges.
4. Rename/reference/body/global changes invalidate exactly the impacted assembly artifacts and stale workers cannot publish newer-looking output.
5. The build manifest selects exactly one implementation for each file, and the mixed C++/MASM result links into a `.exe` for the declared fixture/build profile. Running it is not required for this milestone.
6. The File Layout Editor exposes the per-file `.cpp` generation flag, defaults it on, and persists user choices through the backend without exposing an enabled header option.
7. The supported MASM/MSVC subset, compile/link evidence, resource results, and known runtime limitations are visible to users. Runtime and differential behavior evidence are follow-up work.

## 14. References

### Repository sources

- [Source materialization service README](../services/source_materialization/README.md)
- [Source materialization service build configuration](../services/source_materialization/CMakeLists.txt)
- [Source input/output contracts](../core/contracts/source_materialization.cppm)
- [Generated-source ownership model](../core/domain/generated_source.cppm)
- [Function ranges and instruction membership](../core/domain/function.cppm)
- [Instruction facts](../core/domain/instruction.cppm)
- [Reference model](../core/domain/reference.cppm)
- [Project query and bounded Listing range contract](../core/contracts/project_query.cppm)
- [SQLite Listing query](../runtime/storage/sqlite_listing_query.cppm)
- [SQLite reference query](../runtime/storage/sqlite_reference_query.cppm)
- [Generated-source events](../core/events/generated_source_events.cppm)
- [Runtime source publication](../runtime/rpc/backend_source_rpc_publication.cppm)
- [Generated-source build target](../sdk/patch/recode_materialized_sources.cmake)

### Toolchain sources

- Microsoft, [Decorated names](https://learn.microsoft.com/en-us/cpp/build/reference/decorated-names?view=msvc-170): decorated C++ names encode ABI details and vary by target/toolset; assembly that links with MSVC must use the matching decorated names and calling conventions.
- Microsoft, [MASM for x64 (`ml64.exe`)](https://learn.microsoft.com/en-us/cpp/assembler/masm/masm-for-x64-ml64-exe?view=msvc-170): MASM produces object files that can be linked with C++ and documents x64-specific procedure/unwind directives.
- Microsoft, [MASM `EXTERN`](https://learn.microsoft.com/en-us/cpp/assembler/masm/extern-masm?view=msvc-170): external symbols can be typed as procedures or data.
- Microsoft, [MASM `ALIAS`](https://learn.microsoft.com/en-us/cpp/assembler/masm/alias-masm?view=msvc-170): angle-bracket aliases can name alternate function symbols; verify the exact decorated-name use with the supported assembler before adopting it.
- Microsoft, [MASM `PROC`](https://learn.microsoft.com/en-us/cpp/assembler/masm/proc?view=vs-2019): `FRAME` on x64 emits `.pdata`/`.xdata` unwind information and requires `.ENDPROLOG`.

