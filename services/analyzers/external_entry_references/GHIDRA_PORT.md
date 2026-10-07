# Ghidra Port Evidence

- Original: [`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/ExternalEntryFunctionAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/ExternalEntryFunctionAnalyzer.java).
- Native source: [`src/external_entry_references.cppm`](src/external_entry_references.cppm).
- Native tests: [`tests/external_entry_references_tests.cppm`](tests/external_entry_references_tests.cppm).
- Fixture evidence: [`tests/data/test_external_entry_references.md`](tests/data/test_external_entry_references.md).

The port preserves the analyzer name, priority `398`, enablement option, event-address scope,
instruction-start requirement, fall-through rejection, existing-function exclusion, and function
creation from an already-decoded instruction. It consumes the shared `external_entries()` seed set,
which the current PE loader populates from exports; callers can also register generic seeds with `AnalysisContext::add_external_entry()`. Like Java's `isGoodFunctionStart()`, it does not
disassemble entries, and it does not invent an external-entry seed for the PE image entry point.

The Java symbol table can contain external-entry symbols originating from formats other than PE.
The shared model accepts caller-added seeds, but automatic provider integration currently populates only PE exports and cannot yet import non-PE external-entry symbols.
A scheduler event at a block start expands to entries in that
memory block; other events are matched to exact entry addresses. Full address-set/range events and
general symbol-table external-entry providers remain pending.

Regression tests verify undecoded entries cause no disassembly/function side effects, a specific code
event creates only its in-scope already-decoded export, a caller-added non-export seed creates a function, data-only seeds are rejected, and an existing user-named
function is preserved, and the fixture's fall-through target remains excluded. The native fixture has no forwarded
export, so that negative remains without a dedicated Java-derived fixture case. The fixture still requires explicit
disassembly before the Java analyzer runs because its contract does not decode code itself.
