# Global DFG Integration Report: IrreducibleThreeEntryStateMachine

A three-entry irreducible Low P-code loop updates a wrapping state and exits when its path budget reaches zero.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. No decompiler High P-code, source type, prototype parameter list, or user variable name participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register and stack identities below are literal address-space, byte-offset, and width tuples. Branch targets come from the fixture's explicit FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; neither register names nor source types imply one.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| irreducible_state_machine | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| irreducible_state_machine | ram:0x8000 | 13 | 35 | 43 | 0 | 0 | yes |

## Query observations

- The fixture preserves separate A/B/C branch destinations and cyclic back edges.
- Expected invariants: at least seven basic blocks, one INT_MULT operation, loop headers, and edge-indexed PHIs.

## Function irreducible_state_machine

Entry: ram:0x8000; local graph revision: 1; incomplete CFG: no.

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x8000 | 0 | COPY | register:0x80:4 | register:0x10:4 |
| ram:0x8001 | 0 | COPY | register:0x88:4 | register:0x18:4 |
| ram:0x8002 | 0 | INT_AND | register:0x90:4 | register:0x20:4, const:0x3:4 |
| ram:0x8003 | 0 | INT_EQUAL | register:0xa0:1 | register:0x90:4, const:0x0:4 |
| ram:0x8004 | 0 | CBRANCH | — | const:0x8008:8, register:0xa0:1 |
| ram:0x8005 | 0 | INT_EQUAL | register:0xa0:1 | register:0x90:4, const:0x1:4 |
| ram:0x8006 | 0 | CBRANCH | — | const:0x8010:8, register:0xa0:1 |
| ram:0x8007 | 0 | BRANCH | — | const:0x8018:8 |
| ram:0x8008 | 0 | INT_EQUAL | register:0xa0:1 | register:0x88:4, const:0x0:4 |
| ram:0x8009 | 0 | CBRANCH | — | const:0x8021:8, register:0xa0:1 |
| ram:0x800a | 0 | INT_SUB | register:0x88:4 | register:0x88:4, const:0x1:4 |
| ram:0x800b | 0 | INT_XOR | register:0x80:4 | register:0x80:4, const:0x1:4 |
| ram:0x800c | 0 | INT_AND | register:0x98:4 | register:0x80:4, const:0x1:4 |
| ram:0x800d | 0 | INT_NOTEQUAL | register:0xa0:1 | register:0x98:4, const:0x0:4 |
| ram:0x800e | 0 | CBRANCH | — | const:0x8010:8, register:0xa0:1 |
| ram:0x800f | 0 | BRANCH | — | const:0x8018:8 |
| ram:0x8010 | 0 | INT_EQUAL | register:0xa0:1 | register:0x88:4, const:0x0:4 |
| ram:0x8011 | 0 | CBRANCH | — | const:0x8021:8, register:0xa0:1 |
| ram:0x8012 | 0 | INT_SUB | register:0x88:4 | register:0x88:4, const:0x1:4 |
| ram:0x8013 | 0 | INT_ADD | register:0x80:4 | register:0x80:4, const:0x3:4 |
| ram:0x8014 | 0 | INT_AND | register:0x98:4 | register:0x80:4, const:0x3:4 |
| ram:0x8015 | 0 | INT_EQUAL | register:0xa0:1 | register:0x98:4, const:0x0:4 |
| ram:0x8016 | 0 | CBRANCH | — | const:0x8018:8, register:0xa0:1 |
| ram:0x8017 | 0 | BRANCH | — | const:0x8008:8 |
| ram:0x8018 | 0 | INT_EQUAL | register:0xa0:1 | register:0x88:4, const:0x0:4 |
| ram:0x8019 | 0 | CBRANCH | — | const:0x8021:8, register:0xa0:1 |
| ram:0x801a | 0 | INT_SUB | register:0x88:4 | register:0x88:4, const:0x1:4 |
| ram:0x801b | 0 | INT_MULT | register:0x80:4 | register:0x80:4, const:0x5:4 |
| ram:0x801c | 0 | INT_ADD | register:0x80:4 | register:0x80:4, const:0x7:4 |
| ram:0x801d | 0 | INT_AND | register:0x98:4 | register:0x80:4, const:0x80000000:4 |
| ram:0x801e | 0 | INT_NOTEQUAL | register:0xa0:1 | register:0x98:4, const:0x0:4 |
| ram:0x801f | 0 | CBRANCH | — | const:0x8008:8, register:0xa0:1 |
| ram:0x8020 | 0 | BRANCH | — | const:0x8010:8 |
| ram:0x8021 | 0 | COPY | register:0x0:4 | register:0x80:4 |
| ram:0x8022 | 0 | RETURN | — | const:0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x8000 … ram:0x8004\nops=5"]
F0_B2["B2\nram:0x8005 … ram:0x8006\nops=2"]
F0_B3["B3\nram:0x8007 … ram:0x8007\nops=1"]
F0_B4["B4\nram:0x8008 … ram:0x8009\nops=2\nloop header"]
F0_B5["B5\nram:0x800a … ram:0x800e\nops=5"]
F0_B6["B6\nram:0x800f … ram:0x800f\nops=1"]
F0_B7["B7\nram:0x8010 … ram:0x8011\nops=2\nloop header"]
F0_B8["B8\nram:0x8012 … ram:0x8016\nops=5"]
F0_B9["B9\nram:0x8017 … ram:0x8017\nops=1"]
F0_B10["B10\nram:0x8018 … ram:0x8019\nops=2"]
F0_B11["B11\nram:0x801a … ram:0x801f\nops=6"]
F0_B12["B12\nram:0x8020 … ram:0x8020\nops=1"]
F0_B13["B13\nram:0x8021 … ram:0x8022\nops=2"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B4
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 taken / in-slot 0| F0_B7
F0_B2 -->|e5 fallthrough / in-slot 0| F0_B3
F0_B3 -->|e6 unconditional / in-slot 0| F0_B10
F0_B4 -->|e7 taken / in-slot 0| F0_B13
F0_B4 -->|e8 fallthrough / in-slot 0| F0_B5
F0_B5 -->|e9 taken / in-slot 1| F0_B7
F0_B5 -->|e10 fallthrough / in-slot 0| F0_B6
F0_B6 -->|e11 unconditional / in-slot 1| F0_B10
F0_B7 -->|e12 taken / in-slot 1| F0_B13
F0_B7 -->|e13 fallthrough / in-slot 0| F0_B8
F0_B8 -->|e14 taken / in-slot 2| F0_B10
F0_B8 -->|e15 fallthrough / in-slot 0| F0_B9
F0_B9 -->|e16 unconditional / in-slot 1| F0_B4
F0_B10 -->|e17 taken / in-slot 2| F0_B13
F0_B10 -->|e18 fallthrough / in-slot 0| F0_B11
F0_B11 -->|e19 taken / in-slot 2| F0_B4
F0_B11 -->|e20 fallthrough / in-slot 0| F0_B12
F0_B12 -->|e21 unconditional / in-slot 2| F0_B7
```

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | register:144:4 == const:0:4 | no |
| e3 | B1 | 0 | B2 | 0 | fallthrough | !(register:144:4 == const:0:4) | no |
| e4 | B2 | 0 | B7 | 0 | taken | register:144:4 == const:0:4 | no |
| e5 | B2 | 0 | B3 | 0 | fallthrough | !(register:144:4 == const:0:4) | no |
| e6 | B3 | 0 | B10 | 0 | unconditional | true | no |
| e7 | B4 | 0 | B13 | 0 | taken | register:144:4 == const:0:4 | no |
| e8 | B4 | 0 | B5 | 0 | fallthrough | !(register:144:4 == const:0:4) | no |
| e9 | B5 | 0 | B7 | 1 | taken | register:144:4 == const:0:4 | no |
| e10 | B5 | 0 | B6 | 0 | fallthrough | !(register:144:4 == const:0:4) | no |
| e11 | B6 | 0 | B10 | 1 | unconditional | true | no |
| e12 | B7 | 0 | B13 | 1 | taken | register:144:4 == const:0:4 | no |
| e13 | B7 | 0 | B8 | 0 | fallthrough | !(register:144:4 == const:0:4) | no |
| e14 | B8 | 0 | B10 | 2 | taken | register:144:4 == const:0:4 | no |
| e15 | B8 | 0 | B9 | 0 | fallthrough | !(register:144:4 == const:0:4) | no |
| e16 | B9 | 0 | B4 | 1 | unconditional | true | yes |
| e17 | B10 | 0 | B13 | 2 | taken | register:144:4 == const:0:4 | no |
| e18 | B10 | 0 | B11 | 0 | fallthrough | !(register:144:4 == const:0:4) | no |
| e19 | B11 | 0 | B4 | 2 | taken | register:144:4 == const:0:4 | yes |
| e20 | B11 | 0 | B12 | 0 | fallthrough | !(register:144:4 == const:0:4) | no |
| e21 | B12 | 0 | B7 | 2 | unconditional | true | yes |

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 SSA output\nregister:0x80:4"]
F0_V2["V2 SSA output\nregister:0x88:4"]
F0_V3["V3 SSA output\nregister:0x90:4"]
F0_V4["V4 SSA output\nregister:0xa0:1"]
F0_V5["V5 SSA output\nregister:0xa0:1"]
F0_V6["V6 SSA output\nregister:0xa0:1"]
F0_V7["V7 SSA output\nregister:0x88:4"]
F0_V8["V8 SSA output\nregister:0x80:4"]
F0_V9["V9 SSA output\nregister:0x98:4"]
F0_V10["V10 SSA output\nregister:0xa0:1"]
F0_V11["V11 SSA output\nregister:0xa0:1"]
F0_V12["V12 SSA output\nregister:0x88:4"]
F0_V13["V13 SSA output\nregister:0x80:4"]
F0_V14["V14 SSA output\nregister:0x98:4"]
F0_V15["V15 SSA output\nregister:0xa0:1"]
F0_V16["V16 SSA output\nregister:0xa0:1"]
F0_V17["V17 SSA output\nregister:0x88:4"]
F0_V18["V18 SSA output\nregister:0x80:4"]
F0_V19["V19 SSA output\nregister:0x80:4"]
F0_V20["V20 SSA output\nregister:0x98:4"]
F0_V21["V21 SSA output\nregister:0xa0:1"]
F0_V22["V22 SSA output\nregister:0x0:4"]
F0_V23["V23 local entry\nregister:0x10:4"]
F0_V24["V24 local entry\nregister:0x18:4"]
F0_V25["V25 local entry\nregister:0x20:4"]
F0_V26["V26 constant\nconst:0x3:4\n0x3"]
F0_V27["V27 constant\nconst:0x0:4\n0x0"]
F0_V28["V28 constant\nconst:0x8008:8\n0x8008"]
F0_V29["V29 constant\nconst:0x1:4\n0x1"]
F0_V30["V30 constant\nconst:0x8010:8\n0x8010"]
F0_V31["V31 constant\nconst:0x8018:8\n0x8018"]
F0_V32["V32 PHI\nregister:0x88:4"]
F0_V33["V33 constant\nconst:0x8021:8\n0x8021"]
F0_V34["V34 PHI\nregister:0x80:4"]
F0_V35["V35 PHI\nregister:0x88:4"]
F0_V36["V36 PHI\nregister:0x80:4"]
F0_V37["V37 PHI\nregister:0x88:4"]
F0_V38["V38 PHI\nregister:0x80:4"]
F0_V39["V39 constant\nconst:0x5:4\n0x5"]
F0_V40["V40 constant\nconst:0x7:4\n0x7"]
F0_V41["V41 constant\nconst:0x80000000:4\n0x80000000"]
F0_V42["V42 PHI\nregister:0x80:4"]
F0_V43["V43 constant\nconst:0x0:8\n0x0"]
F0_O1["O1 COPY\nB1"]
F0_V23 -->|input 0| F0_O1
F0_O1 --> F0_V1
F0_O2["O2 COPY\nB1"]
F0_V24 -->|input 0| F0_O2
F0_O2 --> F0_V2
F0_O3["O3 INT_AND\nB1"]
F0_V25 -->|input 0| F0_O3
F0_V26 -->|input 1| F0_O3
F0_O3 --> F0_V3
F0_O4["O4 INT_EQUAL\nB1"]
F0_V3 -->|input 0| F0_O4
F0_V27 -->|input 1| F0_O4
F0_O4 --> F0_V4
F0_O5["O5 CBRANCH\nB1"]
F0_V28 -->|input 0| F0_O5
F0_V4 -->|input 1| F0_O5
F0_O6["O6 INT_EQUAL\nB2"]
F0_V3 -->|input 0| F0_O6
F0_V29 -->|input 1| F0_O6
F0_O6 --> F0_V5
F0_O7["O7 CBRANCH\nB2"]
F0_V30 -->|input 0| F0_O7
F0_V5 -->|input 1| F0_O7
F0_O8["O8 BRANCH\nB3"]
F0_V31 -->|input 0| F0_O8
F0_O9["O9 INT_EQUAL\nB4"]
F0_V32 -->|input 0| F0_O9
F0_V27 -->|input 1| F0_O9
F0_O9 --> F0_V6
F0_O10["O10 CBRANCH\nB4"]
F0_V33 -->|input 0| F0_O10
F0_V6 -->|input 1| F0_O10
F0_O11["O11 INT_SUB\nB5"]
F0_V32 -->|input 0| F0_O11
F0_V29 -->|input 1| F0_O11
F0_O11 --> F0_V7
F0_O12["O12 INT_XOR\nB5"]
F0_V34 -->|input 0| F0_O12
F0_V29 -->|input 1| F0_O12
F0_O12 --> F0_V8
F0_O13["O13 INT_AND\nB5"]
F0_V8 -->|input 0| F0_O13
F0_V29 -->|input 1| F0_O13
F0_O13 --> F0_V9
F0_O14["O14 INT_NOTEQUAL\nB5"]
F0_V9 -->|input 0| F0_O14
F0_V27 -->|input 1| F0_O14
F0_O14 --> F0_V10
F0_O15["O15 CBRANCH\nB5"]
F0_V30 -->|input 0| F0_O15
F0_V10 -->|input 1| F0_O15
F0_O16["O16 BRANCH\nB6"]
F0_V31 -->|input 0| F0_O16
F0_O17["O17 INT_EQUAL\nB7"]
F0_V35 -->|input 0| F0_O17
F0_V27 -->|input 1| F0_O17
F0_O17 --> F0_V11
F0_O18["O18 CBRANCH\nB7"]
F0_V33 -->|input 0| F0_O18
F0_V11 -->|input 1| F0_O18
F0_O19["O19 INT_SUB\nB8"]
F0_V35 -->|input 0| F0_O19
F0_V29 -->|input 1| F0_O19
F0_O19 --> F0_V12
F0_O20["O20 INT_ADD\nB8"]
F0_V36 -->|input 0| F0_O20
F0_V26 -->|input 1| F0_O20
F0_O20 --> F0_V13
F0_O21["O21 INT_AND\nB8"]
F0_V13 -->|input 0| F0_O21
F0_V26 -->|input 1| F0_O21
F0_O21 --> F0_V14
F0_O22["O22 INT_EQUAL\nB8"]
F0_V14 -->|input 0| F0_O22
F0_V27 -->|input 1| F0_O22
F0_O22 --> F0_V15
F0_O23["O23 CBRANCH\nB8"]
F0_V31 -->|input 0| F0_O23
F0_V15 -->|input 1| F0_O23
F0_O24["O24 BRANCH\nB9"]
F0_V28 -->|input 0| F0_O24
F0_O25["O25 INT_EQUAL\nB10"]
F0_V37 -->|input 0| F0_O25
F0_V27 -->|input 1| F0_O25
F0_O25 --> F0_V16
F0_O26["O26 CBRANCH\nB10"]
F0_V33 -->|input 0| F0_O26
F0_V16 -->|input 1| F0_O26
F0_O27["O27 INT_SUB\nB11"]
F0_V37 -->|input 0| F0_O27
F0_V29 -->|input 1| F0_O27
F0_O27 --> F0_V17
F0_O28["O28 INT_MULT\nB11"]
F0_V38 -->|input 0| F0_O28
F0_V39 -->|input 1| F0_O28
F0_O28 --> F0_V18
F0_O29["O29 INT_ADD\nB11"]
F0_V18 -->|input 0| F0_O29
F0_V40 -->|input 1| F0_O29
F0_O29 --> F0_V19
F0_O30["O30 INT_AND\nB11"]
F0_V19 -->|input 0| F0_O30
F0_V41 -->|input 1| F0_O30
F0_O30 --> F0_V20
F0_O31["O31 INT_NOTEQUAL\nB11"]
F0_V20 -->|input 0| F0_O31
F0_V27 -->|input 1| F0_O31
F0_O31 --> F0_V21
F0_O32["O32 CBRANCH\nB11"]
F0_V28 -->|input 0| F0_O32
F0_V21 -->|input 1| F0_O32
F0_O33["O33 BRANCH\nB12"]
F0_V30 -->|input 0| F0_O33
F0_O34["O34 COPY\nB13"]
F0_V42 -->|input 0| F0_O34
F0_O34 --> F0_V22
F0_O35["O35 RETURN\nB13"]
F0_V43 -->|input 0| F0_O35
F0_V2 -->|phi e2 slot 0| F0_V32
F0_V12 -->|phi e16 slot 1| F0_V32
F0_V17 -->|phi e19 slot 2| F0_V32
F0_V1 -->|phi e2 slot 0| F0_V34
F0_V13 -->|phi e16 slot 1| F0_V34
F0_V19 -->|phi e19 slot 2| F0_V34
F0_V2 -->|phi e4 slot 0| F0_V35
F0_V7 -->|phi e9 slot 1| F0_V35
F0_V17 -->|phi e21 slot 2| F0_V35
F0_V1 -->|phi e4 slot 0| F0_V36
F0_V8 -->|phi e9 slot 1| F0_V36
F0_V19 -->|phi e21 slot 2| F0_V36
F0_V2 -->|phi e6 slot 0| F0_V37
F0_V7 -->|phi e11 slot 1| F0_V37
F0_V12 -->|phi e14 slot 2| F0_V37
F0_V1 -->|phi e6 slot 0| F0_V38
F0_V8 -->|phi e11 slot 1| F0_V38
F0_V13 -->|phi e14 slot 2| F0_V38
F0_V34 -->|phi e7 slot 0| F0_V42
F0_V36 -->|phi e12 slot 1| F0_V42
F0_V38 -->|phi e17 slot 2| F0_V42
```

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x8000 + 0 | COPY | V23 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x8001 + 0 | COPY | V24 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x8002 + 0 | INT_AND | V25, V26 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x8003 + 0 | INT_EQUAL | V3, V27 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x8004 + 0 | CBRANCH | V28, V4 | — | true | exact under CFG |
| O6 | B2 | ram:0x8005 + 0 | INT_EQUAL | V3, V29 | V5 | (true && !(register:144:4 == const:0:4)) | exact under CFG |
| O7 | B2 | ram:0x8006 + 0 | CBRANCH | V30, V5 | — | (true && !(register:144:4 == const:0:4)) | exact under CFG |
| O8 | B3 | ram:0x8007 + 0 | BRANCH | V31 | — | ((true && !(register:144:4 == const:0:4)) && !(register:144:4 == const:0:4)) | exact under CFG |
| O9 | B4 | ram:0x8008 + 0 | INT_EQUAL | V32, V27 | V6 | unknown(widened:(true && register:144:4 == const:0:4)) | incomplete |
| O10 | B4 | ram:0x8009 + 0 | CBRANCH | V33, V6 | — | unknown(widened:(true && register:144:4 == const:0:4)) | incomplete |
| O11 | B5 | ram:0x800a + 0 | INT_SUB | V32, V29 | V7 | unknown(cfg_path) | incomplete |
| O12 | B5 | ram:0x800b + 0 | INT_XOR | V34, V29 | V8 | unknown(cfg_path) | incomplete |
| O13 | B5 | ram:0x800c + 0 | INT_AND | V8, V29 | V9 | unknown(cfg_path) | incomplete |
| O14 | B5 | ram:0x800d + 0 | INT_NOTEQUAL | V9, V27 | V10 | unknown(cfg_path) | incomplete |
| O15 | B5 | ram:0x800e + 0 | CBRANCH | V30, V10 | — | unknown(cfg_path) | incomplete |
| O16 | B6 | ram:0x800f + 0 | BRANCH | V31 | — | unknown(cfg_path) | incomplete |
| O17 | B7 | ram:0x8010 + 0 | INT_EQUAL | V35, V27 | V11 | unknown(widened:((true && !(register:144:4 == const:0:4)) && register:144:4 == const:0:4)) | incomplete |
| O18 | B7 | ram:0x8011 + 0 | CBRANCH | V33, V11 | — | unknown(widened:((true && !(register:144:4 == const:0:4)) && register:144:4 == const:0:4)) | incomplete |
| O19 | B8 | ram:0x8012 + 0 | INT_SUB | V35, V29 | V12 | unknown(cfg_path) | incomplete |
| O20 | B8 | ram:0x8013 + 0 | INT_ADD | V36, V26 | V13 | unknown(cfg_path) | incomplete |
| O21 | B8 | ram:0x8014 + 0 | INT_AND | V13, V26 | V14 | unknown(cfg_path) | incomplete |
| O22 | B8 | ram:0x8015 + 0 | INT_EQUAL | V14, V27 | V15 | unknown(cfg_path) | incomplete |
| O23 | B8 | ram:0x8016 + 0 | CBRANCH | V31, V15 | — | unknown(cfg_path) | incomplete |
| O24 | B9 | ram:0x8017 + 0 | BRANCH | V28 | — | unknown(cfg_path) | incomplete |
| O25 | B10 | ram:0x8018 + 0 | INT_EQUAL | V37, V27 | V16 | unknown(widened:((true && !(register:144:4 == const:0:4)) && !(register:144:4 == const:0:4))) | incomplete |
| O26 | B10 | ram:0x8019 + 0 | CBRANCH | V33, V16 | — | unknown(widened:((true && !(register:144:4 == const:0:4)) && !(register:144:4 == const:0:4))) | incomplete |
| O27 | B11 | ram:0x801a + 0 | INT_SUB | V37, V29 | V17 | unknown(cfg_path) | incomplete |
| O28 | B11 | ram:0x801b + 0 | INT_MULT | V38, V39 | V18 | unknown(cfg_path) | incomplete |
| O29 | B11 | ram:0x801c + 0 | INT_ADD | V18, V40 | V19 | unknown(cfg_path) | incomplete |
| O30 | B11 | ram:0x801d + 0 | INT_AND | V19, V41 | V20 | unknown(cfg_path) | incomplete |
| O31 | B11 | ram:0x801e + 0 | INT_NOTEQUAL | V20, V27 | V21 | unknown(cfg_path) | incomplete |
| O32 | B11 | ram:0x801f + 0 | CBRANCH | V28, V21 | — | unknown(cfg_path) | incomplete |
| O33 | B12 | ram:0x8020 + 0 | BRANCH | V30 | — | unknown(cfg_path) | incomplete |
| O34 | B13 | ram:0x8021 + 0 | COPY | V42 | V22 | unknown(cfg_path) | incomplete |
| O35 | B13 | ram:0x8022 + 0 | RETURN | V43 | — | unknown(cfg_path) | incomplete |

### SSA values and sparse entries

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | register:0x80:4 | O1 | — |  | yes |
| V2 | SSA output | register:0x88:4 | O2 | — |  | yes |
| V3 | SSA output | register:0x90:4 | O3 | — |  | yes |
| V4 | SSA output | register:0xa0:1 | O4 | — |  | yes |
| V5 | SSA output | register:0xa0:1 | O6 | — |  | yes |
| V6 | SSA output | register:0xa0:1 | O9 | — |  | yes |
| V7 | SSA output | register:0x88:4 | O11 | — |  | yes |
| V8 | SSA output | register:0x80:4 | O12 | — |  | yes |
| V9 | SSA output | register:0x98:4 | O13 | — |  | yes |
| V10 | SSA output | register:0xa0:1 | O14 | — |  | yes |
| V11 | SSA output | register:0xa0:1 | O17 | — |  | yes |
| V12 | SSA output | register:0x88:4 | O19 | — |  | yes |
| V13 | SSA output | register:0x80:4 | O20 | — |  | yes |
| V14 | SSA output | register:0x98:4 | O21 | — |  | yes |
| V15 | SSA output | register:0xa0:1 | O22 | — |  | yes |
| V16 | SSA output | register:0xa0:1 | O25 | — |  | yes |
| V17 | SSA output | register:0x88:4 | O27 | — |  | yes |
| V18 | SSA output | register:0x80:4 | O28 | — |  | yes |
| V19 | SSA output | register:0x80:4 | O29 | — |  | yes |
| V20 | SSA output | register:0x98:4 | O30 | — |  | yes |
| V21 | SSA output | register:0xa0:1 | O31 | — |  | yes |
| V22 | SSA output | register:0x0:4 | O34 | — |  | yes |
| V23 | local entry | register:0x10:4 | — | — |  | yes |
| V24 | local entry | register:0x18:4 | — | — |  | yes |
| V25 | local entry | register:0x20:4 | — | — |  | yes |
| V26 | constant | const:0x3:4 | — | 0x3 |  | yes |
| V27 | constant | const:0x0:4 | — | 0x0 |  | yes |
| V28 | constant | const:0x8008:8 | — | 0x8008 |  | yes |
| V29 | constant | const:0x1:4 | — | 0x1 |  | yes |
| V30 | constant | const:0x8010:8 | — | 0x8010 |  | yes |
| V31 | constant | const:0x8018:8 | — | 0x8018 |  | yes |
| V32 | PHI | register:0x88:4 | — | — | V2 via e2[slot 0], V12 via e16[slot 1], V17 via e19[slot 2] | yes |
| V33 | constant | const:0x8021:8 | — | 0x8021 |  | yes |
| V34 | PHI | register:0x80:4 | — | — | V1 via e2[slot 0], V13 via e16[slot 1], V19 via e19[slot 2] | yes |
| V35 | PHI | register:0x88:4 | — | — | V2 via e4[slot 0], V7 via e9[slot 1], V17 via e21[slot 2] | yes |
| V36 | PHI | register:0x80:4 | — | — | V1 via e4[slot 0], V8 via e9[slot 1], V19 via e21[slot 2] | yes |
| V37 | PHI | register:0x88:4 | — | — | V2 via e6[slot 0], V7 via e11[slot 1], V12 via e14[slot 2] | yes |
| V38 | PHI | register:0x80:4 | — | — | V1 via e6[slot 0], V8 via e11[slot 1], V13 via e14[slot 2] | yes |
| V39 | constant | const:0x5:4 | — | 0x5 |  | yes |
| V40 | constant | const:0x7:4 | — | 0x7 |  | yes |
| V41 | constant | const:0x80000000:4 | — | 0x80000000 |  | yes |
| V42 | PHI | register:0x80:4 | — | — | V34 via e7[slot 0], V36 via e12[slot 1], V38 via e17[slot 2] | yes |
| V43 | constant | const:0x0:8 | — | 0x0 |  | yes |

### Actual local input reads

| Storage | Operation | Input ordinal |
|---|---:|---:|
| register:0x10:4 | O1 | 0 |
| register:0x18:4 | O2 | 0 |
| register:0x20:4 | O3 | 0 |
| register:0x90:4 | O4 | 0 |
| register:0xa0:1 | O5 | 1 |
| register:0x90:4 | O6 | 0 |
| register:0xa0:1 | O7 | 1 |
| register:0x88:4 | O9 | 0 |
| register:0xa0:1 | O10 | 1 |
| register:0x88:4 | O11 | 0 |
| register:0x80:4 | O12 | 0 |
| register:0x80:4 | O13 | 0 |
| register:0x98:4 | O14 | 0 |
| register:0xa0:1 | O15 | 1 |
| register:0x88:4 | O17 | 0 |
| register:0xa0:1 | O18 | 1 |
| register:0x88:4 | O19 | 0 |
| register:0x80:4 | O20 | 0 |
| register:0x80:4 | O21 | 0 |
| register:0x98:4 | O22 | 0 |
| register:0xa0:1 | O23 | 1 |
| register:0x88:4 | O25 | 0 |
| register:0xa0:1 | O26 | 1 |
| register:0x88:4 | O27 | 0 |
| register:0x80:4 | O28 | 0 |
| register:0x80:4 | O29 | 0 |
| register:0x80:4 | O30 | 0 |
| register:0x98:4 | O31 | 0 |
| register:0xa0:1 | O32 | 1 |
| register:0x80:4 | O34 | 0 |

| Input storage | Local read certainty |
|---|---|
| register:0x0:4 | proven no |
| register:0x80:4 | may read |
| register:0x88:4 | may read |
| register:0x90:4 | may read |
| register:0x98:4 | may read |
| register:0xa0:1 | may read |
| register:0x10:4 | must read |
| register:0x18:4 | must read |
| register:0x20:4 | must read |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

