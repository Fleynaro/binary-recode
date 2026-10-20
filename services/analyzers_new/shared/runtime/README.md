# Analyzer Runtime

This directory contains concrete in-memory model adapters for executing the NEW Java-backed analyzer ports without routing through the legacy `services/analyzers` implementation. The runtime is deliberately separate from the abstract source contracts in [`../model/README.md`](../model/README.md), and its local CMake entry point is [`CMakeLists.txt`](CMakeLists.txt).

## Modules

- [`InMemoryReference.cppm`](InMemoryReference.cppm) implements identity-bearing memory references, including source/type/operand metadata, primary state, symbol associations, and offset/shifted reference forms.
- [`InMemoryReferenceManager.cppm`](InMemoryReferenceManager.cppm) provides the ordered in-memory reference graph and mutation/query behavior used by analyzer call sites.
- [`InMemoryOptions.cppm`](InMemoryOptions.cppm) provides shared hierarchical storage for typed analyzer options and nested source groups.
- [`InMemoryAddressFactory.cppm`](InMemoryAddressFactory.cppm) constructs PE RAM plus standard Sleigh register/const/unique/stack/external spaces.
- [`InMemoryServices.cppm`](InMemoryServices.cppm) supplies PE-width compiler/data organization, lazy SLA registers, explicit context ranges, bookmarks and complete parsed PE relocation records.
- [`InMemoryInstruction.cppm`](InMemoryInstruction.cppm) converts the existing Sleigh `DecodedInstruction` and core p-code sequence into mutable analyzer-facing instruction/reference values. It keeps p-code in the compact decoder form until `getPcode()` is called, then caches ordered source-facing operations and releases the duplicate decoder buffer.
- [`InMemoryFunctions.cppm`](InMemoryFunctions.cppm) owns namespace/symbol identity, function bodies, overlap checks and function-manager iterators.
- [`InMemoryListing.cppm`](InMemoryListing.cppm) stores instructions and data, creates source undefined-byte units, and provides address-ordered listing queries and mutation.
- [`InMemoryPeStructureDataType.cppm`](InMemoryPeStructureDataType.cppm) preserves fixed PE aggregate widths and canonical category-qualified datatype paths; field/component decoding remains partial.
- [`InMemoryProgram.cppm`](InMemoryProgram.cppm) is the concrete Program constructor and PE memory/Sleigh decode/event/transaction boundary; it seeds DOS/Rich/NT/section-header data, export/import tables, resource trees/payloads, AMD64 exception/unwind and base-relocation data, import names/thunks, export-table references, and source-style INFO bookmarks.
- The context-aware decode overload consumes the source adapter in [`../disassembly/PseudoDisassemblerContext.cppm`](../disassembly/PseudoDisassemblerContext.cppm), which stores temporary values without mutating ProgramContext.
- [`runtime.cppm`](runtime.cppm) is the public named-module facade that re-exports runtime adapters.

## Dependencies

The runtime imports model contracts and value types from `analyzers_new.model`, raw p-code operations from `analyzers_new.PcodeOp`, compiler injection metadata from `analyzers_new.compiler_injections`, and the PE/Sleigh services. Its modules are registered into the `analyzers_new_shared` static target by this directory's `CMakeLists.txt`, keeping the analyzer module graph in one target and avoiding a static target cycle. The parent [`services/analyzers_new/CMakeLists.txt`](../../CMakeLists.txt) adds this directory and links PE/Sleigh/compiler-injection modules. Public construction is `ghidra::program::model::listing::InMemoryProgram(std::shared_ptr<const recode::services::pe_loader::PeImage>, std::shared_ptr<recode::services::sleigh::SleighService>)`; import the facade with `import analyzers_new.runtime;`. `decodeInstruction(AddressPtr)` returns an instruction without listing insertion; the structural Disassembler owns flow traversal and calls `InMemoryListing::addInstruction`.

## Tests

No separate local test target is registered. Root owns the integrated NEW analyzer build and runtime fixture validation. A focused PE fixture must cover region mapping, edge-of-block instruction decode, p-code/register spaces, code-unit overlap, function-body mutations and event payloads.

The context API exposes canonical explicit rows only; default context rows are not stored in this adapter. Relocation iteration is address-ordered, preserves same-address record order, and emits only values Ghidra's PE loader actually initializes: `SKIPPED`, parsed relocation type, and null values/bytes/symbol name at the preferred image base. The existing `RegisterValue::toBytes`, `getBaseValueMask`, and `getValueMask` accessors remain the source of context payload bytes and masks.
