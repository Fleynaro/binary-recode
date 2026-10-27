# Stack Analyzer

This C++23 analyzer infers stack-frame metadata, stack variables, and typed stack references from decoded function instructions. Its responsibility is limited to stack artifacts in the shared analysis context; it does not own disassembly, function discovery, or persistent result storage.

## In-place navigation

- Parent analyzer collection: [`../README.md`](../README.md)
- Port behavior and known gaps: [`GHIDRA_PORT.md`](GHIDRA_PORT.md)
- Analyzer implementation: [`src/stack.cppm`](src/stack.cppm)
- Focused native tests: [`tests/stack_tests.cppm`](tests/stack_tests.cppm)
- Behavioral fixture and Ghidra instructions: [`tests/data/README.md`](tests/data/README.md)
- C++ fixture source: [`tests/data/test_stack.cpp`](tests/data/test_stack.cpp)
- Saved-register, dynamic-frame, and branch-merged `alloca_probe` assembly cases: [`tests/data/test_stack_asm.asm`](tests/data/test_stack_asm.asm)
- CFG stack-alias fixture: [`tests/data/test_stack_path_asm.asm`](tests/data/test_stack_path_asm.asm) and [`tests/data/test_stack_path.md`](tests/data/test_stack_path.md)
- Loop-carried stack-alias fixture: [`tests/data/test_stack_loop_alias.asm`](tests/data/test_stack_loop_alias.asm)
- Repeated-reference loop fixture: [`tests/data/test_stack_loop_repeated_reference.asm`](tests/data/test_stack_loop_repeated_reference.asm)
- Security-cookie call-fixup fixture: [`tests/data/test_stack_call_residual.asm`](tests/data/test_stack_call_residual.asm)
- Wrapped dynamic-stack fixture: [`tests/data/test_stack_wrap32.asm`](tests/data/test_stack_wrap32.asm)
- Conditional dynamic-stack join fixture: [`tests/data/test_stack_branch_dynamic_offset.asm`](tests/data/test_stack_branch_dynamic_offset.asm)
- Windows x64 preserved-register fixture: [`tests/data/test_stack_preserved_nonvolatile.asm`](tests/data/test_stack_preserved_nonvolatile.asm)
- Subregister constant/`SUBPIECE` fixture: [`tests/data/test_stack_subregister_constant.asm`](tests/data/test_stack_subregister_constant.asm)
- CFG fixture build script: [`tests/data/build_path.bat`](tests/data/build_path.bat)
- Fixture build script: [`tests/data/build.bat`](tests/data/build.bat)
- Ghidra oracle/report script: [`tests/data/run_ghidra.py`](tests/data/run_ghidra.py)
- Analyzer build wrapper: [`build.bat`](build.bat)
- Build and test target registration: [`CMakeLists.txt`](CMakeLists.txt)

The module has one implementation source under `src/` and one focused test module under `tests/`. The `tests/data/` child directory owns the reproducible PE fixture, its assembler source, and the script that snapshots the corresponding Ghidra artifacts.

## Runtime contract

- Analyzer descriptor name: `Stack`.
- Priority: `903`.
- Consumes newly added or changed functions after their instruction bodies are available.
- Produces stack variables, stack references, and stack-frame updates in the in-memory `AnalysisContext`.
- The `stack` option enables the analyzer. `create_stack_parameters` controls whether ABI parameter slots become variables; it defaults to disabled. Stack references are still recorded when parameter variable creation is disabled. For Windows x64, the first stack-passed argument is at entry `RSP+0x28` after the return address and home area; x86 uses entry `ESP+4`.
- Ordinary Windows x64 calls preserve stack aliases held in `RSI` and `RDI`, following the processor's `x86-64-win.cspec` unaffected-register list.
- The analyzer has no independent database writer. Normal event persistence belongs to the application pipeline, while the CLI benchmark uses only its transient context.
- Default local names follow Ghidra's stack convention: negative offsets use `local_<hex>` and nonnegative local slots use `local_res<hex>`; ABI parameter names remain `param_<hex>` when parameter variables are enabled.

