# Decompiler Module Refactor

## Goal And Constraints

Replace `src/ghidra_decompiler.cppm` as the declaration warehouse for the native Ghidra-derived engine with a dependency-ordered facade over responsibility-focused `.cppm` modules. Keep related class definitions and implementation bodies together, inline member implementations into class bodies whenever that preserves ABI/ODR behavior, and retain out-of-class bodies only where templates, virtual dispatch, static storage, cross-class construction order, or measurable build constraints justify the exception. Preserve engine semantics and all provider-facing contracts.

The existing `src/*.cppm` implementation units are primarily private module units of `recode.decompiler`; they rely on the monolith for declarations. Five additional named modules (`recode.decompiler.block_switch`, `.grammar`, `.graph`, `.paramid`, and `.signature`) currently import the monolith. A direct re-export of any of these from the primary interface would form a cycle. The migration will first establish the dependency direction and test it in small builds, then convert/re-home declarations and implementations as a coherent batch. Do not conceal dependency failures by duplicating type declarations or leaving a second copy in the facade.

## Phase 1 - Inventory

- [x] Inspect the complete `src/*.cppm` module inventory and source grouping markers in the monolith.
- [x] Inspect `services/decompiler/CMakeLists.txt`, `tests/CMakeLists.txt`, implementation-unit imports, and named-module imports.
- [x] Inspect decompiler service contracts, module/test documentation, and current test registrations.
- [x] Count the initial monolith and inventory class-body and out-of-class-definition candidates.
- [x] Group the monolith by converted native header/source responsibility and map each group to its current or proposed module.

### Initial Measurements

| Checkpoint | `ghidra_decompiler.cppm` lines | Class/struct bodies | Out-of-class definition candidates | Notes |
|---|---:|---:|---:|---|
| Initial | 30,699 | 260 | 168 | Class/struct count includes nested types. Signature counts are regex inventories and require source audit for false positives and multiline cases. |

### Source-To-Module Inventory

Line ranges are approximate inclusive ranges from the initial 30,699-line file. The first number identifies the existing converted-header marker; the endpoint is the line before the next marker. Named owners refer to the existing `src/` implementation unit unless a new combined/foundation module is explicitly noted.

