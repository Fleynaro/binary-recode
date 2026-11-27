# Ghidra Port Evidence — Scalar Operand References

## Port Status

**Partial and deliberately PE-scoped.** The native analyzer implements the mapped scalar-reference path for the
current `AnalysisContext` and PE image model. It is not a full replacement for Ghidra's general address-space,
relocation, symbol, and address-table behavior.

The implementation is [`src/scalar_operand_references.cppm`](src/scalar_operand_references.cppm). Shared listing,
instruction, reference, function, and relocation inputs are exposed by
[`../shared/src/analyzer_context.cppm`](../shared/src/analyzer_context.cppm) and
[`../shared/src/analyzer_types.cppm`](../shared/src/analyzer_types.cppm). The feature target and test registration are
in [`CMakeLists.txt`](CMakeLists.txt); its focused wrapper is [`build.bat`](build.bat). Behavioral coverage is in
[`tests/scalar_operand_references_tests.cppm`](tests/scalar_operand_references_tests.cppm), with fixture evidence in
[`tests/data/test_scalar_operand_references.md`](tests/data/test_scalar_operand_references.md). The feature overview
is [`README.md`](README.md).

## Original Sources Studied

Paths below are relative to `GHIDRA_SOURCE_DIR`.

- `Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ScalarOperandAnalyzer.java` (relative to
  `GHIDRA_SOURCE_DIR`) supplies the `code_added` analyzer contract, operand scanning, sentinel/small-value rejection,
  relocation guidance, address-space probing, speculative operand-reference filtering, instruction/function offcut
  checks, and jump-table salvage for selected offcut references.

## Behavior Transferred

- **Complete within the current PE mapped-address path:** the analyzer examines immediate/address operands, rejects
  absent values, known numeric sentinels, and small values without relocation evidence, then accepts the operand only
  when its value is already a mapped program-space address. Raw scalar values are not rebased from PE RVA to preferred
  VA; Ghidra's ScalarOperandAnalyzer.addReference() resolves an address-space offset directly.
- **Complete within the modeled reference contract:** a target inside an instruction or away from a function entry is
  rejected. Any existing reference on the same operand suppresses scalar speculation, regardless of its destination;
  matching control-flow references also retain precedence. [`PreservesExistingOperandReference`](tests/scalar_operand_references_tests.cppm)
  covers an existing different-target operand reference. Added references keep the source instruction and operand index.
- **Partial relocation parity:** supported PE relocation entries are checked against the bytes encoded in the
  instruction, using the relocation type's width and the current architecture's pointer width. This does not model
  Ghidra's exact `Scalar.bitLength()` read at each relocation-bearing instruction byte, its general
  `RelocationTable.isRelocatable()` policy, or every non-PE relocation format. The native decoded operand currently
  carries a numeric value and instruction-sized mask but no scalar bit-width contract; inferring it from either PE
  relocation type or mask extent is not established as equivalent. The shared decoded-operand API must expose the
  scalar's exact bit width before this discrepancy can be corrected safely.
- **Runtime optimization, behavior preserved:** scalar analysis visits only addresses in the delivered `code_added` batch
  (direct calls with an empty batch keep the complete scan). The maximum instruction width is initialized from the listing
  and extended from later code events. Offcut checks walk only preceding starts within that exact width bound, preserving
  the previous any-containing-instruction result for overlapping synthetic records. An exact instruction start is not an
  offcut unless an earlier overlapping record also contains that address. `RejectsTargetCoveredByEarlierOverlappingInstruction`
  covers this compatibility case.

## Differences, Omissions, and Risks

- **Partial address-space support:** native candidates are mapped PE VAs only. Ghidra probes its address factory's
  spaces and excludes overlay spaces; native `AnalysisContext` does not expose that complete address-space model.
- **Not transferred:** Ghidra's `checkForJumpTable()` can use `AddressTable.getEntry()` to salvage offset references
  from selected computed-jump offcuts. The native scalar analyzer rejects the offcut; address-table recovery is a
  separate analyzer and does not currently reproduce this call path.
- **Behavioral difference:** Ghidra accepts some addresses outside memory when a non-default symbol identifies them.
  The native path requires a mapped PE memory region, keeping this speculative analyzer conservative.
- **Incremental behavior:** Ghidra's `added()` scans the delivered address set. The native descriptor also reacts
  to `code_added`, and the implementation now limits operand checks to those incoming addresses while maintaining the
  maximum-width bound as code is added. Direct full scans remain available to focused tests.
## Validation and Follow-up

- The focused fixture test checks positive mapped references and small/address-like negative controls. The additional
  synthetic overlap test protects the optimized offcut lookup. Run both through
  `cmd /c build.bat scalar_operand_references --test`.
- ScalarOperandReferencesIntegrationTest.DoesNotRebaseUnrelocatedScalarAsPeRva verifies that an immediate equal to
  an image RVA does not produce a reference to the preferred-base address, matching Ghidra's direct address-space
  lookup.
- Follow-up parity work should compare general symbol-space behavior and jump-table offset salvage against Ghidra
  before claiming broader compatibility. Do not infer full Java equivalence from these PE fixtures.
- `PreservesExistingOperandReference` now protects Ghidra's exact per-operand guard with different existing and scalar
  targets. Source inspection confirmed the native predicate already matched; the earlier SOR-007 finding was withdrawn.
  The strengthened assertion awaits the main agent's validation.
- Relocation width parity remains pending a shared decoded-operand bit-width field. The analyzer-local test filter for
  the operand suppression case is `AnalyzerPipelineTest.PreservesExistingOperandReference`; validation is delegated
  to the main agent for this implementation phase.
