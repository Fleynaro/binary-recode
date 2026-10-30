# Global DFG Integration Report: GuardedAffineArrayElementKeepsIndexContextExact

The Low P-code reads Element[i].type, branches on type == 1, then reads payload at both i and j. Only the same-element reads may share a guarded type view; equal stride does not transfer the discriminator guard to the distinct runtime element j.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["guarded_affine_array_element<br/>ram:0x848000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-e824a1de0ff89fb8e906f6100b302604c5ff699335b21f02a34e3a20e4c4a587` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| guarded_affine_array_element | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| guarded_affine_array_element | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| guarded_affine_array_element | ram:0x848000 | 3 | 19 | 27 | 0 | 4 | yes |

## Query observations

No interprocedural query was required for this report.


## Function guarded_affine_array_element

Entry: ram:0x848000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Element { unsigned int type; unsigned int payload; };
unsigned int inspect(Element *items, unsigned int i, unsigned int j) {
    if (items[i].type != 1) return 0;
    unsigned int integer_use = items[i].payload;
    float floating_use = as_float(items[i].payload);
    unsigned int other = items[j].payload;
    return integer_use + floating_use + other;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x848000 | 0 | PTRADD | u_848100:8 | RCX, register:0x10:4, 0x20:8 |
| ram:0x848000 | 1 | INT_ADD | u_848108:8 | u_848100:8, 0x8:8 |
| ram:0x848000 | 2 | LOAD | u_848110:4 | 0x1:8, u_848108:8 |
| ram:0x848000 | 3 | INT_EQUAL | u_848118:1 | u_848110:4, 0x1:4 |
| ram:0x848000 | 4 | CBRANCH | — | 0x848004:8, u_848118:1 |
| ram:0x848001 | 0 | RETURN | — | 0x0:8 |
| ram:0x848004 | 0 | PTRADD | u_848120:8 | RCX, register:0x10:4, 0x20:8 |
| ram:0x848004 | 1 | INT_ADD | u_848128:8 | u_848120:8, 0x10:8 |
| ram:0x848004 | 2 | LOAD | u_848130:4 | 0x1:8, u_848128:8 |
| ram:0x848004 | 3 | INT_ADD | u_848138:4 | u_848130:4, 0x1:4 |
| ram:0x848004 | 4 | PTRADD | u_848140:8 | RCX, register:0x10:4, 0x20:8 |
| ram:0x848004 | 5 | INT_ADD | u_848148:8 | u_848140:8, 0x10:8 |
| ram:0x848004 | 6 | LOAD | u_848150:4 | 0x1:8, u_848148:8 |
| ram:0x848004 | 7 | FLOAT_ADD | u_848158:4 | u_848150:4, 0x3f800000:4 |
| ram:0x848004 | 8 | PTRADD | u_848160:8 | RCX, register:0x40:4, 0x20:8 |
| ram:0x848004 | 9 | INT_ADD | u_848168:8 | u_848160:8, 0x10:8 |
| ram:0x848004 | 10 | LOAD | u_848170:4 | 0x1:8, u_848168:8 |
| ram:0x848004 | 11 | INT_ADD | u_848178:4 | u_848170:4, 0x1:4 |
| ram:0x848004 | 12 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x848000 … ram:0x848000\nops=5"]
F0_B2["B2\nram:0x848001 … ram:0x848001\nops=1"]
F0_B3["B3\nram:0x848004 … ram:0x848004\nops=13"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v3[u_848110:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v3[u_848110:4] != 0x1:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V8["V8 SSA output\nu_848138:4"]
F0_V12["V12 SSA output\nu_848158:4"]
F0_V16["V16 SSA output\nu_848178:4"]
F0_V17["V17 local entry\nRCX"]
class F0_V17 entryPoint;
F0_V18["V18 local entry\nregister:0x10:4"]
class F0_V18 entryPoint;
F0_V19["V19 constant\n0x20:8\n0x20"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0x8:8\n0x8"]
class F0_V20 constantValue;
F0_V21["V21 constant\n0x1:8\n0x1"]
class F0_V21 constantValue;
F0_V22["V22 constant\n0x1:4\n0x1"]
class F0_V22 constantValue;
F0_V23["V23 constant\n0x848004:8\n0x848004"]
class F0_V23 constantValue;
F0_V24["V24 constant\n0x0:8\n0x0"]
class F0_V24 constantValue;
F0_V25["V25 constant\n0x10:8\n0x10"]
class F0_V25 constantValue;
F0_V26["V26 constant\n0x3f800000:4\n0x3f800000"]
class F0_V26 constantValue;
F0_V27["V27 local entry\nregister:0x40:4"]
class F0_V27 entryPoint;
F0_O1["O1 PTRADD\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 LOAD\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 INT_EQUAL\nB1"]
F0_O5["O5 CBRANCH\nB1"]
F0_O6["O6 RETURN\nB2"]
F0_O7["O7 PTRADD\nB3"]
F0_O8["O8 INT_ADD\nB3"]
F0_O9["O9 LOAD\nB3"]
class F0_O9 loadStoreOperation;
F0_O10["O10 INT_ADD\nB3"]
F0_O11["O11 PTRADD\nB3"]
F0_O12["O12 INT_ADD\nB3"]
F0_O13["O13 LOAD\nB3"]
class F0_O13 loadStoreOperation;
F0_O14["O14 FLOAT_ADD\nB3"]
F0_O15["O15 PTRADD\nB3"]
F0_O16["O16 INT_ADD\nB3"]
F0_O17["O17 LOAD\nB3"]
class F0_O17 loadStoreOperation;
F0_O18["O18 INT_ADD\nB3"]
F0_O19["O19 RETURN\nB3"]
F0_V17 -->|input 0| F0_O1
F0_V18 -->|input 1| F0_O1
F0_V19 -->|input 2| F0_O1
F0_O1 -->|writes u_848100:8 / input 0| F0_O2
F0_V20 -->|input 1| F0_O2
F0_V21 -->|input 0| F0_O3
F0_O2 -->|writes u_848108:8 / input 1| F0_O3
F0_O3 -->|writes u_848110:4 / input 0| F0_O4
F0_V22 -->|input 1| F0_O4
F0_V23 -->|input 0| F0_O5
F0_O4 -->|writes u_848118:1 / input 1| F0_O5
F0_V24 -->|input 0| F0_O6
F0_V17 -->|input 0| F0_O7
F0_V18 -->|input 1| F0_O7
F0_V19 -->|input 2| F0_O7
F0_O7 -->|writes u_848120:8 / input 0| F0_O8
F0_V25 -->|input 1| F0_O8
F0_V21 -->|input 0| F0_O9
F0_O8 -->|writes u_848128:8 / input 1| F0_O9
F0_O9 -->|writes u_848130:4 / input 0| F0_O10
F0_V22 -->|input 1| F0_O10
F0_O10 -->|writes u_848138:4| F0_V8
F0_V17 -->|input 0| F0_O11
F0_V18 -->|input 1| F0_O11
F0_V19 -->|input 2| F0_O11
F0_O11 -->|writes u_848140:8 / input 0| F0_O12
F0_V25 -->|input 1| F0_O12
F0_V21 -->|input 0| F0_O13
F0_O12 -->|writes u_848148:8 / input 1| F0_O13
F0_O13 -->|writes u_848150:4 / input 0| F0_O14
F0_V26 -->|input 1| F0_O14
F0_O14 -->|writes u_848158:4| F0_V12
F0_V17 -->|input 0| F0_O15
F0_V27 -->|input 1| F0_O15
F0_V19 -->|input 2| F0_O15
F0_O15 -->|writes u_848160:8 / input 0| F0_O16
F0_V25 -->|input 1| F0_O16
F0_V21 -->|input 0| F0_O17
F0_O16 -->|writes u_848168:8 / input 1| F0_O17
F0_O17 -->|writes u_848170:4 / input 0| F0_O18
F0_V22 -->|input 1| F0_O18
F0_O18 -->|writes u_848178:4| F0_V16
F0_V24 -->|input 0| F0_O19
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x848000 + 0 | PTRADD | V17, V18, V19 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x848000 + 1 | INT_ADD | V1, V20 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x848000 + 2 | LOAD | V21, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x848000 + 3 | INT_EQUAL | V3, V22 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x848000 + 4 | CBRANCH | V23, V4 | — | true | exact under CFG |
| O6 | B2 | ram:0x848001 + 0 | RETURN | V24 | — | (true && value:v3[u_848110:4] != 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x848004 + 0 | PTRADD | V17, V18, V19 | V5 | (true && value:v3[u_848110:4] == 0x1:4) | exact under CFG |
| O8 | B3 | ram:0x848004 + 1 | INT_ADD | V5, V25 | V6 | (true && value:v3[u_848110:4] == 0x1:4) | exact under CFG |
| O9 | B3 | ram:0x848004 + 2 | LOAD | V21, V6 | V7 | (true && value:v3[u_848110:4] == 0x1:4) | exact under CFG |
| O10 | B3 | ram:0x848004 + 3 | INT_ADD | V7, V22 | V8 | (true && value:v3[u_848110:4] == 0x1:4) | exact under CFG |
| O11 | B3 | ram:0x848004 + 4 | PTRADD | V17, V18, V19 | V9 | (true && value:v3[u_848110:4] == 0x1:4) | exact under CFG |
| O12 | B3 | ram:0x848004 + 5 | INT_ADD | V9, V25 | V10 | (true && value:v3[u_848110:4] == 0x1:4) | exact under CFG |
| O13 | B3 | ram:0x848004 + 6 | LOAD | V21, V10 | V11 | (true && value:v3[u_848110:4] == 0x1:4) | exact under CFG |
| O14 | B3 | ram:0x848004 + 7 | FLOAT_ADD | V11, V26 | V12 | (true && value:v3[u_848110:4] == 0x1:4) | exact under CFG |
| O15 | B3 | ram:0x848004 + 8 | PTRADD | V17, V27, V19 | V13 | (true && value:v3[u_848110:4] == 0x1:4) | exact under CFG |
| O16 | B3 | ram:0x848004 + 9 | INT_ADD | V13, V25 | V14 | (true && value:v3[u_848110:4] == 0x1:4) | exact under CFG |
| O17 | B3 | ram:0x848004 + 10 | LOAD | V21, V14 | V15 | (true && value:v3[u_848110:4] == 0x1:4) | exact under CFG |
| O18 | B3 | ram:0x848004 + 11 | INT_ADD | V15, V22 | V16 | (true && value:v3[u_848110:4] == 0x1:4) | exact under CFG |
| O19 | B3 | ram:0x848004 + 12 | RETURN | V24 | — | (true && value:v3[u_848110:4] == 0x1:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_848100:8 | O1 | — |  | yes |
| V2 | SSA output | u_848108:8 | O2 | — |  | yes |
| V3 | SSA output | u_848110:4 | O3 | — |  | yes |
| V4 | SSA output | u_848118:1 | O4 | — |  | yes |
| V5 | SSA output | u_848120:8 | O7 | — |  | yes |
| V6 | SSA output | u_848128:8 | O8 | — |  | yes |
| V7 | SSA output | u_848130:4 | O9 | — |  | yes |
| V8 | SSA output | u_848138:4 | O10 | — |  | yes |
| V9 | SSA output | u_848140:8 | O11 | — |  | yes |
| V10 | SSA output | u_848148:8 | O12 | — |  | yes |
| V11 | SSA output | u_848150:4 | O13 | — |  | yes |
| V12 | SSA output | u_848158:4 | O14 | — |  | yes |
| V13 | SSA output | u_848160:8 | O15 | — |  | yes |
| V14 | SSA output | u_848168:8 | O16 | — |  | yes |
| V15 | SSA output | u_848170:4 | O17 | — |  | yes |
| V16 | SSA output | u_848178:4 | O18 | — |  | yes |
| V17 | local entry | RCX | — | — |  | yes |
| V18 | local entry | register:0x10:4 | — | — |  | yes |
| V19 | constant | 0x20:8 | — | 0x20 |  | yes |
| V20 | constant | 0x8:8 | — | 0x8 |  | yes |
| V21 | constant | 0x1:8 | — | 0x1 |  | yes |
| V22 | constant | 0x1:4 | — | 0x1 |  | yes |
| V23 | constant | 0x848004:8 | — | 0x848004 |  | yes |
| V24 | constant | 0x0:8 | — | 0x0 |  | yes |
| V25 | constant | 0x10:8 | — | 0x10 |  | yes |
| V26 | constant | 0x3f800000:4 | — | 0x3f800000 |  | yes |
| V27 | local entry | register:0x40:4 | — | — |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 PTRADD input[0] | V17 | RCX (register offset 0x8, 8 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O1 PTRADD input[1] | V18 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O2 INT_ADD input[0] | V1 | u_848100:8 |
| RCX (register offset 0x8, 8 bytes) | O2 INT_ADD input[0] | V1 | u_848100:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O3 LOAD input[1] | V2 | u_848108:8 |
| RCX (register offset 0x8, 8 bytes) | O3 LOAD input[1] | V2 | u_848108:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O4 INT_EQUAL input[0] | V3 | u_848110:4 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_EQUAL input[0] | V3 | u_848110:4 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O5 CBRANCH input[1] | V4 | u_848118:1 |
| RCX (register offset 0x8, 8 bytes) | O5 CBRANCH input[1] | V4 | u_848118:1 |
| RCX (register offset 0x8, 8 bytes) | O7 PTRADD input[0] | V17 | RCX (register offset 0x8, 8 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 PTRADD input[1] | V18 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O8 INT_ADD input[0] | V5 | u_848120:8 |
| RCX (register offset 0x8, 8 bytes) | O8 INT_ADD input[0] | V5 | u_848120:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O9 LOAD input[1] | V6 | u_848128:8 |
| RCX (register offset 0x8, 8 bytes) | O9 LOAD input[1] | V6 | u_848128:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O10 INT_ADD input[0] | V7 | u_848130:4 |
| RCX (register offset 0x8, 8 bytes) | O10 INT_ADD input[0] | V7 | u_848130:4 |
| RCX (register offset 0x8, 8 bytes) | O11 PTRADD input[0] | V17 | RCX (register offset 0x8, 8 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O11 PTRADD input[1] | V18 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O12 INT_ADD input[0] | V9 | u_848140:8 |
| RCX (register offset 0x8, 8 bytes) | O12 INT_ADD input[0] | V9 | u_848140:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O13 LOAD input[1] | V10 | u_848148:8 |
| RCX (register offset 0x8, 8 bytes) | O13 LOAD input[1] | V10 | u_848148:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O14 FLOAT_ADD input[0] | V11 | u_848150:4 |
| RCX (register offset 0x8, 8 bytes) | O14 FLOAT_ADD input[0] | V11 | u_848150:4 |
| RCX (register offset 0x8, 8 bytes) | O15 PTRADD input[0] | V17 | RCX (register offset 0x8, 8 bytes) |
| R8 slice at byte +0 (register offset 0x40, 4 bytes) | O15 PTRADD input[1] | V27 | R8 slice at byte +0 (register offset 0x40, 4 bytes) |
| R8 slice at byte +0 (register offset 0x40, 4 bytes) | O16 INT_ADD input[0] | V13 | u_848160:8 |
| RCX (register offset 0x8, 8 bytes) | O16 INT_ADD input[0] | V13 | u_848160:8 |
| R8 slice at byte +0 (register offset 0x40, 4 bytes) | O17 LOAD input[1] | V14 | u_848168:8 |
| RCX (register offset 0x8, 8 bytes) | O17 LOAD input[1] | V14 | u_848168:8 |
| R8 slice at byte +0 (register offset 0x40, 4 bytes) | O18 INT_ADD input[0] | V15 | u_848170:4 |
| RCX (register offset 0x8, 8 bytes) | O18 INT_ADD input[0] | V15 | u_848170:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | must read | Exact range and 4 byte facts agree |
| R8 slice at byte +0 (register offset 0x40, 4 bytes) | may read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V2 | V3 | 4 | none observed | no |
| M2 | O9 | LOAD | V6 | V7 | 4 | M1 | no |
| M3 | O13 | LOAD | V10 | V11 | 4 | M2 | no |
| M4 | O17 | LOAD | V14 | V15 | 4 | M3 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: guarded_affine_array_element / V1 SSA output / u_848100:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **7**; nodes: **5**; edges: **4**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("guarded_affine_array_element / V1 SSA output<br/>u_848100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V17(["guarded_affine_array_element / V17 local entry<br/>RCX"])
class F0_V17 entryPoint;
F0_V18(["guarded_affine_array_element / V18 local entry<br/>register:0x10:4"])
class F0_V18 entryPoint;
F0_V19(["guarded_affine_array_element / V19 constant<br/>0x20:8<br/>0x20"])
class F0_V19 constantValue;
F0_O1["guarded_affine_array_element / O1 PTRADD<br/>ram:0x848000<br/>writes u_848100:8<br/>inputs RCX, register:0x10:4, 0x20:8"]
F0_O1 -->|value / def-use / must| F0_V17
F0_O1 -->|value / def-use / must| F0_V18
F0_O1 -->|value / def-use / must| F0_V19
F0_V1 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **8**; nodes: **8**; edges: **7**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("guarded_affine_array_element / V1 SSA output<br/>u_848100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["guarded_affine_array_element / V2 SSA output<br/>u_848108:8<br/>def O2"])
F0_V3(["guarded_affine_array_element / V3 SSA output<br/>u_848110:4<br/>def O3"])
F0_V4(["guarded_affine_array_element / V4 SSA output<br/>u_848118:1<br/>def O4"])
F0_O2["guarded_affine_array_element / O2 INT_ADD<br/>ram:0x848000<br/>writes u_848108:8<br/>inputs u_848100:8, 0x8:8"]
F0_O3["guarded_affine_array_element / O3 LOAD<br/>ram:0x848000<br/>writes u_848110:4<br/>inputs 0x1:8, u_848108:8"]
class F0_O3 loadStoreOperation;
F0_O4["guarded_affine_array_element / O4 INT_EQUAL<br/>ram:0x848000<br/>writes u_848118:1<br/>inputs u_848110:4, 0x1:4"]
F0_O5["guarded_affine_array_element / O5 CBRANCH<br/>ram:0x848000<br/>inputs 0x848004:8, u_848118:1"]
F0_V1 -->|value / def-use / must| F0_O2
F0_V2 -->|address / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O4
F0_V4 -->|control / must| F0_O5
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F0_O4 -->|value / def-use / must| F0_V4
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

