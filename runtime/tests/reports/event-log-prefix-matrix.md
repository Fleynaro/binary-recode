# HIST-03: exhaustive torn batch-frame prefixes

## Scenario and contract

A two-event logical commit is encoded as one checksummed physical frame. Every proper non-empty byte prefix of that frame must recover as none of the batch while preserving the previously committed history.

## Inputs

- Project: `atomic-batch-project`.
- Baseline event: `event-1` at revision 1.
- Appended batch: `event-2`, `event-3` at revisions 2 and 3.
- Physical frame bytes: 453; fixed header bytes: 24.
- Tested relative truncation prefixes: 1..452 (452 recovery attempts).

## Snapshot ledger

| Step | History before | Reopened revision | Reopened events | Recovered log bytes |
|---|---:|---:|---:|---:|
| Baseline commit | 0 | 1 | 1 | 250 |
| Complete batch commit | 1 | 3 | 3 | 703 |
| Each incomplete frame prefix | 1 | 1 | 1 | 250 |

## Invariant and oracle results

- **PASS**: all 452 incomplete byte prefixes recover exactly the original baseline event and revision.
- **PASS**: every recovery truncates the partial physical frame to the baseline boundary; no batch member is exposed.
- **PASS**: after recovery, reusing the baseline idempotency key with different content returns a conflict and leaves revision 1 unchanged.
