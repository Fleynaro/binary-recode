# HIST-02: retained-blob process-termination matrix

## Scenario and contract

A child process is terminated without stack unwinding after a retained payload has been flushed, immediately before atomic rename, or immediately after atomic rename. Since the event frame has not started, recovery must preserve the prior revision and leave the prepared file unreferenced. An exact retry must commit one compact reference and replay the original payload bytes.

## Snapshot ledger

| Blob boundary | Child exit | Files before retry | Revision before retry | Retry revision | Reference-frame bytes | Files after retry | Payload replay |
|---|---:|---:|---:|---:|---:|---:|---|
| after_temp_flush | 86 | 1 | 1 | 2 | 368 | 2 | exact |
| before_atomic_rename | 86 | 1 | 1 | 2 | 368 | 2 | exact |
| after_atomic_rename | 86 | 1 | 1 | 2 | 368 | 1 | exact |

## Invariant and oracle results

- **PASS**: each abrupt blob-publication stop leaves the event-log byte size and revision unchanged.
- **PASS**: pre-rename crashes leave an unreferenced temporary file; the post-rename crash leaves an unreferenced immutable blob.
- **PASS**: same-key retry commits event-2 once, duplicate retry adds no frame, and reopen verifies all 4,096 payload bytes.
- **LIMIT**: unreferenced temporary and digest files are not garbage-collected yet; stream flush and rename do not prove device power-loss durability.
