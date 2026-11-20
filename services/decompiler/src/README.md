# Ported Engine Sources

This directory contains the native Ghidra decompiler engine copied mechanically from
[`Ghidra/Features/Decompiler/src/decompile/cpp`](../../../../Ghidra/Features/Decompiler/src/decompile/cpp).
The module source selection is maintained in [`../CMakeLists.txt`](../CMakeLists.txt), and every
ported implementation unit retains a provenance comment naming its upstream file. The aggregate
interface [`ghidra_decompiler.cppm`](ghidra_decompiler.cppm) contains the mutually dependent
declarations, while the remaining `.cppm` files preserve each original implementation unit.
The directory contains address/space and p-code primitives, `Funcdata`, flow/heritage/merge/type
recovery, action rules, structured control-flow support, the C/Java printers, the C declaration
grammar, Renoir graph export, graph signatures, and parameter measurements.

The optional C++ printer mode qualifies terminal P-code operation names with `::re::`. The
[source materializer](../../source_materialization/src/README.md) provides matching terminal functions.

The four formerly incomplete boundary units are now self-contained modules: [`grammar.cppm`](grammar.cppm)
contains the generated C declaration parser and its lexer/parser integration, [`graph.cppm`](graph.cppm)
contains Renoir graph serialization, [`signature.cppm`](signature.cppm) contains graph-signature hashing,
and [`paramid.cppm`](paramid.cppm) contains parameter-measurement analysis. Their implementations are
embedded in the corresponding `.cppm` module units and do not include legacy `.cc` files, legacy headers,
or depend on paths outside this project. The generated Bison parser retains its private table macros as
code-generation details; no legacy include-guard macro is used to assemble the module.

The standalone boundary is implemented by [`decompiler_impl.cppm`](decompiler_impl.cppm) and declared by
[`decompiler.cppm`](decompiler.cppm). Those files are adapters only: all analysis algorithms run
from the ported engine sources and p-code enters through the provider contract. Sleigh compiler
and decoder implementations are intentionally absent; the production decoder remains in
[`../../sleigh_runtime`](../../sleigh_runtime).

The provider contract's [`ConstantFormatDescription`](decompiler.cppm) supports an optional encoded width,
which is applied by [`decompiler_impl.cppm`](decompiler_impl.cppm) before native dynamic-symbol formatting.

`AnalysisOptions::cpp_features_enabled` is an opt-in printer mode, defaulting to `false`. When enabled, [`interface_runtime.cppm`](interface_runtime.cppm) uses the native C expression/type printers to render `static_cast` for C++-invalid object-pointer conversions, including explicit P-Code casts. It does not add helper templates or rewrite assignment text after decompilation. The project runtime opts in when it constructs its decompiler service; direct decompiler users remain in the default-off C mode unless they request the flag.
In C++ mode, the printer can project a same-width P-Code cast onto a sole scalar member of a structure or a one-element array. It requires the member to occupy the complete cast storage at each level. Whole aggregate copies remain governed by native field resolution. Array elements selected after a control-flow merge retain their element type, and address expressions retain ordinary array decay.

The x86 long-double and forced integer-format coverage is implemented in
[`../tests/decompiler_datatests.cppm`](../tests/decompiler_datatests.cppm).

`DecompilationResult::high_pcode_cache` holds a session-local handle to a native `Funcdata` graph produced by full analysis or restored from JSON. `Decompiler::redecompile_from_high_pcode` validates that the function body and ABI layout are unchanged, applies same-width source type updates from a new provider prototype, removes the previous C pass's synthesized casts, and reruns only native type recovery and cast insertion over the retained High-Pcode graph before printing C. It skips provider decoding, native flow, and the full action pipeline. `serialize_high_pcode_cache` emits outer JSON envelope version 4 and portable graph version 8. The graph DTO uses dense cache-local IDs, named address spaces, decimal offsets, unique canonical enum names for P-Code operations, operation/block references, CFG edges, stable call targets, semantic function state, full-width Varnode masks, and the original root ABI prototype. The persistent envelope omits the human-readable native diagnostic listing because that listing may contain process-local object addresses. `deserialize_high_pcode_cache` validates the format and architecture fingerprint, then materializes fresh native objects in the importing `Decompiler`; the JSON contains no session token, native pointer, or address-sized encoding of an `FSPEC` call-spec pointer and can be stored across process restarts. A graph digest detects accidental JSON corruption. A full re-decompilation of a function replaces and invalidates its in-memory graph. The regression destroys the producing `Decompiler`, writes the JSON to a temporary file, reloads it, imports it into a fresh instance, compares full C output after two direct re-renders and the JSON-backed render, and verifies the importer performs no provider decoding in [`../tests/decompiler_integration_tests.cppm`](../tests/decompiler_integration_tests.cppm). Structured switches and anonymous datatype shapes without a portable descriptor remain unsupported and fail import/serialization with an error.

