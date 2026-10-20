# Analysis Context Prefix Checkpoints

## Task Statement

Assess whether repeated analyzer development runs can reuse a serialized full analysis-context checkpoint after a selected prefix of analyzers, then rerun only analyzers above that checkpoint. Explain how this fits the current scheduler, what state a checkpoint must include, how to avoid stale reuse, and whether this is simpler or safer than caching individual analyzer inputs and outputs.

The user later clarified the intended execution model: cache individual analyzer callback invocations, prioritize invocations for analyzers enabled for caching, and leave the legacy scheduling behavior unchanged when an environment-variable switch is off. Once the preferred cached-call queue drains, the scheduler switches one way to ordinary execution; later calls of analyzers marked cacheable, including calls triggered by ordinary analyzers, execute normally without cache. Assess the queue and ordering implications of that refinement as part of the same feasibility task.

## Execution Timeline

- 2026-10-20 09:46 UTC — Began read-only inspection of the legacy manager's dispatch loop, context ownership/state, and existing snapshot/serialization facilities.
- 2026-10-20 09:47 UTC — Confirmed the legacy pipeline is event-driven and that no general `AnalysisContext` checkpoint/restore API exists in the inspected shared modules.
- 2026-10-20 09:47 UTC — Prepared the feasibility recommendation and checkpoint boundary requirements.
- 2026-10-20 09:53 UTC — Assessed the refined design where users designate a cached analyzer group and a rerun group; checked the current analyzer descriptor's declared trigger contract.
- 2026-10-20 10:00 UTC — Incorporated the user's clarification that cacheability applies to individual analyzer callback invocations and that the new scheduling mode must be gated by an environment variable.
- 2026-10-20 10:04 UTC — Incorporated the one-way phase transition: after the cache-preferred queue drains, all remaining and newly triggered calls run normally, even when their analyzer is generally marked cacheable.

## Implementation Details

- The legacy scheduler implementation is in [`services/analyzers/shared/src/analyzer_manager.cppm`](../services/analyzers/shared/src/analyzer_manager.cppm). It uses a priority queue of pending analyzer tasks and drains the context's pending events after a callback; analyzers can therefore be invoked more than once and their work interleaves as new mutations schedule additional work.
- [`services/analyzers/shared/src/analyzer_context.cppm`](../services/analyzers/shared/src/analyzer_context.cppm) owns the loaded PE image, decoder and processor context, canonical analysis artifacts, pending events, observer callbacks, sequence counters, and multiple derived lookup indexes. It is move-only and has no general snapshot serialization or restore API.
- A stack checkpoint remains feasible and is simpler than per-callback caching: run a defined lower-stage subset until its event work is quiescent, serialize the canonical context state, then restore it and run the selected upper-stage analyzer set. This replaces many fragile per-invocation keys with a single checkpoint boundary.
- The checkpoint must be a purpose-built versioned DTO, not a raw dump of `AnalysisContext`. Persist canonical semantic facts (such as instructions/listing facts, functions and body ranges, references, data, symbols, and analyzer-produced facts), relevant options and provenance, plus enough event history or a replay recipe to notify upper-stage analyzers. Rebuild pointer-bearing and derived indexes on restore; do not serialize process-local callbacks, iterators, decoder objects, or transient caches.
- A prefix is not currently a strict pipeline layer. The scheduler sorts pending work by priority/name/sequence, and newly emitted events can enqueue more work immediately. To make the boundary stable, add explicit stage selection/barriers and drain all enabled lower-stage work to quiescence before writing the checkpoint. The restore path must initialize the upper-stage worklist as if the lower-stage output events had occurred.
- The user's proposed grouping is sound when the cached group is dependency-closed: run the cached analyzers and all events they trigger among themselves to quiescence, then snapshot the context and retain/replay the emitted event batches that target the rerun group. This avoids per-invocation result keys.
- The clarified design is invocation memoization rather than a one-time checkpoint after a fixed analyzer group. A cache record represents one `analyze(context, events)` callback: on a hit, replay its ordered typed output delta through normal context mutation APIs; on a miss, execute the callback and capture that delta. Its identity must include the analyzer implementation/options, event batch, complete effective read state (or declared read partitions), and target/decoder identity.
- With the environment switch enabled, the manager can route pending callback work into a cache-preferred queue and an ordinary queue. It drains the cache-preferred queue first, then makes a one-way transition to ordinary execution; events from ordinary callbacks, including events that trigger cache-marked analyzers, stay in the ordinary phase and bypass the cache. On a cache hit, replayed output events must be routed exactly like newly emitted events. With the switch disabled, retain the current queue and dispatch path unchanged.
- Prioritizing cache-enabled callbacks changes the current manager's global priority order. The legacy order can affect what state an invocation observes, so enabling this mode is not automatically result-preserving. Exact output parity requires either proving that reordered invocations are independent/order-insensitive, restricting reordering to safe cases, or retaining original dispatch order and using memoization at each callback's original position. The environment toggle provides an isolated rollout path, but does not itself prove semantic equivalence.
- Current [`AnalyzerDescriptor`](../services/analyzers/shared/src/analyzer_types.cppm) declares consumed trigger kinds but not produced event kinds or explicit analyzer dependencies. Add output/dependency declarations (or equivalent checked routing) so configuration can reject a split where a rerun analyzer can emit facts that should re-run a cached analyzer. If such a feedback edge exists, move both analyzers into one group or define a larger stage that handles the feedback.
- Per-analyzer input hashes are not needed for this design, but stale-checkpoint protection still is. Store a small compatibility manifest with executable identity, architecture/decoder and relevant options, selected lower-stage analyzer IDs/order, checkpoint schema version, and automatic implementation fingerprints for those lower-stage analyzers and shared dependencies. This is a checkpoint compatibility check rather than a cache key per invocation.
- No implementation changes were made in this feasibility response.

