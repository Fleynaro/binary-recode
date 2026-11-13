# Global DFG Integration Report: KnownAndResidualSharedCalleeMemoryRoutesRemainOpen

Two guarded caller branches reach a known writer through one relay, but the relay also has an unresolved target. The exact writer STORE remains visible on both routes while the current state stays incomplete.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["guarded_shared_writer_caller<br/>ram:0x820000"])
CALL_F1(["guarded_shared_writer_relay<br/>ram:0x820800"])
CALL_F2(["guarded_shared_writer_leaf<br/>ram:0x821000"])
CALL_F0 -->|O6 at ram:0x820001 / listed candidate| CALL_F1
CALL_F0 -->|O8 at ram:0x820004 / listed candidate| CALL_F1
CALL_F1 -->|O1 at ram:0x820800 / listed candidate| CALL_F2
CALL_UNKNOWN_F1_C0{{"Residual target/effect unknown"}}
CALL_F1 -.->|O1 at ram:0x820800 / residual unknown| CALL_UNKNOWN_F1_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_UNKNOWN_F1_C0 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use an immutable analysis-owned view (epoch 1) pinned to Global DFG target revision 6. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| guarded_shared_writer_caller | test.msvc_x64.rdi_preserved.v1 | yes | none |
| guarded_shared_writer_relay | none | no | none |
| guarded_shared_writer_leaf | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| guarded_shared_writer_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| guarded_shared_writer_relay | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| guarded_shared_writer_leaf | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| guarded_shared_writer_caller | ram:0x820000 | 6 | 17 | 24 | 2 | 3 | yes |
| guarded_shared_writer_relay | ram:0x820800 | 2 | 2 | 2 | 1 | 0 | yes |
| guarded_shared_writer_leaf | ram:0x821000 | 1 | 5 | 9 | 0 | 2 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| guarded_shared_writer_relay@ram:8521728/g:2/call:8521728:0 | guarded_shared_writer_leaf | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| guarded_shared_writer_relay@ram:8521728/g:2/call:8521728:0 | guarded_shared_writer_leaf | `register:0x10:4` | No direct callee LOAD supplied | local entry (`register:0x10:4`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |

## Function guarded_shared_writer_caller

Entry: ram:0x820000; local graph revision: 3; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct GuardedRecord { unsigned int type; unsigned int padding; unsigned int payload; };
float read_after_unknown_target(GuardedRecord *p) {
    if (p->type == 1) relay_update(p); else relay_update(p);
    // The fixture retains a payload LOAD to inspect a separate memory range.
    (void)p->payload;
    union { unsigned int bits; float value; } type_as_float;
    type_as_float.bits = p->type;
    return type_as_float.value + 1.0f;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x820000 | 0 | COPY | RCX | RDI |
| ram:0x820000 | 1 | INT_ADD | u_820100:8 | RDI, 0x4:8 |
| ram:0x820000 | 2 | LOAD | u_820108:4 | 0x1:8, u_820100:8 |
| ram:0x820000 | 3 | INT_EQUAL | u_82010c:1 | u_820108:4, 0x1:4 |
| ram:0x820000 | 4 | CBRANCH | — | 0x820004:8, u_82010c:1 |
| ram:0x820001 | 0 | CALL | — | 0x820800:8 |
| ram:0x820002 | 0 | BRANCH | — | 0x820008:8 |
| ram:0x820004 | 0 | CALL | — | 0x820800:8 |
| ram:0x820005 | 0 | BRANCH | — | 0x820008:8 |
| ram:0x820008 | 0 | INT_ADD | u_820110:8 | RDI, 0x10:8 |
| ram:0x820008 | 1 | LOAD | u_820118:4 | 0x1:8, u_820110:8 |
| ram:0x820008 | 2 | COPY | register:0x0:4 | u_820118:4 |
| ram:0x820008 | 3 | INT_ADD | u_820120:8 | RDI, 0x4:8 |
| ram:0x820008 | 4 | LOAD | u_820128:4 | 0x1:8, u_820120:8 |
| ram:0x820008 | 5 | FLOAT_ADD | u_82012c:4 | u_820128:4, 0x3f800000:4 |
| ram:0x820008 | 6 | COPY | register:0x0:4 | u_82012c:4 |
| ram:0x820008 | 7 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x820000 … ram:0x820000\nops=5"]
F0_B2["B2\nram:0x820001 … ram:0x820001\nops=1"]
F0_B3["B3\nram:0x820002 … ram:0x820002\nops=1"]
F0_B4["B4\nram:0x820004 … ram:0x820004\nops=1"]
F0_B5["B5\nram:0x820005 … ram:0x820005\nops=1"]
F0_B6["B6\nram:0x820008 … ram:0x820008\nops=8"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B4
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 unconditional / in-slot 0| F0_B3
F0_B3 -->|e5 unconditional / in-slot 0| F0_B6
F0_B4 -->|e6 unconditional / in-slot 0| F0_B5
F0_B5 -->|e7 unconditional / in-slot 1| F0_B6
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | value:v5[u_820108:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v5[u_820108:4] != 0x1:4 | no |
| e4 | B2 | 0 | B3 | 0 | unconditional | true | no |
| e5 | B3 | 0 | B6 | 0 | unconditional | true | no |
| e6 | B4 | 0 | B5 | 0 | unconditional | true | no |
| e7 | B5 | 0 | B6 | 1 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nRDI"]
F0_V2["V2 call effect\nRDI"]
F0_V3["V3 SSA output\nRCX"]
F0_V9["V9 SSA output\nregister:0x0:4"]
F0_V13["V13 SSA output\nregister:0x0:4"]
F0_V14["V14 local entry\nRDI"]
class F0_V14 entryPoint;
F0_V15["V15 constant\n0x4:8\n0x4"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x1:8\n0x1"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0x1:4\n0x1"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x820004:8\n0x820004"]
class F0_V18 constantValue;
F0_V19["V19 constant\n0x820800:8\n0x820800"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0x820008:8\n0x820008"]
class F0_V20 constantValue;
F0_V21["V21 PHI\nRDI"]
F0_V22["V22 constant\n0x10:8\n0x10"]
class F0_V22 constantValue;
F0_V23["V23 constant\n0x3f800000:4\n0x3f800000"]
class F0_V23 constantValue;
F0_V24["V24 constant\n0x0:8\n0x0"]
class F0_V24 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 LOAD\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 INT_EQUAL\nB1"]
F0_O5["O5 CBRANCH\nB1"]
F0_O6["O6 CALL\nB2"]
F0_O7["O7 BRANCH\nB3"]
F0_O8["O8 CALL\nB4"]
F0_O9["O9 BRANCH\nB5"]
F0_O10["O10 INT_ADD\nB6"]
F0_O11["O11 LOAD\nB6"]
class F0_O11 loadStoreOperation;
F0_O12["O12 COPY\nB6"]
F0_O13["O13 INT_ADD\nB6"]
F0_O14["O14 LOAD\nB6"]
class F0_O14 loadStoreOperation;
F0_O15["O15 FLOAT_ADD\nB6"]
F0_O16["O16 COPY\nB6"]
F0_O17["O17 RETURN\nB6"]
F0_V14 -->|input 0| F0_O1
F0_O1 -->|writes RCX| F0_V3
F0_V14 -->|input 0| F0_O2
F0_V15 -->|input 1| F0_O2
F0_V16 -->|input 0| F0_O3
F0_O2 -->|writes u_820100:8 / input 1| F0_O3
F0_O3 -->|writes u_820108:4 / input 0| F0_O4
F0_V17 -->|input 1| F0_O4
F0_V18 -->|input 0| F0_O5
F0_O4 -->|writes u_82010c:1 / input 1| F0_O5
F0_V19 -->|input 0| F0_O6
F0_V20 -->|input 0| F0_O7
F0_V19 -->|input 0| F0_O8
F0_V20 -->|input 0| F0_O9
F0_V21 -->|input 0| F0_O10
F0_V22 -->|input 1| F0_O10
F0_V16 -->|input 0| F0_O11
F0_O10 -->|writes u_820110:8 / input 1| F0_O11
F0_O11 -->|writes u_820118:4 / input 0| F0_O12
F0_O12 -->|writes register:0x0:4| F0_V9
F0_V21 -->|input 0| F0_O13
F0_V15 -->|input 1| F0_O13
F0_V16 -->|input 0| F0_O14
F0_O13 -->|writes u_820120:8 / input 1| F0_O14
F0_O14 -->|writes u_820128:4 / input 0| F0_O15
F0_V23 -->|input 1| F0_O15
F0_O15 -->|writes u_82012c:4 / input 0| F0_O16
F0_O16 -->|writes register:0x0:4| F0_V13
F0_V24 -->|input 0| F0_O17
F0_V1 -->|phi e5 slot 0| F0_V21
F0_V2 -->|phi e7 slot 1| F0_V21
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x820000 + 0 | COPY | V14 | V3 | true | exact under CFG |
| O2 | B1 | ram:0x820000 + 1 | INT_ADD | V14, V15 | V4 | true | exact under CFG |
| O3 | B1 | ram:0x820000 + 2 | LOAD | V16, V4 | V5 | true | exact under CFG |
| O4 | B1 | ram:0x820000 + 3 | INT_EQUAL | V5, V17 | V6 | true | exact under CFG |
| O5 | B1 | ram:0x820000 + 4 | CBRANCH | V18, V6 | — | true | exact under CFG |
| O6 | B2 | ram:0x820001 + 0 | CALL | V19 | — | (true && value:v5[u_820108:4] != 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x820002 + 0 | BRANCH | V20 | — | (true && value:v5[u_820108:4] != 0x1:4) | exact under CFG |
| O8 | B4 | ram:0x820004 + 0 | CALL | V19 | — | (true && value:v5[u_820108:4] == 0x1:4) | exact under CFG |
| O9 | B5 | ram:0x820005 + 0 | BRANCH | V20 | — | (true && value:v5[u_820108:4] == 0x1:4) | exact under CFG |
| O10 | B6 | ram:0x820008 + 0 | INT_ADD | V21, V22 | V7 | ((true && value:v5[u_820108:4] != 0x1:4) \|\| (true && value:v5[u_820108:4] == 0x1:4)) | exact under CFG |
| O11 | B6 | ram:0x820008 + 1 | LOAD | V16, V7 | V8 | ((true && value:v5[u_820108:4] != 0x1:4) \|\| (true && value:v5[u_820108:4] == 0x1:4)) | exact under CFG |
| O12 | B6 | ram:0x820008 + 2 | COPY | V8 | V9 | ((true && value:v5[u_820108:4] != 0x1:4) \|\| (true && value:v5[u_820108:4] == 0x1:4)) | exact under CFG |
| O13 | B6 | ram:0x820008 + 3 | INT_ADD | V21, V15 | V10 | ((true && value:v5[u_820108:4] != 0x1:4) \|\| (true && value:v5[u_820108:4] == 0x1:4)) | exact under CFG |
| O14 | B6 | ram:0x820008 + 4 | LOAD | V16, V10 | V11 | ((true && value:v5[u_820108:4] != 0x1:4) \|\| (true && value:v5[u_820108:4] == 0x1:4)) | exact under CFG |
| O15 | B6 | ram:0x820008 + 5 | FLOAT_ADD | V11, V23 | V12 | ((true && value:v5[u_820108:4] != 0x1:4) \|\| (true && value:v5[u_820108:4] == 0x1:4)) | exact under CFG |
| O16 | B6 | ram:0x820008 + 6 | COPY | V12 | V13 | ((true && value:v5[u_820108:4] != 0x1:4) \|\| (true && value:v5[u_820108:4] == 0x1:4)) | exact under CFG |
| O17 | B6 | ram:0x820008 + 7 | RETURN | V24 | — | ((true && value:v5[u_820108:4] != 0x1:4) \|\| (true && value:v5[u_820108:4] == 0x1:4)) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RDI | O6 | — |  | yes |
| V2 | call effect | RDI | O8 | — |  | yes |
| V3 | SSA output | RCX | O1 | — |  | yes |
| V4 | SSA output | u_820100:8 | O2 | — |  | yes |
| V5 | SSA output | u_820108:4 | O3 | — |  | yes |
| V6 | SSA output | u_82010c:1 | O4 | — |  | yes |
| V7 | SSA output | u_820110:8 | O10 | — |  | yes |
| V8 | SSA output | u_820118:4 | O11 | — |  | yes |
| V9 | SSA output | register:0x0:4 | O12 | — |  | yes |
| V10 | SSA output | u_820120:8 | O13 | — |  | yes |
| V11 | SSA output | u_820128:4 | O14 | — |  | yes |
| V12 | SSA output | u_82012c:4 | O15 | — |  | yes |
| V13 | SSA output | register:0x0:4 | O16 | — |  | yes |
| V14 | local entry | RDI | — | — |  | yes |
| V15 | constant | 0x4:8 | — | 0x4 |  | yes |
| V16 | constant | 0x1:8 | — | 0x1 |  | yes |
| V17 | constant | 0x1:4 | — | 0x1 |  | yes |
| V18 | constant | 0x820004:8 | — | 0x820004 |  | yes |
| V19 | constant | 0x820800:8 | — | 0x820800 |  | yes |
| V20 | constant | 0x820008:8 | — | 0x820008 |  | yes |
| V21 | PHI | RDI | — | — | V1 via e5[slot 0], V2 via e7[slot 1] | yes |
| V22 | constant | 0x10:8 | — | 0x10 |  | yes |
| V23 | constant | 0x3f800000:4 | — | 0x3f800000 |  | yes |
| V24 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDI (register offset 0x38, 8 bytes) | O1 COPY input[0] | V14 | RDI (register offset 0x38, 8 bytes) |
| RDI (register offset 0x38, 8 bytes) | O2 INT_ADD input[0] | V14 | RDI (register offset 0x38, 8 bytes) |
| RDI (register offset 0x38, 8 bytes) | O3 LOAD input[1] | V4 | u_820100:8 |
| RDI (register offset 0x38, 8 bytes) | O4 INT_EQUAL input[0] | V5 | u_820108:4 |
| RDI (register offset 0x38, 8 bytes) | O5 CBRANCH input[1] | V6 | u_82010c:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RDI (register offset 0x38, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| guarded_shared_writer_caller@ram:8519680/g:3/call:8519681:0 | 0 | O6 | V19 | 0x820800 | virtual target/effect relation resolved at query time |
| guarded_shared_writer_caller@ram:8519680/g:3/call:8519684:0 | 0 | O8 | V19 | 0x820800 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V4 | V5 | 4 | none observed | no |
| M2 | O11 | LOAD | V7 | V8 | 4 | M1 | yes |
| M3 | O14 | LOAD | V10 | V11 | 4 | M2 | yes |

## Function guarded_shared_writer_relay

Entry: ram:0x820800; local graph revision: 2; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void relay_update(GuardedRecord *p) { update_type(p); /* one target unresolved */ }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x820800 | 0 | CALL | — | 0x821000:8 |
| ram:0x820801 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x820800 … ram:0x820800\nops=1"]
F1_B2["B2\nram:0x820801 … ram:0x820801\nops=1"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 unconditional / in-slot 0| F1_B2
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V1["V1 constant\n0x821000:8\n0x821000"]
class F1_V1 constantValue;
F1_V2["V2 constant\n0x0:8\n0x0"]
class F1_V2 constantValue;
F1_O1["O1 CALL\nB1"]
F1_O2["O2 RETURN\nB2"]
F1_V1 -->|input 0| F1_O1
F1_V2 -->|input 0| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x820800 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x820801 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x821000:8 | — | 0x821000 |  | yes |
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

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| guarded_shared_writer_relay@ram:8521728/g:2/call:8521728:0 | 0 | O1 | V1 | 0x821000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function guarded_shared_writer_leaf

Entry: ram:0x821000; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void update_type(GuardedRecord *p) { p->type = 2; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x821000 | 0 | INT_ADD | u_821100:8 | RCX, 0x4:8 |
| ram:0x821000 | 1 | STORE | — | 0x1:8, u_821100:8, 0x2:4 |
| ram:0x821000 | 2 | INT_ADD | u_821108:8 | RCX, 0x18:8 |
| ram:0x821000 | 3 | STORE | — | 0x1:8, u_821108:8, register:0x10:4 |
| ram:0x821000 | 4 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x821000 … ram:0x821000\nops=5"]
F2_ENTRY -->|entry e1| F2_B1
class F2_ENTRY entryPoint;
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
F2_V3["V3 local entry\nRCX"]
class F2_V3 entryPoint;
F2_V4["V4 constant\n0x4:8\n0x4"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x1:8\n0x1"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x2:4\n0x2"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0x18:8\n0x18"]
class F2_V7 constantValue;
F2_V8["V8 local entry\nregister:0x10:4"]
class F2_V8 entryPoint;
F2_V9["V9 constant\n0x0:8\n0x0"]
class F2_V9 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 STORE\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 INT_ADD\nB1"]
F2_O4["O4 STORE\nB1"]
class F2_O4 loadStoreOperation;
F2_O5["O5 RETURN\nB1"]
F2_V3 -->|input 0| F2_O1
F2_V4 -->|input 1| F2_O1
F2_V5 -->|input 0| F2_O2
F2_O1 -->|writes u_821100:8 / input 1| F2_O2
F2_V6 -->|input 2| F2_O2
F2_V3 -->|input 0| F2_O3
F2_V7 -->|input 1| F2_O3
F2_V5 -->|input 0| F2_O4
F2_O3 -->|writes u_821108:8 / input 1| F2_O4
F2_V8 -->|input 2| F2_O4
F2_V9 -->|input 0| F2_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x821000 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x821000 + 1 | STORE | V5, V1, V6 | — | true | exact under CFG |
| O3 | B1 | ram:0x821000 + 2 | INT_ADD | V3, V7 | V2 | true | exact under CFG |
| O4 | B1 | ram:0x821000 + 3 | STORE | V5, V2, V8 | — | true | exact under CFG |
| O5 | B1 | ram:0x821000 + 4 | RETURN | V9 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_821100:8 | O1 | — |  | yes |
| V2 | SSA output | u_821108:8 | O3 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x4:8 | — | 0x4 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x2:4 | — | 0x2 |  | yes |
| V7 | constant | 0x18:8 | — | 0x18 |  | yes |
| V8 | local entry | register:0x10:4 | — | — |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_821100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 STORE input[1] | V2 | u_821108:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O4 STORE input[2] | V8 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | must read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V6 | 4 | none observed | no |
| M2 | O4 | STORE | V2 | V8 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: guarded_shared_writer_caller / V21 PHI / RDI

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **9**; nodes: **4**; edges: **4**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["guarded_shared_writer_caller / V1 call effect<br/>RDI<br/>def O6"])
F0_V2(["guarded_shared_writer_caller / V2 call effect<br/>RDI<br/>def O8"])
F0_V14(["guarded_shared_writer_caller / V14 local entry<br/>RDI"])
class F0_V14 entryPoint;
F0_V21(("guarded_shared_writer_caller / V21 PHI<br/>RDI<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V21 traversalOrigin;
F0_V21 -.->|PHI alternative / may| F0_V1
F0_V21 -.->|PHI alternative / may| F0_V2
F0_V1 -.->|call effect / return state / may / value:v5&#91;u_820108:4&#93; != 0x1:4| F0_V14
F0_V2 -.->|call effect / return state / may / value:v5&#91;u_820108:4&#93; == 0x1:4| F0_V14
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V21_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V21_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `residual_call_target`; traversed states: **23**; nodes: **15**; edges: **14**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V7(["guarded_shared_writer_caller / V7 SSA output<br/>u_820110:8<br/>def O10"])
F0_V8(["guarded_shared_writer_caller / V8 SSA output<br/>u_820118:4<br/>def O11"])
F0_V9(["guarded_shared_writer_caller / V9 SSA output<br/>register:0x0:4<br/>def O12"])
F0_V10(["guarded_shared_writer_caller / V10 SSA output<br/>u_820120:8<br/>def O13"])
F0_V11(["guarded_shared_writer_caller / V11 SSA output<br/>u_820128:4<br/>def O14"])
F0_V12(["guarded_shared_writer_caller / V12 SSA output<br/>u_82012c:4<br/>def O15"])
F0_V13(["guarded_shared_writer_caller / V13 SSA output<br/>register:0x0:4<br/>def O16"])
F0_V21(("guarded_shared_writer_caller / V21 PHI<br/>RDI<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V21 traversalOrigin;
F0_O10["guarded_shared_writer_caller / O10 INT_ADD<br/>ram:0x820008<br/>writes u_820110:8<br/>inputs RDI, 0x10:8"]
F0_O11["guarded_shared_writer_caller / O11 LOAD<br/>ram:0x820008<br/>writes u_820118:4<br/>inputs 0x1:8, u_820110:8"]
class F0_O11 loadStoreOperation;
F0_O12["guarded_shared_writer_caller / O12 COPY<br/>ram:0x820008<br/>writes register:0x0:4<br/>inputs u_820118:4"]
F0_O13["guarded_shared_writer_caller / O13 INT_ADD<br/>ram:0x820008<br/>writes u_820120:8<br/>inputs RDI, 0x4:8"]
F0_O14["guarded_shared_writer_caller / O14 LOAD<br/>ram:0x820008<br/>writes u_820128:4<br/>inputs 0x1:8, u_820120:8"]
class F0_O14 loadStoreOperation;
F0_O15["guarded_shared_writer_caller / O15 FLOAT_ADD<br/>ram:0x820008<br/>writes u_82012c:4<br/>inputs u_820128:4, 0x3f800000:4"]
F0_O16["guarded_shared_writer_caller / O16 COPY<br/>ram:0x820008<br/>writes register:0x0:4<br/>inputs u_82012c:4"]
F0_V7 -->|address / must| F0_O11
F0_V8 -->|value / def-use / must| F0_O12
F0_V10 -->|address / must| F0_O14
F0_V11 -->|value / def-use / must| F0_O15
F0_V12 -->|value / def-use / must| F0_O16
F0_V21 -->|value / def-use / must| F0_O10
F0_V21 -->|value / def-use / must| F0_O13
F0_O10 -->|value / def-use / must| F0_V7
F0_O11 -->|value / def-use / must| F0_V8
F0_O12 -->|value / def-use / must| F0_V9
F0_O13 -->|value / def-use / must| F0_V10
F0_O14 -->|value / def-use / must| F0_V11
F0_O15 -->|value / def-use / must| F0_V12
F0_O16 -->|value / def-use / must| F0_V13
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V21_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: residual_call_target<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V21_FORWARD_FRONTIER_0 traversalFrontier;
```
