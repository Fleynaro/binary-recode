# Class Recovery Metadata Deduplication Staging Audit

## Task Statement

Continue the Class Recovery Program Semantic Model memory-residency audit after checkpoint `3a0b7360`. Audit the temporary `metadata_rows_by_identity` lookup used by optional virtual-table metadata probing. Trace the producer, all reads, and the point where deduplicated facts become model-owned; if the map has no consumer after probing, release it at that boundary. Preserve metadata identity, conflict detection, deterministic row ordering, unresolved facts, and cancellation behavior. Add focused semantic and OpenTelemetry lifecycle coverage, update Class Recovery documentation and the PSM ledger, run focused and full Class Recovery VERIFY checks, commit the checkpoint, and continue the broader PSM work.

## Execution Timeline

- 2026-10-22 07:08:05 UTC - Began after verifying checkpoint `3a0b7360` and a clean worktree.
- 2026-10-22 07:08 UTC - Confirmed the map has one insertion/read site inside the fact-publication lambda, the lambda is called only in the metadata probe loop, and each first-insert corresponds to a durable vector append.
- 2026-10-22 07:08 UTC - Added release telemetry after the final probe, plus one-to-one map-row/fact-row assertions in the optional Itanium/MSVC/decoy fixture. Updated service docs, test inventory, and the PSM ledger.
- 2026-10-22 07:09–07:12 UTC - Focused optional-metadata validation rebuilt dependent C++ modules; the filtered semantic test and Mermaid validation passed.
- 2026-10-22 07:12–07:13 UTC - Full Class Recovery VERIFY passed both registered checks; final diff review found only the intended service, fixture, docs, ledger, and execution report.

## Implementation Details

`metadata_rows_by_identity` now releases after the optional metadata probe loop has finished duplicate suppression and conflict checks. Each first-insert already appends a durable row to `model->virtual_table_metadata`; later duplicate candidates merge CALLIND provenance into that row. The release span/log expose dedup entries, durable facts, a scoped map-value/address-space-name payload estimate, last consumer, and zero residual entries, excluding tree-node and allocator overhead. Query/explain/snapshot rows remain model-owned.

`ClassRecoveryVirtualFamilyIntegration.ValidatesOptionalItaniumAndMsvcMetadataWhileKeepingMappedDecoyUnknown` now checks the one-to-one entry/fact row count and unchanged metadata snapshot across release. See [service implementation](../services/class-recovery/src/class_recovery_service.cppm), [test](../services/class-recovery/tests/class_recovery_virtual_family_integration_tests.cppm), [service README](../services/class-recovery/README.md), [test inventory](../services/class-recovery/tests/README.md), and [PSM ledger](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

## Problems and Resolutions

No issue has been encountered yet.

## Validation

- Focused: `./build.bat class_recovery --test --gtest_filter=ClassRecoveryVirtualFamilyIntegration.ValidatesOptionalItaniumAndMsvcMetadataWhileKeepingMappedDecoyUnknown` — passed; CTest reported `class_recovery_tests` and `class_recovery_mermaid_validation` 2/2. The selected test took 0.10 seconds and Mermaid validation 23.46 seconds; wrapper wall time was about 2 minutes 54 seconds due to dependent module compilation.
- Full: `./build.bat class_recovery --test` — passed; `class_recovery_tests` and `class_recovery_mermaid_validation` 2/2, total CTest time 40.87 seconds (no compilation work on this run).
- `git diff --check` passed; the report will also be included in the staged-diff whitespace check before commit.

## Performance and Process Reflection

Task start time is 2026-10-22 07:08:05 UTC. At 07:13 UTC elapsed wall time is about 5 minutes 10 seconds. Investigation and code/docs took about 1 minute; the focused build/test took about 2 minutes 54 seconds, mostly waiting for dependent module compilation; the final full VERIFY took about 41 seconds. There were no build/test failures, retries, worktree conflicts, agents, or duplicated work. Running the focused build before the full suite let the latter reuse all compiled units.

## Final Outcome

The metadata deduplication index release is implemented. Focused and full Class Recovery VERIFY passed; the final diff contains only intended files, and the checkpoint is ready to commit.
