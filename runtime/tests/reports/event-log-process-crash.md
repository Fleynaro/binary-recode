# HIST-02: event-log recovery after child-process termination

## Scenario and contract

The test process is terminated after the event-log header, a partial payload flush, the complete payload has been accepted by the output stream before its commit flush, or the complete frame stream flush. Reopening must expose either the prior complete history or the entire two-event commit, never a prefix; retrying the same keys must return the recorded event identities. This terminates one process; it does not simulate loss of the operating-system page cache or device power.

## Inputs

- Project: `event-log-process-crash-project`.
- Preserved event: `baseline-key` at revision 1.
- Retried command: `first-key` and `second-key` as one logical frame.
- Child exit code: 86, raised from a named append-boundary callback without stack unwinding.
- Named crash points: after the frame header, after a payload prefix, before commit flush, and after commit flush before append-result return.

## Snapshot ledger

| Child fault point | Frame bytes before recovery | Recovered revision | Visible events | Recovery result |
|---|---:|---:|---:|---|
| after_frame_header | 24 | 1 | 1 | partial frame truncated |
| after_batch_payload_prefix | 260 | 1 | 1 | partial frame truncated |
| before_commit_flush | 260 | 1 | 1 | partial frame truncated |
| after_commit_flush | 497 | 3 | 3 | complete frame accepted |
| Same-key retry after all crashes | 0 new bytes | 3 | baseline, event-2, event-3 (3) | same IDs returned without a second frame |

## Invariant and oracle results

- **PASS**: termination after the header or partial payload recovers to revision 1 and truncates to the prior frame boundary.
- **PASS**: termination before the final flush exposes either the prior history or the entire checksummed frame, never one member of the two-event commit.
- **PASS**: termination after the complete stream flush recovers both batch members at revision 3; no partial logical commit is exposed.
- **PASS**: retry preserves event IDs 2 and 3, duplicate retry does not grow the log, and fresh replay returns exactly three events at revision 3.
- **LIMIT**: process termination leaves the OS cache available; this is not a power-loss or physical storage durability guarantee.
