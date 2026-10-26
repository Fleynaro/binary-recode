# PSM P1: Loader Image Facts into Global DFG

## Task Statement

Continue the complete Program Semantic Model and class-recovery objective in [the design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) and [the required stress fixture plan](../todo/class-recovery/RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md). Preserve its full scope: Global DFG contracts and solver extensions, a standalone observable PSM service, automatic whole-program analysis, durable compact provenance-backed indexing, and every required unit, integration, persistence, report, and stress test. Do not close the overall goal until all gates are verified.

This increment continues P1 after adding a production PE source-manifest adapter. Close the next loader boundary by providing an evidence-backed path for immutable loader memory bytes and relocation facts to become Global DFG machine-data facts consumed by PSM. Preserve exact mapped ranges, permissions, byte order, relocation formulas/targets, and conservative unknown behavior. Avoid unbounded image-byte copies and document memory/work growth. Add real-loader integration coverage proving the resulting machine-data manifest and PSM source identities behave correctly across supported relocation/base cases. Keep runtime RPC/project wiring outside this increment.

## Execution Timeline

- 2026-10-25 23:53:15 UTC — Began auditing `PeImage`, PE relocation DTOs, and the existing Global DFG machine-data publication/query contract after the previous P1 adapter work.
- 2026-10-25 23:55 UTC — Confirmed `PeImage` is immutable and supports checked reads, while Global DFG currently owns region byte vectors. PE relocation DTOs report exact place/width/type/addend but not a decoded target; PE mapping is at preferred base and does not apply relocations.
- 2026-10-26 00:00 UTC — Chose a bounded materialization adapter rather than adding a provider-backed storage redesign in this increment: default/hard retained-byte cap 256 MiB, provider reads capped at 64 KiB, exact range/permission cross-checks, address remapping, supported HIGHLOW/DIR64 target decoding, and conservative suffix quarantine for unknown-width relocation extents.
- 2026-10-26 00:02 UTC — Review found that Global DFG machine-data reads did not carry the PE readable permission. Added it to the public records, digest identity, query result, and snapshot codec; old snapshots default to the former readable behavior.
- 2026-10-26 00:07 UTC — Verified HIGHLOW/DIR64 use loader-style modular `stored_value + source_image_base_delta` arithmetic. Added/confirmed a total cross-module region cap of 262,144 in addition to 65,536 per module and 1,000,000 relocations overall.
- 2026-10-26 00:12 UTC — Focused Global DFG machine-data, snapshot compatibility, and PE loader identity builds/tests passed. The overall PSM goal remains active.

## Implementation Details

- Added `build_pe_machine_data_snapshot` to [semantic_source_manifest.cppm](../services/class-recovery/src/semantic_source_manifest.cppm). It verifies loader and provider memory-region ranges/permissions agree, validates module mapping identity/architecture, remaps exact bytes and relocation places to each requested load base, and materializes provider data using bounded chunk reads.
- HIGHLOW and DIR64 targets are decoded from the unrelocated source bytes, then the source image's base delta is added with unsigned modular arithmetic at the fixup width. This matches the PE loader even when a stored pointer targets outside the source image. HIGH, LOW, HIGHADJ, and other unsupported value formulas retain known width with `kind=unknown`.
- Unknown-width relocation entries withhold the rest of their containing mapped region. This deliberately produces missing mapped coverage instead of exposing relocation placeholder bytes as exact constants. The result reports partial coverage and omitted byte/relocation counts.
- Default and hard total byte cap is 256 MiB; each read is at most 64 KiB. This bounds adapter-created bytes but does not make the current Global DFG storage provider-backed. A caller should move the returned region and relocation vectors into `replace_machine_data`; replacing an existing image can transiently retain the previous and next snapshots together.
- Loader readability is now preserved independently of whether bytes are present. Global DFG keeps unreadable bytes as loader provenance but marks a read incomplete when it overlaps a non-readable region; read, write, execute, and byte-order metadata participate in the inventory identity.
- Input limits are 4,096 modules, 65,536 memory regions per module, 262,144 regions across the call, and 1,000,000 relocations across the call. This prevents metadata-only inventories from bypassing the byte budget.
- Extended [class_recovery_loader_identity_integration_tests.cppm](../services/class-recovery/tests/class_recovery_loader_identity_integration_tests.cppm) to publish real PE loader facts to Global DFG and verify exact reads, relocation-normalized region identity across a base change, and rebased absolute target facts. Added a synthetic unknown-width loader fact test that verifies the quarantined address reads as unmapped/partial and that an over-budget request fails before publication.
- Updated [services/class-recovery/src/README.md](../services/class-recovery/src/README.md) to document the new machine-data path, guarantees, and limits.

