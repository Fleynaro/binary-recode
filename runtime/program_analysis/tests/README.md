# Runtime Program Analysis Tests

These focused tests validate Runtime-owned adapters used by whole-program Global DFG and Program Semantic Model
work. They live in their own module directory so application-specific use of the analysis services is kept separate
from the standalone service's semantic oracle suites.

## Files

- [`object_body_store_tests.cppm`](object_body_store_tests.cppm) checks the ObjectStore/SQLite implementation of
  `IGlobalDfgFunctionBodyStore`, including immutable locator conflicts, full-object verification, persistence across
  connection reopen, separate source and graph revisions, latest-per-function lookup, bounded cursor continuation,
  logical erase, telemetry spans, and last-good DFG retention plus exact-content retry after an ENOSPC-style
  pre-publication staging failure. Crash-window cases verify post-rename journaling, current-writer protection, stale-fence
  reclamation, live reverse-reference retention, bounded backfill, and an object-id-primary-key query plan. Its
  graph-repository cases also verify exact-revision cold restore and a
  caller-to-callee forward slice after both Low P-code bodies have been persisted and the service has been recreated.
- [`graph_page_store_tests.cppm`](graph_page_store_tests.cppm) verifies bounded reuse of immutable graph-page references, post-rename orphan journaling, fence-aware orphan deletion and retention of page objects published by a newer writer
  across DFG generations, exact idempotent retries, and rejection of a conflicting destination reference without
  overwriting its content.
- [`analysis_catalog_tests.cppm`](analysis_catalog_tests.cppm) checks staging takeover, stale-writer/source rejection,
  coverage validation, atomic last-good publication, empty-project publication, bounded membership keyset pages,
  PSM dispatch-index staging/sealing, exact callsite and graph-local operation lookup, indexed `CALLIND` lookup plans,
  keyset pagination, and PSM field-evidence reverse lookup
  by operation/content anchor with composite continuation, node-to-object-group root/field-endpoint postings with duplicate suppression,
  direct-call entry lookup with an EXPLAIN-confirmed generation-local SQLite index, typed semantic relations in both directions, full-width uint64 memory identities, separately paged proof-DAG items,
  publication gating, span emission, and SQLite primary-key plans.
  Injected `BEFORE UPDATE` failures on the active DFG pointer and active DFG/PSM bundle pointer verify that the
  publication transactions leave the last-good bundle readable, keep the new generation staging and retryable,
  then publish it on retry.
  `SqliteFullRollsBackPsmPageAndPreservesLastGoodBundle` lowers SQLite's `max_page_count` so a later row in a
  multi-row PSM field page receives `SQLITE_FULL`; it verifies that the entire page transaction rolls back, the
  previous PSM bundle stays readable, and the same fenced page can be retried and published after capacity returns.
  `SqliteFullDuringPsmBundlePublicationPreservesLastGoodAndAllowsRetry` injects `SQLITE_FULL` from a trigger during the
  atomic active-bundle swap; it verifies the generation insert and pointer changes roll back together, the last-good
  PSM remains active, and the same fenced generation publishes after the page limit is restored. Both tests use
  deterministic SQLite page-limit fault injection, not physical filesystem exhaustion.
  `BundleRetirementRevalidatesReaderProtectionAndIsIdempotent` also injects `SQLITE_FULL` during retirement-journal
  insertion; it verifies that the journal, bundle row, and publication-order row all remain unchanged, then restores
  SQLite capacity and proves normal retirement still succeeds.
  Retirement coverage also removes a real PSM snapshot before injecting a catalog failure, then verifies through a reopened
  catalog that the committed fence remains and an idempotent retry completes; the DFG case deletes a real ObjectStore
  `.objpack` before exercising the same post-pack-delete/pre-reference-delete recovery boundary. A separate isolated
  child process terminates immediately after a graph-page pack's atomic rename but before its SQLite page-reference
  transaction; reopening verifies that the precommitted pending-object batch exposes no page and that the next writer
  fence reclaims exactly the orphaned pack. A second child terminates after the streamed PSM snapshot directory rename
  but before its quota-ledger commit; a new store instance repairs the journal, exposes one committed generation, and
  reloads the exact snapshot bytes.
  The PSM orphan sweep also verifies staging deferral, reachable-snapshot retention, retry after an injected storage error, and one-at-a-time quota locator paging without loading payloads. It also verifies durable active-bundle reader pins, including owner checks, lease renewal, expiry, idempotent release,
  a 4,096-live-pin admission cap, and the expiry-index query plan used by bounded admission.
- [`process_memory_sampler_tests.cppm`](process_memory_sampler_tests.cppm) verifies the PSM-stage sampler writes
  process-wide scope, availability, interval, sample-count, sampled peaks, the configured system-memory reserve, the
  minimum observed host headroom, the adaptive growth ceiling, per-phase private-growth and absolute working-set
  high-water marks, and cooperative memory-envelope counters. Working-set attribution is intentionally described as
  process-wide sampling rather than stage-local allocation accounting. Its pure
  policy test proves available host memory reduces the allowed process-private growth and that crossing the reserve
  marks the build for cancellation.
  onto its owning span. Deterministic `ProcessPsmMemoryBudget` cases verify threshold behavior and monotonic sampled
  growth without relying on host memory pressure; a host-gated case verifies synchronous checkpoint sampling advances
  the sample count without waiting for the periodic timer. A policy regression verifies that the runtime's 1.5 GiB
  detached-graph projection allowance exceeds the measured sparse 200,000-function fixture estimate and remains
  below the separate 6 GiB sampled process-growth ceiling.
- [`psm_build_admission_tests.cppm`](psm_build_admission_tests.cppm) verifies that only one whole-program PSM builder
  can own the process-wide admission lease, that concurrent attempts are nonblocking, and that moved/destroyed leases
  release the slot exactly once.
- Parent module: [`../README.md`](../README.md).
- Runtime project build and test registration: [`../../project/CMakeLists.txt`](../../project/CMakeLists.txt) and
  [`../../project/tests/CMakeLists.txt`](../../project/tests/CMakeLists.txt).

The tests use bounded temporary directories and delete their own generated ObjectStore packs and SQLite files on
scope exit. They do not invoke optional PSM stress lanes. Physical filesystem exhaustion at ObjectStore and snapshot
boundaries, cross-process writer contention, strict whole-build memory bounds, and large-scale GC latency certification
remain open.
