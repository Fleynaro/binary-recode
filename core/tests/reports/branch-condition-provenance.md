# CFG-EDGE-01: native branch-condition provenance

## Scenario and contract

A High CFG edge retains the native CBRANCH condition Varnode, its native true-output classification, and the PcodeOp Boolean-flip and fall-through flags. These are raw provider facts; they are not yet normalized into a Boolean guard or a path-feasibility proof.

## Inputs

- Constructed High CFG: one CBRANCH source block and two distinct targets.
- Constructed DFG: one CBRANCH operation whose input ordinal one references value ID `7`.
- Native flags: `booleanFlip=true`, `fallthroughWhenTrue=false`; both edges use the same exact condition value.

## High CFG condition routes

```mermaid
flowchart LR
  B0 -->|native false output| B1
  B0 -->|native true output| B2
```

| Source | Target | Outgoing | State | Condition value | Native true output | Boolean flip | Fall-through when true |
|---:|---:|---:|---|---:|---|---|---|
| 0 | 1 | 0 | cbranch | 7 | false | true | false |
| 0 | 2 | 1 | cbranch | 7 | true | true | false |

## Data flow and checks

```mermaid
flowchart LR
  V7["DFG value 7"] -->|CBRANCH input 1| OP42["CBRANCH op 42"]
```

| Check | Result |
|---|---|
| Exact CFG/DFG bundle and condition-value reference | PASS |
| Typed controlFlowEdges page retains value 7 and false output | PASS |
| Legacy v1 edge without condition fields decodes as unknown | PASS |
| Legacy v1 CFG digest pair remains valid | PASS |
| Unsupported condition-state spelling is rejected | PASS |
| Missing DFG condition value is rejected | PASS |
| CBRANCH state without a condition Varnode is rejected | PASS |
| noCondition edge carrying polarity is rejected | PASS |

## Limits

Condition DAG construction, branch-polarity normalization, dominator guards, joins, loop widening, and memory-version binding are not implemented by this edge-provenance test. Older v1 rows remain unknown; absence is never upgraded to an unconditional condition.
