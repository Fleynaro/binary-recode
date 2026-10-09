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
  absent values, known numeric sentinels, and small values without relocation evidence, then resolves a mapped VA or
  an RVA converted to a preferred image VA.
- **Complete within the modeled reference contract:** a target inside an instruction or away from a function entry is
  rejected. Existing operand references and matching control-flow references retain precedence over a speculative
  scalar reference. Added references keep the source instruction and operand index.
- **Partial relocation parity:** supported PE relocation entries are checked against the bytes encoded in the
  instruction, using the relocation type's width and the current architecture's pointer width. This does not model
  Ghidra's general `RelocationTable.isRelocatable()` policy or every non-PE relocation format.
- **Runtime optimization, behavior preserved:** scalar offcut checks use a sorted prefix-maximum end index built once
  per analyzer invocation. Binary search tests all earlier starts in logarithmic time while preserving the prior
  any-containing-instruction result for overlapping synthetic records. An exact instruction start is not an offcut
  unless a different earlier overlapping record also contains that address. The focused regression
  `RejectsTargetCoveredByEarlierOverlappingInstruction` covers this compatibility case.

## Differences, Omissions, and Risks

- **Partial address-space support:** native candidates are mapped PE VAs or RVAs. Ghidra probes its address factory's
  spaces and excludes overlay spaces; native `AnalysisContext` does not expose that complete address-space model.
- **Not transferred:** Ghidra's `checkForJumpTable()` can use `AddressTable.getEntry()` to salvage offset references
  from selected computed-jump offcuts. The native scalar analyzer rejects the offcut; address-table recovery is a
  separate analyzer and does not currently reproduce this call path.
- **Behavioral difference:** Ghidra accepts some addresses outside memory when a non-default symbol identifies them.
  The native path requires a mapped PE memory region, keeping this speculative analyzer conservative.
- **Incremental difference:** Ghidra's `added()` scans the delivered address set. The current native descriptor reacts
  to `code_added`, while the analyzer scans the accumulated instruction map on each invocation. A fine-grained
  dependency-aware event implementation remains separate follow-up work.
- The overlap index is rebuilt from the instruction map for each call. This is intentional: scalar analysis does not
  mutate the instruction listing, so the snapshot remains valid for the complete scan and needs no cross-event cache
  invalidation contract.

## Validation and Follow-up

- The focused fixture test checks positive mapped references and small/address-like negative controls. The additional
  synthetic overlap test protects the optimized offcut lookup. Run both through
  `cmd /c build.bat scalar_operand_references --test`.
- Follow-up parity work should compare general symbol-space behavior and jump-table offset salvage against Ghidra
  before claiming broader compatibility. Do not infer full Java equivalence from these PE fixtures.
