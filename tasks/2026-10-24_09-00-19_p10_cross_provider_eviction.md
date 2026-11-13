# P10 Increment: Cross-Provider Page-Cache Eviction

## Task Statement

Complete the process-wide page-cache coordination introduced by the prior P10 increment. When multiple live Class Recovery spill providers share the process-wide byte budget, a page miss must be able to reclaim an unpinned cache frame from another provider instead of failing solely because that provider owns the reclaimable bytes. Preserve per-provider limits, page pin safety, bounded admission behavior, cancellation and I/O diagnostics, and temporary-file lifetime. Add focused tests using multiple simultaneous providers and update P10 documentation without claiming that the full P10 or overall Program Semantic Model gates are complete.

## Execution Timeline

- 2026-10-24 09:00:19 UTC: Created this report after the prior P10 increment identified cross-provider eviction as a concrete remaining limitation.
- 2026-10-24 09:00 to 09:07 UTC (approx.): Inspected the existing page cache, process-wide reservation counter, spill-file ownership, Core page leases, spill tests, and P10 gate. Chose a registry of weak-owner callbacks with a rotating start point; callbacks must never run while the registry mutex is held.
- 2026-10-24 09:07 to 09:17 UTC (approx.): Implemented the process-wide provider registry, try-lock page reclamation from other models, cache-pressure logging, span policy attribute, and a five-provider 64 MiB regression. Updated Core/Class Recovery documentation and the P10 plan.
- 2026-10-24 09:17 to 09:27 UTC: Iterated on focused builds. Fixed the test span-capture accessor, raised the synthetic spill limit to cover its 16 MiB page fixture, scoped table owners so cleanup is checked after destruction, and forward-declared the telemetry conversion helper. Ran the combined local/cross-provider spill regressions successfully.
- 2026-10-24 09:27 to 09:29: Corrected the span policy attribute to report false when page backing is disabled; rebuilt and reran both focused regressions. Final `git diff --check` passed.
- 2026-10-24 09:29 UTC: Finalized this report. Total wall time from report creation to final validation: approximately 29 minutes.

## Implementation Details

Added `ProcessPageCacheEvictionRegistry` to [semantic_query_index_spill.cppm](../services/class-recovery/src/semantic_query_index_spill.cppm). Each page-backed `TemporaryMappedIndexFile` registers a callback capturing only a weak owner and unregisters during destruction. When a page load cannot reserve process-wide bytes, the requester snapshots providers in rotating order, excludes itself (its page mutex is already held), and asks peers to evict least-recently-used unpinned frames. The registry mutex is released before callbacks run, and callbacks use `try_to_lock`, so two simultaneous page faults cannot deadlock by waiting on each other's store locks. Reservation remains atomic and is retried after each reclamation. Pinned frames are skipped; when no reclaimable frame can be made available, existing bounded error behavior is retained.

Cross-provider reclamation emits one structured debug log per pressure callback with requested/released bytes and released page count, without paths, provider identities, or fact contents. Spill spans expose `cross_provider_page_eviction_enabled`, accurately reflecting the option for the current spill. Per-provider page statistics continue to account for evictions and loads.

Added `ClassRecoveryQueryIndexSpillTest.ReclaimsPageFramesAcrossLiveProviders` in [class_recovery_tests.cppm](../services/class-recovery/tests/class_recovery_tests.cppm). It builds five separate type-evidence spill providers, each with a one-frame 16 MiB cache. Reading one row per provider fills the 64 MiB process cap, forces eviction from a different live provider, and then reloads an evicted fact to verify file-backed correctness. It also checks per-provider residency limits, eviction counters, span policy telemetry, and temporary-file cleanup. Existing single-provider boundary/COW coverage remains in `AuthoritativeFieldAndScalarFactsShareTheBoundedMapping`.

Updated [Core contracts README](../core/contracts/README.md), [Class Recovery README](../services/class-recovery/README.md), [source README](../services/class-recovery/src/README.md), and [the P10 plan](../todo/class-recovery/RECODE_PROGRAM_SEMANTIC_MODEL_DESIGN.md). P10 remains unchecked because only type-evidence facts use page backing and large-scale gates are still outstanding.

