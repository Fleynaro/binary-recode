# HYP-RPC-LIST-B00-01: runtime-patch entry field is discoverable

The real runtime-patch function at `0x140001B00` reads a four-byte value from its entry pointer at `+0x10`. Candidate decompilation publishes the exact DFG, and function-scoped listing must return the type-unknown field even though its proof is an evidence link rather than a required owner.

## Observed list row

| Property | Result |
|---|---|
| Function entry | `0x140001B00` |
| Field byte offset | `0x10` |
| Storage width | 4 bytes |
| Member type | unknown |
| Mandatory owner count | 0 |
| List relation | `evidence` |
| Exact DFG linked as evidence | yes |
| Owner depth | not applicable |

## Interpretation

The backend produces and exposes the field candidate. A frontend list filtered to control-flow graphs can still hide this different hypothesis kind; choosing the all-kinds or StructField filter makes the row visible.
