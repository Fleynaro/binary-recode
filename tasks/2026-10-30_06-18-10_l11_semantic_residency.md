# L11 Semantic-Build Residency Investigation

## Task Statement

Continue implementing the complete Program Semantic Model and class-recovery service described in `todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md`, preserving its full scope and the supplied `RECODE_CLASS_RECOVERY_STRESS_FIXTURE_PLAN.md` requirements. The immediate continuation must use current repository evidence to investigate why the 200,000-function / 10-million-operation L11 semantic build reaches its 24 GiB available-commit safety floor after graph publication. Identify a concrete memory-residency improvement in the build pipeline, implement it with focused regression coverage and observability where appropriate, and validate it. Keep L11 and the overall PSM objective open unless the full workload, semantic checks, cold source reload, and required reports actually complete.

## Execution Timeline

- 2026-10-30 06:18 UTC: Confirmed the active worktree is `C:/RE/wt/global-isolated-dfg/re`; the checkout has extensive pre-existing staged and unstaged changes. Created this report before further investigation. No resets, broad staging, or commits are planned.
- 2026-10-30 06:19-06:23 UTC (approximate): Inspected the prior L11 cancellation evidence and detached graph handoff. Found that each `FunctionWorkValue` owned an `optional<StorageLocation>`, including repeated address-space string state. Added a build-local stable address-space pool and a compact optional range view; first two compile attempts exposed helper type mismatches (12.8 s and 13.82 s).
- 2026-10-30 06:23–06:25 UTC (approximate): Normalized P-code identity helpers to use the same borrowed range view for source and projected graphs. `build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.RepresentativeDensityProjectionBudgetMatchesScaleTier --snapshot-mode=VERIFY` compiled the service and aggregate test module, then passed both registered CTest targets in 112.8 s total. This selected only the tier-budget unit test, not the 10,000-function density workload.
- 2026-10-30 06:26-06:31 UTC: Added exact row-size accounting, interned-space telemetry, explicit pool release after graph projections are consumed, and density-test assertions/performance-report rows. Updated service and test documentation.

- 2026-10-30 06:31-06:34 UTC: The first 10k density run failed only because a new assertion expected release-span outcome `ok`; existing instrumentation reports successful completion as `released`. Corrected the regression to locate the lifecycle span by name; preceding handoff and byte-equation assertions had passed.

- 2026-10-30 06:39-06:42 UTC (approximate): Current preflight measured 27.07 GiB available system commit, 9.11 GiB available physical memory, and 3.23 GiB free on C:. The first wrapper invocation silently ignored its unsupported disabled-test flag, and an initial direct filter omitted the test name prefix; `--gtest_list_tests` exposed the exact `DISABLED_...` name. Launched the actual disabled L11 GoogleTest case directly with `--gtest_also_run_disabled_tests` and the unchanged in-test 24 GiB commit guard.

- 2026-10-30 06:40-06:50 UTC (approximate): The correctly named disabled L11 case ran for 580.584 s, then safely skipped at 25,768,071,168 bytes of available commit, 1,732,608 bytes below the unchanged 24 GiB floor. DFG publication completed; semantic-model construction had not reached the remaining assertions, cold reload, or paired reports. Added diagnostics to print the cancellation stage, model-phase memory deltas, and compact-storage handoff counts on the next guarded attempt.

- 2026-10-30 06:51-07:01 UTC (approximate): Rebuilt the diagnostic test module and ran the correctly filtered L11 case for 577.030 s. It again safely skipped, now reporting stage `cancelled_during_inventory`, a 2,829,414,400-byte private-memory delta and 2,719,055,872-byte working-set delta; graph-handoff counters were not finalized because the loop had not completed; prior function projections may already have been retained. The last sample was 25,769,787,392 bytes, 16,384 bytes below the 24 GiB floor. Added partial handoff counts to distinguish compact inventory scanning from accumulated graph projections on the next retry.
- 2026-10-30 07:06-07:16 UTC: Ran the exact disabled L11 case again after adding cancellation-time handoff counters. It safely skipped after 587.253 s at 25,709,883,392 bytes available commit. The projection loop completed 87,278/200,000 functions (4,363,900 operations and values), with an estimated 2,626,708,996 bytes of detached projection payload. The value-storage compaction had removed 139,644,800 fixed bytes at this point; one address-space descriptor served all 4,363,900 ranges. Semantic-phase private and working-set deltas were 2,693,529,600 and 2,585,423,872 bytes. This is a measured partial build, not L11 completion; completeness checks, cold reload, and paired reports did not run.
- 2026-10-30 07:17-07:28 UTC: Replaced the per-operation optional owning output-storage and memory-space descriptors with sparse output rows and interned nullable memory-space pointers. The 10k density VERIFY passed (2/2 CTest entries; 49.48 s main test, about 135 s including incremental compilation), measuring 160-byte projected operation rows versus 240 bytes before this change. Added an ABI integration assertion that P-code outputs are omitted only when the matching SSA output is exact. Its first version incorrectly expected the fixture to exercise a retained output descriptor; it failed immediately because all 18 outputs were exact/elided. Corrected the assertion to encode the actual exact-elision contract; the focused ABI VERIFY then passed 2/2 CTest entries in 0.10 s (13 s command time). The rare retained-output pointer path is still not directly exercised by an available valid fixture.
- 2026-10-30 07:29-07:39 UTC (approximate): The first compile after compact nullable span wiring failed in about 12 s due to stale field/API assumptions in the working edit. Corrected the P-code/value span field wiring and explicitly imported the address-space ID type. The subsequent focused ABI VERIFY rebuilt the service and aggregate test executable and passed 2/2 CTest entries; command wall time was about 119 s, primarily the incremental C++ module rebuild. A follow-up density+ABI VERIFY used the rebuilt targets and passed 2/2 in 49.84 s. The updated performance artifact reports 136-byte operation rows and 104-byte value rows (from 288-byte source rows), 76,000,000 and 92,000,000 fewer fixed row bytes respectively across the fixture's 500,000 operations and values, plus 676,024,320 bytes of semantic-phase private growth and 625,815,552 bytes of working-set growth. Query/reload checks completed in 6 ms. These are process-specific measurements, not a whole-build memory proof.
- 2026-10-30 07:40 UTC: Synchronized the service/test README and the design plan's L11 evidence with the generated row-size measurements. `git diff --check` reported no whitespace errors; Git emitted only existing LF-to-CRLF working-copy notices for edited C++/Markdown files.
- 2026-10-30 07:41-07:46 UTC (approximate): Audited the detached P-code metadata against all class-recovery consumers and the durable identity builder. `sequence_index` and `source_operand` were copied into every projected operation but had no readers; identity uses the canonical instruction address plus `pcode_ordinal`, while the source Global DFG continues to retain the original P-code metadata. Removed these two unused projection fields. The focused density+ABI VERIFY rebuilt the service/test aggregate and passed 2/2 CTest entries (49.91 s test time; about 3 minutes including the incremental module rebuild). The generated artifact now measures a 112-byte operation row and 104-byte value row, with 88,000,000 and 92,000,000 fewer fixed row bytes across 500,000 operations and values. Model query/source reload took 5 ms. The sampled semantic-build private/working-set deltas were 691,126,272 / 634,638,336 bytes, higher than the previous run; this does not demonstrate a causal peak-memory improvement. Updated the service/test docs and design-plan evidence accordingly.

- 2026-10-30 07:48-07:58 UTC (approximate): Followed the existing projection-family accounting. Added family totals (manifest, CFG, operations, values, memory accesses, calls/local inputs, profiles/guards, strings) to cancellation spans and structured logs, exposed the partial totals in the L11 memory-guard skip diagnostic, and added a regression that cancels after one projected graph and checks all categories sum to the partial total. The successful density span is now asserted and written as a breakdown in its build-tree performance artifact. The focused VERIFY passed 2/2 CTest entries in about 163 seconds including incremental module compilation; the density case took 49.89 seconds. The artifact reports 182,378,890 estimated projection bytes; operations, values, and call/local-input facts are the largest families. Updated the class-recovery source/test READMEs and plan evidence. Targeted staged/unstaged diff checks passed with CRLF recognized by `core.whitespace=cr-at-eol`; an earlier check using `core.autocrlf=false` emitted only CRLF false positives.
- 2026-10-30 08:00-08:12 UTC (approximate): Compacted detached local entry reads to their interned storage slice after confirming Class Recovery only consumes that range for ABI-formal discovery; canonical Global DFG retains the complete operation/operand provenance. The 10k density case verifies 500,000 source rows at 64 bytes versus 24-byte projection rows and a 20,000,000-byte fixed-row reduction; the call-only relay integration case preserves implicit formal discovery. Removed an unused pool pointer from every detached graph header and corrected shared-pool telemetry names. One compile attempt failed in 11.9 s because the old direct vector assignment had not yet been removed; deleting it resolved the type mismatch. The final three-case focused VERIFY passed 2/2 CTest entries in about 198 seconds including module rebuild; density took 49.66 seconds. The latest artifact estimates 178,298,890 projection bytes and records a 34,341 ms semantic build, 651,333,632-byte private delta, 601,845,760-byte working-set delta, and 5 ms model query/source reload. The lower memory sample is machine-specific and does not prove a causal RSS reduction.
- 2026-10-30 08:12-08:17 UTC (approximate): Replaced the 64-bit pool pointer in each detached local-input storage range with a checked 32-bit index. The pool now maps exact space names to bounded IDs and resolves them only while the build-local pool is alive; local-input rows shrink to 16 bytes. The density/cancellation/call-only-relay VERIFY passed 2/2 CTest entries in about 191 seconds including aggregate module compilation; the density case took 49.54 seconds. The artifact now measures 500,000 rows at 64 / 16 bytes and 24,000,000 fixed bytes saved, with 174,298,890 tracked projection bytes. Semantic build was 34,258 ms; private/working-set deltas were 658,124,800 / 610,938,880 bytes and query/reload took 6 ms. Updated both READMEs and the design-plan evidence. This remains a row-payload improvement, not proof of whole-build RSS or L11 completion.
- 2026-10-30 08:19 UTC: Re-read the authoritative L1–L11 gate table while answering a user question; confirmed these are named release checks, not priority or implementation-stage numbers. Continued L11 residency work by finding that detached memory-access rows duplicate optional address-space and normalized-base strings despite the existing build-local storage interner. Replaced those projected fields with interned descriptors/ranges; validation is pending.
- 2026-10-30 08:19-08:20 UTC: The first focused build for the memory-access compaction failed during module compilation after 12.1 s. Two generic call sites assumed canonical `StorageLocation` member syntax, and one Global DFG query boundary needed an explicit temporary `optional<AddressSpaceId>` from the interned pointer. Added an overload-based address-space accessor that avoids materializing ranges in projected rows and converted the query boundary explicitly; the corrected build is pending.
- 2026-10-30 08:20 UTC: The next module compile failed after 14.5 s: templated static-dispatch paths also construct public `GlobalDfgLocation` and scalar values with owned optional address spaces. Added an explicit overload adapter for canonical optionals and projected pointers at those public/value boundaries; retry is pending.

- 2026-10-30 08:19-08:20 UTC: The first focused build for memory-access compaction failed during module compilation after 12.1 s because two generic call sites assumed canonical `StorageLocation` member syntax and a Global DFG query boundary needed an owned optional descriptor. Added borrowed space-resolution helpers and explicit ownership adapters at public query/value boundaries.
- 2026-10-30 08:20 UTC: The next module compile failed after 14.5 s because templated static-dispatch paths also construct public `GlobalDfgLocation` and scalar values with owned optional address spaces. Added an overload adapter for canonical optionals and projected pointers; this keeps materialization limited to those short-lived public boundaries.
- 2026-10-30 08:20-08:23 UTC (approximate): The corrected service build and `ClassRecoveryScale.OneThousandRepeatedSameShapeLoadsKeepDistinctProvenance` passed 2/2 CTest entries; command wall time was about 115 s, with the selected GoogleTest executable taking 1.46 s. The generated performance artifact measured 200-byte Global DFG rows, 128-byte detached rows, 72,000 fixed row bytes reduced for 1,000 accesses, 900 predecessor IDs in a 7,200-byte arena, and four shared address-space descriptors with a 342-byte estimated pool. Semantic model build took 1,183 ms. These are payload and process samples, not a full-build RSS proof.
- 2026-10-30 08:23-08:25 UTC (approximate): Strengthened the repeated-LOAD regression to require at least 64 bytes of row reduction per access and to capture/report the shared storage-space pool count and estimate. The focused VERIFY passed 2/2 CTest entries after an incremental 35 s command. A second focused VERIFY combining the repeated-LOAD case with `ClassRecoveryStaticDispatchIntegration.ResolvesCallindThroughLocallyStoredVptr` passed 2/2 entries in 3.3 s; no rebuild was needed. This covers the interned memory-space descriptor in both field recovery and static-dispatch query paths. Updated service/test documentation and appended the measured result to the design plan.
- 2026-10-30 08:25 UTC: One source-inspection pipeline used Unix `awk` under PowerShell and failed immediately because `awk` is unavailable; repeated the bounded lookup with PowerShell `Select-String`. The final targeted `git diff --check` passed with `core.whitespace=cr-at-eol`; only normal line-ending notices were printed.

## Implementation Details

The working projection now stores `FunctionWorkOptionalStorage` as an interned address-space pointer, 64-bit byte offset, and 32-bit width (at most 24 bytes), instead of an owning `optional<StorageLocation>` for every SSA value. A build-local `FunctionWorkStorageSpacePool` keeps name descriptors address-stable while any projection references them. It is declared before the work vector, and the explicit release stage destroys all graph projections before releasing the pool. Identity and P-code helpers consume borrowed storage views and materialize an owning range only at APIs that still require one, preserving range names, offsets, widths, and durable identity material.

The operation projection no longer reserves owning optional output-storage and memory-space objects in every row. Nonredundant output ranges are copied into a projection-owned sparse arena; memory-space names use the same stable interner as value storage. A null output pointer denotes an omitted descriptor only after the existing exact SSA-storage proof succeeds. Nullable operation/value IDs use one word with zero reserved and checked, and sparse optional adjacency spans store one pointer in empty rows while nonempty ranges refer to pre-reserved graph-owned directories. Provider `sequence_index`/`source_operand` annotations are retained by the canonical source graph but omitted from this analysis-only projection because no class-recovery consumer reads them; durable node identity uses the operation's canonical `pcode_ordinal`. In the latest 10k/500k fixture, `FunctionWorkOperation` is 112 bytes versus the 288-byte source row, a 88,000,000-byte fixed-row reduction across 500,000 operations; at 10 million operations the row-only delta would be 1.76 GB. `FunctionWorkValue` is 104 bytes versus 288 bytes, a 92,000,000-byte reduction across 500,000 values; both estimates exclude arena payloads, retained sparse descriptors, allocator overhead, and later semantic-model state. The ABI fixture verifies exact output-elision counts and runs memory accesses through the compact handoff. It does not directly exercise a valid nonredundant P-code output row.

Handoff spans and structured logs now expose stored-value count, fixed descriptor bytes avoided, per-range size delta, unique interned address spaces, and estimated pool payload. The projection estimator charges one address-space object per stored range as a conservative upper bound while the runtime pool deduplicates names. The dense 10k regression checks the exact byte equation, repeated-name interning, and a zero pool remainder after projection release; its generated performance artifact records these values. That run measured 16,000,000 fewer fixed descriptor bytes across 500,000 storage-bearing values and a 136-byte shared pool. The third L11 attempt measured 139,644,800 fewer fixed descriptor bytes across 4,363,900 storage-bearing values. A linear extrapolation of the latter is about 320 MB at 10 million ranges, which confirms this optimization is too small to close the measured residency gap by itself.

The handoff reports the tracked detached projection payload by eight storage families on successful completion and cancellation. Cancellation values include only fully projected functions, so their exact sum is a partial-residency measurement rather than an estimate for unprocessed graphs. The 10k density fixture records a successful breakdown: 68.0 MB in value rows, 60.5 MB in operation rows, and 32.0 MB in call/local-input facts, with all eight counters reconciling to the 182,378,890-byte total. These figures exclude allocator overhead, retained semantic state, and unrelated process memory.

Detached local-entry reads now use a 24-byte `FunctionWorkLocalInputRead` containing only the interned storage range. The source `GlobalDfgLocalInputRead` remains canonical and retains its operation and input ordinal. A call-only relay test exercises the ABI-formal discovery consumer, and the dense fixture confirms 500,000 exact row projections from 64 to 24 bytes, saving 20,000,000 fixed bytes. The graph projection also no longer carries an unused pointer back to the build-local storage pool; lexical ownership ensures the pool outlives all work rows and all projections are destroyed before pool release. The compact pool now serves SSA storage, P-code memory-space identities, and entry-read ranges.

The detached local-input storage range now stores an eight-byte offset, four-byte width, and checked four-byte interner index (16 bytes total). `FunctionWorkStorageSpacePool::intern_index` rejects an unrepresentable handle before insertion, and `at` checks resolution while the pool remains live. The per-range row saving is 48 bytes against the 64-byte canonical source record; the same conservative estimator charges an `AddressSpaceId` descriptor per source range separately, so its reduction is smaller than the actual fixed-row delta.

Detached memory-access projections now point at the shared interned address-space descriptor and represent their optional normalized base with the compact range view. The source Global DFG still owns its canonical descriptors; the build-local pool outlives projected memory-access consumers. The 1k repeated-LOAD regression is the focused semantic and row-size validation target for this change.

## Problems and Resolutions

The preceding L11 run completed DFG publication but its semantic build was safely canceled at the configured commit floor. This continuation starts from that measured limitation; it does not weaken the safety threshold or count the skip as a passing L11 result. The third actual L11 attempt confirms that storage-name interning saves about 5.3% of the estimated detached projection payload at the cancellation point. Only this attempt captured the exact progress count: 87,278 functions. The earlier attempts also stopped safely but did not report partial counts. No full-model or cold-reload result is available.

The first implementation compile failed twice because helper APIs previously returned pointers into owning `StorageLocation` optionals; the compact wrapper cannot provide an address to a temporary. The helpers now return the compact borrowed view by value, and affected identity/fingerprint call sites read its stable interned descriptor directly. The first exact 10k run also exposed an incorrect expected pool-release outcome (`ok` instead of the established `released`); that assertion was corrected and the test passed. The new ABI assertion initially assumed that at least one output descriptor would remain nonredundant, but the fixture reported 18 source output rows and 18 exact SSA-backed elisions. The assertion now checks that exact relation instead. As a result, the sparse nonredundant-output allocation path lacks direct fixture coverage; its lifetime is protected structurally by exact reserve-before-pointer-binding and the projection's nonmovable owner, but that is not a substitute for a runtime test.

Cancellation diagnostics previously exposed only a total projection estimate, which did not identify the next high-value residency target. The service already accumulated family byte totals on the successful handoff path but omitted them on cancellation. The cancellation span/log now publish those totals; the focused regression confirms their sum matches the reported partial total. This instrumentation narrows future optimization work but does not reduce the L11 peak by itself.

The first build after changing the detached local-input row type failed because a stale `projection->local_input_reads = source.local_input_reads` assignment still attempted to copy incompatible vector types. The function already had an explicit compact conversion loop; removing the obsolete assignment fixed the compile error. The final build also caught and validated the updated generalized interner metric names in both cancellation and success spans.

