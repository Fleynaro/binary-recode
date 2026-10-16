# Global DFG Integration Report: HiddenSretAndExplicitReceiverKeepAbiPortsSeparate

The Win64 hidden structure-result pointer travels through RCX while the explicit Owner receiver travels through RDX. The callee writes Result.payload through the hidden destination, reads Owner.field_0x20 through the receiver, and mirrors the ABI destination in RAX. The source-level result remains a value object; the raw RAX pointer is only the platform return convention.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["hidden_sret_receiver_caller<br/>ram:0xa46000"])
CALL_F1(["hidden_sret_receiver_callee<br/>ram:0xa46100"])
CALL_F0 -->|O5 at ram:0xa46004 / direct| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-0f5785f81f6b3fa7b96e58e32f5964f23eb5016252c48ade4dfe62682a4736d1` (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| hidden_sret_receiver_caller | class-recovery-microsoft-x64-sret-frame | yes | none |
| hidden_sret_receiver_callee | class-recovery-microsoft-x64-sret-frame | yes | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| hidden_sret_receiver_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| hidden_sret_receiver_callee | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| hidden_sret_receiver_caller | ram:0xa46000 | 2 | 10 | 17 | 1 | 1 | yes |
| hidden_sret_receiver_callee | ram:0xa46100 | 1 | 6 | 11 | 0 | 2 | yes |

## Query observations

- Backward and forward traversal from callee RCX and RDX must follow separate ABI bindings and reach the matching STORE or LOAD.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| hidden_sret_receiver_caller@ram:10772480/g:2/call:10772484:0 | hidden_sret_receiver_callee | `RCX` | No direct callee LOAD supplied | hidden_sret_receiver_caller SSA output V5 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| hidden_sret_receiver_caller@ram:10772480/g:2/call:10772484:0 | hidden_sret_receiver_callee | `RDX` | No direct callee LOAD supplied | hidden_sret_receiver_caller SSA output V4 (`RDX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function hidden_sret_receiver_caller

Entry: ram:0xa46000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
typedef struct Result {
    unsigned int reserved_00;
    unsigned int reserved_04;
    unsigned int payload;
} Result;

typedef struct Owner {
    unsigned char reserved[0x20];
    unsigned int field_0x20;
} Owner;