## Problems and Resolutions

- Confirmed existing PE loader behavior: `PeImage` supplies immutable checked reads and mapped region descriptors; `PeLoadResult.relocations` identifies relocation places and exact width when supported. The parser does not apply rebasing, so the adapter keeps the original placeholder bytes and publishes the loader-applied relocation expression separately.
- The first relocation interpretation considered mapping only in-image target values. Review against PE base-relocation semantics showed that HIGHLOW/DIR64 always add the containing image's delta, including external addresses; the implementation and integration assertion now use modular addition at the relocation width.
- A Global DFG machine-data read previously treated mapped coverage as sufficient even when PE permissions forbid reads. Added explicit readability to the contract and made completeness require both mapped coverage and read permission. Snapshot decoding remains backward compatible by treating the newly optional field as readable in legacy records.
- Design limitation retained explicitly: machine-data bytes are still owned by Global DFG vectors, so the adapter caps its own retained copy at 256 MiB rather than claiming unbounded-image scalability. A provider-backed or file-backed Global DFG inventory remains follow-up work for images/inventories beyond this cap.

## Validation

- `git diff --check -- core/contracts/global_dfg.cppm core/contracts/class_recovery.cppm services/global_dfg/src/global_dfg_service.cppm services/global_dfg/src/global_dfg_snapshot_codec.cppm services/global_dfg/tests/global_dfg_tests.cppm services/global_dfg/README.md services/class-recovery/src/README.md` — passed; Git emitted only the repository's LF-to-CRLF normalization warning for the heavily edited `core/contracts/class_recovery.cppm`. A separate trailing-whitespace scan of the new source, integration test, and task report found none.
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgMachineData.*` — passed; the filter matches two GoogleTest cases in one CTest executable. Wall time was approximately 88.4 seconds. The shared Global DFG contract change caused a 53-step dependent rebuild even though execution was filtered.
- `.\build.bat global_dfg --test --gtest_filter=GlobalDfgPersistence.AtomicAccessMetadataRoundTripsAndLegacySnapshotsDefaultIt` — passed; one GoogleTest case in one CTest executable, no rebuild, approximately 2.1 seconds.
- `.\build.bat class_recovery_loader_identity --test` — passed; all five cases in one CTest executable, approximately 101.3 seconds including the dependent module rebuild.
- Earlier during this increment, `.\build.bat class_recovery_loader_identity --test` had three failed compile attempts and one intermediate pass before the final pass: missing imported type aliases (8.49 s), wrong diagnostic enum / unsupported `Bytes` iteration (3.05 s), indexing the `Bytes` wrapper instead of its values (6.73 s), then corrected target passed in 12.03 s. The failures were code errors and were fixed. No full project build/test suite was run because public-contract fanout made the focused targets expensive already.

## Performance and Process Reflection

- Task start: 2026-10-25 23:53:15 UTC; final update: 2026-10-26 00:13 UTC; elapsed wall time approximately 20 minutes 10 seconds. Estimated allocation: about 6 minutes for API/loader investigation, 7 minutes for implementation and compile fixes, 3 minutes 42 seconds across all five build/test invocations, and about 3 minutes for documentation and review. These are phase estimates; code review and report updates overlapped with build completion.
- The adapter retains at most 256 MiB of mapped bytes and at most 64 KiB of explicit read scratch per in-flight provider read. When replacing an existing Global DFG image, the old generation may remain resident while the new bounded snapshot is staged, so adapter-attributable peak retained bytes may approach 512 MiB plus region/relocation metadata and provider-owned PE storage. No large-image RSS benchmark has been run; the fixture test only validates correctness and limit enforcement.
- The adapter caps input inventories at 4,096 modules, 65,536 regions per module, 262,144 total regions, and 1,000,000 relocations. The large Global DFG target rebuilt for about 88 seconds because public contract changes invalidate downstream C++ modules; this was one broad rebuild, not repeated after small edits. A provider-backed storage design and large-image RSS benchmark remain outside this increment.
- No parallel agents or cross-worktree conflicts occurred. The full repository test suite was intentionally skipped; the three focused suites cover the changed Global DFG contract, persistence compatibility, and loader-to-PSM integration.

## Final Outcome

- This P1 loader-to-Global-DFG bridge increment is implemented and its focused tests pass. It does not automatically wire project/runtime loading into Global DFG, remove the 256 MiB materialization cap, or complete the full PSM design. Those larger P1 and service-goal requirements remain active.