The 32-bit-handle refinement introduced no failed build or test. The final focused build validates both the interner API and the local-entry ABI discovery path. It does not force the interner's billions-of-entries overflow boundary; that boundary is guarded in code, while ordinary stress coverage verifies stable handle resolution across 500,000 rows sharing the same address-space descriptor.

The memory-access compaction had two compile failures before the successful build. First, template call sites used `.space.name()` against the projected range's interned pointer; the common accessor now resolves canonical optionals and projected ranges without copying. Second, static-dispatch query and scalar result objects require owned `optional<AddressSpaceId>` values; an explicit adapter now materializes those only at those API/value boundaries. The successful repeated-LOAD and locally stored-vptr tests cover both the projected memory-field path and static-dispatch use. A bounded inspection command also failed because PowerShell did not provide Unix `awk`; the same inspection succeeded with `Select-String`.

## Validation

`$env:RECODE_DISABLE_TELEMETRY='1'; .\build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.RepresentativeDensityProjectionBudgetMatchesScaleTier --snapshot-mode=VERIFY` completed successfully: the changed service and test module compiled, and CTest reported 2/2 targets passed in 0.10 s (112.8 s command wall time including incremental rebuild). Two preceding compile attempts failed before test execution (12.8 s and 13.82 s). The exact 10k density VERIFY first failed after 48.82 s on a pool-release outcome assertion; the corrected run passed in 48.95 s (about 81 s command time including rebuild). After sparse P-code descriptor compaction, the same exact 10k VERIFY passed 2/2 CTest targets; the main case took 49.48 s and the command about 135 s including the rebuild. Its performance artifact then recorded 160-byte compact operation rows. The ABI integration test was run once with an incorrect retained-output expectation and failed in 0.08 s; after correcting it to assert exact SSA-backed elision for all 18 outputs, the focused VERIFY passed 2/2 targets in 0.10 s (13 s command time). The latest compact-span build initially failed after about 12 s from stale field/API wiring; after correction, `$env:RECODE_DISABLE_TELEMETRY='1'; .\build.bat class_recovery --test --gtest_filter=ClassRecoveryAbiIntegration.PartialEaxWritesAndTruncatedAddressesRemainQualified --snapshot-mode=VERIFY` rebuilt the service and test aggregate (about 119 s) and passed 2/2 entries. Then `$env:RECODE_DISABLE_TELEMETRY='1'; .\build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity:ClassRecoveryAbiIntegration.PartialEaxWritesAndTruncatedAddressesRemainQualified --snapshot-mode=VERIFY` passed 2/2 entries in 49.84 s; that intermediate artifact recorded 136-byte operation and 104-byte value rows. After removing the unused projected P-code annotations, the same combined command was run again, rebuilding the service and test aggregate (about 163 s) and passing 2/2 entries in 49.91 s. The final artifact records 112-byte operation and 104-byte value rows, 88,000,000 and 92,000,000 fewer fixed row bytes, and 5 ms for model query/source reload. `git diff --check` reported no whitespace errors. One wrapper attempt silently ignored the disabled-test flag, and a direct filter without the `DISABLED_` prefix ran zero tests; neither counts as validation. Three correct direct L11 runs executed the one opt-in GoogleTest case and safely skipped at the unchanged commit guard: 580.584 s / 25,768,071,168 bytes available commit; 577.030 s / 25,769,787,392 bytes; and 587.253 s / 25,709,883,392 bytes. The final attempt reported 87,278 functions, 4,363,900 operations and values, 2,626,708,996 estimated projection bytes, 139,644,800 fixed bytes saved by value-storage interning, and 2,693,529,600 bytes of semantic-phase private growth. L11 did not reach model completeness, cold source reload, or paired reports.

The final diagnostic update ran once with the exact cancellation and density filters. The generated artifact reports 7,920,000 manifest bytes, 3,920,000 CFG bytes, 60,500,000 operation bytes, 68,000,000 value bytes, 0 memory-access bytes, 32,000,000 call/local-input bytes, 720,000 profile/guard bytes, and 9,318,890 copied-string bytes, totaling 182,378,890. The semantic build took 34,636 ms; its private/working-set deltas were 689,602,560 / 646,062,080 bytes, and model query plus exact source reload took 5 ms. The command passed 2/2 CTest entries. A full suite and the 200k workload were not rerun.

After local-input compaction and metric renaming, the final command `$env:RECODE_DISABLE_TELEMETRY='1'; .\build.bat class_recovery --test --gtest_filter=ClassRecoveryMutationTest.GraphHandoffCancellationReportsProjectionFamilyBytes:ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity:ClassRecoveryRegularTypeGraph.DiscoversImplicitAbiFormalForCallOnlyRelay --snapshot-mode=VERIFY` passed 2/2 CTest entries. Its aggregate GoogleTest executable selected the cancellation-family, 10k density, and call-only relay cases; the loader-identity companion target passed. The density artifact measured 178,298,890 estimated bytes: 7,840,000 manifest, 3,920,000 CFG, 60,500,000 operations, 68,000,000 values, 0 memory-access, 28,000,000 call/local-input, 720,000 profile/guard, and 9,318,890 string bytes. It reported 500,000 local-input rows at 64 / 24 bytes and 20,000,000 fixed bytes saved; model build took 34,341 ms, query/reload 5 ms, private delta 651,333,632, and working-set delta 601,845,760 bytes. These are tracked payload and machine-specific process samples. The initial stale-assignment compile failed in 11.9 seconds and was corrected. Targeted `git diff --check` with `core.whitespace=cr-at-eol` passed with only normal line-ending notices. The full suite and guarded 200k L11 run remain unverified in this continuation.

The latest rebuild reran the same focused VERIFY after replacing per-row local-input pointers with interner indices. It passed 2/2 CTest entries. The generated density artifact now reports 174,298,890 tracked bytes, including a 24,000,000-byte call/local-input family; 500,000 local-input rows shrink from 64 to 16 bytes and the fixed-row equation reports 24,000,000 bytes saved. Semantic build took 34,258 ms; query/reload took 6 ms; private/working-set deltas were 658,124,800 / 610,938,880 bytes. Targeted `git diff --check` passed with `core.whitespace=cr-at-eol`, emitting only line-ending notices. The 200k L11 gate and full suite remain unverified.

After compacting memory-access descriptors, `$env:RECODE_DISABLE_TELEMETRY='1'; .\build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.OneThousandRepeatedSameShapeLoadsKeepDistinctProvenance --snapshot-mode=VERIFY` compiled the service and test aggregate and passed 2/2 CTest entries; the command took about 115 s and the selected test took 1.46 s. The build-tree performance report measured 200-byte source rows / 128-byte projected rows, 72,000 fixed row bytes reduced, 900 ordered predecessor IDs in a 7,200-byte arena, four interned spaces, a 342-byte pool estimate, and a 1,183 ms semantic build. After adding explicit row-savings and pool-metric assertions, the same VERIFY passed 2/2 entries in about 35 s. `$env:RECODE_DISABLE_TELEMETRY='1'; .\build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.OneThousandRepeatedSameShapeLoadsKeepDistinctProvenance:ClassRecoveryStaticDispatchIntegration.ResolvesCallindThroughLocallyStoredVptr --snapshot-mode=VERIFY` then passed 2/2 entries in 3.3 s without rebuilding. The first two compile attempts failed after 12.1 s and 14.5 s respectively and were resolved as described above. Targeted `git diff --check` with `core.whitespace=cr-at-eol` passed, with only LF-to-CRLF notices. Full-suite and 200k L11 completion remain unverified.

## Performance and Process Reflection

At the 07:46 UTC checkpoint, elapsed wall time from report start was about 88 minutes. Recorded command execution/wait time is about 43 minutes, including the three L11 runs (29.1 minutes total), focused rebuilds, and density/ABI validation. The remaining roughly 45 minutes are estimated from the session timeline as investigation, source edits, report updates, and short inspection commands; no per-edit timer was available. The slow L11 command was intentionally run three times, with the third providing partial handoff counts; subsequent fixed-row compaction lowers the 10-million-operation row estimate materially, but does not prove a successful full run under the existing machine commit limit, so no fourth L11 retry was started. Focused VERIFY commands were used because the edits affect detached graph projection and its ABI/density regressions; the full suite was not run. Two ABI assertion/compile failures occurred on incorrect assumptions or incomplete type wiring and were corrected; both final focused checks pass. The wrapper/no-match attempts took under 2 s and did not execute the target case. Long L11 cases ran serially with bounded 30-second waits; no agents, competing processes, rebases, or duplicate changes were used. L11 remains resource-guarded and incomplete.

At the 08:17 UTC checkpoint, elapsed time from report creation was about 119 minutes. The latest focused build/test command took about 191 seconds, including module compilation and the 49.54-second density case; two preceding equivalent runs took about 198 seconds each. The new compact projection removes 48 fixed bytes per local entry-read row and eight bytes from each graph header. The aggregate estimator dropped 4 MB at the 10k sample because it conservatively charges one address-space descriptor per source range; the row-only 10-million-read delta is 480 MB. Machine memory deltas fluctuated and are not treated as causal proof. Targeted VERIFY was chosen to cover the projection, cancellation telemetry, and formal-discovery behavior; the full suite and 200k workload were not rerun. One 11.9-second compile failure from the stale assignment was fixed. The earlier CRLF false-positive check is documented above; the final targeted check with `core.whitespace=cr-at-eol` passed. L11 remains incomplete.

At the 08:27 UTC checkpoint, elapsed wall time from report creation was about 129 minutes. This continuation's two compile failures took 12.1 s and 14.5 s; the successful service rebuild plus repeated-LOAD validation took about 115 s; the assertion-only rebuild plus VERIFY took about 35 s; and the no-rebuild repeated-LOAD/static-dispatch VERIFY took 3.3 s. Each selected test run used the focused CTest targets (2/2 passed), because the edit changes detached memory-access storage and its static-dispatch/query adapters; a full suite and a 200k run were intentionally not repeated after this narrow representation change. The targeted improvement reduces fixed projected rows by 64 bytes relative to the prior compact representation, while the machine-specific semantic memory counters varied and are not a causal RSS claim. Investigation time included source inspection and documentation; one sub-second inspection attempt lost time to using unavailable Unix `awk` from PowerShell and was immediately replaced with `Select-String`. No worktree/agent conflicts, staging, commits, or duplicated edits occurred. A future L11 iteration should first add memory accesses to the representative-density workload so its family-byte estimate represents access-heavy programs instead of the current zero-access fixture.

## Final Outcome

Compact SSA storage descriptors, sparse P-code output descriptors, interned P-code memory-space names, one-word nullable IDs, sparse empty adjacency spans, omission of unused provider metadata in the detached projection, cancellation-time telemetry, and focused ABI/density regressions are implemented and validated. The latest density artifact reports 112-byte operation rows and 104-byte value rows; these reduce fixed row payload versus the 288-byte source rows by 88 MB and 92 MB respectively across the 500k-operation/value fixture. The sampled semantic-build memory delta rose compared with the immediately preceding run, so the row-payload improvement is not presented as a measured whole-build RSS improvement. L11 remains open: the third full-size attempt safely reached the 24 GiB system-commit floor after handing off 87,278 functions; all attempts stopped before model completeness, cold source reload, and paired report checks. The overall PSM objective remains active. Further work must reduce build-wide graph-projection residency materially or run the release fixture on a machine with verified additional commit headroom; the safety guard must remain unchanged.

The latest successful 10k density artifact adds a reconciled eight-family breakdown. Values (68,000,000 bytes), operations (60,500,000), and call/local-input facts (32,000,000) dominate tracked projection payload. The cancellation regression and skip diagnostics now preserve the same view on a guarded L11 attempt. L11 and the overall PSM objective remain active.

The newest density artifact records 178,298,890 tracked bytes and a 20 MB fixed-row reduction from compacting 500,000 local-entry reads; canonical DFG provenance and implicit ABI-formal behavior remain covered. An unused 8-byte graph-header pool pointer was also removed. L11 remains open because this did not establish a complete 200k representative-density run with model queries, cold reloads, and paired reports.

The latest artifact now records 174,298,890 tracked bytes and a 24 MB fixed-row reduction from 500,000 compact 16-byte local-entry handles. This improves detached row residency, while the full 200k model/query/reload/report gate remains incomplete.

Detached memory-access rows now use interned address-space pointers and compact normalized-base ranges. The repeated-LOAD artifact and test verify the exact 200-to-128-byte row change, 72,000 fewer fixed row bytes, the shared pool payload, predecessor-chain retention, and all field/provenance outcomes. A local-vptr static-dispatch regression also passes through the public query boundary. The overall L11 gate and PSM objective remain active; the next meaningful scale step is to measure a representative workload with nonzero memory-access density and then rerun the guarded 200k model only when projected headroom is adequate.

## Latest Continuation Addendum

### Execution Timeline

- 2026-10-30 09:05-09:11 UTC: Resumed L11 after clarifying the L1-L11 labels. Audited the regenerated 10k density artifacts and confirmed that the semantic-model and Global DFG reports use the same fixture: 45 COPYs, two pointer-relative address calculations, a 4-byte LOAD at receiver offset +0x20, a 4-byte STORE at +0x28, and a RETURN per function. The semantic report states 10,000 functions, 500,000 operations, 20,000 accesses, 20,000 fields, 570,000 type uses, complete model status, and zero frontiers. Its sampled field rows say `must`; its aggregate shape has 10,000 distinct object groups and the two expected slots.
- 2026-10-30 09:11 UTC: Ran `ctest --test-dir build -R '^class_recovery_mermaid_validation$' --output-on-failure`. The validator passed in 41.09 seconds. CTest's configured validator scans generated class-recovery reports and checked-in class-recovery, Global DFG, and simple-class-recovery report roots.

### Implementation Details

The representative-density regression now supplies memory-access density missing from the original 10k L11 analog. `RCX` is explicitly configured as the receiver pointer; each function reads the 4-byte field at +0x20 and writes the 4-byte constant at +0x28. The test checks exact memory-access count, address base and offsets, widths, field count, `must` strength, object-group ownership, and operation provenance. The reports are [Global DFG density report](../services/class-recovery/tests/reports/global_dfg/control_flow/TenThousandFunctionInventoryKeepsRepresentativeOperationDensity.md) and [semantic-model density report](../services/class-recovery/tests/reports/semantic_model/TenThousandFunctionInventoryKeepsRepresentativeOperationDensity.md). The measured artifact is [10k density performance report](../build/test-reports/class_recovery/performance/TenThousandFunctionInventoryRepresentativeDensity.performance.md).

The latest artifact estimates 183,488,890 bytes of detached projection payload, of which 2,640,000 bytes are memory-access facts. It records 20,000 accesses and 550,000 flattened SSA input IDs. The semantic model is complete for this 10k sample: 1,030,000 occurrences, 1,040,000 relations, 20,000 field observations, 570,000 type uses, and zero frontiers. The observed shape has two slots (+0x20/4B read and +0x28/4B write); identical shape is not treated as nominal type identity.

### Problems and Resolutions

The earlier routine density fixture had no LOAD or STORE operations, so its detached-memory-access estimate was zero and could not represent access-heavy binaries. Replaced 2 of the prior filler operations in each body with receiver-relative field accesses while preserving the 50-operation body size, then regenerated paired reports. The reports agree on the low P-code operations and the semantic field offsets; the Mermaid parser confirms the generated and checked-in diagrams remain syntactically valid. This closes the density-coverage gap for the routine sample only. The 200k L11 workload still safely stops before model completion when available system commit falls below the existing 24 GiB floor; that limit was not changed.

### Validation

- The latest routine 10k density VERIFY passed the class-recovery CTest targets (2/2, 111.26 seconds total; the selected density case took 111.13 seconds according to the run record). Its artifact records an 89,818 ms model build and 9 ms for model query plus exact source reload. These figures describe the routine 10k sample, not the 200k release gate.
- `ctest --test-dir build -R '^class_recovery_mermaid_validation$' --output-on-failure`: passed 1/1 in 41.09 seconds. It parsed report diagrams under the configured generated and checked-in report roots.
- Targeted `git -c core.whitespace=cr-at-eol diff --check -- ...` across the touched source, report, plan, and task-report files passed; Git emitted only normal working-copy line-ending notices.
- No full Class Recovery suite or 200k L11 workload was run in this continuation. The 200k run remains guarded and incomplete.

### Performance and Process Reflection

At 09:12 UTC, elapsed wall time from task-report creation was approximately 174 minutes. In this continuation, focused file inspections completed in under one second each; Mermaid validation took 41.09 seconds. The density VERIFY result is from the latest recorded run rather than a rerun in this continuation; its command passed 2/2 CTest entries in 111.26 seconds, including the 111.13-second selected case. No expensive 200k retry was made because prior guarded attempts stopped with about 87k functions handed off and available commit near the unchanged 24 GiB floor; retrying without additional headroom risks repeating a long partial run. No worktree conflicts, agent overlap, rebases, or duplicated edits occurred. The next useful improvement is to quantify peak residency after representative memory-access rows are included, then make another 200k attempt only if measured available commit provides sufficient margin.

### Final Outcome

The routine 10k L11 density analog now covers representative LOAD/STORE facts, generated paired reports, complete-model assertions, exact source reload checks, and Mermaid validation. The field evidence agrees with the fixture: read +0x20 and write +0x28, both four bytes and must-strength in the sampled rows. L11 itself is not complete: no 200,000-function / 10-million-operation run has completed model construction, queries, cold reload, and paired-report verification. The overall PSM objective remains active.

### Spill-cap reconciliation continuation

#### Execution Timeline

- 2026-10-30 10:17-10:24 UTC (approx.): Inspected the L11 density guard, the current measured 10k spill artifact, and spill-file ownership. Confirmed the model's occurrence directory is read in many later analysis passes after its last mutation, so an early occurrence spill would add paged random reads throughout type/field/guard processing; no early-spill change was made.
- 2026-10-30 10:24-10:26 UTC (approx.): Found a hard mismatch: the 200k density fixture sets a per-model spill allowance of 16 GiB, while `TemporaryMappedIndexFile::create` rejects the process once aggregate live spill files exceed 5 GiB. Updated the process cap, its documentation, and an OTel-backed regression assertion.
- 2026-10-30 10:25-10:29 UTC (approx.): Ran one incremental `build.bat class_recovery --test` command. It rebuilt the spill module and dependent service/test BMI files (about 253 seconds) and reported successful compilation. Its CTest filter selected the aggregate and loader-identity entries but did not select the isolated spill-test executable; this was caught by directly checking the target.
- 2026-10-30 10:29 UTC: Ran the spill test executable with its exact GoogleTest filter (1/1 passed in 0.387 seconds), then ran the exact isolated CTest target (1/1 passed in 0.39 seconds). A focused whitespace check returned success with ordinary LF-to-CRLF working-copy notices.

#### Implementation Details

Raised the aggregate process spill-file byte cap from 5 GiB to 16 GiB in [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm). The cap still applies across simultaneously live model generations. This reconciles the process limit with the dense L11 fixture's explicit 16 GiB per-model allowance and the observed 10k fixed-table spill of 652,835,936 bytes (about 13.1 GB when multiplied by twenty). The page-frame cache remains independently capped at 64 MiB process-wide. Updated the service and test module documentation, and extended [class_recovery_query_index_spill_indirect_tests.cppm](../services/class-recovery/tests/class_recovery_query_index_spill_indirect_tests.cppm) to require the configured 16 GiB cap on the spill span's `process_spill_limit_bytes` attribute.

