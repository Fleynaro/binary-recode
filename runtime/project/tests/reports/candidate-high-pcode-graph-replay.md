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
| DFG | `hyp-sha256-v1-d22f0c9a1692e2116d5b9b0dd4cc6b13` | `function-body.v1:64:dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd:3:ram:4096` | `hyp-sha256-v1-75084f8cc423ba4792309a638c2ecb1b`, `hyp-sha256-v1-f453ef2ee0e893347261bc52b4c14d49` | eligible | eligible |
| Condition expression | `hyp-sha256-v1-b554a147e8969389d26afce5025448d0` | `function-body.v1:64:dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd:3:ram:4096` | `hyp-sha256-v1-d22f0c9a1692e2116d5b9b0dd4cc6b13` | eligible | eligible |
| Edge guard 0 -> 2 (out 0) | `hyp-sha256-v1-533117fe6e38e1b926ceede2fd6b6605` | `function-body.v1:64:dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd:3:ram:4096` | `hyp-sha256-v1-b554a147e8969389d26afce5025448d0`, `hyp-sha256-v1-d22f0c9a1692e2116d5b9b0dd4cc6b13`, `hyp-sha256-v1-f453ef2ee0e893347261bc52b4c14d49` | eligible | eligible |
| Edge guard 0 -> 1 (out 1) | `hyp-sha256-v1-acddc4b871d67150bd03dad91a79a182` | `function-body.v1:64:dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd:3:ram:4096` | `hyp-sha256-v1-b554a147e8969389d26afce5025448d0`, `hyp-sha256-v1-d22f0c9a1692e2116d5b9b0dd4cc6b13`, `hyp-sha256-v1-f453ef2ee0e893347261bc52b4c14d49` | eligible | eligible |
| Edge guard 1 -> 2 (out 0) | `hyp-sha256-v1-67e70461c83f72b97aeef269b68d5c41` | `function-body.v1:64:dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd:3:ram:4096` | `hyp-sha256-v1-d22f0c9a1692e2116d5b9b0dd4cc6b13`, `hyp-sha256-v1-f453ef2ee0e893347261bc52b4c14d49` | eligible | eligible |

## Active support recipes

