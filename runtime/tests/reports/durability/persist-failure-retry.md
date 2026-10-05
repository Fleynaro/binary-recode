# HIST-02-persist-failure - SQLite persistence failure keeps the committed batch retryable

## Scenario and contract

- Fault boundary: before the second SQLite event transaction, after the first event checkpoint committed
- First result: error after the event batch is committed to the append-only history.
- Retry contract: the same immutable drafts and idempotency keys return the recorded events.
- Recovery contract: replay reconstructs the proposition and its one active support tag.

## Snapshot ledger

| Step | History head | In-memory projection | SQLite checkpoint | Published notifications | Proposition eligible |
|---|---:|---:|---:|---:|---|
| Before same-ID retry | 3 | 0 | 1 | 0 | no |
| After retry | 3 | 3 | 3 | 3 | yes |
| Fresh replay | 3 | 3 | 3 | unchanged | yes |

- First diagnostic code: committed_projection_pending.
- First diagnostic: The event batch is committed to history, but the live projection is still at its prior revision: Injected SQLite failure before persist
- Client remediation: Retry the same command with identical idempotency keys or rebuild the projection from event history. Do not submit a new command for the same action.
- Retry's previous revision: 3.
- Retry's committed revision: 3.

## Committed event ledger

| Sequence | Event ID | Event type | Idempotency key |
|---:|---|---|---|
| 1 | event-1 | HypothesisRecorded | hypothesis-recorded:hyp-sha256-v1-0a3d4c1698df3f6433d13516ca8fb548 |
| 2 | event-2 | DerivationRecorded | derivation-recorded:drv-sha256-v1-1a474fcaaba4d5ec1a1e1ccb0b4a09bb |
| 3 | event-3 | HypothesisSupportActivated | support-activated:durable-fault-support:drv-sha256-v1-1a474fcaaba4d5ec1a1e1ccb0b4a09bb |

## Hypothesis and support state

| Proposition | Derivation | Activation | Eligible after replay |
|---|---|---|---|
| hyp-sha256-v1-0a3d4c1698df3f6433d13516ca8fb548 | drv-sha256-v1-1a474fcaaba4d5ec1a1e1ccb0b4a09bb | durable-fault-support | yes |

- Event count after same-ID retry: 3; no duplicate event or support activation was appended.
- Replayed active support tags: 1.
- This adapter models a deterministic projection-boundary failure; it does not claim to simulate a Windows power-loss or filesystem flush guarantee.
