# Shared Analyzer Runtime

This module owns the common analysis model and event-driven scheduler used by every analyzer submodule. The historical [`analyzer`](src/analyzer.cppm) module is a compatibility umbrella that re-exports the split modules below; each runtime class keeps its declaration and implementation together in one `.cppm` file.

## Navigation

- `AnalysisContext::is_thunk_candidate()` separates Ghidra's thunk-only scheduling predicate from the concrete destination resolver. It admits clean register-indirect terminal flows with an unknown destination for early function creation while `thunk_target()` remains empty, so the resulting function is not mislabeled as a resolved thunk.

- [`CMakeLists.txt`](CMakeLists.txt) contributes all shared modules to `ReCode::AnalyzerShared` and includes [`test_support/`](test_support/) and [`tests/`](tests/). The local [`build.bat`](build.bat) selects the focused root `shared_function_body` build and test mode.
- [`CMakeLists.txt`](CMakeLists.txt) contributes all shared modules to `ReCode::AnalyzerShared` and includes [`test_support/`](test_support/) and [`tests/`](tests/). The root [`build.bat`](../../../build.bat) provides focused `shared_function_body` and `analyzer_execution_trace` test modes.

- [`src/analyzer_types.cppm`](src/analyzer_types.cppm) defines the observable address, listing (including pointer targets and read/write reference access), function (including namespace-aware primary labels, pre-carving `FunctionCandidateProposal` evidence, call-fixup identity/fall-through metadata, and symbol/signature source priority), exact decoded-byte evidence, machine-independent decoder identity, event, option, result, per-analyzer progress metrics, and bounded flow-work progress values. `FunctionStartProperties::pending_existing_function_match` carries the `validcode="function"` pre-match breadcrumb only after the exact required function entry was absent. `AnalysisOptions::call_fixup_rules` carries explicit compiler-spec target-to-payload mappings into built-in analyzer registration without making the value model parse XML. The dedicated `function_name_changed` event separates primary-name updates from generic body/signature changes so name-dependent analyzers can subscribe narrowly. `AnalyzerDescriptor::priority_reentry_triggers` lets a descriptor opt in to narrowly scoped late metadata events that Ghidra can reschedule after the ordinary priority cursor has passed. Per-instruction traversal epochs avoid allocating a visited-tree node for every disassembly step, and body-walk epochs let a flow walk reuse decoded instruction records as visited marks; deterministic edge order preserves the body result. Progress metrics preserve callback duration, event/address traffic, and signed net artifact-family cardinality changes without claiming in-place refinements as new entities. It re-exports [`../../pe_loader`](../../pe_loader) and [`../../sleigh_runtime`](../../sleigh_runtime).
- [`src/analyzer_cancellation_token.cppm`](src/analyzer_cancellation_token.cppm) defines `CancellationToken` with atomic cooperative cancellation state.
- [`src/analyzer_base.cppm`](src/analyzer_base.cppm) defines the abstract `Analyzer` callback contract.
- [`src/analyzer_context.cppm`](src/analyzer_context.cppm) defines `AnalysisContext`, including PE/Sleigh ownership, disassembly, references, the legacy selected function map, and an optional separate proposal list captured before duplicate-entry rejection and overlap carving with exact decoded bytes for each instruction start, plus CFGs, strings, symbols, datatype archives, address tables, embedded media, PDB records, signatures, and observable state mutation. Its `register_storage()` adapter resolves an architecture register through the active Sleigh specification so analyzers can seed symbolic state without hard-coded register offsets. Completed flow expansions are cached on decoded instructions so overlapping entry seeds do not repeatedly walk the same graph; per-traversal epochs avoid allocating address-tree nodes, and incomplete disassembly walks leave expansion marks unset for safe resumption. Flow traversal preserves the existing parse-queue tiers and stages no more than 2048 decoded instruction prototypes at once, the `Disassembler.INSTRUCTION_SET_SIZE_LIMIT` from Ghidra 12.3. It then commits each batch in a fall-through-first, address-sorted branch walk modeled on `InstructionSet.BlockIterator`; call targets start a later batch, and call return sites remain in the current batch. Decode callbacks retain parse order while code/reference mutations follow commit order. This is a partial port: native does not yet model Java `InstructionBlock` start-address membership, all parse-conflict cutoffs, or processor flow-context propagation. The small call-commit fixtures compare both decode and explicit-reference order against Ghidra; broader graph cases remain under differential validation. Function-body walks use record epochs and iterator work queues instead of a per-candidate visited hash set and repeated instruction-map lookups; exact fall-through checks use the next stable map iterator with an address equality guard in ordinary listings, falling back to exact-key lookup when permissive overlapping code insertion places an earlier map node in between; exact function-entry barriers use a synchronized hash index while the ordered function map remains authoritative. A compact repair index tracks missing fall-through boundaries and unresolved direct jump destinations from committed bodies, then refreshes owners only after each newly decoded target's flow expansion completes; removing a temporary function-entry barrier also rechecks its predecessor bodies. This prevents a late-decoded reachable chunk from being claimed as a separate function without rescanning functions in the per-instruction loop. Shared Return body discovery retains a bounded set of stable instruction iterators so repeated candidate walks can reuse decoded branch targets without changing entry barriers or flow overrides; progress reports include cache hits and uncached lookups. Candidate validation builds normalized body ranges during the same instruction lookup pass. Reference duplicate and source-priority checks use identity indexes instead of rescanning the growing reference vector; flow overrides preserve `COMPUTED_JUMP` identity when mapping to `COMPUTED_CALL` and back, while the incoming-target index is built on first query so entry-point disassembly does not pay for a later analyzer's lookups. `add_string()` replaces only undefined code units by default and never widens a same-start string; the standalone ASCII Strings caller can opt into Ghidra's narrow rule for replacing one strictly contained same-type string whose end matches the unpadded candidate terminator. Function bodies always retain exact normalized ranges and instruction starts; `set_materialize_function_body_bytes(false)` lets short-lived benchmark contexts omit the duplicate per-byte tree, and `set_retain_function_candidate_proposals(false)` keeps duplicate-aware compact function-candidate identities, counts, and entry-to-producer attribution without retaining replay payloads. Standalone and oracle contexts retain expanded bytes and complete proposal evidence by default; the project compatibility adapter selects compact ranges and proposal fingerprints because persistence consumes neither expanded form. Temporary body-dependent analyzers can subscribe to committed function mutations without replacing the diagnostic/oracle observer. Non-chained PE runtime rows seed one-byte placeholders and retain their maximum inclusive end as metadata. They do not stop flow through row interiors: Ghidra's `FollowFlow` uses exact function-entry symbols as boundaries. Rebuilt bodies apply directional `CreateFunctionCmd` overlap carving so shared instructions have one owner. Thunk target promotion follows Ghidra's distinct creation paths: a new function candidate may release a target from another body when its directional overlap interval would carve those bytes before thunk resolution, while placeholder repair keeps the target-owner guard because Ghidra attempts resolveThunk before changing the existing body.
- After analysis has completed, the rvalue-qualified `AnalysisContext::take_references()` transfers the ordered reference vector to a publication layer without copying it. It is intended for a consumed temporary context; it does not run analyzer callbacks or alter the references' insertion/event order.

  For memory operands on indirect control-flow instructions, `CALLIND` creates a READ reference to the pointer cell and `BRANCHIND` retains an INDIRECTION reference. This mirrors [`CodeManager.addReferencesForInstruction()`](../../../../ghidra-12.3-jsonl/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/database/code/CodeManager.java) and is covered by [`KeepsImportOperandReferencesWithoutDecodingImportSlots`](tests/function_body_tests.cppm).

  When `RECODE_ANALYZER_PHASE_CACHE=1`, selected callbacks use a preferred queue that is drained before the ordinary queue, while each queue keeps its own priority order. This intentionally overrides priorities between the groups so cacheable calls finish first. The manager then checkpoints the context and deferred ordinary queue; events created by later ordinary work can schedule selected analyzers again through the ordinary queue, because those callbacks were not part of the checkpoint. Wildcard selection also places option-disabled no-op descriptors in the preferred queue so they cannot block selected work. If no selected callback ran, no empty checkpoint is written. The cache key binds the target bytes, resolved profile, selected analyzer sources and priorities, and shared scheduler/context/codec sources. `write_cache_checkpoint()` moves large collections through [`src/analyzer_context_cache.cpp`](src/analyzer_context_cache.cpp) so the BEVE writer does not duplicate the entire GTA5 context in memory; [`src/analyzer_manager_cache.cpp`](src/analyzer_manager_cache.cpp) owns the paired scheduler codec. Both codecs use the vcpkg [`glaze`](../../../vcpkg.json) dependency, kept out of exported module interfaces to avoid leaking Glaze's stream headers into consumer BMIs. Disable the feature by leaving the gate unset or setting it to `0`.
