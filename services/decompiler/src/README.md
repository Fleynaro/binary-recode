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
The x86 long-double and forced integer-format coverage is implemented in
[`../tests/decompiler_datatests.cppm`](../tests/decompiler_datatests.cppm).

`TypeDescription` also supports exact provider structure bit-field ranges through
`TypeBitFieldDescription::byte_offset`, `bit_offset`, and `storage_length`. Runtime project types set
`explicit_bitfield_layout`; standalone decompiler providers can continue using declaration-order group packing.
The native materializer validates integer storage, range bounds, and overlap before installing exact field ranges.
[`../tests/decompiler_datatests.cppm`](../tests/decompiler_datatests.cppm) covers extraction using explicit offsets.

Provider `TypeKind::unknown` descriptions materialize as native `TYPE_UNKNOWN` base types, preserving width-only names such as `undefined8` instead of treating them as signed integers. The editable-prototype regression is in [`../tests/metadata_provider_tests.cppm`](../tests/metadata_provider_tests.cppm).

When `decompiler=TRACE` is enabled, successful p-code rule rewrites are stored as
ordered JSONL events in bounded per-ActionPool log bundles instead of one log
record per rewrite. Each event preserves the action/rule names, before/after
opcode, p-code address, change count, and apply count; partial bundles identify
their sequence and whether the pass stopped early. The ordinary INFO default
does not emit these rule details.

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
