# Direct Low-P-Code Decompiler Test Plan

## Purpose and Existing Coverage

The requested target is `services/decompiler/tests/decompiler_integration_tests.cppm`. It currently has two direct Low P-Code end-to-end cases: a mixed 64-bit arithmetic stream and a memory load/store stream. Those prove that basic instructions reach native analysis through `ScriptedPcodeProvider` without Sleigh, but neither exercises a control-flow edge, a composite value wider than a machine word, or arithmetic whose destination is narrower than its operands' usual C type.

The larger `decompiler_datatests.cppm` suite covers loops, conditional flow, arithmetic, calls, and aggregates from x86 bytes decoded by Sleigh. Those cases do not validate that hand-authored Low P-Code itself can express and preserve the same tricky behaviors through the direct provider path.

## Proposed Tests

All cases below will build `PcodeOperation` records with `recode::core::low_pcode` helpers, pass them through `ScriptedPcodeProvider`, and use the existing test architecture and explicit type/prototype metadata. None will encode x86 bytes or invoke Sleigh.

1. **`DecompilerLowPcode.DirectRelativeBranchDiamond`**

   Supply one direct P-Code stream with these sequence positions: `0 INT_NOTEQUAL`, `1 CBRANCH`, `2 COPY(return=5)`, `3 RETURN`, `4 COPY(return=9)`, `5 RETURN`. The conditional branch at sequence 1 uses relative sequence offset `+3` to reach sequence 4; the false path falls through to sequence 2. The test will check that the raw provider record contains the conditional branch, complete analysis artifacts are produced, and the generated function contains both return outcomes under a conditional decision. A checked-in Markdown report will capture the complete raw/high P-Code, CFG, and C output.

2. **`DecompilerLowPcode.SubpieceCrossesPieceBoundary`**

   Join two 8-byte inputs with `PIECE` into a 16-byte temporary, then extract 8 bytes with `SUBPIECE` at byte offset 7 and return the result. This deliberately straddles the join boundary: semantically the result is `((high & 0x00ffffffffffffff) << 8) | (low >> 56)`. Assertions will inspect the raw widths and offset, and verify that both named inputs survive in the generated function. A checked-in full report will make the transformed expression reviewable and guard the precise behavior.

3. **`DecompilerLowPcode.NarrowUnsignedAdditionKeepsByteWidth`**

   Add one to a one-byte unsigned input with a one-byte `INT_ADD` destination, copy that byte into the one-byte return location, and return it as `uint8_t`. This checks modular wraparound at the Low P-Code destination width, where C integer promotion could otherwise hide a missing truncation. Assertions will inspect the one-byte raw operands/destination and named result path; a full report will preserve the native C output as a golden.

## Critical Review of the Plan

- **Novelty and scope:** The three cases fill different gaps in the direct-provider tests: relative control flow, an unaligned extraction across a 64-bit piece boundary, and one-byte result truncation. Existing x86-based data tests provide related semantic coverage but cannot substitute for this source-boundary coverage. The tests remain in the requested integration module and do not add production changes.
- **Branch-target correctness:** P-Code relative branch constants address operation sequence positions. The native `FlowInfo::findRelTarget` implementation computes the destination as the branch operation sequence plus the constant offset (`services/decompiler/src/interface_runtime.cppm`, `FlowInfo::findRelTarget`). With the planned six-operation stream, `CBRANCH` at index 1 plus 3 reaches index 4. Keeping the stream in one `Instruction` is intentional and ensures the input is still direct Low P-Code rather than a byte decoder fixture.
- **Composite-width risk:** A 16-byte `PIECE` temporary is deliberately outside the native pointer width. This should cover an important multi-limb edge without returning a 128-bit object or depending on ABI aggregate-return rules. The byte offset 7 is more discriminating than offsets 0 or 8 because the expected result uses bits from both operands. Raw-structure assertions plus the full output golden will guard against a test that merely checks successful decompilation.
- **Narrow-integer risk:** The one-byte arithmetic must keep the `INT_ADD` result itself one byte; widening it and relying only on a typed C return would not test the intended Low P-Code truncation. Raw storage-width assertions will make that boundary explicit. The input and result types will both be unsigned one-byte types so the C behavior is well-defined modulo 256.
- **Golden-report tradeoff:** Whole-report goldens can be sensitive to output changes, but the two existing direct Low-P-Code integration cases already use this mechanism. Matching that convention gives future reviewers a stable record of the exact low/high P-Code and C expression. Any first-run mismatch will be inspected before a deliberate baseline is added.
- **Rejected additions:** An irreducible loop, a malformed zero-width operation, and unreachable p-code after a terminator were considered but excluded. The loop would make this small gap-filling change harder to diagnose and is already covered through the larger datatest suite; malformed-input handling is a separate frontend contract concern; and the native treatment of retained raw p-code after a terminator would make the expected integration contract less clear. These three selected cases have a narrower, directly assertable semantic invariant each.

## Readiness Decision

The cases above are distinct, feasible with the repository's Low-P-Code builders, and directly exercise behavior absent from the existing direct Low-P-Code tests. The branch sequence offset and 16-byte join assumptions were checked against the source-level contracts. This review authorized implementation; the three planned cases were subsequently added to the requested test module with matching full-report goldens.
