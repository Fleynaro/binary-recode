# Shared Return Calls: Ghidra Port Ledger

## Status and boundaries

**Partial:** all listed analyzer/command methods now have C++23 translations, and the direct Go eligibility predicate has been ported. Compilation, transitive dependency closure, source-by-source review, and native execution remain pending; this is not an equivalent-port claim.

Preserve incoming-jump checks, contiguous-body scanning, cold-entry exclusions and CALL_RETURN override commands.

Original revision: `04c4a202939a2686c95731dc9ffde9ae4233cccf`. Full source and method hashes are in the [locked inventory](../SOURCE_LOCK.json). Native source belongs in [src](src/README.md); build ownership is the [parent configuration](../CMakeLists.txt). [Shared port evidence](../shared/GHIDRA_PORT.md), [runtime validation](../tests/cli/README.md), and [plan](../PLAN.md) describe existing versus missing work.

## Required source transfer

No original behavior is intentionally omitted. Every pending method, exception branch, option, mutation, iterator ordering rule, callback and command dependency must be transferred or given an explicit storage-only compatibility implementation before this analyzer can be marked complete. All runtime outputs and sequence comparisons remain unverified; no per-analyzer tests have been added.

## Original method ledger

### SharedReturnAnalyzer.java

[Original source](../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/function/SharedReturnAnalyzer.java). File SHA-256 (LF): `9671e65123d8a558959d73234de66381c2299bf6f74c5d22b6a1b443569d0484`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `SharedReturnAnalyzer` | `<init>()` | 65?67 | Translated; integration pending |
| `SharedReturnAnalyzer` | `<init>(String name, String description, AnalyzerType analyzerType)` | 69?73 | Translated; integration pending |
| `SharedReturnAnalyzer` | `boolean added(Program program, AddressSetView set, TaskMonitor monitor, MessageLog log)` | 75?84 | Translated; integration pending |
| `SharedReturnAnalyzer` | `boolean getDefaultEnablement(Program program)` | 86?104 | Translated; integration pending |
| `SharedReturnAnalyzer` | `void registerOptions(Options options, Program program)` | 106?118 | Translated; integration pending |
| `SharedReturnAnalyzer` | `void optionsChanged(Options options, Program program)` | 120?130 | Translated; integration pending |

### SharedReturnAnalysisCmd.java

[Original source](../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/cmd/analysis/SharedReturnAnalysisCmd.java). File SHA-256 (LF): `922b14734a7d2590d2104a0e0b1b3d9ac94026eb30a16c36a9526d54224ec528`.

| Class | Original method | Original lines | Transfer |
|---|---|---:|---|
| `SharedReturnAnalysisCmd` | `<init>(AddressSetView set, boolean assumeContiguousFunctions, boolean considerConditionalBranches)` | 51?57 | Translated; integration pending |
| `SharedReturnAnalysisCmd` | `boolean applyTo(Program program, TaskMonitor monitor)` | 59?252 | Translated; integration pending |
| `SharedReturnAnalysisCmd` | `Function getFunctionBefore(Program program, Address addr)` | 254?262 | Translated; integration pending |
| `SharedReturnAnalysisCmd` | `AddressSetView getRangeBefore(Program program, Address addr)` | 264?276 | Translated; integration pending |
| `SharedReturnAnalysisCmd` | `Function getFunctionAfter(Program program, Address addr)` | 278?286 | Translated; integration pending |
| `SharedReturnAnalysisCmd` | `AddressSetView getRangeAfter(Program program, Address addr)` | 288?300 | Translated; integration pending |
| `SharedReturnAnalysisCmd` | `void createFunction(Program program, Address entry, TaskMonitor monitor)` | 302?316 | Translated; integration pending |
| `SharedReturnAnalysisCmd` | `boolean checkIfCouldHaveFallThruTo(Program program, Address location)` | 318?338 | Translated; integration pending |
| `SharedReturnAnalysisCmd` | `void checkAboveFunction(Symbol functionSymbol, AddressSet jumpScanSet)` | 340?353 | Translated; integration pending |
| `SharedReturnAnalysisCmd` | `void checkBelowFunction(Symbol functionSymbol, AddressSet jumpScanSet)` | 355?383 | Translated; integration pending |
| `SharedReturnAnalysisCmd` | `void processFunctionJumpReferences(Program program, Address entry, TaskMonitor monitor)` | 419?468 | Translated; integration pending |
| `SharedReturnAnalysisCmd` | `List<Reference> getJumpRefsToFunction(Program program, Address entry, TaskMonitor monitor)` | 470?491 | Translated; integration pending |
| `SharedReturnAnalysisCmd` | `Reference getSingleFlowReferenceFrom(Instruction instr)` | 493?506 | Translated; integration pending |

