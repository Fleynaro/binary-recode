# Reference: Ghidra Port Ledger

## Status and boundaries

**Partial:** all listed explicit analyzer methods have native source bodies. Shared dependency closure, compilation and native execution remain pending. Syntax-tree inventory identifies every explicit method in these files, including constructors and nested classes; detailed semantic review and transitive dependency closure remain in progress. This document does not claim an equivalent port.

Process existing instruction operand references and retain original pointer/string/code/table and thunk decisions.

Original revision: `04c4a202939a2686c95731dc9ffde9ae4233cccf`. Full source and method hashes are in the [locked inventory](../SOURCE_LOCK.json). Native source belongs in [src](src/README.md); build ownership is the [parent configuration](../CMakeLists.txt). [Shared port evidence](../shared/GHIDRA_PORT.md), [runtime validation](../tests/cli/README.md), and [plan](../PLAN.md) describe existing versus missing work.

## Required source transfer

No original behavior is intentionally omitted. Every pending method, exception branch, option, mutation, iterator ordering rule, callback and command dependency must be transferred or given an explicit storage-only compatibility implementation before this analyzer can be marked complete. All runtime outputs and sequence comparisons remain unverified; no per-analyzer tests have been added.

## Dependency closure update

`OperandReferenceAnalyzer.cppm` explicitly imports `analyzers_new.StringDataTypes` for its direct `StringDataType` test and `analyzers_new.PcodeOp` for direct LOAD/STORE/COPY opcode inspection. Its primary `analyzers_new.model` import re-exports the shared `Undefined` and `SegmentedAddressSpace` types used by the original checks. Behavior branches are unchanged.

## Original method ledger

### OperandReferenceAnalyzer.java

[Original source](../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java). File SHA-256 (LF): `5e16fca52c337978303d5b7da582612fad2a619c85a47633491bd485968b5adf`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `OperandReferenceAnalyzer` | `<init>()` | 132?134 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `<init>(String name, String description, AnalyzerType analyzerType)` | 136?139 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `boolean canAnalyze(Program program)` | 141?163 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `boolean getDefaultEnablement(Program program)` | 165?181 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `void calculateMinimumAddressTableSize(Program program)` | 183?190 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `boolean added(Program program, AddressSetView set, TaskMonitor monitor, MessageLog log)` | 192?526 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `CompoundBackgroundCommand<Program> createDisassemblyCommandsForAddress(Program program, AddressSet locations)` | 528?557 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `boolean hasDataAccessReferences(Program program, Address target)` | 559?573 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `boolean checkForExternalJump(Program program, Reference reference, TaskMonitor monitor)` | 583?612 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `void createFunctions(Program program, AddressSet functionStarts)` | 614?622 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `boolean shouldBeValidFunction(Program program, Instruction targetInstr)` | 624?643 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `boolean isUsedForCalculation(Instruction instr, Address targetValue)` | 645?678 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `boolean isFunctionPointer(Listing listing, Address fromAddress)` | 680?695 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `AddressSet getExecuteSet(Memory memory)` | 697?706 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `AddressTable getAddressTable(Program program, Instruction instr, int opIndex, Address target, TaskMonitor monitor)` | 708?792 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `void createFlowTable(Program program, Instruction instr, int opindex, AddressTable table, TaskMonitor monitor)` | 794?823 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `boolean checkForAscii(Program program, PseudoDisassembler pdis, Address target)` | 833?853 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `boolean checkForUnicode(Program program, PseudoDisassembler pdis, Address target)` | 863?880 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `boolean clearAllUndefined(Program program, Address start, int lenBytes)` | 892?921 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `boolean desiredDataMemoryContainsReference(Program program, Address rangeStartAddress, int rangeLength)` | 923?950 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `boolean checkForPointer(Program program, PseudoDisassembler pdis, Address target, boolean doit)` | 952?1035 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `boolean isValidRelocationAddress(Program program, Address target)` | 1045?1056 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `boolean isValidInstruction(PseudoDisassembler pdis, Address target)` | 1065?1085 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `int checkAnsiString(Memory mem, Address adref)` | 1093?1105 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `int checkUnicodeString(Memory mem, Address adref)` | 1112?1129 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `int getStringLength(Memory memory, Address startAddress, int stringAlignment)` | 1154?1187 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `int getNullTerminatorOffset(byte[] bytes, int numBytes)` | 1189?1199 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `boolean isValidAsciiByte(byte b)` | 1201?1214 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `int getWStrLen(Memory memory, Address ad)` | 1224?1245 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `void registerOptions(Options options, Program program)` | 1247?1280 | Translated; dependency/build validation pending |
| `OperandReferenceAnalyzer` | `void optionsChanged(Options options, Program program)` | 1282?1301 | Translated; dependency/build validation pending |

## Risks, unsupported cases and follow-up

All native cases are unsupported until the implementation and required engine dependencies exist. Preserve original Java numeric/identity/null semantics and platform distinctions documented in the parent dependency ledger. No temporary dependency on the old analyzer context has been introduced. Compile the real target, execute the matched integration PE, then compare complete GTA V entities and semantic scheduling events before declaring completion.

