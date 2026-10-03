# Ghidra Port Evidence

Original source paths below are relative to `GHIDRA_SOURCE_DIR`.

- Analyzer base: `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/AbstractDemanglerAnalyzer.java`.
- Microsoft parser package: `Ghidra/Features/MicrosoftDemangler/src/main/java/ghidra/app/util/demangler/microsoft/`.
- Native implementation: [`src/demangler_microsoft.cppm`](src/demangler_microsoft.cppm).
- Native tests: [`tests/demangler_microsoft_tests.cppm`](tests/demangler_microsoft_tests.cppm).
- Fixture evidence: [`tests/data/test_demangler_microsoft.md`](tests/data/test_demangler_microsoft.md).

The port status is partial. The native parser handles a narrow grammar subset: ordinary scopes,
selected primitive and pointer types, repeated type back-references, global/static/member function
encodings, constructors/destructors, and simple data/vftable names. It rejects truncated function
encodings and unsupported special operator names instead of assigning a plausible but incorrect
leaf name. This does not provide full Ghidra compatibility.

The original MicrosoftDemangler delegates parsing to the mdemangler Java package and applies
context-sensitive options such as architecture size, function interpretation, remaining-character
validation, anonymous-namespace spelling, and UDT argument tags. The native module does not yet port
that grammar, its output objects, type-demangling API, or those options. Templates and operators
remain unsupported or partial. The current direct tests cover global/member/static functions,
implicit receivers, one pointer back-reference, constructors, simple data and vftable names, and
truncated/unsupported inputs; they are a regression suite for the subset, not a Java parity corpus.

The analyzer preserves identity, priority 897, and external-symbol updates. The native context has
no namespace tree, so the parser retains the qualified namespace in SymbolRecord::namespace_name
only when demangler_apply_namespaces is enabled while the displayed function name remains the leaf.
Recoverable local function signatures use the current fixed-width register-storage adapter, which
is not equivalent to Ghidra's architecture-specific parameter storage. General symbol-table
iteration and source-type/skip filtering remain pending.