| Initial lines | Converted source group | Principal declarations and responsibilities | Destination `.cppm` owner |
|---:|---|---|---|
| 22-112 | `types_interface` | Native integer aliases, host endian and compile-time flags | [`src/interface_foundation.cppm`](src/interface_foundation.cppm) |
| 113-183 | `error_interface` | `LowlevelError`, `RecovError`, `ParseError` | [`src/interface_foundation.cppm`](src/interface_foundation.cppm) |
| 184-302 | `opcodes_interface` | `OpCode`, opcode names and boolean-flip contract | [`src/interface_foundation.cppm`](src/interface_foundation.cppm) |
| 303-319 | `crc32_interface` | CRC table/update helper | [`src/interface_foundation.cppm`](src/interface_foundation.cppm) |
| 320-341 | `multiprecision_interface` | 128-bit integer operation contracts and helper | [`src/interface_foundation.cppm`](src/interface_foundation.cppm) |
| 342-563 | `partmap_interface` | `partmap` interval-to-value template | [`src/interface_foundation.cppm`](src/interface_foundation.cppm) |
| 564-1049 | `rangemap_interface` | `rangemap`, `AddrRange`, `PartIterator` | [`src/interface_foundation.cppm`](src/interface_foundation.cppm) |
| 1050-1082 | `capability_interface` | `CapabilityPoint` extension registration | [`src/interface_serialization.cppm`](src/interface_serialization.cppm) |
| 1083-1520 | `xml_interface` | XML attributes, handlers, DOM/document storage | [`src/interface_serialization.cppm`](src/interface_serialization.cppm) |
| 1521-2307 | `marshal_interface` | `AttributeId`, `ElementId`, decoders/encoders and packed/XML formats | [`src/interface_serialization.cppm`](src/interface_serialization.cppm) |
| 2308-2860 | `space_interface` | `AddrSpace` variants and address-space metadata | [`src/interface_address.cppm`](src/interface_address.cppm) |
| 2861-3565 | `address_interface` | `Address`, `SeqNum`, range/bit-range utilities | [`src/interface_address.cppm`](src/interface_address.cppm) |
| 3566-3653 | `float_interface` | `FloatFormat` | [`src/interface_pcode.cppm`](src/interface_pcode.cppm) |
| 3654-4210 | `opbehavior_interface` | `OpBehavior` hierarchy for p-code execution semantics | [`src/interface_pcode.cppm`](src/interface_pcode.cppm) |
| 4211-4438 | `pcoderaw_interface` | `VarnodeData`, `PcodeOpRaw`, emit interfaces | [`src/interface_pcode.cppm`](src/interface_pcode.cppm) |
| 4439-5085 | `translate_interface` | `AddrSpaceManager`, `Translate`, `JoinRecord`, resolver contracts | [`src/interface_pcode.cppm`](src/interface_pcode.cppm) |
| 5086-5436 | `globalcontext_interface` | Context database, tracked/context bit ranges | [`src/interface_pcode.cppm`](src/interface_pcode.cppm) |
| 5437-5619 | `loadimage_interface` | Load-image, section and symbol-provider native contracts | [`src/interface_memory.cppm`](src/interface_memory.cppm) |
| 5620-5810 | `memstate_interface` | `MemoryBank`, memory overlays, `MemoryState` | [`src/interface_memory.cppm`](src/interface_memory.cppm) |
| 5811-7207 | `type_interface` | `Datatype` family, fields, type factory, pointer/array/aggregate types | [`src/interface_datatypes.cppm`](src/interface_datatypes.cppm) |
| 7208-7441 | `cpool_interface` | Constant-pool records and implementation interfaces | [`src/interface_datatypes.cppm`](src/interface_datatypes.cppm) |
| 7442-7695 | `comment_interface` | Comments and comment database | [`src/interface_rendering.cppm`](src/interface_rendering.cppm) |
| 7696-9152 | `prettyprint_interface` | Emitters, markup, token splitting and pretty-print state | [`src/interface_rendering.cppm`](src/interface_rendering.cppm) |
| 9153-9341 | `cast_interface` | Cast strategy hierarchy | [`src/interface_rendering.cppm`](src/interface_rendering.cppm) |
| 9342-10011 | `printlanguage_interface` | Print-language capability/base class and tokens | [`src/interface_rendering.cppm`](src/interface_rendering.cppm) |
| 10012-10503 | `printc_interface` | C printer, C print capability and brace state | [`src/interface_runtime.cppm`](src/interface_runtime.cppm); retain the two `BlockSwitch` methods in [`src/printc.cppm`](src/printc.cppm) |
| 10504-10563 | `printjava_interface` | Java printer capability and printer | [`src/interface_runtime.cppm`](src/interface_runtime.cppm) |
| 10564-10645 | `stringmanage_interface` | String manager and decoded string records | [`src/interface_runtime.cppm`](src/interface_runtime.cppm) |
| 10646-11767 | `typeop_interface` | `TypeOp` operation semantics/type inference hierarchy | [`src/interface_dataflow.cppm`](src/interface_dataflow.cppm) |
| 11768-12325 | `op_interface` | `PcodeOp`, op bank and op-set infrastructure | [`src/interface_dataflow.cppm`](src/interface_dataflow.cppm) |
| 12326-12474 | `cover_interface` | Varnode/op coverage structures | [`src/interface_dataflow.cppm`](src/interface_dataflow.cppm) |
| 12475-13148 | `varnode_interface` | `Varnode`, `VarnodeBank`, location/definition ordering | [`src/interface_dataflow.cppm`](src/interface_dataflow.cppm) |
| 13149-13570 | `variable_interface` | `VariableGroup`, `VariablePiece`, `HighVariable` and intersections | [`src/interface_dataflow.cppm`](src/interface_dataflow.cppm) |
| 13571-14802 | `database_interface` | Symbols, entries, scopes, `Database`, local scope and name/type recommendations | [`src/interface_dataflow.cppm`](src/interface_dataflow.cppm) |
| 14803-15146 | `varmap_interface` | Local variable map and map state | [`src/interface_dataflow.cppm`](src/interface_dataflow.cppm) |
| 15147-15247 | `dynamic_interface` | Dynamic hashes and dynamic mapping edges | [`src/interface_dataflow.cppm`](src/interface_dataflow.cppm) |
| 15248-15516 | `expression_interface` | Boolean, additive, term-order and bit-field expressions | [`src/interface_dataflow.cppm`](src/interface_dataflow.cppm) |
| 15517-16137 | `modelrules_interface` | Parameter assignment filters/actions and `ModelRule` | [`src/interface_prototypes.cppm`](src/interface_prototypes.cppm) |
| 16138-18434 | `fspec_interface` | Parameter lists, ABI assignment, prototype models, `FuncProto` and call specs | [`src/interface_prototypes.cppm`](src/interface_prototypes.cppm) |
| 18435-18599 | `merge_interface` | Varnode merge and stack-affecting op structures | [`src/interface_prototypes.cppm`](src/interface_prototypes.cppm) |
| 18600-18853 | `unionresolve_interface` | Union resolution graph, trials and caches | [`src/interface_prototypes.cppm`](src/interface_prototypes.cppm) |
| 18854-19023 | `override_interface` | Flow/call/return override records | [`src/interface_prototypes.cppm`](src/interface_prototypes.cppm) |
| 19024-19280 | `emulate_interface` | Emulator interfaces and p-code emulation state | [`src/interface_analysis.cppm`](src/interface_analysis.cppm) |
| 19281-19462 | `emulateutil_interface` | P-code cache/callback and emulation helpers | [`src/interface_analysis.cppm`](src/interface_analysis.cppm) |
| 19463-19941 | `rangeutil_interface` | `CircleRange`, value sets, partitions and solver | [`src/interface_analysis.cppm`](src/interface_analysis.cppm) |
| 19942-20744 | `jumptable_interface` | `JumpValues`, jump models, guards, `JumpTable` | [`src/interface_analysis.cppm`](src/interface_analysis.cppm) |
| 20745-22020 | `block.hh` restored group | `BlockEdge`, `FlowBlock`, block graph/basic/structured blocks, `BlockMap` | [`src/interface_runtime.cppm`](src/interface_runtime.cppm); keep sibling `BlockSwitch` in [`src/block_switch.cppm`](src/block_switch.cppm) |
| 22021-22382 | `action_interface` | `Action`, `Rule`, pools, action groups/database | [`src/interface_runtime.cppm`](src/interface_runtime.cppm) |
| 22383-22802 | `options_interface` | `ArchOption`, option registry and option family | [`src/interface_runtime.cppm`](src/interface_runtime.cppm) |
| 22803-23110 | `pcodeinject_interface` | Injection contexts, executable p-code and injection library | [`src/interface_runtime.cppm`](src/interface_runtime.cppm) |
| 23111-23173 | `prefersplit_interface` | Prefer-split records and manager | [`src/interface_runtime.cppm`](src/interface_runtime.cppm) |
| 23174-23477 | `transform_interface` | Transform vars/ops, lane records and transform manager | [`src/interface_runtime.cppm`](src/interface_runtime.cppm) |
| 23478-23869 | `userop_interface` | User-defined p-code op hierarchy, `UserOpManage`, statistics | [`src/interface_runtime.cppm`](src/interface_runtime.cppm) |
| 23870-24203 | `architecture_interface` | `Architecture`, segmented resolver, locations, task and priority queues | [`src/interface_runtime.cppm`](src/interface_runtime.cppm) |
| 24204-24590 | `heritage_interface` | Heritage/load guards and stack-variable heritage state | [`src/interface_runtime.cppm`](src/interface_runtime.cppm) |
| 24591-25632 | `funcdata_interface` | `Funcdata`, p-code emitter, clone/ancestor support | [`src/interface_runtime.cppm`](src/interface_runtime.cppm) |
| 25633-25822 | `flow_interface` | `FlowInfo`, flow traversal and visited-state records | [`src/interface_runtime.cppm`](src/interface_runtime.cppm) |
| 25823-27573 | `ruleaction_interface` | Arithmetic, boolean, pointer, division, float and other `Rule*` transformations | [`src/interface_actions.cppm`](src/interface_actions.cppm) |
| 27574-28039 | `subflow_interface` | Subvariable/subfloat flows, split-flow and datatype rules | [`src/interface_actions.cppm`](src/interface_actions.cppm) |
| 28040-28428 | `blockaction_interface` | CFG structuring actions, trace/loop/collapse helpers | [`src/interface_actions.cppm`](src/interface_actions.cppm) |
| 28429-28822 | `double_interface` | Split varnode/form recognition and double-width rules | [`src/interface_actions.cppm`](src/interface_actions.cppm) |
| 28823-28971 | `constseq_interface` | Array/string/heap sequence recovery and string rules | [`src/interface_actions.cppm`](src/interface_actions.cppm) |
| 28972-29266 | `bitfield_interface` | Bit-field transforms and rules | [`src/interface_actions.cppm`](src/interface_actions.cppm) |
| 29267-30515 | `coreaction_interface` | Action lifecycle, SSA/heritage/merge/prototype/type-analysis actions | [`src/interface_actions.cppm`](src/interface_actions.cppm) |
| 30516-30699 | `condexe_interface` | Conditional execution/predicate restructuring and rules | [`src/interface_actions.cppm`](src/interface_actions.cppm) |

