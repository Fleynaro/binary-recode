# Same-Block Memory Flow

Analysis version: `memory-flow.v1`.

Only a same-block exact full-range write with no later possible clobber is `must`. Other routes stay may or unknown because predecessor memory, joins, and full memory SSA are not modeled.

| LOAD | Certainty | Must writer | Candidate writers | Barrier after candidate | Reason |
|---:|---|---:|---|---|---|
| 12 | must | 11 | 11 | no | - |
| 14 | must | 11 | 11 | no | - |
| 16 | may | - | 11, 15 | no | a later may-alias write can modify part or all of the loaded range |
| 19 | must | 18 | 18 | no | - |
| 21 | may | - | 20 | no | same-block writes may overlap, but none is a proven full-range match |
| 22 | unknown | - | - | no | entry and predecessor-block memory state are not analyzed |
| 26 | may | - | 24 | yes | an unknown memory effect may clobber the candidate before the LOAD |
| 29 | must | 27 | 27 | no | - |
| 33 | must | 31 | 31 | no | - |

The ROM-space write and the same-base RAM write at offset +8 are disjoint from their respective loads. The unknown RAM address, partial write, load-before-write, and CALL barrier never become definite full-value transfers. These facts remain intra-block candidates, not tag propagation or whole-function memory SSA.
