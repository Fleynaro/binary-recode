# Analyzer Pipeline: Algorithms, Dependencies, Persistence, and Optimization

**Research date:** 2026-10-13  
**Scope:** legacy analyzer implementations under this directory, their shared context and manager, the newer runtime analysis scheduler, PE load/disassembly, event-log and SQLite persistence, and decompiler consumers visible in the current source tree.

This document describes current behavior as implemented. Optimization ideas are proposals, not claims that changes already exist. “Durable” means committed to the project event log and its SQLite projection. “Legacy context” means the temporary mutable state used by the Ghidra-compatible analyzer family.

## Executive findings

1. **There are two analysis pipelines.** The aggregate legacy registry contains **34 callbacks**. A manual/full project analysis first runs the native runtime scheduler and then, through the compatibility adapter, constructs a fresh legacy context and executes the 34-callback profile. Automatic post-commit analysis is native-only. At present, the project session registers only one native analyzer, **Entry Materialization**; it is a diagnostic check, not a replacement for the legacy algorithms. See [the built-in registry](analyzer_builtin.cpp), [project session](../../runtime/project/project_session.cppm), and [the coordinator](../../runtime/project/analysis/analysis_coordinator.cppm).

2. **The legacy family is serial.** Its priority queue invokes one callback at a time over one mutable AnalysisContext; the manager then dispatches events emitted by that callback. The newer scheduler also iterates in deterministic dependency/priority order and waits for each analyzer task before moving to the next. Worker-pool use makes a run asynchronous relative to project commits, but does not currently make independent analyzer callbacks within a run execute concurrently. See [legacy manager](shared/src/analyzer_manager.cppm), [native scheduler](../../runtime/analysis/analysis_scheduler.cppm), and [registry](../../runtime/analysis/analyzer_registry.cppm).

3. **The legacy analyzers do not normally persist their full results.** The project setting promote_legacy_analysis defaults to false. A manual profile still runs and reports its outcome, but its temporary findings are not generally translated into project events. When promotion is enabled, the adapter explicitly converts instructions, function snapshots, direct function snapshots, analyzer-owned references, and selected PDB facts. It does not generically serialize every legacy data object, string, address table, bookmark, stack local, constant fact, or switch-recovered flag. The initial PE loader has its own event path and persists initial entry/export disassembly independently of this setting. See [project config](../../runtime/project/project_config.cppm), [legacy adapter](../../runtime/project/analysis/legacy_analysis_adapter.cppm), and [primary binary loader](../../runtime/project/loading/primary_binary_loader.cppm).

4. **A durable instruction is more than hex bytes, but less than a full decoded Sleigh object.** Each ListingStateChanged payload contains address, length, mnemonic, rendered assembly, hex bytes, instruction mask, compact operand facts, flow classification/target, and a p-code operation count. It does **not** serialize full p-code operations. SQLite stores compact searchable history metadata and selected current-state fields; the append-only log remains the payload authority. P-code is reconstructed by the decompiler from the mapped image and Sleigh provider.

5. **Constant propagation is a transient analysis service, not a durable decompiler input today.** It computes register/memory ConstantFact values over a function CFG. Reference-related analyzers consume those facts and may turn them into DATA references. The legacy adapter does not publish the fact set itself, and the project decompiler does not read ConstantFact rows from the database.

6. **Switch analysis persists destinations indirectly, not a switch-table object.** It asks the native decompiler for a structured jump table tied to an exact indirect branch, decodes validated case destinations, adds computed_jump references, and repairs the temporary function body. Only a complete legacy run with promotion enabled publishes the analyzer-owned references as bounded part events followed by one producer-scope manifest; promotion is off by default. The references project to SQLite `references_projection` and are queryable by source address, but the current project decompiler does not read these computed-jump rows as switch input. It has its own native jump-table pipeline. There is no dedicated durable switch-table record or serialized switch_recovered bit in the adapter path.

7. **Some legacy analyzers call the native decompiler frontend directly.** Source inspection found direct `recode::decompiler::Decompiler` construction in `Call Convention ID`, `Decompiler Parameter ID`, and `Decompiler Switch Analysis`. They synchronously call the frontend API from their legacy callbacks; they do not invoke the runtime `DecompilerService` entry point. Parameter ID runs full-function parameter recovery, while Switch Analysis probes indirect branches and Call Convention ID consumes the recovered calling convention.

## 1. Components and meaning of “analyzer”

The directory contains a shared legacy analysis model, individual algorithms, their fixtures/tests, and one native runtime analyzer implementation:

- [Shared analyzer types](shared/src/analyzer_types.cppm), [AnalysisContext](shared/src/analyzer_context.cppm), and [AutoAnalysisManager](shared/src/analyzer_manager.cppm) define the Ghidra-compatible execution model.
- [The aggregate registration unit](analyzer_builtin.cpp) registers 34 legacy callbacks. Several callback phases live in one source module: five Function Start callbacks and two non-returning callbacks.
- [The native Entry Materialization analyzer](entry_materialization.cppm) implements the new typed-input analyzer contract and is registered by ProjectSession.
- [The service README](README.md) describes the boundary: feature algorithms remain here; runtime registration, trigger matching, dependency ordering, and commit coordination live under [runtime/analysis](../../runtime/analysis/README.md).

Function Start’s five phases share one implementation module; the known/discovered non-returning callbacks share another. There is no separately registered Function Body analyzer: body and basic-block creation happen synchronously through AnalysisContext::create_function, and the old FunctionBodyAnalyzer name is not a built-in callback.

Priority numbers below belong to the legacy manager. Lower numbers are dispatched earlier when tasks are ready. They are not a promise that every callback runs exactly once or immediately: event kind, current state, feature options, and events emitted by earlier work all affect dispatch.

The full compatibility profile is explicitly configured by [the adapter](../../runtime/project/analysis/legacy_analysis_adapter.cppm). It turns on most feature toggles, including aggressive instruction finding, address tables, decompiler parameter identification, switch recovery, call-convention identification, and variadic call-site analysis. It leaves the two post-code/post-data Function Start phases off and leaves both PDB providers off unless a caller selects a different option profile. Data Archives is enabled but can only validate/record archive selection in the current native model. This differs from the raw defaults in [AnalysisOptions](shared/src/analyzer_types.cppm). In the raw options structure, several costly features default off; the adapter’s complete profile overrides those switches.

## 2. End-to-end orchestration

### Project load, manual analysis, and automatic deltas

The native project path and the legacy compatibility path share the project’s durable event model, but they do not share one analysis context.

```mermaid
flowchart TD
    A[PE artifact] --> B[PE loader maps regions, imports, exports and resources]
    B --> C[Commit memory, symbol and project input events]
    B --> D[Open Sleigh decoder; decode entry point and executable exports]
    D --> E[Commit ListingStateChanged and FunctionStateChanged snapshots]
    C --> F[Append-only events.log]
    E --> F
    F --> G[SQLite event/history rows and materialized projection]
    G --> H[Publish committed batch to event bus]
    H --> I[Automatic trigger mailbox]
    I --> J[Native scheduler on background worker]
    J --> K[Entry Materialization analyzer only]
    K --> L[Validated commands/proposals returned to project coordinator]
    L --> F
    M[Manual/full analyze request] --> N[Pin project query and trigger history]
    N --> J
    N --> O[LegacyAnalysisAdapter: verify inputs and load a fresh PE/Sleigh context]
    O --> P[34 serial legacy callbacks over mutable AnalysisContext]
    P --> Q{promote_legacy_analysis?}
    Q -- no --> R[Only analysis-run lifecycle is durable]
    Q -- yes --> S[Selected instructions, functions, refs and PDB/candidate outputs]
    S --> L
```

Current flow details:

1. [PrimaryBinaryLoader](../../runtime/project/loading/primary_binary_loader.cppm) asks the PE service to parse/map the artifact, validates that the PE provider and memory provider refer to the same image bytes, creates project memory/import/export facts, opens the configured Sleigh decoder, and resolves the entry point.
2. The loader attempts the entry point and executable exports as function seeds. For each accepted seed it decodes a bounded body up to the next known boundary, derives body ranges, instruction starts and basic blocks, then commits listing and function facts. This is a seed pass; it is not a linear disassembly of every byte in every executable section.
3. Each project commit goes through [ProjectionCoordinator](../../runtime/projections/projection_coordinator.cppm): append the event batch to the authoritative event log; persist all rows to SQLite in one transaction; flush SQLite; apply the in-memory projection; publish to the event bus.
4. A normal ProjectSession::analyze() call enters [AnalysisCoordinator](../../runtime/project/analysis/analysis_coordinator.cppm). It creates an analysis-run lifecycle event, pins a query at the current revision, runs the native scheduler against committed events, and—if include_legacy_profile is true—unlocks the commit lane while the compatibility adapter runs. Before commit it validates freshness and combines the accepted commands/events into a single commit/publication path.
5. Automatic analysis receives committed envelopes through a bounded mailbox and background worker. It sends a post-commit delta to analyze_impl(..., include_legacy_profile=false): native scheduler only. The mailbox coalesces triggers and has a bounded wave loop; the source currently caps a drain at eight waves.
6. Fresh onboarding can be configured to leave automatic scheduling disabled until an explicit first analysis. The ordinary ProjectConfig default for automatic analysis itself is enabled. These are distinct from promote_legacy_analysis, which defaults to false.

### The temporary legacy AnalysisContext