The L11 fixture still checks at least 20 GiB of temporary-volume free space and retains the existing 24 GiB available-commit safety floor. No 200k retry was attempted. The current process-wide cap fix removes a deterministic configuration rejection, but does not establish that the dense model fits the host's memory or disk budgets.

#### Problems and Resolutions

The old 5 GiB process limit was lower than both the 16 GiB test allowance and the ~13.1 GB dense fixed-table spill estimate, so a successful high-resource run would have failed during spill-file creation. Raised the aggregate cap to 16 GiB while keeping page-cache and test free-space bounds unchanged. The first `build.bat` CTest invocation did not run the isolated spill suite because its GoogleTest filter selected different CTest entries; verified the correct executable directly and then ran `class_recovery_query_index_spill_tests` by exact CTest name. Early spilling of the occurrence table was rejected for this iteration because many later build phases still perform occurrence-indexed accesses, making page-backed reads a risky CPU/I/O tradeoff without measurement.

#### Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.ReclaimsPageFramesAcrossLiveProviders --snapshot-mode=VERIFY`: compiled successfully; the wrapper's selected CTest entries reported 2/2 passing in 0.50 seconds after approximately 253 seconds of incremental compilation. The filter did not select the isolated spill target, so this result is recorded as build validation only.
- `.\build\services\class-recovery\tests\class_recovery_query_index_spill_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.ReclaimsPageFramesAcrossLiveProviders`: 1/1 test passed in 0.387 seconds.
- `ctest --test-dir build -R '^class_recovery_query_index_spill_tests$' --output-on-failure`: 1/1 CTest target passed in 0.39 seconds.
- `git -c core.whitespace=cr-at-eol diff --check -- services/class-recovery/src/semantic_query_index_spill.cppm services/class-recovery/tests/class_recovery_query_index_spill_indirect_tests.cppm services/class-recovery/src/README.md services/class-recovery/tests/README.md todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md tasks/2026-10-30_06-18-10_l11_semantic_residency.md`: passed twice, with the final run at 10:31 UTC after the report edits; Git only warned that LF would be converted to CRLF in the working copy. The task report separately passed its trailing-whitespace scan.
- No full suite, 10k density rerun, or 200k L11 run was performed in this continuation. The test source change is isolated to spill telemetry assertion; L11 remains unverified.

#### Performance and Process Reflection

At 10:31:28 UTC, elapsed task wall time from the report start at 06:18:10 UTC was 4 hours, 13 minutes, and 18 seconds. This continuation lasted about 14 minutes: approximately 6 minutes investigating lifecycle and limits, 3 minutes editing code/docs/report, 4 minutes 13 seconds waiting on the incremental rebuild, under a minute for focused tests, and under a minute for final diff/whitespace checks; the remainder was short inspection and report updates. The build was run once. Its CTest filter mismatch cost under a minute to diagnose; the exact target then passed without rebuilding. The focused executable and exact CTest target each ran once. The 200k test was intentionally not rerun because earlier attempts reached the 24 GiB safety floor before model completion, and the current machine has no verified additional commit margin. No agent or worktree conflicts, staging, commits, or repeated expensive tests occurred. A future L11 run should verify headroom for the observed 10k peak extrapolation plus the mandatory 24 GiB reserve before starting publication, rather than relying only on the floor check during a long run.

#### Final Outcome

The dense-tier spill configuration can now admit the projected L11 fixed-table payload while retaining process-wide file and page-cache caps. The focused spill tests pass. L11 still lacks a completed 200,000-function / 10-million-operation model build, model queries, cold source reload, and regenerated paired reports; the overall PSM goal remains active.

### Type-transfer worklist and inventory-budget continuation

#### Execution Timeline

- 2026-10-30 10:31-10:33 UTC (approx.): Continued from the spill-cap change. Explained that `L` in L1-L11 stands for lane and updated the plan wording so these are clearly independent named workload gates.
- 2026-10-30 10:33 UTC: The first shell inspection command failed immediately because PowerShell does not support `&&`; reran the commands with PowerShell statement separators. Code inspection then confirmed that the type-transfer solver seeds every direct evidence row into its bounded state map.
- 2026-10-30 10:35-10:41 UTC (approx.): Added direct-seed CSR indexing, strongest-evidence ordering, seed-subsumption checks, a shared transition derivation helper, and pruning telemetry. The first build failed after 12.8 seconds because the refactored propagation append still referenced the removed local `context`; it now reads the context from the candidate destination state.
- 2026-10-30 10:42-10:45 UTC (approx.): Focused VERIFY passed both CTest entries, including 12 GoogleTests: 11 type-capability cases and the 10k density case (195.13 s). Added direct-row/pruned-state/relation-check columns to the generated performance artifact and reran the same filter; all 12 tests passed, with the density case taking 192.78 s.
- 2026-10-30 10:47-10:56 UTC (approx.): The new artifact exposed a scale-cap mismatch: measured 10k inventories project to 20.8m relation rows and 10.2m type-evidence rows at 200k, above the prior 20m/10m hard caps. Raised the bounded caps to 25m/15m and centralized inventory budget calculation in the type-constraints module. Added a regression checking the 200k projected budgets and the clipped maximum case. The focused module rebuild and selected regressions passed 2/2 CTest entries.
- 2026-10-30 10:57-11:05 UTC (approx.): The complete `ClassRecoveryTypeCapabilityConstraints.*` filter passed all 12 GoogleTests. Reran the 10k density case after wiring the new helper into the service; it passed in 137.70 s, with two source reloads and the refreshed performance artifact.
- 2026-10-30 11:06 UTC: Updated the service/test README and design-plan evidence, then ran targeted whitespace validation successfully.
- 2026-10-30 11:10 UTC: Clarified in the plan that `L` means lane, synchronized the source-module README with the new pruning/index algorithm and actual hard caps, normalized the task-report wording, and reran the targeted diff and report whitespace checks; both passed.

#### Implementation Details

`propagate_type_use_constraints` now indexes direct type evidence by occurrence in a compact CSR directory. Equivalent interpretations are sorted canonically with the strongest certainty first. A direct state enters the bounded propagation worklist only if an eligible transfer reaches a destination that lacks equal-or-stronger direct evidence; the source evidence remains in the canonical model. Pruning and BFS now use the same `derive_type_transition` helper for width, polarity, invocation-context, certainty, and PHI rules. BFS performs a second direct-coverage check before appending a derived fact. New span/log metrics report direct evidence rows, unique direct states, pruned seeds, pruning relation visits, active states, and budget exhaustion.

The 10k density artifact records 510,000 direct evidence rows, 490,000 unique states, 490,000 states pruned, and 930,000 incident relation checks in each type-transfer pass. The propagation worklist is empty and no redundant evidence is added. Added the metrics to the generated build-tree performance artifact so an empty worklist is distinguishable from missing type facts.

