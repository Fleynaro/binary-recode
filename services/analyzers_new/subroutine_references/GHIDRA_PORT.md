# Subroutine References: Ghidra Port Ledger

## Status and boundaries

**Partial:** all explicit analyzer methods in the listed files have native source bodies. Compilation and native execution are pending because shared runtime dependencies are being implemented concurrently. Syntax-tree inventory identifies every explicit method in these files, including constructors and nested classes; detailed semantic review and transitive dependency closure remain in progress. This document does not claim an equivalent port.

Recover function definitions from call references and preserve the separate early-thunk registration sharing the same name.

Original revision: `04c4a202939a2686c95731dc9ffde9ae4233cccf`. Full source and method hashes are in the [locked inventory](../SOURCE_LOCK.json). Native source belongs in [src](src/README.md); build ownership is the [parent configuration](../CMakeLists.txt). [Shared port evidence](../shared/GHIDRA_PORT.md), [runtime validation](../tests/cli/README.md), and [plan](../PLAN.md) describe existing versus missing work.

## Required source transfer

No original behavior is intentionally omitted. Every pending method, exception branch, option, mutation, iterator ordering rule, callback and command dependency must be transferred or given an explicit storage-only compatibility implementation before this analyzer can be marked complete. All runtime outputs and sequence comparisons remain unverified; no per-analyzer tests have been added.

## Original method ledger

### FunctionAnalyzer.java

[Original source](../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/FunctionAnalyzer.java). File SHA-256 (LF): `3f11dcd9ced1d3f9e21f8d14e485e4235e1c1174279f08516f80b1a31347cfb6`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `FunctionAnalyzer` | `<init>()` | 38?42 | Translated; dependency/build validation pending |
| `FunctionAnalyzer` | `boolean added(Program program, AddressSetView set, TaskMonitor monitor, MessageLog log)` | 48?143 | Translated; dependency/build validation pending |
| `FunctionAnalyzer` | `boolean isPlaceHolderFunctionThatShouldBeFixed(Program program, Listing listing, Symbol funcSymbol)` | 150?168 | Translated; dependency/build validation pending |
| `FunctionAnalyzer` | `boolean fallthroughCall(Program program, Reference ref)` | 177?189 | Translated; dependency/build validation pending |

### CreateThunkAnalyzer.java

[Original source](../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/CreateThunkAnalyzer.java). File SHA-256 (LF): `77866f842f343842d0e0362288682ed49a4e35df5dc2c448a35ab3d9edd20b83`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `CreateThunkAnalyzer` | `<init>()` | 38?44 | Translated; dependency/build validation pending |
| `CreateThunkAnalyzer` | `boolean added(Program program, AddressSetView set, TaskMonitor monitor, MessageLog log)` | 46?52 | Translated; dependency/build validation pending |
| `CreateThunkAnalyzer` | `void registerOptions(Options options, Program prog)` | 54?61 | Translated; dependency/build validation pending |
| `CreateThunkAnalyzer` | `void optionsChanged(Options options, Program prog)` | 63?66 | Translated; dependency/build validation pending |

## Risks, unsupported cases and follow-up

Runtime support remains unverified until the required engine dependencies compile and complete matched integration runs. Preserve original Java numeric/identity/null semantics and platform distinctions documented in the parent dependency ledger. No temporary dependency on the old analyzer context has been introduced. Compile the real target, execute the matched integration PE, then compare complete GTA V entities and semantic scheduling events before declaring completion.

