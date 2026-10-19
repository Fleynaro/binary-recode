# Disassemble Entry Points: Ghidra Port Ledger

## Status and boundaries

**Partial:** all explicit analyzer methods in the listed files have native source bodies. Compilation and native execution are pending because shared runtime dependencies are being implemented concurrently. Syntax-tree inventory identifies every explicit method in these files, including constructors and nested classes; detailed semantic review and transitive dependency closure remain in progress. This document does not claim an equivalent port.

Disassemble importer code maps, placeholders and entry symbols in the original immediate/deferred order.

Original revision: `04c4a202939a2686c95731dc9ffde9ae4233cccf`. Full source and method hashes are in the [locked inventory](../SOURCE_LOCK.json). Native source belongs in [src](src/README.md); build ownership is the [parent configuration](../CMakeLists.txt). [Shared port evidence](../shared/GHIDRA_PORT.md), [runtime validation](../tests/cli/README.md), and [plan](../PLAN.md) describe existing versus missing work.

## Required source transfer

No original behavior is intentionally omitted. Every pending method, exception branch, option, mutation, iterator ordering rule, callback and command dependency must be transferred or given an explicit storage-only compatibility implementation before this analyzer can be marked complete. All runtime outputs and sequence comparisons remain unverified; no per-analyzer tests have been added.

## Original method ledger

### EntryPointAnalyzer.java

[Original source](../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/disassembler/EntryPointAnalyzer.java). File SHA-256 (LF): `ed99103b593e59417005a87674dcd3f5dc80cb4fcb072d0a70a63bfbbd9bc6a4`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `EntryPointAnalyzer` | `<init>()` | 58?62 | Translated; dependency/build validation pending |
| `EntryPointAnalyzer` | `void registerOptions(Options options, Program program)` | 64?71 | Translated; dependency/build validation pending |
| `EntryPointAnalyzer` | `void optionsChanged(Options options, Program program)` | 73?77 | Translated; dependency/build validation pending |
| `EntryPointAnalyzer` | `boolean added(Program program, AddressSetView addressSet, TaskMonitor monitor, MessageLog log)` | 79?136 | Translated; dependency/build validation pending |
| `EntryPointAnalyzer` | `void processDoLaterSet(Program program, TaskMonitor monitor, Set<Address> doLaterSet)` | 146?163 | Translated; dependency/build validation pending |
| `EntryPointAnalyzer` | `boolean isSingleExternalEntryPoint(Program program, int externalCount, Set<Address> doNowSet)` | 174?183 | Translated; dependency/build validation pending |
| `EntryPointAnalyzer` | `AddressSetView toAddressSet(Set<Address> doLaterSet)` | 185?193 | Translated; dependency/build validation pending |
| `EntryPointAnalyzer` | `void fixDummyFunctionBodies(Program program, TaskMonitor monitor, Set<Address> redoFunctionSet)` | 195?260 | Translated; dependency/build validation pending |
| `EntryPointAnalyzer` | `void checkDoLaterSet(Program program, TaskMonitor monitor, Set<Address> doLaterSet)` | 262?288 | Translated; dependency/build validation pending |
| `EntryPointAnalyzer` | `void moveSuspectSymbolsToDoLaterSet(Program program, TaskMonitor monitor, Set<Address> doNowSet, Set<Address> doLaterSet)` | 290?344 | Translated; dependency/build validation pending |
| `EntryPointAnalyzer` | `Address layDownCodePointer(Program program, Address entry)` | 346?369 | Translated; dependency/build validation pending |
| `EntryPointAnalyzer` | `int addExternalSymbolsToSet(Program program, AddressSetView addressSet, TaskMonitor monitor, Set<Address> set)` | 371?389 | Translated; dependency/build validation pending |
| `EntryPointAnalyzer` | `void addCodeSymbolsToSet(Program program, AddressSetView addressSet, TaskMonitor monitor, Set<Address> set)` | 391?404 | Translated; dependency/build validation pending |
| `EntryPointAnalyzer` | `void disassembleCodeMapMarkers(Program program, TaskMonitor monitor)` | 406?416 | Translated; dependency/build validation pending |
| `EntryPointAnalyzer` | `void findDummyFunctions(Program program, AddressSetView set, Set<Address> dummyFunctionSet, Set<Address> redoFunctionSet)` | 418?444 | Translated; dependency/build validation pending |
| `EntryPointAnalyzer` | `boolean isLanguageDefinedEntry(Program program, Address addr)` | 446?454 | Translated; dependency/build validation pending |
| `EntryPointAnalyzer` | `boolean isLanguageDefinedEntryPointer(Program program, Address addr)` | 456?465 | Translated; dependency/build validation pending |
| `EntryPointAnalyzer` | `void doDisassembly(Program program, TaskMonitor monitor, Set<Address> entries)` | 467?501 | Translated; dependency/build validation pending |

## Risks, unsupported cases and follow-up

Runtime support remains unverified until the required engine dependencies compile and complete matched integration runs. Preserve original Java numeric/identity/null semantics and platform distinctions documented in the parent dependency ledger. No temporary dependency on the old analyzer context has been introduced. Compile the real target, execute the matched integration PE, then compare complete GTA V entities and semantic scheduling events before declaring completion.