### Architecture And Dependency Notes

- `src/ghidra_decompiler.cppm` was a 30,699-line aggregate of 65 converted source groups; all groups now live in twelve dependency-ordered partitions, and the primary is a 30-line facade.
- `services/decompiler/CMakeLists.txt` exposes twelve primary-module partitions and five named siblings. Thirty-seven implementation units have been co-located into owner partitions; 26 private implementation units remain for dependency-constrained method groups.
- The three native test executables that exercise the engine directly are `decompiler_tests`, `native_paramstore_tests`, `native_funcproto_tests`, `native_circlerange_tests`, and `native_type_tests`; frontend coverage also includes architecture, metadata, provenance, and provider-contract suites. All are registered under `services/decompiler/tests/CMakeLists.txt`; the CLI help test is registered by the feature CMake file.
- Five named modules import the primary module (`block_switch`, `grammar`, `graph`, `signature`, and `paramid`). The primary does not import any sibling; PrintC and BlockAction retain private sibling imports, while `BlockGraph::newBlockSwitch` remains in its named module.
- Current feature builds must use the repository `build.bat decompiler` mode; full `NEW/build.bat all` is reserved for final integration when available. Static analysis must use the repository wrapper and its actual supported module mode; report tooling limitations accurately.

## Phase 2 - Migration

