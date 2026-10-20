# Analyzer Result Cache Feasibility

## Task Statement

Assess whether native analyzer work can be cached across repeated runs by hashing each analyzer's inputs, serializing its outputs, and reusing the result on later runs. Explain the feasibility, current architecture constraints, cache invalidation when analyzer code changes, and a safe implementation direction that can reduce repeated analyzer runtime without changing analysis results.

## Execution Timeline

- 2026-10-20 09:40:37 UTC — Started read-only inspection of scheduler reuse facilities, legacy analyzer inputs and mutations, cache-related types, and persistence options.
- 2026-10-20 09:41 UTC — Confirmed that the newer runtime scheduler has a narrow in-memory reusable-result marker, while the analyzer oracle CLI runs through the legacy mutable manager and has no persistent output cache.
- 2026-10-20 09:41 UTC — Completed the feasibility assessment and documented a safe cache contract and rollout approach.

## Implementation Details

- The legacy analyzer pipeline is driven by [`services/analyzers/shared/src/analyzer_manager.cppm`](../services/analyzers/shared/src/analyzer_manager.cppm). It invokes analyzers serially against a shared mutable context, drains events after each callback, and can invoke an analyzer repeatedly as new events arrive.
- [`services/analyzers/shared/src/analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm) exposes mutable analysis state. An analyzer may inspect more state than its triggering event batch implies, so hashing only the event list would permit stale cache hits.
- [`services/analyzers/shared/src/analyzer_types.cppm`](../services/analyzers/shared/src/analyzer_types.cppm) describes mutations as notifications (kind, address, sequence, and removal state), not complete serialized state deltas. Cache hits therefore need typed output deltas replayed through normal context APIs, preserving order and downstream events.
- [`runtime/analysis/analysis_scheduler.cppm`](../runtime/analysis/analysis_scheduler.cppm) already supports a limited reusable-work path for explicitly declared, read-only analyzers. It keeps bounded in-memory markers for successful empty results and coalesces identical in-flight work; it does not persist analyzer output payloads and does not serve the legacy oracle CLI.
- A safe persistent cache is feasible with a versioned key containing the target binary identity, stable analyzer ID and implementation fingerprint, analyzer options, architecture/decoder configuration, trigger batch, and fingerprints of every declared input partition. Its value must hold a typed, ordered output delta. Replay should use the normal context mutation APIs so oracle observers and event scheduling continue to work.
- Per-analyzer implementation fingerprints should be generated from the analyzer and relevant shared dependencies. Hashing the whole CLI executable is safe but invalidates every analyzer after any rebuild; relying only on manually bumped versions risks forgotten invalidations.
- Start with analyzers whose read sets and output effects can be declared completely. Keep broad-context, stateful, nondeterministic, or otherwise undeclared analyzers uncached until their contracts are explicit. Add schema versioning, atomic writes, corruption-as-miss handling, cache size limits, and hit/miss/invalidation telemetry.
- No source implementation changes were made because this task asks whether the approach is feasible.

## Problems and Resolutions

- **A trigger batch is not necessarily the full input.** The legacy callback receives a shared mutable context and can inspect state beyond the events that caused the invocation. **Resolution:** require explicit read-set partitions and include their content fingerprints in the key; do not treat event-list hashing as sufficient.
- **Current mutation notifications cannot reproduce analyzer output.** They identify changes but do not encode full entities or values. **Resolution:** serialize typed output deltas and replay them through context mutation APIs, or introduce an equivalent complete command/result contract before caching legacy analyzer work.
- **Code invalidation granularity is a trade-off.** A whole-binary fingerprint for the CLI executable invalidates all entries on any rebuild, while manual version bumps can be forgotten. **Resolution:** generate per-analyzer fingerprints that include relevant shared implementation dependencies.
- **Existing scheduler caching is easy to misinterpret.** It is limited to in-memory markers for successful empty read-only results. **Resolution:** distinguish that facility from the requested persistent cache of analyzer outputs; it does not currently accelerate the legacy oracle CLI.

## Validation

- Inspected the manager, context, mutation types, scheduler cache path, and registry validation contracts in the files referenced above.
- No code or configuration changed; no build or tests were run because this was a feasibility investigation.
- A report-file read took about 0.3 seconds. Total task wall time from the recorded start to the final clock check was 1 minute 13 seconds. Individual earlier source-inspection command durations were not retained, so their combined duration is estimated at about 1 minute.

## Performance and Process Reflection

- Total elapsed wall-clock time: 1 minute 13 seconds. Source investigation took an estimated 1 minute; report update and final review took under 1 second. No build or test time was incurred.
- Used focused source reads rather than builds or tests because the question concerns architectural feasibility. This avoided an irrelevant validation run.
- No retries, environment setup, agent delegation, worktree conflicts, or duplicated work occurred. A future implementation should begin with one deterministic analyzer whose read partitions and output delta are explicit, then compare cold and warm results on a small fixture before expanding coverage.

## Final Outcome

- Confirmed that persistent analyzer-output caching is implementable, but safe reuse needs complete input fingerprints and replayable typed outputs. A naïve event-batch hash plus serialized notifications would be incorrect for the current mutable legacy pipeline.
- No implementation was made. Remaining design work for an implementation task: select an initial cacheable analyzer, define its exact read/write contract, add persistent storage and generated implementation fingerprints, and prove warm-cache parity against uncached fixture results.
