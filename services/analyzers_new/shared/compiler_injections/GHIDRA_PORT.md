# Ghidra Compiler Injection Port

Reference revision is recorded in [`../../SOURCE_LOCK.json`](../../SOURCE_LOCK.json). The original resource and Java sources are under `Ghidra/Processors/x86/data/languages` and `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang` in the configured source tree.

## Status

The compiler call-fixup **metadata registry is partial and source-backed**. The Windows x86 32-bit and 64-bit language/compiler mappings are read from `x86.ldefs`; active `.cspec` fixup names, aliases, and body text are loaded from the mapped resources. Injected Sleigh p-code compilation and execution are **not implemented**. No execution equivalence is claimed.

## Sources Studied

- `GHIDRA_SOURCE_DIR/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/PcodeInjectLibrary.java` defines call-fixup registration, duplicate rejection, lexical `TreeMap` lookup, null lookup behavior, and `getCallFixupNames()` iteration.
- `GHIDRA_SOURCE_DIR/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/InjectPayloadCallfixup.java` keeps target names in a list populated in XML order and exposes them through `getTargets()`.
- `GHIDRA_SOURCE_DIR/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/InjectPayloadSleigh.java` computes fallthrough from the final compiled operation: `BRANCH`, `BRANCHIND`, and `RETURN` are non-fallthrough; other final operations fall through.
- `GHIDRA_SOURCE_DIR/Ghidra/Processors/x86/data/languages/x86.ldefs` maps the Windows compiler ID for x86 language IDs to the correct compiler specification.
- `GHIDRA_SOURCE_DIR/Ghidra/Processors/x86/data/languages/x86win.cspec` and `x86-64-win.cspec` provide 32-bit and 64-bit Windows call-fixup metadata, including alloca probes and security checks; the 64-bit file also defines `guard_dispatch_icall`.

These are paths relative to the configured source root; the physical root is supplied at runtime by `GHIDRA_SOURCE_DIR`, not embedded in implementation code.

## Transferred Behavior

- [`CompilerPcodeInjectLibrary.cppm`](CompilerPcodeInjectLibrary.cppm) resolves a configured Ghidra resource root, reads the `x86.ldefs` mapping for the supplied language/compiler IDs using existing vcpkg pugixml, and then parses the mapped `.cspec`. This preserves Windows compiler mapping differences between 32-bit and 64-bit x86. A resource-load span records bounded language/compiler IDs, payload count, and generic failure status without recording paths or p-code text.
- Call-fixup names iterate in lexical order, matching upstream `TreeMap`; target aliases preserve declaration order, matching `ArrayList` parsing.
- Duplicate call-fixup names are rejected. Missing names, unsupported types, and null names resolve to null, consistent with `getPayload` lookup behavior.
- Each fixup's original source text is retained. Fallthrough is classified from the final Sleigh statement: unconditional `goto` and `return` are non-fallthrough, supported assignment/call/conditional statements are fallthrough. Empty or unrecognized final statements fail resource loading instead of silently defaulting to true.
- XML comments are excluded so commented-out fixups do not enter the active registry. Required resource, mapping, payload name, target, or p-code body failures produce diagnostics instead of an empty successful registry.

## Deviations, Limitations, and Risks

- **Injected p-code execution pending:** upstream passes bodies through `PcodeParser.compilePcode()` into `ConstructTpl`, installs templates, and later instantiates operations with `InjectPayloadSleigh.inject()`. This native module only retains body text and metadata. It does not resolve register/operand namespaces, compile Sleigh syntax, allocate temporary storage, create p-code operations, or execute an injection. This distinction is essential: successful metadata lookup is not a functioning injected-p-code execution path.
- **Fallthrough classification is source-text based:** unlike upstream's compiled `OpTpl` opcode check, this implementation recognizes terminal Sleigh `goto`/`return` forms and supported nonterminal assignment/call/conditional statements. Unknown final syntax throws; adding compiler definitions with a novel terminal form requires porting the corresponding Sleigh compilation semantics rather than assuming fallthrough.
- **Resource layouts:** lookup searches beneath the standard unpacked `Ghidra/Processors` tree for `x86.ldefs`. Jar-backed Ghidra resources and processor resource trees outside that directory are unsupported.
- **Payload scope:** call-fixups only are loaded. Callother-fixups, call mechanisms, executable p-code, program extensions, overrides, and dynamic payload factories remain unported because this registry's consumer requires call-fixup targets and flow metadata.
- **Compiler compatibility:** exact language and compiler IDs must be supplied by the active runtime. No guessed fallback from a missing language/compiler mapping is used.

## Validation and Follow-Up

- The target `.ldefs` mappings and mapped 32-/64-bit compiler resources were inspected from the configured original source tree.
- Focused source-level validation is in [`tests/compiler_injection_tests.cppm`](tests/compiler_injection_tests.cppm); it exercises mapped-resource selection, lexical name/target ordering, lookup null semantics, and fallthrough/error behavior with generated temporary resources. The compiler registry and model partition are registered by this module's CMake file set, while the model aggregator re-exports the partition. The runtime owns `CompilerPcodeInjectLibrary` loaded with the active x86 language ID and Windows compiler ID. The root reported that all ten analyzers and the CLI linked, and that a real resource-load trace recorded `payload_count=3`.
- The focused test is registered as CTest `analyzers_new_compiler_injection_tests` and built as target `analyzers_new_compiler_injection_tests` when `BUILD_TESTING` is enabled. Root updated `build.bat analyzers_new` to add the target and CTest name only with `--test`; the mode's CTest regex is `^(analyzers_new_contracts|analyzers_new_msg_telemetry|analyzers_new_compiler_injection_tests)$`. The individual GoogleTest cases are `CompilerPcodeInjectLibraryTest.PreservesMappingRegistryAndTargetOrder` and `CompilerPcodeInjectLibraryTest.ComputesFallthroughAndRejectsUnknownStatements`; this mode does not accept `--gtest_filter`.
- Follow-up for execution parity: integrate the existing Sleigh p-code parser/template mechanisms (or provide a supported native equivalent) and test call-fixup operation materialization and execution separately from metadata lookup.