[AnalysisContext](shared/src/analyzer_context.cppm) owns the parsed/mapped PE image, the loaded Sleigh decoder and processor context, the analysis options, and mutable maps/sets for functions, instructions, references, data, symbols, strings, address tables, bookmarks, PDB metadata, constant facts, candidate starts/proposals and related records. Events are small “something changed at these addresses” notifications; the context is the authoritative in-memory working set for legacy callbacks.

The manager seeds events at the start of each initialized mapped region and, where executable, at the PE entry, non-forwarded executable exports, executable TLS callbacks and non-chained executable runtime-function starts. Provider function seeding reads PE exception/unwind rows and resolves chained AMD64 rows to their root rather than treating each cold fragment as an independent entry. The full-profile options raise the shared disassembly budget to 200,000 instructions and the event/task budget to 300,000; raw AnalysisOptions defaults are 100,000 and 1,000,000 respectively.

AnalysisContext::decode(address):

- locates the mapped PE region and, by default, rejects non-executable memory;
- reads at most 16 bytes, bounded by the remaining region size;
- decodes one instruction using Sleigh and the processor context.

disassemble_flow(seed) performs a breadth-first worklist over decoded instructions. It follows concrete direct flow targets and fall-through edges; calls are recorded as references but are not recursively followed as part of the caller’s body. It avoids already decoded starts, instruction offcuts, disallowed regions, and total instruction limits. define_instruction stores the full decoded Sleigh instruction in memory, emits code_added, then records direct flow and fall-through references when available. create_function uses the same flow/body machinery, derives blocks and repairs overlaps/thunks where supported.

This is why the PE traversal is mixed:

- **Flow traversal** starts from entry/export/TLS/runtime or analyzer-discovered candidates and follows reachable direct control flow.
- **Range scanning** is performed by byte/data-oriented analyzers such as string, media, filler, relocation/data-reference and pointer-table discovery.
- **Function-local analysis** iterates known function bodies, CFG blocks, references, or decoded instruction maps.
- A data section is not automatically decoded as code merely because it is mapped. The respect_execute_flag gate and per-analyzer checks keep data scanning and code traversal distinct.

### Legacy dispatch and native dispatch are separate

In the legacy manager, initial and emitted events are matched against each analyzer’s descriptor().triggers. Pending work is merged by analyzer and event kind/address; duplicate notifications are coalesced. The queue chooses the lowest numeric priority, then name and insertion sequence. One callback receives the coalesced event vector and can mutate context and enqueue more events. After it returns, the manager dispatches those new events. It validates that declared prerequisite analyzers exist and have a numerically later priority, but the queue itself is priority/event driven rather than a modern parallel DAG executor.

The modern [AnalyzerRegistry](../../runtime/analysis/analyzer_registry.cppm) captures descriptors, topologically sorts explicit prerequisites, then uses priority/stable ID to order all currently ready nodes. The [AnalysisScheduler](../../runtime/analysis/analysis_scheduler.cppm) skips descriptors whose event triggers do not match; materializes declared typed inputs from a pinned snapshot; invokes the analyzer; calls task.get() before advancing; verifies revision, cancellation and result completeness; and returns validated analyzer results to the project coordinator. It does not write directly to the event log or SQLite. The runtime currently registers only runtime.entry_materialization, so there is no active native DAG of legacy algorithms to parallelize today.

The current legacy manager’s explicit prerequisite graph is:

```mermaid
flowchart LR
    FSP[Function Start Pre Search] --> FS[Function Start Search]
    FS --> FSIF[Function Start Search In Functions]
    FS --> FSC[Function Start Search After Code]
    FS --> FSD[Function Start Search After Data]
    CP[Constant Propagation] --> SO[Scalar Operand References]
    CP --> REF[Reference]
    REF --> DR[Data Reference]
```

Only those edges are declared as prerequisites. Other relationships are trigger/dataflow dependencies, not explicit prerequisite declarations. Dashed dependencies in the following view are semantic or event-driven and must not be mistaken for registry edges:

```mermaid
flowchart TD
    PE[Mapped PE + metadata seeds] -. memory_added .-> DIS[Disassemble Entry Points]
    DIS -. code_added .-> CP[Constant Propagation]
    DIS -. code_added .-> SO[Scalar Operand References]
    CP -. constant_added .-> REF[Reference]
    CP -. constant_added .-> X86[x86 Constant Reference]
    REF -. reference/data events .-> DR[Data Reference]
    DIS -. call references .-> SUB[Subroutine References]
    SUB -. function_added .-> STACK[Stack]
    SUB -. function_added .-> SW[Decompiler Switch Analysis]
    SUB -. function_added .-> PID[Decompiler Parameter ID]
    FIX[Call-Fixup Installer] -. function fallthrough facts .-> NR[Non-Returning Functions - Discovered]
    PDB[PDB Universal or MSDIA] -. pdb_symbol_added .-> NR
    TAB[Create Address Tables] -. discovered code/refs .-> FUNC[Function discovery and CFG repair]
    CODE[Decoded code / function changes] -. triggers .-> DEM[Demangler, FID, decompiler analyzers]
    FSP[Function Start Pre Search] -. candidates .-> FS[Function Start Search]
    FS -. function_added .-> FSIF[Function Start Search In Functions]
```

The second graph is intentionally illustrative rather than a full event-kind matrix. For exact trigger/prerequisite contracts, inspect the descriptor in each linked source file below. Priority order alone does not make one analyzer a data dependency of another.

For completeness, this is the exact descriptor trigger/prerequisite inventory from the registered implementations. It is in registration order, not execution order:

| Legacy callback | Priority | Trigger event kinds | Declared prerequisite |
|---|---:|---|---|
| Disassemble Entry Points | 200 | memory_added, external_added | — |
| Embedded Media | 200 | memory_added | — |
| Apply Data Archives | 801 | memory_added | — |
| Function Start Pre Search | 199 | memory_added | — |
| External Entry References | 398 | memory_added, code_added | — |
| Non-Returning Functions - Discovered | 302 | code_added, external_added, external_changed, reference_added, function_added, pdb_symbol_added, flow_changed | — |
| Shared Return Calls | 398 | memory_added, code_added, reference_added, function_added | — |
| Call-Fixup Installer | 301 | function_added, function_changed | — |
| Subroutine References | 399 | code_added, reference_added, flow_changed | — |
| Non-Returning Functions - Known | 97 | memory_added | — |
| Function Start Search | 402 | memory_added | Function Start Pre Search |
| Function Start Search In Functions | 498 | function_added | Function Start Search |
| Constant Propagation | 596 | code_added, function_added | — |
| Scalar Operand References | 598 | code_added | Constant Propagation |
| Reference | 600 | code_added, constant_added, external_added | Constant Propagation |
| Data Reference | 602 | data_added, memory_added | Reference |
| Function Start Search After Code | 898 | code_added | Function Start Search |
| Function Start Search After Data | 898 | data_added | Function Start Search |
| Stack | 903 | function_added, function_changed | — |
| Create Address Tables | 899 | memory_added, data_added, code_added | — |
| ASCII Strings | 905 | memory_added, data_added | — |
| Condense Filler Bytes | 905 | memory_added, function_added, data_added | — |
| Demangler Microsoft | 897 | external_added, function_added, function_changed | — |
| WindowsResourceReference | 900 | code_added, constant_added, external_added | — |
| WindowsPE x86 Propagate External Parameters | 905 | code_added, external_added, function_changed | — |
| x86 Constant Reference Analyzer | 596 | code_added, constant_added, function_added | — |
| Aggressive Instruction Finder | 901 | memory_added, code_added, function_added, data_added | — |
| Function ID | 799 | function_added, function_changed | — |
| Decompiler Switch Analysis | 902 | function_added, function_changed | — |
| Decompiler Parameter ID | 901 | function_added, function_changed | — |
| Call Convention ID | 900 | function_added, function_changed | — |
| Variadic Function Signature Override | 1000 | memory_added | — |
| PDB Universal | 898 | memory_added | — |
| PDB MSDIA | 899 | memory_added | — |

The native Entry Materialization descriptor uses project-event names rather than legacy EventKind values: MemoryStateChanged, ListingStateChanged and FunctionStateChanged. It has no prerequisite.

## 3. Per-analyzer behavior and optimization opportunities

The entries below cover the 34 legacy callbacks registered by [analyzer_builtin.cpp](analyzer_builtin.cpp), plus the separately registered native Entry Materialization analyzer. Per-analyzer outputs first land in the temporary legacy context unless an entry explicitly says otherwise.

### Discovery, decode, functions, and control flow

#### 1. Disassemble Entry Points — priority 200

Source: [disassemble_entry_points.cppm](disassemble_entry_points/src/disassemble_entry_points.cppm). Triggers: memory_added, external_added. Enabled in the raw defaults and full profile.

For each seed event, it applies the entry-point option and executable-memory rules, then calls disassemble_flow. In the full manager run, those seeds include the PE entry, non-forwarded executable exports, TLS callbacks, non-chained runtime-function starts, and starts of initialized mapped regions. Direct branches and fall-through are traversed; calls become references but do not pull callees into the caller’s body. After the seed batch, decoded one-byte provider placeholders with completed flow are rebuilt and publish `function_changed`, matching the body-repair portion of Ghidra's `EntryPointAnalyzer`; symbol-based redo classification remains partial.

**Output and dependencies:** decoded instruction records, flow/fall-through references, and code_added events. It does not itself create functions. It is the principal producer for code-driven constant, operand-reference, subroutine, and no-return work. The project loader separately decodes entry/export seeds before the legacy profile.

