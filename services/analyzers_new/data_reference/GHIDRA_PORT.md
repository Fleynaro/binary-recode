# Data Reference: Ghidra Port Ledger

## Status and boundaries

**Partial:** all listed explicit analyzer methods have native source bodies. Shared dependency closure, compilation and native execution remain pending. Syntax-tree inventory identifies every explicit method in these files, including constructors and nested classes; detailed semantic review and transitive dependency closure remain in progress. This document does not claim an equivalent port.

Reuse the exact operand-reference algorithm with DATA_ANALYZER routing and the original createFunctions override.

Original revision: `04c4a202939a2686c95731dc9ffde9ae4233cccf`. Full source and method hashes are in the [locked inventory](../SOURCE_LOCK.json). Native source belongs in [src](src/README.md); build ownership is the [parent configuration](../CMakeLists.txt). [Shared port evidence](../shared/GHIDRA_PORT.md), [runtime validation](../tests/cli/README.md), and [plan](../PLAN.md) describe existing versus missing work.

## Required source transfer

No original behavior is intentionally omitted. Every pending method, exception branch, option, mutation, iterator ordering rule, callback and command dependency must be transferred or given an explicit storage-only compatibility implementation before this analyzer can be marked complete. All runtime outputs and sequence comparisons remain unverified; no per-analyzer tests have been added.

## Dependency closure update

`DataOperandReferenceAnalyzer` consumes the base `OperandReferenceAnalyzer` contract without duplicating its direct `StringDataTypes`, `Undefined`, or `SegmentedAddressSpace` dependencies. Its notification category and explicit no-function-creation override are unchanged. Compilation remains dependent on shared model registration and the base analyzer's runtime/command closure.

## Original method ledger

### DataOperandReferenceAnalyzer.java

[Original source](../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/DataOperandReferenceAnalyzer.java). File SHA-256 (LF): `36ad3812953d88d4f4de593c0f06f2fae1fab38aa296777ca4547554f1eb26a6`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `DataOperandReferenceAnalyzer` | `<init>()` | 33?36 | Translated; dependency/build validation pending |
| `DataOperandReferenceAnalyzer` | `void createFunctions(Program program, AddressSet functionStarts)` | 38?41 | Translated; dependency/build validation pending |

## Risks, unsupported cases and follow-up

All native cases are unsupported until the implementation and required engine dependencies exist. Preserve original Java numeric/identity/null semantics and platform distinctions documented in the parent dependency ledger. No temporary dependency on the old analyzer context has been introduced. Compile the real target, execute the matched integration PE, then compare complete GTA V entities and semantic scheduling events before declaring completion.