## Problems and Resolutions

- **The existing scheduler does not naturally stop after a clean first N analyzers.** Analyzer callbacks may enqueue events that re-trigger lower stages or schedule later stages, and callbacks may repeat. **Resolution:** introduce explicit stage barriers and define a checkpoint only after all work for the selected prefix is drained.
- **Serializing the live context directly would capture process-local machinery.** It contains decoder/provider ownership, observer callbacks, transient event queues, and derived/pointer-based indexes. **Resolution:** define a canonical serializable snapshot DTO and rebuild derived state when restoring.
- **Upper stages need the same triggering conditions after restore.** A populated context alone does not guarantee that analyzers receive the events they would have seen in a cold run. **Resolution:** persist/replay a bounded event journal or synthesize a deterministic upper-stage seed schedule from the snapshot, then prove parity on fixtures.
- **A one-way cache-preferred phase leaves later cacheable work uncached.** An ordinary analyzer may emit an event consumed by an analyzer marked cacheable. **Resolution:** preserve the user's one-way phase contract: after the cache-preferred queue drains, run that triggered callback normally and do not reopen the cache phase.
- **Cached-first callback scheduling can change execution order.** The current manager uses a single priority queue whose ordering is observable through the mutable context. **Resolution:** this ordering change is intentional in the opt-in mode; compare enabled-mode results against the legacy path and preserve the legacy queue exactly when the environment switch is disabled.
- **The environment toggle does not remove invocation identity requirements.** An invocation can see different mutable context states even when its trigger event batch is identical. **Resolution:** fingerprint the full effective read set and store complete replayable output deltas; initially opt in only analyzers with a defensible input/output contract.
- **Skipping per-analyzer keys does not remove compatibility requirements.** A checkpoint from different input or changed lower-stage code is unsafe. **Resolution:** validate compact checkpoint metadata and automatically fingerprint the lower stage and dependencies; clear or reject incompatible snapshots.

## Validation

- Inspected the manager dispatch setup, priority queue, post-callback event draining, context construction, context ownership fields, and existing snapshot-related code.
- Inspected `AnalyzerDescriptor` and confirmed that it currently declares trigger event kinds but not analyzer-produced event kinds or dependency edges; the proposed grouping needs that additional boundary contract.
- Reviewed the callback-level cache interpretation: current context mutability means an event batch alone is not a safe invocation identity, and cache-first queue priority can alter legacy callback ordering.
- Confirmed the cache-first behavior is a one-way priority phase: ordinary events arriving after the transition must not reopen the cache-preferred queue.
- No code or configuration changed; no build or tests were run because this was a design question.
- Focused source inspection commands took approximately 13.2 seconds in aggregate based on tool-reported durations. The follow-up descriptor check took 0.7 seconds. Elapsed time for the initial assessment was under one minute; the refinement check was also under one minute.

## Performance and Process Reflection

- Total active elapsed time across the initial assessment and refinements was under three minutes, excluding time between separate user turns. Source inspection took about 14 seconds; report updates and response preparation took the remainder. No build or test time was incurred.
- Used targeted source searches and reads rather than a build because no implementation changed. The first broad search was truncated; it was replaced with narrower line-range reads, costing roughly 6 seconds of avoidable output inspection.
- No retries, environment setup, agent delegation, worktree conflicts, or duplicated work occurred. An implementation should begin with a small fixture, snapshot and restore after a controlled lower-stage boundary, then compare complete upper-stage outputs against a cold run.

## Final Outcome

- Confirmed that invocation-level caching is feasible and matches the user's clarified intent better than a single checkpoint after a fixed analyzer group. Each call needs a correct input identity and a replayable ordered output delta; emitted events must continue through the scheduler.
- The environment switch can preserve the legacy path exactly when disabled. When enabled, drain cache-eligible calls first, then permanently run remaining work normally; a cache-marked analyzer triggered during ordinary execution bypasses the cache for that call.
- No implementation was made. Follow-up work would define an opt-in environment variable, invocation read/write contracts and implementation fingerprints, typed mutation capture/replay, the one-way queue transition, and focused cold-versus-warm parity tests before enabling caching for expensive analyzers.
