# Durable Candidate High P-Code Graph Pair

## Scenario and contract

Case `CFG-DFG-HIGH-02` publishes one constructed High CFG/SSA pair, one exact source-condition summary, and three compact edge guards for an exact supported function body. The DFG requires both that body and its matching CFG; the condition requires that exact DFG; each edge guard requires its exact graph pair and source condition when present; and each phi operand keeps its predecessor edge slot. The pre-publication snapshot stays unchanged, and closing/reopening the project restores the same payload bytes and support state.

Allowed: the CFG and DFG are eligible only under the recorded body and exact CFG digest; the condition summary is eligible only under its exact DFG owner; and edge summaries are recomputed from one exact native edge and its retained polarity flags. All published graph facts require active producer support. Forbidden: borrowing another candidate's graph, collapsing parallel phi routes, or rewriting retained bytes during replay.

## Inputs and assumptions

- Resource SHA-256: `dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd`.
- Function entry: `ram:0x1000`.
- Body hypothesis: `hyp-sha256-v1-75084f8cc423ba4792309a638c2ecb1b`; seed activation: `fixture-native-graph-candidate:root`.
- The merge graph is a deterministic constructed export fixture; this scenario validates publication and durability, not native inference.

## Snapshot ledger

| Snapshot | Revision | CFG present | DFG present | Condition present | Edge guards present | CFG eligible | DFG eligible | Condition eligible | Edge guards eligible |
|---|---:|---|---|---|---|---|---|---|---|
| BEFORE graph commit | 4 | no | no | no | no | no | no | no | no |
| Current after commit | 23 | yes | yes | yes | yes | yes | yes | yes | yes |
| Replayed after reopen | 23 | yes | yes | yes | yes | yes | yes | yes | yes |

## Hypotheses and exact ownership

| Role | Hypothesis ID | Subject | Required references | Current support | Replay support |
|---|---|---|---|---|---|
| Function body | `hyp-sha256-v1-75084f8cc423ba4792309a638c2ecb1b` | `function-body.v1:64:dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd:3:ram:4096` | None | eligible | eligible |
| High CFG | `hyp-sha256-v1-f453ef2ee0e893347261bc52b4c14d49` | `function-body.v1:64:dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd:3:ram:4096` | `hyp-sha256-v1-75084f8cc423ba4792309a638c2ecb1b` | eligible | eligible |
| DFG | `hyp-sha256-v1-9af347411f19d2a9e61be536a9868ec3` | `function-body.v1:64:dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd:3:ram:4096` | `hyp-sha256-v1-75084f8cc423ba4792309a638c2ecb1b`, `hyp-sha256-v1-f453ef2ee0e893347261bc52b4c14d49` | eligible | eligible |
| Condition expression | `hyp-sha256-v1-720c67c2a8eb62d395271990cafe74ca` | `function-body.v1:64:dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd:3:ram:4096` | `hyp-sha256-v1-9af347411f19d2a9e61be536a9868ec3` | eligible | eligible |
| Edge guard 0 -> 2 (out 0) | `hyp-sha256-v1-8be851c67a94adeeefc1cae81c543806` | `function-body.v1:64:dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd:3:ram:4096` | `hyp-sha256-v1-720c67c2a8eb62d395271990cafe74ca`, `hyp-sha256-v1-9af347411f19d2a9e61be536a9868ec3`, `hyp-sha256-v1-f453ef2ee0e893347261bc52b4c14d49` | eligible | eligible |
| Edge guard 0 -> 1 (out 1) | `hyp-sha256-v1-2e771e4d286d3dd007b94db42ea1d712` | `function-body.v1:64:dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd:3:ram:4096` | `hyp-sha256-v1-720c67c2a8eb62d395271990cafe74ca`, `hyp-sha256-v1-9af347411f19d2a9e61be536a9868ec3`, `hyp-sha256-v1-f453ef2ee0e893347261bc52b4c14d49` | eligible | eligible |
| Edge guard 1 -> 2 (out 0) | `hyp-sha256-v1-150236c12ccaacb967845babb78c309b` | `function-body.v1:64:dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd:3:ram:4096` | `hyp-sha256-v1-9af347411f19d2a9e61be536a9868ec3`, `hyp-sha256-v1-f453ef2ee0e893347261bc52b4c14d49` | eligible | eligible |

## Active support recipes