- AMD64 PE import state also includes one `_IMAGE_RUNTIME_FUNCTION_ENTRY` data unit per 12-byte `.pdata` row and loader-owned `DEFAULT DATA` references from its IBO32 fields at offsets 0 and 8. `AnalysisContext` creates these before analyzer scheduling; they are not output from or a substitute for the separate Data Reference analyzer.
- `AnalysisContext::make_isolated_decoder()` and its worker `decode_shape()` overload support analyzers that need bounded parallel reads from immutable PE memory. Each worker owns an isolated Sleigh translator; Listing maps and all context mutations remain on the analysis thread. AIF is the current caller, with serial/parallel output equality covered in its fixture tests.
- `AnalysisContext::make_isolated_decoder()` and its worker `decode_shape()` overload support analyzers that need bounded parallel reads from immutable PE memory. Each worker owns an isolated Sleigh translator; Listing maps and all context mutations remain on the analysis thread. AIF is the current caller, with serial/parallel output equality covered in its fixture tests.
- [`src/analyzer_registry.cppm`](src/analyzer_registry.cppm) defines `AnalyzerRegistry` and duplicate-name validation.
- [`src/non_returning_support.cppm`](src/non_returning_support.cppm) provides bounded reference indexes, exact function-body lookup, no-return catalog normalization, and caller-flow repair helpers shared by the separate Known and Discovered no-return analyzers. Caller bodies are rebuilt in the first incoming-call reference order, matching Ghidra's `ReferenceManager.getReferencesTo()` iterator instead of sorting caller entries by address; duplicate callers are rebuilt once after all flow overrides for the target are applied. After repair clears decoded instructions, surviving non-flow references into the cleared set requeue `code_added` callbacks at their source addresses, matching Ghidra `ClearFlowAndRepairCmd.repairFlowsInto()` calling `AutoAnalysisManager.codeDefined(dataRefSet)`. Native excludes outgoing references whose source instruction is also cleared, since Ghidra's preceding `ClearCmd` removes those edges before the replay scan. This is a scheduler notification and does not create code.
- `Function::instruction_starts` records flow evidence used to build the selected body, while globally decoded Listing instructions stay in `AnalysisContext::instructions()`. A `.pdata` one-byte placeholder therefore starts with an owned body byte and zero instruction evidence; the analyzer CLI counts oracle instructions by intersecting the global Listing with each function body, matching Ghidra's `Listing.getInstructions(body, true)` query.
- Direct flow references are materialized only from RAM-space Sleigh targets. Register, constant, unique, and other temporary offsets are values rather than PE virtual addresses, even if an offset numerically lands inside a mapped image range. Parsed IAT slots stay external even inside executable sections, so flow expansion does not decode their pointer bytes and the operand-reference analyzer can attach imported-call identity. An indirect jump's pointer-cell operand is recorded as `INDIRECTION`, matching Ghidra's `BRANCHIND` operand reference; an indirect call's IAT operand remains an external `READ`/data reference rather than a call edge. A no-return flag on that imported symbol alone does not trim the containing body. [`tests/function_body_tests.cppm`](tests/function_body_tests.cppm) protects both cases with executable mappings and a provider-tail oracle fixture.
- Thunk recognition resolves an indirect branch through a parsed import-address-table slot or an already-modeled pointer CodeUnit with a resolved DATA target; arbitrary indirect RAM bytes remain unresolved. This follows Ghidra's `CreateThunkFunctionCmd.getFlowingAddress()` pointer-reference path without inventing a target from raw memory. It follows Ghidra's p-code side-effect rule by rejecting `STORE` and `COPY` into address spaces while allowing arithmetic outputs that update RAM in place, such as `AND [global], 0`. For multi-instruction candidates it also follows unconditional local branches whose target is within eight bytes; a first-instruction direct jump retains Ghidra's early thunk shortcut. The [`body_ranges` fixture](tests/data/README.md) and [`analyzer_global_integration_tests.cppm`](../tests/analyzer_global_integration_tests.cppm) cover these control-flow cases alongside import, loader-marked pointer, and memory-arithmetic thunks.
- Default-source thunk labels follow Ghidra's `FunctionSymbol.doGetName()` rule after target resolution: imported or explicitly named targets supply their name, while a default-named local non-thunk target produces `thunk_FUN_...`. Explicit wrapper labels remain unchanged. A newly resolved name publishes the dedicated name event before the generic function-change event; the integration PE exercises its loader-named Guard CF dispatch target in [`function_body_tests.cppm`](tests/function_body_tests.cppm).
- A newly committed local function publishes a symbol-removal event only when Ghidra's `SymbolManager.getPrimarySymbol()` would find an existing primary label or a dynamic label created by an incoming reference; it then publishes function-symbol addition before `function_added`. Every resolved thunk publishes `function_name_changed` between symbol creation and function creation, even when an explicit wrapper name remains visually unchanged. Native uses its bounded explicit-symbol and incoming-reference indexes to model this callback without materializing every dynamic label. [`function_body_tests.cppm`](tests/function_body_tests.cppm) checks both empty-address and referenced-address cases, plus unchanged-export-name and imported-thunk cases.
- Entry-seed and instruction-flow execute policies are separate: `respect_execute_flag` mirrors `EntryPointAnalyzer`'s suspect-seed check, while `restrict_disassembly_to_execute_memory` mirrors the program-level Disassembler option (false by default). Direct flow can therefore decode initialized non-executable bytes by default, while block-added seeds still obey the analyzer's execute flag.
- `AnalysisContext::create_function_placeholder()` records a one-byte function body without decoding its entry, as used by PDB import and Function Start Search when a candidate decode would cross an existing Listing code unit. Normal `disassemble()` rejects predecessor offcuts and decoded ranges that would consume a later instruction start, matching Ghidra's non-overlapping Listing; the [`body_ranges` fixture](tests/data/README.md) covers the one-byte candidate boundary and overlap-carved empty bodies.
- Provider-seeded functions adopt the PE export name and imported source when an export shares their entry, so function-scope callbacks observe the same primary name Ghidra loaded before analysis. The integration fixture's `abort_path_one` provider entry covers this case in [`function_body_tests.cppm`](tests/function_body_tests.cppm).
- Rebuilt placeholder bodies snapshot flow before recursively creating a missing thunk target, then plan and apply the same direction-sensitive overlap carving as Ghidra's `CreateFunctionCmd.fixupFunctionBody()`. The [`body_ranges` PE fixture](tests/data/README.md) covers both ordinary shared blocks and a nested thunk whose lower-address return block remains with the wrapper.
- Full image analysis carries inclusive initialized-memory ranges alongside point seeds in `AnalysisEvent`; range metadata survives coalescing so EntryPointAnalyzer can decode functions without an entry instruction throughout newly imported blocks and repair one-byte bodies. Explicit seed-only analysis leaves those ranges empty.
- `AnalysisContext::instruction_range_overlaps` is the shared inclusive code-conflict query used by data producers and Function Start candidate validation. Ordinary non-overlapping listings need only ordered neighbors; permissive direct instruction insertion lazily groups exact intervals into every 4 KiB page they intersect, and page buckets only narrow candidates before the exact interval test. Data Reference telemetry records fallback index size, query count, and build time.
- [`src/analyzer_manager.cppm`](src/analyzer_manager.cppm) defines `AutoAnalysisManager` and its deterministic event scheduler. Initial memory seeds include every initialized mapped region so data analyzers receive read-only and non-executable storage as well as code. Event coalescing preserves first-seen address order while using address indexes for repeated event families and a unique-address append path for newly added code. Descriptors may explicitly allow selected metadata events to reenter an earlier-priority analyzer; the Known no-return analyzer uses this only for `function_name_changed`, so a later Function ID name can be checked before the queued discovered-flow pass. Its best-effort progress snapshots accumulate analyzer callback and finalization duration, input/output event records, per-invocation input addresses, and per-family entity collection deltas; observer failures remain isolated from analysis. Exact function/reference-derived totals are maintained at their mutation boundaries and read in constant time, preventing progress attribution from rescanning the growing context around each analyzer callback. Built-in feature registration is supplied by [`../analyzer_builtin.cpp`](../analyzer_builtin.cpp) through the aggregate target adapter to avoid a module import cycle.
- `AnalysisContext::ScopedEventPriorityFloor` and `disassemble_flow_at_priority()` retain historical trace/cache priority annotations. These annotations no longer suppress any subscribed callback: newly decoded code always requeues its subscribers, including earlier-priority analyzers.
- [`src/analyzer_execution_trace.cppm`](src/analyzer_execution_trace.cppm) writes opt-in schema-versioned JSONL traces when `RECODE_ANALYZER_JSONL_TRACE_DIR` is nonempty. Each run gets a unique folder with `analyzer-invocations.jsonl`, `deferred-function-creations.jsonl`, and one `details/<invocation>_<analyzer>.jsonl` file for every scheduled analyzer and `analysis_ended` callback. The shared stream writes exact input/output event batches, address lists, cache-queue selection, and before/after artifact counts. Full detail streams record committed mutation addresses, candidate decisions, and bounded work-progress checkpoints. Deferred-command rows include function-creation inputs, parent invocation IDs, per-target outcomes, command-emitted output events, artifact counts, and duration; command-scoped candidate-decision rows expose nested thunk creation or rejection reasons that occur after the originating analyzer callback has returned. The manager composes trace observers with existing oracle/CLI callbacks and restores them after the run. Trace writes stream directly to disk; they do not retain whole-run collections. File count and disk use grow with callback and event volume, so this is an opt-in diagnostic for runs whose trace output is needed.
- The shared analyzer target uses [`../../../observability/cpp/telemetry.cppm`](../../../observability/cpp/telemetry.cppm) for aggregate profile and per-analyzer spans; hot event/address loops are represented by counts rather than per-item spans.
- [`test_support/analyzer_test_support.cppm`](test_support/analyzer_test_support.cppm) contains shared GoogleTest fixture helpers and test analyzers.