Migration order follows the dependency direction discovered in the native interfaces. Each batch is deliberately wider than one easy class; no batch is complete while its classes remain duplicated in the monolith.

### Batch A - Foundational Types, Containers, And Serialization

- [x] Move host/native aliases, errors, opcodes and low-level numeric utilities to foundational owners.
- [x] Move `partmap`, `rangemap`, address/range primitives and range records to the range/address owners.
- [x] Move XML tree, marshal identifiers, decoder/encoder interfaces and packed formats to the serialization partition.
- [x] Move capability and basic address-space/`Address` contracts to their owners.
- [x] Resolve include-guard/macro assumptions and validate partition ordering before expanding the migration.
- [x] Clean-build the decompiler and run all seven focused CTest entries after the batch.

### Batch B - Datatypes And Constant-Pool Contracts

- [x] Move `Datatype` hierarchy, `TypeFactory`, fields, and constant-pool interfaces into their cohesive type partition.
- [x] Preserve datatype templates, forward declarations, and existing type/constant-pool APIs.
- [x] Build the decompiler and run all seven focused tests after the batch.

### Batch C - Rendering, P-Code Graph, SSA, Variables, And Symbols

- [x] Move comment records, emitter/markup/token classes, cast strategy, and the `PrintLanguage` base into the rendering partition.
- [x] Move `TypeOp`, `PcodeOp`/bank/set, `Cover`, `Varnode`/bank, and `HighVariable`/piece structures into the dataflow partition.
- [x] Move `Symbol`, entry/range classes, `Scope`, `Database`, local map and dynamic-hash state.
- [x] Move expression and type-recommendation helpers with the dataflow owner.
- [x] Make the former implicit `Varnode`, `TypeOp`, and `PrintLanguage` dependencies explicit and keep the partition graph acyclic.
- [x] Build the decompiler and run all seven focused tests after the batch.

