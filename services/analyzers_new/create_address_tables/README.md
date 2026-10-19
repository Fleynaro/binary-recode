# Create Address Tables

**Implementation status: all explicit AddressTable and AddressTableAnalyzer method bodies translated. Compilation, dependency closure and runtime equivalence remain pending.**

Recognize and materialize pointer tables with original threshold, transaction, rejection and remainder-scheduling behavior.

See the [parent port](../README.md), [execution plan](../PLAN.md), [dependency ledger](../DEPENDENCIES.md), [method-by-method port ledger](GHIDRA_PORT.md), and [source directory](src/README.md). The [local CMake configuration](CMakeLists.txt) lists the actual [AddressTable helper](src/AddressTable.cppm) and [analyzer](src/AddressTableAnalyzer.cppm). Parent integration waits for shared Program, data, command and scheduler dependencies.

Dependencies include the independent Program/listing/function/reference/address model and original command/scheduler behavior. `AddressTable` explicitly imports ASCII `StringDataTypes` and shared `Undefined`, `ByteDataType`, `ArrayDataType`, manager-bound `ShiftedAddressDataType`, and `SettingsImpl::NO_SETTINGS` contracts for datatype classification, index/shifted-pointer creation, and diagnostic rendering. Duplicate-name/invalid-input catches preserve their distinct source exception types, and memory-block equality follows Java object identity. The implementation must use the [shared translated types](../shared/README.md), retain original class/method names and source-path comments, and avoid old analyzer algorithms. Per-analyzer unit tests are intentionally deferred; [integration CLI validation](../tests/cli/README.md) is required after the class and its dependencies execute.