- [`tests/function_body_tests.cppm`](tests/function_body_tests.cppm) verifies shared `AnalysisContext` body and CFG behavior, exact range-only benchmark storage and overlap ownership, retained and count-only candidate proposals, candidate survival and producer provenance before overlap carving, duplicate-entry and overlap handling, late-decoded jump-target repair, exact fall-through across decoded gaps and overlapping instruction starts, synchronized function-entry index removal, indexed reference deduplication across flow overrides, exact incremental artifact totals across metadata/reference mutations and function removal, scheduler event-address coalescing, thunk and flow repair (including ordinary call-target traversal and function-entry removal for dead no-return tails, reanalysis for incoming references anywhere within a cleared instruction's byte range, snapshot-before-target nested-thunk repair, Ghidra-compatible one-byte register handling, accepted in-place RAM arithmetic, imported indirect thunk resolution, rejection of unknown wide-register inputs, unresolved ordinary data-jump handling, a lower-address shared return, and preservation of the ordinary referring-body guard), executable IAT-slot exclusion, AMD64 chained runtime-function seeding, flow through provider rows, and directional overlap ownership, source priority, strings, signatures, and shared returns; its dedicated PE/oracle is under [`tests/data/`](tests/data/).
- [`GHIDRA_PORT.md`](GHIDRA_PORT.md) records the original Java behavior, transferred contracts, deviations, risks, and validation for the shared listing/function model.

## Priority queue semantics

`AutoAnalysisManager` dispatches every subscribed notification even when its producer has a later numeric priority.
An earlier analyzer can requeue and runs before later pending phases, matching Ghidra's `AnalysisScheduler`.
Historical event-priority and descriptor reentry annotations remain readable for trace/cache schemas but are not
dispatch gates. Older descriptions of opt-in metadata reentry above refer to the superseded priority-floor policy.

`AnalyzerDescriptor::one_time` models Ghidra's `setSupportsOneTimeAnalysis()`: later subscribed events are suppressed
after the first successful callback, including across repeated `analyze()` calls on one manager. Cache restoration
recovers completion from saved invocation counts and drops deferred duplicates; cancelled/failed callbacks remain
retryable. Function ID is the current BYTE/one-time consumer. Its exact executable/loaded AddressSet filtering remains
analyzer-local work.

Subscription lists are sorted once by priority/name, matching `AnalysisTaskList` notification order. Already queued
tasks execute FIFO at equal priorities by insertion sequence, not by name. Deferred disassembly commands share that
sequence space, so a later command cannot overtake an equally prioritized callback already waiting. Five
`AnalyzerManagerSchedulingTest` regressions in [`function_body_tests.cppm`](tests/function_body_tests.cppm) cover initial
subscription sorting, added/removed reentry, event-family FIFO, and both command/callback insertion orders.

Some Ghidra commands call `AutoAnalysisManager.startAnalysis()` while an analyzer callback is still active. The native
manager exposes `AnalysisContext::yield_to_higher_priority_analyzers()` for that case and temporarily drains ready
callbacks whose numeric priority is lower than the active callback's priority. Discovered No-Return uses this after
flow repair, matching `ClearFlowAndRepairCmd.repairFlowsInto()` before it returns to
`FindNoReturnFunctionsAnalyzer`. JSONL traces retain the true nesting (`outer start → yielded start/finish → outer
finish`) and keep each invocation's details in its own file. Deferred command queues that precede the next ready
callback remain owned by the outer scheduler and are not executed inside this yield yet; see the limits in
[`GHIDRA_PORT.md`](GHIDRA_PORT.md).

This is a queue correction, not a claim that every native descriptor matches a Java `AnalyzerType`. Subscription
migration must accompany algorithm changes, particularly the native constant propagation/x86 fact split. Sorting is
bounded by registered analyzers, not Listing entities; coalesced event budgets are unchanged. Correct reentry may
increase callback work until extra native subscriptions are removed. Large-binary convergence and memory remain to
be measured after that migration.

## Loader-owned header data

### Incremental Indirect-Branch Index

`AnalysisContext` indexes only instruction starts whose decoded flow kind is `indirect_branch`. Insertions and code
clears maintain this sorted index incrementally; Decompiler Switch Analysis queries only entries intersecting each
function body. Normal cost is logarithmic page/range lookup plus the indirect-branch candidates in those ranges,
not a traversal of unrelated instructions. The cache snapshot serializes the index (schema 10), so restoring a large
Listing does not reconstruct it with a full instruction pass. The index is capped at 2,000,000 entries, estimated
at about 160 MiB worst-case tree-node cost; on saturation or allocation failure it marks itself incomplete and the
analyzer uses the exact instruction Listing fallback rather than dropping targets. For the 200k-function/10M-instruction
planning scale, normal binaries are expected to contain far fewer indirect branches than instructions; the actual
count/heap should be measured on the GTA5 run. `AnalysisContextIndirectBranchIndexTest` verifies sorted, exact range
results and checkpoint round-trip. No index is allocated per function or per instruction.

Defined string components are retained in a separate, owner-keyed map rather than overlapping `data()` entries.
`defined_string_at()` resolves an exact ordinary/component string in indexed, owner-bounded time;
`string_components_of()` returns at most 64 local fields; `for_each_defined_string()` streams complete inventory only
for explicit reports and cache diagnostics. Header MZ/PE/section fields are therefore visible without replacing their
DOS/NT/section structures. Component records are not appended to the legacy `strings()` producer collection.

`set_string_components()` validates the entire replacement, compacts caller allocation capacities, and enforces
65,537 total fields, 64 fields per owner and a 32 MiB conservative retained metadata charge. No empty vector is added
to unrelated data/instructions/functions. Owner replacement releases that owner's fields; rejected changes preserve
them. Context checkpoints use schema 10, move components with their owners, validate bounded metadata before restore,
and reseed diagnostic observers without scheduling extra virtual-field callbacks. All four component cases and three
header/CString cases pass focused validation. The component-aware CLI matches the fresh Ghidra 12.3 ASCII fixture's
complete 21-row inventory, including ranges, datatype names and values; this is not whole-pipeline parity evidence.

`AnalysisContext` also defines loader-owned `IMAGE_DOS_HEADER`, optional `IMAGE_RICH_HEADER`,
`IMAGE_NT_HEADERS32/64`, and `IMAGE_SECTION_HEADER` data before analyzer callbacks. The DOS datatype includes its
program bytes below Ghidra's 64 KiB stub-reading cutoff and stops at a recognized Rich table. NT extent follows the
actual datatype directory count; untyped optional/header padding is not covered indiscriminately. This supplies the
defined-data conflicts needed by disassembly and string discovery without a binary-specific header-string filter.
The initial implementation preserves top-level structure extents; nested field datatype metadata and corresponding
automatic header references remain pending. Export DLL/name strings are now imported as unpadded
`TerminatedCString` records before analyzer callbacks, following the name-pointer table rather than an
ordinal-selected symbol list. Their source byte extents are independent of analyzer length/model/padding options.
Default ASCII display decoding preserves raw extents while replacing non-ASCII bytes, and alias targets are
duplicate no-ops. `AnalysisContextPeHeaderTest` covers placement, protection versus unused mapped padding, and exact
export CString extents. Markup stages expose aggregate creation/rejection counts. Export table cells/references,
comments remain pending. The five nested header string fields are now included by component-aware inventory;
current validation still does not claim full loader parity.

## Undefined alignment insertion

`AnalysisContext::add_alignment_data()` provides the narrow undefined-to-alignment insertion contract required by
Condense Filler Bytes. It validates the full mapped range and code/data conflicts before clearing anything, consumes
only stored undefined units, and preserves unaffected undefined prefixes/suffixes. Missing data records in mapped
memory are virtual undefined bytes, just as Ghidra's Listing factory supplies default Data lazily. Generic `add_data()`
remains unchanged. This operation visits only intersecting ordered-map entries and prepares at most three replacement
nodes; `AnalysisContextAlignmentDataTest` covers splitting, rejection without partial clearing, implicit undefined
memory, code conflicts, and invalid extents. All three insertion cases and five scheduler cases pass the focused shared
build; Condense Filler Bytes integration and the next full-suite rerun remain pending.

## Stack storage merge behavior

`AnalysisContext::add_stack_variable()` follows `NewFunctionStackAnalysisCmd.accumulateVariable()` for equal-width overlaps: it retains the first intersecting variable when that variable already has the incoming access width. The Stack fixture documents this compatibility edge case in [`../stack/tests/data/README.md`](../stack/tests/data/README.md).

## Bounded pseudo-instruction flow memoization

`AnalysisContext::decode_flow()` retains successful compact flow results for pseudo-subroutine validation. The cache is
local to one context and its immutable PE image, keyed by instruction address, capped at 65,536 entries, and FIFO
evicted; failures are not retained. The cap bounds retained state independently of the 200k-function/10M-instruction
planning baseline. A conservative estimate is up to about 11 MiB per active context including the FIFO address queue,
with no disk growth. Reference and
Data Reference completion logs/spans report per-callback lookups, hits, misses, evictions, and current entries so the
change can be rejected if the real workload has too few duplicate decodes to pay for the bounded memory. The focused
`ReferenceFlowDecodeCache.ReusesFlowFactsWithinOneContext` test checks same-context reuse; flow classification itself
continues to be validated against full Sleigh decode by the [`sleigh` tests](../../sleigh).

## JSONL execution traces

Tracing is disabled unless `RECODE_ANALYZER_JSONL_TRACE_DIR` is set to a directory. For example, from the repository
root:

~~~powershell
$env:RECODE_ANALYZER_JSONL_TRACE_DIR = 'build\analyzer-traces'
.\build\analyzer_cli.exe --exe services\analyzers\tests\data\test_analyzers_integration.exe `
  --config minimal --no-oracle --summary-json build\analyzer-trace-summary.json
~~~

Each analysis pass creates a unique `run-<epoch-ms>-<suffix>` directory under that root:

~~~text
run-.../
  analyzer-invocations.jsonl
  deferred-function-creations.jsonl
  details/
    00000001_<analyzer>.jsonl
    00000002_<analyzer>.jsonl
~~~

The shared stream has a start row and a finish row for every scheduler or `analysis_ended` callback. The rows share
`invocation_id`; a start row records the analyzer name, priority, trigger and callback methods, cache-phase choice,
exact input events/address batches, and aggregate artifact counts before execution. The finish row records the callback
outcome, duration, exact events queued by that callback, artifact counts afterward, and committed mutation counts.
Addresses are hexadecimal strings so JSON readers do not lose precision above 2^53.

In shared invocation and deferred-command summaries, aggregated `code_added` output is serialized as exact, sorted,
merged byte ranges; `addresses` contains those range starts. This avoids a single enormous JSONL row containing every
decoded instruction start alongside the same bytes repeated as ranges. Per-CodeUnit mutations and captured instruction
lengths remain in the analyzer detail files, so the summary compaction does not remove the detailed trace.

The deferred-command stream records `function_creation_command_started`, command-scoped
`function_creation_command_decision` rows, one `function_creation_command_target` per processed address, and
`function_creation_command_finished`. These rows share a manager-wide `command_id` and the
submitting `parent_invocation_id`; restored commands without a live analyzer parent use zero. Start rows include the
ordered target entries and artifact counts before execution. Target rows record created/repaired/already-present/rejected
or cancelled results. Finish rows include outcome counts, command-emitted output events, artifact counts afterward, and
elapsed microseconds. This lets trace consumers attribute a manager-applied `CreateFunctionCmd`-equivalent result to the
analyzer that requested it, even when priority scheduling runs the command after the analyzer detail file has closed.
For deferred `code_added` output, native rows also include each committed CodeUnit's inclusive byte range, derived from
the captured instruction length. Ghidra may group adjacent CodeUnits into larger ranges; the differential comparator
merges ranges and compares byte coverage so grouping differences do not look like missing decoded bytes.
Command-decision rows capture candidate outcome, reason, conflicting owner, and bounded causal facts during nested
creation, including whether an already-owned thunk target could be reclaimed by the wrapper body.

The matching detail file starts with `invocation_started` and ends with `invocation_finished`. In between, records use
one of these types:

- `mutation`: committed context event kind, address, mutation sequence, and removal state. Reference mutations also
  include the destination, normalized reference kind, optional operand index, and read/write access so the differential
  tool can compare relation multisets even when the two runtimes deliver mutation notifications in different orders.
- `function_candidate_decision`: candidate entry, producer, accepted/rejected/deferred/observed outcome, reason, and
  conflicting owner when present.
- `entry_point_seed_decision`: Ghidra-compatible Entry Point seed stage, outcome, reason, and optional symbol or
  validation facts. The trace comparer checks address/stage/outcome/reason as an ordered stream separately from
  function creation decisions.
- `work_progress`: the analyzer's bounded phase checkpoint and completed/total, instruction, reference, and function
  counts.
- `disassembly_instruction`: address and byte length for each successfully decoded instruction in the active
  `Disassemble Entry Points` callback. These opt-in rows preserve decode order separately from mutation notifications,
  whose event batching can differ between native and Ghidra. They are diagnostics, not a retained analysis result.

Every row has `schema_version`, `run_id`, `invocation_id`, and a per-file `sequence` that increases in append order.
Mutation rows additionally carry `mutation_sequence`, the context's global mutation ordinal; it is distinct from the
per-file order and is not used to reorder detail rows. This keeps analyzer decisions and state changes in the exact
order the callback produced them. JSONL is append-only during the run, so an interrupted run still leaves earlier complete rows readable. If tracing cannot be initialized or a write
fails, the analysis result contains a trace error and the summary points to the partial run directory. The CLI summary
includes a run-to-directory list and total callback count when tracing is enabled. Existing OpenTelemetry records and
oracle differential reports are unchanged.

`RECODE_ANALYZER_JSONL_TRACE_DETAIL` controls per-callback detail volume. It defaults to `full`; set it to `decisions`
to retain candidate/seed decisions or `commands` to keep only callback boundaries in per-callback files. Both compact
modes retain the shared invocation/deferred-command streams and omit per-mutation, work-progress, and decode rows.
For example:

~~~powershell
$env:RECODE_ANALYZER_JSONL_TRACE_DIR = 'build\analyzer-traces'
$env:RECODE_ANALYZER_JSONL_TRACE_DETAIL = 'commands'
~~~

Run the focused writer/manager integration test with `cmd /c build.bat analyzer_execution_trace --test` from the
repository root. The complete analyzer mode includes this test as well.

For a bounded per-callback relation comparison, add `--reference-edge-diff` to
[`compare_analyzer_jsonl.py`](../../../tests/ghidra_analysis_oracle/data/compare_analyzer_jsonl.py). The comparer
keeps up to 100,000 distinct edges per callback by default; use `--reference-edge-limit` to change that bound. This
reports reference identity differences separately from the first raw trace-order difference.

The trace records observable scheduler inputs/outputs and context decisions, plus the progress checkpoints analyzers
already publish. It does not dump every instruction visit for every analyzer. The dedicated decode-order diagnostic is
limited to successfully decoded instructions in `Disassemble Entry Points`; it writes one small row per instruction and
is intended to separate traversal order from mutation-notification order. Keep tracing off for ordinary analysis; large
binaries can produce many detail rows and a large shared address stream.

- Each decoded `InstructionRecord` retains its `code_added` mutation sequence and the analysis-run generation in which Reference last consumed its source callback; each `Reference` retains the sequence when that edge entered the context. Shared Return uses the separate timestamps to reconstruct callback-visible facts, while Reference replays x86 edges added during the current run and leaves sources from earlier manual phases alone. The context cache schema is version 7 so checkpoints without these fields are rejected; the manager cache key includes the same schema version.

Feature-specific implementations are sibling directories under [`../`](../), and their tests and fixture data remain isolated from this shared runtime.

## Bounded project state access

`AnalysisContext::project_query()` exposes the revision-pinned [`IProjectQuery`](../../../core/contracts/project_query.cppm) to legacy analyzers. `visit_project_function_snapshot_batches()` walks persisted functions through its keyset cursor in pages capped at 512 snapshots; it does not clone them into the mutable legacy function map. `visit_project_data_object_range_batches()` streams selected data objects from one inclusive address range through the indexed start cursor, validating each page and retaining at most 512 rows. ASCII Strings uses this stream to preserve overlap with persisted selected Listing data while scanning a reopened or migrated project. `visit_project_memory_reference_batches()` walks references whose source is inside the current mapped-memory region catalog, merging overlapping regions and reading one 512-reference keyset page at a time; the catalog is capped at 65,535 rows and 32 MiB of accounted payload. `visit_project_instruction_reference_batches()` merges pinned Listing instruction batches with the local instruction overlay, then reads each source's outgoing references through one set-oriented SQLite query per bounded instruction batch and 16-reference per-source pages. A joined callback holds at most 512 instruction records and 8,192 references; high fan-out sources are paged before the next batch, and no project-wide reference vector is built. `visit_project_listing_instruction_reference_batches()` combines that persisted outgoing-reference reader with full persisted instruction views and the local instruction overlay. Its callback supplies the instruction batch, one bounded reference page, the page offset, and whether another page follows. Subroutine References uses it to discover call targets from project-backed Listing and references on repeat runs without hydrating the mutable instruction/reference maps. Reference uses it for broad rescans, re-decoding candidate persisted instructions into a transient batch capped at 512 rows, then replaying persisted outgoing DATA edges through the same source decision path used for local references. High-fan-out sources are revisited page by page without retaining their complete relation set. `visit_project_listing_instruction_view_batches()` exposes full persisted instruction payloads through short-lived views, merges same-run local decodes in address order, and lets the local row override a duplicate persisted start. It holds at most 512 views and copies no bytes, operands, or p-code; persisted pointers expire when each visitor callback returns. Exact persisted Listing starts and function entries are checked in batches of at most 512. `project_incoming_reference_flags()` reads one indexed incoming reference per target for bounded batches of up to 512; Reference uses it alongside local incoming indexes so string and pointer overlap checks see persisted xrefs after reopen/migration. These streams do not hydrate the respective mutable compatibility maps. The separate local overlays remain available through `functions()` and `references()`. `ProjectModelReadSource` supplies bounded test/provider seams when a live project query is not supplied. Existing Listing streaming, function-owner/entry batch checks, and inferred-reference lookups are also part of this query-backed read surface. Broader query-backed access for the remaining analyzer input families is still pending. Consumers should use these bounded operations rather than treating the compatibility maps as a complete snapshot of a reopened or migrated project.

`AnalysisContext::create_project_coverage_function()` requires the caller to classify the new owner explicitly. Pass
`undefined=true` only for a reference-supported entry whose bounded CFG body was accepted as a possible function; pass
`undefined=false` for a residual coverage owner created solely to ensure a decoded instruction has a function owner.
Both paths validate exact normalized body ranges against persisted and current-run owners before emitting a function
event. The Undefined Function Coverage analyzer documents the CFG selection and residual coverage policy in
[`../undefined_function/README.md`](../undefined_function/README.md).

Undefined Function Coverage checks `project_incoming_reference_flags()` after its simple or isolated block model has
chosen and validated a complete candidate entry. It needs only one indexed reference at that exact target; same-run
references are read from `reference_indices_to()` first. The check accepts persisted data/vtable references and flow
references, while an xref to an interior candidate cannot substitute for evidence at the selected function start.
