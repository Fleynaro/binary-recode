# HIST-02: lost append acknowledgement after full frame flush

## Scenario and contract

The complete logical frame reaches the stream flush boundary, then the caller receives an explicit pending result before its append acknowledgement. The committed batch must remain intact, and retrying the exact command must return its recorded EventIds without writing a second frame.

## Snapshot ledger

| Step | History revision | Visible events | Append result | Event IDs | Physical log growth |
|---|---:|---:|---|---|---:|
| Baseline | 1 | 1 | acknowledged | event-1 | 0 |
| Full frame flushed; acknowledgement lost | 3 | 3 | committed_projection_pending | event-2, event-3 | 497 |
| Same-key retry | 3 | 3 | acknowledged | event-2, event-3 | 0 |
| Fresh replay | 3 | 3 | exact history restored | event-1, event-2, event-3 | 0 |

## Invariant and oracle results

- **PASS**: a post-flush lost acknowledgement preserves the complete two-event frame at revision 3.
- **PASS**: the typed result directs the caller to same-key retry instead of claiming the history rolled back.
- **PASS**: retry returns event-2 and event-3 with no file growth; fresh replay retains exactly those three events.
- **LIMIT**: stream flush and process reopen do not simulate device power loss or prove filesystem durability barriers.