| Hypothesis | Snapshot | Eligible derivation | Active assertion tag |
|---|---|---|---|
| `hyp-sha256-v1-f453ef2ee0e893347261bc52b4c14d49` | Current | `drv-sha256-v1-a3b2225ad7cffda6a09a99c18cbe6bfa` | `native-graph-export:drv-sha256-v1-a3b2225ad7cffda6a09a99c18cbe6bfa:r5` |
| `hyp-sha256-v1-9af347411f19d2a9e61be536a9868ec3` | Current | `drv-sha256-v1-51f14fad3ad618fea503fdbfce7071c4` | `native-graph-export:drv-sha256-v1-51f14fad3ad618fea503fdbfce7071c4:r5` |
| `hyp-sha256-v1-720c67c2a8eb62d395271990cafe74ca` | Current | `drv-sha256-v1-93f1a27b1096b87426b80199a6ef5aa1` | `native-condition-expression:drv-sha256-v1-93f1a27b1096b87426b80199a6ef5aa1:r5` |
| `hyp-sha256-v1-8be851c67a94adeeefc1cae81c543806` | Current | `drv-sha256-v1-a47cf98967734f800b3f4b0c974c28fe` | `native-condition-edge-guard:drv-sha256-v1-a47cf98967734f800b3f4b0c974c28fe:r5` |
| `hyp-sha256-v1-2e771e4d286d3dd007b94db42ea1d712` | Current | `drv-sha256-v1-73479b3f738cd8fda6156d6de9897357` | `native-condition-edge-guard:drv-sha256-v1-73479b3f738cd8fda6156d6de9897357:r5` |
| `hyp-sha256-v1-150236c12ccaacb967845babb78c309b` | Current | `drv-sha256-v1-34e55a0813ad654a5d01d71b339ab5ff` | `native-condition-edge-guard:drv-sha256-v1-34e55a0813ad654a5d01d71b339ab5ff:r5` |
| `hyp-sha256-v1-f453ef2ee0e893347261bc52b4c14d49` | Replayed | `drv-sha256-v1-a3b2225ad7cffda6a09a99c18cbe6bfa` | `native-graph-export:drv-sha256-v1-a3b2225ad7cffda6a09a99c18cbe6bfa:r5` |
| `hyp-sha256-v1-9af347411f19d2a9e61be536a9868ec3` | Replayed | `drv-sha256-v1-51f14fad3ad618fea503fdbfce7071c4` | `native-graph-export:drv-sha256-v1-51f14fad3ad618fea503fdbfce7071c4:r5` |
| `hyp-sha256-v1-720c67c2a8eb62d395271990cafe74ca` | Replayed | `drv-sha256-v1-93f1a27b1096b87426b80199a6ef5aa1` | `native-condition-expression:drv-sha256-v1-93f1a27b1096b87426b80199a6ef5aa1:r5` |
| `hyp-sha256-v1-8be851c67a94adeeefc1cae81c543806` | Replayed | `drv-sha256-v1-a47cf98967734f800b3f4b0c974c28fe` | `native-condition-edge-guard:drv-sha256-v1-a47cf98967734f800b3f4b0c974c28fe:r5` |
| `hyp-sha256-v1-2e771e4d286d3dd007b94db42ea1d712` | Replayed | `drv-sha256-v1-73479b3f738cd8fda6156d6de9897357` | `native-condition-edge-guard:drv-sha256-v1-73479b3f738cd8fda6156d6de9897357:r5` |
| `hyp-sha256-v1-150236c12ccaacb967845babb78c309b` | Replayed | `drv-sha256-v1-34e55a0813ad654a5d01d71b339ab5ff` | `native-condition-edge-guard:drv-sha256-v1-34e55a0813ad654a5d01d71b339ab5ff:r5` |

## Matching High CFG

CFG content fingerprint: `6143f519e9fffefb0367d2c54d5dd44712b937b3fed03868fcb72d2603177fb7`.

| Block | Entry |
|---:|---|
| 0 | ram:0x1000 |
| 1 | ram:0x1010 |
| 2 | ram:0x1020 |

| Source block | Target block | Outgoing ordinal | Incoming ordinal | Condition | Value ID | True edge | Boolean flip | Fall-through polarity |
|---:|---:|---:|---:|---|---:|---|---|---|
| 0 | 2 | 0 | 0 | cbranch | 4 | true | false | true |
| 0 | 1 | 1 | 0 | cbranch | 4 | false | false | false |
| 1 | 2 | 0 | 1 | noCondition | None | unknown | unknown | unknown |

