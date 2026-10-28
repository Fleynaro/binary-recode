# Call Fixup Installer

[`src/call_fixup_installer.cppm`](src/call_fixup_installer.cppm) ports target matching and direct
non-returning caller repair from `CallFixupAnalyzer`. Compiler-spec mappings are supplied through
the public `CallFixupRule` boundary. The analyzer uses constructor-supplied rules for focused adapters,
or `AnalysisOptions::call_fixup_rules` for built-in registration, so the module does not duplicate XML parsing.
Matched rules are recorded as function fixup metadata only when the function has no fixup already. Existing fixups
remain authoritative, and their stored fall-through state can drive caller repair even when the current name has no
matching rule. Exact target spellings precede underscore fallbacks, matching Java's lookup order. The analyzer does
not set `Function::no_return` from a terminal fixup and does not create a synthetic fixup symbol: Java keeps payload
flow and the function's independent no-return modifier separate. This metadata does not apply payload p-code; active
compiler-spec discovery and decompiler injection remain partial.
Imported PE calls through an IAT slot remain indirect data references for this repair: Ghidra does not treat those
slots as call references to the external function entry, so the caller's post-call body is preserved.

The analyzer CLI schema accepts explicit mappings under `options.call_fixup_rules`. Its shipped profiles
currently include all seven target-name mappings for three x86-64 Windows fixups from Ghidra's `x86-64-win.cspec`; these rules let the
GTA5 differential exercise Call-Fixup Installer, but they are not a general compiler-spec loader. Other
languages and compiler specifications must supply their own target names, payload names, and flow flags.

The primary native function descriptor uses Ghidra's priority 301 and no longer subscribes to `reference_added`;
reference churn previously caused hundreds of thousands of callbacks on GTA5. Full parity still requires distinct
one-time FUNCTION and recurring FUNCTION_MODIFIERS identities at priority 301, because native currently merges those
two Java registrations into one descriptor.

The adapter's `no_return` field is not interpreted as a function no-return mutation by this analyzer. Terminal repair
is selected by `fallthrough=false` or by an independently established `Function::no_return` property. Native now uses
priority 301, ignores reference-only events, and consumes the typed `function_modifier_changed` category. Exact
one-time FUNCTION versus recurring FUNCTION_MODIFIERS callback identities and Java's full protected flow-clear/
re-disassembly notifications remain pending shared scheduler/context work; see the
audit findings in [`review/`](review/).

Focused tests are in [`tests/call_fixup_installer_tests.cppm`](tests/call_fixup_installer_tests.cppm),
fixture evidence is in [`tests/data/`](tests/data/), and local build registration is in
[`CMakeLists.txt`](CMakeLists.txt). See [`GHIDRA_PORT.md`](GHIDRA_PORT.md) for unsupported state.
