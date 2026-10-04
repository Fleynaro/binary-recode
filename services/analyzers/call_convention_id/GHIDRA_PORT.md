# Ghidra Port Evidence: Call Convention ID

## Sources and Related Files

- Original analyzer and command: `GHIDRA_SOURCE_DIR/Ghidra/Features/Decompiler/src/main/java/ghidra/app/plugin/core/analysis/DecompilerCallConventionAnalyzer.java` and `.../ghidra/app/cmd/function/DecompilerParallelConventionAnalysisCmd.java`.
- Original Windows x64 compiler model: `GHIDRA_SOURCE_DIR/Ghidra/Processors/x86/data/languages/x86-64-win.cspec`.
- Native analyzer: [`src/call_convention_id.cppm`](src/call_convention_id.cppm).
- Native structured prototype result and provider API: [`../../decompiler/src/decompiler.cppm`](../../decompiler/src/decompiler.cppm) and [`../../decompiler/src/decompiler_impl.cppm`](../../decompiler/src/decompiler_impl.cppm).
- Regression coverage: [`tests/call_convention_id_tests.cppm`](tests/call_convention_id_tests.cppm) and [`../../decompiler/tests/decompiler_integration_tests.cppm`](../../decompiler/tests/decompiler_integration_tests.cppm).
- Build and CTest registration: [`CMakeLists.txt`](CMakeLists.txt).

## Port Status

- **Complete for the supported Windows x64 model:** the analyzer reads the native `FuncProto` model name from structured decompiler output; it does not infer conventions by searching rendered C text.
- **Complete:** an implicit Windows x64 `default` model is reported as `__fastcall` through `ArchitectureDescription.default_calling_convention`, while the C printer continues to omit a default convention token.
- **Complete:** explicitly requested `__fastcall` remains a concrete named model and prints without an unknown-convention warning. The provider bootstrap also recognizes `__cdecl`, `__stdcall`, and a distinct `__thiscall` model; standard aliases point directly to a concrete fastcall model because Ghidra rejects alias-to-alias chains.
- **Complete for the supported Windows x64 model:** positional arguments select RCX/RDX/R8/R9 or XMM0_Qa through XMM3_Qa by each argument's position and type; later arguments use stack offset 40. Tests also verify the fastcall small-aggregate rules remain separate from `__thiscall`, the Windows `wchar_t` size, and structured default/explicit convention names.
- **Complete:** the candidate filter requires useful signature evidence and skips known conventions, external functions, thunks, call-fixup functions, and `std::` namespace functions. The signature transaction changes the convention while carrying forward the other signature facts and source priority.
- **Partial:** Ghidra evaluates multiple compiler models and checks custom storage, inline functions, external glue, and more detailed signature-source rules. The native analyzer uses one Windows x64 provider model and does not reproduce the full eligibility/restore/warning flow.
- **Partial:** `AnalysisContext` does not supply a general architecture/compiler-spec model to this analyzer. Non-Windows x64, SysV x64, and 32-bit convention identification remain unsupported here.

## Behavioral Differences and Follow-up

The source analyzer obtains the convention from decompiler/compiler-model analysis, then applies it to eligible functions. The native port now follows that structured path for the supported model. The earlier declaration-token scan and its risks from comments, literals, callback types, unrelated declarations, and body text have been removed.

The synthetic compiler spec still leaves some Windows compiler-spec details out, including call-fixup payloads and the complete data-organization table. Its analyzer also lacks the general model-candidate and full function-eligibility metadata needed to match Ghidra outside this x64 model.