The inventory budget calculation moved to `semantic_type_transfer_work_budget_for_inventory` in [semantic_type_constraints.cppm](../services/class-recovery/src/semantic_type_constraints.cppm). Its relation-row hard cap is 25,000,000 and its seed-row cap is 15,000,000. The helper derives transfer and seed-pruning visit budgets from the bounded relation inventory and keeps the state ceiling at 2,000,000. The new `DensityCapsCoverTheTwoHundredThousandFunctionTier` regression checks the measured linear projection (20.8m relations / 10.2m type-evidence rows), effective visit budgets, and clipping behavior. The service consumes the helper in [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm); the density report schema and test description are synchronized in [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm) and [tests/README.md](../services/class-recovery/tests/README.md). The plan now defines `L` as "lane" and records the cap/seed-pruning evidence in [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

#### Problems and Resolutions

The extracted transition helper removed the old local `context` name while one `SemanticTypeEvidence` aggregate still used it, producing MSVC C2065. The candidate destination tuple already contains the resolved context; using that field fixed the compile error without changing propagation semantics. More importantly, the direct 10k inventory demonstrated that fixed hard caps would mark the required 200k fixture incomplete even if it had sufficient RAM and disk. Raised the caps with explicit bounded margin and made the budget function directly testable. This does not prove the 200k run fits whole-build memory or that every other solver stage is below its own cap.

#### Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityConstraints.*:ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=VERIFY`: after fixing the 12.8-second compile failure, passed 2/2 CTest entries and all 12 selected GoogleTests (11 type-capability plus 10k density); density ran in 195.13 s.
- The same command after adding report columns passed 2/2 CTest entries and 12/12 GoogleTests; density ran in 192.78 s. Its performance artifact reported 510,000 / 490,000 / 490,000 / 930,000 direct rows / states / pruned / checks per transfer pass.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityConstraints.DensityCapsCoverTheTwoHundredThousandFunctionTier:ClassRecoveryTypeCapabilityConstraints.PrunesDirectSeedsWhoseExactDestinationsAreAlreadyCovered:ClassRecoveryTypeCapabilityConstraints.BoundsTypeUseTransferWorkAndReportsFrontiers --snapshot-mode=VERIFY`: passed 2/2 CTest entries after the service/helper/cap rebuild.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryTypeCapabilityConstraints.* --snapshot-mode=VERIFY`: passed all 12 type-capability GoogleTests and 2/2 CTest entries.
- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=VERIFY`: after helper wiring, passed 2/2 CTest entries; selected GoogleTest took 137.70 s. The generated performance artifact reports 1,030,000 occurrences, 1,040,000 relations, 107,974 ms semantic build, two exact source reloads, 18 ms query/reload, and the direct-seed/pruning counts above. Phase-wide private peak was 1,439,686,656 bytes (1,347,481,600-byte phase delta); this is not lower than earlier machine samples and is not evidence of whole-build RSS reduction.
- `git -c core.whitespace=cr-at-eol diff --check -- ...` over changed source, tests, READMEs, and design plan passed; only normal LF-to-CRLF notices were emitted.
- No 200k L11 run or full Class Recovery suite was run. The existing 24 GiB available-commit guard remains unchanged, and prior L11 attempts safely stopped at that floor before the semantic-model assertions, source reload, or paired reports.

#### Performance and Process Reflection

At the 11:10 UTC checkpoint, elapsed time from task-report creation was approximately 4 hours 52 minutes. This continuation after the prior 10:31 UTC report update lasted about 39 minutes. The three 10k density executions took 195.13 s, 192.78 s, and 137.70 s respectively; the focused type-capability suite took 0.06 s, and the budget/pruning selection took 0.11 s. Two service/test module rebuilds consumed roughly 4-6 minutes each (estimated from the command/session timestamps); one initial compile failure took 12.8 s. The density test was repeated because report instrumentation changed and then again because inventory-budget wiring moved from the service lambda into the tested helper. Focused filters were used instead of the full suite because the edits are isolated to type-transfer seeding and budgets; no L11 retry was started because the prior guarded attempts already showed insufficient commit headroom. The first PowerShell `&&` syntax attempt failed in under a second and was corrected immediately. One test emitted a single OTLP HTTP client error summary without retaining the detailed cause, but GoogleTest completed successfully. No agents, parallel worktrees, rebase conflicts, staging, or commits were involved. For faster future iteration, avoid modifying the exported service C++ module for an isolated internal budget change; the service-level aggregate BMI rebuild was the main avoidable wait.

#### Final Outcome

Direct type facts already represented at every eligible transfer destination no longer consume bounded propagation states, and the 10k report makes that decision visible. Inventory-derived type-transfer budgets now cover the measured 200k density projection with explicit caps and a focused regression. All relevant type-capability tests and the 10k density test pass. This work removes a deterministic budget truncation and redundant worklist load; it does not demonstrate lower whole-build peak memory. L11 remains incomplete because no guarded 200,000-function / 10-million-operation run has completed the model assertions, queries, cold reload, and paired-report checks. The overall Program Semantic Model goal remains active.

### L11 estimate comparability check

#### Execution Timeline

- 2026-10-30 11:11-11:14 UTC: Compared the historical 87,278-function cancellation sample with the latest generated 10k density artifact and current fixture/source timestamps. Confirmed that the historical sample predates later detached-row compaction and the addition of representative LOAD/STORE accesses.
- 2026-10-30 11:14 UTC: Sampled current machine headroom read-only. Available commit was about 29.0 GiB, only about 5.0 GiB over the unchanged 24 GiB safety floor; available physical memory was about 13.5 GiB and the temporary volume had about 23.9 GiB free. No expensive L11 retry was started.

#### Implementation Details

No source code changed in this continuation. The apparent projection-size discrepancy came from comparing different revisions/workloads: the 2,626,708,996-byte partial handoff was measured at 07:06-07:16 UTC, before later operation/value/local-input/memory-access projection compactions and before the density fixture gained its two memory facts per function. The latest same-shape 10k artifact reports 183,488,890 bytes, or about 18,349 tracked projection bytes per function; a simple linear 200k projection is about 3.67 GB (3.42 GiB). The historical partial result averaged about 30,096 bytes per completed function, but it is not a current-code comparison. The projection estimate excludes allocator slack and later build-wide working sets.

The current machine has roughly 5.0 GiB above the commit guard. A crude linear estimate of current 200k detached projection alone is about 3.42 GiB, before source Global DFG residency and later semantic phases. The latest 10k semantic-build private delta was about 1.35 GiB; multiplying it by 20 would be an unsafe/unvalidated extrapolation, but it confirms that graph-handoff payload is not the only residency concern. The next L11 attempt needs materially more headroom or another measured residency reduction; the safety floor must remain unchanged.

#### Problems and Resolutions

The previous comparison treated an old partial L11 payload as if it came from the latest compact projection and the current memory-access fixture. The test history shows that it did not. The source and report timelines now establish the revision boundary, and the current projection estimate is derived from the latest generated 10k artifact instead. This resolves the numerical mismatch without claiming that a 200k run would fit: the current host margin remains too small to justify another ten-minute guarded attempt, and full semantic-phase residency is still unproven.

#### Validation

- Read-only inspection of `run_representative_density_inventory` and `estimate_function_work_graph_projection_payload_bytes` confirmed the 10k and 200k lanes share the same current fixture builder, while the historical L11 sample occurred before subsequent compactions and fixture updates.
- Read [TenThousandFunctionInventoryRepresentativeDensity.performance.md](../build/test-reports/class_recovery/performance/TenThousandFunctionInventoryRepresentativeDensity.performance.md): 10,000 functions, 183,488,890 estimated projection bytes, 1,030,000 occurrences, 1,040,000 relations, complete model, two exact source reloads, and 18 ms query/reload.
- Read-only host preflight: 29,697 MiB available virtual/commit, 13,866 MiB available physical memory, and 23.86 GiB free on C:. No test/build command was run because the 200k handoff estimate plus other resident data exceeds the available safety margin.
- No L11 completion, full Class Recovery suite, or additional source validation was performed in this clarification-only continuation.

#### Performance and Process Reflection

This diagnostic continuation lasted about 3 minutes from the 11:10 UTC checkpoint. Repository searches, bounded source/report reads, and the host-memory sample each completed in under 2 seconds. No build or test was run, avoiding a predictable long partial L11 attempt with insufficient headroom. The estimate comparison took several focused reads and one arithmetic calculation; no failed commands, retries, environment setup, parallel-agent work, worktree conflicts, or duplicated edits occurred. In future scale reports, record the source revision and fixture shape alongside any partial estimate so values from pre- and post-compaction runs are not compared as if they were one workload.

#### Final Outcome

The historical 87,278-function payload is confirmed stale relative to the latest compact representation and density fixture; the current 10k artifact projects to about 3.42 GiB of tracked detached graph payload at 200k. L11 remains open because neither current-code completion nor whole-build resource sufficiency has been demonstrated. The global Program Semantic Model goal remains active.

### L11 early finalized-identity backing continuation

#### Task Statement

Continue implementing the complete Program Semantic Model and close the outstanding L11 scale gate. Reduce measured whole-build residency without weakening the resource guard, then validate the changed service and tests. The active worktree and existing task report remain authoritative; do not create a second report for the same long-running goal.

#### Execution Timeline

- 2026-10-30 11:22-11:29 UTC (approx.): Reconnected to the still-running targeted class-recovery build from the prior continuation. Confirmed the process was live and allowed it to finish rather than starting a duplicate build. The C++ module rebuild ran from approximately 16:24:45 to 16:29:39 local time, about 4 minutes 54 seconds.
- 2026-10-30 11:29-11:32 UTC: The build's selected 10k density test completed under CTest. It passed in 155.72 seconds and verified positive early-spill bytes, contiguous identity backing, and continued semantic build/query/report generation.
- 2026-10-30 11:32 UTC: The class-recovery mode did not include the separate query-index spill executable, so ran its new focused test through `class_recovery_spill`. The first run compiled and linked successfully but failed because the test queried a nonexistent OTel attribute key.
- 2026-10-30 11:32-11:33 UTC: Corrected the test to assert the existing `authoritative_occurrence_count` span attribute. Reran the exact focused spill test; it passed in 11 ms (9.96 seconds for the complete build/test command).
- 2026-10-30 11:34-11:36 UTC: Reviewed the generated 10k performance artifact, spill telemetry wiring, current L11 fixture/guard, worktree diff, and host resource headroom. Did not start the 200k workload because available commit was only about 2.8 GiB above the required 24 GiB safety floor, less than the current 3.42 GiB linear detached-projection estimate alone.
- 2026-10-30 11:37 UTC: Rechecked whitespace for all changed implementation, test, and task-report files; `git diff --check` passed. Confirmed both generated 10k report artifacts are present and no build or test process remains live.

#### Implementation Details

After the occurrence directory is sorted and its occurrence-to-row permutation is rebuilt, [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) now spills its immutable identity rows, identity text, and permutation before subsequent type, memory, and field analysis. The operation reuses the bounded temporary mapped-file store and explicitly chooses contiguous mapping because this build performs frequent identity reads; it does not materialize owned strings per lookup. The build span and a dedicated `class_recovery.early_occurrence_identity_spill` span record row count, bytes before/after, backed bytes, storage mode, and cumulative spill totals; the structured info log reports the same bounded storage facts.

[semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm) exports a focused helper for spilling only the finalized identity directory. Its documented precondition forbids later mutation. [class_recovery_query_index_spill_indirect_tests.cppm](../services/class-recovery/tests/class_recovery_query_index_spill_indirect_tests.cppm) now checks that rows and canonical identity text remain readable from contiguous backing, resident capacity is released, the mapping is not page-backed, and the spill span reports the exact occurrence count. [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm) requires positive early spill bytes in the 10k density build and verifies the final occurrence table remains backed contiguously; the performance artifact displays the early spill byte count.

The 10k performance artifact [TenThousandFunctionInventoryRepresentativeDensity.performance.md](../build/test-reports/class_recovery/performance/TenThousandFunctionInventoryRepresentativeDensity.performance.md) now records 291,070,000 identity bytes backed and zero occurrence-row/text/permutation resident capacity. The sampled private bytes fell from 723,607,552 immediately before the early-spill stage to 388,788,224 after it, a 334,819,328-byte reduction; the stage also reduced the sampled working set by about 11.7 MB. The full semantic-build private peak in this run was 1,120,370,688 bytes, lower than a prior 1,439,686,656-byte sample, but run-to-run variation means that comparison alone is not treated as causal proof. The measured same-run before/after stage samples and exact backing byte count are the direct evidence.

#### Problems and Resolutions

The first focused spill test used `class_recovery.query_index_spill.node_identity_count`, but the spill span publishes the count under `class_recovery.query_index_spill.authoritative_occurrence_count`. The test failed at that telemetry lookup after successfully spilling and checking table state. Updated the assertion to the published key; the targeted test then passed.

The CMake module dependency scanner emitted “Disagreement of the location” diagnostics for four already imported modules while Ninja reconfigured the new isolated test target. It continued to compile and link the target; the rerun completed with exit code 0 and CTest passed. The diagnostics remain a build-tool warning to track if they recur as a nonzero build failure; no source module location was changed in this task.

#### Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.FinalizedNodeIdentityDirectoryRemainsReadableFromContiguousBacking:ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=VERIFY`: the build completed and the selected 10k density GoogleTest passed in 155.72 seconds. This mode does not include the isolated query-index spill executable; CTest's loader-identity executable reported zero matching tests, so the helper test was subsequently run in its dedicated mode.
- First `build.bat class_recovery_spill --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.FinalizedNodeIdentityDirectoryRemainsReadableFromContiguousBacking --snapshot-mode=VERIFY`: build/link succeeded; the single test failed on the incorrect span attribute name in 7 ms.
- The same `class_recovery_spill` command after correcting the key: passed 1/1 CTest entry and 1/1 GoogleTest in 9.96 seconds.
- `git -c core.whitespace=cr-at-eol diff --check -- services/class-recovery/src/class_recovery_service.cppm services/class-recovery/src/semantic_query_index_spill.cppm services/class-recovery/tests/class_recovery_query_index_spill_indirect_tests.cppm services/class-recovery/tests/class_recovery_stress_tests.cppm`: passed; Git emitted only the repository's LF-to-CRLF notices.
- Generated 10k artifact inspection confirmed 291,070,000 early-spilled bytes, zero resident occurrence capacity, 291,070,000 backed bytes, 127,314 ms semantic-build duration, and a 1,120,370,688-byte sampled semantic-build private peak.
- Host preflight sample: approximately 28.77 GB available commit (26.8 GiB), 12.1 GB available physical memory, and 40.8 GB free on C:. The unchanged guard requires 24 GiB available commit and at least 20 GiB temporary volume space; only about 2.8 GiB commit headroom remained above the guard. No 200k L11 attempt was made because the detached graph projection alone currently estimates to about 3.42 GiB at that scale.

#### Performance and Process Reflection

The recovered C++ module build took about 4 minutes 54 seconds and compiled two large test modules concurrently; the 10k density GoogleTest took 155.72 seconds. The first isolated spill test invocation took 11.53 seconds and exposed a test-only telemetry-key mistake; fixing it and rerunning took 9.96 seconds and passed. Report inspection, code reads, resource sampling, and the whitespace check each took under a few seconds. The class-recovery suite was filtered to the 10k density case for the implementation path, then the separate spill test was run in its own target because CTest's class-recovery mode intentionally excludes that executable. No full suite or 200k test was run: the latter's expected handoff estimate exceeds current commit headroom above the required floor. One failed test invocation and its exact cause are recorded above. No staging, commit, agent, or worktree conflicts occurred. For the next scale attempt, reduce the handoff/identity working set further or run only after measured available-commit headroom exceeds the 200k projected peak plus the unchanged safety floor.

#### Final Outcome

The immutable occurrence identity directory now moves to contiguous file-backed storage before the remaining whole-program analyses, with direct 10k evidence that it releases resident buffers and preserves later model queries and report generation. The dedicated spill regression and 10k density test pass. The complete L11 gate remains open: a representative-density 200,000-function / 10-million-operation run, complete model checks, query/reload, and paired reports have not been verified. Further bounded residency work is required before attempting that run under the unchanged resource guard.

### L11 guarded 200k density attempt

#### Task Statement

Run the opt-in 200,000-function / 10-million-operation representative-density test against the current early-identity-spill build. Preserve its 24 GiB available-commit floor and 20 GiB temporary-disk minimum; capture the precise guard stage and completed workload if the test cannot safely finish.

#### Execution Timeline

- 2026-10-30 11:37 UTC: Rechecked the current worktree, density fixture, startup/batch guards, and host resources. Startup sample was about 28.6 GiB available commit with about 34.6 GB free on C:, so the guarded test's startup checks passed.
- 2026-10-30 11:38-11:49 UTC: Ran the already-built disabled scale case with an exact GoogleTest filter and `--gtest_also_run_disabled_tests`. The fixture published functions in batches of 256 to its file-backed Global DFG body store. It reached 179,968 of 200,000 functions, then the per-batch system-commit check detected less than the required 24 GiB and skipped the test.
- 2026-10-30 11:50 UTC: Confirmed the process had exited and sampled post-run resources. No model build, model query/reload, or paired report phase ran in this attempt.
- 2026-10-30 11:51 UTC: Rechecked the implementation/test/report diff for whitespace and confirmed all test/build processes had exited; only expected line-ending notices remained.

#### Implementation Details

No source changed in this continuation. The exact test was run from the current `class_recovery_tests.exe` because it is declared `DISABLED_` and `build.bat` does not expose Google's `--gtest_also_run_disabled_tests` switch. The test itself remained unchanged and retained its bounded body-store configuration, per-batch headroom check, and 24 GiB semantic-build watchdog.

The authoritative output reports an available-commit sample of `25,734,410,240` bytes after publishing 179,968 functions. The required floor is `25,769,803,776` bytes (24 GiB), so the sample was 35,393,536 bytes below it. Near the end of publication the body-store file was approximately 309 MB; the test process remained responsive and the guard terminated the workload as designed. The process released its allocations on exit. A post-run sample showed approximately 26.1 GiB available commit and 28.3 GiB free on C:; those values are transient host measurements, not a reproducible capacity guarantee.

#### Problems and Resolutions

The startup guard's 24 GiB floor was satisfied, but system-wide commit fell below the same floor during batched Global DFG publication before Class Recovery began. The test produced a GoogleTest `SKIPPED` result and process exit code 0; this is a safe abort, not a passing L11 result. It therefore gives no evidence yet about the current semantic phase, early identity spill at 200k, final model completeness, query/reload, or reports. No guard was weakened and no user process was stopped.

#### Validation

- `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_also_run_disabled_tests --gtest_filter=ClassRecoveryScale.DISABLED_TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity`: one disabled test was selected; it ran for 671,273 ms and was skipped after publishing 179,968 functions because available system commit was below 24 GiB. The executable returned exit code 0 with one skipped test and zero passed tests.
- Guard arithmetic: observed 25,734,410,240 bytes versus a 25,769,803,776-byte floor, a shortfall of 35,393,536 bytes.
- Post-run resource sample: 28,026,462,208 bytes available commit, 12,175,676 KiB free physical memory, and 30,380,584,960 bytes free on C:. Temporary fixture directories were removed by the test's cleanup owner; no matching `dense-200k` directory remained.
- No build was run in this continuation because the current test executable had already been rebuilt and validated after the early-spill source changes. No report snapshot was produced because the safety skip happened during input publication, before model construction.

#### Performance and Process Reflection

The explicit dense test took 671.273 seconds (11 minutes 11.273 seconds). The run was direct rather than through CTest solely to enable the intentionally disabled test; it used the current binary built through the repository's `build.bat` workflow. Read-only process/resource checks took approximately 2-4 seconds each. The run was useful for locating the guard stage but did not complete L11. Startup preflight admitted this host with only about 4.6 GiB above the safety floor; the live batch checks prevented unsafe continuation. A future attempt should require more startup margin than the bare 24 GiB floor and should be scheduled only when the measured headroom can absorb the expected workload while preserving that reserve. No source build, retry, staging, commit, agent, or worktree conflict occurred in this continuation.

#### Final Outcome

The 200k density fixture reaches 179,968 published functions safely with the current code and aborts at the configured system-commit floor. This is new scale evidence, not L11 completion. The 10-million-operation semantic build, 200k identity spill, complete-model assertions, query/reload, and paired reports remain unverified. The Program Semantic Model goal stays active.

### L11 publication-path investigation and bounded append update

#### Execution Timeline

- 2026-10-30 12:20 UTC: Revalidated the active `re/global-isolated-dfg` worktree, confirmed there is no live build/test process, and recorded that two unrelated `recode-backend` processes are currently using about 1.5 GB and 1.4 GB of private memory; they were left untouched.
- 2026-10-30 12:20 UTC: Traced the 200k density fixture's pre-analysis failure to repeated whole-catalog work in `GlobalDataFlowService::build_functions` and `rebuild_reverse_callers_locked`. The append-only, call-free batches copy and rescan the complete returnability catalog and rebuild the full entry-address index on every 256-function publication.
- 2026-10-30 12:21 UTC: Started replacing that batch behavior with per-entry returnability deltas and a guarded append-only function-entry-index update. General publication, replacement, calls, and absolute-memory-index cases continue through the existing full reindex path.
- 2026-10-30 12:22-12:24 UTC: Implemented the local returnability-summary transitions and append-only entry-index update, added span/log attributes for both strategies, documented the path, and added a regression for separate no-return/returning aliases at one entry.
- 2026-10-30 12:24 UTC: `build.bat global_dfg --test --gtest_filter=GlobalDfgServiceBatchPublication.CallFreeBatchesAppendEntryRowsAndApplyNoReturnDeltas --snapshot-mode=VERIFY` rebuilt the Global DFG library and test executable in about 116 seconds; CTest passed the selected case.
- 2026-10-30 12:25 UTC: Ran `global_dfg_tests.exe --gtest_filter=*NoReturn*`; all six matching tests passed, including batch-order, store-backed, direct, indirect, and new call-free alias cases.

#### Implementation Details


In [global_dfg_service.cppm](../services/global_dfg/src/global_dfg_service.cppm), batch publication now computes no-return proof changes from a temporary map of only the entry summaries touched by this batch. Commit updates the persistent per-function facts and alias-safe entry counts one function at a time. For call-free additions with no indexed absolute-memory access, the service also appends the new address-to-function rows and sorts only affected entry buckets. The full reverse-index rebuild remains the fallback for replacements, calls, overlays, absolute-memory intervals, or any concurrent target-index state. The batch span and structured publication log report `returnability_entry_delta_count`, `returnability_update_strategy`, and `function_index_update_strategy`.

[global_dfg_tests.cppm](../services/global_dfg/tests/global_dfg_tests.cppm) adds a regression that publishes a non-returning identity and a returning alias at the same entry in separate call-free batches, checks both batches selected the append path, then verifies the all-aliases no-return proof is retracted and both function targets resolve from a later caller. [Global DFG README](../services/global_dfg/README.md) documents the bounded path and fallback conditions.

Implementation references and measured outcomes will be added after the patch and focused validation complete.

#### Problems and Resolutions

The available-commit guard has previously stopped the 200k workload before semantic analysis. A type-evidence spill would not address that observed stage because type evidence does not exist during Global DFG publication; the new work targets the publication path instead. The two active backend processes are environmental memory consumers and are not modified or terminated. The first implementation keeps the conservative full reindex path for any call target, replacement, or indexed absolute-memory interaction; broader incremental updates are outside this change.

#### Validation

- `git -c core.whitespace=cr-at-eol diff --check -- services/global_dfg/src/global_dfg_service.cppm services/global_dfg/tests/global_dfg_tests.cppm services/global_dfg/README.md`: passed.
- `build.bat global_dfg --test --gtest_filter=GlobalDfgServiceBatchPublication.CallFreeBatchesAppendEntryRowsAndApplyNoReturnDeltas --snapshot-mode=VERIFY`: build and selected CTest entry passed; compilation/build-and-test command took about 116 seconds at two build jobs. The selected CTest run took 0.90 seconds total and the GoogleTest case took 0.12 seconds.
- `build/services/global_dfg/tests/global_dfg_tests.exe --gtest_filter=*NoReturn*`: passed all 6 matching tests in 73 ms.
- The previous 200k guarded run remains a skip, not a passing L11 result; the 10k representative-density run has not yet been repeated against this publication change.

#### Performance and Process Reflection

This continuation took approximately six minutes of wall time through the no-return regression. Source investigation and implementation took about two minutes; the focused Global DFG build took about 116 seconds; the no-return test filter took 73 ms; whitespace and source inspections took seconds. The narrow build filter avoided running the entire Global DFG suite while verifying the changed path, then the broader no-return filter covered the relevant existing cases. The 10k representative-density scenario remains the next validation. No 200k workload was launched, because the latest available-commit measurement was below its unchanged 24 GiB safety floor. No user processes were stopped; no staging, commit, or worktree conflicts occurred.

#### Final Outcome

The whole-catalog batch copies/scans are removed from no-return delta computation, and call-free append batches now avoid rebuilding the complete function-entry index. The dedicated regression and six no-return behavior tests pass. L11 remains open: the density fixture has not yet been rerun, and the 200k model, query/reload checks, and paired reports are still unverified.

### L11 append-path density validation

#### Execution Timeline

- 2026-10-30 12:25-12:29 UTC (approximate): Rebuilt the 10,000-function representative-density fixture against the new Global DFG publication path. The first run passed both selected CTest targets; its main density case took 182.06 seconds and the loader identity case took 0.17 seconds.
- 2026-10-30 12:30-12:34 UTC (approximate): Added explicit capture/assertions for all `global_dfg.service.build_functions` spans in the density fixture and recorded the batch strategy counters in the performance artifact.
- 2026-10-30 12:34-12:38 UTC (approximate): Repeated the focused density VERIFY with the span assertions enabled. Both selected CTest targets passed; the main density case took 192.11 seconds and the loader identity case took 0.15 seconds.
- 2026-10-30 12:42 UTC: Rechecked the generated artifact, touched-file whitespace, and current system commit. The report records 40 publication batches, 40 append-only index batches, zero no-return eligibility deltas, and 34,345.9 ms summed Global DFG batch span duration. Current available commit was 8,280,207,360 bytes, below the unchanged 24 GiB floor; no 200k retry was started.

#### Implementation Details

The 10k density test in [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm) now captures every Global DFG batch span and asserts that each call-free batch reports `append_only_entry_rows`, `affected_entry_deltas`, and zero no-return entry changes. It writes the publication batch count, append-only count, no-return delta sum, and summed span duration into the generated performance artifact. [Class Recovery test documentation](../services/class-recovery/tests/README.md) describes this coverage. The generated artifact is [TenThousandFunctionInventoryRepresentativeDensity.performance.md](../build/test-reports/class_recovery/performance/TenThousandFunctionInventoryRepresentativeDensity.performance.md).

The latest 10k run processed 10,000 functions and 500,000 Low P-code operations in 40 batches. Its semantic model contained 1,030,000 occurrences and 1,040,000 relations, with zero frontiers. It completed two exact source-node reloads and model queries in 9 ms. The phase sampler recorded 89,681,920 bytes of private-memory growth during Global DFG publication and a 1,027,407,872-byte private-memory peak delta during semantic-model construction; these are machine-specific process observations and do not prove a whole-build memory reduction or predict the 200k peak.

#### Problems and Resolutions

The focused 10k workload validates the intended publication strategy and confirms the append-only fast path is selected consistently for this call-free fixture. It does not exercise fallback publication with calls, replacement, overlays, or indexed absolute-memory intervals; those remain on the existing full-reindex path and require their own behavioral coverage if that implementation changes. The current machine has only about 7.7 GiB of available commit, less than the existing 24 GiB safety floor. The 200k workload was therefore not attempted, and no resource guard was weakened.

#### Validation

- `build.bat global_dfg --test --gtest_filter=GlobalDfgServiceBatchPublication.CallFreeBatchesAppendEntryRowsAndApplyNoReturnDeltas --snapshot-mode=VERIFY`: passed the selected test after rebuilding; the command took about 116 seconds with two build jobs.
- `build/services/global_dfg/tests/global_dfg_tests.exe --gtest_filter=*NoReturn*`: 6/6 matching tests passed in 73 ms.
- `build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=VERIFY`: run twice after the Global DFG change, including once after adding explicit batch-span assertions; both runs passed 2/2 CTest entries. Main density cases took 182.06 and 192.11 seconds; the loader identity cases took 0.17 and 0.15 seconds. The latest artifact reports 146,501 ms semantic-build duration, 34,345.9 ms cumulative Global DFG batch span duration, and 9 ms model query/source reload.
- `git -c core.whitespace=cr-at-eol diff --check` on touched implementation, test, documentation, and plan files: passed; only expected LF-to-CRLF working-copy notices were printed.
- Resource preflight: `Get-CimInstance Win32_PerfFormattedData_PerfOS_Memory | Select-Object AvailableBytes,CommittedBytes,CommitLimit` returned 8,280,207,360 available bytes, below the 25,769,803,776-byte 24 GiB floor. No 200k test was launched.

#### Performance and Process Reflection

The publication-path work ran from approximately 12:20 to 12:43 UTC (about 23 minutes wall-clock across implementation, focused builds, and validation). The two density CTest runs took 182.13 and 192.16 seconds respectively; the Global DFG focused rebuild/test took about 116 seconds, and the no-return filter took 73 ms. The final resource/report reconciliation took about 35 seconds and did not rerun a long check. The 10k test was repeated because the second run added assertions that inspect every publication span; the 200k test was intentionally skipped because the measured system commit was below its hard safety floor. No user processes were stopped, and no staging, commit, worktree, or parallel-agent conflict occurred.

#### Final Outcome

The incremental Global DFG publication path has focused regression coverage and passes the no-return suite plus two runs of the representative 10k density fixture. The generated artifact confirms all 40 call-free publication batches used the append-only index path, with zero no-return eligibility deltas. L11 remains open: there is still no successful 200,000-function / 10-million-operation run through semantic-model completion, completeness assertions, query and cold-reload checks, and paired reports. The 24 GiB commit floor remains unchanged.

### Stage-span boundary and sampler follow-up

#### Execution Timeline

- 2026-10-30 13:08-13:18 UTC (approximate): Finished inspecting the VTune export. The profiler recorded `malloc_base` at 20.2% CPU plus allocator-related constructors, but its function-level CSV did not establish that operation type seeding caused the long density run. The first 10k VERIFY after seeding every memory sampler from its exact phase-entry baseline passed 2/2 CTest entries (main density case 252.66 seconds; total CTest time 253.73 seconds).
- 2026-10-30 13:18-13:30 UTC (approximate): Read the refreshed performance artifact and found multiple stage spans still alive until model-build return. An initial attempt to call a nonexistent `Span::reset()` failed compilation in 22.56 seconds. Replaced it with lexical RAII scope boundaries for operation type seeding and pointer-access seeding. The next 10k VERIFY passed 2/2 CTest entries (main case 169.25 seconds; total CTest time 170.08 seconds), and those two stages measured 42.45 ms and 9.83 ms rather than about 169 seconds each.
- 2026-10-30 13:30-13:47 UTC (approximate): The corrected artifact then exposed four more spans whose RAII lifetime extended to function exit. Added explicit optional-owner release at the end of machine-data manifest capture, graph handoff, durable identity indexing, and CFG projection release. Added a regression that sums six sequential stage durations and checks the sum remains below the enclosing model-build span. The final focused 10k VERIFY passed 2/2 CTest entries (main case 238.86 seconds; total CTest time 240.22 seconds). Updated the service/test documentation and design plan with the corrected measurements.
- 2026-10-30 13:47 UTC: Rechecked the generated artifact, whitespace, and resource headroom. Available system commit was 23.41 GiB, below the unchanged 24 GiB L11 floor; 24.85 GiB remained free on C:. No 200k retry was started, and two live backend processes were left untouched.

#### Implementation Details

`ProcessMemoryPeakSampler` now starts from the exact caller-supplied phase baseline, so a later process sample cannot incorrectly report a high-water mark below the baseline. The density VERIFY passes after this fix. Operation type and pointer access seed spans now end at their own lexical stage boundary. Machine-data manifest, graph handoff, durable identity, and CFG-release spans use optional RAII owners that are reset immediately after recording their results and summary logs. The test checks that the summed durations for these six sequential stages are below `class_recovery.build`, guarding against the same lifetime regression. The latest [10k density performance artifact](../build/test-reports/class_recovery/performance/TenThousandFunctionInventoryRepresentativeDensity.performance.md) reports 187,569 ms semantic build, 29,391.5 ms graph handoff, 4,606.05 ms durable identity indexing, 9.36 ms CFG release, 55.80 ms operation type seeding, and 13.05 ms pointer-access seeding. The artifact records 1,030,000 occurrences, 1,040,000 relations, zero frontiers, two exact source reloads, and 36 ms for model queries plus reload. The phase sampler measured a 1,118,236,672-byte private high-water and 1,251,459,072-byte working-set high-water. These corrected stage measurements clarify where time was spent; they do not demonstrate a whole-build memory reduction.

#### Problems and Resolutions

The earlier 10k artifacts showed operation type seeding and pointer-access seeding at roughly 169 seconds each, leading to an unsupported performance diagnosis. Their `Span` objects had no `reset()` API and remained alive until the enclosing function returned. After the compile failure on that nonexistent API, optional RAII owners and lexical scopes were used to end spans where their work actually ends. The new test assertion would fail if the six selected sequential spans were left open through later stages. VTune's allocator-heavy profile remains useful as a broad CPU clue, but not as evidence for a specific stage-level cause. No current 200k attempt is safe because the measured commit margin is below the hard floor; the floor was not relaxed.

#### Validation

- `.\build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=VERIFY`: after sampler baseline seeding, 2/2 CTest entries passed; main case 252.66 seconds, total 253.73 seconds.
- The same command after the first two span lifetime fixes: 2/2 CTest entries passed; main case 169.25 seconds, total 170.08 seconds.
- The same command after all six span boundary fixes and the aggregate-duration assertion: 2/2 CTest entries passed; main case 238.86 seconds, total 240.22 seconds. CTest snapshot verification succeeded.
- The same command during the first explicit `Span::reset()` attempt failed at compile time after 22.56 seconds because `telemetry::Span` does not expose `reset()`; no test ran. The implementation was changed to RAII scopes/optional owners and the final build passed.
- `git -c core.whitespace=cr-at-eol diff --check` over touched source, stress-test, README, and design-plan files passed; only normal LF-to-CRLF conversion notices appeared.
- Resource check: 23.41 GiB available commit and 24.85 GiB free disk at the last sample. The 200k release test was not launched because available commit was below the unchanged 24 GiB guard.

#### Performance and Process Reflection

The continuation from VTune inspection to the final density VERIFY took about 39 minutes wall-clock (13:08-13:47 UTC). It included three 10k density runs: 253.73, 170.08, and 240.22 seconds total CTest time; the final run also required an incremental service and aggregate-test rebuild, making the build command about eight minutes by the session's bounded waits. One failed compile took 22.56 seconds. VTune had already captured a 195.717-second test and 198.647-second collection, but its CSV did not resolve source lines and no repeat was warranted after identifying the span-lifetime defect. The 10k scenario was repeated because each run exposed a different instrumentation issue and the final run added an invariant spanning all six corrected stage boundaries. The full suite was not repeated because only stage ownership and stress-test assertions changed; L11 itself remains unverified. A future iteration should profile and optimize measured resident data paths, while preserving the 24 GiB floor. No user process, worktree, staged change, or commit was altered or stopped.

#### Final Outcome

The sampler now has a stable baseline, and the six key sequential build spans close at their true boundaries. The latest 10k density VERIFY passes with complete model counts and exact source reload, and its generated artifact contains corrected stage timings. This is instrumentation and test-harness correctness, not proof that 200k fits the memory budget. L11 and the overall Program Semantic Model objective remain active pending a successful 200,000-function representative-density run with complete semantic queries, cold source reload, and paired report verification.

### Post-checkpoint L11 storage-footprint audit

#### Execution Timeline

- 2026-10-30 16:55 UTC: Confirmed commit `c5d4123c` is the clean worktree baseline and re-read the current L11 implementation, prior guarded-run evidence, and the 10k density artifact.
- 2026-10-30 16:55 UTC: Measured 27.15 GiB available commit, 10.96 GiB available physical RAM, and 10.58 GiB free on C:. An unrelated CMake/Ninja build is active in `C:\RE\wt\gta5-migration-10min\re`; it is left untouched.
- 2026-10-30 16:55 UTC: Verified L11 currently requires 24 GiB available commit plus 20 GiB temporary-volume space. The prior 200k attempt published all DFG graphs, then safely canceled during semantic construction after 586.179 seconds at 3.49 MiB below its commit floor. This is not a passing L11 run.

#### Implementation Details

The class-recovery query spill currently writes page-backed semantic rows as uncompressed fixed pages. The 10k density sample projects roughly 0.8 GB of backed fixed-table and early identity payload, while the L11 test reserves a 16 GiB logical spill budget and requires 20 GiB free space. Because the available temp volume has only 10.58 GiB, repeating L11 now would deterministically skip at preflight. The next implementation step is to add transparent lossless compression to the ephemeral page-store writer with raw-page fallback, retain the existing logical byte limits and bounded page-cache contract, and report logical/stored page bytes. Validate this through page-store round-trip/eviction tests and a refreshed 10k density run before deciding whether the dense-tier disk preflight can be safely recalibrated. The 24 GiB system-commit guard remains unchanged.

#### Problems and Resolutions

The current host cannot run the dense tier because its temporary volume is below the existing 20 GiB preflight; a previous run also reached the unchanged 24 GiB commit floor during semantic construction. No resource guard is being weakened and no unrelated user build is being stopped. The raw semantic page store is the inspected optimization target; compression savings and any resulting resource-policy adjustment are not yet measured.

#### Validation

- `git status --short` and `git log -1 --format="%h %s"`: clean baseline at `c5d4123c` before this follow-up.
- Read current plan L11 table, dense fixture guards, page-store writer/reader, and 10k performance report.
- No tests or builds were run during this audit-only checkpoint.

#### Performance and Process Reflection

This checkpoint took about 2 minutes wall-clock. Source/plan inspection and resource sampling took under 2 minutes; no build or test was launched. The shortest useful next validation is the isolated query-index spill suite, followed by the 10k density VERIFY only after the page-store change compiles. A full dense run remains deferred until measured storage and system headroom meet its unchanged safeguards.

#### Final Outcome

L11 remains open. The new worktree baseline is clean at `c5d4123c`; the immediate actionable gap is uncompressed temporary semantic-page storage, and the current resource measurements explain why another dense retry would skip or cancel. No unrelated worktree or process was modified.

### Compressed semantic fact-page spill follow-up

#### Execution Timeline

- 2026-10-30 17:10 UTC (approximate): Resumed from the committed `c5d4123c` baseline and inspected the active staged worktree. The current edits were an incomplete zlib extent writer: the writer accepted arbitrary offsets, but the reader and directory still used the old sequential-block layout.
- 2026-10-30 17:10-17:14 UTC (approximate): Replaced block-index reads with checked logical-to-physical extent lookup. Extents are sorted and validated at seal; sparse logical gaps remain zero-filled; compression and decompression scratch are each bounded to one 64 KiB extent. Added a physical-payload check against the reserved logical spill budget and renamed telemetry counters to `compressed_extent_count` / `raw_extent_count`.
- 2026-10-30 17:14-17:18 UTC (approximate): The first focused VERIFY compiled successfully and ran 17 query-index spill tests. Sixteen passed; `PublicQueriesAndSnapshotReloadRemainStorageIndependent` exposed that early occurrence-identity spill forcibly disabled page backing, contradicting the small-fixture storage-equivalence expectation.
- 2026-10-30 17:18-17:22 UTC (approximate): Temporarily honored paging unconditionally. The 17-test spill suite passed, but the first 10k density run then failed its intentional contiguous-mapping assertion after 354.68 seconds. The page cache also added avoidable work to the lookup-heavy build.
- 2026-10-30 17:22-17:31 UTC (approximate): Added a size-bounded early-identity policy: payloads up to 1 MiB honor configured page backing; larger lookup-hot directories use contiguous file mappings, with the choice and reason exposed in the spill span. Updated service/source documentation.
- 2026-10-30 17:31-17:40 UTC (approximate): The 10k density VERIFY passed in 135.24 seconds. Added fact-page compression totals to the performance artifact and required the representative fixture to prove that physical bytes are below logical bytes. Its first retry failed after 119.19 seconds because the stress span allowlist had not yet retained the new page-copy span.
- 2026-10-30 17:40-17:46 UTC (approximate): Added only the aggregate fact-page-copy span to the bounded allowlist. The final 10k VERIFY passed in 134.13 seconds and reported 361,765,936 logical spill bytes, 68,591,319 physical bytes, 293,174,617 bytes saved, 5,543 compressed extents, zero raw extents, and a 194,208-byte directory. The post-run sample was 20.21 GiB available commit and 5.92 GiB available physical RAM, below the unchanged L11 system-commit floor.

#### Implementation Details

[semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm) now writes independently compressed, at-most-64-KiB extents and a bounded logical-to-physical directory. The reader finds all extents intersecting a requested logical page, checks raw/compressed lengths, inflates only bounded payloads, and copies exact intersections; unpopulated ranges preserve the zero-filled logical-file behavior. The writer retains raw bytes when zlib would expand an extent, rejects directory overlap/out-of-range encodings before publication, and prevents accumulated physical bytes from exceeding the existing logical spill reservation. Spill spans record logical and physical payload bytes, saved bytes, compressed/raw extent counts, and directory-capacity bytes. `services/class-recovery/CMakeLists.txt` links the existing zlib package through CMake.

[class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) preserves the lookup-hot early-spill path for large identity directories while allowing page-backed early spill for directories through 1 MiB. The 10k scale fixture still receives its contiguous mapping; the small storage-equivalence fixture exercises one-page identity storage. The span records `page_backed`, `contiguous_mapping`, and `contiguous_for_lookup_cost`. The density performance artifact now aggregates the page-file-copy span and asserts measured compression savings.

#### Problems and Resolutions

The incomplete first attempt combined independently written extents with a loader that still expected a dense sequential directory. Sorted-range lookup resolved the serializer's non-monotonic logical writes. A temporary unconditional identity-paging fix made the small storage-equivalence test pass but exposed the 10k test's deliberate contiguous-mapping requirement and took 354.68 seconds before reaching that assertion. Replacing it with a documented 1 MiB size-bounded threshold restored the large lookup path while retaining small page-backed coverage. The first compression-artifact assertion also revealed that the fixture's explicit span allowlist excluded the page-copy span; adding that one aggregate span fixed capture without enabling per-query records. The final 10k VERIFY measured the compression savings. Available commit remains below 24 GiB and the previously sampled temporary volume is below the 20 GiB L11 disk preflight, so the dense 200k gate was not retried.

#### Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.* --snapshot-mode=VERIFY`: run twice. The first compiled successfully and passed 16/17 matching tests; the second passed both CTest targets and all 17 matching spill GoogleTests after small identity directories honored paging. Approximate whole-command durations were 205 and 234 seconds, mostly dependent C++ module rebuilds.
- `build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=VERIFY`: run four times. First failed after 354.68 seconds on the intentional large-identity contiguous-mapping assertion under temporary unconditional paging. After the 1 MiB threshold, the test passed in 135.24 seconds. The first metrics-collection retry failed after 119.19 seconds because the named page-copy span was omitted from the bounded capture allowlist. After adding that span, the final VERIFY passed both CTest targets; the 10k case took 134.13 seconds and generated the storage metrics above.
- Direct `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_filter=ClassRecoveryQueryIndexSpillTest.*`: passed all 17 matching spill tests in 0.298 seconds after the size-bounded page policy was compiled.
- `git -c core.whitespace=cr-at-eol diff --check`: run twice; both passed. Output contains only the repository's expected LF-to-CRLF working-copy notices. The current vcpkg manifest already lists `zlib`, and the CMake target configures/builds with `find_package(ZLIB REQUIRED)`.
- Latest density artifact: 10,000 functions, 500,000 Low P-code operations, 1,030,000 occurrences, 1,040,000 relations, zero frontiers, 105,084 ms semantic build, and 113 ms for model queries/source reload. Its 361,765,936 logical fact-page bytes occupy 68,591,319 physical bytes (81.0% saved); it records 5,543 compressed extents and 194,208 directory-capacity bytes.
- Snapshot VERIFY regenerated and verified the paired [semantic model report](../build/test-reports/class_recovery/semantic_model/TenThousandFunctionInventoryKeepsRepresentativeOperationDensity.md), [raw Global DFG report](../build/test-reports/class_recovery/global_dfg/control_flow/TenThousandFunctionInventoryKeepsRepresentativeOperationDensity.md), and [density performance artifact](../build/test-reports/class_recovery/performance/TenThousandFunctionInventoryRepresentativeDensity.performance.md).
- Latest resource sample: 18.62 GiB available commit and 5.80 GiB free physical RAM; C: has 6.44 GiB free. This does not meet the unchanged 24 GiB commit or 20 GiB temporary-volume L11 preflights. No 200k test was run.

#### Performance and Process Reflection

This continuation took about 36 minutes wall-clock (17:10-17:46 UTC, approximate). About 22 minutes were spent in build/test commands, including two dependent-module rebuilds and four density attempts; the final two density passes together took about 4.5 minutes. The remaining time covered source inspection, implementation, report/documentation updates, and analysis. Four 10k runs were necessary to validate the large-identity storage policy and then expose/repair the bounded span-capture omission; the spill suite ran twice plus one direct repeat. A future iteration should inspect scale-fixture storage assertions and span allowlists before changing a hot storage policy, then add metrics capture before the first long performance run. The full 200k gate remains resource-gated. No processes, other worktrees, or unrelated staged files were changed.

#### Final Outcome

The independent zlib extent store compiles, passes all focused spill tests, and reduces the measured 10k fixture's fact-page payload by 81.0% while retaining exact query/reload results and paired reports. The 200,000-function / 10-million-operation L11 test, full L11 report/scale review, and overall Program Semantic Model completion remain open.

### S1.4 returned-child pointer integration and report traversal

#### Task Statement

Complete the planned interprocedural returned-pointer coverage in `global-isolated-dfg`. Include an unconditional getter
that returns a pointer loaded from the parent object's `+0` slot, plus a conditional getter returning either the parent
or that child pointer. Each caller reads a payload at `+8` from the returned RAX value. Assert return resolution,
branch guards, field offsets, object separation, and traversal in both directions. Generate paired semantic-model and
raw Global DFG Markdown reports, and verify their Mermaid diagrams and snapshot stability.

#### Execution Timeline

- 2026-11-01 (continuation; exact turn start was not captured): resumed the S1.4 work in the dedicated `global-isolated-dfg`
  worktree, checked the already-running focused build, and completed the conditional-return version successfully.
- 2026-11-01: inspected both generated reports and added a third traversal origin at the caller's RAX call-effect so
  the backward diagram displays both guarded return sources, not only the child LOAD's forward route.
- 2026-11-01: added value-to-guard assertions and the test README entry. The first assertion run exposed only a mismatch
  in rendered constant spelling (`0x0` versus the resolver's `const:0:8`); corrected the expected guard fragments.
- 2026-11-01: final focused VERIFY passed. Installed the pinned report-parser dependencies and parsed all 5,894
  Mermaid diagrams across 825 reports. During this review, a fresh resource sample rose above the existing L11 floors,
  so two guarded opt-in L11 attempts were made; both safely skipped at the system-commit floor, as recorded below.

#### Implementation Details

`class_recovery_tests.cppm` now contains two paired helper fixtures: `child_pointer_return_callee`/caller and
`conditional_child_pointer_return_callee`/caller. The first maps an 8-byte pointer LOAD at parent-relative `+0` through
RAX and reads the returned pointee at `+8`. The conditional callee uses `RDX != 0` to select between returning the
loaded child pointer and returning its incoming RCX receiver. The test checks the exact resolved alternatives and
their respective `RDX == 0`/`RDX != 0` guards; it also checks that the `+0` and `+8` observations stay in separate
object groups and that no SameObject relation equates parent and child.

The paired artifacts are [S1.4 semantic model](../services/class-recovery/tests/reports/semantic_model/S1_4ReturnedChildPointerRemainsDistinct.md)
and [S1.4 raw Global DFG](../services/class-recovery/tests/reports/global_dfg/memory/S1_4ReturnedChildPointerRemainsDistinct.md).
The raw report has three traversal origins. Its third origin is the conditional caller's RAX call effect: backward
value-flow shows the two distinct return values and guards; forward value-flow follows the computed `RAX + 8` address
to the payload LOAD. The backward diagram honestly remains partial at the implicit caller-value frontier, while the
direct `resolve_call_output` query is complete. The README links these reports and explains that frontier.

#### Problems and Resolutions

The first compile after adding the fixture captured `graph` in a non-capturing helper lambda and failed with MSVC
C3493; the lambda now captures the graph by reference. A later test assertion initially expected `0x0:8`, while the
resolver's stable guard rendering is `const:0:8`; the expected substrings were corrected, and the final VERIFY passed.
The reports also revealed that a child-value origin alone did not draw the conditional self-return alternative, even
though the resolver test covered it. Starting a report traversal at the call-effect value fixed the visualization and
made both alternatives visible.

#### Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoveryInterproceduralIntegration.KeepsReturnedChildPointerSeparateFromItsParentObject --snapshot-mode=REWRITE`:
  passed after adding the third traversal origin; both CTest targets passed and the paired report snapshots were
  rewritten.
- The matching `--snapshot-mode=VERIFY` command passed after fixing guard spelling; both CTest targets passed, and
  the selected S1.4 GoogleTest case passed with snapshot verification.
- One intermediate VERIFY failed only on the newly added expected guard spelling; the loader-identity CTest passed.
  The test was corrected from `0x0:8` to `const:0:8` and rerun successfully.
- `npm ci --no-audit --no-fund` completed in 32 seconds. The pinned validator command in
  `services/class-recovery/tests/mermaid_validation` parsed **5,894 Mermaid blocks across 825 Markdown reports**,
  including the new S1.4 report; elapsed time was about 44 seconds.
- `git diff --check` passed twice; only the repository's expected LF-to-CRLF working-copy notices were emitted.
- The additional guarded L11 attempts are detailed in the following section; CTest's exit code 0 must not be read as
  a completed L11 pass because GoogleTest reported the selected disabled test as skipped.

#### Performance and Process Reflection

The S1.4 continuation took about 10 minutes wall-clock by accumulated command wait times; the resumed turn's exact start
timestamp was not recorded. Approximately 7 minutes were spent in five focused C++ build/test invocations (including
two broad incremental C++ module rebuilds), 32 seconds installing the pinned Mermaid dependencies, and 44 seconds
parsing reports; the remaining time covered source/report inspection and small code/documentation edits. The focused
test ran through both registered CTest targets each time; one intermediate VERIFY was intentionally retained in this
record because it caught a test expectation error. Full default class-recovery suites were not repeated for the
test-only scenario; the focused gtest, stable report VERIFY, paired artifact inspection, and full report-parser run
cover the changed behavior and visual output. Builds repeatedly rescanned C++ module dependencies after changing the
aggregate test module; future fixture edits should be batched before the first snapshot build to avoid duplicate
rebuilds.

#### Final Outcome

S1.4 unconditional and conditional RAX pointer returns now have focused semantic assertions and paired reports. The
report traversals show both guarded return alternatives and the caller continuation; Mermaid parsing and focused
snapshot VERIFY pass. This does not complete the overall Program Semantic Model objective. In particular, the opt-in
200,000-function/10-million-operation L11 gate and full requirement-by-requirement plan audit remain outstanding.

### L11 dense-tier guarded attempts (2026-11-01)

#### Task Statement

Run the plan's opt-in 200,000-function, 10-million-operation representative-density test and inspect its complete
semantic/raw reports and memory artifact. Preserve the existing 24 GiB available-commit floor and 20 GiB temporary
disk floor; do not lower either safety threshold to obtain a passing result.

#### Execution Timeline

- 2026-11-01: a pre-build sample showed 30,888,284,160 bytes of available commit and 65,248,382,976 bytes of free
  temporary-volume space. The opt-in REWRITE build compiled the focused executable and launched the test with
  `GTEST_ALSO_RUN_DISABLED_TESTS=1`.
- First attempt: the selected GoogleTest case ran for 601.993 seconds, then safely skipped during semantic inventory
  after 166,723 of 200,000 functions (33,277 remaining). Its last commit sample was 25,755,865,088 bytes, 13,938,688
  bytes below the 24 GiB threshold. It had handed off 8,336,150 of 10,000,000 operations.
- After cleanup, available commit rose to 29,771,186,176 bytes. The same already-built REWRITE executable was run
  directly, as the test README documents, to avoid another C++ rebuild.
- Second attempt: the selected GoogleTest case ran for 880.212 seconds, then safely skipped during node scan. Its last
  commit sample was 25,733,828,608 bytes, 35,975,168 bytes below the threshold. The test recorded 4,346,388,480 bytes
  of private-memory delta and 3,728,803,984 bytes of working-set delta; the cancellation happened before its progress
  counters were available.
- Post-run sample: 30,693,687,296 bytes of available commit and 63,727,845,376 bytes of free temporary-volume space.
  This is close to the prior attempt's effective starting headroom and does not justify another identical 15-minute
  retry while the same safety-floor behavior is expected.

#### Implementation Details

No source, test guard, or threshold was changed during either L11 attempt. The stress fixture keeps its 16 GiB
semantic spill allowance, 20 GiB temporary-volume preflight, 24 GiB system-commit floor, bounded graph publication,
and in-build cancellation callback. These guards prevented the runs from crossing into an uncontrolled memory-heavy
phase. The worktree temporary body-store directories were removed by the fixture's RAII cleanup.

#### Problems and Resolutions

The first CTest command returned exit code 0, but this was **not** a successful dense-tier test: CTest reports a
GoogleTest `SKIPPED` case as a passed CTest executable. Its log explicitly records the 166,723-function stop point.
The second direct invocation confirmed the same underlying system-commit limitation at an earlier semantic scan
stage. No L11 density report or new L11 performance artifact was generated by either skipped attempt; the existing
`TwoHundredThousandFunctionInventory.performance.md` belongs to the separate per-call-context scenario and is not
evidence for the dense 10-million-operation run. The system-memory sample is influenced by concurrent user/background
processes; none were terminated or modified.

#### Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.DISABLED_TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=REWRITE`, with `GTEST_ALSO_RUN_DISABLED_TESTS=1`: build succeeded; loader-identity CTest passed; the `class_recovery_tests` CTest executable returned success because the selected GoogleTest case was **skipped**, not passed. Full log: [LastTest.log](../build/Testing/Temporary/LastTest.log).
- `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_also_run_disabled_tests --gtest_filter=ClassRecoveryScale.DISABLED_TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity`:
  exit code 0 with one GoogleTest case **skipped** after 880.212 seconds; no L11 completion/report assertions ran.
- The unchanged test guard reports a required 25,769,803,776 bytes of available commit. Both final samples were slightly below this floor, so neither run was reported as an L11 pass.
- No dense-L11 semantic/raw report or performance artifact exists from these attempts. The existing report-parser run remains valid for the then-current 5,894 diagrams across 825 Markdown reports; no L11 Mermaid blocks were emitted.
- `git status --short` showed only the pre-existing PSM edits, S1.4 source/docs, and the paired S1.4 reports. `git diff --check` passed with only line-ending notices.

#### Performance and Process Reflection

The two guarded test executions consumed 1,482.205 seconds (24 minutes 42 seconds) of test runtime, excluding the first
REWRITE build; the second reused the existing executable and required no rebuild. Both attempts were useful to confirm
the safety callback and identify the exact stop stage, but the first produced detailed partial counts while the second
used more time and stopped before counters were captured. Repeating at the same available-commit level would add cost
without a defensible expectation of completion. The next dense run should follow a materially larger available-commit
sample and continue to use the same guards; any memory-reduction change should first be measured on a focused scale
fixture. No unrelated build or user process was stopped.

#### Final Outcome

L11 remains incomplete. The 200,000-function inventory, full 10-million-operation model, semantic/raw L11 reports,
and performance artifact have not been produced. The lower-tier 10k VERIFY remains valid, but it cannot substitute
for the required dense gate. The overall Program Semantic Model goal and its requirement-by-requirement audit remain
active.

### L11 guarded retry and plan-gate re-audit (2026-11-02)

#### Task Statement

Continue the full Program Semantic Model objective in the `global-isolated-dfg` worktree. Audit the live design-plan
gates against their current checkboxes, preserve the system-commit and temporary-disk safeguards, and use a materially
larger measured memory margin to retry the required 200,000-function/10-million-operation L11 density case. A run is
complete only if the test reaches its complete semantic model, queries, exact source reload, and paired report gates;
a guard-triggered GoogleTest skip is not a pass.

#### Execution Timeline

- 2026-11-02 01:39 UTC: confirmed the active worktree is `global-isolated-dfg`, HEAD is `c5d4123c`, and the prior
  S1.4, compressed spill, and L11 diagnostic edits remain uncommitted in this worktree.
- 2026-11-02 01:39 UTC: checked the milestone checklist. P2 explicitly leaves bounded whole-build residency and
  several cold-query/scoped-spill paths open; P4, P5, P8, P10, P11 and P12 also retain unchecked required work.
- 2026-11-02 01:39 UTC: sampled 33,957,113,856 bytes available system commit and 70,740,312,064 bytes free on the
  temporary volume. The existing L11 thresholds remain 25,769,803,776 bytes available commit and 21,474,836,480
  bytes temporary-volume space. This is about 3.1 GB more startup commit than the preceding guarded attempts.
- 2026-11-02 01:41 UTC: started a direct invocation of the already-built REWRITE test executable with its disabled-test
  flag and exact L11 filter; no additional build or snapshot-mode changes were needed.
- 2026-11-02 01:52 UTC: the invocation exited after 698.269 seconds with GoogleTest `SKIPPED`. The unchanged safety
  callback cancelled during node scan after the last available-commit sample fell to 25,297,637,376 bytes. The model
  phase reported a 10,793,443,328-byte private-memory delta and an 8,222,912,512-byte working-set delta; no completed
  function/operation counts or L11 reports were produced. Process exit code 0 is not a test pass.

#### Implementation Details

This continuation makes no implementation or guard change before the retry. The underlying L11 test remains the
same 200,000-function/50-operation fixture, uses 256-function graph batches, a bounded append-only source-body spool,
a 16 GiB semantic spill allowance, a 20 GiB temporary-volume floor, and the 24 GiB system-commit floor with in-build
cancellation. The plan-gate audit prevents this attempt from being mistaken for overall objective completion: even a
passing L11 result would leave the independently unchecked P2/P4/P5/P8/P10/P11/P12 work to audit.

#### Problems and Resolutions

The previous two L11 attempts were safely skipped by the unchanged commit guard, at 166,723 functions and during node
scan respectively. This third attempt also stopped during node scan. Its startup margin was higher, but the measured
model-phase private-memory delta was about 10.8 GB, consuming more than the available safe margin. The guarded retry
confirmed this is not a transient near-threshold fluke; another identical run is not justified until a source change
reduces peak residency or a materially larger safe memory budget is available.

#### Validation

- `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_also_run_disabled_tests --gtest_filter=ClassRecoveryScale.DISABLED_TwoHundredThousandFunctionInventoryKeepsRepresentativeOperationDensity`:
  one disabled test was selected and safely skipped after 698.269 seconds. Last sampled available commit was
  25,297,637,376 bytes, below the 25,769,803,776-byte floor. GoogleTest reported zero passed and one skipped; no L11
  density verification/report assertions ran.
- Before the run, an auxiliary resource-sampling command emitted the required resource values but ended with a
  PowerShell parameter error because this host's `Get-Date` does not support `-AsUTC`; subsequent timestamp sampling
  used `[DateTime]::UtcNow` successfully. The failed timestamp formatting did not affect the test.
- A post-exit sample confirmed the test process terminated and available commit returned to 35,810,885,632 bytes.
- The run emitted one `otlp_http_client.cc:273` exporter warning; it did not fail the test or change its guarded
  outcome. This run produced no new L11 reports or performance artifact.
- Source investigation and a memory-focused validation plan are next; no source or guard changes were made in this
  retry.

#### Performance and Process Reflection

This re-audit and start-up sampling took about 2 minutes wall-clock, and the guarded test took 698.269 seconds
(11 minutes 38 seconds); no compile time was incurred because the existing filtered REWRITE executable was reused.
The additional test attempt was justified by a materially larger startup margin but again stopped at the safe floor.
This confirmed that the next useful action is measuring and reducing node-scan/model residency, not another identical
retry. No full suite was run; the focused L11 test is the only validation performed in this continuation.

#### Final Outcome

The guarded L11 retry did not pass: it was skipped during node scan by the system-commit guard, so no full-scale model,
exact reload, density assertions, or L11 reports exist yet. The full Program Semantic Model goal remains active, and
P2/P4/P5/P8/P10/P11/P12 remain unproven by current evidence. The next action is focused source-level accounting of
node-scan allocations and a measured residency reduction before any further L11 attempt.

### Exact identity-row reservation follow-up (2026-11-02)

#### Task Statement

Continue the full Program Semantic Model objective only in the `global-isolated-dfg` worktree. Diagnose the L11
node-scan memory peak and implement a bounded, evidence-driven residency improvement without weakening its 24 GiB
available-commit or 20 GiB temporary-disk safeguards. Add focused assertions and diagnostics, regenerate any affected
reports, and rerun L11 only after focused validation establishes that the change is safe and relevant.

#### Execution Timeline

- 2026-11-02 01:52 UTC: recorded the third guarded L11 skip. It stopped during durable node-identity scan with a
  10,793,443,328-byte private-memory delta, after 698.269 seconds.
- 2026-11-02: inspected the identity scan, `SemanticNodeIndexTable`, current 10k density performance artifact, and
  report. The identity row count is already known exactly from graph handoff, but the table grew one row at a time
  through a geometrically expanding vector. The scan cancellation previously exposed no occurrence/table capacity
  values, so the measured stop could not distinguish fixed rows, text, and collision scratch.
- 2026-11-02: changed the identity scan to reserve fixed rows using the accepted handoff's exact occurrence count,
  record its strategy/capacity in the identity span, and attach scan progress plus row/text/collision capacities to
  guarded cancellation telemetry.
- 2026-11-02: extended the representative-density stress fixture to assert the exact count/strategy and print these
  capacities on a guarded L11 skip; updated the source/tests READMEs.
- 2026-11-02 02:04 UTC: focused VERIFY build completed successfully. The selected 10k density test and loader-identity
  CTest entries passed 2/2; the density case took 201.68 seconds.
- 2026-11-02: regenerated semantic and raw Global DFG density reports matched their checked-in snapshots byte for
  byte. Mermaid validation parsed 5,894 diagrams across 825 Markdown files. The performance artifact records the
  exact reservation of 1,030,000 rows / 65,920,000 bytes.
- 2026-11-02 02:05 UTC: sampled 33,947,475,968 bytes of available commit and 69,979,746,304 bytes free on the
  temporary volume. Started the exact guarded L11 retry using the just-built executable; both existing safety floors
  remain unchanged.
- 2026-11-02 02:07 UTC: the retry was safely skipped before semantic build during Global DFG publication, after
  57,344 functions and 118.128 seconds. The last guard sample was 25,756,119,040 available-commit bytes. A later
  system sample showed 24,252,313,600 bytes available; a read-only process sample showed a concurrent
  `analyzer_cli` process with about 9.25 GiB private memory. The user process was not modified. This skip gives no
  evidence about the identity-row reservation.

#### Implementation Details

- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) now reserves only the
  already-bounded exact number of fixed identity rows before scanning. It reports the reserved count, byte capacity,
  and strategy, and emits cancellation-stage progress for completed functions, scanned operations/values/rows,
  occurrence row and text capacities, collision-index capacity, and estimated detached-graph payload.
- [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm) now checks
  the selected identity-row reservation strategy against the actual published operation/value count and includes
  identity-table measurements in the 200k safety-skip diagnostic. A separate graph-publication guard skip now also
  records process high-water deltas, graph counts, and compressed body-store sizes. That latest diagnostic edit has
  not yet been compiled or run.
- [src/README.md](../services/class-recovery/src/README.md) and
  [tests/README.md](../services/class-recovery/tests/README.md) explain the measured scope and explicitly leave the
  text arena and corpus-sized `FunctionWorkGraphProjection` residency as separate unresolved costs.

#### Problems and Resolutions

- The L11 skip diagnostics originally printed `-1` for operation/value counts because the test read only the graph
  handoff span, while cancellation occurred later in identity scanning. Added identity-span counters rather than
  inferring scan progress from the completed handoff.
- An auxiliary resource-sampling command used unsupported `Get-Date -AsUTC` on this PowerShell host and returned a
  parameter error after printing the other resource values. Subsequent samples used `[DateTime]::UtcNow`; no test or
  source operation depended on the failed formatter.
- Exact row preallocation addresses only fixed-row geometric slack and its resize overlap. It does not claim to solve
  canonical text growth, graph-projection corpus residency, or later semantic fact staging.

#### Validation

- `git diff --check`: passed; only Git's existing LF-to-CRLF working-copy notices were printed.
- `build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=VERIFY`:
  build succeeded; CTest passed 2/2 entries, including the selected 10k density case and loader-identity test. The
  selected test took 201.68 seconds and regenerated the performance artifact and paired reports under
  `build/test-reports/class_recovery`.
- `node validate_mermaid_reports.mjs ..\..\..\..\build\test-reports\class_recovery ..\reports ..\..\..\global_dfg\tests\reports ..\..\..\global_dfg\tests\simple_class_recovery\reports`:
  parsed 5,894 Mermaid diagrams across 825 Markdown reports.
- SHA-256 comparison of regenerated 10k semantic and raw Global DFG reports against their checked-in snapshots:
  both pairs are identical. The performance artifact shows 1,030,000 reserved identity rows and exactly 65,920,000
  bytes of row capacity; the source row-count assertion passed.
- The guarded L11 retry ended as GoogleTest `SKIPPED` before semantic build, during Global DFG publication after
  57,344 functions. Its last guard sample was 25,756,119,040 bytes, below the 25,769,803,776-byte floor. The
  post-test sample was 24,252,313,600 available bytes, and a concurrent non-test `analyzer_cli` process had about
  9.25 GiB private memory. The temporary volume still had 66,693,267,456 bytes free. The identity scan was never
  entered, so the retry does not validate the new reservation at L11. No other process was stopped or changed.

#### Performance and Process Reflection

The third L11 test itself took 698.269 seconds (11 minutes 38 seconds) and reused the existing executable. Source
inspection and targeted telemetry edits took about 12 minutes of wall-clock time. The focused VERIFY rebuild and
test took about 6 minutes wall-clock, of which CTest reported 202.42 seconds including loader-identity; no unrelated
full suite was run. Mermaid validation took about 44 seconds and parsed the full configured report roots once. The
The exact-row L11 retry stopped in 118.128 seconds before the modified identity stage because another process was using
about 9.25 GiB private memory; no 12-minute semantic build was reached. Do not repeat until the measured available
commit has recovered with a stable margin. No agent, worktree, or rebase conflicts occurred; all edits remain in the
requested isolated worktree.

#### Final Outcome

This follow-up is in progress. The exact reservation change compiled and passed the focused 10k density VERIFY. The
L11 retry was skipped before semantic build during Global DFG publication after 57,344 functions and 118.128
seconds. Its final guard sample was 25,756,119,040 bytes, below the 25,769,803,776-byte floor. A post-test system
sample found 24,252,313,600 bytes of available commit and a concurrent `analyzer_cli` process using about 9.25 GiB
private memory; no user process was changed. The row-reservation change therefore remains unmeasured at L11. Do not
retry until available commit recovers with adequate stable margin. The overall PSM objective and L11 remain incomplete.

### Identity collision scratch compaction follow-up (2026-11-02)

#### Task Statement

Continue P2/P10 work in the `global-isolated-dfg` worktree. Reduce the temporary identity-collision index's peak and
post-scan residency without weakening exact anchor ordering or duplicate detection. Preserve complete identity strings
as the source of truth, add focused unit and density assertions, run them in snapshot VERIFY mode, and defer L11 unless
system headroom is sufficient for the existing safety floor.

#### Execution Timeline

- 2026-11-02: rechecked the exact worktree, open P2/P10/L11 plan gates, and system resources. Initially a concurrent
  `analyzer_cli` process held about 12.1 GiB private memory and available physical memory was about 6.9 GiB; no build
  was started in that state.
- 2026-11-02: after the process exited and memory recovered, added an explicit release of the per-occurrence anchor
  prefix scratch immediately after graph-only duplicate validation. The ordered 32-bit handles remain available for
  the later graph-to-symbolic-entry merge.
- 2026-11-02: reduced each captured lexical key from 64 to 32 bits. Equal prefixes still fall back to exact full-anchor
  string comparison, so digest prefixes remain a sorting accelerator rather than an identity/equality decision.
- 2026-11-02: added a unit test for scratch release and handle-order preservation, plus density-test span assertions for
  prefix bytes, released bytes, and retained handle capacity. Updated service/test READMEs and the P2/P10 plan history.
- 2026-11-02: ran the focused snapshot VERIFY command twice: once for the 64-bit release implementation and again for
  the final 32-bit implementation. The final run passed all six selected GoogleTests and both CTest entries.
- 2026-11-02: compared the generated semantic and raw Global DFG report snapshots using their explicit category paths;
  both pairs matched byte-for-byte. The initial comparison had selected the wrong source report because both categories
  contain the same basename; correcting the paths resolved the apparent mismatch.

#### Implementation Details

- [semantic_node_identity_collision_index.cppm](../services/class-recovery/src/semantic_node_identity_collision_index.cppm)
  stores one `uint32_t` lexical key per graph node. The first 32 digest bits preserve lexical prefix ordering; any tied
  keys are ordered by exact stable-anchor bytes. After `first_duplicate` succeeds,
  `release_anchor_prefix_scratch()` frees the prefix vector while retaining the sorted occurrence handles.
- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) emits peak collision-index
  capacity, prefix capacity/released bytes, retained handle capacity, and the key strategy in the identity-sort span
  and structured log.
