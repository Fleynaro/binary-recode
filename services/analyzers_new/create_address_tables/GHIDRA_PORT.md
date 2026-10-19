# Create Address Tables: Ghidra Port Ledger

## Status and boundaries

**Partial:** all 57 explicit methods have native source bodies. Compilation, dependency closure and native execution remain pending. Syntax-tree inventory identifies every explicit method in these files, including constructors and nested classes; detailed semantic review and transitive dependency closure remain in progress. This document does not claim an equivalent port.

Recognize and materialize pointer tables with original threshold, transaction, rejection and remainder-scheduling behavior.

Original revision: `04c4a202939a2686c95731dc9ffde9ae4233cccf`. Full source and method hashes are in the [locked inventory](../SOURCE_LOCK.json). Native source belongs in [src](src/README.md); build ownership is the [parent configuration](../CMakeLists.txt). [Shared port evidence](../shared/GHIDRA_PORT.md), [runtime validation](../tests/cli/README.md), and [plan](../PLAN.md) describe existing versus missing work.

## Required source transfer

No original behavior is intentionally omitted. Every pending method, exception branch, option, mutation, iterator ordering rule, callback and command dependency must be transferred or given an explicit storage-only compatibility implementation before this analyzer can be marked complete. All runtime outputs and sequence comparisons remain unverified; no per-analyzer tests have been added.

## Dependency closure update

`AddressTable.cppm` now explicitly imports `analyzers_new.StringDataTypes` for the source `StringDataType` used in table diagnostics. Both address-table modules import the primary `analyzers_new.model` facade, which exports the source-backed `Undefined.isUndefined` helpers implemented from [`Undefined.java`](../ghidra-source/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/Undefined.java). No source branch was removed to bypass these dependencies.

The address-table data-construction calls now import the source-backed model partitions [`ByteDataType`](../shared/model/ByteDataType.cppm), [`ArrayDataType`](../shared/model/ArrayDataType.cppm), and [`ShiftedAddressDataType`](../shared/model/ShiftedAddressDataType.cppm). The shifted pointer type is constructed with the active Program datatype manager so its storage width and pointer shift follow that compiler organization; this is the native manager-binding adaptation of the source singleton-plus-resolve sequence. These partitions are registered in the shared model CMake file and re-exported by its module facade.

The diagnostic label retains the source `SettingsImpl.NO_SETTINGS` call using the immutable [SettingsImpl](../shared/model/SettingsImpl.cppm) helper; `StringDataType.getValue`'s native `DataTypeValue` string alternative is explicitly unwrapped before concatenation. `createAddressSetPropertyMap` receives an explicit `std::string` materialization because the Java string constant is a native `string_view`. The exact [DuplicateNameException](../shared/src/DuplicateNameException.cppm) / [original Java source](../ghidra-source/Ghidra/Framework/Generic/src/main/java/ghidra/util/exception/DuplicateNameException.java) and [InvalidInputException](../shared/src/InvalidInputException.cppm) / [original Java source](../ghidra-source/Ghidra/Framework/Generic/src/main/java/ghidra/util/exception/InvalidInputException.java) categories retain their catch behavior through the existing task-module import. `MemoryBlock.equals` maps inherited Java `Object.equals`, which Ghidra's MemoryBlock interface does not override, to native shared-object identity. The runtime owner is adding the exact [Data.java](../ghidra-source/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/listing/Data.java) `addValueReference`/`removeValueReference` APIs; the analyzer calls are unchanged pending that contract.

## Original method ledger

### AddressTableAnalyzer.java