`TypeDescription` also supports exact provider structure bit-field ranges through
`TypeBitFieldDescription::byte_offset`, `bit_offset`, and `storage_length`. Runtime project types set
`explicit_bitfield_layout`; standalone decompiler providers can continue using declaration-order group packing.
The native materializer validates integer storage, range bounds, and overlap before installing exact field ranges.
[`../tests/decompiler_datatests.cppm`](../tests/decompiler_datatests.cppm) covers extraction using explicit offsets.

Provider `TypeKind::unknown` descriptions materialize as native `TYPE_UNKNOWN` base types, preserving width-only names such as `undefined8` instead of treating them as signed integers. The editable-prototype regression is in [`../tests/metadata_provider_tests.cppm`](../tests/metadata_provider_tests.cppm).

When a root provider prototype has no return storage and declares a non-void `TYPE_UNKNOWN` result (such as GZF `undefined8`), [`decompiler_impl.cppm`](decompiler_impl.cppm) leaves native return-location recovery open so `ActionOutputPrototype` can use the analyzed `RETURN` data-flow. Typed scalar results, structures/unions, explicit return storage, hidden returns, void results, and bodyless callee prototypes keep their existing ABI locking behavior. [`../tests/decompiler_integration_tests.cppm`](../tests/decompiler_integration_tests.cppm) covers an `undefined8` GTA5-style result carried in XMM0 despite the default integer-return location being RAX, while existing aggregate tests guard the distinct struct/union ABI rules.

`AnalysisOptions` maps provider-owned flow and C-printer settings through the native option dispatcher. It can cap function instruction traversal, opt into recoverable truncation when the limit is reached, and suppress C casts; the last option deliberately exercises the printer's visible warning-comment contract. Default values preserve the native engine's existing behavior.

When `decompiler=TRACE` is enabled, successful p-code rule rewrites are stored as
ordered JSONL events in bounded per-ActionPool log bundles instead of one log
record per rewrite. Each event preserves the action/rule names, before/after
opcode, p-code address, change count, and apply count; partial bundles identify
their sequence and whether the pass stopped early. The ordinary INFO default
does not emit these rule details.

Output diagnostics use a separate required path: every warning inserted through `Funcdata::warning` or `warningHeader` becomes a WARN log and a typed `decompiler.diagnostic` span event with the output comment body, stable code, origin, scope, and function/address. Every live native warning call-site supplies its code and origin explicitly; flow, jump-table, type, prototype, variable-map, symbol-map, merge, and restart warnings therefore remain separately queryable. C rendering reconciles captured warning comments against the final source and emits required WARN/ERROR records for uncaptured warnings, rendered error comments, and warning-count mismatches. The mandatory path is independent of configured severity filters. Optional native action/rule warning toggles use `action.applied_warning` or `rule.applied_warning` and retain the readable identity as a bounded span/log attribute. Native exceptions and provider-contract failures have stable error categories and failure stages; nested error capture prevents a second service-boundary ERROR for an already-recorded native failure.

ActionGroup spans include a capped profile of up to 16 leaf actions. Each profile item records its readable action name, child order, duration, application-count delta, transformation-change count, retained P-code operation count, and Varnode count before and after the pass; merge attempts, successes, COPY splits, and intersection rejections are aggregated at the same boundary. Aggregate ActionPool spans retain up to 16 successfully applied rule identities and application counts, total changed-rule count, and explicit identity truncation, along with test/application counts, ratio and amplification summaries, trace bundle counts, and optional snapshot duration/size/truncation. These are stage-level aggregates; the implementation does not create an event per normal rule attempt or IR item.

`decompiler.variable_mapping` reports stack range/hint sizes, mapped and unmapped bytes, parameter/local/fake-input entries, aliases, recommendations, and overlap results. `decompiler.type_recovery.summary` reports readable metatype and width buckets, locked and inferred concrete types, unknown fallbacks, casts, and pointer arithmetic. `decompiler.jump_table.assisted_model` records bounded user-op sizing decisions; `decompiler.jump_table.assisted_emulation` records index width, case/address counts, default-target presence, and typed failure categories. `decompiler.jump_table.assisted_recovery` records the returned mode and resulting table size; the enclosing `decompiler.jump_table_recovery` span retains the final branch-level outcome. Pre-structuring flow CFG counts are distinguished from the transformed High CFG captured after native actions. Global metadata attributes distinguish provider data/function installation, reuse, aliases, synthesized external function shells, name collisions, and rejected mappings.