- [class_recovery_identity_collision_tests.cppm](../services/class-recovery/tests/class_recovery_identity_collision_tests.cppm)
  verifies exact tie comparison, no lost handle ordering after release, and the expected scratch-capacity accounting.
- [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm) asserts the
  emitted 10k density metrics: one 32-bit key per graph node before sorting, the same key payload released after the
  duplicate audit, and one retained 32-bit merge handle per graph node.
- The reduced prefix array saves about 4 bytes per graph node during node scanning; releasing it saves another 4 bytes
  after the scan. At 20 million graph nodes, each phase accounts for roughly 76.3 MiB. This is a bounded scratch
  reduction, not a whole-build memory bound.

#### Problems and Resolutions

- The first report-hash script selected the first same-named report under the entire reports tree, pairing the generated
  semantic report with the raw Global DFG snapshot. It reported a false mismatch. The follow-up selected each explicit
  `semantic_model` and `global_dfg/control_flow` path; both SHA-256 pairs then matched exactly.
- The 32-bit lexical key creates more prefix ties than the previous 64-bit key. Exact anchor comparison remains the
  tie-breaker, and both the near-collision unit fixture and the 10k density integration assertion pass; no equality or
  durable identity semantics use the truncated key.
- L11 was not retried. After focused validation, available commit was 33,506,369,536 bytes, about 7.7 GB above its
  25,769,803,776-byte floor. Earlier dense attempts consumed more than that margin before completing the model, so this
  sample is insufficient evidence for another full-duration run.