[Original source](../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTableAnalyzer.java). File SHA-256 (LF): `4f495f16ae1a38920edc8f79d37203411a54e7d050edfefc6e48c904c50620a3`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `AddressTableAnalyzer` | `<init>()` | 98?105 | Translated; dependency/build validation pending |
| `AddressTableAnalyzer` | `boolean canAnalyze(Program program)` | 107?120 | Translated; dependency/build validation pending |
| `AddressTableAnalyzer` | `boolean added(Program program, AddressSetView addrSet, TaskMonitor monitor, MessageLog log)` | 122?208 | Translated; dependency/build validation pending |
| `AddressTableAnalyzer` | `boolean processAddressTable(AddressTable addressTable, Program program, AutoAnalysisManager mgr, TaskMonitor monitor)` | 224?312 | Translated; dependency/build validation pending |
| `AddressTableAnalyzer` | `AddressSetView removeDefined(Program program, AddressSetView addrSet)` | 318?347 | Translated; dependency/build validation pending |
| `AddressTableAnalyzer` | `AddressSetView removeNonSearchableMemory(Program program, AddressSetView addrSet)` | 349?371 | Translated; dependency/build validation pending |
| `AddressTableAnalyzer` | `int checkTable(AddressTable tableEntry, Program program, TaskMonitor monitor)` | 388?436 | Translated; dependency/build validation pending |
| `AddressTableAnalyzer` | `AddressSet findPossibleStrings(Program program, AddressSetView addrSet, TaskMonitor monitor)` | 438?465 | Translated; dependency/build validation pending |
| `AddressTableAnalyzer` | `AddressIterator skipBytes(AddressIterator iter, AddressSetView addrSet, Address start, int numBytes)` | 467?477 | Translated; dependency/build validation pending |
| `AddressTableAnalyzer` | `int getWStrLen(MemoryBufferImpl memory, Address ad, int max)` | 486?506 | Translated; dependency/build validation pending |
| `AddressTableAnalyzer` | `boolean removed(Program program, AddressSetView set, TaskMonitor monitor, MessageLog log)` | 508?512 | Translated; dependency/build validation pending |
| `AddressTableAnalyzer` | `boolean getDefaultEnablement(Program program)` | 514?524 | Translated; dependency/build validation pending |
| `AddressTableAnalyzer` | `void calculateMinimumTableSize(Program program)` | 526?533 | Translated; dependency/build validation pending |
| `AddressTableAnalyzer` | `void registerOptions(Options options, Program program)` | 535?565 | Translated; dependency/build validation pending |
| `AddressTableAnalyzer` | `void optionsChanged(Options options, Program program)` | 567?594 | Translated; dependency/build validation pending |

### AddressTable.java

