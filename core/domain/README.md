# Core Domain

This directory owns portable immutable values shared by backend services, event persistence, and frontends. The domain describes program addresses, instructions and references, function snapshots, native decompilation results, data types, and analysis facts. It does not own project lifecycle, persistence, native execution, or UI state.

## Program and analysis values

- [`address.cppm`](address.cppm), [`address_space.cppm`](address_space.cppm), [`address_range.cppm`](address_range.cppm), and [`address_factory.cppm`](address_factory.cppm) define typed address identities and ranges.
- [`instruction.cppm`](instruction.cppm), [`decoded_instruction.cppm`](decoded_instruction.cppm), [`basic_block.cppm`](basic_block.cppm), [`flow.cppm`](flow.cppm), [`reference.cppm`](reference.cppm), and [`instruction_reference.cppm`](instruction_reference.cppm) represent decoded code and its control/data references.
- [`identifiers.cppm`](identifiers.cppm) defines stable typed IDs, including NamespaceId, while [`namespace_identity.cppm`](namespace_identity.cppm) models a namespace node by stable identity, parent identity, and current leaf name. A namespace rename changes its current spelling without changing its ID.
- [`function.cppm`](function.cppm), [`function_signature.cppm`](function_signature.cppm), [`variable.cppm`](variable.cppm), [`symbol.cppm`](symbol.cppm), and [`data_type.cppm`](data_type.cppm) model project entities and editable source-level metadata. Function and data-type snapshots use `name` as the canonical C++-safe identifier and retain the provider spelling separately as `source_name` for event provenance and exceptional recovery. Namespace-bearing snapshots retain opaque NamespaceId separately from namespace_name, which is a current display or import label and never the namespace identity. Symbols keep the same distinction alongside their deterministic collision assignment. [`fact_state.cppm`](fact_state.cppm) distinguishes unknown, unavailable, empty, and present facts; tombstone events represent deletion, and candidate-selection state records explicit choices.
- [`decompilation.cppm`](decompilation.cppm), [`pcode.cppm`](pcode.cppm), [`low_pcode.cppm`](low_pcode.cppm), and [`pcode_opcode.cppm`](pcode_opcode.cppm) preserve native decompiler results and portable operation values.
- [`source_materialization_input.cppm`](source_materialization_input.cppm) defines bounded, revision-pinned renderer inputs, including the runtime-resolved namespace carried with prepared function artifacts when project-wide C++ name collisions cannot be inferred from one file's local type closure.
- [`analysis_fact.cppm`](analysis_fact.cppm), [`binary.cppm`](binary.cppm), [`memory_region.cppm`](memory_region.cppm), and [`relocation.cppm`](relocation.cppm) represent loader and analysis facts.
- [`trace_analysis.cppm`](trace_analysis.cppm) defines image-relative address/count rows shared by function and basic-block statistics, along with analysis requests and scan summaries.
- [`digest.cppm`](digest.cppm) provides one-shot and incremental SHA-256 helpers so large snapshots and machine-data streams can be fingerprinted without a second whole-input buffer.

Debugger, trace, snapshot, storage, byte, scalar, and ABI values are defined in their correspondingly named modules. [`domain.cppm`](domain.cppm) exports the public aggregate module; [`../CMakeLists.txt`](../CMakeLists.txt) registers sources and dependencies.

Codec and validation coverage lives in [`../tests/README.md`](../tests/README.md). Tests use [`../tests/CMakeLists.txt`](../tests/CMakeLists.txt) and the root [`../../build.bat`](../../build.bat) wrapper.
