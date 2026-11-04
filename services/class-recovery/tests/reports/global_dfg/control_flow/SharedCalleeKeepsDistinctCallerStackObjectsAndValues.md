# Global DFG Integration Report: SharedCalleeKeepsDistinctCallerStackObjectsAndValues

Two caller functions pass distinct stack-local objects and distinct values to the same helper. The helper writes its second argument through RCX+8. This fixture checks that interprocedural memory resolution retains each callsite's own stack activation and scalar argument instead of cross-merging equal offsets.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["stack_object_owner_A<br/>ram:0xa21a00"])
CALL_F1(["stack_object_owner_B<br/>ram:0xa21b00"])
CALL_F2(["shared_stack_object_writer<br/>ram:0xa21c00"])
CALL_F0 -->|O5 at ram:0xa21a04 / direct| CALL_F2
CALL_F0 -->|O10 at ram:0xa21a09 / direct| CALL_F2
CALL_F1 -->|O5 at ram:0xa21b04 / direct| CALL_F2
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use an immutable analysis-owned view (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| stack_object_owner_A | class-recovery-stack-origin-fixture | yes | none |
| stack_object_owner_B | class-recovery-stack-origin-fixture | yes | none |
| shared_stack_object_writer | class-recovery-stack-origin-fixture | yes | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| stack_object_owner_A | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| stack_object_owner_B | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| shared_stack_object_writer | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| stack_object_owner_A | ram:0xa21a00 | 3 | 15 | 21 | 2 | 2 | yes |
| stack_object_owner_B | ram:0xa21b00 | 2 | 9 | 15 | 1 | 1 | yes |
| shared_stack_object_writer | ram:0xa21c00 | 1 | 3 | 6 | 0 | 1 | yes |

## Query observations

- Caller A's second call binds the same stack base and a new RDX value to a later memory epoch.
- Caller B's equal-offset stack base and distinct RDX argument bind to a separate caller route.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| stack_object_owner_A@ram:10623488/g:1/call:10623492:0 | shared_stack_object_writer | `RCX` | No direct callee LOAD supplied | stack_object_owner_A SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| stack_object_owner_A@ram:10623488/g:1/call:10623492:0 | shared_stack_object_writer | `RDX` | No direct callee LOAD supplied | stack_object_owner_A SSA output V5 (`RDX`): local SSA value | No exact caller STORE in query provenance | complete |
| stack_object_owner_A@ram:10623488/g:1/call:10623497:0 | shared_stack_object_writer | `RCX` | No direct callee LOAD supplied | stack_object_owner_A SSA output V8 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| stack_object_owner_A@ram:10623488/g:1/call:10623497:0 | shared_stack_object_writer | `RDX` | No direct callee LOAD supplied | stack_object_owner_A SSA output V9 (`RDX`): local SSA value | No exact caller STORE in query provenance | complete |
| stack_object_owner_B@ram:10623744/g:2/call:10623748:0 | shared_stack_object_writer | `RCX` | No direct callee LOAD supplied | stack_object_owner_B SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| stack_object_owner_B@ram:10623744/g:2/call:10623748:0 | shared_stack_object_writer | `RDX` | No direct callee LOAD supplied | stack_object_owner_B SSA output V5 (`RDX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function stack_object_owner_A

Entry: ram:0xa21a00; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void shared_stack_object_writer(unsigned char *, unsigned int);
unsigned int stack_object_owner_A(void) {
    unsigned char local_object[0x20];
    shared_stack_object_writer(local_object, 0xa1);
    unsigned int first = *(unsigned int *)(local_object + 8);
    shared_stack_object_writer(local_object, 0xc3);
    unsigned int second = *(unsigned int *)(local_object + 8);
    return first + second;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21a00 | 0 | INT_SUB | RSP | RSP, 0x38:8 |
| ram:0xa21a01 | 0 | INT_ADD | u_a21b00:8 | RSP, 0x18:8 |
| ram:0xa21a02 | 0 | COPY | RCX | u_a21b00:8 |
| ram:0xa21a03 | 0 | COPY | RDX | 0xa1:8 |
| ram:0xa21a04 | 0 | CALL | — | 0xa21c00:8, RCX, RDX |
| ram:0xa21a05 | 0 | INT_ADD | u_a21b08:8 | u_a21b00:8, 0x8:8 |
| ram:0xa21a06 | 0 | LOAD | u_a21b10:4 | 0x1:8, u_a21b08:8 |
| ram:0xa21a07 | 0 | COPY | RCX | u_a21b00:8 |
| ram:0xa21a08 | 0 | COPY | RDX | 0xc3:8 |
| ram:0xa21a09 | 0 | CALL | — | 0xa21c00:8, RCX, RDX |
| ram:0xa21a0a | 0 | INT_ADD | u_a21b08:8 | u_a21b00:8, 0x8:8 |
| ram:0xa21a0b | 0 | LOAD | u_a21b18:4 | 0x1:8, u_a21b08:8 |
| ram:0xa21a0c | 0 | INT_ADD | u_a21b20:4 | u_a21b10:4, u_a21b18:4 |
| ram:0xa21a0d | 0 | INT_ADD | RSP | RSP, 0x38:8 |
| ram:0xa21a0e | 0 | RETURN | — | u_a21b20:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa21a00 … ram:0xa21a04\nops=5"]
F0_B2["B2\nram:0xa21a05 … ram:0xa21a09\nops=5"]
F0_B3["B3\nram:0xa21a0a … ram:0xa21a0e\nops=5"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unconditional / in-slot 0| F0_B2
F0_B2 -->|e3 unconditional / in-slot 0| F0_B3
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
| e3 | B2 | 0 | B3 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nRSP"]
F0_V13["V13 SSA output\nRSP"]
F0_V14["V14 local entry\nRSP"]
class F0_V14 entryPoint;
F0_V15["V15 constant\n0x38:8\n0x38"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x18:8\n0x18"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0xa1:8\n0xa1"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0xa21c00:8\n0xa21c00"]
class F0_V18 constantValue;
F0_V19["V19 constant\n0x8:8\n0x8"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0x1:8\n0x1"]
class F0_V20 constantValue;
F0_V21["V21 constant\n0xc3:8\n0xc3"]
class F0_V21 constantValue;
F0_O1["O1 INT_SUB\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 COPY\nB1"]
F0_O4["O4 COPY\nB1"]
F0_O5["O5 CALL\nB1"]
F0_O6["O6 INT_ADD\nB2"]
F0_O7["O7 LOAD\nB2"]
class F0_O7 loadStoreOperation;
F0_O8["O8 COPY\nB2"]
F0_O9["O9 COPY\nB2"]
F0_O10["O10 CALL\nB2"]
F0_O11["O11 INT_ADD\nB3"]
F0_O12["O12 LOAD\nB3"]
class F0_O12 loadStoreOperation;
F0_O13["O13 INT_ADD\nB3"]
F0_O14["O14 INT_ADD\nB3"]
F0_O15["O15 RETURN\nB3"]
F0_V14 -->|input 0| F0_O1
F0_V15 -->|input 1| F0_O1
F0_O1 -->|writes RSP / input 0| F0_O2
F0_V16 -->|input 1| F0_O2
F0_O2 -->|writes u_a21b00:8 / input 0| F0_O3
F0_V17 -->|input 0| F0_O4
F0_V18 -->|input 0| F0_O5
F0_O3 -->|writes RCX / input 1| F0_O5
F0_O4 -->|writes RDX / input 2| F0_O5
F0_O2 -->|writes u_a21b00:8 / input 0| F0_O6
F0_V19 -->|input 1| F0_O6
F0_V20 -->|input 0| F0_O7
F0_O6 -->|writes u_a21b08:8 / input 1| F0_O7
F0_O2 -->|writes u_a21b00:8 / input 0| F0_O8
F0_V21 -->|input 0| F0_O9
F0_V18 -->|input 0| F0_O10
F0_O8 -->|writes RCX / input 1| F0_O10
F0_O9 -->|writes RDX / input 2| F0_O10
F0_O2 -->|writes u_a21b00:8 / input 0| F0_O11
F0_V19 -->|input 1| F0_O11
F0_V20 -->|input 0| F0_O12
F0_O11 -->|writes u_a21b08:8 / input 1| F0_O12
F0_O7 -->|writes u_a21b10:4 / input 0| F0_O13
F0_O12 -->|writes u_a21b18:4 / input 1| F0_O13
F0_V1 -->|input 0| F0_O14
F0_V15 -->|input 1| F0_O14
F0_O14 -->|writes RSP| F0_V13
F0_O13 -->|writes u_a21b20:4 / input 0| F0_O15
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa21a00 + 0 | INT_SUB | V14, V15 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xa21a01 + 0 | INT_ADD | V2, V16 | V3 | true | exact under CFG |
| O3 | B1 | ram:0xa21a02 + 0 | COPY | V3 | V4 | true | exact under CFG |
| O4 | B1 | ram:0xa21a03 + 0 | COPY | V17 | V5 | true | exact under CFG |
| O5 | B1 | ram:0xa21a04 + 0 | CALL | V18, V4, V5 | — | true | exact under CFG |
| O6 | B2 | ram:0xa21a05 + 0 | INT_ADD | V3, V19 | V6 | true | exact under CFG |
| O7 | B2 | ram:0xa21a06 + 0 | LOAD | V20, V6 | V7 | true | exact under CFG |
| O8 | B2 | ram:0xa21a07 + 0 | COPY | V3 | V8 | true | exact under CFG |
| O9 | B2 | ram:0xa21a08 + 0 | COPY | V21 | V9 | true | exact under CFG |
| O10 | B2 | ram:0xa21a09 + 0 | CALL | V18, V8, V9 | — | true | exact under CFG |
| O11 | B3 | ram:0xa21a0a + 0 | INT_ADD | V3, V19 | V10 | true | exact under CFG |
| O12 | B3 | ram:0xa21a0b + 0 | LOAD | V20, V10 | V11 | true | exact under CFG |
| O13 | B3 | ram:0xa21a0c + 0 | INT_ADD | V7, V11 | V12 | true | exact under CFG |
| O14 | B3 | ram:0xa21a0d + 0 | INT_ADD | V1, V15 | V13 | true | exact under CFG |
| O15 | B3 | ram:0xa21a0e + 0 | RETURN | V12 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSP | O10 | — |  | yes |
| V2 | SSA output | RSP | O1 | — |  | yes |
| V3 | SSA output | u_a21b00:8 | O2 | — |  | yes |
| V4 | SSA output | RCX | O3 | — |  | yes |
| V5 | SSA output | RDX | O4 | — |  | yes |
| V6 | SSA output | u_a21b08:8 | O6 | — |  | yes |
| V7 | SSA output | u_a21b10:4 | O7 | — |  | yes |
| V8 | SSA output | RCX | O8 | — |  | yes |
| V9 | SSA output | RDX | O9 | — |  | yes |
| V10 | SSA output | u_a21b08:8 | O11 | — |  | yes |
| V11 | SSA output | u_a21b18:4 | O12 | — |  | yes |
| V12 | SSA output | u_a21b20:4 | O13 | — |  | yes |
| V13 | SSA output | RSP | O14 | — |  | yes |
| V14 | local entry | RSP | — | — |  | yes |
| V15 | constant | 0x38:8 | — | 0x38 |  | yes |
| V16 | constant | 0x18:8 | — | 0x18 |  | yes |
| V17 | constant | 0xa1:8 | — | 0xa1 |  | yes |
| V18 | constant | 0xa21c00:8 | — | 0xa21c00 |  | yes |
| V19 | constant | 0x8:8 | — | 0x8 |  | yes |
| V20 | constant | 0x1:8 | — | 0x1 |  | yes |
| V21 | constant | 0xc3:8 | — | 0xc3 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V14 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V2 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 COPY input[0] | V3 | u_a21b00:8 |
| RSP (register offset 0x20, 8 bytes) | O5 CALL input[1] | V4 | RCX (register offset 0x8, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O6 INT_ADD input[0] | V3 | u_a21b00:8 |
| RSP (register offset 0x20, 8 bytes) | O7 LOAD input[1] | V6 | u_a21b08:8 |
| RSP (register offset 0x20, 8 bytes) | O8 COPY input[0] | V3 | u_a21b00:8 |
| RSP (register offset 0x20, 8 bytes) | O10 CALL input[1] | V8 | RCX (register offset 0x8, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O11 INT_ADD input[0] | V3 | u_a21b00:8 |
| RSP (register offset 0x20, 8 bytes) | O12 LOAD input[1] | V10 | u_a21b08:8 |
| RSP (register offset 0x20, 8 bytes) | O13 INT_ADD input[0] | V7 | u_a21b10:4 |
| RSP (register offset 0x20, 8 bytes) | O13 INT_ADD input[1] | V11 | u_a21b18:4 |
| RSP (register offset 0x20, 8 bytes) | O15 RETURN input[0] | V12 | u_a21b20:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| stack_object_owner_A@ram:10623488/g:1/call:10623492:0 | 0 | O5 | V18 | 0xa21c00 | virtual target/effect relation resolved at query time |
| stack_object_owner_A@ram:10623488/g:1/call:10623497:0 | 0 | O10 | V18 | 0xa21c00 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O7 | LOAD | V6 | V7 | 4 | none observed | yes |
| M2 | O12 | LOAD | V10 | V11 | 4 | M1 | yes |

## Function stack_object_owner_B

Entry: ram:0xa21b00; local graph revision: 2; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void shared_stack_object_writer(unsigned char *, unsigned int);
unsigned int stack_object_owner_B(void) {
    unsigned char local_object[0x20];
    shared_stack_object_writer(local_object, 0xb2);
    return *(unsigned int *)(local_object + 8);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21b00 | 0 | INT_SUB | RSP | RSP, 0x38:8 |
| ram:0xa21b01 | 0 | INT_ADD | u_a21c00:8 | RSP, 0x18:8 |
| ram:0xa21b02 | 0 | COPY | RCX | u_a21c00:8 |
| ram:0xa21b03 | 0 | COPY | RDX | 0xb2:8 |
| ram:0xa21b04 | 0 | CALL | — | 0xa21c00:8, RCX, RDX |
| ram:0xa21b05 | 0 | INT_ADD | u_a21c08:8 | u_a21c00:8, 0x8:8 |
| ram:0xa21b06 | 0 | LOAD | u_a21c10:4 | 0x1:8, u_a21c08:8 |
| ram:0xa21b07 | 0 | INT_ADD | RSP | RSP, 0x38:8 |
| ram:0xa21b08 | 0 | RETURN | — | u_a21c10:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xa21b00 … ram:0xa21b04\nops=5"]
F1_B2["B2\nram:0xa21b05 … ram:0xa21b08\nops=4"]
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
F1_V1["V1 call effect\nRSP"]
F1_V8["V8 SSA output\nRSP"]
F1_V9["V9 local entry\nRSP"]
class F1_V9 entryPoint;
F1_V10["V10 constant\n0x38:8\n0x38"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0x18:8\n0x18"]
class F1_V11 constantValue;
F1_V12["V12 constant\n0xb2:8\n0xb2"]
class F1_V12 constantValue;
F1_V13["V13 constant\n0xa21c00:8\n0xa21c00"]
class F1_V13 constantValue;
F1_V14["V14 constant\n0x8:8\n0x8"]
class F1_V14 constantValue;
F1_V15["V15 constant\n0x1:8\n0x1"]
class F1_V15 constantValue;
F1_O1["O1 INT_SUB\nB1"]
F1_O2["O2 INT_ADD\nB1"]
F1_O3["O3 COPY\nB1"]
F1_O4["O4 COPY\nB1"]
F1_O5["O5 CALL\nB1"]
F1_O6["O6 INT_ADD\nB2"]
F1_O7["O7 LOAD\nB2"]
class F1_O7 loadStoreOperation;
F1_O8["O8 INT_ADD\nB2"]
F1_O9["O9 RETURN\nB2"]
F1_V9 -->|input 0| F1_O1
F1_V10 -->|input 1| F1_O1
F1_O1 -->|writes RSP / input 0| F1_O2
F1_V11 -->|input 1| F1_O2
F1_O2 -->|writes u_a21c00:8 / input 0| F1_O3
F1_V12 -->|input 0| F1_O4
F1_V13 -->|input 0| F1_O5
F1_O3 -->|writes RCX / input 1| F1_O5
F1_O4 -->|writes RDX / input 2| F1_O5
F1_O2 -->|writes u_a21c00:8 / input 0| F1_O6
F1_V14 -->|input 1| F1_O6
F1_V15 -->|input 0| F1_O7
F1_O6 -->|writes u_a21c08:8 / input 1| F1_O7
F1_V1 -->|input 0| F1_O8
F1_V10 -->|input 1| F1_O8
F1_O8 -->|writes RSP| F1_V8
F1_O7 -->|writes u_a21c10:4 / input 0| F1_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa21b00 + 0 | INT_SUB | V9, V10 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xa21b01 + 0 | INT_ADD | V2, V11 | V3 | true | exact under CFG |
| O3 | B1 | ram:0xa21b02 + 0 | COPY | V3 | V4 | true | exact under CFG |
| O4 | B1 | ram:0xa21b03 + 0 | COPY | V12 | V5 | true | exact under CFG |
| O5 | B1 | ram:0xa21b04 + 0 | CALL | V13, V4, V5 | — | true | exact under CFG |
| O6 | B2 | ram:0xa21b05 + 0 | INT_ADD | V3, V14 | V6 | true | exact under CFG |
| O7 | B2 | ram:0xa21b06 + 0 | LOAD | V15, V6 | V7 | true | exact under CFG |
| O8 | B2 | ram:0xa21b07 + 0 | INT_ADD | V1, V10 | V8 | true | exact under CFG |
| O9 | B2 | ram:0xa21b08 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSP | O5 | — |  | yes |
| V2 | SSA output | RSP | O1 | — |  | yes |
| V3 | SSA output | u_a21c00:8 | O2 | — |  | yes |
| V4 | SSA output | RCX | O3 | — |  | yes |
| V5 | SSA output | RDX | O4 | — |  | yes |
| V6 | SSA output | u_a21c08:8 | O6 | — |  | yes |
| V7 | SSA output | u_a21c10:4 | O7 | — |  | yes |
| V8 | SSA output | RSP | O8 | — |  | yes |
| V9 | local entry | RSP | — | — |  | yes |
| V10 | constant | 0x38:8 | — | 0x38 |  | yes |
| V11 | constant | 0x18:8 | — | 0x18 |  | yes |
| V12 | constant | 0xb2:8 | — | 0xb2 |  | yes |
| V13 | constant | 0xa21c00:8 | — | 0xa21c00 |  | yes |
| V14 | constant | 0x8:8 | — | 0x8 |  | yes |
| V15 | constant | 0x1:8 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V9 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V2 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 COPY input[0] | V3 | u_a21c00:8 |
| RSP (register offset 0x20, 8 bytes) | O5 CALL input[1] | V4 | RCX (register offset 0x8, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O6 INT_ADD input[0] | V3 | u_a21c00:8 |
| RSP (register offset 0x20, 8 bytes) | O7 LOAD input[1] | V6 | u_a21c08:8 |
| RSP (register offset 0x20, 8 bytes) | O9 RETURN input[0] | V7 | u_a21c10:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| stack_object_owner_B@ram:10623744/g:2/call:10623748:0 | 0 | O5 | V13 | 0xa21c00 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O7 | LOAD | V6 | V7 | 4 | none observed | yes |

## Function shared_stack_object_writer

Entry: ram:0xa21c00; local graph revision: 3; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void shared_stack_object_writer(unsigned char *object, unsigned int value) {
    *(unsigned int *)(object + 8) = value;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21c00 | 0 | INT_ADD | u_a21d00:8 | RCX, 0x8:8 |
| ram:0xa21c01 | 0 | STORE | — | 0x1:8, u_a21d00:8, RDX |
| ram:0xa21c02 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xa21c00 … ram:0xa21c02\nops=3"]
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
F2_V2["V2 local entry\nRCX"]
class F2_V2 entryPoint;
F2_V3["V3 constant\n0x8:8\n0x8"]
class F2_V3 constantValue;
F2_V4["V4 constant\n0x1:8\n0x1"]
class F2_V4 constantValue;
F2_V5["V5 local entry\nRDX"]
class F2_V5 entryPoint;
F2_V6["V6 constant\n0x0:8\n0x0"]
class F2_V6 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 STORE\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 RETURN\nB1"]
F2_V2 -->|input 0| F2_O1
F2_V3 -->|input 1| F2_O1
F2_V4 -->|input 0| F2_O2
F2_O1 -->|writes u_a21d00:8 / input 1| F2_O2
F2_V5 -->|input 2| F2_O2
F2_V6 -->|input 0| F2_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa21c00 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa21c01 + 0 | STORE | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0xa21c02 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a21d00:8 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x8:8 | — | 0x8 |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | local entry | RDX | — | — |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_a21d00:8 |
| RDX (register offset 0x10, 8 bytes) | O2 STORE input[2] | V5 | RDX (register offset 0x10, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V5 | 8 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: stack_object_owner_A / V3 SSA output / u_a21b00:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["stack_object_owner_A / V2 SSA output<br/>RSP<br/>def O1"])
F0_V3(("stack_object_owner_A / V3 SSA output<br/>u_a21b00:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V14(["stack_object_owner_A / V14 local entry<br/>RSP"])
class F0_V14 entryPoint;
F0_V15(["stack_object_owner_A / V15 constant<br/>0x38:8<br/>0x38"])
class F0_V15 constantValue;
F0_V16(["stack_object_owner_A / V16 constant<br/>0x18:8<br/>0x18"])
class F0_V16 constantValue;
F0_O1["stack_object_owner_A / O1 INT_SUB<br/>ram:0xa21a00<br/>writes RSP<br/>inputs RSP, 0x38:8"]
F0_O2["stack_object_owner_A / O2 INT_ADD<br/>ram:0xa21a01<br/>writes u_a21b00:8<br/>inputs RSP, 0x18:8"]
F0_O2 -->|value / def-use / must| F0_V2
F0_O1 -->|value / def-use / must| F0_V14
F0_O1 -->|value / def-use / must| F0_V15
F0_O2 -->|value / def-use / must| F0_V16
F0_V2 -->|value / def-use / must| F0_O1
F0_V3 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **29**; nodes: **23**; edges: **32**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["shared_stack_object_writer / V1 SSA output<br/>u_a21d00:8<br/>def O1"])
F2_V2(["shared_stack_object_writer / V2 local entry<br/>RCX"])
class F2_V2 entryPoint;
F2_V5(["shared_stack_object_writer / V5 local entry<br/>RDX"])
class F2_V5 entryPoint;
F2_O1["shared_stack_object_writer / O1 INT_ADD<br/>ram:0xa21c00<br/>writes u_a21d00:8<br/>inputs RCX, 0x8:8"]
F2_O2["shared_stack_object_writer / O2 STORE<br/>ram:0xa21c01<br/>inputs 0x1:8, u_a21d00:8, RDX"]
class F2_O2 loadStoreOperation;
F0_V3(("stack_object_owner_A / V3 SSA output<br/>u_a21b00:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V4(["stack_object_owner_A / V4 SSA output<br/>RCX<br/>def O3"])
F0_V6(["stack_object_owner_A / V6 SSA output<br/>u_a21b08:8<br/>def O6"])
F0_V7(["stack_object_owner_A / V7 SSA output<br/>u_a21b10:4<br/>def O7"])
F0_V8(["stack_object_owner_A / V8 SSA output<br/>RCX<br/>def O8"])
F0_V10(["stack_object_owner_A / V10 SSA output<br/>u_a21b08:8<br/>def O11"])
F0_V11(["stack_object_owner_A / V11 SSA output<br/>u_a21b18:4<br/>def O12"])
F0_V12(["stack_object_owner_A / V12 SSA output<br/>u_a21b20:4<br/>def O13"])
F0_O3["stack_object_owner_A / O3 COPY<br/>ram:0xa21a02<br/>writes RCX<br/>inputs u_a21b00:8"]
F0_O5["stack_object_owner_A / O5 CALL<br/>ram:0xa21a04<br/>inputs 0xa21c00:8, RCX, RDX"]
F0_O6["stack_object_owner_A / O6 INT_ADD<br/>ram:0xa21a05<br/>writes u_a21b08:8<br/>inputs u_a21b00:8, 0x8:8"]
F0_O7["stack_object_owner_A / O7 LOAD<br/>ram:0xa21a06<br/>writes u_a21b10:4<br/>inputs 0x1:8, u_a21b08:8"]
class F0_O7 loadStoreOperation;
F0_O8["stack_object_owner_A / O8 COPY<br/>ram:0xa21a07<br/>writes RCX<br/>inputs u_a21b00:8"]
F0_O10["stack_object_owner_A / O10 CALL<br/>ram:0xa21a09<br/>inputs 0xa21c00:8, RCX, RDX"]
F0_O11["stack_object_owner_A / O11 INT_ADD<br/>ram:0xa21a0a<br/>writes u_a21b08:8<br/>inputs u_a21b00:8, 0x8:8"]
F0_O12["stack_object_owner_A / O12 LOAD<br/>ram:0xa21a0b<br/>writes u_a21b18:4<br/>inputs 0x1:8, u_a21b08:8"]
class F0_O12 loadStoreOperation;
F0_O13["stack_object_owner_A / O13 INT_ADD<br/>ram:0xa21a0c<br/>writes u_a21b20:4<br/>inputs u_a21b10:4, u_a21b18:4"]
F0_O15["stack_object_owner_A / O15 RETURN<br/>ram:0xa21a0e<br/>inputs u_a21b20:4"]
F2_V1 -->|address / must / call chain stack_object_owner_A@ram:10623488/g:1/call:10623492:0| F2_O2
F2_V1 -->|address / must / call chain stack_object_owner_A@ram:10623488/g:1/call:10623497:0| F2_O2
F2_V2 -->|value / def-use / must / call chain stack_object_owner_A@ram:10623488/g:1/call:10623492:0| F2_O1
F2_V2 -->|value / def-use / must / call chain stack_object_owner_A@ram:10623488/g:1/call:10623497:0| F2_O1
F2_V5 -->|value / def-use / must / call chain stack_object_owner_A@ram:10623488/g:1/call:10623492:0| F2_O2
F2_V5 -->|value / def-use / must / call chain stack_object_owner_A@ram:10623488/g:1/call:10623497:0| F2_O2
F2_O1 -->|value / def-use / must / call chain stack_object_owner_A@ram:10623488/g:1/call:10623492:0| F2_V1
F2_O1 -->|value / def-use / must / call chain stack_object_owner_A@ram:10623488/g:1/call:10623497:0| F2_V1
F0_V3 -->|value / def-use / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O6
F0_V3 -->|value / def-use / must| F0_O8
F0_V3 -->|value / def-use / must| F0_O11
F0_V4 -.->|call input / may / call chain stack_object_owner_A@ram:10623488/g:1/call:10623492:0| F2_V2
F0_V4 -->|value / def-use / must| F0_O5
F0_V6 -->|address / must| F0_O7
F0_V7 -->|value / def-use / must| F0_O13
F0_V8 -.->|call input / may / call chain stack_object_owner_A@ram:10623488/g:1/call:10623497:0| F2_V2
F0_V8 -->|value / def-use / must| F0_O10
F0_V10 -->|address / must| F0_O12
F0_V11 -->|value / def-use / must| F0_O13
F0_V12 -->|value / def-use / must| F0_O15
F0_O3 -->|value / def-use / must| F0_V4
F0_O5 -.->|call input / may / call chain stack_object_owner_A@ram:10623488/g:1/call:10623492:0| F2_V2
F0_O5 -.->|call input / may / call chain stack_object_owner_A@ram:10623488/g:1/call:10623492:0| F2_V5
F0_O6 -->|value / def-use / must| F0_V6
F0_O7 -->|value / def-use / must| F0_V7
F0_O8 -->|value / def-use / must| F0_V8
F0_O10 -.->|call input / may / call chain stack_object_owner_A@ram:10623488/g:1/call:10623497:0| F2_V2
F0_O10 -.->|call input / may / call chain stack_object_owner_A@ram:10623488/g:1/call:10623497:0| F2_V5
F0_O11 -->|value / def-use / must| F0_V10
F0_O12 -->|value / def-use / must| F0_V11
F0_O13 -->|value / def-use / must| F0_V12
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: stack_object_owner_B / V3 SSA output / u_a21c00:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V2(["stack_object_owner_B / V2 SSA output<br/>RSP<br/>def O1"])
F1_V3(("stack_object_owner_B / V3 SSA output<br/>u_a21c00:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V3 traversalOrigin;
F1_V9(["stack_object_owner_B / V9 local entry<br/>RSP"])
class F1_V9 entryPoint;
F1_V10(["stack_object_owner_B / V10 constant<br/>0x38:8<br/>0x38"])
class F1_V10 constantValue;
F1_V11(["stack_object_owner_B / V11 constant<br/>0x18:8<br/>0x18"])
class F1_V11 constantValue;
F1_O1["stack_object_owner_B / O1 INT_SUB<br/>ram:0xa21b00<br/>writes RSP<br/>inputs RSP, 0x38:8"]
F1_O2["stack_object_owner_B / O2 INT_ADD<br/>ram:0xa21b01<br/>writes u_a21c00:8<br/>inputs RSP, 0x18:8"]
F1_O2 -->|value / def-use / must| F1_V2
F1_O1 -->|value / def-use / must| F1_V9
F1_O1 -->|value / def-use / must| F1_V10
F1_O2 -->|value / def-use / must| F1_V11
F1_V2 -->|value / def-use / must| F1_O1
F1_V3 -->|value / def-use / must| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **15**; nodes: **14**; edges: **15**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["shared_stack_object_writer / V1 SSA output<br/>u_a21d00:8<br/>def O1"])
F2_V2(["shared_stack_object_writer / V2 local entry<br/>RCX"])
class F2_V2 entryPoint;
F2_V5(["shared_stack_object_writer / V5 local entry<br/>RDX"])
class F2_V5 entryPoint;
F2_O1["shared_stack_object_writer / O1 INT_ADD<br/>ram:0xa21c00<br/>writes u_a21d00:8<br/>inputs RCX, 0x8:8"]
F2_O2["shared_stack_object_writer / O2 STORE<br/>ram:0xa21c01<br/>inputs 0x1:8, u_a21d00:8, RDX"]
class F2_O2 loadStoreOperation;
F1_V3(("stack_object_owner_B / V3 SSA output<br/>u_a21c00:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V3 traversalOrigin;
F1_V4(["stack_object_owner_B / V4 SSA output<br/>RCX<br/>def O3"])
F1_V6(["stack_object_owner_B / V6 SSA output<br/>u_a21c08:8<br/>def O6"])
F1_V7(["stack_object_owner_B / V7 SSA output<br/>u_a21c10:4<br/>def O7"])
F1_O3["stack_object_owner_B / O3 COPY<br/>ram:0xa21b02<br/>writes RCX<br/>inputs u_a21c00:8"]
F1_O5["stack_object_owner_B / O5 CALL<br/>ram:0xa21b04<br/>inputs 0xa21c00:8, RCX, RDX"]
F1_O6["stack_object_owner_B / O6 INT_ADD<br/>ram:0xa21b05<br/>writes u_a21c08:8<br/>inputs u_a21c00:8, 0x8:8"]
F1_O7["stack_object_owner_B / O7 LOAD<br/>ram:0xa21b06<br/>writes u_a21c10:4<br/>inputs 0x1:8, u_a21c08:8"]
class F1_O7 loadStoreOperation;
F1_O9["stack_object_owner_B / O9 RETURN<br/>ram:0xa21b08<br/>inputs u_a21c10:4"]
F2_V1 -->|address / must / call chain stack_object_owner_B@ram:10623744/g:2/call:10623748:0| F2_O2
F2_V2 -->|value / def-use / must / call chain stack_object_owner_B@ram:10623744/g:2/call:10623748:0| F2_O1
F2_V5 -->|value / def-use / must / call chain stack_object_owner_B@ram:10623744/g:2/call:10623748:0| F2_O2
F2_O1 -->|value / def-use / must / call chain stack_object_owner_B@ram:10623744/g:2/call:10623748:0| F2_V1
F1_V3 -->|value / def-use / must| F1_O3
F1_V3 -->|value / def-use / must| F1_O6
F1_V4 -.->|call input / may / call chain stack_object_owner_B@ram:10623744/g:2/call:10623748:0| F2_V2
F1_V4 -->|value / def-use / must| F1_O5
F1_V6 -->|address / must| F1_O7
F1_V7 -->|value / def-use / must| F1_O9
F1_O3 -->|value / def-use / must| F1_V4
F1_O5 -.->|call input / may / call chain stack_object_owner_B@ram:10623744/g:2/call:10623748:0| F2_V2
F1_O5 -.->|call input / may / call chain stack_object_owner_B@ram:10623744/g:2/call:10623748:0| F2_V5
F1_O6 -->|value / def-use / must| F1_V6
F1_O7 -->|value / def-use / must| F1_V7
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 3: stack_object_owner_A / V5 SSA output / RDX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V5(("stack_object_owner_A / V5 SSA output<br/>RDX<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V5 traversalOrigin;
F0_V17(["stack_object_owner_A / V17 constant<br/>0xa1:8<br/>0xa1"])
class F0_V17 constantValue;
F0_O4["stack_object_owner_A / O4 COPY<br/>ram:0xa21a03<br/>writes RDX<br/>inputs 0xa1:8"]
F0_O4 -->|value / def-use / must| F0_V17
F0_V5 -->|value / def-use / must| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **8**; nodes: **7**; edges: **8**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["shared_stack_object_writer / V1 SSA output<br/>u_a21d00:8<br/>def O1"])
F2_V2(["shared_stack_object_writer / V2 local entry<br/>RCX"])
class F2_V2 entryPoint;
F2_V5(["shared_stack_object_writer / V5 local entry<br/>RDX"])
class F2_V5 entryPoint;
F2_O1["shared_stack_object_writer / O1 INT_ADD<br/>ram:0xa21c00<br/>writes u_a21d00:8<br/>inputs RCX, 0x8:8"]
F2_O2["shared_stack_object_writer / O2 STORE<br/>ram:0xa21c01<br/>inputs 0x1:8, u_a21d00:8, RDX"]
class F2_O2 loadStoreOperation;
F0_V5(("stack_object_owner_A / V5 SSA output<br/>RDX<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V5 traversalOrigin;
F0_O5["stack_object_owner_A / O5 CALL<br/>ram:0xa21a04<br/>inputs 0xa21c00:8, RCX, RDX"]
F2_V1 -->|address / must / call chain stack_object_owner_A@ram:10623488/g:1/call:10623492:0| F2_O2
F2_V2 -->|value / def-use / must / call chain stack_object_owner_A@ram:10623488/g:1/call:10623492:0| F2_O1
F2_V5 -->|value / def-use / must / call chain stack_object_owner_A@ram:10623488/g:1/call:10623492:0| F2_O2
F2_O1 -->|value / def-use / must / call chain stack_object_owner_A@ram:10623488/g:1/call:10623492:0| F2_V1
F0_V5 -.->|call input / may / call chain stack_object_owner_A@ram:10623488/g:1/call:10623492:0| F2_V5
F0_V5 -->|value / def-use / must| F0_O5
F0_O5 -.->|call input / may / call chain stack_object_owner_A@ram:10623488/g:1/call:10623492:0| F2_V2
F0_O5 -.->|call input / may / call chain stack_object_owner_A@ram:10623488/g:1/call:10623492:0| F2_V5
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 4: stack_object_owner_A / V9 SSA output / RDX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V9(("stack_object_owner_A / V9 SSA output<br/>RDX<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F0_V9 traversalOrigin;
F0_V21(["stack_object_owner_A / V21 constant<br/>0xc3:8<br/>0xc3"])
class F0_V21 constantValue;
F0_O9["stack_object_owner_A / O9 COPY<br/>ram:0xa21a08<br/>writes RDX<br/>inputs 0xc3:8"]
F0_O9 -->|value / def-use / must| F0_V21
F0_V9 -->|value / def-use / must| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **8**; nodes: **7**; edges: **8**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["shared_stack_object_writer / V1 SSA output<br/>u_a21d00:8<br/>def O1"])
F2_V2(["shared_stack_object_writer / V2 local entry<br/>RCX"])
class F2_V2 entryPoint;
F2_V5(["shared_stack_object_writer / V5 local entry<br/>RDX"])
class F2_V5 entryPoint;
F2_O1["shared_stack_object_writer / O1 INT_ADD<br/>ram:0xa21c00<br/>writes u_a21d00:8<br/>inputs RCX, 0x8:8"]
F2_O2["shared_stack_object_writer / O2 STORE<br/>ram:0xa21c01<br/>inputs 0x1:8, u_a21d00:8, RDX"]
class F2_O2 loadStoreOperation;
F0_V9(("stack_object_owner_A / V9 SSA output<br/>RDX<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F0_V9 traversalOrigin;
F0_O10["stack_object_owner_A / O10 CALL<br/>ram:0xa21a09<br/>inputs 0xa21c00:8, RCX, RDX"]
F2_V1 -->|address / must / call chain stack_object_owner_A@ram:10623488/g:1/call:10623497:0| F2_O2
F2_V2 -->|value / def-use / must / call chain stack_object_owner_A@ram:10623488/g:1/call:10623497:0| F2_O1
F2_V5 -->|value / def-use / must / call chain stack_object_owner_A@ram:10623488/g:1/call:10623497:0| F2_O2
F2_O1 -->|value / def-use / must / call chain stack_object_owner_A@ram:10623488/g:1/call:10623497:0| F2_V1
F0_V9 -.->|call input / may / call chain stack_object_owner_A@ram:10623488/g:1/call:10623497:0| F2_V5
F0_V9 -->|value / def-use / must| F0_O10
F0_O10 -.->|call input / may / call chain stack_object_owner_A@ram:10623488/g:1/call:10623497:0| F2_V2
F0_O10 -.->|call input / may / call chain stack_object_owner_A@ram:10623488/g:1/call:10623497:0| F2_V5
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 5: stack_object_owner_B / V5 SSA output / RDX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V5(("stack_object_owner_B / V5 SSA output<br/>RDX<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F1_V5 traversalOrigin;
F1_V12(["stack_object_owner_B / V12 constant<br/>0xb2:8<br/>0xb2"])
class F1_V12 constantValue;
F1_O4["stack_object_owner_B / O4 COPY<br/>ram:0xa21b03<br/>writes RDX<br/>inputs 0xb2:8"]
F1_O4 -->|value / def-use / must| F1_V12
F1_V5 -->|value / def-use / must| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **8**; nodes: **7**; edges: **8**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["shared_stack_object_writer / V1 SSA output<br/>u_a21d00:8<br/>def O1"])
F2_V2(["shared_stack_object_writer / V2 local entry<br/>RCX"])
class F2_V2 entryPoint;
F2_V5(["shared_stack_object_writer / V5 local entry<br/>RDX"])
class F2_V5 entryPoint;
F2_O1["shared_stack_object_writer / O1 INT_ADD<br/>ram:0xa21c00<br/>writes u_a21d00:8<br/>inputs RCX, 0x8:8"]
F2_O2["shared_stack_object_writer / O2 STORE<br/>ram:0xa21c01<br/>inputs 0x1:8, u_a21d00:8, RDX"]
class F2_O2 loadStoreOperation;
F1_V5(("stack_object_owner_B / V5 SSA output<br/>RDX<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F1_V5 traversalOrigin;
F1_O5["stack_object_owner_B / O5 CALL<br/>ram:0xa21b04<br/>inputs 0xa21c00:8, RCX, RDX"]
F2_V1 -->|address / must / call chain stack_object_owner_B@ram:10623744/g:2/call:10623748:0| F2_O2
F2_V2 -->|value / def-use / must / call chain stack_object_owner_B@ram:10623744/g:2/call:10623748:0| F2_O1
F2_V5 -->|value / def-use / must / call chain stack_object_owner_B@ram:10623744/g:2/call:10623748:0| F2_O2
F2_O1 -->|value / def-use / must / call chain stack_object_owner_B@ram:10623744/g:2/call:10623748:0| F2_V1
F1_V5 -.->|call input / may / call chain stack_object_owner_B@ram:10623744/g:2/call:10623748:0| F2_V5
F1_V5 -->|value / def-use / must| F1_O5
F1_O5 -.->|call input / may / call chain stack_object_owner_B@ram:10623744/g:2/call:10623748:0| F2_V2
F1_O5 -.->|call input / may / call chain stack_object_owner_B@ram:10623744/g:2/call:10623748:0| F2_V5
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 6: shared_stack_object_writer / V2 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **24**; nodes: **21**; edges: **21**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V2(("shared_stack_object_writer / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F2_V2 entryPointOrigin;
F0_V2(["stack_object_owner_A / V2 SSA output<br/>RSP<br/>def O1"])
F0_V3(["stack_object_owner_A / V3 SSA output<br/>u_a21b00:8<br/>def O2"])
F0_V4(["stack_object_owner_A / V4 SSA output<br/>RCX<br/>def O3"])
F0_V8(["stack_object_owner_A / V8 SSA output<br/>RCX<br/>def O8"])
F0_V14(["stack_object_owner_A / V14 local entry<br/>RSP"])
class F0_V14 entryPoint;
F0_V15(["stack_object_owner_A / V15 constant<br/>0x38:8<br/>0x38"])
class F0_V15 constantValue;
F0_V16(["stack_object_owner_A / V16 constant<br/>0x18:8<br/>0x18"])
class F0_V16 constantValue;
F0_O1["stack_object_owner_A / O1 INT_SUB<br/>ram:0xa21a00<br/>writes RSP<br/>inputs RSP, 0x38:8"]
F0_O2["stack_object_owner_A / O2 INT_ADD<br/>ram:0xa21a01<br/>writes u_a21b00:8<br/>inputs RSP, 0x18:8"]
F0_O3["stack_object_owner_A / O3 COPY<br/>ram:0xa21a02<br/>writes RCX<br/>inputs u_a21b00:8"]
F0_O8["stack_object_owner_A / O8 COPY<br/>ram:0xa21a07<br/>writes RCX<br/>inputs u_a21b00:8"]
F1_V2(["stack_object_owner_B / V2 SSA output<br/>RSP<br/>def O1"])
F1_V3(["stack_object_owner_B / V3 SSA output<br/>u_a21c00:8<br/>def O2"])
F1_V4(["stack_object_owner_B / V4 SSA output<br/>RCX<br/>def O3"])
F1_V9(["stack_object_owner_B / V9 local entry<br/>RSP"])
class F1_V9 entryPoint;
F1_V10(["stack_object_owner_B / V10 constant<br/>0x38:8<br/>0x38"])
class F1_V10 constantValue;
F1_V11(["stack_object_owner_B / V11 constant<br/>0x18:8<br/>0x18"])
class F1_V11 constantValue;
F1_O1["stack_object_owner_B / O1 INT_SUB<br/>ram:0xa21b00<br/>writes RSP<br/>inputs RSP, 0x38:8"]
F1_O2["stack_object_owner_B / O2 INT_ADD<br/>ram:0xa21b01<br/>writes u_a21c00:8<br/>inputs RSP, 0x18:8"]
F1_O3["stack_object_owner_B / O3 COPY<br/>ram:0xa21b02<br/>writes RCX<br/>inputs u_a21c00:8"]
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F0_O8 -->|value / def-use / must| F0_V3
F2_V2 -.->|call input / may| F0_V4
F2_V2 -.->|call input / may| F0_V8
F0_O1 -->|value / def-use / must| F0_V14
F0_O1 -->|value / def-use / must| F0_V15
F0_O2 -->|value / def-use / must| F0_V16
F0_V2 -->|value / def-use / must| F0_O1
F0_V3 -->|value / def-use / must| F0_O2
F0_V4 -->|value / def-use / must| F0_O3
F0_V8 -->|value / def-use / must| F0_O8
F1_O2 -->|value / def-use / must| F1_V2
F1_O3 -->|value / def-use / must| F1_V3
F2_V2 -.->|call input / may| F1_V4
F1_O1 -->|value / def-use / must| F1_V9
F1_O1 -->|value / def-use / must| F1_V10
F1_O2 -->|value / def-use / must| F1_V11
F1_V2 -->|value / def-use / must| F1_O1
F1_V3 -->|value / def-use / must| F1_O2
F1_V4 -->|value / def-use / must| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["shared_stack_object_writer / V1 SSA output<br/>u_a21d00:8<br/>def O1"])
F2_V2(("shared_stack_object_writer / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F2_V2 entryPointOrigin;
F2_O1["shared_stack_object_writer / O1 INT_ADD<br/>ram:0xa21c00<br/>writes u_a21d00:8<br/>inputs RCX, 0x8:8"]
F2_O2["shared_stack_object_writer / O2 STORE<br/>ram:0xa21c01<br/>inputs 0x1:8, u_a21d00:8, RDX"]
class F2_O2 loadStoreOperation;
F2_V1 -->|address / must| F2_O2
F2_V2 -->|value / def-use / must| F2_O1
F2_O1 -->|value / def-use / must| F2_V1
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 7: shared_stack_object_writer / V5 local entry / RDX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **11**; nodes: **10**; edges: **9**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V5(("shared_stack_object_writer / V5 local entry<br/>RDX<br/>[TRAVERSAL ORIGIN]"))
class F2_V5 entryPointOrigin;
F0_V5(["stack_object_owner_A / V5 SSA output<br/>RDX<br/>def O4"])
F0_V9(["stack_object_owner_A / V9 SSA output<br/>RDX<br/>def O9"])
F0_V17(["stack_object_owner_A / V17 constant<br/>0xa1:8<br/>0xa1"])
class F0_V17 constantValue;
F0_V21(["stack_object_owner_A / V21 constant<br/>0xc3:8<br/>0xc3"])
class F0_V21 constantValue;
F0_O4["stack_object_owner_A / O4 COPY<br/>ram:0xa21a03<br/>writes RDX<br/>inputs 0xa1:8"]
F0_O9["stack_object_owner_A / O9 COPY<br/>ram:0xa21a08<br/>writes RDX<br/>inputs 0xc3:8"]
F1_V5(["stack_object_owner_B / V5 SSA output<br/>RDX<br/>def O4"])
F1_V12(["stack_object_owner_B / V12 constant<br/>0xb2:8<br/>0xb2"])
class F1_V12 constantValue;
F1_O4["stack_object_owner_B / O4 COPY<br/>ram:0xa21b03<br/>writes RDX<br/>inputs 0xb2:8"]
F2_V5 -.->|call input / may| F0_V5
F2_V5 -.->|call input / may| F0_V9
F0_O4 -->|value / def-use / must| F0_V17
F0_O9 -->|value / def-use / must| F0_V21
F0_V5 -->|value / def-use / must| F0_O4
F0_V9 -->|value / def-use / must| F0_O9
F2_V5 -.->|call input / may| F1_V5
F1_O4 -->|value / def-use / must| F1_V12
F1_V5 -->|value / def-use / must| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **2**; nodes: **2**; edges: **1**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V5(("shared_stack_object_writer / V5 local entry<br/>RDX<br/>[TRAVERSAL ORIGIN]"))
class F2_V5 entryPointOrigin;
F2_O2["shared_stack_object_writer / O2 STORE<br/>ram:0xa21c01<br/>inputs 0x1:8, u_a21d00:8, RDX"]
class F2_O2 loadStoreOperation;
F2_V5 -->|value / def-use / must| F2_O2
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

