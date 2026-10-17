# Reference Ghidra Port Evidence

Original Ghidra source paths below are relative to `GHIDRA_SOURCE_DIR`.

## Scope and Sources

- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java` — the full instruction-reference analyzer, its option families, reference filtering, string/pointer/table probes, subroutine checks, and one-time disassembly scheduling.
- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/DataOperandReferenceAnalyzer.java` — the inherited analyzer variant that overrides function creation to keep data pointers from becoming functions.
- [`src/reference.cppm`](src/reference.cppm) — current native analyzer.
- [`tests/reference_tests.cppm`](tests/reference_tests.cppm) — focused p-code/reference and scheduler-scope tests.
- [`tests/data/test_reference.cpp`](tests/data/test_reference.cpp), [`tests/data/test_reference.md`](tests/data/test_reference.md), and [`tests/data/run_ghidra.py`](tests/data/run_ghidra.py) — native fixture, checked-in Java observation, and regeneration script.
- [`CMakeLists.txt`](CMakeLists.txt), [`build.bat`](build.bat), and [`README.md`](README.md) — feature build and navigation.
- Shared state contracts: [`../shared/src/analyzer_types.cppm`](../shared/src/analyzer_types.cppm) and [`../shared/src/analyzer_context.cppm`](../shared/src/analyzer_context.cppm).

## Port Status

The port is **partial**. Ghidra iterates existing instruction references and combines listing operands, p-code, memory, relocation data, and analyzer options. The current native analyzer instead resolves concrete memory references from decoded p-code and selected typed operands; it does not claim the complete Java analyzer contract.

### Transferred and tested

- The analyzer subscribes to `code_added`, `constant_added`, and `external_added` events. Exact nonempty code-event addresses bound instruction scans. Constant/external changes refresh broadly because the native model has no reverse dependency index yet.
- Concrete absolute VAs and PE RVAs are accepted only when they resolve into mapped image memory. Register-relative text alone is rejected.
- LOAD/STORE p-code memory operations and RAM COPY input/output varnodes produce DATA references with explicit read, write, or read/write direction. Operand index is retained where the decoded instruction exposes it.
- Existing non-analysis references retain their original provenance and relation kind when analysis adds access-direction evidence; duplicate relations merge read/write access.
- Duplicate references are not emitted twice. A focused fixture compares seven exact `(source, target, operand, access)` rows, and a scope test proves an unrelated `code_added` event cannot trigger a reference.
- Repeat analysis is tested for idempotence on the loaded fixture.
- Address-valued operands on non-flow instructions retain an unspecified-access DATA relation so that code-pointer candidates represented by Ghidra listing references are not silently lost.
- Unspecified-access references into executable memory pass source-flow, p-code-calculation, incoming-read/write, ownership, and bounded pseudo-flow checks before the target is flow-disassembled. The analysis emits normal `code_added` events and deliberately does not create a function from the pointer.
- The pseudo-flow check follows direct branches and fall-throughs, rejects zero-filled entries, decode conflicts, body-data overlap, and offcut references, and caps its walk at 4,000 instructions to match Ghidra's default safety bound.

### Not transferred and remaining risks

- The Java defaults and options for ASCII/Unicode strings, pointer creation, relocation guidance, address-table candidates, switch tables, execute-flag checks, and full `ReferenceManager` source/kind iteration are not implemented by this native analyzer.
- The pseudo-subroutine check is a native approximation of Ghidra's `PseudoDisassembler`: it uses the current Sleigh decode context, handles one decoded flow destination per instruction, and calls synchronous `AnalysisContext::disassemble_flow()` instead of a delayed `DisassembleCommand`. Architecture-specific context changes, delay slots, external-memory blocks, and all Java `FlowType` cases remain compatibility risks.
- Operand-only pointer/string references, offcut functions, relocation-derived pointer chains, external jumps, thunk repair, and code-found bookmarks remain incomplete. Address-valued references are retained as analyzer-source relations even though Ghidra may already have attached them as DEFAULT disassembler rows.
- `DataOperandReferenceAnalyzer` is not equivalent to the current native pass yet. The native module does not perform Java's full inherited scan; it only emits selected concrete memory relations and suppresses no function-creation path because it does not create functions itself.
- The PE fixture's seven Ghidra rows are all pre-existing `DEFAULT` disassembler references, so they validate exact read/write semantics and no duplicate analyzer side effects. They do not demonstrate that Ghidra adds an `ANALYSIS` row on this particular compiler build.
- Constant and external symbol changes currently cause broad refreshes. This is intentionally conservative until the shared model can index references by their dependencies.

## Validation

`build.bat analyzer --test --gtest_filter=ReferenceAnalyzerTest.DisassemblesValidatedAddressTargetsWithoutCreatingFunctions:ReferenceAnalyzerTest.DoesNotDisassembleReadAccessTargetsAsCode` builds the analyzer targets and runs the two new code-discovery contracts; both were also invoked directly from `analyzer_reference_tests.exe`. PyGhidra fixture generation must use the repository wrapper [`../../../scripts/run_ghidra_python.bat`](../../../scripts/run_ghidra_python.bat); it was not rerun because these tests exercise native disassembly scheduling rather than the reference-row fixture.
