# GZF Migrator Tests

These tests exercise the packed-item validator and native database/entity readers independently, then use the checked-in archive for a full GZF extraction path.

- [`gzf_migrator_tests.cppm`](gzf_migrator_tests.cppm) verifies encoded bitfield ID decoding, including source base-table reconstruction; the checked-in archive's `PacketControlFlags` field base type, byte offsets, bit offsets, and widths; the four source `_padding_` fields in `Player` being omitted while its real `selected_weapon` field stays at offset 32; header metadata; wrong-format rejection; typed DB records; callback streaming across all 11,178 instruction rows in bounded typed batches; strict instruction address order; representative direct flow targets and exact saved bytes; function-symbol joins; `wcsncmp` retaining wide-character parameter identity; namespace-grouped manual type headers; full namespace isolation; a GTA-sized 42,427-type single-namespace simulation with deterministic 512-type shard bounds; common entity counts; address decoding; and progress completion.
- The extracted function payloads also verify that a global-namespace `__thiscall` method preserves its calling convention when the archive omits its receiver datatype.
- [`../README.md`](../README.md) documents the native C++ service and its current migration coverage.
- [`CMakeLists.txt`](CMakeLists.txt) registers the focused GoogleTest executable with CTest.

The real archive fixture is [`../../../../../../tests/data/test_analyzers_integration.exe.gzf`](../../../../../../tests/data/test_analyzers_integration.exe.gzf). Tests read it without modifying it and do not require an installed Ghidra runtime.
