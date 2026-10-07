# HYP-RPC-LAYOUT-04-UNION-01: explicit same-offset native alternatives

A no-PDB native function exposes independent four-byte and eight-byte reads at `param_1 + 0x50`. The function list preserves them as two distinct field propositions backed by the same DFG.

## Aggregate RPC result

| Property | Result |
|---|---|
| Native field widths | 4 bytes and 8 bytes |
| Exact selected field alternatives | 2 |
| Caller-declared union slots | 1 |
| Aggregate field count | 2 |
| Completeness claim | `partial` |
| Currentness | `partial` |
| Ungrouped overlap rejected without revision change | yes |
| Exact partial grouped request replay is idempotent | yes |
| Complete grouped field count | 4 |
| Complete union groups | 1 |
| Complete currentness | `current` |
| Ungrouped complete overlap rejected without revision change | yes |
| Exact complete grouped request replay is idempotent | yes |

## Contract boundary

The backend accepted both an observed partial layout and a complete known-field enumeration only after the request explicitly grouped both source alternatives at their shared start offset. The complete claim is tied to its enumeration fingerprint and does not claim binary-wide object size; neither proposal infers a union from overlap alone.
