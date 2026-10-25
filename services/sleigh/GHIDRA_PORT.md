# Ghidra Port Evidence

The service maps the native `Sleigh::oneInstruction`, `instructionLength`, `printAssembly`, `PcodeEmit`, and `AssemblyEmit` behavior from `Ghidra/Features/Decompiler/src/decompile/cpp/sleigh.hh`, `translate.hh`, and `loadimage.hh`. Java operand/mask compatibility follows `SleighInstructionPrototype.java`.

`core/domain/decoded_instruction.cppm` is the single transient value boundary for these facts. `sleigh_runtime.cppm` and `sleigh_runtime_adapter.cppm` use aliases and populate that domain value; `core::materialize_decoded_instruction()` promotes it to the space-aware `core::Instruction` before runtime listing events. This keeps native runtime ownership private while preserving selector, source-operand, mask, flow, and p-code ordering metadata.

The original x86 SLEIGH source (relative to `GHIDRA_SOURCE_DIR`) is `Ghidra/Processors/x86/data/languages/ia.sinc`; it defines `INT3` with `CALL [intloc]` followed by `RETURN`. Ghidra exposes the instruction as `COMPUTED_CALL_TERMINATOR`, so the native adapter keeps the p-code call classification but marks that `CALLIND`/`RETURN` pair terminal with no fall-through. This prevents the analyzer body builder from following unreachable bytes after an `INT3`. The focused regression is [`SleighRuntime.DecodesInt3AsComputedCallTerminator`](tests/sleigh_runtime_tests.cppm).

### Constructor-template flow metadata and internal conditional branches

**Status: partial port, verified for ordinary `BUILD` trees.** Ghidra's
`GHIDRA_SOURCE_DIR/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/generic/ConstructorPcodeTemplate.java`
(`adjustFlowFlags`) classifies control flow from the `ConstTpl` destination type in the compiled constructor
template. In particular, a `CBRANCH` whose destination is `JUMP_NEXT` contributes `BRANCH_TO_END`, while
`JUMP_START` contributes no external flow. `ConstructorInfo.getFlowType()` maps a branch-to-end-only instruction to
`FALL_THROUGH`. The native adapter previously inspected only resolved p-code addresses, so `CMOVL`'s internal skip
to its own fall-through was misreported as an external conditional jump.

`sleigh_runtime_adapter.cppm` now walks the selected `ConstructState` tree through ordinary `BUILD` directives,
retains each conditional branch's original destination kind, and uses that metadata when mapping emitted p-code into
the public flow value. It does not alter p-code emission or instruction operands. `CROSSBUILD` and delay-slot
directives may contribute control operations from a secondary parse; those still use the legacy p-code-only fallback
and remain a compatibility risk. The focused raw-byte guard is
[`SleighRuntime.DecodesConditionalMoveAsFallThrough`](tests/sleigh_runtime_tests.cppm); the higher-level fixture in
`../analyzers/reference/tests/data/reference_found_code_bookmark.asm` confirms Ghidra reports `CMOVL` as fall-through
and that native Reference accepts a subroutine path containing it.

The source evidence is `GHIDRA_SOURCE_DIR/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/generic/ConstructorPcodeTemplate.java`,
`GHIDRA_SOURCE_DIR/Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/generic/ConstructorInfo.java`,
and the x86 `CMOV` semantics in `GHIDRA_SOURCE_DIR/Ghidra/Processors/x86/data/languages/ia.sinc`.

The implementation source remains in [`src`](src) with focused tests under [`tests`](tests). This layer owns the core contract conversion and runtime scheduling boundary; `.slaspec` compilation remains outside the current compiled-SLA scope.

The native [`DecisionNode.findPathMask`](src/slghsymbol.cppm) preserves the original Ghidra decision-path reconstruction in `Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/app/plugin/processors/sleigh/DecisionNode.java`. ReCode memoizes the resulting fixed mask/value delta per constructor and nested byte offset because the loaded decision tree is immutable and decoding is serialized by the runtime mutex. This changes only lookup cost: tree selection, bit composition, and output masks remain the same. [`tests/sleigh_runtime_tests.cppm`](tests/sleigh_runtime_tests.cppm) decodes the same immediate-opcode constructor with different immediate values and verifies both instruction and operand masks remain equal after a cache hit.

The port's native parser internals live in `sleigh_runtime::ghidra`, while the separately ported decompiler engine retains its original `ghidra` namespace. This namespace boundary preserves the source model within each subsystem and prevents duplicate linker symbols (including `AddrSpace` virtual methods) when applications combine both static libraries. The public runtime API exposes owning `recode::core` values, not these internal legacy classes.

The ReCode service adds a configuration-currentness boundary beyond the original decoding API. [`sleigh_runtime_adapter.cppm`](sleigh_runtime_adapter.cppm) fingerprints the exact compiled SLA bytes and includes that digest in the shared translator cache key; path, size, and timestamp alone cannot identify the loaded tables. It verifies that the file still has the selected content after native initialization and exposes the loaded digest through [`sleigh_runtime.cppm`](sleigh_runtime.cppm). [`sleigh_service.cppm`](sleigh_service.cppm) adds a versioned adapter semantic identity and reports the combined token through `IPCodeDecoder::configuration_fingerprint()`. This is an intentional ReCode addition, not Ghidra behavior. Focused coverage is in [`tests/decoder_configuration_tests.cppm`](tests/decoder_configuration_tests.cppm), registered by [`tests/CMakeLists.txt`](tests/CMakeLists.txt); the source module target and runtime dependencies are defined by [`CMakeLists.txt`](CMakeLists.txt), and the supported build wrapper is [`../../build.bat`](../../build.bat). The public module navigation and runtime ownership boundaries are summarized in [`README.md`](README.md).

`Decoder` also exposes a ReCode-specific [`RuntimeSharingPolicy`](sleigh_runtime.cppm). The default `shared` value keeps the existing process-wide translator and mutex contract. The `isolated` value parses the same fingerprinted SLA into a decoder-owned translator, allowing independent read-only decode workers to proceed without contending on the shared parser lock. AIF uses isolated runtimes only for shape prefetch; it still applies all analysis mutations serially. This is a performance boundary rather than a Ghidra compatibility behavior. Worker setup failure falls back to the shared serial decoder.
