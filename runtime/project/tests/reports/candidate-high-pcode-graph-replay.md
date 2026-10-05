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
| Current after commit | 22 | yes | yes | yes | yes | yes | yes | yes | yes |
| Replayed after reopen | 22 | yes | yes | yes | yes | yes | yes | yes | yes |

## Hypotheses and exact ownership

| Role | Hypothesis ID | Subject | Required references | Current support | Replay support |
|---|---|---|---|---|---|
| Function body | `hyp-sha256-v1-75084f8cc423ba4792309a638c2ecb1b` | `function-body.v1:64:dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd:3:ram:4096` | None | eligible | eligible |
| High CFG | `hyp-sha256-v1-631c976cc9d651e57d430f0b9d0c09f0` | `function-body.v1:64:dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd:3:ram:4096` | `hyp-sha256-v1-75084f8cc423ba4792309a638c2ecb1b` | eligible | eligible |
| DFG | `hyp-sha256-v1-062022d3c9811764671474ff8bdb47f9` | `function-body.v1:64:dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd:3:ram:4096` | `hyp-sha256-v1-631c976cc9d651e57d430f0b9d0c09f0`, `hyp-sha256-v1-75084f8cc423ba4792309a638c2ecb1b` | eligible | eligible |
| Condition expression | `hyp-sha256-v1-c3f044fd7556b70fb4142c0f0fe88ccf` | `function-body.v1:64:dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd:3:ram:4096` | `hyp-sha256-v1-062022d3c9811764671474ff8bdb47f9` | eligible | eligible |
| Edge guard 0 -> 2 (out 0) | `hyp-sha256-v1-0659617f0bf0f3f292bc987017735bc3` | `function-body.v1:64:dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd:3:ram:4096` | `hyp-sha256-v1-062022d3c9811764671474ff8bdb47f9`, `hyp-sha256-v1-631c976cc9d651e57d430f0b9d0c09f0`, `hyp-sha256-v1-c3f044fd7556b70fb4142c0f0fe88ccf` | eligible | eligible |
| Edge guard 0 -> 1 (out 1) | `hyp-sha256-v1-22b8f91079f6eb4f112d78a08b4225e0` | `function-body.v1:64:dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd:3:ram:4096` | `hyp-sha256-v1-062022d3c9811764671474ff8bdb47f9`, `hyp-sha256-v1-631c976cc9d651e57d430f0b9d0c09f0`, `hyp-sha256-v1-c3f044fd7556b70fb4142c0f0fe88ccf` | eligible | eligible |
| Edge guard 1 -> 2 (out 0) | `hyp-sha256-v1-b5ae9403c117a91cd68b69a282036224` | `function-body.v1:64:dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd:3:ram:4096` | `hyp-sha256-v1-062022d3c9811764671474ff8bdb47f9`, `hyp-sha256-v1-631c976cc9d651e57d430f0b9d0c09f0` | eligible | eligible |

## Active support recipes