**Optimization:** keep a run-scoped visited/frontier index shared across overlapping seeds so duplicate BFS setup is avoided; preserve the existing one-instruction-per-start/offcut invariant. Decode batching or parallel decoding is possible only against an immutable PE/Sleigh snapshot and must merge records deterministically.

#### 2. Embedded Media — priority 200

Source: [embedded_media.cppm](embedded_media/src/embedded_media.cppm). Trigger: memory_added. Enabled by default and in the full profile.

Scans initialized mapped PE memory for supported container signatures, then checks format-specific lengths/structure before accepting GIF87a/GIF89a, PNG, JPEG/JFIF, WAVE, MIDI, AU, AIFF or AIFC. The analyzer respects dynamic length conventions such as AIFF FORM lengths as represented for the PE language.

**Output and dependencies:** an EmbeddedMediaRecord, corresponding data object, and optionally analysis bookmarks. It uses the already parsed PE memory map; it does not invoke the instruction decoder.

**Optimization:** use a multi-pattern signature prefilter (or SIMD search) before format validation, and cache candidate offsets per immutable region-content fingerprint. Independent regions can be scanned in parallel if the implementation collects results locally and merges them into the mutable context on the manager thread.

#### 3. Apply Data Archives — priority 801

Source: [apply_data_archives.cppm](apply_data_archives/src/apply_data_archives.cppm). Trigger: memory_added. Disabled in raw options, enabled by the complete profile; effective only when archive paths are configured.

Validates configured archive files and their language/selection constraints, handles cancellation and duplicate selections, and records archive validation/application intent. The current native analyzer model has no Ghidra-style DataTypeManager archive application path, so successful validation does not apply archive data types to listing bytes.

**Output and dependencies:** transient archive-selection/validation records and diagnostics. The current legacy promotion adapter does not promote these records as data-type changes. It depends on configured files and source-language metadata rather than decoded code.

**Optimization:** memoize validation by canonical path, file identity/size/mtime and source-language key; hash only when identity changes. The larger improvement requires implementing a real native archive/type application contract, otherwise caching makes validation faster without changing what the analyzer accomplishes.

#### 4. Function Start Pre Search — priority 199

Source: [function_start_search.cppm](function_start_search/src/function_start_search.cppm). Trigger: memory_added. Enabled by default and in the full profile.

Loads only the pre-function corpus selected by the PE language/compiler constraints, parses masked hexadecimal/binary patterns, pattern pairs and XML action attributes, scans executable mapped regions, and records candidate addresses plus delayed constraints such as section, alignment, valid code, existing function, thunk, no-return and label actions. Candidates are retained in AnalysisContext rather than all being accepted immediately. Under the current Windows PE compiler specification, AMD64 has no pre-pattern corpus; i386 uses the Windows pre-pattern file.

**Output and dependencies:** pending start addresses/properties and later pattern bookmarks/functions. The ordinary Function Start Search, function-constrained and post-event phases consume this staged state. Results are Sleigh-validated before body creation.

**Optimization:** compile/reuse the parsed pattern trie/automaton by corpus identity and architecture; scan changed executable subranges only when event scope is precise. Avoid rereading every XML file and rescanning all bytes on repeated region events.

#### 5. External Entry References — priority 398

Source: [external_entry_references.cppm](external_entry_references/src/external_entry_references.cppm). Triggers: memory_added, code_added. Enabled by default and in the full profile.

Consumes external-entry seeds supplied by the PE loader or explicitly added to the context and inspects already-decoded instructions at those addresses. It checks that an entry is a plausible function boundary, including the fall-through predecessor and existing function/data guards, then calls AnalysisContext::create_function. It never disassembles an undecoded target by itself.

**Output and dependencies:** accepted functions/body/CFG and function_added. It depends on PE external metadata and on Disassemble Entry Points or other prior work to have decoded the entry. Callers can add non-export external entries through the context API.

**Optimization:** index external-entry addresses and predecessor fall-through relationships once; recheck only changed entry addresses when code events arrive rather than walking the whole external-entry collection.

#### 6. Non-Returning Functions — Discovered — priority 302

Source: [non_returning_functions_discovered.cppm](non_returning_functions_discovered/src/non_returning_functions_discovered.cppm), with shared indexing helpers in [non_returning_support.cppm](shared/src/non_returning_support.cppm). Triggers: code, external add/change, reference, function, PDB-symbol and flow-change events. Enabled by default and in the full profile.

Evaluates local function exits using decoded fall-through, references and simple-block reachability. It looks for independent post-call evidence (default threshold three), including data accesses after a call and paths that reach known no-return targets; a missing decode inside executable memory is deferred rather than treated as evidence. It follows reachable blocks so unreachable returns do not invalidate a target-only no-return path. Unresolved imported IAT operand relations do not count as discovered flow targets; the known-name pass remains responsible for explicitly modeled imports. Explicit PDB procedure no-return metadata is authoritative. A call-fixup that declares fall-through suppresses an unsupported heuristic mark. The analyzer tracks witness paths so later decoding can withdraw stale inferred flags and restore caller flow.

**Output and dependencies:** no_return flags, CALL_RETURN flow overrides on calls to confirmed non-returning targets, bookmarks and rebuilt caller bodies. With flow repair enabled, it also removes instructions and function entries reached only by unreachable jump, ordinary-call, and fallthrough paths after those calls become terminal. It uses known-name results, call-fixup facts, decoded code, references and PDB symbols.

**Optimization:** maintain a reverse call-site index and per-caller evidence dependencies; invalidate only callers whose callee or post-call witness changed. Reuse reachable-block summaries until CFG edges change. Retain the independent-witness threshold and path retraction rules when doing incremental updates.

#### 7. Shared Return Calls — priority 398

Source: [shared_return_calls.cppm](shared_return_calls/src/shared_return_calls.cppm). Triggers: memory, code, reference and function events. Enabled by default and in the full profile.

Checks direct unconditional jump references whose target is an existing function, rejects jumps to a function entry or internal body address when they do not satisfy the shared-return contract, and requires a single-flow instruction. Its conservative contiguous-target mode can discover a narrowly eligible adjacent target; conditional jumps remain disabled by default.

**Output and dependencies:** changes the jump’s flow override to CALL_RETURN and repairs the caller body/CFG. It consumes decoded flow and known function entries; no raw PE scan is involved. The decompiler’s flow provider later maps valid direct tail transfers to call-return overrides.

**Optimization:** index candidate jumps by destination and update only affected incoming edges when a function is added/removed. Keep the strict direct-jump, flow-count and same-function checks to avoid rewriting a conditional branch as a call.

#### 8. Call-Fixup Installer — priority 301

Source: [call_fixup_installer.cppm](call_fixup_installer/src/call_fixup_installer.cppm). Triggers: function add/change. Enabled by default and in the full profile, but useful only when call-fixup rules have been supplied.

Matches functions against already-provided compiler-spec CallFixupRule records and stores a fixup identity and supplied fall-through behavior on the function. This module does not parse compiler-spec XML and does not inject the fixup’s p-code payload into the decompiler.

**Output and dependencies:** transient function fixup metadata used by Non-Returning Functions to distinguish a declared returning call path. The current adapter does not generically promote this field.

**Optimization:** pre-normalize rule names into a deterministic lookup table and process only functions named by the triggering event. Full fixup-p-code support is a feature gap, not an optimization.

#### 9. Subroutine References — priority 399

Source: [subroutine_references.cppm](subroutine_references/src/subroutine_references.cppm). Triggers: code, reference and flow changes. Enabled by default and in the full profile.

Consumes materialized direct call references, including supported conditional and computed calls, and checks whether the target already has a function. It rejects fall-through destinations, preserves real existing functions, repairs precise one-address placeholders, and creates the target only after decoding has materialized the call flow. AnalysisContext::create_function performs FollowFlow-equivalent body traversal and overlap repair synchronously.

**Output and dependencies:** new functions, thunk relationships, body/CFG changes and function_added events. It does not search raw PE bytes; it depends on decoded instructions and references.

**Optimization:** index incoming call references by target and keep a set of unresolved targets. Revisit only targets whose function state or call-reference set changes, rather than rechecking the full reference map after every code event.

#### 10. Non-Returning Functions — Known — priority 97

Source: [non_returning_functions_known.cppm](non_returning_functions_known/src/non_returning_functions_known.cppm), with shared catalog/index helpers in [non_returning_support.cppm](shared/src/non_returning_support.cppm). Triggers: memory, external add, and function-name changes. Enabled by default and in the full profile.

Loads/normalizes the configured/default known no-return function-name catalog and matches it against PE imports/exports and available local/external symbol names before the discovered heuristic pass runs.

**Output and dependencies:** known-function no_return metadata and change events for downstream no-return flow repair. It is an early seed for Non-Returning Functions — Discovered; it does not need a decompiler pass.

**Optimization:** parse and normalize the catalog once per immutable catalog version, store it as a hash set, and process only new/changed external symbols. Avoid repeated case/scope normalization on every memory event.

#### 11. Function Start Search — priority 402

Source: [function_start_search.cppm](function_start_search/src/function_start_search.cppm). Trigger: memory_added; explicit prerequisite: Function Start Pre Search. Enabled by default and in the full profile.

