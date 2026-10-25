# Ghidra Port Evidence

- Original analyzer family: [`Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java`](../../../../Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationAnalyzer.java).
- Original x86 script: [`Ghidra/Features/Base/ghidra_scripts/PropagateX86ConstantReferences.java`](../../../../Ghidra/Features/Base/ghidra_scripts/PropagateX86ConstantReferences.java).
- Native source: [`src/x86_constant_reference.cppm`](src/x86_constant_reference.cppm).
- Native tests: [`tests/x86_constant_reference_tests.cppm`](tests/x86_constant_reference_tests.cppm).

The port preserves x86-only eligibility, LEA recognition, propagated-register preference for register-relative
operands, direct absolute LEA targets, the `> 0x1000` pointer filter, VA/RVA mapping through the existing PE loader,
DATA reference kind, operand index, and duplicate suppression in `AnalysisContext::add_reference`.

An absolute address rendered as the complete LEA memory operand is treated as the instruction's encoded target and
cannot be replaced by an older stable register fact. A branch-join fixture showed that such a fact can originate on a
different incoming path; Ghidra still evaluates the later absolute LEA against its own destination, while the old native
fallback redirected it. Register-relative expressions such as `[RAX + 0x10]` retain fact-based resolution.
The analyzer span records `recode.analyzer.absolute_lea_operands` as an aggregate count for this path.

The native implementation maintains stable register facts incrementally as analyzer events append them. It refreshes all known LEAs when a newly appended stable register fact can change the prior global reverse-append lookup result, and checks only newly added LEAs when no such fact changed. `RefreshesLeaAfterAppendingStableFact` protects this incremental path; `ParameterInteriorReferenceProducesAlignedString` verifies the branch-join case against Ghidra, including that a later absolute R8 LEA remains attached to its encoded target.

The Java script also performs symbolic switch-table recovery, speculative branch exploration,
address-table creation, labels, and mnemonic references. The native public model has no equivalent
address-table repair or namespace API; those behaviors are intentionally not guessed or represented
as ordinary data references.
