# S2.5 Shared Implementation Across Distinct Tables

## Task Statement

Implement the next open S2.5 item in the Program Semantic Model plan. Add an integration fixture in which distinct table and slot identities point to a shared function implementation, then verify that analysis preserves the distinct data-structure identities while correctly recognizing the shared target code. Generate and review the paired semantic-model and Global DFG Markdown reports. Run focused and feature-level validation, update the design plan and this execution report, and commit the completed savepoint before proceeding to the next plan item.

The fixture must use analyzer inputs derived from Low P-code and binary-image facts; source sketches may explain intended behavior but must not be consumed by the analyzer. Assertions and reports must distinguish proven facts from unresolved alternatives and must not infer C++ class or vtable semantics from table shape alone. Keep the change within the separate Class Recovery service and its integration tests; do not modify runtime or unrelated services.

## Execution Timeline

- 2026-10-18 06:38 UTC: Began S2.5 after committing S2.4 as `ed33adc5e12da82a7b92fdabbf3f5a8c090bbb73`.
- 2026-10-18 06:39–06:40 UTC: Read the stress-fixture requirement and added two independent dispatcher graphs, separate object/table/slot relocations, a shared Low-P-code update body, and assertions for callsite-specific provenance and shared implementation identity. Added the S2.5 progress note to the design plan.
- 2026-10-18 06:41–06:43 UTC: Ran the focused snapshot rewrite, build, integration case, and Mermaid validation. Reviewed both reports and corrected the design-plan link to the generated `global_dfg/control_flow` category.
- 2026-10-18 06:44–06:46 UTC: Ran the full Class Recovery VERIFY suite; both the test executable and complete report Mermaid validation passed. Completed report review, final diff checks, and the S2.5 design-plan completion note.

## Implementation Details

Added `MultipleTablesMayShareOneImplementation` to the existing virtual-family integration module. Its two generic callsites load different object table pointers and distinct physical `+0x08` table slots, each relocated to one shared update function. The test also checks the separate destroy/self slot targets, independent image-read routes, per-call residual uncertainty, one common function manifest, must code-pointer evidence at both call targets, and the absence of nominal SameType/subobject promotion between the table-pointer views. The semantic-model and raw Global DFG reports were generated and manually reviewed; the Global DFG snapshot is categorized under `control_flow` because the fixture contains CALLIND operations.

## Problems and Resolutions

Raw value-flow traversal stops at the image-backed LOAD boundary, while semantic dispatch follows each read-only relocation. The two generated reports correctly preserve this distinction. The first design-plan edit pointed the raw report link at `memory`; manual inspection found that the report generator categorizes this CALLIND fixture under `control_flow`, and the link is corrected.

## Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryVirtualFamilyIntegration.MultipleTablesMayShareOneImplementation --snapshot-mode=rewrite` — passed. CTest ran the filtered Class Recovery executable and Mermaid validator (15.30 seconds total); build/configure work made the wrapper command approximately 129 seconds.
- `.\build.bat class_recovery --test --snapshot-mode=verify` — passed. The full Class Recovery test executable took 12.30 seconds and complete Mermaid validation took 36.83 seconds (49.72 seconds CTest total); the wrapper, including CMake regeneration and incremental compilation, took approximately 112 seconds.
- Manual report review — passed: each callsite has two exact image reads (its own object pointer and table `+0x08` slot); the two absolute slot addresses resolve to one code entry and function manifest; residual unknown alternatives remain visible; the semantic oracle explicitly prohibits inferring nominal type equality or a compiler C++ vtable. The paired reports have no Mermaid parse errors.
- `git diff --check` — source and plan whitespace checks passed. The staged check reports one extra blank line at EOF in the generated raw Global DFG snapshot; the snapshot is retained byte-for-byte because it is produced by the report generator and has passed full snapshot verification.

## Performance and Process Reflection

Elapsed time through final verification is approximately 8 minutes 35 seconds from the 06:38:16 UTC start. Two Class Recovery build/test wrapper commands ran: one focused REWRITE and one full VERIFY; both passed, and there were no failed commands or retries. The focused wrapper took approximately 129 seconds (15.30 seconds in CTest), and the full wrapper took approximately 112 seconds (49.72 seconds in CTest). About four minutes were spent waiting for CMake regeneration, module compilation, tests, and Mermaid parsing; the remaining approximately four and a half minutes covered fixture design, implementation, report review, and documentation. Snapshot-mode switching caused a second CMake regeneration and partial module rebuild; a shared build mode across report generation and verification would make a similar task faster.

## Final Outcome

S2.5 is implemented and validated. The paired categorized snapshots demonstrate two separate table/slot identities resolving to one shared implementation while preserving distinct callsite provenance and open uncertainty. Full Class Recovery and Mermaid validation pass. The savepoint is ready to commit; S2.6 is the next required item.
