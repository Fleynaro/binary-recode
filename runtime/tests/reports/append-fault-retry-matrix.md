# HIST-02: append failure rollback and retry

## Scenario and contract

A failed append before the durable flush must leave the existing history and read head unchanged. Retrying the same immutable batch must commit it once with the event identities that the failed attempt staged.

## Inputs

- Baseline event: `baseline-key` at revision 1.
- Logical append: `first-key` and `second-key` in one two-event frame.
- Faults: one injected I/O failure at each named event-log append boundary.

## Snapshot ledger

| Fault point | Observed write stages | Failed append state | Retry state | Retained event IDs |
|---|---|---|---|---|
| `after_frame_header` | `after_frame_header` | revision 1 / 1 event / 250 bytes | revision 3 / 3 events | `event-2`, `event-3` |
| `after_batch_payload_prefix` | `after_frame_header, after_batch_payload_prefix` | revision 1 / 1 event / 250 bytes | revision 3 / 3 events | `event-2`, `event-3` |
| `before_commit_flush` | `after_frame_header, after_batch_payload_prefix, before_commit_flush` | revision 1 / 1 event / 250 bytes | revision 3 / 3 events | `event-2`, `event-3` |

## Invariant and oracle results

- **PASS**: every failed attempt returns `io_failure` while preserving the full revision-1 baseline.
- **PASS**: retry with identical idempotency keys commits exactly events 2 and 3; a further duplicate retry returns the same IDs without growing the log.
- **PASS**: reopening each log yields the same three-event history as the successful retry outcome.
