# Execution Report: Reference Memory and Scaling Review

## Task Statement

Assess the performance and memory behavior of the current Ghidra-inspired reference implementation, with particular attention to large reference counts. Identify the long-lived copies, index overhead, snapshot and RPC temporary allocations, scaling characteristics, and any likely memory risks. Provide an evidence-based assessment and practical next steps without changing implementation unless the inspection demonstrates a necessary correction.

## Execution Timeline

- 2026-10-16 19:34:51 UTC: Began the read-only review and created this report at the first timestamped checkpoint.
- 2026-10-16 19:35 UTC: Inspected `core::Reference`, the bidirectional projection index, bounded Listing XREF pages, and the analyzer SQLite projection.
- 2026-10-16 19:36 UTC: Traced `pinned_snapshot()` and legacy reference publication. Confirmed the common Listing path omits implicit sequential flow, while legacy analyzer rows can still retain an explicit `fallthrough` kind.
- 2026-10-16 19:36 UTC: Completed the structural memory estimate, paging complexity review, and final report. No implementation was changed.

## Implementation Details

This was an investigation-only task; no source or configuration files were changed. The review covered [`../runtime/projections/reference_index.cppm`](../runtime/projections/reference_index.cppm), [`../core/domain/reference.cppm`](../core/domain/reference.cppm), [`../runtime/projections/software_model_projection.cppm`](../runtime/projections/software_model_projection.cppm), [`../runtime/project/analysis/legacy_analysis_adapter.cppm`](../runtime/project/analysis/legacy_analysis_adapter.cppm), [`../runtime/storage/reference_projection.cppm`](../runtime/storage/reference_projection.cppm), [`../runtime/storage/EVENTS_AND_SQLITE_PROJECTION.md`](../runtime/storage/EVENTS_AND_SQLITE_PROJECTION.md), and [`../runtime/rpc/service/listing.cppm`](../runtime/rpc/service/listing.cppm).

The current `Reference` is a rich value with multiple strings, optional address and flow metadata, and an optional `FlowOverride`. On 64-bit MSVC, the inline object is plausibly around 400 bytes, but this was not compiled or measured. The native `ReferenceIndex` stores each row in a `std::map`, then separately indexes its ID, source, target, and nonempty provenance through more maps and sets. With nonempty IDs/provenance and mostly distinct address buckets, a structural estimate is roughly 0.8-1.2 KiB per addressable reference after tree-node and likely string-allocation overhead. This estimate varies with string lengths, duplicate addresses, absent targets, allocator behavior, and STL ABI; it is not a benchmark result.

At that estimate, 100,000 current rows consume about 80-120 MiB for the live reference index. A retained pinned snapshot deep-copies the reference index and can add approximately another 80-120 MiB; the snapshot also duplicates the other query-visible projection partitions. One analyzer-set event is capped at 100,000 rows and 32 MiB serialized, but this is a per-event limit, not a project-wide count limit. Multiple producer/scope sets can accumulate. Analyzer references also have a SQLite materialized copy on disk, with SQLite page-cache memory depending on its configuration. Listing-derived direct-flow references live in the in-memory projection and are not stored in `references_projection`.

The largest confirmed transient memory cost is `SoftwareModelProjection::pinned_snapshot()`: it copies every query-visible partition while holding the shared projection lock, including the complete reference index. Analysis retains a pinned query for a run, so live and copied reference data coexist. Individual XREF queries copy only the returned page (maximum 64), while a range response can return at most 512 rows and up to eight XREF previews per row.

Reference lookup first finds one address bucket, then copies matching rows. The current ordered set paging uses `std::next(begin, offset)`, so a deep page is O(offset + returned rows) even though only at most 64 rows are copied by the XREF endpoint. For a 100,000-reference fan-in, the last page traverses almost the entire bucket before copying its 64 rows. Insertions and removals also touch several independently allocated tree nodes per reference.

Implicit sequential fallthrough is not materialized by `replace_listing_flow_references()`. However, `legacy_analysis_adapter.cppm` maps legacy `fallthrough` references into the core kind, and `SoftwareModelProjection` accepts each decoded analyzer row without filtering that kind. Therefore, the no-default-fallthrough rule is satisfied for Listing-derived rows but is not enforced across analyzer publication; the actual count depends on what the legacy producer emits.

## Problems and Resolutions

The repository has no measured `sizeof(Reference)`, allocator accounting, synthetic high-cardinality reference benchmark, or project-wide cap on the in-memory reference count. The per-event 100,000-row / 32 MiB contract does not bound all retained producer/scope sets. The review therefore uses an explicitly approximate structural estimate and records exact profiling as follow-up work.

Three shell searches failed during inspection: PowerShell rejected wildcard paths passed to `Get-Content` and `rg`, and an escaped regular-expression search was parsed as an unclosed group. They were corrected with explicit paths or fixed-string `rg -F` searches. No code or validation command failed.

## Validation

No builds, tests, benchmarks, or profiling runs were performed; this review reads source and reports structural bounds. Exact memory per reference requires measurement with the configured compiler/allocator and representative IDs/provenance strings. This was intentional because the user asked about current scaling characteristics, not for an implementation change or a build. The relevant source contract shows a 64-reference maximum for `listing/xrefs`, eight XREF previews per Listing row, a 512-row `listing/range` cap, and the 100,000-row / 32 MiB per-event analyzer-set cap.

## Performance and Process Reflection

The task ran from 19:34:51 to approximately 19:37:24 UTC (about 2 minutes 33 seconds). Source investigation and synthesis took about 2 minutes 29 seconds; command execution accounted for roughly 4 seconds across short source reads/searches. There was no build, test, benchmark, or waiting time. Three malformed search commands were corrected immediately; no build/test retries or environment setup were needed. No parallel agents or worktrees were used. A similar review would be faster with a small built-in measurement utility that reports `sizeof(Reference)`, per-index node counts, allocator bytes, live/pinned snapshot bytes, and lookup timings for configurable source/target fan-in.

## Final Outcome

The current implementation is functionally indexed in both directions, but its node-based maps/sets and deep-copied snapshots are expensive when the project has many references. A reasonable planning estimate is 0.8-1.2 KiB per addressable reference in the live native index and roughly double that reference memory while one pinned copy is retained; these values are unmeasured approximations, not guarantees. The fastest material improvement would be sharing immutable reference-index state across query snapshots. The largest steady-state reduction would come from replacing per-row tree memberships with compact adjacency arrays and a compact ID/address index, while preserving deterministic order and replacement semantics. Deep-page XREF traversal should also use a cursor or rank-capable compact structure. A follow-up should measure these changes against representative high-fan-in and high-cardinality datasets before selecting a redesign.

The review also found that sequential Listing flow is omitted, but analyzer publication does not reject legacy `fallthrough` rows. If the intended rule is that no analyzer-produced default fallthrough may enter the project reference index, that requires a narrow publication-boundary filter or explicit producer behavior; this report did not make that code change. Remaining risks are therefore the unmeasured per-row cost, unrestricted aggregate reference count across multiple producer/scope sets, snapshot duplication, and analyzer-emitted fallthrough rows.