| Hypothesis | Snapshot | Eligible derivation | Active assertion tag |
|---|---|---|---|
| `hyp-sha256-v1-f453ef2ee0e893347261bc52b4c14d49` | Current | `drv-sha256-v1-82e83ba0ecee308221d5dd0d22d2f2e0` | `native-graph-export:drv-sha256-v1-82e83ba0ecee308221d5dd0d22d2f2e0:r5` |
| `hyp-sha256-v1-d22f0c9a1692e2116d5b9b0dd4cc6b13` | Current | `drv-sha256-v1-da10481303351264152af0ed889c3a9f` | `native-graph-export:drv-sha256-v1-da10481303351264152af0ed889c3a9f:r5` |
| `hyp-sha256-v1-b554a147e8969389d26afce5025448d0` | Current | `drv-sha256-v1-6dda8ee4e4b8230ac3dc21791f645708` | `native-condition-expression:drv-sha256-v1-6dda8ee4e4b8230ac3dc21791f645708:r5` |
| `hyp-sha256-v1-533117fe6e38e1b926ceede2fd6b6605` | Current | `drv-sha256-v1-1bba786d293305d96776537352fda8af` | `native-condition-edge-guard:drv-sha256-v1-1bba786d293305d96776537352fda8af:r5` |
| `hyp-sha256-v1-acddc4b871d67150bd03dad91a79a182` | Current | `drv-sha256-v1-846e95cff82d087419350516d294a599` | `native-condition-edge-guard:drv-sha256-v1-846e95cff82d087419350516d294a599:r5` |
| `hyp-sha256-v1-67e70461c83f72b97aeef269b68d5c41` | Current | `drv-sha256-v1-39448c9d8803d168ee321d6ddad6845e` | `native-condition-edge-guard:drv-sha256-v1-39448c9d8803d168ee321d6ddad6845e:r5` |
| `hyp-sha256-v1-f453ef2ee0e893347261bc52b4c14d49` | Replayed | `drv-sha256-v1-82e83ba0ecee308221d5dd0d22d2f2e0` | `native-graph-export:drv-sha256-v1-82e83ba0ecee308221d5dd0d22d2f2e0:r5` |
| `hyp-sha256-v1-d22f0c9a1692e2116d5b9b0dd4cc6b13` | Replayed | `drv-sha256-v1-da10481303351264152af0ed889c3a9f` | `native-graph-export:drv-sha256-v1-da10481303351264152af0ed889c3a9f:r5` |
| `hyp-sha256-v1-b554a147e8969389d26afce5025448d0` | Replayed | `drv-sha256-v1-6dda8ee4e4b8230ac3dc21791f645708` | `native-condition-expression:drv-sha256-v1-6dda8ee4e4b8230ac3dc21791f645708:r5` |
| `hyp-sha256-v1-533117fe6e38e1b926ceede2fd6b6605` | Replayed | `drv-sha256-v1-1bba786d293305d96776537352fda8af` | `native-condition-edge-guard:drv-sha256-v1-1bba786d293305d96776537352fda8af:r5` |
| `hyp-sha256-v1-acddc4b871d67150bd03dad91a79a182` | Replayed | `drv-sha256-v1-846e95cff82d087419350516d294a599` | `native-condition-edge-guard:drv-sha256-v1-846e95cff82d087419350516d294a599:r5` |
| `hyp-sha256-v1-67e70461c83f72b97aeef269b68d5c41` | Replayed | `drv-sha256-v1-39448c9d8803d168ee321d6ddad6845e` | `native-condition-edge-guard:drv-sha256-v1-39448c9d8803d168ee321d6ddad6845e:r5` |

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
| `hyp-sha256-v1-b554a147e8969389d26afce5025448d0` | `hyp-sha256-v1-d22f0c9a1692e2116d5b9b0dd4cc6b13` | 4 | exact | `intra-function:hyp-sha256-v1-d22f0c9a1692e2116d5b9b0dd4cc6b13` | `condition-sha256-v1-648c243a15c1867f3f17db73b1f331a39f17453a2a3618849bf9222330ab6f02` | 1 |

The atom is a graph-scoped nonzero test of the captured register value. Its summary keeps the original condition value; it does not normalize CFG edge polarity or claim path feasibility.

## Compact edge-guard summaries

| Guard hypothesis | Edge | Source condition hypothesis | Precision | Context | Expression root |
|---|---|---|---|---|---|
| `hyp-sha256-v1-533117fe6e38e1b926ceede2fd6b6605` | 0 -> 2 (out 0) | `hyp-sha256-v1-b554a147e8969389d26afce5025448d0` | exact | `intra-function:hyp-sha256-v1-d22f0c9a1692e2116d5b9b0dd4cc6b13` | `condition-sha256-v1-648c243a15c1867f3f17db73b1f331a39f17453a2a3618849bf9222330ab6f02` |
| `hyp-sha256-v1-acddc4b871d67150bd03dad91a79a182` | 0 -> 1 (out 1) | `hyp-sha256-v1-b554a147e8969389d26afce5025448d0` | exact | `intra-function:hyp-sha256-v1-d22f0c9a1692e2116d5b9b0dd4cc6b13` | `condition-sha256-v1-6c52618f898ffab1d7de37402a4786dfdcbdbdd78ad1a17b9cdb99f63013df59` |
| `hyp-sha256-v1-67e70461c83f72b97aeef269b68d5c41` | 1 -> 2 (out 0) | `None` | necessaryOverapproximation | `intra-function:hyp-sha256-v1-d22f0c9a1692e2116d5b9b0dd4cc6b13` | `condition-sha256-v1-a46836be2a9e1aa8e8989ba4f3aa5b2e53b5c2104accacae4b6e5e0c1eb062b7` |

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
| DFG content fingerprint | `63bfb8dac5ebba516625ea9d827b57317cbf1d311df4f3b9646b0f23ca4a64c5` |
| Producer-qualified export provenance | `45cb7816e59f53f1747007ab86b2908aaa2e56a6385cc006178d895e03fbd621` separate from proposition IDs |
| Exact High CFG digest consumed by DFG | validated |
| Phi operand 1 incoming edge ordinal | 1 before and after replay |
