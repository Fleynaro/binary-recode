# HIST-03: retained event payload write-fault matrix

## Scenario and contract

The event log externalizes a 4,096-byte binary-safe payload above the configured inline limit. Each staged blob is addressed by its SHA-256 digest and is atomically published before a frame may reference it. A failed preparation must leave the baseline revision visible; only a post-rename failure may leave a safe orphan. Retrying the same command must publish one reference and replay the exact bytes.

## Snapshot ledger

| Blob boundary | Visible revision after failure | Event-log growth before retry | Files after failure | Retry revision | Payload bytes | Reference-frame bytes | Files after retry |
|---|---:|---:|---:|---:|---:|---:|---:|
| after_temp_created | 1 | 0 | 0 | 2 | 4096 | 350 | 1 |
| after_temp_written | 1 | 0 | 0 | 2 | 4096 | 350 | 1 |
| after_temp_flush | 1 | 0 | 0 | 2 | 4096 | 350 | 1 |
| after_digest_verified | 1 | 0 | 0 | 2 | 4096 | 350 | 1 |
| before_atomic_rename | 1 | 0 | 0 | 2 | 4096 | 350 | 1 |
| after_atomic_rename | 1 | 0 | 1 | 2 | 4096 | 350 | 1 |

## Invariant and oracle results

- **PASS**: all six pre-reference fault points leave revision 1 and add no event-log bytes.
- **PASS**: a later idempotency conflict rejects before any retained payload file is prepared.
- **PASS**: a failure after atomic rename leaves exactly one unreferenced immutable blob; retry verifies and reuses it.
- **PASS**: retry and duplicate retry preserve one EventId, one compact event reference, and byte-identical payload replay.
- **PASS**: each 350-byte reference frame is smaller than the 4,096-byte retained payload.
- **LIMIT**: stream flush and atomic rename are process-crash boundaries; device power-loss durability is not proven by this test.
