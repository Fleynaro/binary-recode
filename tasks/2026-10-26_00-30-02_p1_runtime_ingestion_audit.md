# P1 Runtime Source-Manifest Ingestion Audit

## Task Statement

Continue the Program Semantic Model implementation described in [the design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). Audit the P1 concern previously attributed to missing runtime project ingestion, first checking whether runtime wiring is actually required by the design. Complete any P1 coverage gaps within the standalone service's stated scope: every currently supported executable-image loader path and relocation formula, stable Low P-code identity for RVAs outside exact byte-region inventory, and safe non-rebinding fallback when a provider has no mapping. Do not invent source identities or claim exhaustive image coverage without proof. Update the plan and run focused validation. Keep the overall PSM goal active until every plan gate passes.

## Execution Timeline

- 2026-10-26 00:30:02 UTC — Created this report before auditing runtime/project ingestion.
- 2026-10-26 00:30–00:31 UTC — Read plan scope and found section 1.3 explicitly excludes automatic runtime registration, RPC, project mutation, and persisted user-event writes. The direct PE source-manifest adapter is therefore the planned P1 boundary; runtime integration is not a missing acceptance requirement.
- 2026-10-26 00:30 UTC — Revalidated the function identity fallback test with `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryIdentityTest.CapturesMappedSourceBodyBytesAndCoverage`; both selected CTest executables passed.
- 2026-10-26 00:31 UTC — Strengthened the PE rebase test to compare every stable node reference for both mapped function entries and an RVA gap without an exact byte-region row. The loader identity target passed all six cases.
- 2026-10-26 00:31 UTC — Reconciled the P1 checklist and acceptance gate with the documented standalone scope, marked P1 complete, and verified there are no unchecked P1 checklist items.

## Implementation Details

- Confirmed the only current executable-image loader contract is `IPELoader`, implemented by the PE loader. PSM's bounded PE source-manifest and machine-data adapters are the only supported image-ingestion route to the standalone Class Recovery service.
- Updated [class_recovery_loader_identity_integration_tests.cppm](../services/class-recovery/tests/class_recovery_loader_identity_integration_tests.cppm) to compare every occurrence's stable node reference across rebases for both the PE entry and an RVA gap not represented by an exact byte-region record.
- Updated [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md): P1 now describes its actual support boundary and deliberate absolute fallback for addresses outside all supplied mappings. Future executable-image adapters need the same conformance coverage.

## Problems and Resolutions

- The prior audit treated absent runtime project wiring as an open P1 item. This conflicted with design section 1.3, which explicitly excludes runtime integration. Corrected the acceptance interpretation instead of broadening implementation into runtime.
- P1 still must not imply ASLR-stable identity without a provider coordinate. The existing unmapped test proves an identical body at a changed absolute entry gets a different function anchor and complete node reference, preventing a false rebind; the model retains explicit absolute fallback.

## Validation

- `.\build.bat class_recovery_loader_identity --test` — passed 1/1 CTest executable, all 6 GoogleTest cases, 12.74 s total (0.15 s CTest; incremental compile/link of the changed test module).
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryIdentityTest.CapturesMappedSourceBodyBytesAndCoverage` — passed 2/2 selected CTest executables, including the unmapped-fallback identity case and loader identity executable; 3.24 s total, 0.18 s CTest, Ninja reported no work.
- `git diff --check -- todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md services/class-recovery/tests/class_recovery_loader_identity_integration_tests.cppm` — passed with only Git's expected LF-to-CRLF warning for the plan file.
- Targeted trailing-whitespace scan of the plan, integration test, and this task report — no matches. P1 checklist scan — no unchecked items.
- No full suite was run; P1-specific loader and fallback paths are covered by the two focused commands.

## Performance and Process Reflection

Elapsed time was about 1 minute 59 seconds (00:30:02–00:32:01 UTC). Investigation and scope reconciliation took roughly 50 seconds; editing the all-node regression, P1 acceptance text, and report took about 45 seconds; two validations took 15.98 seconds combined; final diff/whitespace checks took about 5 seconds. The failed relocation-count assertion from the preceding task is documented in that task's report; this task had no failed command. The focused checks were sufficient for the P1 decision, so no full rebuild or suite was run. No agents, worktree conflicts, retries, or tooling setup were involved. Similar audits can avoid repeated scope confusion by checking the plan's explicit exclusions before treating an absent runtime path as a gap.

## Final Outcome

P1 is complete for the currently supported standalone service boundary: the PE path, both supported relocation formulas, RVA-gap node anchors, and safe unmapped-address fallback are covered. Runtime project integration remains intentionally outside this design's scope. The overall PSM goal remains active because later milestones and gates are still unchecked.