### Batch D - ABI, Prototypes, And Merge/Type Recovery

- [x] Move model-rule filters and assignment strategies.
- [x] Move parameter entries, active parameter state, parameter lists, prototype models, stores, `FuncProto`, and call specs.
- [x] Move merge, union resolution and call/flow override records.
- [x] Verify storage-assignment and prototype tests remain unchanged and pass.
- [x] Build the decompiler and run all seven focused tests after the batch.

### Batch E - Emulation, Ranges, And Jump-Table Analysis

- [x] Move emulator base/cache/function state and memory callback helpers.
- [x] Move `CircleRange`, value-set solver state and range operations.
- [x] Move `JumpValues`, model subclasses, guards, `JumpTable` and related encoders.
- [x] Build and run native circlerange tests and all decompiler datatests after the batch.

### Batch F - Control Flow And Structured Blocks

- [x] Move `BlockEdge`, `FlowBlock`, block hierarchy, graph construction and serialization into `:runtime` with Architecture/Funcdata implementations.
- [x] Keep the existing `BlockSwitch` sibling module acyclic; retain `BlockGraph::newBlockSwitch` and the two PrintC switch emitters in sibling-dependent units.
- [x] Move flow traversal (`flow_interface`) into the runtime partition.
- [x] Move CFG structuring declarations into `:actions`; keep BlockSwitch-dependent `blockaction.cppm` methods private to avoid a cycle.
- [x] Build and run all seven decompiler tests, including architecture/end-to-end coverage, after the batch.

### Batch G - Printing And String Recovery

- [x] Keep emitter/markup/token, cast strategy, and print-language base in the earlier `:rendering` partition.
- [x] Move C/Java printer and string-manager declarations into `:runtime`, where complete function/architecture/CFG types are available.
- [x] Co-locate Java/string-manager and 104 of 106 PrintC implementation bodies in runtime; retain only the two `BlockSwitch`-dependent PrintC emitters in `printc.cppm`.
- [x] Preserve printer output, markup metadata, string decoding, and formatting contracts with existing end-to-end tests.
- [x] Build and run all seven decompiler end-to-end/provider tests after the batch.

### Batch H - Architecture, Injection, Heritage, And Function State

- [x] Move base `Action`/`Rule` infrastructure needed by the runtime interface and co-locate its implementation body.
- [x] Move options, injection payloads, user-op management, prefer-split and transform records.
- [x] Move `Architecture`, resolvers, statistics and task/priority helpers.
- [x] Move heritage, `Funcdata`, `FlowInfo`, block, and printer declarations without API/behavior changes; co-locate action base, architecture, heritage, flow, block, all four Funcdata, Java/string, and remaining safe PrintC implementation bodies in runtime.
- [x] Build and run all seven focused decompiler/provider tests after the batch.

### Batch I - Rules, Actions, Subflows, And Final Cleanup

- [x] Move base `Action`/`Rule` machinery in Batch H and option dispatch in `:runtime`.
- [x] Move all rule families, subvariable/subfloat/split flows, CFG actions, double/string/bit-field rules, and conditional execution into `:actions`.
- [x] Co-locate implementations from the seven cycle-free rule/action units in `:actions`; retain `blockaction.cppm` because it requires the sibling `BlockSwitch` module.
- [x] Remove migrated declaration groups and the now-empty namespace/export wrappers from the monolith; preserve only required compatibility using-declarations.
- [x] Reduce `ghidra_decompiler.cppm` to the module declaration and dependency-ordered partition re-exports.

### Per-Batch Ledger

