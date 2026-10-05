# HIST-03: committed retained-payload integrity

## Scenario and contract

A complete event frame may reference an immutable retained payload only after its content-addressed file has been published. Recovery must reject a missing or altered committed blob and must not truncate the valid event frame as if it were an incomplete tail.

## Snapshot ledger

| Retained-blob condition | Recovery outcome | Event frames before | Payload bytes expected | Event-log treatment |
|---|---|---:|---:|---|
| missing | event_corrupt | 1 | 4096 | event log unchanged |
| corrupt | event_corrupt | 1 | 4096 | event log unchanged |

## Invariant and oracle results

- **PASS**: missing and digest-mismatched retained bytes return `event_corrupt`.
- **PASS**: complete event frames remain byte-for-byte intact on both integrity failures.
- **LIMIT**: the diagnostic identifies the broken committed closure category, not a physical device fault.