Always performs the ordinary pattern search with the corpus selected for the PE architecture, even when Pre Search already retained candidates. Both phases contribute candidates to the same delayed state, matching Ghidra's separate `BulkPatternSearcher` runs. It rechecks prerequisites, executable bounds, current functions, instruction offcuts and valid-code constraints; accepted candidates are flow-disassembled and passed to create_function.

**Output and dependencies:** function/body/CFG plus decoded code and optional pattern-index bookmarks. It consumes candidates from Pre Search and produces function events for downstream analysis.

**Optimization:** make candidate state an indexed worklist by unresolved prerequisite; validate only candidates affected by new code/function/data facts rather than rescanning the complete candidate map.

#### 12. Function Start Search In Functions — priority 498

Source: [function_start_search.cppm](function_start_search/src/function_start_search.cppm). Trigger: function_added; explicit prerequisite: Function Start Search. Enabled when function_start_search is enabled.

Reconsiders delayed patterns whose action requires an existing function (validcode=function), intersecting them with the stored pre-search property map. It can apply labels/thunk/no-return properties to an existing function or materialize a matching start under the appropriate checks.

**Output and dependencies:** updated function properties and bookmarks. It specifically depends on already-created function boundaries and the staged candidate/action metadata.

**Optimization:** key candidate properties by containing function and consume the event’s new function entry directly. Avoid iterating candidates owned by unrelated functions.

#### 13. Function Start Search After Code — priority 898

Source: [function_start_search.cppm](function_start_search/src/function_start_search.cppm). Trigger: code_added; explicit prerequisite: Function Start Search. Disabled by default and left disabled in the complete profile.

This late phase rechecks delayed pattern actions whose prerequisites can only be satisfied after decoded code exists. It materializes eligible candidates using the shared validation/body-creation path rather than inventing entries from arbitrary code bytes.

**Output and dependencies:** possible newly discovered functions, code and bookmarks. It consumes pending Function Start properties and fresh decoded instructions.

**Optimization:** queue candidates by the exact instruction/prerequisite address that can unlock them; do not rescan all code or all pending candidates after each instruction event.

#### 14. Function Start Search After Data — priority 898

Source: [function_start_search.cppm](function_start_search/src/function_start_search.cppm). Trigger: data_added; explicit prerequisite: Function Start Search. Disabled by default and left disabled in the complete profile.

Rechecks delayed pattern rules whose action is gated by data materialization. It uses the same pattern constraints and flow-based function creation path as the other phases.

**Output and dependencies:** possible function/body updates after recognized data has been defined. It depends on delayed Function Start candidate properties and data-object events.

**Optimization:** maintain an address-indexed map from each data prerequisite to waiting pattern candidates; process only candidates touched by the new data event.

#### 15. Stack — priority 903

Source: [stack.cppm](stack/src/stack.cppm). Triggers: function add/change. Enabled by default and in the complete profile.

For each changed function, reads decoded stack-based operands and function-flow evidence to recover signed stack/frame-pointer displacements, stack-pointer deltas and frame allocation. It derives local/parameter widths from operand qualifiers and deduplicates by offset/size. Raw options leave stack-parameter creation disabled; the complete profile enables it.

**Output and dependencies:** stack locals/parameters, typed stack references and function changes in the legacy context. It depends on an existing function body and decoded instructions. The adapter does not currently copy generic local-variable rows into project events.

**Optimization:** operate only on changed function entries and cache immutable per-function stack summaries by body/instruction revision. Reuse decoded operands/p-code, but invalidate the whole affected function when its stack-adjusting control flow changes.

#### 16. Aggressive Instruction Finder — priority 901

Source: [aggressive_instruction_finder.cppm](aggressive_instruction_finder/src/aggressive_instruction_finder.cppm). Triggers: memory, code, function and data. Disabled in raw defaults, enabled by the complete profile.

Hashes masked bytes from the first two instructions of known functions, scans undefined executable bytes for likely routine starts, then validates pseudo-flow with a 4,000-instruction bound. It rejects overlaps with data, very short/non-informative routines, and ARM-specific filler/duplicate instruction patterns before accepting a candidate.

**Output and dependencies:** accepted candidate flow is disassembled, and functions/bookmarks are added. It depends on previously known functions, mapped executable bytes and Sleigh validation; it is intentionally a later, aggressive discovery pass.

**Optimization:** build a reusable masked-prefix hash index once per function revision and scan only changed undefined executable ranges. Run expensive pseudo-flow validation only after the cheap prefix/overlap filters pass. Parallel validation is plausible over a read-only snapshot, with deterministic conflict resolution for overlapping candidates.

### Constants, references, data, and listing annotations

#### 17. Constant Propagation — priority 596

Source: [constant_propagation.cppm](constant_propagation/src/constant_propagation.cppm). Triggers: code_added, function_added. Enabled by default and in the full profile.

