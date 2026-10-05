# Memory Expression and Access Inventory

The table preserves each native memory operation while equal-width modular address arithmetic is canonicalized within one exact graph. Access widths remain per-site facts.

| Operation | Direction | Memory space | Address expression | Access width (bytes) | Value |
|---:|---|---|---|---:|---:|
| 100 | read | `ram` | `ram/64[+0+v1+v2]` | 4 | 10 |
| 101 | read | `ram` | `ram/64[+0+v1+v2]` | 8 | 11 |
| 102 | write | `ram` | `ram/64[+0+2*v1]` | 8 | 2 |
| 103 | read | `ram` | `ram/64[+0+3*v1+v2]` | 1 | 12 |
| 104 | read | `ram` | `ram/64[+0+v1+v2]` | 16 | 13 |
| 105 | read | `ram` | `ram/64[+0+v1+v2]` | 2 | 14 |
| 106 | write | `ram` | `ram/64[+0+v1+v2]` | 8 | 2 |

Operations 100, 101, 104, 105, and 106 share one canonical address expression across read/write sites and 2/4/8/16-byte access widths. Operation 102 retains the repeated-term address `2*v1`; operation 103 retains the scaled term `3*v1`. These symbolic expressions are not alias, type, or reaching-store proofs.
