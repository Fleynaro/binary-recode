# Global DFG Integration Report: OverlappingSubregisterWritesThroughLoopJoins

Two branches write overlapping pieces of an eight-byte register before a loop-carried whole-register read and five-byte SUBPIECE.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. No decompiler High P-code, source type, prototype parameter list, or user variable name participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register and stack identities below are literal address-space, byte-offset, and width tuples. Branch targets come from the fixture's explicit FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; neither register names nor source types imply one.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| partial_register_feedback | fixture_explicit_preserving_register_slices | no | register:0x82:4 -> register:0x80:8 (preserve other bits); register:0x81:2 -> register:0x80:8 (preserve other bits) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| partial_register_feedback | ram:0x8400 | 7 | 19 | 39 | 0 | 0 | yes |

## Query observations

- The fixture adapts AdvancedOverlappingSubregisterWritesThroughLoopJoins from services/decompiler/tests/decompiler_integration_tests.cppm.
- The report applies two explicit preserve-unwritten-bits rules and keeps their alternatives on the join PHI; no other register mapping is inferred.

## Function partial_register_feedback

Entry: ram:0x8400; local graph revision: 1; incomplete CFG: no.

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x8400 | 0 | COPY | register:0x80:8 | register:0x10:8 |
| ram:0x8401 | 0 | COPY | register:0x88:4 | register:0x28:4 |
| ram:0x8402 | 0 | BRANCH | — | const:0x8403:8 |
| ram:0x8403 | 0 | INT_EQUAL | register:0x90:1 | register:0x88:4, const:0x0:4 |
| ram:0x8404 | 0 | CBRANCH | — | const:0x8410:8, register:0x90:1 |
| ram:0x8405 | 0 | COPY | register:0x98:8 | register:0x80:8 |
| ram:0x8406 | 0 | INT_AND | register:0xa0:8 | register:0x88:4, const:0x1:4 |
| ram:0x8407 | 0 | INT_NOTEQUAL | register:0x90:1 | register:0xa0:8, const:0x0:4 |
| ram:0x8408 | 0 | CBRANCH | — | const:0x840b:8, register:0x90:1 |
| ram:0x8409 | 0 | COPY | register:0x82:4 | register:0x20:4 |
| ram:0x840a | 0 | BRANCH | — | const:0x840c:8 |
| ram:0x840b | 0 | COPY | register:0x81:2 | register:0x18:2 |
| ram:0x840c | 0 | INT_RIGHT | register:0xa0:8 | register:0x80:8, const:0x1:4 |
| ram:0x840d | 0 | INT_XOR | register:0x80:8 | register:0xa0:8, register:0x98:8 |
| ram:0x840e | 0 | INT_SUB | register:0x88:4 | register:0x88:4, const:0x1:4 |
| ram:0x840f | 0 | BRANCH | — | const:0x8403:8 |
| ram:0x8410 | 0 | SUBPIECE | unique:0x20:5 | register:0x80:8, const:0x1:4 |
| ram:0x8411 | 0 | INT_ZEXT | register:0x0:8 | unique:0x20:5 |
| ram:0x8412 | 0 | RETURN | — | const:0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x8400 … ram:0x8402\nops=3"]
F0_B2["B2\nram:0x8403 … ram:0x8404\nops=2\nloop header"]
F0_B3["B3\nram:0x8405 … ram:0x8408\nops=4"]
F0_B4["B4\nram:0x8409 … ram:0x840a\nops=2"]
F0_B5["B5\nram:0x840b … ram:0x840b\nops=1"]
F0_B6["B6\nram:0x840c … ram:0x840f\nops=4"]
F0_B7["B7\nram:0x8410 … ram:0x8412\nops=3"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unconditional / in-slot 0| F0_B2
F0_B2 -->|e3 taken / in-slot 0| F0_B7
F0_B2 -->|e4 fallthrough / in-slot 0| F0_B3
F0_B3 -->|e5 taken / in-slot 0| F0_B5
F0_B3 -->|e6 fallthrough / in-slot 0| F0_B4
F0_B4 -->|e7 unconditional / in-slot 0| F0_B6
F0_B5 -->|e8 unconditional / in-slot 1| F0_B6
F0_B6 -->|e9 unconditional / in-slot 1| F0_B2
```

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
| e3 | B2 | 0 | B7 | 0 | taken | register:136:4 == const:0:4 | no |
| e4 | B2 | 0 | B3 | 0 | fallthrough | !(register:136:4 == const:0:4) | no |
| e5 | B3 | 0 | B5 | 0 | taken | register:136:4 == const:0:4 | no |
| e6 | B3 | 0 | B4 | 0 | fallthrough | !(register:136:4 == const:0:4) | no |
| e7 | B4 | 0 | B6 | 0 | unconditional | true | no |
| e8 | B5 | 0 | B6 | 1 | unconditional | true | no |
| e9 | B6 | 0 | B2 | 1 | unconditional | true | yes |

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 SSA output\nregister:0x80:8"]
F0_V2["V2 SSA output\nregister:0x88:4"]
F0_V3["V3 SSA output\nregister:0x90:1"]
F0_V4["V4 SSA output\nregister:0x98:8"]
F0_V5["V5 SSA output\nregister:0xa0:8"]
F0_V6["V6 SSA output\nregister:0x90:1"]
F0_V7["V7 SSA output\nregister:0x82:4"]
F0_V8["V8 SSA output\nregister:0x81:2"]
F0_V9["V9 SSA output\nregister:0xa0:8"]
F0_V10["V10 SSA output\nregister:0x80:8"]
F0_V11["V11 SSA output\nregister:0x88:4"]
F0_V12["V12 SSA output\nunique:0x20:5"]
F0_V13["V13 SSA output\nregister:0x0:8"]
F0_V14["V14 local entry\nregister:0x10:8"]
F0_V15["V15 local entry\nregister:0x28:4"]
F0_V16["V16 constant\nconst:0x8403:8\n0x8403"]
F0_V17["V17 PHI\nregister:0x88:4"]
F0_V18["V18 constant\nconst:0x0:4\n0x0"]
F0_V19["V19 constant\nconst:0x8410:8\n0x8410"]
F0_V20["V20 PHI\nregister:0x80:8"]
F0_V21["V21 constant\nconst:0x1:4\n0x1"]
F0_V22["V22 constant\nconst:0x840b:8\n0x840b"]
F0_V23["V23 PHI\nregister:0x20:4"]
F0_V24["V24 local entry\nregister:0x20:4"]
F0_V25["V25 PHI\nregister:0x20:4"]
F0_V26["V26 PHI\nregister:0x20:4"]
F0_V27["V27 PHI\nregister:0x20:4"]
F0_V28["V28 constant\nconst:0x840c:8\n0x840c"]
F0_V29["V29 PHI\nregister:0x18:2"]
F0_V30["V30 local entry\nregister:0x18:2"]
F0_V31["V31 PHI\nregister:0x18:2"]
F0_V32["V32 PHI\nregister:0x18:2"]
F0_V33["V33 PHI\nregister:0x18:2"]
F0_V34["V34 PHI\nregister:0x80:8"]
F0_V35["V35 register composition\nregister:0x80:8"]
F0_V36["V36 register composition\nregister:0x80:8"]
F0_V37["V37 PHI\nregister:0x98:8"]
F0_V38["V38 PHI\nregister:0x88:4"]
F0_V39["V39 constant\nconst:0x0:8\n0x0"]
F0_O1["O1 COPY\nB1"]
F0_V14 -->|input 0| F0_O1
F0_O1 --> F0_V1
F0_O2["O2 COPY\nB1"]
F0_V15 -->|input 0| F0_O2
F0_O2 --> F0_V2
F0_O3["O3 BRANCH\nB1"]
F0_V16 -->|input 0| F0_O3
F0_O4["O4 INT_EQUAL\nB2"]
F0_V17 -->|input 0| F0_O4
F0_V18 -->|input 1| F0_O4
F0_O4 --> F0_V3
F0_O5["O5 CBRANCH\nB2"]
F0_V19 -->|input 0| F0_O5
F0_V3 -->|input 1| F0_O5
F0_O6["O6 COPY\nB3"]
F0_V20 -->|input 0| F0_O6
F0_O6 --> F0_V4
F0_O7["O7 INT_AND\nB3"]
F0_V17 -->|input 0| F0_O7
F0_V21 -->|input 1| F0_O7
F0_O7 --> F0_V5
F0_O8["O8 INT_NOTEQUAL\nB3"]
F0_V5 -->|input 0| F0_O8
F0_V18 -->|input 1| F0_O8
F0_O8 --> F0_V6
F0_O9["O9 CBRANCH\nB3"]
F0_V22 -->|input 0| F0_O9
F0_V6 -->|input 1| F0_O9
F0_O10["O10 COPY\nB4"]
F0_V23 -->|input 0| F0_O10
F0_O10 --> F0_V7
F0_O11["O11 BRANCH\nB4"]
F0_V28 -->|input 0| F0_O11
F0_O12["O12 COPY\nB5"]
F0_V29 -->|input 0| F0_O12
F0_O12 --> F0_V8
F0_O13["O13 INT_RIGHT\nB6"]
F0_V34 -->|input 0| F0_O13
F0_V21 -->|input 1| F0_O13
F0_O13 --> F0_V9
F0_O14["O14 INT_XOR\nB6"]
F0_V9 -->|input 0| F0_O14
F0_V37 -->|input 1| F0_O14
F0_O14 --> F0_V10
F0_O15["O15 INT_SUB\nB6"]
F0_V38 -->|input 0| F0_O15
F0_V21 -->|input 1| F0_O15
F0_O15 --> F0_V11
F0_O16["O16 BRANCH\nB6"]
F0_V16 -->|input 0| F0_O16
F0_O17["O17 SUBPIECE\nB7"]
F0_V20 -->|input 0| F0_O17
F0_V21 -->|input 1| F0_O17
F0_O17 --> F0_V12
F0_O18["O18 INT_ZEXT\nB7"]
F0_V12 -->|input 0| F0_O18
F0_O18 --> F0_V13
F0_O19["O19 RETURN\nB7"]
F0_V39 -->|input 0| F0_O19
F0_V2 -->|phi e2 slot 0| F0_V17
F0_V11 -->|phi e9 slot 1| F0_V17
F0_V1 -->|phi e2 slot 0| F0_V20
F0_V10 -->|phi e9 slot 1| F0_V20
F0_V24 -->|phi e2 slot 0| F0_V23
F0_V25 -->|phi e9 slot 1| F0_V23
F0_V26 -->|phi e7 slot 0| F0_V25
F0_V27 -->|phi e8 slot 1| F0_V25
F0_V30 -->|phi e2 slot 0| F0_V29
F0_V31 -->|phi e9 slot 1| F0_V29
F0_V32 -->|phi e7 slot 0| F0_V31
F0_V33 -->|phi e8 slot 1| F0_V31
F0_V35 -->|phi e7 slot 0| F0_V34
F0_V36 -->|phi e8 slot 1| F0_V34
F0_V4 -->|phi e7 slot 0| F0_V37
F0_V4 -->|phi e8 slot 1| F0_V37
F0_V17 -->|phi e7 slot 0| F0_V38
F0_V17 -->|phi e8 slot 1| F0_V38
F0_V20 -->|preserved prior bits| F0_V35
F0_V7 -->|written register:0x82:4| F0_V35
F0_V20 -->|preserved prior bits| F0_V36
F0_V8 -->|written register:0x81:2| F0_V36
```

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x8400 + 0 | COPY | V14 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x8401 + 0 | COPY | V15 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x8402 + 0 | BRANCH | V16 | — | true | exact under CFG |
| O4 | B2 | ram:0x8403 + 0 | INT_EQUAL | V17, V18 | V3 | unknown(widened:true) | incomplete |
| O5 | B2 | ram:0x8404 + 0 | CBRANCH | V19, V3 | — | unknown(widened:true) | incomplete |
| O6 | B3 | ram:0x8405 + 0 | COPY | V20 | V4 | unknown(cfg_path) | incomplete |
| O7 | B3 | ram:0x8406 + 0 | INT_AND | V17, V21 | V5 | unknown(cfg_path) | incomplete |
| O8 | B3 | ram:0x8407 + 0 | INT_NOTEQUAL | V5, V18 | V6 | unknown(cfg_path) | incomplete |
| O9 | B3 | ram:0x8408 + 0 | CBRANCH | V22, V6 | — | unknown(cfg_path) | incomplete |
| O10 | B4 | ram:0x8409 + 0 | COPY | V23 | V7 | unknown(cfg_path) | incomplete |
| O11 | B4 | ram:0x840a + 0 | BRANCH | V28 | — | unknown(cfg_path) | incomplete |
| O12 | B5 | ram:0x840b + 0 | COPY | V29 | V8 | unknown(cfg_path) | incomplete |
| O13 | B6 | ram:0x840c + 0 | INT_RIGHT | V34, V21 | V9 | unknown(cfg_path) | incomplete |
| O14 | B6 | ram:0x840d + 0 | INT_XOR | V9, V37 | V10 | unknown(cfg_path) | incomplete |
| O15 | B6 | ram:0x840e + 0 | INT_SUB | V38, V21 | V11 | unknown(cfg_path) | incomplete |
| O16 | B6 | ram:0x840f + 0 | BRANCH | V16 | — | unknown(cfg_path) | incomplete |
| O17 | B7 | ram:0x8410 + 0 | SUBPIECE | V20, V21 | V12 | unknown(cfg_path) | incomplete |
| O18 | B7 | ram:0x8411 + 0 | INT_ZEXT | V12 | V13 | unknown(cfg_path) | incomplete |
| O19 | B7 | ram:0x8412 + 0 | RETURN | V39 | — | unknown(cfg_path) | incomplete |

### SSA values and sparse entries

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | register:0x80:8 | O1 | — |  | yes |
| V2 | SSA output | register:0x88:4 | O2 | — |  | yes |
| V3 | SSA output | register:0x90:1 | O4 | — |  | yes |
| V4 | SSA output | register:0x98:8 | O6 | — |  | yes |
| V5 | SSA output | register:0xa0:8 | O7 | — |  | yes |
| V6 | SSA output | register:0x90:1 | O8 | — |  | yes |
| V7 | SSA output | register:0x82:4 | O10 | — |  | yes |
| V8 | SSA output | register:0x81:2 | O12 | — |  | yes |
| V9 | SSA output | register:0xa0:8 | O13 | — |  | yes |
| V10 | SSA output | register:0x80:8 | O14 | — |  | yes |
| V11 | SSA output | register:0x88:4 | O15 | — |  | yes |
| V12 | SSA output | unique:0x20:5 | O17 | — |  | yes |
| V13 | SSA output | register:0x0:8 | O18 | — |  | yes |
| V14 | local entry | register:0x10:8 | — | — |  | yes |
| V15 | local entry | register:0x28:4 | — | — |  | yes |
| V16 | constant | const:0x8403:8 | — | 0x8403 |  | yes |
| V17 | PHI | register:0x88:4 | — | — | V2 via e2[slot 0], V11 via e9[slot 1] | yes |
| V18 | constant | const:0x0:4 | — | 0x0 |  | yes |
| V19 | constant | const:0x8410:8 | — | 0x8410 |  | yes |
| V20 | PHI | register:0x80:8 | — | — | V1 via e2[slot 0], V10 via e9[slot 1] | yes |
| V21 | constant | const:0x1:4 | — | 0x1 |  | yes |
| V22 | constant | const:0x840b:8 | — | 0x840b |  | yes |
| V23 | PHI | register:0x20:4 | — | — | V24 via e2[slot 0], V25 via e9[slot 1] | yes |
| V24 | local entry | register:0x20:4 | — | — |  | yes |
| V25 | PHI | register:0x20:4 | — | — | V26 via e7[slot 0], V27 via e8[slot 1] | yes |
| V26 | PHI | register:0x20:4 | — | — |  | yes |
| V27 | PHI | register:0x20:4 | — | — |  | yes |
| V28 | constant | const:0x840c:8 | — | 0x840c |  | yes |
| V29 | PHI | register:0x18:2 | — | — | V30 via e2[slot 0], V31 via e9[slot 1] | yes |
| V30 | local entry | register:0x18:2 | — | — |  | yes |
| V31 | PHI | register:0x18:2 | — | — | V32 via e7[slot 0], V33 via e8[slot 1] | yes |
| V32 | PHI | register:0x18:2 | — | — |  | yes |
| V33 | PHI | register:0x18:2 | — | — |  | yes |
| V34 | PHI | register:0x80:8 | — | — | V35 via e7[slot 0], V36 via e8[slot 1] | yes |
| V35 | register composition | register:0x80:8 | O10 | — | V20, V7; write register:0x82:4; preserve other bits | yes |
| V36 | register composition | register:0x80:8 | O12 | — | V20, V8; write register:0x81:2; preserve other bits | yes |
| V37 | PHI | register:0x98:8 | — | — | V4 via e7[slot 0], V4 via e8[slot 1] | yes |
| V38 | PHI | register:0x88:4 | — | — | V17 via e7[slot 0], V17 via e8[slot 1] | yes |
| V39 | constant | const:0x0:8 | — | 0x0 |  | yes |

### Actual local input reads

| Storage | Operation | Input ordinal |
|---|---:|---:|
| register:0x10:8 | O1 | 0 |
| register:0x28:4 | O2 | 0 |
| register:0x88:4 | O4 | 0 |
| register:0x90:1 | O5 | 1 |
| register:0x80:8 | O6 | 0 |
| register:0x88:4 | O7 | 0 |
| register:0xa0:8 | O8 | 0 |
| register:0x90:1 | O9 | 1 |
| register:0x20:4 | O10 | 0 |
| register:0x18:2 | O12 | 0 |
| register:0x80:8 | O13 | 0 |
| register:0xa0:8 | O14 | 0 |
| register:0x98:8 | O14 | 1 |
| register:0x88:4 | O15 | 0 |
| register:0x80:8 | O17 | 0 |
| unique:0x20:5 | O18 | 0 |

| Input storage | Local read certainty |
|---|---|
| register:0x0:8 | proven no |
| register:0x80:8 | may read |
| register:0x81:2 | proven no |
| register:0x82:4 | proven no |
| register:0x88:4 | may read |
| register:0x90:1 | may read |
| register:0x98:8 | may read |
| register:0xa0:8 | may read |
| register:0x10:8 | must read |
| register:0x18:2 | may read |
| register:0x20:4 | may read |
| register:0x28:4 | must read |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