The deep-dive details are in [Section 4](#4-constant-propagation-what-it-computes-and-what-happens-next). In short, it walks each function’s CFG with an abstract register/memory state, evaluates supported p-code operations, intersects equal facts at joins, and emits unique ConstantFact records with path-stability metadata.

**Output and dependencies:** transient constants plus constant_added events. Reference, x86 constant-reference and Windows resource-reference code can consume those facts. It does not produce a decompiler-ready durable constant table.

**Optimization:** incremental per-function invalidation, indexed CFG blocks, compact/interned varnode keys, persistent/shared immutable states, and a worklist that revisits only successors whose abstract state changed.

#### 18. Scalar Operand References — priority 598

Source: [scalar_operand_references.cppm](scalar_operand_references/src/scalar_operand_references.cppm). Trigger: code_added; explicit prerequisite: Constant Propagation. Enabled by default and in the full profile.

Examines decoded, non-flow scalar operands and accepts mapped, address-like values that pass size/duplicate/offcut/jump-table filters. Small constants and values with no mapped destination are rejected. It preserves operand index and avoids replacing stronger existing references.

**Output and dependencies:** operand-indexed scalar DATA references and address-valued data objects. It is ordered after Constant Propagation by explicit prerequisite, but its documented primary filter is decoded operand/mapped-range state; it is not a consumer of every propagated fact.

**Optimization:** process only instructions named by code_added, use an address-range index for mapped-target tests, and cache operand-to-target resolution by instruction content/decoder identity.

#### 19. Reference — priority 600

Source: [reference.cppm](reference/src/reference.cppm). Triggers: code, constant and external add; explicit prerequisite: Constant Propagation. Enabled by default and in the full profile.

Interprets p-code LOAD/STORE operations and RAM COPY input/output varnodes only when concrete values resolve into mapped memory. It attaches read/write access and operand facts while preserving stronger provenance. Code events can scope work to exact instruction sites; constant/external events currently cause broader refresh work.

**Output and dependencies:** deduplicated analyzer-origin DATA references. Data Reference is explicitly ordered after this analyzer; resource-reference and later reporting/decompiler query paths can use the references.

**Optimization:** keep reverse indexes from constant varnodes/external symbols to affected instruction sites so constant/external updates do not rescan every instruction. Decode p-code once per instruction revision and reuse it for the other p-code consumers.

#### 20. Data Reference — priority 602

Source: [data_reference.cppm](data_reference/src/data_reference.cppm). Triggers: data and memory; explicit prerequisite: Reference. Enabled by default and in the full profile.

Uses PE relocation entries as concrete evidence for pointer cells and also checks explicit pointer-sized data objects. Width is 4 bytes for PE32 and 8 for PE32+. It reads the value from mapped image bytes, follows only fully mapped targets, ignores executable relocation cells where appropriate, and never creates a function from a data-origin pointer.

**Output and dependencies:** data-origin DATA references; relocation-backed pointer cells can be materialized as data objects. It depends on PE relocations/data definitions, not the instruction decoder.

**Optimization:** index relocation cells during PE load and process only new data/memory regions or relocation cells. Avoid rebuilding and rereading the same relocation map on repeated memory events.

#### 21. Create Address Tables — priority 899

Source: [create_address_tables.cppm](create_address_tables/src/create_address_tables.cppm). Triggers: memory, data and code. Disabled in raw defaults; enabled by the complete profile, which selects alignment 8, minimum 4 entries and auto-labeling.

Scans initialized searchable regions for aligned runs of 32-/64-bit pointers. It checks target mapping, minimum pointer address, relocation guidance, offcuts, distance, target executable status, interior symbols/references, possible UTF-16 strings and instruction/data overlap. Runs can split at an interior referenced cell and resume later. A table-driven disassembly occurs only when every destination is executable and each target is an instruction start or passes a native one-instruction decode. Short tables may retain a byte index after pointer cells for switch analysis.

**Output and dependencies:** an AddressTableRecord, pointer data cells, one data reference per accepted cell, optional table/index labels and bookmarks, and sometimes decoded destination code. It does not yet associate the table with a switch instruction or repair case labels/bodies; that association remains the responsibility of switch recovery.

**Optimization:** cache pointer-target validation per region content and architecture/pointer shift; pre-index symbols/references and accepted table ranges; rescan only changed ranges. Candidate scanning can be parallel over disjoint immutable regions, but acceptance/overlap arbitration must be deterministic.

#### 22. ASCII Strings — priority 905

Source: [ascii_strings.cppm](ascii_strings/src/ascii_strings.cppm). Triggers: memory and data. Enabled by default and in the complete profile.

Scans accessible initialized memory for null-terminated ASCII runs with configurable allowed characters, minimum length (default 5), start alignment and end alignment. It applies existing data/reference conflict and substring policies. The original statistical NGram scoring model is not present in this native port.

**Output and dependencies:** string/data-object records and optionally bookmarks in the temporary context. It uses mapped bytes and listing constraints; it does not require decoded instructions.

**Optimization:** fast byte-class scanning with word/SIMD checks; retain the indexed set of accepted strings and scan only newly mapped/changed ranges. If the statistical model is added later, load it once and score only prefiltered candidates.

#### 23. Condense Filler Bytes — priority 905

Source: [condense_filler_bytes.cppm](condense_filler_bytes/src/condense_filler_bytes.cppm). Triggers: memory, function and data. Enabled by default and in the complete profile.

In Auto mode it samples the first undefined byte after each known function, chooses the most frequent sampled byte, then finds matching contiguous undefined runs and records them as alignment data. The configured fixed-byte mode bypasses dominant-byte inference.

**Output and dependencies:** transient alignment DataObject records; it consumes known function ends and undefined mapped bytes.

**Optimization:** keep a per-region histogram and gap index keyed by function-boundary revisions; update only boundaries affected by function changes. Avoid repeatedly walking every undefined byte on unrelated data events.

#### 24. Windows Resource Reference — priority 900

Source: [windows_resource_reference.cppm](windows_resource_reference/src/windows_resource_reference.cppm). Triggers: code, constant and external add. Enabled by default and in the complete profile.

Uses the existing PE resource tree and decoded x64 callsites. It resolves supported direct immediate arguments and bounded straight-line register expressions (copies, immediate add/sub, and LEA with one 64-bit base plus signed displacement) into the API’s exact argument register. Branches, calls, indexed/scaled LEAs, unsupported p-code and unsupported ABIs stop recovery rather than guessing.

**Output and dependencies:** resource references/bookmarks for supported APIs. It depends on the PE loader’s resource tree, Sleigh-decoded code and constant facts. It does not parse a second resource format.

**Optimization:** build an index from resource IDs/data offsets to resource leaves and reuse it across callsites; cache the small straight-line register-recovery result by caller/function revision. Calls can be analyzed independently after a read-only function snapshot is available.

#### 25. Windows PE x86 Propagate External Parameters — priority 905

Source: [params.cppm](windows_pe_x86_propagate_external_parameters/src/params.cppm). Triggers: code, external and function changes. Enabled by default and in the complete profile.

For external functions with a known signature, matches call references to their import slot, walks the callsite’s preceding push sequence, aligns the collected values with formal parameters, and records parameter evidence. It relies on existing signatures and the Reference analyzer’s relations; it does not infer PDB prototypes or duplicate PE import parsing. Its implementation also gates on PE machine and handles supported native machine metadata before attempting recovery.

**Output and dependencies:** external_parameter symbols and External Parameter bookmarks in the legacy context. It does not mutate the external function prototype. The adapter does not generically promote these symbols/bookmarks.

**Optimization:** index call references by external target and process only changed import/callsite/function facts. The present nested scan over externals and references is a clear candidate for avoiding repeated O(externals × references) work.

#### 26. x86 Constant Reference — priority 596

Source: [x86_constant_reference.cppm](x86_constant_reference/src/x86_constant_reference.cppm). Triggers: code, constant and function. Enabled by default and in the complete profile; no explicit prerequisite is declared.

Scans decoded x86/i386-or-amd64 instructions for LEA forms, uses a concrete operand or parses a printed address as fallback, then consults propagated register facts from the instruction’s p-code outputs. It rejects low values, resolves either a mapped VA or an RVA translated through the PE image, and only emits a reference for a mapped target.

**Output and dependencies:** analyzer-origin DATA references from LEA operands. This is a concrete downstream consumer of Constant Propagation facts and may be scheduled again on constant_added.

**Optimization:** narrow instruction scans to changed function/code addresses and cache LEA target resolution. Index constant facts by instruction/varnode rather than scanning the full fact collection for each output register.

### Names, IDs, types, and decompiler-based analysis

#### 27. Microsoft Demangler — priority 897

Source: [demangler_microsoft.cppm](demangler_microsoft/src/demangler_microsoft.cppm). Triggers: external, function add/change. Enabled by default and in the complete profile.

Parses a supported subset of MSVC decorated names: nested scopes; constructors/destructors; selected operators and vftable forms; templates; primitive/compound types, pointers and references; calling-convention codes; member/static functions; back-references; and supported data forms. It can attempt to decode/create an executable function when a decorated function symbol has no function object. It respects existing imported/user signature priority and the default-source filter. Aggregate layouts and parts of the full vftable grammar remain unsupported.

**Output and dependencies:** readable names, supported function signature metadata, and known scalar/pointer widths for global data symbols, plus possible function discovery. In legacy promotion, the adapter converts the function snapshot/name path but does not promote arbitrary legacy symbols or every demangled data object.

**Optimization:** parse each decorated name once and cache the parse tree by exact name/parser version; invalidate only when its owning symbol changes. Avoid repeated demangle attempts from both external and function events for the same stable identity.

#### 28. Function ID — priority 799

Source: [function_id.cppm](function_id/src/function_id.cppm). Triggers: function add/change. Enabled by default and in the complete profile.

Adapts native function bodies and PE relocations to the existing Function ID parser/hasher/database rather than implementing another hash database. It excludes external and thunk functions, applies minimum instruction/match bounds, and retains imported/user naming priority over a match.

**Output and dependencies:** Function ID names/bookmarks or match metadata on eligible functions. It depends on function bodies, decoded listing and configured FID databases; the shared adapter does not turn FID into an independent database copy.

The primary name can travel through a promoted function snapshot. Secondary Function ID symbols and bookmarks are legacy context records and are not generically copied by the adapter.

**Optimization:** memoize body hashes by exact instruction/relocation fingerprint and database file identity; query only new/changed function hashes. Reuse parsed database state across a run rather than opening/reindexing on each function callback.

#### 29. PDB Universal — priority 898

Source: [pdb_universal.cppm](pdb_universal/src/pdb_universal.cppm). Trigger: memory_added. Disabled by default and left off by the complete profile; available when a selected profile enables it.

Reads Microsoft PDB 7.0 MSF directly: validates the PE’s RSDS GUID/age or NB10 signature/age, parses identity/TPI/DBI module streams, and reads CodeView procedure/data/public/COFF-group records. It applies imported-priority function/global names and supported signatures; records CV_PROCFLAGS.IsNoReturn; handles member functions/hidden receivers; and exposes a typed declaration graph. Optional exact function RVAs restrict procedure creation while retaining data symbols.

**Output and dependencies:** transient PDB symbols/functions/types/signatures and no-return flags; the adapter has explicit conversion for supported PDB declaration graph, function prototypes, global data symbols and data types when promotion is enabled. Static members, virtual-base layouts, unsupported primitives and some source declarations remain metadata-only or skipped.

**Optimization:** retain parsed immutable MSF/TPI/DBI data keyed by verified PDB identity; lazily decode type records reachable from selected functions/symbols; use exact RVA filtering before expensive function materialization. Preserve the strict image/PDB identity gate.

#### 30. PDB MSDIA — priority 899

Source: [pdb_msdia.cppm](pdb_msdia/src/pdb_msdia.cppm). Trigger: memory_added. Disabled by default and left off by the complete profile.

On Windows, initializes COM, reads supported RSDS/NB10 identity from the loaded PE, calls DIA’s loadAndValidateDataFromPdb, then enumerates function and data symbols. A missing/mismatched identity fails before enumeration. Non-Windows returns an explicit unsupported-platform error; it does not substitute a stub list.

**Output and dependencies:** transient DIA-backed function/data symbols (and associated metadata supported by the wrapper), with a provider-load bookmark when enabled. It depends on Windows DIA and an identity-matching PDB. It is independent of the raw Universal reader in implementation, although both are in the registry.

**Optimization:** keep one validated DIA session per immutable PDB identity for the analysis run and enumerate only requested symbol classes/RVAs. Do not bypass identity validation or silently fall back between providers.

#### 31. Call Convention ID — priority 900

Source: [call_convention_id.cppm](call_convention_id/src/call_convention_id.cppm). Triggers: function add/change. Disabled in raw defaults, enabled in the full profile.

Selects non-external, non-thunk functions whose convention is unknown/default and which have usable typed parameter or qualified signature evidence; it excludes call-fixup functions and standard-library namespace functions. It builds short-lived native decompiler providers and reads the structured recovered prototype convention rather than parsing rendered C. Current provider architecture is Windows x64-specific.

**Output and dependencies:** a recovered calling-convention string on a function, preserving stronger signature provenance. It needs the function body, typed signature evidence, Sleigh/p-code and native decompiler.

That convention is stored on the temporary legacy function. The adapter does not currently convert generic analysis-origin calling-convention/signature fields, so it is not durable through ordinary legacy promotion.

**Optimization:** cache decoded p-code and immutable decompiler inputs keyed by function-body, prototype and decoder identity. This shares useful work with Parameter ID, Switch Analysis and Variadic analysis; do not share mutable native decompiler state across invocations.

#### 32. Decompiler Parameter ID — priority 901

Source: [decompiler_parameter_id.cppm](decompiler_parameter_id/src/decompiler_parameter_id.cppm). Triggers: function add/change. Disabled in raw defaults, enabled in the full profile; the full profile also enables stack parameter creation.

Runs the native decompiler for eligible non-external, non-thunk functions whose signature source is replaceable, whose parameter analysis is not complete/attempted, and whose body can be analyzed. It consumes structured ParamID input varnodes and final prototype data, preserves existing ABI storage/type facts when evidence only provides widths, and commits the signature update together with completion state.

This is a direct native frontend call: the module imports `decompiler`, constructs [`recode::decompiler::Decompiler`](../decompiler/src/decompiler.cppm), and calls `frontend.decompile(...)`; its [CMake target](decompiler_parameter_id/CMakeLists.txt) links `ReCode::DecompilerFrontend`. It does not call [`DecompilerService`](../decompiler/decompiler_service.cppm). The legacy manager invokes this callback synchronously, and the analyzer iterates its eligible functions one at a time.

For each eligible function, it builds providers over the current AnalysisContext: a memory provider reads mapped PE bytes; a p-code provider reuses a listing instruction only when its bytes exactly match the PE image and otherwise decodes through the production Sleigh decoder; and a prototype provider supplies committed callee signatures while replacing the analyzed root’s existing parameter types with width-matched `undefined` types so weak prior types do not bias ParamID. The analyzer constructs an x86-64 architecture description and bounds the frontend call by the function’s provider end or body end.

The analyzer does not parse rendered C into a prototype. It uses nonempty `c_source` only as one success gate; the structured `parameter_id_inputs` supply parameter measurements, while `recovered_prototype` supplies calling convention, return type, and variadic status. It maps recovered names/types/storage into `FunctionParameter` records, retains existing names and ABI storage where appropriate, then calls `AnalysisContext::set_function_signature` with analysis provenance and parameter-ID completion enabled. That mutation emits `function_changed` when facts or completion state change. Invalid/empty recovery is marked attempted so the mutable context does not repeatedly run the same no-op attempt; an empty measurement does not erase an existing parameter list.

**Output and dependencies:** structured parameter measurements/signature updates and parameter-analysis completion flags in the temporary function. It depends on function bodies, decoder, decompiler providers and available callee prototypes. Port limits include call-graph/return/option/architecture and split-storage gaps documented in its README.

The adapter’s explicit signature conversion is for supported imported PDB prototypes; it does not serialize generic analysis-origin ParamID measurements or completion flags.

**Optimization:** reuse the same immutable decode/p-code and architecture setup as sibling decompiler analyzers; skip or batch tiny/unusable bodies before provider construction. Cache results only against exact body/prototype/decoder semantics and invalidate on any signature/body change.

#### 33. Decompiler Switch Analysis — priority 902

Source: [decompiler_switch_analysis.cppm](decompiler_switch_analysis/src/decompiler_switch_analysis.cppm). Triggers: function add/change. Disabled in raw defaults, enabled in the full profile.

The complete algorithm and persistence consequences are in [Section 5](#5-switch-analysis-output-persistence-and-decompiler-use). It examines listed BRANCHIND instructions in the changed function body, decompiles at each branch, accepts only a structured recovered jump table whose branch_address exactly equals that branch, validates executable destinations within the body envelope, decodes them, adds computed-jump references and repairs the body.

**Output and dependencies:** computed targets/references, expanded body/CFG, temporary switch_recovered state and a switchD label. It depends on an existing function body, listed indirect branch, mapped PE bytes and native decompiler/Sleigh providers.

**Optimization:** memoize decompilation by exact body/instruction/decoder/prototype fingerprint; share decoded p-code with the other decompiler analyzers; parallelize independent functions only after moving to immutable input snapshots and deterministic output merging. Keep branch-address equality and body/executable filters.

#### 34. Variadic Function Signature Override — priority 1000

Source: [v.cppm](variadic_function_signature_override/src/v.cppm). Trigger: memory_added. Disabled in raw defaults, enabled in the full profile.

Implements a bounded printf/scanf-style format grammar, traces a literal format string through production p-code at supported callsites, and records representable format-argument evidence. It deliberately does not mutate the callee signature because the current model has no persistent call-site override table.

**Output and dependencies:** analysis bookmarks/evidence at callsites, not a changed callee prototype. It needs PE memory, P-code decoding, literal string bytes and call/import context.

**Optimization:** use already-materialized string ranges and decoded p-code caches; prefilter callsites to known format APIs and decode only candidate argument flows. Any eventual signature effect should be a separate call-site override model, not an unsafe global variadic prototype rewrite.

#### Native analyzer: Entry Materialization (outside the 34 legacy callbacks)

Source: [entry_materialization.cppm](entry_materialization.cppm). This is the only analyzer registered in the current project’s native AnalyzerRegistry.

Reads exact function and instruction totals through one-row pages from the pinned project query. If either collection is empty, returns a warning diagnostic asking the caller to load a primary binary. It has no mutation commands and declares no reusable content fingerprint. It checks a loader invariant; it does not walk PE bytes or replace any legacy analyzer above.

**Optimization:** the current bounded count query is already appropriate for this diagnostic. If the project query adds a constant-time count endpoint, use that without introducing a full collection read or a cache that could hide an empty-state transition.

## 4. Constant Propagation: what it computes and what happens next

The implementation is [constant_propagation.cppm](constant_propagation/src/constant_propagation.cppm), shared value records are in [analyzer_types.cppm](shared/src/analyzer_types.cppm), and the common body/CFG state is in [analyzer_context.cppm](shared/src/analyzer_context.cppm).

### Algorithm

For each eligible function with a CFG, the analyzer starts at its entry block and runs a bounded block worklist (4,096 block visits/iterations per function in the implementation). The abstract state contains a mapping from varnode locations to concrete integer values, a local abstract memory map, and a path-stability bit.

The evaluator handles copies/casts, zero/sign extensions, two’s-complement and boolean negation, MULTIEQUAL when all incoming values agree, PIECE/SUBPIECE, PTRADD/PTRSUB, integer arithmetic/logic/comparisons/shifts/division/remainder and related signed/carry/boolean operations. LOAD can read mapped PE bytes or an abstract stored value. STORE updates abstract memory when its address is resolvable. Values are truncated to the p-code output width. Division by zero and unsupported/unresolved operations become unknown; unresolved indirect control flow is not guessed. Calls invalidate register facts conservatively while retaining abstract memory facts.

At a CFG join, the merge keeps only values that agree on all incoming paths; conflicting or absent values are dropped. path_stable remains true only when incoming maps agree and the incoming state itself was stable. New unique facts are added through AnalysisContext::add_constant_fact, which emits constant_added.

### Result and consumers

The primary output is not an instruction rewrite and not a durable “constant table”; it is a set of transient facts of the form:

- instruction address where the fact was observed;
- p-code varnode/location identity;
- integer value;
- path-stability status;
- owning function entry.

The current source references these facts from:

- **Reference**, to resolve concrete p-code memory accesses;
- **x86 Constant Reference**, to recover mapped LEA destinations from propagated register values;
- **Windows Resource Reference**, for supported resource API argument flows.

Scalar Operand References is explicitly scheduled after Constant Propagation, but its primary algorithm is operand/mapped-range filtering rather than blanket consumption of all ConstantFacts.

The adapter does not serialize legacy_context.constant_facts(). If promotion is enabled and a consumer turns a fact into an analyzer-owned reference, the complete profile can publish the reference set; the numeric fact itself is still absent from durable state. The project decompiler gets the PE-backed p-code provider and project facts and computes its own dataflow. It does not load these legacy facts from SQLite.

So the practical answer to “we propagated constants; what next?” is: use a proven value to resolve references/resource IDs or other facts while the legacy analysis is running; optionally persist those derived references; otherwise the fact disappears with the compatibility context.

### Optimization opportunities

The current work is a good candidate for incremental dataflow:

1. Store the dependency from each fact to the exact p-code op/block/function that produced it; on a changed instruction, invalidate and recompute only that function.
2. Index blocks by start address. Avoid repeated linear block searches from worklist entries.
3. Use a compact/interned varnode key and immutable/shareable abstract states rather than copying string-keyed maps for every CFG edge.
4. Revisit a successor only when its incoming abstract state changes. Keep the conservative intersection and path-stability semantics.
5. Cache the instruction’s decoded p-code by bytes plus decoder identity and let the reference/resource/x86 passes consume the same immutable decoded form.
6. Add a native typed constant-fact contract only if a downstream consumer needs these facts after the run; then version the fact semantics and add exact read-set dependencies. Avoid persisting all transient facts just because they can be computed.

## 5. Switch Analysis: output, persistence, and decompiler use

The analyzer source is [decompiler_switch_analysis.cppm](decompiler_switch_analysis/src/decompiler_switch_analysis.cppm); the native decompiler integration is in [decompiler_service.cppm](../decompiler/decompiler_service.cppm).

### What it does

It reacts to function add/change events, excludes external/already-recovered functions, deduplicates candidate entries, and finds each listed indirect branch within the owner’s body. For each branch it creates a native decompiler with a PE memory provider and a Sleigh p-code provider, then decompiles the branch’s containing interval. Each branch is probed independently; an unsupported table does not prevent another branch in the same function from being analyzed.

It does **not** trust text that merely prints a C switch: those labels can refer to another dispatch in the same function. It accepts a structured recovered_jump_tables record only if its branch_address equals the exact BRANCHIND currently being processed. The selected targets must be executable and within the function’s body envelope. The current call uses expected-case count zero, so the legacy fallback that guesses simple return blocks is not used as target evidence.

For each accepted target, the analyzer:

1. calls disassemble_flow(target) so an as-yet-undecoded case body becomes part of the listing;
2. adds an analysis-source computed_jump reference from the dispatch branch to the case target;
3. adds a temporary switchD label at the branch;
4. rebuilds the owning function body/CFG so the case paths are reachable from the indirect jump.

It sets the temporary function.switch_recovered guard only after all known branch probes finish without cancellation/exception. This permits multiple switch tables in one function while leaving failed candidates retryable.

### What is stored

The adapter has no switch-table event or jump-table SQLite table. It also does not copy the legacy switch_recovered boolean or generic legacy switchD symbol to a project event.

With complete legacy promotion enabled:

- the analyzer-owned computed_jump references join the complete legacy-profile reference set; bounded `AnalyzerReferenceSetPart` events stage that set and one final `AnalyzerReferenceSetManifest` activates it, rather than publishing one event per switch or analyzer;
- newly decoded case instructions are serialized as ordinary ListingStateChanged events;
- repaired function body ranges, instruction starts and basic blocks are promoted through direct function-state events when complete legacy promotion is enabled.

With the default promote_legacy_analysis=false, the switch results in the temporary context do not become project rows. The analysis-run lifecycle still records the run.

### Where a computed-jump reference lives

The switch analyzer adds a legacy `Reference` to `AnalysisContext::references()` with the dispatch instruction as `source`, one validated case destination as `target`, kind `computed_jump`, and `analysis_source=true`. This is still temporary context state. `AnalysisContext::add_reference` deduplicates identical relations and emits a `reference_added` event when it adds one; that event can wake other legacy callbacks in the same run.

The adapter publishes references only when both gates hold: `promote_legacy_analysis` is enabled, and the caller ran the complete profile rather than a selected subset. It filters the full context vector to `analysis_source` rows and places all those rows under the shared producer ID `legacy.data-scalar-reference-profile` and the primary-artifact scope. Consequently, the durable row is marked as analyzer-produced, but its provenance does not retain a per-analyzer label saying “Decompiler Switch Analysis.”

The publication is a bounded sequence of `AnalyzerReferenceSetPart` events followed by one `AnalyzerReferenceSetManifest`, not a separate `ReferenceAdded` event per relation. Each part includes the scope, producer ID/version, input read-set fingerprint, publication ID, and its normalized rows; a part is capped at 4,096 rows and 4 MiB. The manifest records the total row count and ordered SHA-256 digest of every exact part payload. For a switch edge the important row facts are source branch, target case address, and kind `computed_jump`; legacy `analysis_source` becomes producer provenance, and the adapter sets `primary=false`. A canceled or incomplete publication leaves the previous complete scope queryable.

The append-only event log is authoritative. SQLite stores active analyzer and listing-derived references in `references_projection`, with integer address-space IDs, fixed-width packed unsigned address keys, kind, stable entity ID, producer/scope/version, read-set fingerprint, provenance, ordering, and optional reference metadata. `reference_scope_heads` selects the active set for each producer/resource scope. Part rows stay hidden until the manifest verifies every part and switches that head in its event transaction; an empty manifest withdraws only the exact owner/scope rows. Listing-derived direct-flow references use their own producer and are removed when their instruction or chunk is replaced. [`SoftwareModelProjection`](../../runtime/projections/software_model_projection.cppm) keeps no reference rows or address indexes in RAM; checked [`IProjectQuery`](../../core/contracts/project_query.cppm) reads use indexed SQLite pages in both directions and a batch target query for Listing ranges.

If legacy promotion is off (the project default), or the run is a selected analyzer subset, no complete reference-set publication is emitted. In that case the switch references disappear with the temporary legacy context; they are not in `references_projection` and cannot be queried after the run.

### How a later decompilation benefits

The persisted computed-jump references are visible to project query consumers, but the current `DecompilerService` does **not** load them as switch input. Its only `IProjectQuery::references_from` call is for classifying imported calls using an exact `call_return` flow override; a `computed_jump` edge has no such override and does not satisfy that check. The service’s own indirect-tail-dispatch helpers create temporary `computed_jump` values from the jump-table targets returned by the current native decompilation, then use them to decide whether target functions can safely be included as returning tail-dispatch blocks. Those temporary values are derived from the fresh native result, not read from the stored legacy reference set.

What can carry across a promoted run is the expanded function body and ordinary listing/instruction evidence, which bound the function supplied to a later decompilation. The native decompiler then performs its own jump-table recovery. The source does not show it consuming a serialized `switch_recovered` flag, a prior legacy table object, or the persisted legacy `computed_jump` rows as switch cases. Thus those durable rows are useful as project cross-reference/query facts and for legacy passes within the producing run, while later switch reconstruction is independent.

Within the legacy pipeline, `computed_jump` is also treated as a control-flow relation: non-returning analysis excludes such destinations from ordinary intra-function CFG traversal, and scalar-operand analysis suppresses a duplicate scalar edge when a flow reference already covers the same source/target. `Shared Return Calls` inspects jump-reference kinds, including computed jumps, as candidate jump relations. These are consumers of the temporary context reference vector during the same legacy run.

### Optimization opportunities

- Cache per-function native decode/p-code and architecture setup for the same function revision, with key material including exact body/instruction set, prototype, SLA fingerprint and relevant options.
- Avoid full function rescans after each table: keep a branch list indexed by function, plus per-branch completion/failure state.
- In future, run independent function probes on immutable snapshots and merge their references/body proposals deterministically. Do not parallelize today’s calls against the mutable AnalysisContext.
- Preserve strict branch-address matching, executable/body checks, cancellation and bounded decompilation. These are correctness guards, not overhead to remove.

## 6. Instruction events, event.log, SQLite, and batching

### The instruction model versus the durable listing snapshot

In memory, a [legacy InstructionRecord](shared/src/analyzer_types.cppm) contains the decoded Sleigh instruction, including its bytes, decoded operands, flow and full p-code operations. `define_instruction` stores this richer object in the temporary context.

The primary loader and the complete legacy profile both read the same pinned PE and compiled SLA. The loader publishes initial seed-function scopes as `sleigh` / `primary-binary`; after full analysis, the adapter updates the same candidate/scope identity. This keeps one canonical decode candidate for one binary/decoder pair while preserving other candidate identities. The adapter first writes an immutable instruction-chunk object, then returns a `ListingChunkPublished` event draft for the coordinator to commit. Caller-selected partial profiles remain isolated as `legacy-analyzer` / `legacy-profile` candidates because their output is not complete enough to replace a canonical scope.

`ListingStateChanged` is a separate direct-event path used for address-level instruction updates and compatibility fallback. Its payload is a delimiter-safe, escaped key=value string, not JSON. The fields are:

| Payload field | Meaning |
|---|---|
| id, space, address | Stable instruction entity and address |
| length | Decoded instruction byte length |
| mnemonic, assembly | Human-readable decode |
| bytes | Original instruction bytes as lowercase hex |
| instruction_mask | Byte mask, also hex |
| operands | Compact operand kinds, scalar values, object kinds/values and flags |
| flow_kind, flow_fallthrough, flow_terminal, flow_target | Control-flow summary |
| pcode_count | Number of p-code operations only; not their opcodes/inputs/outputs |

Direct `ListingStateChanged` retries are deduplicated with a SHA-256 content idempotency key over producer/source plus payload. Chunk publications instead use a stable producer/candidate/scope owner and an immutable object identity; full-profile output reuses the loader's canonical owner rather than creating a second candidate for identical bytes and decoder identity.

### Physical event-log format

[EventCodec](../../runtime/event_store/event_codec.cppm) encodes an event envelope deterministically, without writing C++ struct memory. Numeric metadata uses little-endian fixed-width values; each string is prefixed by a little-endian 64-bit length. The envelope includes event ID, global sequence, project, aggregate kind/ID, type, schema, timestamp, correlation/causation, source, idempotency key and payload.

[AppendOnlyLog](../../runtime/event_store/append_only_log.cppm) encodes **one batch as one physical frame**. The frame header carries magic, format version, encoded payload length and checksum. The frame payload carries a 64-bit event count followed by each length-delimited encoded envelope. The complete frame is appended and flushed; incomplete tails can be truncated/recovered. Events whose payload exceeds the default 1 MiB inline limit are retained content-addressably under event-blobs, and the log frame records a versioned payload reference (length plus SHA-256) rather than duplicating those bytes inline. Instruction events are ordinarily much smaller than this threshold.

### SQLite representation and redundancy

The event’s full hydrated payload remains in the authoritative event log or its retained-payload object. `event_history` carries searchable/presentation metadata, while selected details resolve the event through a rebuilt stable-ID locator index. A separate `instructions` materialized table stores direct `ListingStateChanged` rows: entity ID, address space/address, length, mnemonic, assembly, hex bytes, instruction mask, flow kind/fall-through/terminal/target, p-code count and source service. Chunk-backed Listing instructions are stored in immutable object chunks and referenced by publication events; their per-instruction snapshots are not copied into `instructions`. Neither path stores the full p-code stream. Compact operands remain in the direct event payload or chunk snapshot.

The software projection decodes the payload into a core Instruction, including operands/flow, and assigns a p-code instruction address, but it cannot restore the absent full Sleigh p-code operations. It also derives listing flow references from stored flow summaries. The decompiler uses the mapped PE provider and Sleigh decoder when it needs p-code again.

Therefore:

- instruction bytes are not the only stored instruction facts;
- the byte string and selected decoded metadata appear both in authoritative event history and the replaceable current-state instructions row;
- the history copy is needed for replay/audit; the row is indexed current state for queries;
- full p-code is not redundantly stored in both places—it is not stored in this event schema at all;
- the project’s SQLite file can be rebuilt from events.log, so SQLite’s current-state duplication is a projection design choice, not a second authority.

### Does batch insert exist?

There is a **batch commit**, but not a single multi-row SQL INSERT for instructions:

1. The event-store API accepts a span of drafts. One logical batch is encoded into one events.log frame.
2. SqliteProjectionStore::persist_batch runs BEGIN IMMEDIATE, loops over each event and executes the corresponding prepared/parameterized insert or upsert statements, then commits once. Any failure rolls back the batch.
3. The projection coordinator then applies the same committed batch in memory and publishes it to subscribers.

So the expensive durability transaction/WAL boundary is amortized across all instructions in the commit, but SQL row statements are still issued per event. This avoids exposing half a result batch. It is inaccurate to describe the current implementation as one bulk multi-values SQL insert.

### Persistence boundary by result type

| Result | Legacy temporary context | Durable path today |
|---|---|---|
| Loader entry/export instructions | Decoded while loading | Immutable listing chunks published as `sleigh` / `primary-binary` |
| Complete legacy-profile instructions | Full Sleigh objects in context | Replaces or extends the same canonical `sleigh` / `primary-binary` chunk scopes when promotion is enabled |
| Caller-selected partial-profile instructions | Full Sleigh objects in context | Isolated `legacy-analyzer` / `legacy-profile` chunk scopes when promotion is enabled |
| Functions/body/CFG | Context function and blocks | Promoted function snapshot/metadata or candidate evidence when enabled |
| Direct listing flow | Instruction flow summary | Stored in listing payload; projection derives direct/fall-through references |
| Analyzer references | Context Reference set | Complete analyzer-owned reference-set event on a complete promoted legacy profile |
| Function starts and body ranges | Direct FunctionSnapshot values | FunctionStateChanged events when promoted |
| Constant facts, strings, generic data objects, address tables, bookmarks, stack locals, embedded-media records, switch_recovered, generic legacy symbols | Context data structures | No generic adapter serialization; they are lost at adapter completion unless a specific conversion path exists |
| PDB functions/data symbols/types/signatures | PDB context records | Explicitly converted supported PDB facts when promotion is enabled |
| Analysis run status | Coordinator lifecycle | Start/terminal analysis-run events are committed even without promoted legacy findings |

The conversion list is grounded in [LegacyAnalysisAdapter](../../runtime/project/analysis/legacy_analysis_adapter.cppm). The table should be revisited whenever that adapter’s promotion contract changes.

## 7. Can analyzers be parallelized?

### Current answer

**Not within the legacy manager today.** Its callback API takes a mutable shared AnalysisContext; analyzers add functions, instructions, references, data objects, symbols and events while the manager dispatches more work. Running two of these callbacks concurrently would create races and nondeterministic conflict/overlap decisions. The priority queue’s serial callback loop is part of its current behavior.

**The new runtime also does not currently run sibling analyzers in parallel.** The scheduler topologically orders descriptors and awaits each triggered task with task.get() before proceeding. Its typed immutable inputs and result/command outputs are a better architectural starting point for future parallel stages, but today only one analyzer is registered. It also has a bounded cache/in-flight coalescing facility for opted-in, pure, read-only, output-free work; it does not cache mutations, and no current registered analyzer uses it for a useful fan-out.

**Parallelism already exists at a coarser level.** Analysis waves run as background worker jobs so project commits can proceed while the coordinator releases its commit lane. Independent projects or independent caller requests can use the worker pool, subject to service constraints. The decompiler code documents request-local architecture/function state and thread-local rendering, but that is separate from safe parallel execution of legacy analyzer callbacks.

### A safe route to parallel analysis

1. Treat each analyzer as a function from immutable, revision-stamped inputs to typed outputs. Avoid direct mutation of shared maps.
2. Declare complete input partitions and explicit prerequisites. Add event/data dependencies as declarations rather than relying on incidental priority.
3. Compute ready DAG frontiers, run only read-only work in parallel, and await the whole frontier.
4. Validate every result’s read set against a current project revision. Merge commutative outputs deterministically; reject conflicts instead of racing writes.
5. Keep context mutation, instruction/function overlap arbitration, and one atomic event commit on a serialized merge/commit lane.
6. Benchmark before broad migration. The likely early high-value parallel stage is independent immutable memory-region scanning, followed by per-function analysis after a stable function/body snapshot exists.

## 8. Cross-analyzer optimization priorities

These are source-derived opportunities, not measured speedup claims. The repository instructions require runtime evidence before claiming a performance improvement; no benchmark or production trace was run for this documentation task.

### Highest-confidence duplicated work

- **P-code/decompiler setup:** Switch Analysis, Parameter ID and Call Convention ID each build decompiler providers; Variadic analysis also decodes p-code. Share immutable decoded instruction/p-code and architecture artifacts by decoder/body/prototype fingerprint.
- **Repeated full scans on events:** x86 Constant Reference scans all instructions; Windows x86 external parameter propagation nests externals over references; Reference broad-refreshes on constants/externals; Function ID may revisit functions; several range analyzers reconsider whole mapped regions. Use event-address indexes, per-function revisions, and region content fingerprints.
- **Function Start pattern loading/scanning:** compile the bundled patterns once per corpus/version/architecture and maintain a candidate prerequisite worklist.
- **CFG dataflow:** make constant propagation incrementally invalidate/recompute only touched functions/blocks and share abstract states safely.
- **Pointer/data scans:** build PE relocation and mapped-range indexes once; update only affected regions/tables/string candidates.

### Parallelism candidates after the API boundary changes

- Independent PE memory-region scanning for media/signature/string/pointer candidate discovery.
- Independent function work for stack analysis, decompiler signature analyses, constant propagation, and no-return callers, provided every task reads a pinned immutable model and returns proposals rather than mutating the context.
- Independent table/case branches only when each task is bounded and outputs are merged with overlap and duplicate-reference arbitration.

### Checks to add before attempting speedups

- Count bytes/regions scanned, instructions and p-code operations visited, CFG iterations, duplicate candidates, decompiler attempts, cache hits/misses and emitted durable events.
- Attribute costs per analyzer invocation and separate input materialization, algorithm time, result merge and persistence time.
- Compare the current analyzer graph with the event-driven graph after each new prerequisite/read-partition declaration. Do not infer independence from priority numbers.
- Preserve exact PE/SLA identity, function body limits, offcut/overlap rules, cancellation semantics, read-set validation and the existing event idempotency contracts.

## 9. Confirmed behavior versus open limits

### Confirmed in current source

- The legacy aggregate registers 34 callbacks and the manager runs a serial event-driven priority queue.
- The modern project scheduler is separate, topological/priority ordered, typed-input based, and currently registers one analyzer.
- The PE loader persists initial entry/export listing and function seeds independently of legacy promotion.
- promote_legacy_analysis defaults to false; the adapter’s conversion list is explicit and partial.
- ListingStateChanged contains bytes and selected decode/flow/operand metadata, not full p-code.
- One event batch produces one append-only log frame; SQLite batches rows inside one transaction but executes per-event statements.
- Constant propagation emits transient facts used by reference-family analyzers, not a durable constant table.
- Switch analysis emits computed-jump references and repaired body evidence; there is no first-class durable switch-table record in the current adapter/schema path.

### Source-backed limits and follow-up

- Legacy promotion is incomplete for many analyzer-owned data structures. If those results must survive restart or be consumed by the new decompiler, add explicit typed event/projection contracts and update the adapter; do not assume the temporary legacy context is itself the database.
- The native scheduler’s single registered analyzer means the modern prerequisite scheduler is not yet exercising the legacy 34-node graph. A true runtime migration needs analyzer wrappers, complete input declarations, and tests for old outputs before replacing callbacks.
- Several Ghidra ports explicitly remain partial. See each feature’s GHIDRA_PORT.md, particularly [Reference](reference/GHIDRA_PORT.md), [Apply Data Archives](apply_data_archives/GHIDRA_PORT.md), [Call Fixup](call_fixup_installer/GHIDRA_PORT.md), [Switch Analysis](decompiler_switch_analysis/GHIDRA_PORT.md), [PDB Universal](pdb_universal/GHIDRA_PORT.md), and [MSVC Demangler](demangler_microsoft/GHIDRA_PORT.md).
- No performance measurements were collected. The optimizations above are engineering assumptions and should be validated with bounded telemetry spans and representative PE inputs before they are prioritized.

## 10. Source navigation

- [Legacy algorithms and their tests](README.md)
- [Shared legacy model and context](shared/README.md)
- [Runtime typed scheduler](../../runtime/analysis/README.md)
- [Project analysis coordinator](../../runtime/project/analysis/analysis_coordinator.cppm)
- [Legacy-to-project adapter](../../runtime/project/analysis/legacy_analysis_adapter.cppm)
- [PE loader and seed path](../../runtime/project/loading/primary_binary_loader.cppm)
- [Instruction event contract](../../core/events/code_events.cppm)
- [Event envelope codec](../../runtime/event_store/event_codec.cppm)
- [Append-only log](../../runtime/event_store/append_only_log.cppm)
- [SQLite projection store](../../runtime/storage/sqlite_projection_store.cppm)
- [Projection commit order](../../runtime/projections/projection_coordinator.cppm)
- [Native decompiler service](../decompiler/decompiler_service.cppm)