| Batch | Completed groups | Build/test result | Monolith lines after batch | Class bodies remaining | Method-definition candidates remaining | Architecture issues |
|---|---|---|---:|---:|---:|---|
| A | Types/errors/opcodes/numeric, part/range maps, capability/XML/marshal, space/address, float/opbehavior/raw-pcode/translate/context, loadimage/memstate | `build.bat decompiler --clean`: passed; 7/7 tests | 24,915 | 216 | 48 | Five acyclic primary-module partitions compile and are re-exported by the facade. |
| B | Datatype hierarchy, type factory/fields, constant-pool interfaces | `build.bat decompiler`: passed; 7/7 tests | 23,287 | 203 | 40 | Added `:datatypes`, importing the low-level partitions; facade import duplicate removed after audit. |
| C | Comment/rendering/print-language base; TypeOp/PcodeOp; cover/varnode/high-variable; symbols/scope/database/maps; dynamic/expression | Initial attempts exposed missing forward declarations and complete `PrintLanguage`; corrected with `:rendering` dependency; final build passed 7/7 | 15,846 | 144 | 27 | `:dataflow` imports `:rendering`; no primary-module import cycle. |
| D | Model rules; parameter stores/entries; prototype models, FuncProto/call specs; merge/union/override records | `build.bat decompiler`: passed; 7/7 tests | 12,340 | 111 | 22 | `:prototypes` imports `:dataflow` and lower-level partitions; no reverse import. |
| E | Emulators/cache callbacks; CircleRange/value sets/solver; jump values/models/guards/table | `build.bat decompiler`: passed; 7/7 tests | 10,620 | 93 | 13 | `:analysis` imports prototypes/dataflow and low-level partitions; no dependency on blocks yet. |
| F | Restored BlockEdge/FlowBlock/block graph/basic/structured-block/BlockMap group | Wrapper repaired; later co-located with runtime; passed 7/7 | 9,349 | 90 | 5 | The sibling remains separate; it is not imported by runtime/primary. |
| G | C/Java printers; StringManager and Unicode string records | Java/string and 104 PrintC bodies moved into runtime; 2 switch emitters remain private; passed 7/7 | 8,716 | 87 | 4 | Only PrintC's `BlockSwitch` methods retain the sibling import. |
| H | Action/Rule base; options/injection; prefer-split/transform/userop; architecture; heritage; Funcdata/flow; blocks/printer contracts | Co-located 16 full runtime implementation units plus 104 PrintC methods; passed 7/7 | 4,915 | 49 | 0 | Runtime imports rendering/prototypes/dataflow/analysis; those units do not import runtime. |
| I | All arithmetic/boolean/pointer rules; subflows; CFG actions; double/string/bitfield; core and conditional actions | Seven rule/action units co-located; passed 7/7 | 30 | 0 | 0 | `blockaction.cppm` remains private due its sibling `BlockSwitch` import. |

## Phase 3 - Cleanup

- [x] Remove every migrated declaration group from `ghidra_decompiler.cppm`.
- [x] Remove obsolete namespace/export wrappers and all 64 Ghidra header-guard wrappers (`#ifndef`/matching `#define`/outer `#endif`) from the twelve interface partitions; retain the non-header `__PTRDIFF_MAX__` feature fallback and public standard-library using aliases.
- [x] Resolve module dependency edges and confirm no import cycles at the final focused build.
- [x] Check the public facade and all existing sibling named-module consumers through the decompiler build/tests.
- [x] Move all ten CPool member implementations into their declarations in `interface_datatypes.cppm`, move the eight CPool identifier definitions to the same owner, and remove `cpool.cppm` from the target/source tree.
- [x] Add and pass a CPool XML round-trip test covering reference lookup, duplicate rejection, token/tag/type preservation, and deterministic empty-record flags.
- [ ] Keep all remaining justified template/generated/ODR-sensitive or cycle-constrained implementations listed below with their reason and exact source location.

### Justified Out-Of-Class Exceptions

