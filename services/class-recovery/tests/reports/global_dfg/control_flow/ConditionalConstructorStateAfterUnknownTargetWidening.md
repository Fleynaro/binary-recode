# Global DFG Integration Report: ConditionalConstructorStateAfterUnknownTargetWidening

A separate CALLIND caller uses an unconstrained incoming target after the same conditional constructor state. Historical STORE and payload observations remain in the graph, while current discriminator state becomes explicitly incomplete because the unknown target may mutate the object.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["conditional_constructor_direct_caller<br/>ram:0xa20a00"])
CALL_F1(["conditional_constructor_no_write_target<br/>ram:0xa20b00"])
CALL_F2(["conditional_constructor_unknown_caller<br/>ram:0xa20c00"])
CALL_F0 -->|O17 at ram:0xa20a07 / direct| CALL_F1
CALL_F0 -->|O22 at ram:0xa20a09 / direct| CALL_F1
CALL_UNKNOWN_F2_C0{{"Indirect target unresolved"}}
CALL_F2 -.->|O17 at ram:0xa20c07 / indirect| CALL_UNKNOWN_F2_C0
CALL_UNKNOWN_F2_C1{{"Indirect target unresolved"}}
CALL_F2 -.->|O22 at ram:0xa20c09 / indirect| CALL_UNKNOWN_F2_C1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_UNKNOWN_F2_C0 unresolvedTarget;
class CALL_UNKNOWN_F2_C1 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-2ac77c5c8816270520c1fb86d1b937635075aaecf2f60d2b1b111fdda71bd497` (epoch 1) pinned to Global DFG target revision 3. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| conditional_constructor_direct_caller | s1-6-microsoft-x64-call-preservation | yes | none |
| conditional_constructor_no_write_target | s1-6-microsoft-x64-call-preservation | yes | none |
| conditional_constructor_unknown_caller | s1-6-microsoft-x64-call-preservation | yes | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| conditional_constructor_direct_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| conditional_constructor_no_write_target | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| conditional_constructor_unknown_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| conditional_constructor_direct_caller | ram:0xa20a00 | 11 | 28 | 35 | 2 | 6 | yes |
| conditional_constructor_no_write_target | ram:0xa20b00 | 1 | 2 | 2 | 0 | 0 | yes |
| conditional_constructor_unknown_caller | ram:0xa20c00 | 11 | 28 | 36 | 2 | 6 | yes |

## Query observations

No interprocedural query was required for this report.


## Function conditional_constructor_direct_caller

Entry: ram:0xa20a00; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct TaggedObject { unsigned int reserved; unsigned int kind; unsigned long long first; unsigned long long second; };
void constructor_state(TaggedObject *p, bool overwrite) {
    p->kind = 1;
    if (overwrite) p->kind = 2;
    if (p->kind == 1) { proven_no_write_target(p); observe(p->first); }
    else if (p->kind == 2) { proven_no_write_target(p); observe(p->second); }
    observe(p->shared);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20a00 | 0 | COPY | RSI | RCX |
| ram:0xa20a00 | 1 | INT_ADD | u_a20b00:8 | RSI, 0x4:8 |
| ram:0xa20a00 | 2 | STORE | — | 0x1:8, u_a20b00:8, 0x1:4 |
| ram:0xa20a00 | 3 | CBRANCH | — | 0xa20a03:8, register:0x90:1 |
| ram:0xa20a01 | 0 | BRANCH | — | 0xa20a04:8 |
| ram:0xa20a03 | 0 | INT_ADD | u_a20b08:8 | RSI, 0x4:8 |
| ram:0xa20a03 | 1 | STORE | — | 0x1:8, u_a20b08:8, 0x2:4 |
| ram:0xa20a03 | 2 | BRANCH | — | 0xa20a04:8 |
| ram:0xa20a04 | 0 | INT_ADD | u_a20b10:8 | RSI, 0x4:8 |
| ram:0xa20a04 | 1 | LOAD | register:0x10:4 | 0x1:8, u_a20b10:8 |
| ram:0xa20a04 | 2 | INT_EQUAL | u_a20b18:1 | register:0x10:4, 0x1:4 |
| ram:0xa20a04 | 3 | CBRANCH | — | 0xa20a07:8, u_a20b18:1 |
| ram:0xa20a05 | 0 | INT_EQUAL | u_a20b19:1 | register:0x10:4, 0x2:4 |
| ram:0xa20a05 | 1 | CBRANCH | — | 0xa20a09:8, u_a20b19:1 |
| ram:0xa20a06 | 0 | RETURN | — | 0x0:8 |
| ram:0xa20a07 | 0 | COPY | RCX | RSI |
| ram:0xa20a07 | 1 | CALL | — | 0xa20b00:8 |
| ram:0xa20a08 | 0 | INT_ADD | u_a20b20:8 | RSI, 0x20:8 |
| ram:0xa20a08 | 1 | LOAD | u_a20b28:8 | 0x1:8, u_a20b20:8 |
| ram:0xa20a08 | 2 | BRANCH | — | 0xa20a0c:8 |
| ram:0xa20a09 | 0 | COPY | RCX | RSI |
| ram:0xa20a09 | 1 | CALL | — | 0xa20b00:8 |
| ram:0xa20a0a | 0 | INT_ADD | u_a20b30:8 | RSI, 0x28:8 |
| ram:0xa20a0a | 1 | LOAD | u_a20b38:8 | 0x1:8, u_a20b30:8 |
| ram:0xa20a0a | 2 | BRANCH | — | 0xa20a0c:8 |
| ram:0xa20a0c | 0 | INT_ADD | u_a20b40:8 | RSI, 0x30:8 |
| ram:0xa20a0c | 1 | LOAD | u_a20b48:8 | 0x1:8, u_a20b40:8 |
| ram:0xa20a0c | 2 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa20a00 … ram:0xa20a00\nops=4"]
F0_B2["B2\nram:0xa20a01 … ram:0xa20a01\nops=1"]
F0_B3["B3\nram:0xa20a03 … ram:0xa20a03\nops=3"]
F0_B4["B4\nram:0xa20a04 … ram:0xa20a04\nops=4"]
F0_B5["B5\nram:0xa20a05 … ram:0xa20a05\nops=2"]
F0_B6["B6\nram:0xa20a06 … ram:0xa20a06\nops=1"]
F0_B7["B7\nram:0xa20a07 … ram:0xa20a07\nops=2"]
F0_B8["B8\nram:0xa20a08 … ram:0xa20a08\nops=3"]
F0_B9["B9\nram:0xa20a09 … ram:0xa20a09\nops=2"]
F0_B10["B10\nram:0xa20a0a … ram:0xa20a0a\nops=3"]
F0_B11["B11\nram:0xa20a0c … ram:0xa20a0c\nops=3"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 unconditional / in-slot 0| F0_B4
F0_B3 -->|e5 unconditional / in-slot 1| F0_B4
F0_B4 -->|e6 taken / in-slot 0| F0_B7
F0_B4 -->|e7 fallthrough / in-slot 0| F0_B5
F0_B5 -->|e8 taken / in-slot 0| F0_B9
F0_B5 -->|e9 fallthrough / in-slot 0| F0_B6
F0_B7 -->|e10 unconditional / in-slot 0| F0_B8
F0_B8 -->|e11 unconditional / in-slot 0| F0_B11
F0_B9 -->|e12 unconditional / in-slot 0| F0_B10
F0_B10 -->|e13 unconditional / in-slot 1| F0_B11
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | register:144:1 != 0 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | register:144:1 == 0 | no |
| e4 | B2 | 0 | B4 | 0 | unconditional | true | no |
| e5 | B3 | 0 | B4 | 1 | unconditional | true | no |
| e6 | B4 | 0 | B7 | 0 | taken | value:v7[register:16:4] == 0x1:4 | no |
| e7 | B4 | 1 | B5 | 0 | fallthrough | value:v7[register:16:4] != 0x1:4 | no |
| e8 | B5 | 0 | B9 | 0 | taken | value:v7[register:16:4] == 0x2:4 | no |
| e9 | B5 | 1 | B6 | 0 | fallthrough | value:v7[register:16:4] != 0x2:4 | no |
| e10 | B7 | 0 | B8 | 0 | unconditional | true | no |
| e11 | B8 | 0 | B11 | 0 | unconditional | true | no |
| e12 | B9 | 0 | B10 | 0 | unconditional | true | no |
| e13 | B10 | 0 | B11 | 1 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nRSI"]
F0_V2["V2 call effect\nRSI"]
F0_V10["V10 SSA output\nRCX"]
F0_V12["V12 SSA output\nu_a20b28:8"]
F0_V13["V13 SSA output\nRCX"]
F0_V15["V15 SSA output\nu_a20b38:8"]
F0_V17["V17 SSA output\nu_a20b48:8"]
F0_V18["V18 local entry\nRCX"]
class F0_V18 entryPoint;
F0_V19["V19 constant\n0x4:8\n0x4"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0x1:8\n0x1"]
class F0_V20 constantValue;
F0_V21["V21 constant\n0x1:4\n0x1"]
class F0_V21 constantValue;
F0_V22["V22 constant\n0xa20a03:8\n0xa20a03"]
class F0_V22 constantValue;
F0_V23["V23 local entry\nregister:0x90:1"]
class F0_V23 entryPoint;
F0_V24["V24 constant\n0xa20a04:8\n0xa20a04"]
class F0_V24 constantValue;
F0_V25["V25 constant\n0x2:4\n0x2"]
class F0_V25 constantValue;
F0_V26["V26 PHI\nRSI"]
F0_V27["V27 constant\n0xa20a07:8\n0xa20a07"]
class F0_V27 constantValue;
F0_V28["V28 constant\n0xa20a09:8\n0xa20a09"]
class F0_V28 constantValue;
F0_V29["V29 constant\n0x0:8\n0x0"]
class F0_V29 constantValue;
F0_V30["V30 constant\n0xa20b00:8\n0xa20b00"]
class F0_V30 constantValue;
F0_V31["V31 constant\n0x20:8\n0x20"]
class F0_V31 constantValue;
F0_V32["V32 constant\n0xa20a0c:8\n0xa20a0c"]
class F0_V32 constantValue;
F0_V33["V33 constant\n0x28:8\n0x28"]
class F0_V33 constantValue;
F0_V34["V34 PHI\nRSI"]
F0_V35["V35 constant\n0x30:8\n0x30"]
class F0_V35 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 STORE\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 CBRANCH\nB1"]
F0_O5["O5 BRANCH\nB2"]
F0_O6["O6 INT_ADD\nB3"]
F0_O7["O7 STORE\nB3"]
class F0_O7 loadStoreOperation;
F0_O8["O8 BRANCH\nB3"]
F0_O9["O9 INT_ADD\nB4"]
F0_O10["O10 LOAD\nB4"]
class F0_O10 loadStoreOperation;
F0_O11["O11 INT_EQUAL\nB4"]
F0_O12["O12 CBRANCH\nB4"]
F0_O13["O13 INT_EQUAL\nB5"]
F0_O14["O14 CBRANCH\nB5"]
F0_O15["O15 RETURN\nB6"]
F0_O16["O16 COPY\nB7"]
F0_O17["O17 CALL\nB7"]
F0_O18["O18 INT_ADD\nB8"]
F0_O19["O19 LOAD\nB8"]
class F0_O19 loadStoreOperation;
F0_O20["O20 BRANCH\nB8"]
F0_O21["O21 COPY\nB9"]
F0_O22["O22 CALL\nB9"]
F0_O23["O23 INT_ADD\nB10"]
F0_O24["O24 LOAD\nB10"]
class F0_O24 loadStoreOperation;
F0_O25["O25 BRANCH\nB10"]
F0_O26["O26 INT_ADD\nB11"]
F0_O27["O27 LOAD\nB11"]
class F0_O27 loadStoreOperation;
F0_O28["O28 RETURN\nB11"]
F0_V18 -->|input 0| F0_O1
F0_O1 -->|writes RSI / input 0| F0_O2
F0_V19 -->|input 1| F0_O2
F0_V20 -->|input 0| F0_O3
F0_O2 -->|writes u_a20b00:8 / input 1| F0_O3
F0_V21 -->|input 2| F0_O3
F0_V22 -->|input 0| F0_O4
F0_V23 -->|input 1| F0_O4
F0_V24 -->|input 0| F0_O5
F0_O1 -->|writes RSI / input 0| F0_O6
F0_V19 -->|input 1| F0_O6
F0_V20 -->|input 0| F0_O7
F0_O6 -->|writes u_a20b08:8 / input 1| F0_O7
F0_V25 -->|input 2| F0_O7
F0_V24 -->|input 0| F0_O8
F0_V26 -->|input 0| F0_O9
F0_V19 -->|input 1| F0_O9
F0_V20 -->|input 0| F0_O10
F0_O9 -->|writes u_a20b10:8 / input 1| F0_O10
F0_O10 -->|writes register:0x10:4 / input 0| F0_O11
F0_V21 -->|input 1| F0_O11
F0_V27 -->|input 0| F0_O12
F0_O11 -->|writes u_a20b18:1 / input 1| F0_O12
F0_O10 -->|writes register:0x10:4 / input 0| F0_O13
F0_V25 -->|input 1| F0_O13
F0_V28 -->|input 0| F0_O14
F0_O13 -->|writes u_a20b19:1 / input 1| F0_O14
F0_V29 -->|input 0| F0_O15
F0_V26 -->|input 0| F0_O16
F0_O16 -->|writes RCX| F0_V10
F0_V30 -->|input 0| F0_O17
F0_V1 -->|input 0| F0_O18
F0_V31 -->|input 1| F0_O18
F0_V20 -->|input 0| F0_O19
F0_O18 -->|writes u_a20b20:8 / input 1| F0_O19
F0_O19 -->|writes u_a20b28:8| F0_V12
F0_V32 -->|input 0| F0_O20
F0_V26 -->|input 0| F0_O21
F0_O21 -->|writes RCX| F0_V13
F0_V30 -->|input 0| F0_O22
F0_V2 -->|input 0| F0_O23
F0_V33 -->|input 1| F0_O23
F0_V20 -->|input 0| F0_O24
F0_O23 -->|writes u_a20b30:8 / input 1| F0_O24
F0_O24 -->|writes u_a20b38:8| F0_V15
F0_V32 -->|input 0| F0_O25
F0_V34 -->|input 0| F0_O26
F0_V35 -->|input 1| F0_O26
F0_V20 -->|input 0| F0_O27
F0_O26 -->|writes u_a20b40:8 / input 1| F0_O27
F0_O27 -->|writes u_a20b48:8| F0_V17
F0_V29 -->|input 0| F0_O28
F0_O1 -->|writes RSI / phi e4 slot 0| F0_V26
F0_O1 -->|writes RSI / phi e5 slot 1| F0_V26
F0_V1 -->|phi e11 slot 0| F0_V34
F0_V2 -->|phi e13 slot 1| F0_V34
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa20a00 + 0 | COPY | V18 | V3 | true | exact under CFG |
| O2 | B1 | ram:0xa20a00 + 1 | INT_ADD | V3, V19 | V4 | true | exact under CFG |
| O3 | B1 | ram:0xa20a00 + 2 | STORE | V20, V4, V21 | — | true | exact under CFG |
| O4 | B1 | ram:0xa20a00 + 3 | CBRANCH | V22, V23 | — | true | exact under CFG |
| O5 | B2 | ram:0xa20a01 + 0 | BRANCH | V24 | — | (true && register:144:1 == 0) | exact under CFG |
| O6 | B3 | ram:0xa20a03 + 0 | INT_ADD | V3, V19 | V5 | (true && register:144:1 != 0) | exact under CFG |
| O7 | B3 | ram:0xa20a03 + 1 | STORE | V20, V5, V25 | — | (true && register:144:1 != 0) | exact under CFG |
| O8 | B3 | ram:0xa20a03 + 2 | BRANCH | V24 | — | (true && register:144:1 != 0) | exact under CFG |
| O9 | B4 | ram:0xa20a04 + 0 | INT_ADD | V26, V19 | V6 | ((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) | exact under CFG |
| O10 | B4 | ram:0xa20a04 + 1 | LOAD | V20, V6 | V7 | ((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) | exact under CFG |
| O11 | B4 | ram:0xa20a04 + 2 | INT_EQUAL | V7, V21 | V8 | ((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) | exact under CFG |
| O12 | B4 | ram:0xa20a04 + 3 | CBRANCH | V27, V8 | — | ((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) | exact under CFG |
| O13 | B5 | ram:0xa20a05 + 0 | INT_EQUAL | V7, V25 | V9 | (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) | exact under CFG |
| O14 | B5 | ram:0xa20a05 + 1 | CBRANCH | V28, V9 | — | (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) | exact under CFG |
| O15 | B6 | ram:0xa20a06 + 0 | RETURN | V29 | — | ((((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) && value:v7[register:16:4] != 0x2:4) | exact under CFG |
| O16 | B7 | ram:0xa20a07 + 0 | COPY | V26 | V10 | (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] == 0x1:4) | exact under CFG |
| O17 | B7 | ram:0xa20a07 + 1 | CALL | V30 | — | (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] == 0x1:4) | exact under CFG |
| O18 | B8 | ram:0xa20a08 + 0 | INT_ADD | V1, V31 | V11 | (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] == 0x1:4) | exact under CFG |
| O19 | B8 | ram:0xa20a08 + 1 | LOAD | V20, V11 | V12 | (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] == 0x1:4) | exact under CFG |
| O20 | B8 | ram:0xa20a08 + 2 | BRANCH | V32 | — | (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] == 0x1:4) | exact under CFG |
| O21 | B9 | ram:0xa20a09 + 0 | COPY | V26 | V13 | ((((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) && value:v7[register:16:4] == 0x2:4) | exact under CFG |
| O22 | B9 | ram:0xa20a09 + 1 | CALL | V30 | — | ((((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) && value:v7[register:16:4] == 0x2:4) | exact under CFG |
| O23 | B10 | ram:0xa20a0a + 0 | INT_ADD | V2, V33 | V14 | ((((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) && value:v7[register:16:4] == 0x2:4) | exact under CFG |
| O24 | B10 | ram:0xa20a0a + 1 | LOAD | V20, V14 | V15 | ((((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) && value:v7[register:16:4] == 0x2:4) | exact under CFG |
| O25 | B10 | ram:0xa20a0a + 2 | BRANCH | V32 | — | ((((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) && value:v7[register:16:4] == 0x2:4) | exact under CFG |
| O26 | B11 | ram:0xa20a0c + 0 | INT_ADD | V34, V35 | V16 | (((((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) && value:v7[register:16:4] == 0x2:4) \|\| (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] == 0x1:4)) | exact under CFG |
| O27 | B11 | ram:0xa20a0c + 1 | LOAD | V20, V16 | V17 | (((((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) && value:v7[register:16:4] == 0x2:4) \|\| (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] == 0x1:4)) | exact under CFG |
| O28 | B11 | ram:0xa20a0c + 2 | RETURN | V29 | — | (((((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) && value:v7[register:16:4] == 0x2:4) \|\| (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] == 0x1:4)) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSI | O17 | — |  | yes |
| V2 | call effect | RSI | O22 | — |  | yes |
| V3 | SSA output | RSI | O1 | — |  | yes |
| V4 | SSA output | u_a20b00:8 | O2 | — |  | yes |
| V5 | SSA output | u_a20b08:8 | O6 | — |  | yes |
| V6 | SSA output | u_a20b10:8 | O9 | — |  | yes |
| V7 | SSA output | register:0x10:4 | O10 | — |  | yes |
| V8 | SSA output | u_a20b18:1 | O11 | — |  | yes |
| V9 | SSA output | u_a20b19:1 | O13 | — |  | yes |
| V10 | SSA output | RCX | O16 | — |  | yes |
| V11 | SSA output | u_a20b20:8 | O18 | — |  | yes |
| V12 | SSA output | u_a20b28:8 | O19 | — |  | yes |
| V13 | SSA output | RCX | O21 | — |  | yes |
| V14 | SSA output | u_a20b30:8 | O23 | — |  | yes |
| V15 | SSA output | u_a20b38:8 | O24 | — |  | yes |
| V16 | SSA output | u_a20b40:8 | O26 | — |  | yes |
| V17 | SSA output | u_a20b48:8 | O27 | — |  | yes |
| V18 | local entry | RCX | — | — |  | yes |
| V19 | constant | 0x4:8 | — | 0x4 |  | yes |
| V20 | constant | 0x1:8 | — | 0x1 |  | yes |
| V21 | constant | 0x1:4 | — | 0x1 |  | yes |
| V22 | constant | 0xa20a03:8 | — | 0xa20a03 |  | yes |
| V23 | local entry | register:0x90:1 | — | — |  | yes |
| V24 | constant | 0xa20a04:8 | — | 0xa20a04 |  | yes |
| V25 | constant | 0x2:4 | — | 0x2 |  | yes |
| V26 | PHI | RSI | — | — | V3 via e4[slot 0], V3 via e5[slot 1] | yes |
| V27 | constant | 0xa20a07:8 | — | 0xa20a07 |  | yes |
| V28 | constant | 0xa20a09:8 | — | 0xa20a09 |  | yes |
| V29 | constant | 0x0:8 | — | 0x0 |  | yes |
| V30 | constant | 0xa20b00:8 | — | 0xa20b00 |  | yes |
| V31 | constant | 0x20:8 | — | 0x20 |  | yes |
| V32 | constant | 0xa20a0c:8 | — | 0xa20a0c |  | yes |
| V33 | constant | 0x28:8 | — | 0x28 |  | yes |
| V34 | PHI | RSI | — | — | V1 via e11[slot 0], V2 via e13[slot 1] | yes |
| V35 | constant | 0x30:8 | — | 0x30 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V18 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 INT_ADD input[0] | V3 | RSI (register offset 0x30, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O3 STORE input[1] | V4 | u_a20b00:8 |
| unnamed register slice (register offset 0x90, 1 byte) | O4 CBRANCH input[1] | V23 | unnamed register slice (register offset 0x90, 1 byte) |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V3 | RSI (register offset 0x30, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O7 STORE input[1] | V5 | u_a20b08:8 |
| RCX (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V26 | RSI (register offset 0x30, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 LOAD input[1] | V6 | u_a20b10:8 |
| RCX (register offset 0x8, 8 bytes) | O11 INT_EQUAL input[0] | V7 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O12 CBRANCH input[1] | V8 | u_a20b18:1 |
| RCX (register offset 0x8, 8 bytes) | O13 INT_EQUAL input[0] | V7 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O14 CBRANCH input[1] | V9 | u_a20b19:1 |
| RCX (register offset 0x8, 8 bytes) | O16 COPY input[0] | V26 | RSI (register offset 0x30, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O21 COPY input[0] | V26 | RSI (register offset 0x30, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RSI (register offset 0x30, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| unnamed register slice (register offset 0x90, 1 byte) | must read | Single byte-level fact |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| conditional_constructor_direct_caller@ram:10619392/g:2/call:10619399:1 | 0 | O17 | V30 | 0xa20b00 | virtual target/effect relation resolved at query time |
| conditional_constructor_direct_caller@ram:10619392/g:2/call:10619401:1 | 0 | O22 | V30 | 0xa20b00 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V4 | V21 | 4 | none observed | no |
| M2 | O7 | STORE | V5 | V25 | 4 | M1 | no |
| M3 | O10 | LOAD | V6 | V7 | 4 | M2 | no |
| M4 | O19 | LOAD | V11 | V12 | 8 | M3 | yes |
| M5 | O24 | LOAD | V14 | V15 | 8 | M4 | yes |
| M6 | O27 | LOAD | V16 | V17 | 8 | M5 | yes |

## Function conditional_constructor_no_write_target

Entry: ram:0xa20b00; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned long long proven_no_write_target(TaggedObject *p) {
    // The machine body defines its RAX result and performs no memory STORE.
    return 0;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20b00 | 0 | COPY | RAX | 0x0:8 |
| ram:0xa20b00 | 1 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xa20b00 … ram:0xa20b00\nops=2"]
F1_ENTRY -->|entry e1| F1_B1
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V1["V1 SSA output\nRAX"]
F1_V2["V2 constant\n0x0:8\n0x0"]
class F1_V2 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 RETURN\nB1"]
F1_V2 -->|input 0| F1_O1
F1_O1 -->|writes RAX| F1_V1
F1_V2 -->|input 0| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa20b00 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa20b00 + 1 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function conditional_constructor_unknown_caller

Entry: ram:0xa20c00; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void unknown_target_state(TaggedObject *p) {
    p->kind = 1;
    if (runtime_choice()) p->kind = 2;
    call_indirect(unknown_target, p);
    if (p->kind == 1) observe(p->first);
    else if (p->kind == 2) observe(p->second);
    observe(p->shared);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20c00 | 0 | COPY | RSI | RCX |
| ram:0xa20c00 | 1 | INT_ADD | u_a20d00:8 | RSI, 0x4:8 |
| ram:0xa20c00 | 2 | STORE | — | 0x1:8, u_a20d00:8, 0x1:4 |
| ram:0xa20c00 | 3 | CBRANCH | — | 0xa20c03:8, register:0x90:1 |
| ram:0xa20c01 | 0 | BRANCH | — | 0xa20c04:8 |
| ram:0xa20c03 | 0 | INT_ADD | u_a20d08:8 | RSI, 0x4:8 |
| ram:0xa20c03 | 1 | STORE | — | 0x1:8, u_a20d08:8, 0x2:4 |
| ram:0xa20c03 | 2 | BRANCH | — | 0xa20c04:8 |
| ram:0xa20c04 | 0 | INT_ADD | u_a20d10:8 | RSI, 0x4:8 |
| ram:0xa20c04 | 1 | LOAD | register:0x10:4 | 0x1:8, u_a20d10:8 |
| ram:0xa20c04 | 2 | INT_EQUAL | u_a20d18:1 | register:0x10:4, 0x1:4 |
| ram:0xa20c04 | 3 | CBRANCH | — | 0xa20c07:8, u_a20d18:1 |
| ram:0xa20c05 | 0 | INT_EQUAL | u_a20d19:1 | register:0x10:4, 0x2:4 |
| ram:0xa20c05 | 1 | CBRANCH | — | 0xa20c09:8, u_a20d19:1 |
| ram:0xa20c06 | 0 | RETURN | — | 0x0:8 |
| ram:0xa20c07 | 0 | COPY | RCX | RSI |
| ram:0xa20c07 | 1 | CALLIND | — | RAX |
| ram:0xa20c08 | 0 | INT_ADD | u_a20d20:8 | RSI, 0x20:8 |
| ram:0xa20c08 | 1 | LOAD | u_a20d28:8 | 0x1:8, u_a20d20:8 |
| ram:0xa20c08 | 2 | BRANCH | — | 0xa20c0c:8 |
| ram:0xa20c09 | 0 | COPY | RCX | RSI |
| ram:0xa20c09 | 1 | CALLIND | — | RAX |
| ram:0xa20c0a | 0 | INT_ADD | u_a20d30:8 | RSI, 0x28:8 |
| ram:0xa20c0a | 1 | LOAD | u_a20d38:8 | 0x1:8, u_a20d30:8 |
| ram:0xa20c0a | 2 | BRANCH | — | 0xa20c0c:8 |
| ram:0xa20c0c | 0 | INT_ADD | u_a20d40:8 | RSI, 0x30:8 |
| ram:0xa20c0c | 1 | LOAD | u_a20d48:8 | 0x1:8, u_a20d40:8 |
| ram:0xa20c0c | 2 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xa20c00 … ram:0xa20c00\nops=4"]
F2_B2["B2\nram:0xa20c01 … ram:0xa20c01\nops=1"]
F2_B3["B3\nram:0xa20c03 … ram:0xa20c03\nops=3"]
F2_B4["B4\nram:0xa20c04 … ram:0xa20c04\nops=4"]
F2_B5["B5\nram:0xa20c05 … ram:0xa20c05\nops=2"]
F2_B6["B6\nram:0xa20c06 … ram:0xa20c06\nops=1"]
F2_B7["B7\nram:0xa20c07 … ram:0xa20c07\nops=2"]
F2_B8["B8\nram:0xa20c08 … ram:0xa20c08\nops=3"]
F2_B9["B9\nram:0xa20c09 … ram:0xa20c09\nops=2"]
F2_B10["B10\nram:0xa20c0a … ram:0xa20c0a\nops=3"]
F2_B11["B11\nram:0xa20c0c … ram:0xa20c0c\nops=3"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 taken / in-slot 0| F2_B3
F2_B1 -->|e3 fallthrough / in-slot 0| F2_B2
F2_B2 -->|e4 unconditional / in-slot 0| F2_B4
F2_B3 -->|e5 unconditional / in-slot 1| F2_B4
F2_B4 -->|e6 taken / in-slot 0| F2_B7
F2_B4 -->|e7 fallthrough / in-slot 0| F2_B5
F2_B5 -->|e8 taken / in-slot 0| F2_B9
F2_B5 -->|e9 fallthrough / in-slot 0| F2_B6
F2_B7 -->|e10 unconditional / in-slot 0| F2_B8
F2_B8 -->|e11 unconditional / in-slot 0| F2_B11
F2_B9 -->|e12 unconditional / in-slot 0| F2_B10
F2_B10 -->|e13 unconditional / in-slot 1| F2_B11
class F2_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | register:144:1 != 0 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | register:144:1 == 0 | no |
| e4 | B2 | 0 | B4 | 0 | unconditional | true | no |
| e5 | B3 | 0 | B4 | 1 | unconditional | true | no |
| e6 | B4 | 0 | B7 | 0 | taken | value:v7[register:16:4] == 0x1:4 | no |
| e7 | B4 | 1 | B5 | 0 | fallthrough | value:v7[register:16:4] != 0x1:4 | no |
| e8 | B5 | 0 | B9 | 0 | taken | value:v7[register:16:4] == 0x2:4 | no |
| e9 | B5 | 1 | B6 | 0 | fallthrough | value:v7[register:16:4] != 0x2:4 | no |
| e10 | B7 | 0 | B8 | 0 | unconditional | true | no |
| e11 | B8 | 0 | B11 | 0 | unconditional | true | no |
| e12 | B9 | 0 | B10 | 0 | unconditional | true | no |
| e13 | B10 | 0 | B11 | 1 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F2_V1["V1 call effect\nRSI"]
F2_V2["V2 call effect\nRSI"]
F2_V10["V10 SSA output\nRCX"]
F2_V12["V12 SSA output\nu_a20d28:8"]
F2_V13["V13 SSA output\nRCX"]
F2_V15["V15 SSA output\nu_a20d38:8"]
F2_V17["V17 SSA output\nu_a20d48:8"]
F2_V18["V18 local entry\nRCX"]
class F2_V18 entryPoint;
F2_V19["V19 constant\n0x4:8\n0x4"]
class F2_V19 constantValue;
F2_V20["V20 constant\n0x1:8\n0x1"]
class F2_V20 constantValue;
F2_V21["V21 constant\n0x1:4\n0x1"]
class F2_V21 constantValue;
F2_V22["V22 constant\n0xa20c03:8\n0xa20c03"]
class F2_V22 constantValue;
F2_V23["V23 local entry\nregister:0x90:1"]
class F2_V23 entryPoint;
F2_V24["V24 constant\n0xa20c04:8\n0xa20c04"]
class F2_V24 constantValue;
F2_V25["V25 constant\n0x2:4\n0x2"]
class F2_V25 constantValue;
F2_V26["V26 PHI\nRSI"]
F2_V27["V27 constant\n0xa20c07:8\n0xa20c07"]
class F2_V27 constantValue;
F2_V28["V28 constant\n0xa20c09:8\n0xa20c09"]
class F2_V28 constantValue;
F2_V29["V29 constant\n0x0:8\n0x0"]
class F2_V29 constantValue;
F2_V30["V30 PHI\nRAX"]
F2_V31["V31 local entry\nRAX"]
class F2_V31 entryPoint;
F2_V32["V32 constant\n0x20:8\n0x20"]
class F2_V32 constantValue;
F2_V33["V33 constant\n0xa20c0c:8\n0xa20c0c"]
class F2_V33 constantValue;
F2_V34["V34 constant\n0x28:8\n0x28"]
class F2_V34 constantValue;
F2_V35["V35 PHI\nRSI"]
F2_V36["V36 constant\n0x30:8\n0x30"]
class F2_V36 constantValue;
F2_O1["O1 COPY\nB1"]
F2_O2["O2 INT_ADD\nB1"]
F2_O3["O3 STORE\nB1"]
class F2_O3 loadStoreOperation;
F2_O4["O4 CBRANCH\nB1"]
F2_O5["O5 BRANCH\nB2"]
F2_O6["O6 INT_ADD\nB3"]
F2_O7["O7 STORE\nB3"]
class F2_O7 loadStoreOperation;
F2_O8["O8 BRANCH\nB3"]
F2_O9["O9 INT_ADD\nB4"]
F2_O10["O10 LOAD\nB4"]
class F2_O10 loadStoreOperation;
F2_O11["O11 INT_EQUAL\nB4"]
F2_O12["O12 CBRANCH\nB4"]
F2_O13["O13 INT_EQUAL\nB5"]
F2_O14["O14 CBRANCH\nB5"]
F2_O15["O15 RETURN\nB6"]
F2_O16["O16 COPY\nB7"]
F2_O17["O17 CALLIND\nB7"]
F2_O18["O18 INT_ADD\nB8"]
F2_O19["O19 LOAD\nB8"]
class F2_O19 loadStoreOperation;
F2_O20["O20 BRANCH\nB8"]
F2_O21["O21 COPY\nB9"]
F2_O22["O22 CALLIND\nB9"]
F2_O23["O23 INT_ADD\nB10"]
F2_O24["O24 LOAD\nB10"]
class F2_O24 loadStoreOperation;
F2_O25["O25 BRANCH\nB10"]
F2_O26["O26 INT_ADD\nB11"]
F2_O27["O27 LOAD\nB11"]
class F2_O27 loadStoreOperation;
F2_O28["O28 RETURN\nB11"]
F2_V18 -->|input 0| F2_O1
F2_O1 -->|writes RSI / input 0| F2_O2
F2_V19 -->|input 1| F2_O2
F2_V20 -->|input 0| F2_O3
F2_O2 -->|writes u_a20d00:8 / input 1| F2_O3
F2_V21 -->|input 2| F2_O3
F2_V22 -->|input 0| F2_O4
F2_V23 -->|input 1| F2_O4
F2_V24 -->|input 0| F2_O5
F2_O1 -->|writes RSI / input 0| F2_O6
F2_V19 -->|input 1| F2_O6
F2_V20 -->|input 0| F2_O7
F2_O6 -->|writes u_a20d08:8 / input 1| F2_O7
F2_V25 -->|input 2| F2_O7
F2_V24 -->|input 0| F2_O8
F2_V26 -->|input 0| F2_O9
F2_V19 -->|input 1| F2_O9
F2_V20 -->|input 0| F2_O10
F2_O9 -->|writes u_a20d10:8 / input 1| F2_O10
F2_O10 -->|writes register:0x10:4 / input 0| F2_O11
F2_V21 -->|input 1| F2_O11
F2_V27 -->|input 0| F2_O12
F2_O11 -->|writes u_a20d18:1 / input 1| F2_O12
F2_O10 -->|writes register:0x10:4 / input 0| F2_O13
F2_V25 -->|input 1| F2_O13
F2_V28 -->|input 0| F2_O14
F2_O13 -->|writes u_a20d19:1 / input 1| F2_O14
F2_V29 -->|input 0| F2_O15
F2_V26 -->|input 0| F2_O16
F2_O16 -->|writes RCX| F2_V10
F2_V30 -->|input 0| F2_O17
F2_V1 -->|input 0| F2_O18
F2_V32 -->|input 1| F2_O18
F2_V20 -->|input 0| F2_O19
F2_O18 -->|writes u_a20d20:8 / input 1| F2_O19
F2_O19 -->|writes u_a20d28:8| F2_V12
F2_V33 -->|input 0| F2_O20
F2_V26 -->|input 0| F2_O21
F2_O21 -->|writes RCX| F2_V13
F2_V30 -->|input 0| F2_O22
F2_V2 -->|input 0| F2_O23
F2_V34 -->|input 1| F2_O23
F2_V20 -->|input 0| F2_O24
F2_O23 -->|writes u_a20d30:8 / input 1| F2_O24
F2_O24 -->|writes u_a20d38:8| F2_V15
F2_V33 -->|input 0| F2_O25
F2_V35 -->|input 0| F2_O26
F2_V36 -->|input 1| F2_O26
F2_V20 -->|input 0| F2_O27
F2_O26 -->|writes u_a20d40:8 / input 1| F2_O27
F2_O27 -->|writes u_a20d48:8| F2_V17
F2_V29 -->|input 0| F2_O28
F2_O1 -->|writes RSI / phi e4 slot 0| F2_V26
F2_O1 -->|writes RSI / phi e5 slot 1| F2_V26
F2_V31 -->|phi e4 slot 0| F2_V30
F2_V31 -->|phi e5 slot 1| F2_V30
F2_V1 -->|phi e11 slot 0| F2_V35
F2_V2 -->|phi e13 slot 1| F2_V35
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa20c00 + 0 | COPY | V18 | V3 | true | exact under CFG |
| O2 | B1 | ram:0xa20c00 + 1 | INT_ADD | V3, V19 | V4 | true | exact under CFG |
| O3 | B1 | ram:0xa20c00 + 2 | STORE | V20, V4, V21 | — | true | exact under CFG |
| O4 | B1 | ram:0xa20c00 + 3 | CBRANCH | V22, V23 | — | true | exact under CFG |
| O5 | B2 | ram:0xa20c01 + 0 | BRANCH | V24 | — | (true && register:144:1 == 0) | exact under CFG |
| O6 | B3 | ram:0xa20c03 + 0 | INT_ADD | V3, V19 | V5 | (true && register:144:1 != 0) | exact under CFG |
| O7 | B3 | ram:0xa20c03 + 1 | STORE | V20, V5, V25 | — | (true && register:144:1 != 0) | exact under CFG |
| O8 | B3 | ram:0xa20c03 + 2 | BRANCH | V24 | — | (true && register:144:1 != 0) | exact under CFG |
| O9 | B4 | ram:0xa20c04 + 0 | INT_ADD | V26, V19 | V6 | ((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) | exact under CFG |
| O10 | B4 | ram:0xa20c04 + 1 | LOAD | V20, V6 | V7 | ((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) | exact under CFG |
| O11 | B4 | ram:0xa20c04 + 2 | INT_EQUAL | V7, V21 | V8 | ((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) | exact under CFG |
| O12 | B4 | ram:0xa20c04 + 3 | CBRANCH | V27, V8 | — | ((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) | exact under CFG |
| O13 | B5 | ram:0xa20c05 + 0 | INT_EQUAL | V7, V25 | V9 | (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) | exact under CFG |
| O14 | B5 | ram:0xa20c05 + 1 | CBRANCH | V28, V9 | — | (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) | exact under CFG |
| O15 | B6 | ram:0xa20c06 + 0 | RETURN | V29 | — | ((((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) && value:v7[register:16:4] != 0x2:4) | exact under CFG |
| O16 | B7 | ram:0xa20c07 + 0 | COPY | V26 | V10 | (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] == 0x1:4) | exact under CFG |
| O17 | B7 | ram:0xa20c07 + 1 | CALLIND | V30 | — | (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] == 0x1:4) | exact under CFG |
| O18 | B8 | ram:0xa20c08 + 0 | INT_ADD | V1, V32 | V11 | (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] == 0x1:4) | exact under CFG |
| O19 | B8 | ram:0xa20c08 + 1 | LOAD | V20, V11 | V12 | (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] == 0x1:4) | exact under CFG |
| O20 | B8 | ram:0xa20c08 + 2 | BRANCH | V33 | — | (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] == 0x1:4) | exact under CFG |
| O21 | B9 | ram:0xa20c09 + 0 | COPY | V26 | V13 | ((((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) && value:v7[register:16:4] == 0x2:4) | exact under CFG |
| O22 | B9 | ram:0xa20c09 + 1 | CALLIND | V30 | — | ((((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) && value:v7[register:16:4] == 0x2:4) | exact under CFG |
| O23 | B10 | ram:0xa20c0a + 0 | INT_ADD | V2, V34 | V14 | ((((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) && value:v7[register:16:4] == 0x2:4) | exact under CFG |
| O24 | B10 | ram:0xa20c0a + 1 | LOAD | V20, V14 | V15 | ((((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) && value:v7[register:16:4] == 0x2:4) | exact under CFG |
| O25 | B10 | ram:0xa20c0a + 2 | BRANCH | V33 | — | ((((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) && value:v7[register:16:4] == 0x2:4) | exact under CFG |
| O26 | B11 | ram:0xa20c0c + 0 | INT_ADD | V35, V36 | V16 | (((((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) && value:v7[register:16:4] == 0x2:4) \|\| (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] == 0x1:4)) | exact under CFG |
| O27 | B11 | ram:0xa20c0c + 1 | LOAD | V20, V16 | V17 | (((((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) && value:v7[register:16:4] == 0x2:4) \|\| (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] == 0x1:4)) | exact under CFG |
| O28 | B11 | ram:0xa20c0c + 2 | RETURN | V29 | — | (((((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] != 0x1:4) && value:v7[register:16:4] == 0x2:4) \|\| (((true && register:144:1 != 0) \|\| (true && register:144:1 == 0)) && value:v7[register:16:4] == 0x1:4)) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSI | O17 | — |  | yes |
| V2 | call effect | RSI | O22 | — |  | yes |
| V3 | SSA output | RSI | O1 | — |  | yes |
| V4 | SSA output | u_a20d00:8 | O2 | — |  | yes |
| V5 | SSA output | u_a20d08:8 | O6 | — |  | yes |
| V6 | SSA output | u_a20d10:8 | O9 | — |  | yes |
| V7 | SSA output | register:0x10:4 | O10 | — |  | yes |
| V8 | SSA output | u_a20d18:1 | O11 | — |  | yes |
| V9 | SSA output | u_a20d19:1 | O13 | — |  | yes |
| V10 | SSA output | RCX | O16 | — |  | yes |
| V11 | SSA output | u_a20d20:8 | O18 | — |  | yes |
| V12 | SSA output | u_a20d28:8 | O19 | — |  | yes |
| V13 | SSA output | RCX | O21 | — |  | yes |
| V14 | SSA output | u_a20d30:8 | O23 | — |  | yes |
| V15 | SSA output | u_a20d38:8 | O24 | — |  | yes |
| V16 | SSA output | u_a20d40:8 | O26 | — |  | yes |
| V17 | SSA output | u_a20d48:8 | O27 | — |  | yes |
| V18 | local entry | RCX | — | — |  | yes |
| V19 | constant | 0x4:8 | — | 0x4 |  | yes |
| V20 | constant | 0x1:8 | — | 0x1 |  | yes |
| V21 | constant | 0x1:4 | — | 0x1 |  | yes |
| V22 | constant | 0xa20c03:8 | — | 0xa20c03 |  | yes |
| V23 | local entry | register:0x90:1 | — | — |  | yes |
| V24 | constant | 0xa20c04:8 | — | 0xa20c04 |  | yes |
| V25 | constant | 0x2:4 | — | 0x2 |  | yes |
| V26 | PHI | RSI | — | — | V3 via e4[slot 0], V3 via e5[slot 1] | yes |
| V27 | constant | 0xa20c07:8 | — | 0xa20c07 |  | yes |
| V28 | constant | 0xa20c09:8 | — | 0xa20c09 |  | yes |
| V29 | constant | 0x0:8 | — | 0x0 |  | yes |
| V30 | PHI | RAX | — | — | V31 via e4[slot 0], V31 via e5[slot 1] | yes |
| V31 | local entry | RAX | — | — |  | yes |
| V32 | constant | 0x20:8 | — | 0x20 |  | yes |
| V33 | constant | 0xa20c0c:8 | — | 0xa20c0c |  | yes |
| V34 | constant | 0x28:8 | — | 0x28 |  | yes |
| V35 | PHI | RSI | — | — | V1 via e11[slot 0], V2 via e13[slot 1] | yes |
| V36 | constant | 0x30:8 | — | 0x30 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V18 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 INT_ADD input[0] | V3 | RSI (register offset 0x30, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O3 STORE input[1] | V4 | u_a20d00:8 |
| unnamed register slice (register offset 0x90, 1 byte) | O4 CBRANCH input[1] | V23 | unnamed register slice (register offset 0x90, 1 byte) |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V3 | RSI (register offset 0x30, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O7 STORE input[1] | V5 | u_a20d08:8 |
| RCX (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V26 | RSI (register offset 0x30, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 LOAD input[1] | V6 | u_a20d10:8 |
| RCX (register offset 0x8, 8 bytes) | O11 INT_EQUAL input[0] | V7 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O12 CBRANCH input[1] | V8 | u_a20d18:1 |
| RCX (register offset 0x8, 8 bytes) | O13 INT_EQUAL input[0] | V7 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O14 CBRANCH input[1] | V9 | u_a20d19:1 |
| RCX (register offset 0x8, 8 bytes) | O16 COPY input[0] | V26 | RSI (register offset 0x30, 8 bytes) |
| RAX (register offset 0x0, 8 bytes) | O17 CALLIND input[0] | V30 | RAX (register offset 0x0, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O21 COPY input[0] | V26 | RSI (register offset 0x30, 8 bytes) |
| RAX (register offset 0x0, 8 bytes) | O22 CALLIND input[0] | V30 | RAX (register offset 0x0, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | may read | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RSI (register offset 0x30, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| unnamed register slice (register offset 0x90, 1 byte) | must read | Single byte-level fact |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| conditional_constructor_unknown_caller@ram:10619904/g:3/call:10619911:1 | 1 | O17 | V30 | unresolved | virtual target/effect relation resolved at query time |
| conditional_constructor_unknown_caller@ram:10619904/g:3/call:10619913:1 | 1 | O22 | V30 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V4 | V21 | 4 | none observed | no |
| M2 | O7 | STORE | V5 | V25 | 4 | M1 | no |
| M3 | O10 | LOAD | V6 | V7 | 4 | M2 | no |
| M4 | O19 | LOAD | V11 | V12 | 8 | M3 | yes |
| M5 | O24 | LOAD | V14 | V15 | 8 | M4 | yes |
| M6 | O27 | LOAD | V16 | V17 | 8 | M5 | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: conditional_constructor_direct_caller / V26 PHI / RSI

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(["conditional_constructor_direct_caller / V3 SSA output<br/>RSI<br/>def O1"])
F0_V18(["conditional_constructor_direct_caller / V18 local entry<br/>RCX"])
class F0_V18 entryPoint;
F0_V26(("conditional_constructor_direct_caller / V26 PHI<br/>RSI<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V26 traversalOrigin;
F0_O1["conditional_constructor_direct_caller / O1 COPY<br/>ram:0xa20a00<br/>writes RSI<br/>inputs RCX"]
F0_V26 -.->|PHI alternative / may| F0_V3
F0_O1 -->|value / def-use / must| F0_V18
F0_V3 -->|value / def-use / must| F0_O1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V26_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V26_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **22**; nodes: **15**; edges: **14**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V6(["conditional_constructor_direct_caller / V6 SSA output<br/>u_a20b10:8<br/>def O9"])
F0_V7(["conditional_constructor_direct_caller / V7 SSA output<br/>register:0x10:4<br/>def O10"])
F0_V8(["conditional_constructor_direct_caller / V8 SSA output<br/>u_a20b18:1<br/>def O11"])
F0_V9(["conditional_constructor_direct_caller / V9 SSA output<br/>u_a20b19:1<br/>def O13"])
F0_V10(["conditional_constructor_direct_caller / V10 SSA output<br/>RCX<br/>def O16"])
F0_V13(["conditional_constructor_direct_caller / V13 SSA output<br/>RCX<br/>def O21"])
F0_V26(("conditional_constructor_direct_caller / V26 PHI<br/>RSI<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V26 traversalOrigin;
F0_O9["conditional_constructor_direct_caller / O9 INT_ADD<br/>ram:0xa20a04<br/>writes u_a20b10:8<br/>inputs RSI, 0x4:8"]
F0_O10["conditional_constructor_direct_caller / O10 LOAD<br/>ram:0xa20a04<br/>writes register:0x10:4<br/>inputs 0x1:8, u_a20b10:8"]
class F0_O10 loadStoreOperation;
F0_O11["conditional_constructor_direct_caller / O11 INT_EQUAL<br/>ram:0xa20a04<br/>writes u_a20b18:1<br/>inputs register:0x10:4, 0x1:4"]
F0_O12["conditional_constructor_direct_caller / O12 CBRANCH<br/>ram:0xa20a04<br/>inputs 0xa20a07:8, u_a20b18:1"]
F0_O13["conditional_constructor_direct_caller / O13 INT_EQUAL<br/>ram:0xa20a05<br/>writes u_a20b19:1<br/>inputs register:0x10:4, 0x2:4"]
F0_O14["conditional_constructor_direct_caller / O14 CBRANCH<br/>ram:0xa20a05<br/>inputs 0xa20a09:8, u_a20b19:1"]
F0_O16["conditional_constructor_direct_caller / O16 COPY<br/>ram:0xa20a07<br/>writes RCX<br/>inputs RSI"]
F0_O21["conditional_constructor_direct_caller / O21 COPY<br/>ram:0xa20a09<br/>writes RCX<br/>inputs RSI"]
F0_V6 -->|address / must| F0_O10
F0_V7 -->|value / def-use / must| F0_O11
F0_V7 -->|value / def-use / must| F0_O13
F0_V8 -->|control / must| F0_O12
F0_V9 -->|control / must| F0_O14
F0_V26 -->|value / def-use / must| F0_O9
F0_V26 -->|value / def-use / must| F0_O16
F0_V26 -->|value / def-use / must| F0_O21
F0_O9 -->|value / def-use / must| F0_V6
F0_O10 -->|value / def-use / must| F0_V7
F0_O11 -->|value / def-use / must| F0_V8
F0_O13 -->|value / def-use / must| F0_V9
F0_O16 -->|value / def-use / must| F0_V10
F0_O21 -->|value / def-use / must| F0_V13
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