#### Validation

- Command, run twice from `services/class-recovery`:
  `build.bat class_recovery --test --gtest_filter=ClassRecoveryIdentityCollisionIndex.*:ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=VERIFY`.
- Final run: build succeeded; five `ClassRecoveryIdentityCollisionIndex` tests and the 10k/500k representative-density
  test passed (6 GoogleTests total). CTest passed 2/2 entries; the density case took 187.21 seconds and loader identity
  took 0.08 seconds. The earlier 64-bit version also passed 2/2; its density case took 161.07 seconds. The different
  wall times are machine samples and do not establish a speed regression or improvement.
- Explicit SHA-256 comparison passed for both generated 10k snapshots: semantic model and raw Global DFG reports each
  match their same-category checked-in source file. Snapshot VERIFY also passed.
- `git diff --check` passed. Git printed only its existing LF-to-CRLF working-copy notices.
- The final 10k artifact records a 1,030,000-row exact identity reservation (65,920,000 bytes), a 1,027,620,864-byte
  semantic-build private-memory delta, and a 1,137,127,424-byte working-set delta. The identity scratch assertions
  independently verify 4 bytes per node before and after release. These machine samples do not establish a causal
  whole-build memory reduction.

#### Performance and Process Reflection

This continuation took about 25 minutes wall-clock, estimated from the UTC task timeline. The two focused build/VERIFY
commands took approximately 6 minutes 57 seconds and 5 minutes 54 seconds each, including CMake reconfiguration,
module compilation, and CTest; the selected density tests took 161.07 and 187.21 seconds respectively. Five unit tests
ran in effectively zero reported time per test in the final pass. Source inspection and edits took roughly 10 minutes;
the remaining time was build/test execution and output review. Running twice was justified because the first verified
release behavior but subsequent source analysis showed that a 32-bit prefix could also reduce scan-time residency.
Mermaid validation was not repeated because neither report source nor diagram syntax changed; both generated snapshots
were compared directly. No agent, worktree, or rebase conflicts occurred.

