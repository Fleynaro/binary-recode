# Call Fixup Installer

[`src/call_fixup_installer.cppm`](src/call_fixup_installer.cppm) ports target matching and
non-returning caller repair from `CallFixupAnalyzer`. Compiler-spec mappings are supplied through
the public `CallFixupRule` boundary, so the module does not duplicate XML parsing.
Matched rules are recorded on their `Function` as fixup identity and supplied fall-through behavior so
no-return analysis can respect explicit returning payloads. This metadata does not apply payload p-code;
active compiler-spec discovery and decompiler injection remain partial.

Focused tests are in [`tests/call_fixup_installer_tests.cppm`](tests/call_fixup_installer_tests.cppm),
fixture evidence is in [`tests/data/`](tests/data/), and local build registration is in
[`CMakeLists.txt`](CMakeLists.txt). See [`GHIDRA_PORT.md`](GHIDRA_PORT.md) for unsupported state.
