# Ghidra Port Evidence

Original source paths below are relative to `GHIDRA_SOURCE_DIR`.

- Analyzer: `Ghidra/Features/MicrosoftCodeAnalyzer/src/main/java/ghidra/app/plugin/prototype/MicrosoftCodeAnalyzerPlugin/WindowsResourceReferenceAnalyzer.java`.
- Helper script: `Ghidra/Features/Decompiler/ghidra_scripts/WindowsResourceReference.java`.
- Native source: [`src/windows_resource_reference.cppm`](src/windows_resource_reference.cppm).
- Native tests: [`tests/windows_resource_reference_tests.cppm`](tests/windows_resource_reference_tests.cppm).
- Native build/test registration: [`CMakeLists.txt`](CMakeLists.txt).
- Ghidra-derived PE fixture and oracle: [`tests/data/README.md`](tests/data/README.md), [`tests/data/test_windows_resource_reference.md`](tests/data/test_windows_resource_reference.md).

**Status: partial.** The port retains the analyzer name, one-time/data-type priority `900`, and
PE-only provider boundary. Its routine table now mirrors the original script's supported API names,
resource families, and zero-based resource-argument indexes, including string, accelerator, bitmap,
icon, dialog, menu, cursor, image, MUI, wave, and type-library calls. String-table block selection
uses `id / 16 + 1` and its zero-based entry uses `id % 16`, matching the PE table layout and fixture.

**Corrected behavior:** string references now target the table entry addresses observed in Ghidra's
defined `Data` walk. The native regression test asserts the exact Ghidra call-to-entry pairs
`0x14000102C -> 0x1400051DA` and `0x14000104A -> 0x140005212`; it also injects an unrelated valid
resource-ID fact to ensure it cannot override a call's argument. A second test
follows a 32-bit register copy from EAX into the API's EDX argument and rejects
the same chain when a conditional branch separates the source definition from
the copy. The bounded x64 value resolver also evaluates LEA expressions with one
64-bit base register plus a signed literal displacement. Its focused test models
the MSVC `lea edx, [r9 + 0x25]` resource-ID sequence from the aggregate fixture,
checks the resulting bookmark/reference, and verifies that 64-bit arithmetic is
not truncated to alias a small valid resource ID.

**Known limitations:** the Java helper decompiles caller functions, follows constant definitions and
selected expressions/interprocedural parameters through `HighFunction`, resolves merged definitions,
and records a persistent `WindowsResourceChecked` property map. The native public API does not expose
that decompiler data-flow or property-map contract. The current native path follows bounded
straight-line chains of immediate moves, full-width/zero-extending register copies, immediate
`add`/`sub`, and simple base-plus-displacement LEA operations into the first four Windows x64 argument
registers; it stops at calls and control-flow boundaries. LEA indexing, scaled indexes, memory-derived
values, other arithmetic and computed values, propagated/interprocedural parameters, stack arguments,
non-x64 PE calling conventions, locale-selection parity, and persistent checked-address scheduling
remain unsupported. The analyzer skips those cases instead of treating unrelated constants as IDs.
Optional analysis bookmarks are retained; exact loader symbol naming and the original persistent
scheduling behavior still require parity work.
