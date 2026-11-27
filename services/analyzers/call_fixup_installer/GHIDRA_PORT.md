# Ghidra Port Evidence

- Original: [`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/CallFixupAnalyzer.java).
- Native source: [`src/call_fixup_installer.cppm`](src/call_fixup_installer.cppm).
- Native tests: [`tests/call_fixup_installer_tests.cppm`](tests/call_fixup_installer_tests.cppm).
- Fixture evidence: [`tests/data/test_call_fixup_installer.md`](tests/data/test_call_fixup_installer.md).

The port retains its current native descriptor identity, default enablement, priority `601`, and event triggers pending
the coordinator's shared scheduling migration; these are known divergences from Java's two `AnalyzerType` registrations
at priority `301` and are not asserted as parity. Local target lookup removes every `libID_conflict_` marker and probes
the exact name, `_name`, and `__name` spellings in Java's specificity order. A matched payload is assigned to a native
function only when it has no fixup already; an existing fixup and its stored fall-through state remain authoritative.
Fixup identity is function metadata, not a primary symbol, and a terminal payload does not set the independent
`Function::no_return` property. The stored fall-through metadata can drive direct caller repair, while an independent
no-return function flag continues to do so regardless of whether a target rule matches.

**Partial:** the adapter does not resolve arbitrary existing payloads against an active compiler specification; it
uses the already stored native `call_fixup_fallthrough` value. Exact Ghidra payload lookup is pending a shared
compiler-spec snapshot/resolution API. Native body rebuilding is not equivalent to Java's full damage clear/repair or
its `functionDefined`, `codeDefined`, and `blockAdded` notifications. Conditional-call fallthrough semantics and reverse
lookup of recursively thunked wrappers also require shared flow/event support; see the local audit's findings CFI-001
through CFI-008.

**IAT boundary:** native import operands are represented as external pseudo-calls to PE IAT slots, but Ghidra's
`ReferenceManager` exposes these indirect operands as READ references to the slots. The original analyzer repairs
only references whose target is the function entry and whose `ReferenceType.isCall()` is true. Therefore the native
port deliberately leaves indirect IAT call-site flow overrides unset and preserves the caller's post-call body;
mapping an external no-return function back to its IAT slot would add behavior that Ghidra does not have.

**Scheduler correction, partial:** the native priority is now 301, matching `DISASSEMBLY.after()`, the descriptor
does not respond to `reference_added`, and it consumes `function_modifier_changed`; pre-fix GTA5 progress showed
nearly one callback per reference. Java registers two separate priority-301 analyzers: a one-time FUNCTION callback
and a recurring FUNCTION_MODIFIERS callback.
Native still merges these registrations into one recurring descriptor for function additions and modifier changes.
Exact one-time FUNCTION versus FUNCTION_MODIFIERS callback identity remains shared scheduling work.

**Partial:** rules arrive through the public `CallFixupRule` adapter boundary or the shared
`AnalysisOptions::call_fixup_rules` snapshot. The analyzer CLI exposes this snapshot as
`options.call_fixup_rules`; its `default`, `all`, and GTA5 profiles include all seven x86-64 Windows
target-name mappings declared across three fixups in Ghidra's [`x86-64-win.cspec`](../../../../Ghidra/Processors/x86/data/languages/x86-64-win.cspec).
The active compiler-spec target map is still not resolved automatically. The PE compiler-spec provider must supply a
fall-through value equivalent to `InjectPayload.isFallThru()`. The adapter's `no_return` bit does not become a
function no-return property in this analyzer. Native call-fixup assignment into the
decompiler prototype and actual injected p-code execution are separate pending work; this analyzer
records metadata and repairs flow but does not claim to install payload semantics itself.

The shared function metadata and change event are declared in
[`../shared/src/analyzer_types.cppm`](../shared/src/analyzer_types.cppm) and
[`../shared/src/analyzer_context.cppm`](../shared/src/analyzer_context.cppm). The consumer regression is in
[`../non_returning_functions_discovered/tests/non_returning_functions_discovered_tests.cppm`](../non_returning_functions_discovered/tests/non_returning_functions_discovered_tests.cppm); the imported IAT boundary is covered by
[`../non_returning_functions_known/tests/non_returning_functions_known_tests.cppm`](../non_returning_functions_known/tests/non_returning_functions_known_tests.cppm).
