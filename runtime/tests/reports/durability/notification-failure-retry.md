# HIST-02-notification-retry - Subscriber failure retries by stable event identity

## Scenario and contract

- Fault boundary: one subscriber applies the middle event, then loses its acknowledgement.
- First result: event history and the full query projection are committed; one subscriber reports failure.
- Retry contract: the same immutable drafts return the same EventIds and idempotency keys.
- Delivery contract: callbacks are at-least-once; consumers deduplicate side effects by EventId.

## Snapshot and delivery ledger

| Step | History head | Query head | SQLite checkpoint | Callback attempts | Unique actions | Healthy deliveries |
|---|---:|---:|---:|---:|---:|---:|
| After callback failure | 3 | 3 | 3 | 6 | 3 | 3 |
| After same-ID retry | 3 | 3 | 3 | 12 | 3 | 6 |
| Fresh replay | 3 | 3 | 3 | unchanged | unchanged | unchanged |

- First diagnostic code: committed_notification_pending.
- First diagnostic: The event history and live projection are committed, but one or more event subscribers failed
- Client remediation: Retry the same command with identical idempotency keys. Subscribers must deduplicate events by EventId because already-delivered events can be replayed.
- Retry's previous revision: 3.
- Retry's committed revision: 3.

## Committed EventId ledger

| Sequence | EventId | Event type | Idempotency key |
|---:|---|---|---|
| 1 | event-1 | HypothesisRecorded | hypothesis-recorded:hyp-sha256-v1-0a3d4c1698df3f6433d13516ca8fb548 |
| 2 | event-2 | DerivationRecorded | derivation-recorded:drv-sha256-v1-1a474fcaaba4d5ec1a1e1ccb0b4a09bb |
| 3 | event-3 | HypothesisSupportActivated | support-activated:durable-fault-support:drv-sha256-v1-1a474fcaaba4d5ec1a1e1ccb0b4a09bb |

## Hypothesis and support state

| Proposition | Derivation | Activation | Eligible after replay |
|---|---|---|---|
| hyp-sha256-v1-0a3d4c1698df3f6433d13516ca8fb548 | drv-sha256-v1-1a474fcaaba4d5ec1a1e1ccb0b4a09bb | durable-fault-support | yes |

- Replayed active support tags: 1.
- Same-ID retry replays callback deliveries but does not repeat the subscriber's unique action effects.
