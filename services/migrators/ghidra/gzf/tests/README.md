# GZF Migrator Tests

These tests exercise the packed-item validator and native database/entity readers independently, then use the checked-in archive for a full GZF extraction path.

- [`gzf_migrator_tests.cppm`](gzf_migrator_tests.cppm) verifies encoded bitfield ID decoding, including source base-table reconstruction; the archive's `PacketControlFlags` field base type and bit layout; the `Player` layout with source padding omitted; dynamic provider layouts and generic ordinary-type lowering, including shared fixed prefixes, role-independent structural interning through equivalent nested layouts, readable names with collision-only `_layoutN` ordinals, and the bounded interning budget; header metadata and wrong-format rejection; typed DB records; bounded streaming across all instruction rows reported by the archive; strict instruction address order; representative saved control-flow bytes; function-symbol joins; imported `WriteFile` and its matching searchable IAT symbol; wide-character `wcsncmp` parameters; namespace-grouped headers and namespace isolation; a GTA-sized 42,427-type sharding simulation; archive-derived entity counts; address decoding; and progress completion.
- The extracted function payloads also verify that a global-namespace `__thiscall` method preserves its calling convention when the archive omits its receiver datatype.
- [`../README.md`](../README.md) documents the native C++ service and its current migration coverage.
- [`CMakeLists.txt`](CMakeLists.txt) registers the focused GoogleTest executable with CTest.

The real archive fixture is [`../../../../../../tests/data/test_analyzers_integration.exe.gzf`](../../../../../../tests/data/test_analyzers_integration.exe.gzf). Tests read it without modifying it and do not require an installed Ghidra runtime.