| Hypothesis | Snapshot | Eligible derivation | Active assertion tag |
|---|---|---|---|
| `hyp-sha256-v1-631c976cc9d651e57d430f0b9d0c09f0` | Current | `drv-sha256-v1-5077543035bf0df0ff067d778157ddbe` | `native-graph-export:drv-sha256-v1-5077543035bf0df0ff067d778157ddbe:r4` |
| `hyp-sha256-v1-062022d3c9811764671474ff8bdb47f9` | Current | `drv-sha256-v1-50f97297f1da3f970a3613032af61e19` | `native-graph-export:drv-sha256-v1-50f97297f1da3f970a3613032af61e19:r4` |
| `hyp-sha256-v1-c3f044fd7556b70fb4142c0f0fe88ccf` | Current | `drv-sha256-v1-2076c323068ae26c1cb034b98b99c9bc` | `native-condition-expression:drv-sha256-v1-2076c323068ae26c1cb034b98b99c9bc:r4` |
| `hyp-sha256-v1-0659617f0bf0f3f292bc987017735bc3` | Current | `drv-sha256-v1-e7db71288686d20885e032bd31044033` | `native-condition-edge-guard:drv-sha256-v1-e7db71288686d20885e032bd31044033:r4` |
| `hyp-sha256-v1-22b8f91079f6eb4f112d78a08b4225e0` | Current | `drv-sha256-v1-81745263a4076ac729528ad4ed86cbe0` | `native-condition-edge-guard:drv-sha256-v1-81745263a4076ac729528ad4ed86cbe0:r4` |
| `hyp-sha256-v1-b5ae9403c117a91cd68b69a282036224` | Current | `drv-sha256-v1-cab1efac6f551ce632738c1c11870b86` | `native-condition-edge-guard:drv-sha256-v1-cab1efac6f551ce632738c1c11870b86:r4` |
| `hyp-sha256-v1-631c976cc9d651e57d430f0b9d0c09f0` | Replayed | `drv-sha256-v1-5077543035bf0df0ff067d778157ddbe` | `native-graph-export:drv-sha256-v1-5077543035bf0df0ff067d778157ddbe:r4` |
| `hyp-sha256-v1-062022d3c9811764671474ff8bdb47f9` | Replayed | `drv-sha256-v1-50f97297f1da3f970a3613032af61e19` | `native-graph-export:drv-sha256-v1-50f97297f1da3f970a3613032af61e19:r4` |
| `hyp-sha256-v1-c3f044fd7556b70fb4142c0f0fe88ccf` | Replayed | `drv-sha256-v1-2076c323068ae26c1cb034b98b99c9bc` | `native-condition-expression:drv-sha256-v1-2076c323068ae26c1cb034b98b99c9bc:r4` |
| `hyp-sha256-v1-0659617f0bf0f3f292bc987017735bc3` | Replayed | `drv-sha256-v1-e7db71288686d20885e032bd31044033` | `native-condition-edge-guard:drv-sha256-v1-e7db71288686d20885e032bd31044033:r4` |
| `hyp-sha256-v1-22b8f91079f6eb4f112d78a08b4225e0` | Replayed | `drv-sha256-v1-81745263a4076ac729528ad4ed86cbe0` | `native-condition-edge-guard:drv-sha256-v1-81745263a4076ac729528ad4ed86cbe0:r4` |
| `hyp-sha256-v1-b5ae9403c117a91cd68b69a282036224` | Replayed | `drv-sha256-v1-cab1efac6f551ce632738c1c11870b86` | `native-condition-edge-guard:drv-sha256-v1-cab1efac6f551ce632738c1c11870b86:r4` |

## Matching High CFG

Export fingerprint: `1dbdf16fa19533a187648066b1960267f0eae61bb79b5b62596364f883d06a00`.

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
| `hyp-sha256-v1-c3f044fd7556b70fb4142c0f0fe88ccf` | `hyp-sha256-v1-062022d3c9811764671474ff8bdb47f9` | 4 | exact | `intra-function:hyp-sha256-v1-062022d3c9811764671474ff8bdb47f9` | `condition-sha256-v1-1df355cc88c5b20d070e87d72bd512700046f114ac024a6ec0667941cf181c91` | 1 |

The atom is a graph-scoped nonzero test of the captured register value. Its summary keeps the original condition value; it does not normalize CFG edge polarity or claim path feasibility.

## Compact edge-guard summaries

| Guard hypothesis | Edge | Source condition hypothesis | Precision | Context | Expression root |
|---|---|---|---|---|---|
| `hyp-sha256-v1-0659617f0bf0f3f292bc987017735bc3` | 0 -> 2 (out 0) | `hyp-sha256-v1-c3f044fd7556b70fb4142c0f0fe88ccf` | exact | `intra-function:hyp-sha256-v1-062022d3c9811764671474ff8bdb47f9` | `condition-sha256-v1-1df355cc88c5b20d070e87d72bd512700046f114ac024a6ec0667941cf181c91` |
| `hyp-sha256-v1-22b8f91079f6eb4f112d78a08b4225e0` | 0 -> 1 (out 1) | `hyp-sha256-v1-c3f044fd7556b70fb4142c0f0fe88ccf` | exact | `intra-function:hyp-sha256-v1-062022d3c9811764671474ff8bdb47f9` | `condition-sha256-v1-ed03113aa23f63faffacb00a850bbd714f64d98f7376038165f34810f1afe130` |
| `hyp-sha256-v1-b5ae9403c117a91cd68b69a282036224` | 1 -> 2 (out 0) | `None` | necessaryOverapproximation | `intra-function:hyp-sha256-v1-062022d3c9811764671474ff8bdb47f9` | `condition-sha256-v1-a46836be2a9e1aa8e8989ba4f3aa5b2e53b5c2104accacae4b6e5e0c1eb062b7` |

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
| Export fingerprint | `1dbdf16fa19533a187648066b1960267f0eae61bb79b5b62596364f883d06a00` in both records |
| Exact High CFG digest consumed by DFG | validated |
| Phi operand 1 incoming edge ordinal | 1 before and after replay |
