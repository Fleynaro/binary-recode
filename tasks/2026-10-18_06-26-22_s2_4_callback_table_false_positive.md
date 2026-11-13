# Task Execution Report: S2.4 Callback Table False Positive

## Task Statement

Continue the Program Semantic Model implementation after saving S2.3. Complete matrix case S2.4 from `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`: analyze a function-pointer table that resembles a virtual table and recover its indirect-call candidates and dataflow, while preserving uncertainty about its source-level meaning. The fixture must demonstrate that a callback table alone does not prove a compiler-generated C++ vtable, polymorphic inheritance, or a virtual destructor. Add the appropriate integration coverage and categorized paired Markdown reports, validate the expected positive and negative conclusions, and commit this step before proceeding through the remaining required matrix.

## Execution Timeline

- 2026-10-18 06:26 UTC: began S2.4 after committing S2.3 as `dcf016fc`.
- 2026-10-18 06:27–06:30 UTC: reviewed the S2.4 fixture definition, existing image-backed CALLIND helpers, semantic model's machine-data read facts, and categorized report generation. Chose a single generic dispatcher, two generic callback bodies, one opaque registry image, and a two-entry read-only function-pointer table.
- 2026-10-18 06:30–06:33 UTC: added the callback-table fixture, independent source-only sketch, typed machine oracle, positive and negative assertions, and paired reports. The first focused test passed; Mermaid validation accepted both generated diagrams.
- 2026-10-18 06:33–06:35 UTC: reviewed the reports and clarified an important boundary: raw value-flow traversal stops at a memory LOAD because image bytes are not local DFG memory state; the semantic static-dispatch query independently follows the same load through image bytes and relocations. Removed a redundant zero-edge flow selection and made this distinction explicit in the report.
- 2026-10-18 06:35–06:37 UTC: reran focused REWRITE, full Class Recovery VERIFY, then focused VERIFY after adding a final assertion that oracle-only `fx_` names never enter analyzer function identities. All validations passed.

## Implementation Details

- Added `ClassRecoveryVirtualFamilyIntegration.FunctionPointerTableDispatchDoesNotProveCxxVtable` to [class_recovery_virtual_family_integration_tests.cppm](../services/class-recovery/tests/class_recovery_virtual_family_integration_tests.cppm). Its machine inputs use generic function labels and Low P-code only. A read-only registry relocation points to a two-entry table; the dispatcher reads slot `+0x08`, and the exact relocation identifies `callback_handler_one`.
- The fixture installs both callback bodies and asserts exactly one CALLIND candidate, exact read-only image reads at the registry field and selected table slot, must code-pointer use evidence, exclusion of the unselected slot, and an open residual unknown target. It rejects SameType/subobject promotion for the callback target and asserts oracle-only source names are absent from analyzer-visible function identities.
- Added the paired categorized report snapshots: [semantic_model/S2_4FunctionPointerTableDispatchDoesNotProveCxxVtable.md](../services/class-recovery/tests/reports/semantic_model/S2_4FunctionPointerTableDispatchDoesNotProveCxxVtable.md) and [global_dfg/memory/S2_4FunctionPointerTableDispatchDoesNotProveCxxVtable.md](../services/class-recovery/tests/reports/global_dfg/memory/S2_4FunctionPointerTableDispatchDoesNotProveCxxVtable.md). The semantic report shows the exact relocation and candidate; the raw report shows the local value-flow route and explicitly documents its image-memory frontier.
- Updated [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) with S2.3 and S2.4 completion notes and links. S2.5 and later remain open.

## Problems and Resolutions

- The raw Global DFG transparent flow does not treat static image bytes as local reaching STORE values. It correctly stops at the LOAD memory-content frontier even though the Class Recovery semantic query can read the independent image manifest and relocation. Kept both results distinct and documented that boundary in the generated raw report instead of implying that the local traversal itself resolved the relocation.
- The report initially repeated the full source oracle in every function block. Split the consumer's declarations/table sketch from the two compact callback body sketches, making the generated source section easier to scan without changing analyzer inputs.
- Switching the CMake build mode between Global DFG and Class Recovery and switching snapshot mode triggered dependency regeneration and broad incremental recompilation. No source or environment failures occurred; the expensive builds completed successfully.

## Validation

- ` .\build.bat class_recovery --test --gtest_filter=ClassRecoveryVirtualFamilyIntegration.FunctionPointerTableDispatchDoesNotProveCxxVtable --snapshot-mode=rewrite` — passed. The selected integration case generated both snapshots and `class_recovery_mermaid_validation` passed. The first run included mode reconfiguration and took approximately 175 seconds.
- ` .\build.bat class_recovery --test --gtest_filter=ClassRecoveryVirtualFamilyIntegration.FunctionPointerTableDispatchDoesNotProveCxxVtable --snapshot-mode=rewrite` — passed again after tightening the report explanation and removing the redundant value-flow selection; approximately 25 seconds including incremental compilation and Mermaid validation.
- ` .\build.bat class_recovery --test --snapshot-mode=verify` — full Class Recovery test executable and report Mermaid validator passed. CTest took 28.44 seconds (11.93 seconds for the executable and 16.29 seconds for Mermaid validation); mode/snapshot reconfiguration and incremental build made the command approximately 117 seconds.
- ` .\build.bat class_recovery --test --gtest_filter=ClassRecoveryVirtualFamilyIntegration.FunctionPointerTableDispatchDoesNotProveCxxVtable --snapshot-mode=verify` — passed after the final oracle-name assertion; approximately 23 seconds including compilation and Mermaid validation.
- `git diff --check` — passed. Manual report review confirmed the exact slot address and candidate, correct report categorization, explicit raw-image frontier, and the C++ vtable/inheritance/destructor uncertainty. Mermaid validation parsed the complete report set in both focused REWRITE and VERIFY runs.

## Performance and Process Reflection

- Total elapsed time through final validation: approximately 11 minutes, from 06:26:22 to 06:37 UTC. Estimated active investigation/editing took 4–5 minutes; build/test waiting took about 5 minutes; report and diff review took about 1 minute.
- Ran four focused wrapper commands: two REWRITE runs, one full VERIFY run, and one final filtered VERIFY run. No command failed. Each focused run included the registered Mermaid validation test; the full VERIFY run was the broadest relevant check because this step added a higher-level integration case and report snapshots without changing the Global DFG implementation.
- Two commands reconfigured or regenerated the CMake/module graph after mode or snapshot-setting changes and rebuilt many module dependents (approximately 175 and 117 seconds). The intermediate filtered rebuild took approximately 25 seconds, and the final focused VERIFY took approximately 23 seconds. Reusing one build mode and snapshot mode through report iteration would avoid this setup cost.
- The raw traversal stopping at the image LOAD is a real service boundary, not a parser/report defect. Recording it alongside the semantic relocation route made the evidence split visible and avoids a misleading claim of end-to-end local-memory traversal.

## Final Outcome

- S2.4 is implemented and validated. The semantic model recovers the selected callback candidate and exact relocation provenance while preserving residual uncertainty and rejecting the fixture's false C++ class/vtable conclusions. Both categorized reports pass Mermaid parsing and snapshot verification.
- S2.3 and S2.4 are closed and documented. The next matrix item is S2.5, which must preserve distinct table/slot/function identities when multiple tables share an implementation.