#### Final Outcome

The identity-collision index now retains half as many prefix bytes during scanning and frees all prefix storage as soon
as exact graph-only duplicate validation completes. Exact full-anchor comparisons and sorted merge handles remain
intact. The new unit and density assertions compile and pass in VERIFY, and both paired report snapshots remain
unchanged. This is a measured data-structure reduction only: it does not establish a whole-build residency bound or
complete P2/P10/L11. L11 remains deferred until a stable commit margin can cover its previous measured peak plus the
24 GiB floor; the active PSM objective remains incomplete.

### Compact P-code descriptor handles continuation (2026-11-02)

#### Execution Timeline

- 2026-11-02: Continued the L11 projection-residency work in the `global-isolated-dfg` worktree. Replaced per-operation output, input-range, and memory-space pointers with checked 32-bit handles. Reworked source/projection adapters so identity fingerprints, unique-space normalization, and operand-storage lookup resolve the exact same descriptors. Added a compile-time descriptor-row size invariant and strengthened density assertions to require both compact-address and compact-handle savings.
- 2026-11-02: Updated the class-recovery source/test READMEs and the design-plan history after confirming the generated x64 artifact's row-size and large-operation-count estimate. The measured 112-to-96-byte row reduction adds 160,000,000 fixed row bytes of savings at 10 million operations before graph-level pool-owner overhead.

#### Implementation Details

- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) now stores output descriptors and input-range descriptors in graph-owned sparse directories. P-code memory-space indices resolve through the existing build-scoped stable address-space pool. Invalid or absent handles are distinguished using a reserved `UINT32_MAX` sentinel; directory construction rejects counts that cannot be represented. Canonical Global DFG operation storage and identity semantics remain intact.
- [class_recovery_stress_tests.cppm](../services/class-recovery/tests/class_recovery_stress_tests.cppm) increases the minimum operation-row reduction required by the representative-density checks, so regressions that restore pointer-width fields are detected.
- [README.md](../services/class-recovery/src/README.md), [tests/README.md](../services/class-recovery/tests/README.md), and [RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) describe the storage layout and record its focused validation.

#### Problems and Resolutions

- The first build preflight observed an active `analyzer_cli` process using about 12.9 GiB of private memory, with roughly 4 GiB physical memory available and commit headroom below the existing L11 threshold. The process was left untouched. It later exited naturally; a fresh preflight showed 16.5 GB physical and 33.5 GB commit available, and the focused build was run with the existing L11 guard unchanged.
- The first compilation failed because an assumed 16-byte descriptor-struct size did not match the actual MSVC layout. The assertion was relaxed to the meaningful 24-byte compactness bound; density telemetry then confirmed the whole projected operation row is 96 bytes. Documentation and the scale estimate were updated to the observed value.
- The requested worktree had no staged entries despite the earlier message saying the changes were staged. After verification, the eight modified tracked files belonging to this task were staged explicitly; no generated build artifacts or unrelated files were included.

#### Validation

- `git diff --check` passed after the descriptor-handle edits; Git emitted only the existing LF-to-CRLF working-copy notices.
- Command run twice: `build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity:ClassRecoveryAbiIntegration.PartialEaxWritesAndTruncatedAddressesRemainQualified --snapshot-mode=VERIFY`. The first build stopped in about 35 seconds at the incorrect exact-size static assertion. The corrected run rebuilt the service and stress modules, passed both selected GoogleTests through CTest (2/2 targets; density 126.02 seconds, loader identity 0.08 seconds), and completed in about 220 seconds including incremental compilation. VERIFY passed for the generated report snapshots. The final density artifact records source/projected operation rows of 288/96 bytes and fixed-row reduction of 96,000,000 bytes over 500,000 operations.
- Ran `build.bat class_recovery --test --gtest_filter=ClassRecoveryIdentityCollisionIndex.* --snapshot-mode=VERIFY` after the density build. The build was up to date; CTest passed 2/2 targets in 0.15 seconds, including all five selected identity-collision tests.
- The five identity-collision unit tests were not included in this follow-up command; they passed in the preceding focused run documented above. The broader class-recovery suite and full 200k L11 case were not run.

#### Performance and Process Reflection

- This continuation's focused rebuild+VERIFY took about 220 seconds; the selected density test took 126.02 seconds. The first short failed build cost about 35 seconds and exposed only the overly strict compile-time layout assumption. The density case ran once after correction; the initial invocation failed before tests started. The identity-only check took 2.6 seconds wall-clock including wrapper setup. The external analyzer process exited naturally and was not terminated. Reusing the existing density workload and row telemetry provided fast feedback without another large fixture.
- The 200k L11 case remains inappropriate until available commit headroom has substantially more margin above the unchanged 24 GiB floor.

#### Final Outcome

The pointer-to-index refactor and corresponding test/documentation updates pass the focused density+ABI VERIFY and identity-collision tests. The 96-byte row result is measured for this build, but no whole-build residency bound is claimed. A task-only checkpoint commit containing the reviewed source, tests, plan, and execution report was created in the requested worktree. Do not treat P2, P10, L11, or the overall PSM implementation objective as complete.

### P10 external effect contract storage continuation (2026-11-02)

#### Execution Timeline

- 2026-11-02: Continued only in `C:\RE\wt\global-isolated-dfg\re` on `re/global-isolated-dfg`. Replaced the two model-owned vectors of external lifetime/no-write contract objects with fixed-width rows and compact UTF-8 text arenas; connected both families to the shared spill/cache path and snapshot copy-in.
- 2026-11-02: Added `ExternalEffectContractsUseBoundedFactPages`, covering 16-byte pages, a one-frame cache, eviction-safe owning reads, contiguous-backed opt-out, per-family span attributes, and temporary-file cleanup. Tightened append behavior to reserve the row and text segments before writing either, and added a fixed-row size bound plus overflow-safe payload accounting.
- 2026-11-02: Updated Core and service navigation docs, the spill-test catalog, and the P10 design history. Rebuilt and re-ran the focused spill suite and existing lifetime/no-write contract integration cases.

#### Implementation Details

- [class_recovery.cppm](../core/contracts/class_recovery.cppm) defines `SemanticExternalEffectContractTable<Contract>` with a trivially copyable row, two checked 32-bit text ranges, selected-value reads, and a copy-out forward iterator. Each row is at most 32 bytes; the canonical snapshot representation remains an array of contract objects.
- [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm) adds the default-on `page_back_external_effect_contracts` policy. It pages both row and text segments for lifetime and no-write contracts, keeps the contiguous mapping opt-out, and emits separate authoritative row/payload and page-backed byte metrics in spans and structured summary logs.
- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) canonicalizes provider inputs before compact insertion and includes contract-table resident capacity in model accounting. [semantic_snapshot_codec.cppm](../services/class-recovery/src/semantic_snapshot_codec.cppm) re-encodes decoded contract values into the compact arenas without changing the portable schema.
- [class_recovery_query_index_spill_indirect_tests.cppm](../services/class-recovery/tests/class_recovery_query_index_spill_indirect_tests.cppm) checks paging/eviction, exact content reconstruction, mapped storage, telemetry, and cleanup. Existing `AppliesExternalLifetimeEffectContracts` and `ExternalMemoryNoWriteContractPreservesAndExportsCurrentState` additionally cover both effect types through service behavior and snapshot round-trip.
- [Core contract README](../core/contracts/README.md), [service source README](../services/class-recovery/src/README.md), [test README](../services/class-recovery/tests/README.md), and [design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) now describe this family.

#### Problems and Resolutions

- The first direct execution targeted `class_recovery_tests.exe`, which does not contain the standalone spill suite; it correctly reported zero matching tests. CTest inventory identified the separate `class_recovery_query_index_spill_tests.exe`; the new case was then run directly and through its registered target.
- A direct `cmake --build` invocation lacked the Visual Studio developer environment and failed to find the standard header `cstddef`. The repository `build.bat class_recovery_spill` wrapper initialized MSVC correctly and compiled/passed the target.
- One wrapper configure/build emitted CMake module-location disagreement diagnostics for generated `.ifc`/synthetic `.bmi` aliases, but Ninja continued, linked the target, and CTest passed. The subsequent focused rebuild and no-op verification did not reproduce the diagnostic. No source failure remains identified from that message.
- The first class-recovery build mode intentionally omits the standalone spill executable. Validation was corrected to run the dedicated `class_recovery_spill` mode, and the exact GoogleTest invocation was confirmed to run one test rather than zero.

#### Validation

- `git diff --check` passed; Git reported only its existing LF-to-CRLF working-copy notices.
- `build.bat class_recovery_spill --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.ExternalEffectContractsUseBoundedFactPages --snapshot-mode=VERIFY` passed 1/1 CTest target after the final table implementation. Direct execution of the same executable reported 1 GoogleTest passed.
- `build.bat class_recovery_spill --test --snapshot-mode=VERIFY` passed the entire standalone spill target (all six test cases in that executable) after the final code changes.
- `build.bat class_recovery --test --gtest_filter=ClassRecoveryDispatchIntegration.AppliesExternalLifetimeEffectContracts:ClassRecoveryMemoryStateIntegration.ExternalMemoryNoWriteContractPreservesAndExportsCurrentState --snapshot-mode=VERIFY` passed 2/2 registered CTest targets; direct execution confirmed both selected GoogleTests passed against the rebuilt executable. These cases cover the two compact contract families and their service/snapshot behavior.
- The initial broad rebuild caused by the exported Core table type took about 7 minutes 20 seconds. The final focused spill rebuild took about 69 seconds and the final class-recovery test relink took about 2 minutes 50 seconds; no full-suite or 200k L11 run was attempted for this storage-family change.

#### Performance and Process Reflection

- This continuation took approximately 18 minutes wall-clock. Estimated active time: about 4 minutes inspecting call sites, spill policy and build target selection; about 3 minutes implementing and documenting the change; and about 11 minutes compiling/running focused checks. The first Core-interface rebuild took roughly 7 minutes 20 seconds; the later focused rebuilds took about 69 and 170 seconds; all test execution itself was under two seconds per selected target. Two small failed attempts (wrong executable selection and direct CMake without MSVC setup) together cost under one second and were immediately corrected. The CMake module-alias diagnostic appeared once in a successful wrapper run and did not recur. No agent, worktree, merge, or rebase conflicts occurred.
- The decision to rebuild separate `class_recovery_spill` and `class_recovery` modes was driven by the repository's separate CTest executables. A faster workflow would have checked the CMake target inventory before the first wrapper run; the initial command unnecessarily rebuilt the aggregate class-recovery tests before the spill-specific target was selected.

#### Final Outcome

External lifetime and exact no-write contracts now use compact, pageable model storage and retain their existing serialized/API values at owning read boundaries. Focused spill, service, memory-state, and snapshot checks pass. This work does not establish whole-model memory bounds, deduplicate identical address-space strings across contract rows, close the broader P10 fact-family matrix, or complete the 200k L11 gate; the overall PSM objective remains active.

### 2026-11-02 P10 external-contract canonicalization staging

#### Execution Timeline

- 2026-11-02: Reconfirmed the active checkout is `C:\RE\wt\global-isolated-dfg\re`, branch `re/global-isolated-dfg`; no primary-checkout files were used.
- 2026-11-02: Replaced owning contract-vector copies used for canonical sorting with sorted ordinals into the immutable build-policy vectors. Added a scoped handoff span/log and an integration assertion for provider-order independence, canonical model rows, stable model identity, and metrics.
- 2026-11-02: Focused VERIFY passed after one test-only capture error was corrected. The existing paired report snapshots stayed unchanged and verified.

#### Implementation Details

- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) defines one generic comparator over lifetime/no-write policy contracts and uses non-owning `size_t` ordinals for overlay identity ordering and compact model-row insertion. It releases the ordinal capacity immediately after insertion. The scoped `class_recovery.external_effect_contract_handoff` span and required lifecycle log report both family counts, ordinal capacity, compact row/text payload, release bytes, and the selected strategy.
- [class_recovery_dispatch_integration_tests.cppm](../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm) supplies two deliberately out-of-order contracts per family, reverses both input vectors, verifies canonical reads and stable model identity, and checks the handoff span and log.
- [service README](../services/class-recovery/src/README.md), [test README](../services/class-recovery/tests/README.md), and [design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) record the behavior and the still-open whole-model P10/L11 gates.

#### Problems and Resolutions

- The first focused build failed while compiling the new telemetry assertion: its predicate read `ordered_contract_model` without capturing it. The production service module had compiled successfully. Added the explicit reference capture and reran the focused build twice, including after strengthening byte-metric assertions; both runs passed.
- The first failed build took about 186 seconds while Ninja completed unrelated dependent objects before stopping. This was a test source error, not an environment or build-tool failure.

#### Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoveryDispatchIntegration.AppliesExternalLifetimeEffectContracts --snapshot-mode=VERIFY` was run three times: first run failed at test compilation because of the missing lambda capture; the second passed 2/2 registered CTest targets (9.66 seconds reported total test time); the final run passed 2/2 (0.27 seconds). Snapshot VERIFY included the paired-report validator.
- `build\\services\\class-recovery\\tests\\class_recovery_tests.exe --gtest_filter=ClassRecoveryDispatchIntegration.AppliesExternalLifetimeEffectContracts` was run twice; each run executed exactly one GoogleTest and passed (85 ms, then 49 ms).
- `git diff --check` passed. Git printed only the repository's existing LF-to-CRLF working-copy notices.
- No full Class Recovery suite or 200k L11 run was made: this change is localized to contract ordering/handoff, and the focused integration verifies both contract families, snapshot/report verification, and telemetry without repeating the multi-minute broad suite. L11's memory/disk preflight remains a separate release gate.

#### Performance and Process Reflection

- This continuation took approximately 12 minutes wall-clock by estimate. About 5 minutes were spent inspecting the call sites and editing code/tests/docs; about 5 minutes were spent waiting on three wrapper builds (approximately 186, 78, and 37 seconds); direct GoogleTest execution and diff checks took under 2 seconds. The first test build failure consumed the first 186-second build; the compiler diagnostic immediately identified the omitted capture. No retries due to setup, worktree conflicts, or external services occurred. Checking lambda captures before the first wrapper build would have avoided that one failed build; the remaining focused rerun was needed after the final metric assertions.

#### Final Outcome

- The build no longer retains a second full set of string-owning lifetime/no-write contracts solely to sort rows. Temporary canonicalization uses O(N) ordinal storage and O(N log N) comparisons, rather than duplicating each full contract/string payload. Canonical order, model identity, snapshot/report behavior, and telemetry assertions pass.
- P10 whole-build peak residency, full fact-family working-set control, source-body eviction equivalence, and L11's guarded 200k representative-density run remain open; the overall Program Semantic Model objective is not complete.

### 2026-11-02 P10 external-contract lookup-directory residency

#### Execution Timeline

- 2026-11-02: Confirmed the active worktree and branch are `C:\RE\wt\global-isolated-dfg\re` / `re/global-isolated-dfg`; no primary-checkout files were touched.
- 2026-11-02: Replaced copied-address maps and copied-ID sets for external lifetime/no-write contracts with sorted provider ordinals. Reused these directories for unique-ID validation, exact-target uniqueness, no-write overlay ownership, canonical row insertion, and lifetime-effect lookup.
- 2026-11-02: Kept lifetime ordinals alive through both lifetime-effect lookup passes after identifying that those passes occur later than compact-row handoff. Released no-write ordinals after row insertion and lifetime ordinals after per-operation CFG epoch assignment; added telemetry and lifecycle logs with each directory's last consumer.
- 2026-11-02: Added duplicate-ID coverage for both contract families, duplicate no-write-target coverage, and assertions for handoff/last-consumer telemetry. Updated module docs and the P10 design history.

#### Implementation Details

- [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm) sorts each provider vector's ordinals by contract ID to validate uniqueness, then by `(address-space name, target offset, contract ID)` to validate target uniqueness and establish canonical order. Exact-target lookups use `std::lower_bound` over the same sorted ordinals. This removes `std::map<Address, ...>`/`std::set<std::string>` copies and their tree-node allocations while keeping lifetime lookup available through its actual final consumer.
- [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm) adds checks for duplicate IDs in both families and duplicate no-write target addresses. [class_recovery_dispatch_integration_tests.cppm](../services/class-recovery/tests/class_recovery_dispatch_integration_tests.cppm) checks that no-write ordinals are released at handoff, lifetime ordinals remain until the epoch pass, and the later release reports its consumer and zero remaining bytes.
- [Service README](../services/class-recovery/src/README.md), [test README](../services/class-recovery/tests/README.md), and [design plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md) now explain validation ordering and release timing.