The implementation propagates stack-relative aliases and locally constant integer values through common Sleigh p-code copies, extensions, `SUBPIECE`, arithmetic, bitwise `AND`, and equal-value merges. `stack_integer_subpieces_propagated` reports how many subpiece constants were recovered. The `test_stack_subregister_constant.exe` fixture verifies the chain `LEA R9D` → `SUBPIECE` → `INT_ZEXT` → stack-derived `RCX` arithmetic, expecting the vector store at `Stack[-0x70]`. A basic-block worklist carries facts over reachable control flow using fallthrough-first depth-first traversal, which lets Ghidra's current fallthrough state reach a join before the saved conditional edge. At an unvisited join, a later concrete observation can replace provisional state; once visited, the first path is retained. The `test_stack_branch_dynamic_offset.exe` fixture verifies this order with two possible RSP values and expects Ghidra's first `Stack[-0x8]` reference. For a loop-carried state, native identifies the loop's strongly connected component, re-evaluates the loop header once, and replays only edges leaving that component. The `test_stack_loop_alias.exe` fixture verifies a loop-carried alias reaching a post-loop load; the separate repeated-reference fixture confirms that Ghidra's final listing keeps the first recorded offset for its repeated static access. These are bounded cases, not proof of general loop equivalence. SCC analysis is O(blocks + edges), runs only for functions with a backward edge, and uses a per-function cap of 65,536 blocks (estimated peak additional working memory below 8 MiB); the vectors are released after that function. A larger cyclic function skips this replay and keeps the conservative first-observation behavior. The `RCX=-16; AND RCX,-16; CALL __chkstk; SUB RSP,RCX` fixture matches Ghidra's `Stack[-0x28]:4` after the Windows x64 `alloca_probe` fix-up. The security-cookie fixture also matches Ghidra's residual CALL stack decrement: its call-fixup replaces the CALL p-code operation, leaving the architecture p-code's return-address push in the symbolic state, so a later `[RSP+0x20]` reference is `Stack[-0x28]` after a `0x40` allocation. Symbolic offsets are narrowed to signed 32 bits before the native range check, matching Java's `(int) extendedOffset` in `NewFunctionStackAnalysisCmd`; the analyzer reports the aggregate number of narrowed values in `stack_offsets_narrowed`. Both known compiler-spec replacements avoid ordinary ABI volatile-register kills; other calls invalidate volatile register aliases. The analyzer uses p-code `LOAD`/`STORE` operations to find references through saved stack pointers and register-sized stack adjustments. Access width follows Ghidra's reverse `LOAD`/`STORE` scan; one-byte storage is used for stack-address expressions such as `LEA`. Operand qualifiers remain a fallback when p-code is unavailable. Overlapping stack accesses normally merge ranges; to match `accumulateVariable()`, an access leaves the first intersected variable unchanged when its width already matches that variable. The `test_stack_path.exe` equal-width overlap case verifies that both stack references remain while the variable stays `Stack[-0x18]:4`. The `cfg_register_path_replacements` metric counts changed facts accepted at joins; `cfg_loop_carried_replays` counts loop-header replays and `cfg_loop_replay_budget_skips` counts cyclic functions above the SCC block cap.

## Dependencies and validation

`analyzer_stack` links to `ReCode::AnalyzerShared`, which supplies the analysis context, decoded instruction records, PE machine metadata, call-fixup metadata, and shared telemetry API. The test executable also links the call-fixup installer, disassembly, and subroutine-reference analyzers plus `ReCode::AnalyzerTestSupport` and GoogleTest. CMake defines the C++ module dependency graph in [`CMakeLists.txt`](CMakeLists.txt).

Build and run only this module's tests with:

```powershell
.\services\analyzers\stack\build.bat --test --gtest_filter=AnalyzerPipelineTest.FindsStackVariablesAndReferences
```

Rebuild the native PE fixture and generate a Ghidra snapshot with:

```powershell
.\services\analyzers\stack\tests\data\build.bat
.\scripts\run_ghidra_python.bat services\analyzers\stack\tests\data\run_ghidra.py
```

The Ghidra script uses the repository wrapper to select the configured PyGhidra environment. The exact Java source comparison is documented in [`GHIDRA_PORT.md`](GHIDRA_PORT.md).
