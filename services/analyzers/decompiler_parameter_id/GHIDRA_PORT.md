# Ghidra Port Evidence: Decompiler Parameter ID

## Sources and Related Files

- Analyzer and command: `GHIDRA_SOURCE_DIR/Ghidra/Features/Decompiler/src/main/java/ghidra/app/plugin/core/analysis/DecompilerFunctionAnalyzer.java` and `.../ghidra/app/cmd/function/DecompilerParameterIdCmd.java`.
- High-level commit contract: `GHIDRA_SOURCE_DIR/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/pcode/HighParamID.java` and `.../HighFunctionDBUtil.java`.
- Native measurement source: `GHIDRA_SOURCE_DIR/Ghidra/Features/Decompiler/src/decompile/cpp/paramid.hh`, `paramid.cc`, `ghidra_process.cc`, and `funcdata.hh`.
- Native analyzer: [`src/decompiler_parameter_id.cppm`](src/decompiler_parameter_id.cppm).
- Structured frontend and native measurement boundary: [`../../decompiler/src/decompiler.cppm`](../../decompiler/src/decompiler.cppm), [`../../decompiler/src/decompiler_impl.cppm`](../../decompiler/src/decompiler_impl.cppm), and [`../../decompiler/src/paramid.cppm`](../../decompiler/src/paramid.cppm).
- Tests and fixture: [`tests/decompiler_parameter_id_tests.cppm`](tests/decompiler_parameter_id_tests.cppm), [`tests/data/test_decompiler_parameter_id.cpp`](tests/data/test_decompiler_parameter_id.cpp), and [`tests/data/test_decompiler_parameter_id.md`](tests/data/test_decompiler_parameter_id.md).
- Build and CTest registration: [`CMakeLists.txt`](CMakeLists.txt).

## Port Status

- **Runtime optimization, behavior preserved:** the p-code adapter reuses a listing instruction only when its address is
  currently decodable and its stored bytes exactly match the immutable PE image. Missing, synthetic, or mismatched
  records continue through the production decoder. Aggregate reuse/fallback counts are attached to the decompile span.
- **Complete for the current provider contract:** bounded bodies are decompiled through production Sleigh and the native engine; committed callee prototypes are supplied so their signatures can inform call analysis.
- **Complete:** the result exposes both the final structured `FuncProto` and ordered input measurements from the Ghidra `ParamIDAnalysis(fd, false)` path. Each measurement copies its native datatype, byte width, address space, offset, and rank into value data; no native pointers escape.
- **Partial:** native rank traversal can reject an unsupported input graph. In that case the frontend reports a sanitized warning and keeps the completed decompilation usable while omitting the optional measurements; the analyzer retains any existing parameter facts and does not claim newly measured inputs.
- **Complete:** the analyzer consumes measured input types/storage, preserves existing names and ABI storage, retains existing types when native measurements are only `undefined`/unknown, and commits signature facts with `parameter_id_complete`/`parameter_id_attempted` in one context mutation.
- **Complete:** a recovered Windows x64 default model is committed as `__fastcall`; stronger imported/user signatures and already completed signatures are preserved. Regression tests cover default fastcall, storage preservation, lack of type evidence, source protection, and completion-state behavior.
- **Intentional safety difference:** a width-only `undefined` measurement does not replace a previously stored type. The PE-only fixture currently has no type database for its helpers, so this case is tested as preservation rather than claiming a type recovery that the decompiler did not produce.
- **Partial:** this analyzer supplies the x86-64 Windows-style model. Other architectures and multiple-model inference are not available through its current `AnalysisContext` adapter.
- **Partial:** Ghidra builds an acyclic call graph, checks inconsistent high-local results, resets source types at a configurable clear level, and exposes commit-data-types, commit-void-return, one-time, and timeout options. The native implementation does not reproduce these options or checks; it iterates eligible functions from the current context snapshot and isolates per-function exceptions.
- **Partial:** native `ParamIDAnalysis(fd, false)` supplies input measurements. Return types are taken from the final native `FuncProto`; the port does not expose the full Java `HighFunctionDBUtil` output-parameter selection path.
- **Verified fixture parity:** a direct PyGhidra run of the PE integration fixture reports `update_entity` as returning `undefined4` in `EAX:4`, with one `longlong *` input in `RCX:8`. The full runtime-pipeline golden asserts the same return type and is compared byte-for-byte by its focused integration test. This confirms the fixture result only; it does not close the general output-parameter and split-return limitations below.
- **Partial:** existing `FunctionParameter` storage is a single string/offset/size, so split/join storage cannot be committed faithfully. Variadic callees are omitted from the prototype adapter because the frontend prototype input does not represent a first variadic slot.
- **Pending:** add general architecture delivery, call-graph ordering, consistency checks, timeout cancellation inside the frontend, commit options, and complete split-storage/return-value semantics.

## Invariants and Risks

The root function's low-priority parameter types are replaced with width-matched `undefined` placeholders for decompilation, allowing the native engine to report its own measurements without treating weak database types as new evidence. When the measurement remains undefined, the analyzer retains the existing parameter type and storage rather than erasing useful state. Any change to this rule must keep the source-priority and empty-measurement regressions in [`tests/decompiler_parameter_id_tests.cppm`](tests/decompiler_parameter_id_tests.cppm).