## DFG-owned condition expression

| Condition hypothesis | DFG owner | Source condition value | Precision | Context | Root | DAG node count |
|---|---|---:|---|---|---|---:|
| `hyp-sha256-v1-720c67c2a8eb62d395271990cafe74ca` | `hyp-sha256-v1-9af347411f19d2a9e61be536a9868ec3` | 4 | exact | `intra-function:hyp-sha256-v1-9af347411f19d2a9e61be536a9868ec3` | `condition-sha256-v1-e5c50b3ced35ae5fb933aaf77be616240fbfc6b9829859451ce40d50fb3d68d0` | 1 |

The atom is a graph-scoped nonzero test of the captured register value. Its summary keeps the original condition value; it does not normalize CFG edge polarity or claim path feasibility.

## Compact edge-guard summaries

| Guard hypothesis | Edge | Source condition hypothesis | Precision | Context | Expression root |
|---|---|---|---|---|---|
| `hyp-sha256-v1-8be851c67a94adeeefc1cae81c543806` | 0 -> 2 (out 0) | `hyp-sha256-v1-720c67c2a8eb62d395271990cafe74ca` | exact | `intra-function:hyp-sha256-v1-9af347411f19d2a9e61be536a9868ec3` | `condition-sha256-v1-e5c50b3ced35ae5fb933aaf77be616240fbfc6b9829859451ce40d50fb3d68d0` |
| `hyp-sha256-v1-2e771e4d286d3dd007b94db42ea1d712` | 0 -> 1 (out 1) | `hyp-sha256-v1-720c67c2a8eb62d395271990cafe74ca` | exact | `intra-function:hyp-sha256-v1-9af347411f19d2a9e61be536a9868ec3` | `condition-sha256-v1-4f8bd043ad428aa95ecbf5ec7f861cdc3e76feee5837b63cb271b5fa7205df9e` |
| `hyp-sha256-v1-150236c12ccaacb967845babb78c309b` | 1 -> 2 (out 0) | `None` | necessaryOverapproximation | `intra-function:hyp-sha256-v1-9af347411f19d2a9e61be536a9868ec3` | `condition-sha256-v1-a46836be2a9e1aa8e8989ba4f3aa5b2e53b5c2104accacae4b6e5e0c1eb062b7` |

An edge without a captured CBRANCH is widened to True with necessary-overapproximation precision. This preserves may-reach soundness and does not claim that the native route is unconditional.

## Native SSA values and operations

| Value | Space | Offset | Width (bytes) | Defining operation |
|---:|---|---:|---:|---|
| 0 | const | 0x7 | 8 | None |
| 1 | const | 0x9 | 8 | None |
| 2 | unique | 0x20 | 8 | 40 |
| 3 | unique | 0x28 | 8 | 41 |
| 4 | register | 0x8 | 8 | None |

| Operation | Opcode | Parent block | Output value | Ordered inputs | Phi predecessor slots |
|---:|---|---:|---:|---|---|
| 40 | INT_ADD | 0 | 2 | operand 0 -> v0, operand 1 -> v0 | None |
| 41 | MULTIEQUAL | 2 | 3 | operand 0 -> v2, operand 1 -> v4 | operand 0 <- block 0 (out 0, in 0); operand 1 <- block 1 (out 0, in 1) |

## Replay and identity checks

| Check | Current versus replay |
|---|---|
| High CFG payload bytes | identical |
| DFG payload bytes | identical |
| Condition-expression payload bytes | identical |
| Edge-guard payload bytes | identical for each exact edge |
| Condition's exact DFG owner and observation widths | validated before and after replay |
| Edge guard's exact CFG/DFG/source owners and normalization | validated before and after replay |
| CFG content fingerprint | `6143f519e9fffefb0367d2c54d5dd44712b937b3fed03868fcb72d2603177fb7` |
| DFG content fingerprint | `c205ee0d46201021fccabc24f1efe2f7bed85e9fe156914741f0d367c0b5dc81` |
| Producer-qualified export provenance | `b7a1128f79dca54b179d6b1c676dff1e802e237bc00b79fb8c365d17bdb1f677` separate from proposition IDs |
| Exact High CFG digest consumed by DFG | validated |
| Phi operand 1 incoming edge ordinal | 1 before and after replay |
