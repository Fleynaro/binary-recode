# PSM Next Proof Storage Gate

## Task Statement

Continue the Program Semantic Model implementation in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md` by auditing the remaining authoritative fact and proof storage after context descriptor paging. Select and complete one bounded page-storage increment only where row and payload lifetimes can remain correct. Add focused regression coverage, update module documentation and the design plan, run the narrowest relevant validation, and leave the full PSM goal active until every plan requirement is complete.

## Execution Timeline

- 2026-10-24 12:19:41 UTC: Created this report before auditing remaining spill candidates.
- 2026-10-24 12:22 UTC (approx.): Selected `SemanticMachineDataReadFactTable` descriptor rows. Its views return string spans into a separate text segment, so only fixed descriptors can be paged safely without changing the existing view lifetime.
- 2026-10-24 12:24 UTC (approx.): Added checked descriptor reads, optional page backing, shared-file/cache integration, final span/log telemetry, default-paging and opt-out assertions, and synchronized documentation/plan notes.
- 2026-10-24 12:25 UTC: The first focused build failed in the Core contract because `SemanticRowTable::read()` returns `expected<Row, Error>`; the new view had not unwrapped it.
- 2026-10-24 12:28 UTC: Added a checked `read_row()` helper with bounds and provider diagnostics. The focused build/test wrapper and direct test rerun passed.
- 2026-10-24 12:41:35 UTC: The follow-up incremental build session handle was no longer available when polled. No Ninja, compiler, CTest, or test process remained. The newly built executable passed both selected tests directly, and a synchronous `build.bat` rerun confirmed Ninja had no work and CTest passed. The final scoped diff check also passed.

## Implementation Details

- The remaining spill audit found `SemanticMachineDataReadFactTable`: a canonical static-image `LOAD` fact records its operation occurrence, address, width, mapped permissions, relocation resolution, and digest identity. Its fixed row contains offsets into an address-space/digest text arena. Returning a view into the page cache would create an unsafe lifetime, so the implementation pages only fixed descriptors and keeps the compact text arena in stable primary-mapped storage.
- `SemanticMachineDataReadFactTable::view()` and `load_occurrence_at()` now route through a checked value-copy helper. Provider read failures produce a diagnostic exception and no evictable reference escapes the row API.
- Added the default-enabled `page_back_machine_data_read_rows` option to the shared temporary fact-page file, cache admission validation, cancellation-aware copy, paged view binding, cross-provider reclamation policy, and aggregate span/lifecycle telemetry. Opting out keeps both machine-read segments in the primary mapping.
- The spill regression verifies paged rows, primary-mapped text, owning view/iterator parity, and page-byte telemetry. The escape-only backing test exercises the per-family opt-out. Module documentation and [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) now describe this as descriptor-only paging.

## Problems and Resolutions

- The first focused build failed after 8 seconds because `SemanticRowTable::read()` returns `std::expected<Row, Error>`, not `Row`. The implementation now checks the expected value and throws a bounded diagnostic on provider failure, matching other paged semantic-table accessors. The immediate rebuild passed.
- An initial documentation patch did not match the long, wrapped contract paragraph; the text was updated with a narrow replacement and the affected files passed the whitespace check.
- Whole-model RSS remains outside this increment. Page-backed descriptors share the 4 MiB per-model and 64 MiB process page payload caps, while mapped text and other model segments still follow the existing mapping/OS-residency policy.

## Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryQueryIndexSpillTest.EscapeOnlyPageBackingIsReportedAsBoundedFactPages` — first attempt failed at Core compilation after about 8 seconds because the new page read did not unwrap `expected<Row, Error>`.
- The same `build.bat` command after the fix passed once (CTest target 19; about 152 seconds of dependency recompilation; CTest reported 1/1 target passed in 0.18 seconds).
- After adding explicit telemetry assertions for the opt-out path, a third build wrapper was launched with a 30-second command yield and continued through several live build-session polls. The session handle later became unavailable; process inspection found no remaining build/test processes. Its executable timestamp had advanced, and its selected tests passed directly, but that lost wrapper result is not treated as authoritative build success.
- `.\build\services\class-recovery\tests\class_recovery_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryQueryIndexSpillTest.EscapeOnlyPageBackingIsReportedAsBoundedFactPages` — passed 2/2 after the third wrapper's output was lost (19 ms total; 11 ms and 8 ms cases).
- A fourth execution of the same `build.bat` command then completed synchronously with no pending Ninja work and passed CTest target 19 (1/1 target, 0.07 seconds total; selected CTest executable completed in 0.04 seconds).
- Scoped `git diff --check` across the changed contract, spill implementation, tests, docs, plan, and task report — passed after the final source edits; only existing LF-to-CRLF notices appeared.
- The full Class Recovery suite and 200,000-function memory/throughput workload were not run. The selection directly covers page-backed descriptor access and option opt-out; broader P10 validation remains open.

## Performance and Process Reflection

This increment spanned about 21 minutes 54 seconds wall-clock from 12:19:41 to 12:41:35 UTC. Estimated active investigation and implementation took about 7 minutes; compilation/test waiting took about 4 minutes across the failed 8-second build, the successful 152-second build, and the later incremental rebuild; roughly 10 minutes elapsed while the interrupted session result was unavailable. The focused wrapper ran four times: one fast compile failure, one successful rebuild, one rebuild whose handle/result was lost, and one final synchronous no-op build with passing CTest. The two filtered GoogleTests also ran directly twice, once in 22 ms and once in 19 ms. `git diff --check` ran three times and passed. No full suite or baseline benchmark was repeated; those belong to the whole-model P10 gate. No worktree/agent conflicts or setup failures occurred. The failed compile was a code mistake, not a toolchain failure. For similar migrations, check the checked-read result contract before editing and prefer one synchronous bounded build command; recover a missing session result with process inspection, a direct focused run, and a synchronous wrapper rerun.

## Final Outcome

Fixed machine-image read descriptors now use the bounded shared fact-page cache by default, with a tested primary-mapping opt-out. Their digest/address text remains stable in the primary mapping, and focused tests pass for row access, telemetry, and opt-out. This does not finish P10 or the active PSM objective: other proof/fact payloads, full mapping working-set accounting, source-body eviction equivalence, and representative 200,000-function resource/throughput validation remain open.