## Risks, unsupported cases and follow-up

Native execution is unsupported until the required model, command, and scheduler dependencies compile and preserve their complete observable side effects. Preserve original Java numeric/identity/null semantics and platform distinctions documented in the parent dependency ledger. No temporary dependency on the old analyzer context has been introduced. Compile the real target, execute the matched integration PE, then compare complete GTA V entities and semantic scheduling events before declaring completion.

## Compatibility mappings and current gaps

[SharedReturnAnalysisCmd](src/SharedReturnAnalysisCmd.cppm) snapshots incoming jumps before instruction overrides, preserves the original first-flow loop break, space-sensitive neighboring-function caches, cold-entry exclusions, conditional-target caches, and cancellation swallowing. C++ `deleteSet` maps Java `delete`, and `std::logic_error` currently maps the two impossible-range `AssertException` paths; the latter exception type mapping remains pending review. Target-cache vectors use value equality and have no observable iteration in the original algorithm. [SharedReturnAnalyzer](src/SharedReturnAnalyzer.cppm) retains priority 398, the command-local default-monitor boundary, both options, language-property overrides, and the direct Go compiler-spec predicate from [the local GoRttiMapper dependency](dependencies/GoRttiMapper.cppm). Central `AnalyzerTelemetry` stage instrumentation is integrated by API but not executed; detailed oracle runtime trace hooks remain pending. [SetFlowOverrideCmd](../shared/semantics/SetFlowOverrideCmd.cppm) depends on complete model override/reference/p-code events.

## Direct Go Eligibility Dependency

[The new direct dependency module](dependencies/GoRttiMapper.cppm) ports only `GoRttiMapper.isGolangProgram(Program)` from [the original GoRttiMapper.java](../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/golang/rtti/GoRttiMapper.java#L190-L199). The method's source call chain is `Program.getCompilerSpec()` -> `CompilerSpec.getCompilerSpecDescription()` -> `CompilerSpecDescription.getCompilerSpecName()`, compared with `GoConstants.GOLANG_CSPEC_NAME`, whose exact value is `"golang"` in [GoConstants.java](../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/golang/GoConstants.java#L26). The native call chain already exists in [Program](../shared/model/Program.cppm), [CompilerSpec](../shared/model/CompilerSpec.cppm), and [CompilerSpecDescription](../shared/model/CompilerSpecDescription.cppm), so this port adds no Program API. It intentionally does not use `CompilerSpecID` or Go build markers: `hasGolangSections` is a separate method and `GoBuildInfo.fromProgram` is used by mapper construction, neither is called by this eligibility predicate. The existing [Windows PE compiler description](../shared/runtime/InMemoryServices.cppm) is `"windows"`, so the predicate returns false for that target and leaves the shared-return analyzer enabled by default. The new module is registered in [the local dependency CMake file](dependencies/CMakeLists.txt), included by the [analyzer CMake file](CMakeLists.txt), and consumed directly by [SharedReturnAnalyzer.cppm](src/SharedReturnAnalyzer.cppm). No isolated predicate test was added; analyzer CLI/runtime validation and the parent focused build remain required.

This analyzer's already explicit imports resolve its registration and model contracts directly; the remaining compile closure is in the shared command/model/scheduler layers. No changes were made to the original option, monitor, or call-return behavior during this dependency task.
