# Reference

Ports the instruction-side behavior of `OperandReferenceAnalyzer` from
`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/OperandReferenceAnalyzer.java`.

## Contract

- Required state: Sleigh p-code and mapped PE regions.
- Consumes: `code_added`.
- Produces: analysis-source DATA references.
- Priority: `600`.
- Consumers: data references and downstream state observers.

LOAD/STORE memory operations and RAM COPY input/output varnodes are resolved
only when their p-code values are concrete and mapped. Address-valued operands
also retain a data reference when they are not control-flow operands. References
retain their read/write direction, operand index, and existing stronger
provenance. Unspecified-access references to executable bytes pass a bounded
Ghidra-style pseudo-subroutine check and may trigger flow disassembly; the
Reference analyzer deliberately leaves function creation to later code-added
consumers. Exact code events scope the scan; constant/external changes currently
refresh the pass broadly. This remains a partial port: strings, pointer data,
relocations, address and switch tables, external-flow repair, and Ghidra's full
pseudo-disassembler context behavior are not transferred.

The focused tests cover exact operand references, event scope, validated
address-target disassembly without premature function creation, read-access
rejection, and repeat-analysis idempotence. Run them with
`build.bat analyzer --test --gtest_filter=ReferenceAnalyzerTest.*:AnalyzerPipelineTest.MaterializesMemoryReferences:AnalyzerPipelineTest.ReAnalyzeAllIsIdempotentForExistingListing`.

Golden evidence: [`tests/data/`](tests/data/) and
[`../data_reference/tests/data/`](../data_reference/tests/data/).
Port comparison and remaining gaps: [`GHIDRA_PORT.md`](GHIDRA_PORT.md).
