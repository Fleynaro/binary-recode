# Global DFG Integration Report: RegularTypeGraphGuardedAffineArrayTwoHopCallProjection

A caller guards and stores element i, then invokes an unguarded relay with i and j. The relay forwards its index unchanged to a guarded reader. Only the i route may compose the caller discriminator across both call hops; the j route keeps its independent reader guard and a visible type-constraint frontier.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["guarded_affine_array_projection_caller<br/>ram:0x9eb000"])
CALL_F1(["guarded_affine_array_payload_relay<br/>ram:0x9ec000"])
CALL_F2(["guarded_affine_array_payload_reader<br/>ram:0x9ed000"])
CALL_F0 -->|O11 at ram:0x9eb007 / direct| CALL_F1
CALL_F0 -->|O14 at ram:0x9eb00a / direct| CALL_F1
CALL_F1 -->|O1 at ram:0x9ec000 / direct| CALL_F2
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-97ed807759176fe1c6ea39478080477b666c565757eca8081d7368a4f5b5f169` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| guarded_affine_array_projection_caller | none | no | none |
| guarded_affine_array_payload_relay | none | no | none |
| guarded_affine_array_payload_reader | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| guarded_affine_array_projection_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| guarded_affine_array_payload_relay | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| guarded_affine_array_payload_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| guarded_affine_array_projection_caller | ram:0x9eb000 | 5 | 15 | 22 | 2 | 2 | yes |
| guarded_affine_array_payload_relay | ram:0x9ec000 | 2 | 2 | 2 | 1 | 0 | yes |
| guarded_affine_array_payload_reader | ram:0x9ed000 | 3 | 9 | 15 | 0 | 2 | yes |

## Query observations

- The paired forward slices start at i and the saved j value, then visualize their distinct paths through the relay callsite into the same reader formal and guarded field operations.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0 | guarded_affine_array_payload_reader | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0 | guarded_affine_array_payload_reader | `register:0x10:4` | No direct callee LOAD supplied | local entry (`register:0x10:4`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |

## Function guarded_affine_array_projection_caller

Entry: ram:0x9eb000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Element { unsigned int reserved[2]; unsigned int tag; unsigned int payload; };
void caller(Element *base, unsigned int i, unsigned int j, unsigned int value) {
    if (base[i].tag == 1) {
        base[i].payload = value;
        payload_relay(base, i);
        payload_relay(base, j);
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9eb000 | 0 | COPY | RSI | RCX |
| ram:0x9eb001 | 0 | COPY | u_9eb100:4 | register:0x40:4 |
| ram:0x9eb002 | 0 | PTRADD | u_9eb108:8 | RCX, register:0x10:4, 0x20:8 |
| ram:0x9eb002 | 1 | INT_ADD | u_9eb110:8 | u_9eb108:8, 0x8:8 |
| ram:0x9eb002 | 2 | LOAD | u_9eb118:4 | 0x1:8, u_9eb110:8 |
| ram:0x9eb002 | 3 | INT_EQUAL | u_9eb120:1 | u_9eb118:4, 0x1:4 |
| ram:0x9eb002 | 4 | CBRANCH | — | 0x9eb005:8, u_9eb120:1 |
| ram:0x9eb003 | 0 | RETURN | — | 0x0:4 |
| ram:0x9eb005 | 0 | INT_ADD | u_9eb128:8 | u_9eb108:8, 0xc:8 |
| ram:0x9eb006 | 0 | STORE | — | 0x1:8, u_9eb128:8, register:0x48:4 |
| ram:0x9eb007 | 0 | CALL | — | 0x9ec000:8 |
| ram:0x9eb008 | 0 | COPY | RCX | RSI |
| ram:0x9eb009 | 0 | COPY | register:0x10:4 | u_9eb100:4 |
| ram:0x9eb00a | 0 | CALL | — | 0x9ec000:8 |
| ram:0x9eb00b | 0 | RETURN | — | 0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x9eb000 … ram:0x9eb002\nops=7"]
F0_B2["B2\nram:0x9eb003 … ram:0x9eb003\nops=1"]
F0_B3["B3\nram:0x9eb005 … ram:0x9eb007\nops=3"]
F0_B4["B4\nram:0x9eb008 … ram:0x9eb00a\nops=3"]
F0_B5["B5\nram:0x9eb00b … ram:0x9eb00b\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B3 -->|e4 unconditional / in-slot 0| F0_B4
F0_B4 -->|e5 unconditional / in-slot 0| F0_B5
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v6[u_9eb118:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v6[u_9eb118:4] != 0x1:4 | no |
| e4 | B3 | 0 | B4 | 0 | unconditional | true | no |
| e5 | B4 | 0 | B5 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nRSI"]
F0_V2["V2 SSA output\nRSI"]
F0_V9["V9 SSA output\nRCX"]
F0_V10["V10 SSA output\nregister:0x10:4"]
F0_V11["V11 local entry\nRCX"]
class F0_V11 entryPoint;
F0_V12["V12 local entry\nregister:0x40:4"]
class F0_V12 entryPoint;
F0_V13["V13 local entry\nregister:0x10:4"]
class F0_V13 entryPoint;
F0_V14["V14 constant\n0x20:8\n0x20"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x8:8\n0x8"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x1:8\n0x1"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0x1:4\n0x1"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x9eb005:8\n0x9eb005"]
class F0_V18 constantValue;
F0_V19["V19 constant\n0x0:4\n0x0"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0xc:8\n0xc"]
class F0_V20 constantValue;
F0_V21["V21 local entry\nregister:0x48:4"]
class F0_V21 entryPoint;
F0_V22["V22 constant\n0x9ec000:8\n0x9ec000"]
class F0_V22 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 COPY\nB1"]
F0_O3["O3 PTRADD\nB1"]
F0_O4["O4 INT_ADD\nB1"]
F0_O5["O5 LOAD\nB1"]
class F0_O5 loadStoreOperation;
F0_O6["O6 INT_EQUAL\nB1"]
F0_O7["O7 CBRANCH\nB1"]
F0_O8["O8 RETURN\nB2"]
F0_O9["O9 INT_ADD\nB3"]
F0_O10["O10 STORE\nB3"]
class F0_O10 loadStoreOperation;
F0_O11["O11 CALL\nB3"]
F0_O12["O12 COPY\nB4"]
F0_O13["O13 COPY\nB4"]
F0_O14["O14 CALL\nB4"]
F0_O15["O15 RETURN\nB5"]
F0_V11 -->|input 0| F0_O1
F0_O1 -->|writes RSI| F0_V2
F0_V12 -->|input 0| F0_O2
F0_V11 -->|input 0| F0_O3
F0_V13 -->|input 1| F0_O3
F0_V14 -->|input 2| F0_O3
F0_O3 -->|writes u_9eb108:8 / input 0| F0_O4
F0_V15 -->|input 1| F0_O4
F0_V16 -->|input 0| F0_O5
F0_O4 -->|writes u_9eb110:8 / input 1| F0_O5
F0_O5 -->|writes u_9eb118:4 / input 0| F0_O6
F0_V17 -->|input 1| F0_O6
F0_V18 -->|input 0| F0_O7
F0_O6 -->|writes u_9eb120:1 / input 1| F0_O7
F0_V19 -->|input 0| F0_O8
F0_O3 -->|writes u_9eb108:8 / input 0| F0_O9
F0_V20 -->|input 1| F0_O9
F0_V16 -->|input 0| F0_O10
F0_O9 -->|writes u_9eb128:8 / input 1| F0_O10
F0_V21 -->|input 2| F0_O10
F0_V22 -->|input 0| F0_O11
F0_V1 -->|input 0| F0_O12
F0_O12 -->|writes RCX| F0_V9
F0_O2 -->|writes u_9eb100:4 / input 0| F0_O13
F0_O13 -->|writes register:0x10:4| F0_V10
F0_V22 -->|input 0| F0_O14
F0_V19 -->|input 0| F0_O15
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x9eb000 + 0 | COPY | V11 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x9eb001 + 0 | COPY | V12 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x9eb002 + 0 | PTRADD | V11, V13, V14 | V4 | true | exact under CFG |
| O4 | B1 | ram:0x9eb002 + 1 | INT_ADD | V4, V15 | V5 | true | exact under CFG |
| O5 | B1 | ram:0x9eb002 + 2 | LOAD | V16, V5 | V6 | true | exact under CFG |
| O6 | B1 | ram:0x9eb002 + 3 | INT_EQUAL | V6, V17 | V7 | true | exact under CFG |
| O7 | B1 | ram:0x9eb002 + 4 | CBRANCH | V18, V7 | — | true | exact under CFG |
| O8 | B2 | ram:0x9eb003 + 0 | RETURN | V19 | — | (true && value:v6[u_9eb118:4] != 0x1:4) | exact under CFG |
| O9 | B3 | ram:0x9eb005 + 0 | INT_ADD | V4, V20 | V8 | (true && value:v6[u_9eb118:4] == 0x1:4) | exact under CFG |
| O10 | B3 | ram:0x9eb006 + 0 | STORE | V16, V8, V21 | — | (true && value:v6[u_9eb118:4] == 0x1:4) | exact under CFG |
| O11 | B3 | ram:0x9eb007 + 0 | CALL | V22 | — | (true && value:v6[u_9eb118:4] == 0x1:4) | exact under CFG |
| O12 | B4 | ram:0x9eb008 + 0 | COPY | V1 | V9 | (true && value:v6[u_9eb118:4] == 0x1:4) | exact under CFG |
| O13 | B4 | ram:0x9eb009 + 0 | COPY | V3 | V10 | (true && value:v6[u_9eb118:4] == 0x1:4) | exact under CFG |
| O14 | B4 | ram:0x9eb00a + 0 | CALL | V22 | — | (true && value:v6[u_9eb118:4] == 0x1:4) | exact under CFG |
| O15 | B5 | ram:0x9eb00b + 0 | RETURN | V19 | — | (true && value:v6[u_9eb118:4] == 0x1:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSI | O11 | — |  | yes |
| V2 | SSA output | RSI | O1 | — |  | yes |
| V3 | SSA output | u_9eb100:4 | O2 | — |  | yes |
| V4 | SSA output | u_9eb108:8 | O3 | — |  | yes |
| V5 | SSA output | u_9eb110:8 | O4 | — |  | yes |
| V6 | SSA output | u_9eb118:4 | O5 | — |  | yes |
| V7 | SSA output | u_9eb120:1 | O6 | — |  | yes |
| V8 | SSA output | u_9eb128:8 | O9 | — |  | yes |
| V9 | SSA output | RCX | O12 | — |  | yes |
| V10 | SSA output | register:0x10:4 | O13 | — |  | yes |
| V11 | local entry | RCX | — | — |  | yes |
| V12 | local entry | register:0x40:4 | — | — |  | yes |
| V13 | local entry | register:0x10:4 | — | — |  | yes |
| V14 | constant | 0x20:8 | — | 0x20 |  | yes |
| V15 | constant | 0x8:8 | — | 0x8 |  | yes |
| V16 | constant | 0x1:8 | — | 0x1 |  | yes |
| V17 | constant | 0x1:4 | — | 0x1 |  | yes |
| V18 | constant | 0x9eb005:8 | — | 0x9eb005 |  | yes |
| V19 | constant | 0x0:4 | — | 0x0 |  | yes |
| V20 | constant | 0xc:8 | — | 0xc |  | yes |
| V21 | local entry | register:0x48:4 | — | — |  | yes |
| V22 | constant | 0x9ec000:8 | — | 0x9ec000 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V11 | RCX (register offset 0x8, 8 bytes) |
| R8 slice at byte +0 (register offset 0x40, 4 bytes) | O2 COPY input[0] | V12 | R8 slice at byte +0 (register offset 0x40, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O3 PTRADD input[0] | V11 | RCX (register offset 0x8, 8 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O3 PTRADD input[1] | V13 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O4 INT_ADD input[0] | V4 | u_9eb108:8 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V4 | u_9eb108:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O5 LOAD input[1] | V5 | u_9eb110:8 |
| RCX (register offset 0x8, 8 bytes) | O5 LOAD input[1] | V5 | u_9eb110:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 INT_EQUAL input[0] | V6 | u_9eb118:4 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_EQUAL input[0] | V6 | u_9eb118:4 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 CBRANCH input[1] | V7 | u_9eb120:1 |
| RCX (register offset 0x8, 8 bytes) | O7 CBRANCH input[1] | V7 | u_9eb120:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O9 INT_ADD input[0] | V4 | u_9eb108:8 |
| RCX (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V4 | u_9eb108:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O10 STORE input[1] | V8 | u_9eb128:8 |
| RCX (register offset 0x8, 8 bytes) | O10 STORE input[1] | V8 | u_9eb128:8 |
| R9 slice at byte +0 (register offset 0x48, 4 bytes) | O10 STORE input[2] | V21 | R9 slice at byte +0 (register offset 0x48, 4 bytes) |
| R8 slice at byte +0 (register offset 0x40, 4 bytes) | O13 COPY input[0] | V3 | u_9eb100:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | must read | Exact range and 4 byte facts agree |
| RSI (register offset 0x30, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| R8 slice at byte +0 (register offset 0x40, 4 bytes) | must read | Exact range and 4 byte facts agree |
| R9 slice at byte +0 (register offset 0x48, 4 bytes) | may read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399751:0 | 0 | O11 | V22 | 0x9ec000 | virtual target/effect relation resolved at query time |
| guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399754:0 | 0 | O14 | V22 | 0x9ec000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O5 | LOAD | V5 | V6 | 4 | none observed | no |
| M2 | O10 | STORE | V8 | V21 | 4 | M1 | no |

## Function guarded_affine_array_payload_relay

Entry: ram:0x9ec000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void payload_relay(Element *base, unsigned int index) {
    (void)read_guarded_payload(base, index);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9ec000 | 0 | CALL | — | 0x9ed000:8 |
| ram:0x9ec001 | 0 | RETURN | — | 0x0:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x9ec000 … ram:0x9ec000\nops=1"]
F1_B2["B2\nram:0x9ec001 … ram:0x9ec001\nops=1"]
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
F1_V1["V1 constant\n0x9ed000:8\n0x9ed000"]
class F1_V1 constantValue;
F1_V2["V2 constant\n0x0:4\n0x0"]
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
| O1 | B1 | ram:0x9ec000 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x9ec001 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x9ed000:8 | — | 0x9ed000 |  | yes |
| V2 | constant | 0x0:4 | — | 0x0 |  | yes |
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
| guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0 | 0 | O1 | V1 | 0x9ed000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function guarded_affine_array_payload_reader

Entry: ram:0x9ed000; local graph revision: 3; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int read_guarded_payload(Element *base, unsigned int index) {
    if (base[index].tag != 1) return 0;
    return base[index].payload;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9ed000 | 0 | PTRADD | u_9ed100:8 | RCX, register:0x10:4, 0x20:8 |
| ram:0x9ed000 | 1 | INT_ADD | u_9ed108:8 | u_9ed100:8, 0x8:8 |
| ram:0x9ed000 | 2 | LOAD | u_9ed110:4 | 0x1:8, u_9ed108:8 |
| ram:0x9ed000 | 3 | INT_EQUAL | u_9ed118:1 | u_9ed110:4, 0x1:4 |
| ram:0x9ed000 | 4 | CBRANCH | — | 0x9ed002:8, u_9ed118:1 |
| ram:0x9ed001 | 0 | RETURN | — | 0x0:4 |
| ram:0x9ed002 | 0 | INT_ADD | u_9ed120:8 | u_9ed100:8, 0xc:8 |
| ram:0x9ed002 | 1 | LOAD | u_9ed128:4 | 0x1:8, u_9ed120:8 |
| ram:0x9ed002 | 2 | RETURN | — | u_9ed128:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x9ed000 … ram:0x9ed000\nops=5"]
F2_B2["B2\nram:0x9ed001 … ram:0x9ed001\nops=1"]
F2_B3["B3\nram:0x9ed002 … ram:0x9ed002\nops=3"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 taken / in-slot 0| F2_B3
F2_B1 -->|e3 fallthrough / in-slot 0| F2_B2
class F2_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v3[u_9ed110:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v3[u_9ed110:4] != 0x1:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F2_V7["V7 local entry\nRCX"]
class F2_V7 entryPoint;
F2_V8["V8 local entry\nregister:0x10:4"]
class F2_V8 entryPoint;
F2_V9["V9 constant\n0x20:8\n0x20"]
class F2_V9 constantValue;
F2_V10["V10 constant\n0x8:8\n0x8"]
class F2_V10 constantValue;
F2_V11["V11 constant\n0x1:8\n0x1"]
class F2_V11 constantValue;
F2_V12["V12 constant\n0x1:4\n0x1"]
class F2_V12 constantValue;
F2_V13["V13 constant\n0x9ed002:8\n0x9ed002"]
class F2_V13 constantValue;
F2_V14["V14 constant\n0x0:4\n0x0"]
class F2_V14 constantValue;
F2_V15["V15 constant\n0xc:8\n0xc"]
class F2_V15 constantValue;
F2_O1["O1 PTRADD\nB1"]
F2_O2["O2 INT_ADD\nB1"]
F2_O3["O3 LOAD\nB1"]
class F2_O3 loadStoreOperation;
F2_O4["O4 INT_EQUAL\nB1"]
F2_O5["O5 CBRANCH\nB1"]
F2_O6["O6 RETURN\nB2"]
F2_O7["O7 INT_ADD\nB3"]
F2_O8["O8 LOAD\nB3"]
class F2_O8 loadStoreOperation;
F2_O9["O9 RETURN\nB3"]
F2_V7 -->|input 0| F2_O1
F2_V8 -->|input 1| F2_O1
F2_V9 -->|input 2| F2_O1
F2_O1 -->|writes u_9ed100:8 / input 0| F2_O2
F2_V10 -->|input 1| F2_O2
F2_V11 -->|input 0| F2_O3
F2_O2 -->|writes u_9ed108:8 / input 1| F2_O3
F2_O3 -->|writes u_9ed110:4 / input 0| F2_O4
F2_V12 -->|input 1| F2_O4
F2_V13 -->|input 0| F2_O5
F2_O4 -->|writes u_9ed118:1 / input 1| F2_O5
F2_V14 -->|input 0| F2_O6
F2_O1 -->|writes u_9ed100:8 / input 0| F2_O7
F2_V15 -->|input 1| F2_O7
F2_V11 -->|input 0| F2_O8
F2_O7 -->|writes u_9ed120:8 / input 1| F2_O8
F2_O8 -->|writes u_9ed128:4 / input 0| F2_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x9ed000 + 0 | PTRADD | V7, V8, V9 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x9ed000 + 1 | INT_ADD | V1, V10 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x9ed000 + 2 | LOAD | V11, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x9ed000 + 3 | INT_EQUAL | V3, V12 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x9ed000 + 4 | CBRANCH | V13, V4 | — | true | exact under CFG |
| O6 | B2 | ram:0x9ed001 + 0 | RETURN | V14 | — | (true && value:v3[u_9ed110:4] != 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x9ed002 + 0 | INT_ADD | V1, V15 | V5 | (true && value:v3[u_9ed110:4] == 0x1:4) | exact under CFG |
| O8 | B3 | ram:0x9ed002 + 1 | LOAD | V11, V5 | V6 | (true && value:v3[u_9ed110:4] == 0x1:4) | exact under CFG |
| O9 | B3 | ram:0x9ed002 + 2 | RETURN | V6 | — | (true && value:v3[u_9ed110:4] == 0x1:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_9ed100:8 | O1 | — |  | yes |
| V2 | SSA output | u_9ed108:8 | O2 | — |  | yes |
| V3 | SSA output | u_9ed110:4 | O3 | — |  | yes |
| V4 | SSA output | u_9ed118:1 | O4 | — |  | yes |
| V5 | SSA output | u_9ed120:8 | O7 | — |  | yes |
| V6 | SSA output | u_9ed128:4 | O8 | — |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | local entry | register:0x10:4 | — | — |  | yes |
| V9 | constant | 0x20:8 | — | 0x20 |  | yes |
| V10 | constant | 0x8:8 | — | 0x8 |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0x1:4 | — | 0x1 |  | yes |
| V13 | constant | 0x9ed002:8 | — | 0x9ed002 |  | yes |
| V14 | constant | 0x0:4 | — | 0x0 |  | yes |
| V15 | constant | 0xc:8 | — | 0xc |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 PTRADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O1 PTRADD input[1] | V8 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O2 INT_ADD input[0] | V1 | u_9ed100:8 |
| RCX (register offset 0x8, 8 bytes) | O2 INT_ADD input[0] | V1 | u_9ed100:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O3 LOAD input[1] | V2 | u_9ed108:8 |
| RCX (register offset 0x8, 8 bytes) | O3 LOAD input[1] | V2 | u_9ed108:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O4 INT_EQUAL input[0] | V3 | u_9ed110:4 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_EQUAL input[0] | V3 | u_9ed110:4 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O5 CBRANCH input[1] | V4 | u_9ed118:1 |
| RCX (register offset 0x8, 8 bytes) | O5 CBRANCH input[1] | V4 | u_9ed118:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 INT_ADD input[0] | V1 | u_9ed100:8 |
| RCX (register offset 0x8, 8 bytes) | O7 INT_ADD input[0] | V1 | u_9ed100:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O8 LOAD input[1] | V5 | u_9ed120:8 |
| RCX (register offset 0x8, 8 bytes) | O8 LOAD input[1] | V5 | u_9ed120:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O9 RETURN input[0] | V6 | u_9ed128:4 |
| RCX (register offset 0x8, 8 bytes) | O9 RETURN input[0] | V6 | u_9ed128:4 |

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
| M1 | O3 | LOAD | V2 | V3 | 4 | none observed | no |
| M2 | O8 | LOAD | V5 | V6 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: guarded_affine_array_projection_caller / V13 local entry / register:0x10:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V13(("guarded_affine_array_projection_caller / V13 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F0_V13 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V13_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V13_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **35**; nodes: **30**; edges: **30**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["guarded_affine_array_payload_reader / V1 SSA output<br/>u_9ed100:8<br/>def O1"])
F2_V2(["guarded_affine_array_payload_reader / V2 SSA output<br/>u_9ed108:8<br/>def O2"])
F2_V3(["guarded_affine_array_payload_reader / V3 SSA output<br/>u_9ed110:4<br/>def O3"])
F2_V4(["guarded_affine_array_payload_reader / V4 SSA output<br/>u_9ed118:1<br/>def O4"])
F2_V5(["guarded_affine_array_payload_reader / V5 SSA output<br/>u_9ed120:8<br/>def O7"])
F2_V6(["guarded_affine_array_payload_reader / V6 SSA output<br/>u_9ed128:4<br/>def O8"])
F2_V7(["guarded_affine_array_payload_reader / V7 local entry<br/>RCX"])
class F2_V7 entryPoint;
F2_V8(["guarded_affine_array_payload_reader / V8 local entry<br/>register:0x10:4"])
class F2_V8 entryPoint;
F2_O1["guarded_affine_array_payload_reader / O1 PTRADD<br/>ram:0x9ed000<br/>writes u_9ed100:8<br/>inputs RCX, register:0x10:4, 0x20:8"]
F2_O2["guarded_affine_array_payload_reader / O2 INT_ADD<br/>ram:0x9ed000<br/>writes u_9ed108:8<br/>inputs u_9ed100:8, 0x8:8"]
F2_O3["guarded_affine_array_payload_reader / O3 LOAD<br/>ram:0x9ed000<br/>writes u_9ed110:4<br/>inputs 0x1:8, u_9ed108:8"]
class F2_O3 loadStoreOperation;
F2_O4["guarded_affine_array_payload_reader / O4 INT_EQUAL<br/>ram:0x9ed000<br/>writes u_9ed118:1<br/>inputs u_9ed110:4, 0x1:4"]
F2_O5["guarded_affine_array_payload_reader / O5 CBRANCH<br/>ram:0x9ed000<br/>inputs 0x9ed002:8, u_9ed118:1"]
F2_O7["guarded_affine_array_payload_reader / O7 INT_ADD<br/>ram:0x9ed002<br/>writes u_9ed120:8<br/>inputs u_9ed100:8, 0xc:8"]
F2_O8["guarded_affine_array_payload_reader / O8 LOAD<br/>ram:0x9ed002<br/>writes u_9ed128:4<br/>inputs 0x1:8, u_9ed120:8"]
class F2_O8 loadStoreOperation;
F2_O9["guarded_affine_array_payload_reader / O9 RETURN<br/>ram:0x9ed002<br/>inputs u_9ed128:4"]
F1_O1["guarded_affine_array_payload_relay / O1 CALL<br/>ram:0x9ec000<br/>inputs 0x9ed000:8"]
F0_V4(["guarded_affine_array_projection_caller / V4 SSA output<br/>u_9eb108:8<br/>def O3"])
F0_V5(["guarded_affine_array_projection_caller / V5 SSA output<br/>u_9eb110:8<br/>def O4"])
F0_V6(["guarded_affine_array_projection_caller / V6 SSA output<br/>u_9eb118:4<br/>def O5"])
F0_V7(["guarded_affine_array_projection_caller / V7 SSA output<br/>u_9eb120:1<br/>def O6"])
F0_V8(["guarded_affine_array_projection_caller / V8 SSA output<br/>u_9eb128:8<br/>def O9"])
F0_V13(("guarded_affine_array_projection_caller / V13 local entry<br/>register:0x10:4<br/>[TRAVERSAL ORIGIN]"))
class F0_V13 entryPointOrigin;
F0_O3["guarded_affine_array_projection_caller / O3 PTRADD<br/>ram:0x9eb002<br/>writes u_9eb108:8<br/>inputs RCX, register:0x10:4, 0x20:8"]
F0_O4["guarded_affine_array_projection_caller / O4 INT_ADD<br/>ram:0x9eb002<br/>writes u_9eb110:8<br/>inputs u_9eb108:8, 0x8:8"]
F0_O5["guarded_affine_array_projection_caller / O5 LOAD<br/>ram:0x9eb002<br/>writes u_9eb118:4<br/>inputs 0x1:8, u_9eb110:8"]
class F0_O5 loadStoreOperation;
F0_O6["guarded_affine_array_projection_caller / O6 INT_EQUAL<br/>ram:0x9eb002<br/>writes u_9eb120:1<br/>inputs u_9eb118:4, 0x1:4"]
F0_O7["guarded_affine_array_projection_caller / O7 CBRANCH<br/>ram:0x9eb002<br/>inputs 0x9eb005:8, u_9eb120:1"]
F0_O9["guarded_affine_array_projection_caller / O9 INT_ADD<br/>ram:0x9eb005<br/>writes u_9eb128:8<br/>inputs u_9eb108:8, 0xc:8"]
F0_O10["guarded_affine_array_projection_caller / O10 STORE<br/>ram:0x9eb006<br/>inputs 0x1:8, u_9eb128:8, register:0x48:4"]
class F0_O10 loadStoreOperation;
F2_V1 -->|value / def-use / must / value:v6&#91;u_9eb118:4&#93; == 0x1:4 / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399751:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_O2
F2_V1 -->|value / def-use / must / value:v6&#91;u_9eb118:4&#93; == 0x1:4 / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399751:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_O7
F2_V2 -->|address / must / value:v6&#91;u_9eb118:4&#93; == 0x1:4 / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399751:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_O3
F2_V3 -->|value / def-use / must / value:v6&#91;u_9eb118:4&#93; == 0x1:4 / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399751:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_O4
F2_V4 -->|control / must / value:v6&#91;u_9eb118:4&#93; == 0x1:4 / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399751:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_O5
F2_V5 -->|address / must / value:v6&#91;u_9eb118:4&#93; == 0x1:4 / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399751:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_O8
F2_V6 -->|value / def-use / must / value:v6&#91;u_9eb118:4&#93; == 0x1:4 / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399751:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_O9
F2_V7 -->|value / def-use / must / value:v6&#91;u_9eb118:4&#93; == 0x1:4 / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399751:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_O1
F2_V8 -->|value / def-use / must / value:v6&#91;u_9eb118:4&#93; == 0x1:4 / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399751:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_O1
F2_O1 -->|value / def-use / must / value:v6&#91;u_9eb118:4&#93; == 0x1:4 / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399751:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_V1
F2_O2 -->|value / def-use / must / value:v6&#91;u_9eb118:4&#93; == 0x1:4 / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399751:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_V2
F2_O3 -->|value / def-use / must / value:v6&#91;u_9eb118:4&#93; == 0x1:4 / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399751:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_V3
F2_O4 -->|value / def-use / must / value:v6&#91;u_9eb118:4&#93; == 0x1:4 / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399751:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_V4
F2_O7 -->|value / def-use / must / value:v6&#91;u_9eb118:4&#93; == 0x1:4 / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399751:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_V5
F2_O8 -->|value / def-use / must / value:v6&#91;u_9eb118:4&#93; == 0x1:4 / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399751:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_V6
F1_O1 -.->|call input / may / value:v6&#91;u_9eb118:4&#93; == 0x1:4 / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399751:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_V7
F1_O1 -.->|call input / may / value:v6&#91;u_9eb118:4&#93; == 0x1:4 / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399751:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_V8
F0_V4 -->|value / def-use / must| F0_O4
F0_V4 -->|value / def-use / must| F0_O9
F0_V5 -->|address / must| F0_O5
F0_V6 -->|value / def-use / must| F0_O6
F0_V7 -->|control / must| F0_O7
F0_V8 -->|address / must| F0_O10
F0_V13 -.->|call input / may / value:v6&#91;u_9eb118:4&#93; == 0x1:4 / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399751:0| F1_O1
F0_V13 -->|value / def-use / must| F0_O3
F0_O3 -->|value / def-use / must| F0_V4
F0_O4 -->|value / def-use / must| F0_V5
F0_O5 -->|value / def-use / must| F0_V6
F0_O6 -->|value / def-use / must| F0_V7
F0_O9 -->|value / def-use / must| F0_V8
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: guarded_affine_array_projection_caller / V3 SSA output / u_9eb100:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **4**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("guarded_affine_array_projection_caller / V3 SSA output<br/>u_9eb100:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V12(["guarded_affine_array_projection_caller / V12 local entry<br/>register:0x40:4"])
class F0_V12 entryPoint;
F0_O2["guarded_affine_array_projection_caller / O2 COPY<br/>ram:0x9eb001<br/>writes u_9eb100:4<br/>inputs register:0x40:4"]
F0_O2 -->|value / def-use / must| F0_V12
F0_V3 -->|value / def-use / must| F0_O2
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **25**; nodes: **20**; edges: **20**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["guarded_affine_array_payload_reader / V1 SSA output<br/>u_9ed100:8<br/>def O1"])
F2_V2(["guarded_affine_array_payload_reader / V2 SSA output<br/>u_9ed108:8<br/>def O2"])
F2_V3(["guarded_affine_array_payload_reader / V3 SSA output<br/>u_9ed110:4<br/>def O3"])
F2_V4(["guarded_affine_array_payload_reader / V4 SSA output<br/>u_9ed118:1<br/>def O4"])
F2_V5(["guarded_affine_array_payload_reader / V5 SSA output<br/>u_9ed120:8<br/>def O7"])
F2_V6(["guarded_affine_array_payload_reader / V6 SSA output<br/>u_9ed128:4<br/>def O8"])
F2_V7(["guarded_affine_array_payload_reader / V7 local entry<br/>RCX"])
class F2_V7 entryPoint;
F2_V8(["guarded_affine_array_payload_reader / V8 local entry<br/>register:0x10:4"])
class F2_V8 entryPoint;
F2_O1["guarded_affine_array_payload_reader / O1 PTRADD<br/>ram:0x9ed000<br/>writes u_9ed100:8<br/>inputs RCX, register:0x10:4, 0x20:8"]
F2_O2["guarded_affine_array_payload_reader / O2 INT_ADD<br/>ram:0x9ed000<br/>writes u_9ed108:8<br/>inputs u_9ed100:8, 0x8:8"]
F2_O3["guarded_affine_array_payload_reader / O3 LOAD<br/>ram:0x9ed000<br/>writes u_9ed110:4<br/>inputs 0x1:8, u_9ed108:8"]
class F2_O3 loadStoreOperation;
F2_O4["guarded_affine_array_payload_reader / O4 INT_EQUAL<br/>ram:0x9ed000<br/>writes u_9ed118:1<br/>inputs u_9ed110:4, 0x1:4"]
F2_O5["guarded_affine_array_payload_reader / O5 CBRANCH<br/>ram:0x9ed000<br/>inputs 0x9ed002:8, u_9ed118:1"]
F2_O7["guarded_affine_array_payload_reader / O7 INT_ADD<br/>ram:0x9ed002<br/>writes u_9ed120:8<br/>inputs u_9ed100:8, 0xc:8"]
F2_O8["guarded_affine_array_payload_reader / O8 LOAD<br/>ram:0x9ed002<br/>writes u_9ed128:4<br/>inputs 0x1:8, u_9ed120:8"]
class F2_O8 loadStoreOperation;
F2_O9["guarded_affine_array_payload_reader / O9 RETURN<br/>ram:0x9ed002<br/>inputs u_9ed128:4"]
F1_O1["guarded_affine_array_payload_relay / O1 CALL<br/>ram:0x9ec000<br/>inputs 0x9ed000:8"]
F0_V3(("guarded_affine_array_projection_caller / V3 SSA output<br/>u_9eb100:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V10(["guarded_affine_array_projection_caller / V10 SSA output<br/>register:0x10:4<br/>def O13"])
F0_O13["guarded_affine_array_projection_caller / O13 COPY<br/>ram:0x9eb009<br/>writes register:0x10:4<br/>inputs u_9eb100:4"]
F2_V1 -->|value / def-use / must / &#40;true &amp;&amp; value:v6&#91;u_9eb118:4&#93; == 0x1:4&#41; / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399754:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_O2
F2_V1 -->|value / def-use / must / &#40;true &amp;&amp; value:v6&#91;u_9eb118:4&#93; == 0x1:4&#41; / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399754:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_O7
F2_V2 -->|address / must / &#40;true &amp;&amp; value:v6&#91;u_9eb118:4&#93; == 0x1:4&#41; / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399754:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_O3
F2_V3 -->|value / def-use / must / &#40;true &amp;&amp; value:v6&#91;u_9eb118:4&#93; == 0x1:4&#41; / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399754:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_O4
F2_V4 -->|control / must / &#40;true &amp;&amp; value:v6&#91;u_9eb118:4&#93; == 0x1:4&#41; / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399754:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_O5
F2_V5 -->|address / must / &#40;true &amp;&amp; value:v6&#91;u_9eb118:4&#93; == 0x1:4&#41; / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399754:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_O8
F2_V6 -->|value / def-use / must / &#40;true &amp;&amp; value:v6&#91;u_9eb118:4&#93; == 0x1:4&#41; / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399754:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_O9
F2_V7 -->|value / def-use / must / &#40;true &amp;&amp; value:v6&#91;u_9eb118:4&#93; == 0x1:4&#41; / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399754:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_O1
F2_V8 -->|value / def-use / must / &#40;true &amp;&amp; value:v6&#91;u_9eb118:4&#93; == 0x1:4&#41; / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399754:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_O1
F2_O1 -->|value / def-use / must / &#40;true &amp;&amp; value:v6&#91;u_9eb118:4&#93; == 0x1:4&#41; / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399754:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_V1
F2_O2 -->|value / def-use / must / &#40;true &amp;&amp; value:v6&#91;u_9eb118:4&#93; == 0x1:4&#41; / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399754:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_V2
F2_O3 -->|value / def-use / must / &#40;true &amp;&amp; value:v6&#91;u_9eb118:4&#93; == 0x1:4&#41; / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399754:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_V3
F2_O4 -->|value / def-use / must / &#40;true &amp;&amp; value:v6&#91;u_9eb118:4&#93; == 0x1:4&#41; / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399754:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_V4
F2_O7 -->|value / def-use / must / &#40;true &amp;&amp; value:v6&#91;u_9eb118:4&#93; == 0x1:4&#41; / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399754:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_V5
F2_O8 -->|value / def-use / must / &#40;true &amp;&amp; value:v6&#91;u_9eb118:4&#93; == 0x1:4&#41; / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399754:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_V6
F1_O1 -.->|call input / may / &#40;true &amp;&amp; value:v6&#91;u_9eb118:4&#93; == 0x1:4&#41; / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399754:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_V7
F1_O1 -.->|call input / may / &#40;true &amp;&amp; value:v6&#91;u_9eb118:4&#93; == 0x1:4&#41; / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399754:0 -&gt; guarded_affine_array_payload_relay@ram:10403840/g:2/call:10403840:0| F2_V8
F0_V3 -->|value / def-use / must| F0_O13
F0_V10 -.->|call input / may / &#40;true &amp;&amp; value:v6&#91;u_9eb118:4&#93; == 0x1:4&#41; / call chain guarded_affine_array_projection_caller@ram:10399744/g:1/call:10399754:0| F1_O1
F0_O13 -->|value / def-use / must| F0_V10
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

