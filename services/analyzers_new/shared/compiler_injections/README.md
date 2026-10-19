# Compiler Injections

This module loads source-backed Ghidra compiler call-fixup metadata for the x86 Windows ABI. `CompilerPcodeInjectLibrary` discovers unpacked `x86.ldefs` resources beneath the configured Ghidra roots, resolves the requested language/compiler pair through the selected definition, loads the mapped compiler specification, iterates fixup names in Ghidra's lexical registry order, and preserves each `<target>` list in its source order. It searches `GHIDRA_INSTALL_DIR` first and `GHIDRA_SOURCE_DIR` second; machine-specific absolute paths are never embedded in code. The existing vcpkg pugixml parser handles XML comments, CDATA, entity decoding, and quoted delimiters.

## Module Files

- [`CompilerPcodeInjectLibrary.cppm`](CompilerPcodeInjectLibrary.cppm) implements environment discovery, `.ldefs` mapping, compiler-spec call-fixup parsing, source-compatible lookup, and conservative final-statement flow classification.
- [`InjectPayloadCallfixup.cppm`](InjectPayloadCallfixup.cppm) defines the original model-facing payload interface and ordered `getTargets()` contract. Its module partition is registered in the local shared-target file set and re-exported by the model aggregator.
- [`CMakeLists.txt`](CMakeLists.txt) registers the model partition and concrete registry module on the shared analyzer target and links the existing vcpkg pugixml package.
- [`tests/compiler_injection_tests.cppm`](tests/compiler_injection_tests.cppm) verifies language/compiler mapping, lexical registry ordering, target order, payload lookup, and final-statement flow handling using isolated temporary resources.
- [`tests/CMakeLists.txt`](tests/CMakeLists.txt) registers the focused GoogleTest target with CTest.
- [`GHIDRA_PORT.md`](GHIDRA_PORT.md) records upstream behavior, transferred behavior, and known deviations.

## Lookup and Execution Boundaries

`CompilerPcodeInjectLibrary::loadFromEnvironment(languageId, compilerId)` uses Ghidra's resource tree and throws a diagnostic error if the environment, mapping, or required source body is unavailable. This supports `x86:LE:32:default` and `x86:LE:64:default` with compiler ID `windows`, as defined by the active `x86.ldefs`; that mapping selects `x86win.cspec` or `x86-64-win.cspec` respectively. An explicit `.ldefs` constructor is available to deterministic callers and tests.

The registry provides metadata lookup only. It retains original p-code text and computes `isFallThru()` using the same terminal `BRANCH`, `BRANCHIND`, and `RETURN` distinction used by Ghidra's `InjectPayloadSleigh`, based on the last Sleigh statement. It does not compile injection bodies into Sleigh `ConstructTpl`/p-code operations and does not execute them. Callers must not interpret this metadata support as injected-p-code execution.

## Dependencies and Navigation

- The model contract is in [`../model/InjectPayload.cppm`](../model/InjectPayload.cppm), [`../model/PcodeInjectLibrary.cppm`](../model/PcodeInjectLibrary.cppm), and this module's model partition.
- The consumer is [`../../call_fixup_installer/src/CallFixupAnalyzer.cppm`](../../call_fixup_installer/src/CallFixupAnalyzer.cppm).
- The runtime adapter is under [`../runtime/`](../runtime/); its `InMemoryCompilerSpec` owns or references the registry.
- Parent module registration is maintained in [`../CMakeLists.txt`](../CMakeLists.txt) and [`../model/CMakeLists.txt`](../model/CMakeLists.txt).
