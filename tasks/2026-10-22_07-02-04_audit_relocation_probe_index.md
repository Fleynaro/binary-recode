# Class Recovery Relocation Probe Index Audit

## Task Statement

Continue the Class Recovery Program Semantic Model memory-residency audit after checkpoint `17cab746`. Trace the relocation-by-place lookup used for virtual-table metadata probing through its final consumer, then release it at a proven safe boundary if all lookup results have been copied into durable semantic facts. Preserve probe selection, relocation provenance, model completeness, deterministic behavior, and cancellation. Add focused semantic and OpenTelemetry lifecycle coverage, update service/test documentation and the PSM ledger, run focused and full Class Recovery VERIFY checks, commit the checkpoint, and continue the broader PSM work.

## Execution Timeline

- 2026-10-22 07:02:04 UTC - Began after confirming checkpoint `17cab746` and a clean worktree.
- 2026-10-22 07:02 UTC - Verified the address map is populated from pinned-manifest relocation records and its only reads are the call-slot and address-point lookups inside the metadata-probe loop.
- 2026-10-22 07:03 UTC - Added a post-loop release boundary with span/log counters and a scoped map-value/address-space-name estimate; the manifest vector remains the owner of relocation records.
- 2026-10-22 07:04–07:06 UTC - Focused optional-RTTI fixture rebuilt the dependent modules and passed with the unresolved decoy and both supported schemas intact.
- 2026-10-22 07:06 UTC - Updated Class Recovery docs and the PSM ledger; full VERIFY and final review remain.
- 2026-10-22 07:07 UTC - Full Class Recovery VERIFY passed 2/2; final diff review found only intended implementation, test, documentation, ledger, and report edits.

## Implementation Details

`relocations_by_place` now releases after the final call-slot/address-point lookup in the virtual-table metadata-probe loop. Its mapped relocation records remain owned by the pinned machine-data manifest. The new release span/log report indexed addresses, source relocation count, scoped map-value/address-space-name payload estimate, last consumer, and zero remaining rows; tree-node and allocator overhead are excluded. Schema-validated/unresolved metadata facts, read provenance, and snapshot rows remain model-owned.

`ClassRecoveryVirtualFamilyIntegration.ValidatesOptionalItaniumAndMsvcMetadataWhileKeepingMappedDecoyUnknown` verifies both supported ABI facts, the unresolved decoy, exact snapshot round-trip, release metrics, log parity, and release before memory-state projection. References: [service](../services/class-recovery/src/class_recovery_service.cppm), [test](../services/class-recovery/tests/class_recovery_virtual_family_integration_tests.cppm), [service README](../services/class-recovery/README.md), [test inventory](../services/class-recovery/tests/README.md), and [PSM ledger](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

No issue has been encountered yet.

## Validation

- Focused: `./build.bat class_recovery --test --gtest_filter=ClassRecoveryVirtualFamilyIntegration.ValidatesOptionalItaniumAndMsvcMetadataWhileKeepingMappedDecoyUnknown` — passed; CTest reported `class_recovery_tests` and `class_recovery_mermaid_validation` 2/2. The selected test took 0.11 seconds and Mermaid validation 20.50 seconds; wrapper wall time was about 2 minutes 22 seconds, dominated by dependent module/test compilation.
- Full: `./build.bat class_recovery --test` — passed; `class_recovery_tests` and `class_recovery_mermaid_validation` 2/2, total CTest time 34.64 seconds (incremental build had no compilation work).
- `git diff --check` passed; the report will also be included in the staged-diff whitespace check before commit.

## Performance and Process Reflection

Task start time is 2026-10-22 07:02:04 UTC. At 07:07 UTC elapsed wall time is about 5 minutes 45 seconds. Investigation, implementation, and docs took about 2 minutes; the focused build/test took about 2 minutes 22 seconds, mostly dependent module compilation; full VERIFY took about 35 seconds. There were no code failures, retries, worktree conflicts, agents, or duplicate edits. The focused command paid the large module rebuild once, then the full check reused those objects.

## Final Outcome

The relocation metadata-probe index release and focused regression are implemented. Focused and full Class Recovery VERIFY passed, and the final diff contains only intended files; the checkpoint is ready to commit.