#### Problems and Resolutions

- The first focused build failed after about 22 seconds because MSVC's `std::ranges::lower_bound` concept required a comparator valid in both directions for a tuple and an ordinal, while the heterogeneous lookup only needs element-to-key ordering. Replaced it with iterator-based `std::lower_bound`; the production module and all dependent modules then built successfully.
- During code review, found that the previous immediate handoff release point precedes later lifetime-effect lookup passes. Kept the lifetime ordinal vector until the last per-operation epoch assignment rather than using a freed directory; no-write ordinals have no later consumers and still release at handoff.
- A combined final status/timestamp command used `Get-Date -AsUTC`, which this PowerShell version does not support. The Git status portion completed; UTC time was read from the clock tool instead. This was a tooling-command error and did not affect source or validation.

#### Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoveryDispatchIntegration.AppliesExternalLifetimeEffectContracts:ClassRecoveryServiceTest.RejectsDuplicateExternalLifetimeEffectTargets:ClassRecoveryServiceTest.RejectsDuplicateExternalEffectContractIds:ClassRecoveryServiceTest.RejectsDuplicateExternalMemoryNoWriteTargets --snapshot-mode=VERIFY` was run three times: the first run stopped during production compilation with the ranges-concept error; the corrected run completed its incremental build in about 197 seconds; after adding the no-write release-boundary assertion, a final rebuild completed in about 203 seconds. Both successful CTest runs passed 2/2 registered targets and verified the integration's paired report snapshots.
- Directly ran the same GoogleTest filter twice using `build\services\class-recovery\tests\class_recovery_tests.exe`; all four GoogleTests passed in 69 ms and 78 ms. The final invocation printed one OpenTelemetry OTLP SDK exporter warning while captured spans/log assertions still passed; this is recorded as an environment-level exporter diagnostic, not a test failure.
- Directly ran `ClassRecoveryMemoryStateIntegration.ExternalMemoryNoWriteContractPreservesAndExportsCurrentState`; its exact no-write contract/overlay integration passed in 29 ms.
- `git diff --check` passed; Git emitted only the repository's existing LF-to-CRLF notices. The broad class-recovery suite and guarded L11 200k workload were not run because this change is localized to contract directories and L11 remains gated by system resources.

#### Performance and Process Reflection

- This continuation took approximately 17 minutes wall-clock by estimate. Around 6 minutes went to source/test inspection and edits; roughly 7 minutes were spent waiting on the three wrapper invocations (about 22 seconds for the failed compile, 197 seconds for the first successful build, and 203 seconds for the final telemetry-assertion rebuild); direct tests, diff validation, and the unsupported timestamp command took under one second. Each wrapper invocation was started once; the command runner required several 30-second output windows per long build. No worktree conflicts, rebases, or parallel-agent activity occurred. A small compiler probe for the standard-library overload before the first module build would have prevented the single failed compile.

#### Final Outcome

- Contract validation, target search, overlay ownership, and canonical handoff now share compact non-owning ordinal directories. The no-write directory is released after handoff; the lifetime directory is released after its last exact lookup, with explicit span/log accounting. Duplicate and behavior regressions pass.
- This optimization closes only one contract-staging residency issue. P2 whole-build residency, the broader P10 family and page-working-set gates, source-body eviction equivalence, and L11's guarded 200k density validation remain open; the active Program Semantic Model goal is incomplete.

### 2026-11-02 broad VERIFY snapshot review

#### Execution Timeline

- 2026-11-02: Reconfirmed that all work is in `C:\RE\wt\global-isolated-dfg\re` on `re/global-isolated-dfg`.
- 2026-11-02: Audited the broad Class Recovery VERIFY failure. The executable ran 303 GoogleTests; 247 passed, one explicitly skipped test remained skipped, and 55 failed only at paired Markdown snapshot comparisons. The registered Mermaid report validator passed.
- 2026-11-02: Compared generated artifacts against the corresponding source reports, reviewed the remaining sampled-content changes, refreshed 127 snapshots from the reports generated by the current test run, and verified that all three representative report-producing tests pass.
- 2026-11-02: Fixed the one report's extra terminal blank line by enabling the report helper's existing trim option; the focused wrapper rebuilt the test module and passed.

#### Implementation Details

- Refreshed 127 paired Global DFG and semantic-model report snapshots from the current VERIFY-generated artifacts. The changes reflect the current model identity and deterministic type-evidence ordering, updated bounded samples, and a final-newline correction. The full generated Mermaid report set had already passed `class_recovery_mermaid_validation` during the broad run.
- The broad report comparison initially found 109 mismatching source snapshots among 297 artifacts from the early run window. A normalized review showed that 105 of those differed only by model identity and type-evidence row order; the four residual files were inspected individually and contained bounded-report sample changes or a terminal blank-line difference, rather than malformed diagrams or failed model assertions. Later reports from that same test run and focused reruns accounted for the remaining snapshot changes.
- No analyzer source was changed in response to this snapshot-only failure. The generated reports are now the checked-in baselines for the already-executed current implementation.

### 2026-11-02 P2/P10 compact call-effect identity handoff

#### Task Statement

Reduce duplicate call-site string storage in the Class Recovery detached graph projection while preserving exact interprocedural argument/return resolution. Reuse existing Global DFG identity structures where possible, keep malformed unmatched identities safe, align memory preflight estimates with the actual projection, add OTel span/log observability and regression assertions, and update module/test/design documentation.

#### Execution Timeline

- 2026-11-02 04:35-04:40 UTC (approximate): Inspected the pending detached-projection changes and confirmed generated `call_effect` values carried one owning call-site string each even though the same identity was already owned by a call-boundary row. Added borrowed boundary-ID references, a conservative unmatched fallback, aggregate byte/reference telemetry, and a repeated-callsite regression. The initial focused VERIFY build passed.
- 2026-11-02 04:40-04:47 UTC (approximate): Removed the temporary function-sized lookup map in favor of Global DFG's existing `call_site_index`, aligned the projection preflight estimate with fallback-only copies, and added the strategy assertion. Rebuilt and directly ran the focused regression successfully.
- 2026-11-02 04:47-04:50 UTC (approximate): Added span/log metric-parity assertions, synchronized service/test READMEs and the design history, then ran final focused VERIFY and direct GoogleTest checks.

#### Implementation Details

- In [class_recovery_service.cppm](../services/class-recovery/src/class_recovery_service.cppm), each projected call effect now points to the matching ID string in its graph-owned `call_boundaries` vector. The source graph's preexisting `call_site_index` supplies the stable row ordinal; no second function-sized identity map is built. Missing/stale index entries retain an owning fallback string, reserved before value projection.
- The per-function payload estimator now excludes matched borrowed strings and continues charging fallback strings, preventing duplicate-string estimates from inflating the graph-handoff budget. Span and summary-log telemetry expose reference counts, fallback counts, storage strategy, fixed string-object slots avoided, and lower-bound character payload avoided.
- [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm) strengthens `KeepsRepeatedCallsiteArgumentsAndReturnsSeparate`: it preserves the argument/RAX semantic checks and verifies exact span/log counter parity plus the selected identity-storage strategy. Documentation was updated in [the service README](../services/class-recovery/src/README.md), [the test README](../services/class-recovery/tests/README.md), and [the PSM plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md).

#### Problems and Resolutions

- The first working draft created a temporary string-view hash map per graph. Review showed the canonical Global DFG graph already provides the exact ID-to-boundary index, so the extra map was removed to avoid unnecessary transient memory and construction work.
- The existing graph projection estimator still charged every call-effect string even after the representation stopped copying matched strings. It now uses the same indexed exact-match test and charges only fallback copies. The initial implementation and each follow-up compile passed; no code failure remained.

#### Validation

- `build.bat class_recovery --test --gtest_filter=ClassRecoveryInterproceduralIntegration.KeepsRepeatedCallsiteArgumentsAndReturnsSeparate --snapshot-mode=VERIFY` ran three times while refining the implementation and test. Each completed build succeeded and both registered CTest targets passed; the final run reported `class_recovery_tests` and `class_recovery_loader_identity_tests` passing and VERIFY-mode report snapshots remained unchanged.
- `build/services/class-recovery/tests/class_recovery_tests.exe --gtest_filter=ClassRecoveryInterproceduralIntegration.KeepsRepeatedCallsiteArgumentsAndReturnsSeparate` passed the exact GoogleTest case after the first, second, and final binaries (about 41 ms, 38 ms, and 29 ms test time respectively).
- `git diff --check` passed after the final edits. No broad class-recovery suite, dense scale tier, or whole-build RSS benchmark was run for this bounded projection change.

#### Performance and Process Reflection

- This follow-up took approximately 15 minutes wall-clock from the first recorded inspection to final checks. About 3 minutes went to source/design review and edits; roughly 10.8 minutes were spent waiting for three MSVC module builds (approximately 312 s, 201 s, and 134 s); focused CTest/direct executions completed in under a second each, with report/document review and diff checks accounting for the remainder.
- The three VERIFY builds were intentionally repeated because the implementation changed from a temporary lookup map to the existing Global DFG index, then the test was strengthened to compare all span/log metrics. A single build of the final code would have been faster, but would not have validated the intermediate correctness changes as they were made. No parallel agents or worktree conflicts occurred.
- For similar module-heavy changes, compiling a small standalone projection-test target would reduce feedback latency; until that exists, the aggregate class-recovery module rebuild is the narrowest available reliable path.

#### Final Outcome

- Matched call-effect IDs are shared with detached boundary rows and the estimator/telemetry reflect that representation. Exact callsite argument and return behavior remains covered by the repeated-callsite regression.
- This change reports avoided object/character payload, not an allocator-exact RSS reduction. The broad P10 whole-build residency and L11 dense-scale gates remain open.

### 2026-11-02 L11 representative-density follow-up

#### Task Statement

Continue the active Program Semantic Model completion goal in the `global-isolated-dfg` worktree. Validate the committed call-effect handoff against the representative 10,000-function density fixture, record measured resource and model statistics, preserve the required 24 GiB system-commit preflight for the 200,000-function tier, and continue the unfinished design-plan work without treating a smaller run as release-scale proof.

#### Execution Timeline

- 2026-11-02 04:51-04:55 UTC (approximate): Started the 10,000-function representative-density test in VERIFY mode from `C:\RE\wt\global-isolated-dfg\re` on `re/global-isolated-dfg`. The build completed successfully; CTest passed both registered targets. The `class_recovery_tests` target took 203.60 seconds, the loader identity target took 0.14 seconds, and aggregate CTest time was 204.21 seconds.
- 2026-11-02 05:03 UTC: Read the generated build-tree performance artifact and verified Git remained clean. Available system commit was 22.6 GiB, below the unchanged 24 GiB dense-tier floor; physical free memory was 8.1 GiB and C: free disk was 59.06 GiB.
- 2026-11-02 05:08-05:22 UTC (approximate): Re-ran the complete Class Recovery VERIFY suite after the report-snapshot refresh. All 3 CTest targets passed; the main binary ran 303 tests (302 passed, one environment-guarded worker test skipped, and three tests remain GoogleTest-disabled), and Mermaid validation parsed all generated reports. The `class_recovery_tests` target took 815.42 seconds and the validator 58.02 seconds; aggregate CTest time was 873.49 seconds.

#### Implementation Details

- No source files or snapshots changed in this validation-only continuation. The exact command was `build.bat class_recovery --test --gtest_filter=ClassRecoveryScale.TenThousandFunctionInventoryKeepsRepresentativeOperationDensity --snapshot-mode=VERIFY`.
- The generated artifact is [TenThousandFunctionInventoryRepresentativeDensity.performance.md](../build/test-reports/class_recovery/performance/TenThousandFunctionInventoryRepresentativeDensity.performance.md) (a build artifact, not a checked-in deliverable). It records 10,000 functions, 500,000 Low P-code operations, 1,030,000 semantic occurrences, 1,040,000 semantic relations, zero frontiers, and 112 ms for model queries plus exact source reload.
- The measured semantic-build private high-water was 1,112,252,416 bytes; working-set high-water was 1,241,456,640 bytes. The build reported 581,563,064 fixed-table payload bytes backed by storage and 361,765,936 logical fact-page bytes represented by 68,595,630 physical bytes. These are workload-specific measurements, not linear extrapolation or proof of bounded 200k memory.

#### Problems and Resolutions

- The 200,000-function density tier could not be run safely: system commit was below its explicit 24 GiB preflight threshold. The threshold remains unchanged. The test was not started, so there is no code or test failure to resolve.
- The 10k fixture does not exercise a broad range of interprocedural fan-in and memory-effect density; its passing result establishes only the exact synthetic workload captured by that test.

#### Validation

- The focused VERIFY command above completed successfully. CTest passed 2/2 targets; its test report snapshots remained verified.
- Immediately after the 10k run and before adding this documentation record, `git status --short` was empty and `git diff --check` passed; `git log -1 --oneline` remained `9afaede9 Reuse call-boundary identities in semantic handoff`.
- The 200k representative-density tier was intentionally withheld by its documented resource guard. The broad Class Recovery suite was run afterward and its result is recorded in the validation addendum below.

#### Validation addendum: full-suite confirmation

- `build.bat class_recovery --test --snapshot-mode=VERIFY` completed successfully with 3/3 CTest targets passing: `class_recovery_tests` (815.42 s), `class_recovery_loader_identity_tests` (0.45 s), and `class_recovery_mermaid_validation` (58.02 s). Total CTest time was 873.49 s.
- `build/Testing/Temporary/LastTest.log` reports 303 GoogleTests: 302 passed and `ClassRecoverySnapshotStore.ProcessQuotaWorker` skipped by its process-quota guard. Three tests are still marked DISABLED and were not run. The generated report set passed Mermaid validation; VERIFY did not modify report snapshots.
- During periodic resource checks the largest observed test-process sample was about 3.8 GiB private / 3.8 GiB working set; this is a sampled observation, not a phase-wide peak. After completion, free system commit was 18.28 GiB, free physical memory 6.7 GiB, and C: free space 55.1 GiB.
- `git status --short` showed only this execution report and the design-plan history entry; `git diff --check` passed. The branch remained `re/global-isolated-dfg` at `9afaede9`.

#### Performance and Process Reflection

- The 10k validation/reporting portion took approximately 12 minutes wall-clock from the recorded start at 04:51 UTC to artifact/status review at 05:03 UTC. The additional full-suite verification took approximately 14.6 minutes wall-clock (873.49 seconds of CTest time). The only extra wait was for these two planned validation commands; neither required a retry. No worktree conflicts or agent coordination occurred.
- A direct first read of the full output was brief, but a combined multi-command query returned truncated output; the artifact was then read in bounded sections. Future scale runs should persist a compact final metric summary directly from the harness so the phase-peak and table-spill values are immediately visible.

#### Final Outcome

- The committed code passes the 10k representative-density VERIFY gate with complete synthetic-model counts and a measured semantic-build peak of approximately 1.11 GB private memory.
- After the 127 snapshot refresh, the broad Class Recovery VERIFY suite passes, and all generated Markdown traversal reports parse as Mermaid.
- L11 remains incomplete: the 200k representative-density, memory, throughput, and cold query/reload gate remains open. P2 whole-build residency, P4/G07 memory epochs, P5 recursive/polymorphic constraints, P8 fixed-point coverage, and P10 complete compact-generation residency gates also remain open.

#### Problems and Resolutions

- The full VERIFY command returned nonzero because stale report snapshots no longer matched generated model IDs and report row order. Its logged test failures were snapshot comparisons, not failing DFG/class-recovery assertions. Updated snapshots only after comparing generated content and confirming the report parser result.
- The first representative post-update run still failed one test because the PartialTagOverlap snapshots had been generated by a later focused rerun and fell outside the first report timestamp window. Copied the latest generated pair and reran the same three-test filter; all three then passed.
- The generated report directory also contains 12 older or auxiliary outputs without matching source snapshots. They were not treated as missing baselines or copied into the repository.

#### Validation

- `build.bat class_recovery --test --snapshot-mode=VERIFY` (run once before refreshing snapshots): failed after 941.86 seconds total CTest time. `class_recovery_tests` reported 303 tests, 247 passed, 55 snapshot-only failures, and one intentional skip; the report Mermaid validator passed in 64.51 seconds. The class test executable's reported duration was 877.31 seconds.
- Directly reran the 2,000-function recursive fixture twice before snapshot refresh to verify deterministic generated outputs; both produced byte-identical report files. These runs failed only on stale snapshots; the fixture's graph/model assertions completed.
- An initial 3-test verification after the first snapshot batch took 20.19 seconds and still found the later PartialTag pair stale. After copying that pair, the same filter passed all 3 tests in 18.79 seconds: `ClassRecoveryStress.PartialTagOverlapWidthsKeepCurrentDiscriminatorOpen`, `ClassRecoveryRegularTypeGraph.ProjectsGuardedSharedHelperFieldsWithSeparateContexts`, and `ClassRecoveryScale.TwoThousandMutuallyRecursiveFunctionsConvergeAndRetractFinalGroundedInput`.
- A final generated-report comparison found 378 build-tree report files, zero differences among existing snapshot pairs, and 12 auxiliary files without snapshots. `git diff --check` passed; only existing LF-to-CRLF working-copy notices were printed.
- The legacy `S1_4ReturnedChildPointerRemainsDistinct` raw report intentionally keeps one terminal newline: its test now opts into the existing renderer trim flag, and the snapshot no longer carries an extra blank line. `build.bat class_recovery --test --gtest_filter=ClassRecoveryInterproceduralIntegration.KeepsReturnedChildPointerSeparateFromItsParentObject --snapshot-mode=VERIFY` rebuilt the affected test modules and passed both registered CTest targets (the filtered class test and loader-identity target).

#### Performance and Process Reflection

- This follow-up took about 29 minutes wall-clock by estimate. Roughly 8 minutes went to worktree/log and source inspection, 7 minutes to report comparison/review and snapshot refresh, about 4 minutes to focused test executions, and about 2 minutes to rebuild the report-producing test modules after enabling the terminal-line trim. The prior broad VERIFY run itself consumed 941.86 seconds; it was run once because it was the milestone test for the ongoing work. Four direct 2,000-function executions used roughly 18 seconds each; three were needed to establish stable output and then verify the refreshed snapshots. One initial patch application missed its context and was immediately retried after reading the exact call site (<1 second); no build retry was needed.
- A more efficient approach would have recorded test-output timestamps and failure artifact paths in a small machine-readable summary on the first broad run. That would have avoided the initial timestamp-window omission and one focused rerun.

#### Final Outcome

- Representative report-producing tests pass against refreshed snapshots, and every existing generated-report/snapshot pair currently present in the build tree matches byte-for-byte after line-ending normalization. DFG and Mermaid syntax checks were green in the broad run.
- The earlier broad test command has not yet been rerun in full after snapshot refresh; representative report tests and the terminal-newline case were rerun successfully. The broad VERIFY result therefore remains unconfirmed after this snapshot-only update. The active Program Semantic Model goal and its P2/P4/P5/P8/P10/P11/P12 plan gates remain incomplete.