| Type/member | Owning `.cppm` | Reason it remains out of class | Validation |
|---|---|---|---|
| `TypeCode` type-resolution methods | `src/type.cppm` | Require complete `FuncProto`/`PrototypePieces` declarations from `:prototypes`, which already imports `:datatypes`; the datatype-to-prototype edge would cycle. | Existing function-prototype/type tests pass |
| `TypeFactory` union-resolution methods | `src/type.cppm` | Require complete `Funcdata`, `ResolvedUnion`, and `ScoreUnionFields` types from higher analysis/runtime layers that depend on `:datatypes`. | Existing type/decompiler tests pass |
| `TypeSpacebase::getMap` | `src/type.cppm` | Requires complete `Scope` from `:dataflow`; `:dataflow` imports `:datatypes`. | Existing native type tests pass |
| PcodeOp/Varnode/Symbol/Scope/variable-map implementation bodies | `src/op.cppm`, `src/varnode.cppm`, `src/database.cppm`, `src/varmap.cppm`, `src/dynamic.cppm` | Methods that inspect `FlowBlock`, `Funcdata`, or `Architecture` need `:runtime`; runtime imports `:dataflow`, so these lower interfaces cannot import runtime. | Decompiler and native dataflow tests pass |
| FuncProto/FuncCallSpecs/merge/union/override methods | `src/fspec.cppm`, `src/merge.cppm`, `src/unionresolve.cppm`, `src/override.cppm` | Storage/type recovery reaches complete `Funcdata`/`Architecture` definitions in `:runtime`; runtime imports `:prototypes`. | Native parameter-store/function-prototype and decompiler tests pass |
| Cast/prettyprint/comment/print-language methods | `src/cast.cppm`, `src/prettyprint.cppm`, `src/comment.cppm`, `src/printlanguage.cppm` | Bodies use complete p-code/dataflow/function state; `:dataflow` imports `:rendering`, and runtime imports rendering. | Printer/provenance/end-to-end tests pass |
| Emulator, jump-table and value-set-solver methods | `src/emulate.cppm`, `src/emulateutil.cppm`, `src/jumptable.cppm`, `src/rangeutil.cppm` | Runtime CFG/Funcdata types are required by selected bodies; `:runtime` imports `:analysis`. The cycle-free CircleRange/ValueSet subset is co-located in `interface_analysis.cppm`. | Native CircleRange and decompiler tests pass |
| Address-space and marshal implementation methods | `src/address.cppm`, `src/space.cppm`, `src/marshal.cppm` | Complete `Translate`/`AddrSpaceManager` types are in `:pcode`, which imports `:address`; reversing that edge would cycle. | Native marshal/address/decompiler tests pass |
| `PrintC::emitSwitchCase`, `PrintC::emitBlockSwitch` | `src/printc.cppm` | Require complete sibling `BlockSwitch`; importing that sibling into runtime would cycle through the primary module. The other 104 PrintC bodies share the runtime unit. | Focused build and architecture tests pass |
| `BlockGraph::newBlockSwitch` and `BlockAction` bodies | `src/block_switch.cppm`, `src/blockaction.cppm` | These methods require the complete `BlockSwitch` sibling module; the primary cannot import that sibling because it imports the primary. | Focused CFG/decompiler tests pass |
| `ActionDatabase::universalAction` | `src/interface_actions.cppm` | Constructs later action subclasses, so moving it into runtime would require a reverse `:runtime -> :actions` import. | Focused decompiler tests pass |
| ModelRule methods | `src/modelrules.cppm` | Trial co-location required complete `Architecture`/marshal identifiers from higher partitions and created a runtime/prototype dependency cycle; the source unit was restored. | Focused build passed after restoration |

## Phase 4 - Verification

- [x] Build the decompiler after each substantial migration batch; record commands/results/failures in the execution report.
- [x] Run all seven focused decompiler tests after each batch and all 56 registered CTest entries at final integration.
- [x] Run `format.bat decompiler` and `tidy.bat decompiler --check`; document that clang-tidy skipped all module consumers because it cannot parse the MSVC `.ifc` files.
- [x] Inspect the CMake/module import graph; all twelve partitions and five named siblings build without cycles.
- [x] Audit class/member locations; co-locate safe methods and document cycle-constrained residuals with source evidence.
- [x] Record initial/final monolith size and regex class/method candidate counts, including same-/cross-file owner mapping.
- [x] Review the combined final diff, verify no stale helper files/links, and complete module-local source/test review reports.