Result build_for_owner(Owner *owner);
unsigned long long exercise(Owner *owner) {
    Result result = build_for_owner(owner);
    return result.payload;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa46000 | 0 | INT_SUB | RSP | RSP, 0x38:8 |
| ram:0xa46001 | 0 | INT_ADD | u_a46100:8 | RSP, 0x20:8 |
| ram:0xa46002 | 0 | COPY | RDX | RCX |
| ram:0xa46003 | 0 | COPY | RCX | u_a46100:8 |
| ram:0xa46004 | 0 | CALL | — | 0xa46100:8 |
| ram:0xa46005 | 0 | INT_ADD | u_a46108:8 | RSP, 0x28:8 |
| ram:0xa46006 | 0 | LOAD | u_a46110:4 | 0x1:8, u_a46108:8 |
| ram:0xa46007 | 0 | INT_ZEXT | RAX | u_a46110:4 |
| ram:0xa46008 | 0 | INT_ADD | RSP | RSP, 0x38:8 |
| ram:0xa46009 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa46000 … ram:0xa46004\nops=5"]
F0_B2["B2\nram:0xa46005 … ram:0xa46009\nops=5"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unconditional / in-slot 0| F0_B2
class F0_ENTRY entryPoint;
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
F0_V1["V1 call effect\nRSP"]
F0_V4["V4 SSA output\nRDX"]
F0_V5["V5 SSA output\nRCX"]
F0_V8["V8 SSA output\nRAX"]
F0_V9["V9 SSA output\nRSP"]
F0_V10["V10 local entry\nRSP"]
class F0_V10 entryPoint;
F0_V11["V11 constant\n0x38:8\n0x38"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x20:8\n0x20"]
class F0_V12 constantValue;
F0_V13["V13 local entry\nRCX"]
class F0_V13 entryPoint;
F0_V14["V14 constant\n0xa46100:8\n0xa46100"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x28:8\n0x28"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x1:8\n0x1"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0x0:8\n0x0"]
class F0_V17 constantValue;
F0_O1["O1 INT_SUB\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 COPY\nB1"]
F0_O4["O4 COPY\nB1"]
F0_O5["O5 CALL\nB1"]
F0_O6["O6 INT_ADD\nB2"]
F0_O7["O7 LOAD\nB2"]
class F0_O7 loadStoreOperation;
F0_O8["O8 INT_ZEXT\nB2"]
F0_O9["O9 INT_ADD\nB2"]
F0_O10["O10 RETURN\nB2"]
F0_V10 -->|input 0| F0_O1
F0_V11 -->|input 1| F0_O1
F0_O1 -->|writes RSP / input 0| F0_O2
F0_V12 -->|input 1| F0_O2
F0_V13 -->|input 0| F0_O3
F0_O3 -->|writes RDX| F0_V4
F0_O2 -->|writes u_a46100:8 / input 0| F0_O4
F0_O4 -->|writes RCX| F0_V5
F0_V14 -->|input 0| F0_O5
F0_V1 -->|input 0| F0_O6
F0_V15 -->|input 1| F0_O6
F0_V16 -->|input 0| F0_O7
F0_O6 -->|writes u_a46108:8 / input 1| F0_O7
F0_O7 -->|writes u_a46110:4 / input 0| F0_O8
F0_O8 -->|writes RAX| F0_V8
F0_V1 -->|input 0| F0_O9
F0_V11 -->|input 1| F0_O9
F0_O9 -->|writes RSP| F0_V9
F0_V17 -->|input 0| F0_O10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa46000 + 0 | INT_SUB | V10, V11 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xa46001 + 0 | INT_ADD | V2, V12 | V3 | true | exact under CFG |
| O3 | B1 | ram:0xa46002 + 0 | COPY | V13 | V4 | true | exact under CFG |
| O4 | B1 | ram:0xa46003 + 0 | COPY | V3 | V5 | true | exact under CFG |
| O5 | B1 | ram:0xa46004 + 0 | CALL | V14 | — | true | exact under CFG |
| O6 | B2 | ram:0xa46005 + 0 | INT_ADD | V1, V15 | V6 | true | exact under CFG |
| O7 | B2 | ram:0xa46006 + 0 | LOAD | V16, V6 | V7 | true | exact under CFG |
| O8 | B2 | ram:0xa46007 + 0 | INT_ZEXT | V7 | V8 | true | exact under CFG |
| O9 | B2 | ram:0xa46008 + 0 | INT_ADD | V1, V11 | V9 | true | exact under CFG |
| O10 | B2 | ram:0xa46009 + 0 | RETURN | V17 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSP | O5 | — |  | yes |
| V2 | SSA output | RSP | O1 | — |  | yes |
| V3 | SSA output | u_a46100:8 | O2 | — |  | yes |
| V4 | SSA output | RDX | O3 | — |  | yes |
| V5 | SSA output | RCX | O4 | — |  | yes |
| V6 | SSA output | u_a46108:8 | O6 | — |  | yes |
| V7 | SSA output | u_a46110:4 | O7 | — |  | yes |
| V8 | SSA output | RAX | O8 | — |  | yes |
| V9 | SSA output | RSP | O9 | — |  | yes |
| V10 | local entry | RSP | — | — |  | yes |
| V11 | constant | 0x38:8 | — | 0x38 |  | yes |
| V12 | constant | 0x20:8 | — | 0x20 |  | yes |
| V13 | local entry | RCX | — | — |  | yes |
| V14 | constant | 0xa46100:8 | — | 0xa46100 |  | yes |
| V15 | constant | 0x28:8 | — | 0x28 |  | yes |
| V16 | constant | 0x1:8 | — | 0x1 |  | yes |
| V17 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V10 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V2 | RSP (register offset 0x20, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V13 | RCX (register offset 0x8, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O4 COPY input[0] | V3 | u_a46100:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| hidden_sret_receiver_caller@ram:10772480/g:2/call:10772484:0 | 0 | O5 | V14 | 0xa46100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O7 | LOAD | V6 | V7 | 4 | none observed | yes |

## Function hidden_sret_receiver_callee

Entry: ram:0xa46100; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
typedef struct Result {
    unsigned int reserved_00;
    unsigned int reserved_04;
    unsigned int payload;
} Result;

typedef struct Owner {
    unsigned char reserved[0x20];
    unsigned int field_0x20;
} Owner;

Result build_for_owner(Owner *owner) {
    Result result;
    result.payload = 0x2a;
    (void)owner->field_0x20;
    return result;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa46100 | 0 | INT_ADD | u_a46200:8 | RCX, 0x8:8 |
| ram:0xa46101 | 0 | STORE | — | 0x1:8, u_a46200:8, 0x2a:4 |
| ram:0xa46102 | 0 | INT_ADD | u_a46208:8 | RDX, 0x20:8 |
| ram:0xa46103 | 0 | LOAD | u_a46210:4 | 0x1:8, u_a46208:8 |
| ram:0xa46104 | 0 | COPY | RAX | RCX |
| ram:0xa46105 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xa46100 … ram:0xa46105\nops=6"]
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
F1_V3["V3 SSA output\nu_a46210:4"]
F1_V4["V4 SSA output\nRAX"]
F1_V5["V5 local entry\nRCX"]
class F1_V5 entryPoint;
F1_V6["V6 constant\n0x8:8\n0x8"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x1:8\n0x1"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x2a:4\n0x2a"]
class F1_V8 constantValue;
F1_V9["V9 local entry\nRDX"]
class F1_V9 entryPoint;
F1_V10["V10 constant\n0x20:8\n0x20"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0x0:8\n0x0"]
class F1_V11 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 STORE\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 INT_ADD\nB1"]
F1_O4["O4 LOAD\nB1"]
class F1_O4 loadStoreOperation;
F1_O5["O5 COPY\nB1"]
F1_O6["O6 RETURN\nB1"]
F1_V5 -->|input 0| F1_O1
F1_V6 -->|input 1| F1_O1
F1_V7 -->|input 0| F1_O2
F1_O1 -->|writes u_a46200:8 / input 1| F1_O2
F1_V8 -->|input 2| F1_O2
F1_V9 -->|input 0| F1_O3
F1_V10 -->|input 1| F1_O3
F1_V7 -->|input 0| F1_O4
F1_O3 -->|writes u_a46208:8 / input 1| F1_O4
F1_O4 -->|writes u_a46210:4| F1_V3
F1_V5 -->|input 0| F1_O5
F1_O5 -->|writes RAX| F1_V4
F1_V11 -->|input 0| F1_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa46100 + 0 | INT_ADD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa46101 + 0 | STORE | V7, V1, V8 | — | true | exact under CFG |
| O3 | B1 | ram:0xa46102 + 0 | INT_ADD | V9, V10 | V2 | true | exact under CFG |
| O4 | B1 | ram:0xa46103 + 0 | LOAD | V7, V2 | V3 | true | exact under CFG |
| O5 | B1 | ram:0xa46104 + 0 | COPY | V5 | V4 | true | exact under CFG |
| O6 | B1 | ram:0xa46105 + 0 | RETURN | V11 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a46200:8 | O1 | — |  | yes |
| V2 | SSA output | u_a46208:8 | O3 | — |  | yes |
| V3 | SSA output | u_a46210:4 | O4 | — |  | yes |
| V4 | SSA output | RAX | O5 | — |  | yes |
| V5 | local entry | RCX | — | — |  | yes |
| V6 | constant | 0x8:8 | — | 0x8 |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
| V8 | constant | 0x2a:4 | — | 0x2a |  | yes |
| V9 | local entry | RDX | — | — |  | yes |
| V10 | constant | 0x20:8 | — | 0x20 |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_a46200:8 |
| RDX (register offset 0x10, 8 bytes) | O3 INT_ADD input[0] | V9 | RDX (register offset 0x10, 8 bytes) |
| RDX (register offset 0x10, 8 bytes) | O4 LOAD input[1] | V2 | u_a46208:8 |
| RCX (register offset 0x8, 8 bytes) | O5 COPY input[0] | V5 | RCX (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V8 | 4 | none observed | no |
| M2 | O4 | LOAD | V2 | V3 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: hidden_sret_receiver_callee / V5 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **12**; nodes: **10**; edges: **9**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V5(("hidden_sret_receiver_callee / V5 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V5 entryPointOrigin;
F0_V2(["hidden_sret_receiver_caller / V2 SSA output<br/>RSP<br/>def O1"])
F0_V3(["hidden_sret_receiver_caller / V3 SSA output<br/>u_a46100:8<br/>def O2"])
F0_V5(["hidden_sret_receiver_caller / V5 SSA output<br/>RCX<br/>def O4"])
F0_V10(["hidden_sret_receiver_caller / V10 local entry<br/>RSP"])
class F0_V10 entryPoint;
F0_V11(["hidden_sret_receiver_caller / V11 constant<br/>0x38:8<br/>0x38"])
class F0_V11 constantValue;
F0_V12(["hidden_sret_receiver_caller / V12 constant<br/>0x20:8<br/>0x20"])
class F0_V12 constantValue;
F0_O1["hidden_sret_receiver_caller / O1 INT_SUB<br/>ram:0xa46000<br/>writes RSP<br/>inputs RSP, 0x38:8"]
F0_O2["hidden_sret_receiver_caller / O2 INT_ADD<br/>ram:0xa46001<br/>writes u_a46100:8<br/>inputs RSP, 0x20:8"]
F0_O4["hidden_sret_receiver_caller / O4 COPY<br/>ram:0xa46003<br/>writes RCX<br/>inputs u_a46100:8"]
F0_O2 -->|value / def-use / must| F0_V2
F0_O4 -->|value / def-use / must| F0_V3
F1_V5 -.->|call input / may| F0_V5
F0_O1 -->|value / def-use / must| F0_V10
F0_O1 -->|value / def-use / must| F0_V11
F0_O2 -->|value / def-use / must| F0_V12
F0_V2 -->|value / def-use / must| F0_O1
F0_V3 -->|value / def-use / must| F0_O2
F0_V5 -->|value / def-use / must| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V5_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: hidden_sret_receiver_caller / V10 local entry<br/>RSP<br/>guard: unknown<br/>certainty: unknown"}}
F0_V10 -.->|incomplete frontier| F1_V5_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V5_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **9**; nodes: **8**; edges: **7**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["hidden_sret_receiver_callee / V1 SSA output<br/>u_a46200:8<br/>def O1"])
F1_V3(["hidden_sret_receiver_callee / V3 SSA output<br/>u_a46210:4<br/>def O4"])
F1_V4(["hidden_sret_receiver_callee / V4 SSA output<br/>RAX<br/>def O5"])
F1_V5(("hidden_sret_receiver_callee / V5 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V5 entryPointOrigin;
F1_O1["hidden_sret_receiver_callee / O1 INT_ADD<br/>ram:0xa46100<br/>writes u_a46200:8<br/>inputs RCX, 0x8:8"]
F1_O2["hidden_sret_receiver_callee / O2 STORE<br/>ram:0xa46101<br/>inputs 0x1:8, u_a46200:8, 0x2a:4"]
class F1_O2 loadStoreOperation;
F1_O4["hidden_sret_receiver_callee / O4 LOAD<br/>ram:0xa46103<br/>writes u_a46210:4<br/>inputs 0x1:8, u_a46208:8"]
class F1_O4 loadStoreOperation;
F1_O5["hidden_sret_receiver_callee / O5 COPY<br/>ram:0xa46104<br/>writes RAX<br/>inputs RCX"]
F1_V1 -->|address / must| F1_O2
F1_V5 -->|value / def-use / must| F1_O1
F1_V5 -->|value / def-use / must| F1_O5
F1_O1 -->|value / def-use / must| F1_V1
F1_O2 -.->|memory contents / may| F1_O4
F1_O4 -->|value / def-use / must| F1_V3
F1_O5 -->|value / def-use / must| F1_V4
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: hidden_sret_receiver_callee / V9 local entry / RDX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **6**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V9(("hidden_sret_receiver_callee / V9 local entry<br/>RDX<br/>[TRAVERSAL ORIGIN]"))
class F1_V9 entryPointOrigin;
F0_V4(["hidden_sret_receiver_caller / V4 SSA output<br/>RDX<br/>def O3"])
F0_V13(["hidden_sret_receiver_caller / V13 local entry<br/>RCX"])
class F0_V13 entryPoint;
F0_O3["hidden_sret_receiver_caller / O3 COPY<br/>ram:0xa46002<br/>writes RDX<br/>inputs RCX"]
F1_V9 -.->|call input / may| F0_V4
F0_O3 -->|value / def-use / must| F0_V13
F0_V4 -->|value / def-use / must| F0_O3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V9_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: hidden_sret_receiver_caller / V13 local entry<br/>RCX<br/>guard: unknown<br/>certainty: unknown"}}
F0_V13 -.->|incomplete frontier| F1_V9_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V9_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V2(["hidden_sret_receiver_callee / V2 SSA output<br/>u_a46208:8<br/>def O3"])
F1_V3(["hidden_sret_receiver_callee / V3 SSA output<br/>u_a46210:4<br/>def O4"])
F1_V9(("hidden_sret_receiver_callee / V9 local entry<br/>RDX<br/>[TRAVERSAL ORIGIN]"))
class F1_V9 entryPointOrigin;
F1_O3["hidden_sret_receiver_callee / O3 INT_ADD<br/>ram:0xa46102<br/>writes u_a46208:8<br/>inputs RDX, 0x20:8"]
F1_O4["hidden_sret_receiver_callee / O4 LOAD<br/>ram:0xa46103<br/>writes u_a46210:4<br/>inputs 0x1:8, u_a46208:8"]
class F1_O4 loadStoreOperation;
F1_V2 -->|address / must| F1_O4
F1_V9 -->|value / def-use / must| F1_O3
F1_O3 -->|value / def-use / must| F1_V2
F1_O4 -->|value / def-use / must| F1_V3
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

