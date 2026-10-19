# Shared Return Calls GoRttiMapper Port

## Status and scope

**Complete as a source-method translation; native compilation and runtime validation pending.** This module ports only the static `isGolangProgram(Program)` eligibility gate needed by `SharedReturnAnalyzer`. It does not port Go RTTI construction, GoBuildInfo parsing, Go section discovery, symbol lookup, datatype mapping, or markup.

The original implementation is [GoRttiMapper.java](../../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/golang/rtti/GoRttiMapper.java#L190-L199). Its only direct callee chain is `Program.getCompilerSpec()` -> `CompilerSpec.getCompilerSpecDescription()` -> `CompilerSpecDescription.getCompilerSpecName()`. The result is compared exactly and case-sensitively to `GoConstants.GOLANG_CSPEC_NAME`; [GoConstants.java](../../ghidra-source/Ghidra/Features/Base/src/main/java/ghidra/app/util/bin/format/golang/GoConstants.java#L26) defines that name as `"golang"`.

## Transfer and compatibility

[GoRttiMapper.cppm](GoRttiMapper.cppm) returns true only when the selected compiler-spec description's name equals `"golang"`. Its exported adapter lives in the Shared Return Calls dependency namespace to avoid defining a second `GoRttiMapper` type beside the broader helper under shared semantics. [SharedReturnAnalyzer.cppm](../src/SharedReturnAnalyzer.cppm) imports and aliases this direct dependency. The matching native accessors already exist in [Program.cppm](../../shared/model/Program.cppm), [CompilerSpec.cppm](../../shared/model/CompilerSpec.cppm), and [CompilerSpecDescription.cppm](../../shared/model/CompilerSpecDescription.cppm); no model or `Program` API change is needed. The predicate is a constant-depth metadata read and does not scan memory or parse binary markers.

Compiler-spec ID and Go build markers are intentionally not consulted. In the source, `GoRttiMapper.hasGolangSections` is a separate helper and `GoBuildInfo.fromProgram` belongs to the Go mapper construction path; neither is called by `isGolangProgram`. `SharedReturnAnalyzer.getDefaultEnablement` uses this predicate to disable Go programs, while `canAnalyze` itself remains the inherited unconditional eligibility check. The in-memory x86/Windows PE profile reports compiler-spec name `"windows"` in [InMemoryServices.cppm](../../shared/runtime/InMemoryServices.cppm), so it is not classified as Go and is not disabled by this gate.

## Build, tests, and remaining risks

[CMakeLists.txt](CMakeLists.txt) registers this C++ module in `analyzers_new_shared`; the parent [Shared Return Calls CMakeLists.txt](../CMakeLists.txt) adds the dependency directory. [SharedReturnAnalyzer.cppm](../src/SharedReturnAnalyzer.cppm) imports the local module directly. The parent README and port evidence are [README.md](../README.md) and [GHIDRA_PORT.md](../GHIDRA_PORT.md); native integration testing follows [the analyzer CLI test guide](../../tests/cli/README.md).

No isolated predicate test was added in this narrow dependency change. The parent focused build must establish C++ module compile completion, and the parent runtime check should confirm that the Windows PE profile remains eligible/enabled and that a compiler description named exactly `"golang"` is disabled by default. Non-Go compiler-spec behavior is exact name equality, not heuristic Go binary detection; this intentionally preserves the original method rather than broadening eligibility logic.