## Problems and Resolutions

- The first test compile used `SpanCaptureScope::completed_spans()`, which does not exist. Switched to the actual `spans()` API.
- The first executable test run rejected the synthetic fixture because its 4 KiB spill limit was smaller than the deliberately constructed 16 MiB fact page. Raised the fixture's limit to 32 MiB; the spill budget does not constrain the page-cache working-set limit.
- The next run failed temporary-directory cleanup because the array of page-backed tables outlived the test block. Moved those owners inside the block so cleanup is checked only after every provider is destroyed.
- Adding a success-pressure debug log initially failed compilation because `telemetry_count` was defined below the provider class. Added a documented forward declaration. One subsequent fast compile attempt exposed that issue; the final compile passed.
- The process-wide cache now reclaims frames across stores only when they are unpinned. A cache consisting entirely of outstanding page leases still returns the documented bounded admission error; forcing such a concurrent lease deterministically through the current high-level copy-out row API is not part of this regression.

## Validation

- PowerShell command `\.\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.AuthoritativeFieldAndScalarFactsShareTheBoundedMapping:ClassRecoveryQueryIndexSpillTest.ReclaimsPageFramesAcrossLiveProviders` - final build passed and CTest target `class_recovery_tests` passed (1/1). The selected test executable ran both focused spill cases; CTest reported 0.49 seconds and the wrapper about 141 seconds including dependent module rebuilds. This final run includes the page-policy attribute correction.
- `\.\build.bat class_recovery --test --gtest_filter=ClassRecoveryQueryIndexSpillTest.ReclaimsPageFramesAcrossLiveProviders` - passed before adding the final aggregate cache-pressure debug log and span-option correction (CTest 1/1; about 0.33 seconds test time, approximately 140 seconds wrapper).
- Failed attempts were retained in the work log: a compile error for the wrong span-capture accessor (~54 seconds); a test failure from a too-small spill byte budget (~140 seconds); a cleanup failure from table lifetime (~125 seconds); and a fast compile error from the telemetry helper declaration (~8 seconds). Each root cause was fixed before the final passing build.
- `git diff --check` - exit code 0. Git emitted only standard LF-to-CRLF working-copy notices; no whitespace errors.
- No full Class Recovery suite, Mermaid report validation, or 200,000-function RSS/throughput run was performed. The final test filter intentionally targeted only the two page-spill regressions; broader P10 coverage remains open.

## Performance and Process Reflection

Total wall time was approximately 29 minutes (09:00:19 to 09:29:19 UTC). Estimated effort: 7 minutes inspecting ownership and cache contracts, 10 minutes coding and documentation, about 12.5 minutes in builds and tests across retries, and 1 to 2 minutes for final diff/report review. The final focused wrapper took about 141 seconds, while its selected tests took 0.49 seconds. The five-provider case writes and maps roughly 80 MiB of fact data during construction and allows only 64 MiB of page payload residency; this is a correctness stress case, not a representative throughput benchmark. One rebuild had no console output for about 90 seconds while `cl.exe` compiled downstream modules; process inspection confirmed it was active, and the same build later completed. No parallel agents, worktree conflicts, or unrelated retries occurred.

The current registry copies a bounded callback list on each global-cache admission failure, proportional to the number of live page-backed providers, and each callback scans that provider's bounded resident-page directory. This path runs only under process cache pressure. A future large-model optimization should measure provider counts and page-fault contention before replacing the simple rotating scan with a more complex global LRU. The test/build loop would be faster if the C++ module build could avoid recompiling the large integration-test BMI after an implementation module changes.

## Final Outcome

Cross-provider page reclamation is implemented and focused-validated, with pin-safe eviction, bounded process-wide reservations, rotating peer selection, pressure logs, span configuration, and temporary-file cleanup coverage. The two spill regressions pass together. P10 remains incomplete: only `SemanticTypeEvidence` is currently page-backed; other authoritative fact/context/proof families and full snapshot/query equivalence under page backing remain to be migrated and tested; model-build transient overlap is not capped by this read cache; and representative 200,000-function RSS/throughput evidence is missing. The overall Program Semantic Model goal remains active. No commit was made.