[Original source](../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/AddressTable.java). File SHA-256 (LF): `1f65c0a41d6eb6d68160e3c30cf1c535430e2ea9d4b1d7a1b72ce591bb1c5cd9`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `AddressTable` | `<init>(Address topAddress, Address[] tableElements, int addrByteSize, int skipAmount, boolean shiftedAddr)` | 75?78 | Translated; dependency/build validation pending |
| `AddressTable` | `<init>(Address topAddress, Address[] tableElements, Address topIndexAddress, int indexLen, int addrByteSize, int skipAmount, boolean shiftedAddr)` | 91?100 | Translated; dependency/build validation pending |
| `AddressTable` | `AddressTable newRemainingAddressTable(int startPos)` | 108?122 | Translated; dependency/build validation pending |
| `AddressTable` | `Address getTopAddress()` | 127?129 | Translated; dependency/build validation pending |
| `AddressTable` | `int getByteLength()` | 134?142 | Translated; dependency/build validation pending |
| `AddressTable` | `int getByteLength(int start, int end, boolean includeIndex)` | 147?155 | Translated; dependency/build validation pending |
| `AddressTable` | `int getNumberAddressEntries()` | 160?162 | Translated; dependency/build validation pending |
| `AddressTable` | `Address[] getTableElements()` | 167?169 | Translated; dependency/build validation pending |
| `AddressTable` | `Address getTopIndexAddress()` | 176?178 | Translated; dependency/build validation pending |
| `AddressTable` | `int getIndexLength()` | 183?185 | Translated; dependency/build validation pending |
| `AddressTable` | `String getTableName(int offsetLen)` | 194?196 | Translated; dependency/build validation pending |
| `AddressTable` | `String getIndexName(int offsetLen)` | 205?207 | Translated; dependency/build validation pending |
| `AddressTable` | `String getElementPrefix(int offsetLen)` | 220?222 | Translated; dependency/build validation pending |
| `AddressTable` | `boolean makeTable(Program program, int start, int end, boolean autoLabel)` | 233?235 | Translated; dependency/build validation pending |
| `AddressTable` | `boolean makeTable(Program program, int start, int end, boolean createIndex, boolean autoLabel)` | 247?316 | Translated; dependency/build validation pending |
| `AddressTable` | `boolean createSwitchTable(Program program, Instruction start_inst, int opindex, boolean flagNewCode, TaskMonitor monitor)` | 331?521 | Translated; dependency/build validation pending |
| `AddressTable` | `void clearTableInProgress(Program program, Address tableAddr)` | 523?530 | Translated; dependency/build validation pending |
| `AddressTable` | `void setTableInProgress(Program program, Address tableAddr)` | 532?547 | Translated; dependency/build validation pending |
| `AddressTable` | `boolean checkTableInProgress(Program program, Address tableAddr)` | 549?556 | Translated; dependency/build validation pending |
| `AddressTable` | `void labelTable(Program program, Instruction start_inst, ArrayList<AddLabelCmd> switchLabelList, AddLabelCmd tableNameLabel)` | 558?641 | Translated; dependency/build validation pending |
| `AddressTable` | `void fixupFunctionBody(Program program, Instruction start_inst, TaskMonitor monitor)` | 651?703 | Translated; dependency/build validation pending |
| `AddressTable` | `void createTableIndex(Program program)` | 708?721 | Translated; dependency/build validation pending |
| `AddressTable` | `boolean isFunctionTable(Program program, int offset)` | 723?751 | Translated; dependency/build validation pending |
| `AddressTable` | `ArrayList<Address> getFunctionEntries(Program program, int offset)` | 753?791 | Translated; dependency/build validation pending |
| `AddressTable` | `AddressSet getExecuteSet(Memory memory)` | 793?802 | Translated; dependency/build validation pending |
| `AddressTable` | `boolean disassemble(Program program, Instruction instr, TaskMonitor monitor)` | 807?853 | Translated; dependency/build validation pending |
| `AddressTable` | `AddressSet disassembleTarget(Program program, Address target, TaskMonitor monitor)` | 855?863 | Translated; dependency/build validation pending |
| `AddressTable` | `boolean tableContains(Address testAddr)` | 868?873 | Translated; dependency/build validation pending |
| `AddressTable` | `void setLabels(Program program, Address currentAddress, int len, int offset)` | 875?942 | Translated; dependency/build validation pending |
| `AddressTable` | `String getTableTypeString(Memory memory)` | 944?958 | Translated; dependency/build validation pending |
| `AddressTable` | `String getByteCodeString(DumbMemBufferImpl memBuf, Object object, Object object2, int length)` | 960?986 | Translated; dependency/build validation pending |
| `AddressTable` | `AddressTable getEntry(Program program, Address topAddr, TaskMonitor monitor, boolean checkExisting, int minimumTableSize, int alignment, int skipAmount, long minAddressOffset, boolean useRelocationTable)` | 1004?1009 | Translated; dependency/build validation pending |
| `AddressTable` | `AddressTable getEntry(Program program, Address topAddr, TaskMonitor monitor, boolean checkExisting, int minimumTableSize, int alignment, int skipAmount, long minAddressOffset, boolean useShiftedAddressesIfNecessary, boolean checkForIndex, boolean useRelocationTable)` | 1030?1331 | Translated; dependency/build validation pending |
| `AddressTable` | `boolean checkForCollisionAtTarget(Program program, Address testAddr)` | 1339?1376 | Translated; dependency/build validation pending |
| `AddressTable` | `boolean isOffcutReference(Address testAddr, Address target, boolean processorUsesLowBitForCode)` | 1378?1388 | Translated; dependency/build validation pending |
| `AddressTable` | `int getThresholdRunOfValidPointers(Program program, long oneInNumberOfCases)` | 1397?1424 | Translated; dependency/build validation pending |
| `AddressTable` | `boolean isValidRelocationAddress(Program program, Address target)` | 1434?1445 | Translated; dependency/build validation pending |
| `AddressTable` | `AddressSetView getTableBody()` | 1452?1461 | Translated; dependency/build validation pending |
| `AddressTable` | `void setNegativeTable(boolean isNegative)` | 1468?1470 | Translated; dependency/build validation pending |
| `AddressTable` | `boolean isNegativeTable()` | 1475?1477 | Translated; dependency/build validation pending |
| `AddressTable` | `void changeEntry(int i, Address address)` | 1482?1487 | Translated; dependency/build validation pending |
| `AddressTable` | `void truncate(int tableLen)` | 1494?1499 | Translated; dependency/build validation pending |

## Risks, unsupported cases and follow-up

All native cases are unsupported until the implementation and required engine dependencies exist. Preserve original Java numeric/identity/null semantics and platform distinctions documented in the parent dependency ledger. No temporary dependency on the old analyzer context has been introduced. Compile the real target, execute the matched integration PE, then compare complete GTA V entities and semantic scheduling events before declaring completion.

