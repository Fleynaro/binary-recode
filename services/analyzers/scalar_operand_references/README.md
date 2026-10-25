# Scalar Operand References

Ports `ScalarOperandAnalyzer.checkOperands()`, `addReference()`,
`checkOffcutFuncRef()`, and jump-table filtering from
`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ScalarOperandAnalyzer.java`.

## Contract

- Required state: decoded operands and mapped PE regions.
- Consumes: `code_added`.
- Produces: operand-indexed scalar DATA references and address data objects.
- Priority: `598`.
- Consumer: reference/reporting clients.

Small constants, unmapped values, flow operands, and duplicate operand
references are rejected. Only mapped non-flow scalar operands are considered.
The numeric operand is checked in the active program address space directly;
an unmapped PE RVA is not rebased to the preferred image base.
Mapped large values are retained with their operand index and never replace an
existing relation. This preserves the positive/negative-control structure of the
fixture rather than classifying every immediate as an address.

The analyzer consumes `code_added` batches directly; an empty event span is reserved for direct full-scan calls. It caches the maximum instruction width and uses a bounded predecessor lookup to preserve overlap rejection without rebuilding a listing-wide interval index for each batch.

Golden evidence: [`tests/data/`](tests/data/).
