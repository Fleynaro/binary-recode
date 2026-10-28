# Windows PE x86 External Parameters

This analyzer recovers which existing imported-function formal parameter corresponds to each x86 `PUSH` before a
direct external call or a caller of an imported `JMP` thunk. It follows Ghidra's reverse code-unit ordering, counts
nested-call parameters, skips nested-call pushes, and stops after processing a primary-symbol code unit. It consumes
the indexed incoming/outgoing references and function signatures already retained by the native `AnalysisContext`;
it does not infer missing import signatures or reparse the PE imports.

The traversal returns transient [`ParameterPushAssignment`](src/params.cppm) values for validation and telemetry. The
native model currently has no address-keyed EOL/plate-comment or matching typed-data mutation API, so this module does
not substitute symbols or bookmarks for Ghidra's listing comments/data. The exact pending shared API contract and the
delivered/partial port status are documented in [`GHIDRA_PORT.md`](GHIDRA_PORT.md). Native import records also lack a
reliable function-vs-data classification, so an existing IAT `Function` with parameters is used as the current
function-symbol proxy rather than incorrectly rejecting every ordinary import.

Focused regression scenarios are in [`tests/params_tests.cppm`](tests/params_tests.cppm). The checked-in PE source and
Ghidra behavioral oracle are in [`tests/data/`](tests/data/). Build/test registration remains in
[`CMakeLists.txt`](CMakeLists.txt); it was not changed by this parity fix. The neighboring reference implementation
is [`../reference/`](../reference/).
