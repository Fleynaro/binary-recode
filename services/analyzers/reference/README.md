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
only when their p-code values are concrete and mapped. References retain their
read/write direction, operand index, and existing stronger provenance. Exact
code events scope the scan; constant/external changes currently refresh the
pass broadly. The implementation does not create functions from data operands,
and duplicate references are retained only once. This is a partial port: string,
pointer, relocation, table, subroutine, external-flow, and delayed-disassembly
families from Ghidra remain pending.

Golden evidence: [`tests/data/`](tests/data/) and
[`../data_reference/tests/data/`](../data_reference/tests/data/).
Port comparison and remaining gaps: [`GHIDRA_PORT.md`](GHIDRA_PORT.md).
