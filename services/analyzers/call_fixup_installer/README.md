# Call Fixup Installer

[`src/call_fixup_installer.cppm`](src/call_fixup_installer.cppm) ports target matching and direct
non-returning caller repair from `CallFixupAnalyzer`. Compiler-spec mappings are supplied through
the public `CallFixupRule` boundary. The analyzer uses constructor-supplied rules for focused adapters,
or `AnalysisOptions::call_fixup_rules` for built-in registration, so the module does not duplicate XML parsing.
Matched rules are recorded on their `Function` as fixup identity and supplied fall-through behavior so
no-return analysis can respect explicit returning payloads. This metadata does not apply payload p-code;
active compiler-spec discovery and decompiler injection remain partial.
Imported PE calls through an IAT slot remain indirect data references for this repair: Ghidra does not treat those
slots as call references to the external function entry, so the caller's post-call body is preserved.

The analyzer CLI schema accepts explicit mappings under `options.call_fixup_rules`. Its shipped profiles
currently include all seven target-name mappings for three x86-64 Windows fixups from Ghidra's `x86-64-win.cspec`; these rules let the
GTA5 differential exercise Call-Fixup Installer, but they are not a general compiler-spec loader. Other
languages and compiler specifications must supply their own target names, payload names, and flow flags.

Focused tests are in [`tests/call_fixup_installer_tests.cppm`](tests/call_fixup_installer_tests.cppm),
fixture evidence is in [`tests/data/`](tests/data/), and local build registration is in
[`CMakeLists.txt`](CMakeLists.txt). See [`GHIDRA_PORT.md`](GHIDRA_PORT.md) for unsupported state.
