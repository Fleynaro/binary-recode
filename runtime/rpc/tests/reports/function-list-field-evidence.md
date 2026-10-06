# HYP-RPC-LIST-FIELD-01: function list includes field evidence

An exported, uncalled no-PDB function reads and stores a four-byte value at `param_1 + 0x18`. The field proposition has no mandatory owner references; its support recipe cites the exact body and DFG. A function list must still make the result discoverable while showing the evidence association separately from ownership.

## Observed function-scope row

| Property | Result |
|---|---|
| Field proposition | `StructFieldHypothesis.v1` |
| Byte offset | `0x18` |
| Storage width | 4 bytes |
| Member type | unknown |
| Mandatory owner references | 0 |
| Function-list relation | `evidence` |
| Exact DFG appears among evidence references | yes |
| Owner depth | not applicable to an evidence-only row |

## Contract boundary

The row remains a type-unknown observation. Its proof-evidence link makes it visible in the selected function's exploration view without converting that link into a mandatory owner.