The result materializer separates raw instruction, markup-node, SSA provenance, transformed High CFG, instruction provenance, and debugger mapping copies into child spans. It reports copy counts, phi inputs, operation/markup links, CFG edge categories, and semantic/data-flow/coverage source mapping counts. Decompiler stage and function metrics use bounded result, processor-family, and input-size dimensions; `RECODE_DECOMPILER_SLOW_STAGE_MS` can enable required slow-stage WARN records, while `RECODE_DECOMPILER_RESTART_AMPLIFICATION_WARN` enables required WARN records for excessive repeated action work. The in-memory telemetry capture checks warning parity and stage-span complexity fields in [`../tests/decompiler_integration_tests.cppm`](../tests/decompiler_integration_tests.cppm).

Set `FunctionDescription::capture_provenance` to request the additional
viewer-oriented artifacts. `DecompilationResult` then exposes the native Clang XML markup, stable
[`ClangMarkupNodeProvenance`](decompiler.cppm) IDs, value-owned
[`PcodeOpProvenance`](decompiler.cppm) / [`VarnodeProvenance`](decompiler.cppm)
snapshots, and the direct [`InstructionProvenance`](decompiler.cppm) reverse
index. `decompiler_impl.cppm` captures these from the original
`EmitMarkup`/`Funcdata` graph, preserving `opref`/`varref` joins to complete
Pcode operation sets and originating instruction addresses. The bidirectional contract is exercised by
[`../tests/provenance_mapping_tests.cppm`](../tests/provenance_mapping_tests.cppm),
which uses real x86-64 Sleigh decoding and checks nested fields, loops,
conditionals, switch cases, calls, locals, parameters, and arithmetic.

The same capture pass also emits `DecompilationDebugInstructionMapping` records:
one source-code anchor per decoded instruction. Native op references remain
the exact semantic record; debugger mappings additionally recover optimized-away
global accesses through raw storage operands and SSA identities, then use a
separate nearest-source coverage relation for frame setup/teardown and other
bookkeeping instructions. If a function has no statement markup, its function
declaration becomes the source anchor. This coverage relation is not used as a C
breakpoint candidate.

`FunctionDescription` can also carry explicit half-open `body_ranges` and ordered
`instruction_starts`. The native adapter decodes only those captured instruction
addresses, rejects instruction bytes that cross an interval, and follows all
intervals in one native flow pass. Explicit branches may cross between owned
intervals, while sequential flow stops at each interval boundary and the gap is
never decoded. Empty fields preserve the legacy contiguous range behavior. This
keeps a candidate body with gaps from borrowing bytes that belong to another
direct function snapshot; the provider-boundary regression is in
[`../tests/provider_contract_tests.cppm`](../tests/provider_contract_tests.cppm).

Native flow also exposes recovered jump-table branch addresses and destinations as structured artifacts in
`DecompilationResult`. Analyzer callers use those destinations to materialize missing case instructions and repair
the exact owner body; the fallback text and instruction-shape scan remains only for flows without a recovered table.

When provenance capture is enabled, [`decompiler_impl.cppm`](decompiler_impl.cppm) snapshots the transformed native
High CFG used by SSA: function-local block IDs, entry addresses, paired outgoing/incoming edge slots, and native loop,
goto, irreducibility, loop-exit, and switch-default flags. For a block ending in `CBRANCH`, each edge also carries the
condition Varnode create index, native true-output identity when the two outputs are distinguishable, and the raw
Boolean-flip/fall-through flags. The Varnode link is retained even when optimization has removed the terminator from
the alive operation set returned by Ghidra's `Funcdata::beginOpAll`. Unsupported dispatch forms and legacy rows remain
unknown. This is branch evidence, not yet a normalized guard. Each High P-Code operation records its owning block when
known. Every `MULTIEQUAL` input records the corresponding predecessor and both edge ordinals, or explicit unknowns if
the native graph does not expose a verified pairing. The core adapter carries these records through
[`../../../core/domain/decompilation.cppm`](../../../core/domain/decompilation.cppm), and RPC publishes them
alongside High P-Code. This graph is distinct from decoded CFG recovery: a decoded block boundary cannot substitute
for a transformed SSA predecessor edge. Native High P-Code LOAD/STORE operations also retain the target address-space
selector resolved from input zero, separately from the ordered Varnode operands; unavailable selector metadata remains
unknown and does not imply an effective address or reaching-store relation. Coverage is asserted by
[`../tests/decompiler_integration_tests.cppm`](../tests/decompiler_integration_tests.cppm), and the RPC contract is
described in [`../../../runtime/rpc/API.md`](../../../runtime/rpc/API.md).