## Progress

| Checkpoint | `ghidra_decompiler.cppm` | Notes |
|---|---:|---|
| Initial | 30,699 lines | 65 converted header groups plus restored block declarations; 260 class/struct body matches and 168 out-of-class definition candidates. |
| After Batch A | 24,915 lines | 19 complete groups moved to five interface partitions; 216 class/struct bodies and 48 method candidates remain in the facade source. |
| After Batch B | 23,287 lines | Two complete groups moved; 203 class/struct bodies and 40 method candidates remain in the facade source. |
| After Batch C | 15,846 lines | 34 of 65 converted groups migrated; 144 class/struct bodies and 27 method candidates remain in the facade source. |
| After Batch D | 12,340 lines | 39 of 65 groups migrated; 111 class/struct bodies and 22 method candidates remain in the facade source. |
| After Batch E | 10,620 lines | 43 of 65 groups migrated; 93 class/struct bodies and 13 method candidates remain in the facade source. |
| After Batch F | 9,349 lines | 44 of 65 groups migrated; 90 class/struct bodies and 5 method candidates remain in the facade source. |
| After Batch G | 8,716 lines | 47 of 65 groups migrated; 87 class/struct bodies and 4 method candidates remain in the facade source. |
| After Batch H | 4,915 lines | 57 of 65 groups migrated; 49 class/struct bodies and no method candidates remain in the facade source. |
| After Batch I | 30 lines | All 65 responsibility groups migrated; zero class/struct bodies and zero method candidates remain in the facade source. |
| CPool co-location | 30 lines | Ten methods moved into their owning classes; obsolete implementation unit removed; round-trip and duplicate-reference test added. |
| Implementation co-location | 30 lines | Thirty-seven private implementation units merged into owner partitions; thirteen safe members inlined; `PrintC` retains two sibling-dependent emitters. |
| Guard cleanup | 30 lines | Removed 64 legacy header-guard triplets, retaining the standard `__PTRDIFF_MAX__` fallback. |
| Function-brace cleanup | 30 lines | Script removed 3,979 blank separators from 43 source files; raw-string goldens remain unchanged; dry run now finds zero. |
| Final | 30 lines | Refactor, guard, and brace changes reviewed; module-local reports and final 56-test pass recorded. |

## Final Audit

- Major groups migrated: Batches A-I (65 of 65 groups).
- Initial/final line count and reduction: initial 30,699; final facade 30 lines (99.90% reduction); no class or out-of-class method candidates remain in the facade.
- Source-wide method inventory: 3,939 explicit-return candidates and 288 constructor candidates; 2,368 candidates share a `.cppm` with their class, 1,853 remain cross-file under documented module cycles, and six frontend matches remain unresolved/ambiguous. Counts use the final source scan's documented regex and apply the five later inline-method updates; see the linked audit report.
- Current CMake graph: twelve interface partitions, 26 private implementation units, and five named siblings; 37 implementation units have been co-located in their owning partitions. The sibling dependency graph compiles without cycles.
- Build/test/static-analysis commands, counts, durations and results: final focused `build.bat decompiler` passed 7/7; after function-brace cleanup it passed 7/7 in 12.457 seconds (CTest 3.09 seconds). Final `build.bat all` after brace cleanup passed 56/56 in 331.943 seconds, CTest 312.57 seconds. Formatting passed; tidy exited 0 but skipped all 128 module consumers because MSVC `.ifc` files are unsupported.
- Known limitations and follow-up: 1,853 cross-file method candidates remain in 26 private units, grouped by confirmed datatype/prototype/dataflow, prototype/runtime, dataflow/runtime, rendering/dataflow, analysis/runtime, address/p-code, runtime/actions, and BlockSwitch/primary dependencies. Six unresolved matches belong to frontend providers, outside the native refactor. Direct tests remain absent for ValueSetSolver, TypeCode prototype decoding, switch printing/structuring, and universal action registration; all 56 integration tests pass. Clang-tidy skipped MSVC module consumers (128 total).
