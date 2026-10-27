# Ghidra Port Evidence

- Original: [`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java).
- Native source: [`src/call_fixup_installer.cppm`](src/call_fixup_installer.cppm).
- Native tests: [`tests/call_fixup_installer_tests.cppm`](tests/call_fixup_installer_tests.cppm).
- Fixture evidence: [`tests/data/test_call_fixup_installer.md`](tests/data/test_call_fixup_installer.md).

The port preserves analyzer identity, default enablement, Java priority `301` through a native priority
adaptation at `601`, target name fallback (`name`, `_name`, `__name`), `libID_conflict_` removal,
no-return handling for direct call references, caller repair/body rebuild, cancellation, and duplicate state
behavior. The native priority is later because newly discovered native call references arrive after the
corresponding Java analyzer phase. A matched rule is stored on the native
function as its fixup name plus the supplied fall-through property, while `SymbolRecord` retains the
selected mapping as observable evidence. The discovered no-return analyzer consumes that property to
avoid overriding an explicitly returning call-fixup.

**IAT boundary:** native import operands are represented as external pseudo-calls to PE IAT slots, but Ghidra's
`ReferenceManager` exposes these indirect operands as READ references to the slots. The original analyzer repairs
only references whose target is the function entry and whose `ReferenceType.isCall()` is true. Therefore the native
port deliberately leaves indirect IAT call-site flow overrides unset and preserves the caller's post-call body;
mapping an external no-return function back to its IAT slot would add behavior that Ghidra does not have.

**Partial:** rules arrive through the public `CallFixupRule` adapter boundary or the shared
`AnalysisOptions::call_fixup_rules` snapshot. The analyzer CLI exposes this snapshot as
`options.call_fixup_rules`; its `default`, `all`, and GTA5 profiles include all seven x86-64 Windows
target-name mappings declared across three fixups in Ghidra's [`x86-64-win.cspec`](../../../../Ghidra/Processors/x86/data/languages/x86-64-win.cspec).
The active compiler-spec target map is still not resolved automatically. The PE compiler-spec provider must supply a
fall-through value equivalent to `InjectPayload.isFallThru()`. Native call-fixup assignment into the
decompiler prototype and actual injected p-code execution are separate pending work; this analyzer
records metadata and repairs flow but does not claim to install payload semantics itself.

The shared function metadata and change event are declared in
[`../shared/src/analyzer_types.cppm`](../shared/src/analyzer_types.cppm) and
[`../shared/src/analyzer_context.cppm`](../shared/src/analyzer_context.cppm). The consumer regression is in
[`../non_returning_functions_discovered/tests/non_returning_functions_discovered_tests.cppm`](../non_returning_functions_discovered/tests/non_returning_functions_discovered_tests.cppm); the imported IAT boundary is covered by
[`../non_returning_functions_known/tests/non_returning_functions_known_tests.cppm`](../non_returning_functions_known/tests/non_returning_functions_known_tests.cppm).
