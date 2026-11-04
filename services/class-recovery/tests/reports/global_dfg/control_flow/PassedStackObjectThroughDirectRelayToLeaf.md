# Global DFG Integration Report: PassedStackObjectThroughDirectRelayToLeaf

A caller passes an exact stack-local object through a direct pointer-only relay to a leaf. The relay forwards RCX unchanged to a second direct call, and the leaf stores at object+8 before the caller LOAD. Both call hops must preserve exact pointer identity while retaining uncertainty at unsupported boundaries.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["stack_object_relay_owner<br/>ram:0xa20b00"])
CALL_F1(["stack_pointer_relay<br/>ram:0xa20c00"])
CALL_F2(["stack_relay_leaf_writer<br/>ram:0xa20d00"])
CALL_F0 -->|O4 at ram:0xa20b03 / direct| CALL_F1
CALL_F1 -->|O1 at ram:0xa20c00 / direct| CALL_F2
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
| stack_object_relay_owner | class-recovery-stack-origin-fixture | yes | none |
| stack_pointer_relay | class-recovery-stack-origin-fixture | yes | none |
| stack_relay_leaf_writer | class-recovery-stack-origin-fixture | yes | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| stack_object_relay_owner | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| stack_pointer_relay | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| stack_relay_leaf_writer | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| stack_object_relay_owner | ram:0xa20b00 | 2 | 8 | 13 | 1 | 1 | yes |
| stack_pointer_relay | ram:0xa20c00 | 2 | 2 | 3 | 1 | 0 | yes |
| stack_relay_leaf_writer | ram:0xa20d00 | 1 | 3 | 6 | 0 | 1 | yes |

## Query observations

- The stack query starts at caller RSP-0x18, maps to relay RCX+8, then to leaf RCX+8. Each direct-call edge checks an exact pointer actual; the report never substitutes a static callee-stack coordinate.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| stack_object_relay_owner@ram:10619648/g:1/call:10619651:0 | stack_pointer_relay | `RCX` | No direct callee LOAD supplied | stack_object_relay_owner SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| stack_pointer_relay@ram:10619904/g:2/call:10619904:0 | stack_relay_leaf_writer | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |

## Function stack_object_relay_owner

Entry: ram:0xa20b00; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int stack_object_relay_owner(void) {
    unsigned char local_object[0x20];
    stack_pointer_relay(local_object);
    return *(unsigned int *)(local_object + 8);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20b00 | 0 | INT_SUB | RSP | RSP, 0x38:8 |
| ram:0xa20b01 | 0 | INT_ADD | u_a20c00:8 | RSP, 0x18:8 |
| ram:0xa20b02 | 0 | COPY | RCX | u_a20c00:8 |
| ram:0xa20b03 | 0 | CALL | — | 0xa20c00:8, RCX |
| ram:0xa20b04 | 0 | INT_ADD | u_a20c08:8 | u_a20c00:8, 0x8:8 |
| ram:0xa20b05 | 0 | LOAD | u_a20c10:4 | 0x1:8, u_a20c08:8 |
| ram:0xa20b06 | 0 | INT_ADD | RSP | RSP, 0x38:8 |
| ram:0xa20b07 | 0 | RETURN | — | u_a20c10:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa20b00 … ram:0xa20b03\nops=4"]
F0_B2["B2\nram:0xa20b04 … ram:0xa20b07\nops=4"]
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
F0_V7["V7 SSA output\nRSP"]
F0_V8["V8 local entry\nRSP"]
class F0_V8 entryPoint;
F0_V9["V9 constant\n0x38:8\n0x38"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x18:8\n0x18"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0xa20c00:8\n0xa20c00"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x8:8\n0x8"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x1:8\n0x1"]
class F0_V13 constantValue;
F0_O1["O1 INT_SUB\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 COPY\nB1"]
F0_O4["O4 CALL\nB1"]
F0_O5["O5 INT_ADD\nB2"]
F0_O6["O6 LOAD\nB2"]
class F0_O6 loadStoreOperation;
F0_O7["O7 INT_ADD\nB2"]
F0_O8["O8 RETURN\nB2"]
F0_V8 -->|input 0| F0_O1
F0_V9 -->|input 1| F0_O1
F0_O1 -->|writes RSP / input 0| F0_O2
F0_V10 -->|input 1| F0_O2
F0_O2 -->|writes u_a20c00:8 / input 0| F0_O3
F0_V11 -->|input 0| F0_O4
F0_O3 -->|writes RCX / input 1| F0_O4
F0_O2 -->|writes u_a20c00:8 / input 0| F0_O5
F0_V12 -->|input 1| F0_O5
F0_V13 -->|input 0| F0_O6
F0_O5 -->|writes u_a20c08:8 / input 1| F0_O6
F0_V1 -->|input 0| F0_O7
F0_V9 -->|input 1| F0_O7
F0_O7 -->|writes RSP| F0_V7
F0_O6 -->|writes u_a20c10:4 / input 0| F0_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa20b00 + 0 | INT_SUB | V8, V9 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xa20b01 + 0 | INT_ADD | V2, V10 | V3 | true | exact under CFG |
| O3 | B1 | ram:0xa20b02 + 0 | COPY | V3 | V4 | true | exact under CFG |
| O4 | B1 | ram:0xa20b03 + 0 | CALL | V11, V4 | — | true | exact under CFG |
| O5 | B2 | ram:0xa20b04 + 0 | INT_ADD | V3, V12 | V5 | true | exact under CFG |
| O6 | B2 | ram:0xa20b05 + 0 | LOAD | V13, V5 | V6 | true | exact under CFG |
| O7 | B2 | ram:0xa20b06 + 0 | INT_ADD | V1, V9 | V7 | true | exact under CFG |
| O8 | B2 | ram:0xa20b07 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSP | O4 | — |  | yes |
| V2 | SSA output | RSP | O1 | — |  | yes |
| V3 | SSA output | u_a20c00:8 | O2 | — |  | yes |
| V4 | SSA output | RCX | O3 | — |  | yes |
| V5 | SSA output | u_a20c08:8 | O5 | — |  | yes |
| V6 | SSA output | u_a20c10:4 | O6 | — |  | yes |
| V7 | SSA output | RSP | O7 | — |  | yes |
| V8 | local entry | RSP | — | — |  | yes |
| V9 | constant | 0x38:8 | — | 0x38 |  | yes |
| V10 | constant | 0x18:8 | — | 0x18 |  | yes |
| V11 | constant | 0xa20c00:8 | — | 0xa20c00 |  | yes |
| V12 | constant | 0x8:8 | — | 0x8 |  | yes |
| V13 | constant | 0x1:8 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V8 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V2 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 COPY input[0] | V3 | u_a20c00:8 |
| RSP (register offset 0x20, 8 bytes) | O4 CALL input[1] | V4 | RCX (register offset 0x8, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O5 INT_ADD input[0] | V3 | u_a20c00:8 |
| RSP (register offset 0x20, 8 bytes) | O6 LOAD input[1] | V5 | u_a20c08:8 |
| RSP (register offset 0x20, 8 bytes) | O8 RETURN input[0] | V6 | u_a20c10:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| stack_object_relay_owner@ram:10619648/g:1/call:10619651:0 | 0 | O4 | V11 | 0xa20c00 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O6 | LOAD | V5 | V6 | 4 | none observed | yes |

## Function stack_pointer_relay

Entry: ram:0xa20c00; local graph revision: 2; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void stack_pointer_relay(unsigned char *object) {
    stack_relay_leaf_writer(object);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20c00 | 0 | CALL | — | 0xa20d00:8, RCX |
| ram:0xa20c01 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xa20c00 … ram:0xa20c00\nops=1"]
F1_B2["B2\nram:0xa20c01 … ram:0xa20c01\nops=1"]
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
F1_V1["V1 constant\n0xa20d00:8\n0xa20d00"]
class F1_V1 constantValue;
F1_V2["V2 local entry\nRCX"]
class F1_V2 entryPoint;
F1_V3["V3 constant\n0x0:8\n0x0"]
class F1_V3 constantValue;
F1_O1["O1 CALL\nB1"]
F1_O2["O2 RETURN\nB2"]
F1_V1 -->|input 0| F1_O1
F1_V2 -->|input 1| F1_O1
F1_V3 -->|input 0| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa20c00 + 0 | CALL | V1, V2 | — | true | exact under CFG |
| O2 | B2 | ram:0xa20c01 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0xa20d00:8 | — | 0xa20d00 |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 CALL input[1] | V2 | RCX (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| stack_pointer_relay@ram:10619904/g:2/call:10619904:0 | 0 | O1 | V1 | 0xa20d00 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function stack_relay_leaf_writer

Entry: ram:0xa20d00; local graph revision: 3; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void stack_relay_leaf_writer(unsigned char *object) {
    *(unsigned int *)(object + 8) = 0x6b;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20d00 | 0 | INT_ADD | u_a20e00:8 | RCX, 0x8:8 |
| ram:0xa20d01 | 0 | STORE | — | 0x1:8, u_a20e00:8, 0x6b:4 |
| ram:0xa20d02 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xa20d00 … ram:0xa20d02\nops=3"]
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
F2_V5["V5 constant\n0x6b:4\n0x6b"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x0:8\n0x0"]
class F2_V6 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 STORE\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 RETURN\nB1"]
F2_V2 -->|input 0| F2_O1
F2_V3 -->|input 1| F2_O1
F2_V4 -->|input 0| F2_O2
F2_O1 -->|writes u_a20e00:8 / input 1| F2_O2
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
| O1 | B1 | ram:0xa20d00 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa20d01 + 0 | STORE | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0xa20d02 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a20e00:8 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x8:8 | — | 0x8 |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0x6b:4 | — | 0x6b |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_a20e00:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V5 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: stack_object_relay_owner / V3 SSA output / u_a20c00:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["stack_object_relay_owner / V2 SSA output<br/>RSP<br/>def O1"])
F0_V3(("stack_object_relay_owner / V3 SSA output<br/>u_a20c00:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V8(["stack_object_relay_owner / V8 local entry<br/>RSP"])
class F0_V8 entryPoint;
F0_V9(["stack_object_relay_owner / V9 constant<br/>0x38:8<br/>0x38"])
class F0_V9 constantValue;
F0_V10(["stack_object_relay_owner / V10 constant<br/>0x18:8<br/>0x18"])
class F0_V10 constantValue;
F0_O1["stack_object_relay_owner / O1 INT_SUB<br/>ram:0xa20b00<br/>writes RSP<br/>inputs RSP, 0x38:8"]
F0_O2["stack_object_relay_owner / O2 INT_ADD<br/>ram:0xa20b01<br/>writes u_a20c00:8<br/>inputs RSP, 0x18:8"]
F0_O2 -->|value / def-use / must| F0_V2
F0_O1 -->|value / def-use / must| F0_V8
F0_O1 -->|value / def-use / must| F0_V9
F0_O2 -->|value / def-use / must| F0_V10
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

Completeness: **complete**; reason: `none`; traversed states: **19**; nodes: **15**; edges: **16**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("stack_object_relay_owner / V3 SSA output<br/>u_a20c00:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V4(["stack_object_relay_owner / V4 SSA output<br/>RCX<br/>def O3"])
F0_V5(["stack_object_relay_owner / V5 SSA output<br/>u_a20c08:8<br/>def O5"])
F0_V6(["stack_object_relay_owner / V6 SSA output<br/>u_a20c10:4<br/>def O6"])
F0_O3["stack_object_relay_owner / O3 COPY<br/>ram:0xa20b02<br/>writes RCX<br/>inputs u_a20c00:8"]
F0_O4["stack_object_relay_owner / O4 CALL<br/>ram:0xa20b03<br/>inputs 0xa20c00:8, RCX"]
F0_O5["stack_object_relay_owner / O5 INT_ADD<br/>ram:0xa20b04<br/>writes u_a20c08:8<br/>inputs u_a20c00:8, 0x8:8"]
F0_O6["stack_object_relay_owner / O6 LOAD<br/>ram:0xa20b05<br/>writes u_a20c10:4<br/>inputs 0x1:8, u_a20c08:8"]
class F0_O6 loadStoreOperation;
F0_O8["stack_object_relay_owner / O8 RETURN<br/>ram:0xa20b07<br/>inputs u_a20c10:4"]
F1_V2(["stack_pointer_relay / V2 local entry<br/>RCX"])
class F1_V2 entryPoint;
F1_O1["stack_pointer_relay / O1 CALL<br/>ram:0xa20c00<br/>inputs 0xa20d00:8, RCX"]
F2_V1(["stack_relay_leaf_writer / V1 SSA output<br/>u_a20e00:8<br/>def O1"])
F2_V2(["stack_relay_leaf_writer / V2 local entry<br/>RCX"])
class F2_V2 entryPoint;
F2_O1["stack_relay_leaf_writer / O1 INT_ADD<br/>ram:0xa20d00<br/>writes u_a20e00:8<br/>inputs RCX, 0x8:8"]
F2_O2["stack_relay_leaf_writer / O2 STORE<br/>ram:0xa20d01<br/>inputs 0x1:8, u_a20e00:8, 0x6b:4"]
class F2_O2 loadStoreOperation;
F0_V3 -->|value / def-use / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O5
F0_V4 -->|value / def-use / must| F0_O4
F0_V4 -.->|call input / may / call chain stack_object_relay_owner@ram:10619648/g:1/call:10619651:0| F1_V2
F0_V5 -->|address / must| F0_O6
F0_V6 -->|value / def-use / must| F0_O8
F0_O3 -->|value / def-use / must| F0_V4
F0_O4 -.->|call input / may / call chain stack_object_relay_owner@ram:10619648/g:1/call:10619651:0| F1_V2
F0_O5 -->|value / def-use / must| F0_V5
F0_O6 -->|value / def-use / must| F0_V6
F1_V2 -->|value / def-use / must / call chain stack_object_relay_owner@ram:10619648/g:1/call:10619651:0| F1_O1
F1_V2 -.->|call input / may / call chain stack_object_relay_owner@ram:10619648/g:1/call:10619651:0 -&gt; stack_pointer_relay@ram:10619904/g:2/call:10619904:0| F2_V2
F1_O1 -.->|call input / may / call chain stack_object_relay_owner@ram:10619648/g:1/call:10619651:0 -&gt; stack_pointer_relay@ram:10619904/g:2/call:10619904:0| F2_V2
F2_V1 -->|address / must / call chain stack_object_relay_owner@ram:10619648/g:1/call:10619651:0 -&gt; stack_pointer_relay@ram:10619904/g:2/call:10619904:0| F2_O2
F2_V2 -->|value / def-use / must / call chain stack_object_relay_owner@ram:10619648/g:1/call:10619651:0 -&gt; stack_pointer_relay@ram:10619904/g:2/call:10619904:0| F2_O1
F2_O1 -->|value / def-use / must / call chain stack_object_relay_owner@ram:10619648/g:1/call:10619651:0 -&gt; stack_pointer_relay@ram:10619904/g:2/call:10619904:0| F2_V1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: stack_pointer_relay / V2 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **12**; nodes: **10**; edges: **9**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["stack_object_relay_owner / V2 SSA output<br/>RSP<br/>def O1"])
F0_V3(["stack_object_relay_owner / V3 SSA output<br/>u_a20c00:8<br/>def O2"])
F0_V4(["stack_object_relay_owner / V4 SSA output<br/>RCX<br/>def O3"])
F0_V8(["stack_object_relay_owner / V8 local entry<br/>RSP"])
class F0_V8 entryPoint;
F0_V9(["stack_object_relay_owner / V9 constant<br/>0x38:8<br/>0x38"])
class F0_V9 constantValue;
F0_V10(["stack_object_relay_owner / V10 constant<br/>0x18:8<br/>0x18"])
class F0_V10 constantValue;
F0_O1["stack_object_relay_owner / O1 INT_SUB<br/>ram:0xa20b00<br/>writes RSP<br/>inputs RSP, 0x38:8"]
F0_O2["stack_object_relay_owner / O2 INT_ADD<br/>ram:0xa20b01<br/>writes u_a20c00:8<br/>inputs RSP, 0x18:8"]
F0_O3["stack_object_relay_owner / O3 COPY<br/>ram:0xa20b02<br/>writes RCX<br/>inputs u_a20c00:8"]
F1_V2(("stack_pointer_relay / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 entryPointOrigin;
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F1_V2 -.->|call input / may| F0_V4
F0_O1 -->|value / def-use / must| F0_V8
F0_O1 -->|value / def-use / must| F0_V9
F0_O2 -->|value / def-use / must| F0_V10
F0_V2 -->|value / def-use / must| F0_O1
F0_V3 -->|value / def-use / must| F0_O2
F0_V4 -->|value / def-use / must| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **7**; nodes: **6**; edges: **6**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V2(("stack_pointer_relay / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 entryPointOrigin;
F1_O1["stack_pointer_relay / O1 CALL<br/>ram:0xa20c00<br/>inputs 0xa20d00:8, RCX"]
F2_V1(["stack_relay_leaf_writer / V1 SSA output<br/>u_a20e00:8<br/>def O1"])
F2_V2(["stack_relay_leaf_writer / V2 local entry<br/>RCX"])
class F2_V2 entryPoint;
F2_O1["stack_relay_leaf_writer / O1 INT_ADD<br/>ram:0xa20d00<br/>writes u_a20e00:8<br/>inputs RCX, 0x8:8"]
F2_O2["stack_relay_leaf_writer / O2 STORE<br/>ram:0xa20d01<br/>inputs 0x1:8, u_a20e00:8, 0x6b:4"]
class F2_O2 loadStoreOperation;
F1_V2 -->|value / def-use / must| F1_O1
F1_V2 -.->|call input / may / call chain stack_pointer_relay@ram:10619904/g:2/call:10619904:0| F2_V2
F1_O1 -.->|call input / may / call chain stack_pointer_relay@ram:10619904/g:2/call:10619904:0| F2_V2
F2_V1 -->|address / must / call chain stack_pointer_relay@ram:10619904/g:2/call:10619904:0| F2_O2
F2_V2 -->|value / def-use / must / call chain stack_pointer_relay@ram:10619904/g:2/call:10619904:0| F2_O1
F2_O1 -->|value / def-use / must / call chain stack_pointer_relay@ram:10619904/g:2/call:10619904:0| F2_V1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 3: stack_relay_leaf_writer / V2 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **13**; nodes: **11**; edges: **10**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["stack_object_relay_owner / V2 SSA output<br/>RSP<br/>def O1"])
F0_V3(["stack_object_relay_owner / V3 SSA output<br/>u_a20c00:8<br/>def O2"])
F0_V4(["stack_object_relay_owner / V4 SSA output<br/>RCX<br/>def O3"])
F0_V8(["stack_object_relay_owner / V8 local entry<br/>RSP"])
class F0_V8 entryPoint;
F0_V9(["stack_object_relay_owner / V9 constant<br/>0x38:8<br/>0x38"])
class F0_V9 constantValue;
F0_V10(["stack_object_relay_owner / V10 constant<br/>0x18:8<br/>0x18"])
class F0_V10 constantValue;
F0_O1["stack_object_relay_owner / O1 INT_SUB<br/>ram:0xa20b00<br/>writes RSP<br/>inputs RSP, 0x38:8"]
F0_O2["stack_object_relay_owner / O2 INT_ADD<br/>ram:0xa20b01<br/>writes u_a20c00:8<br/>inputs RSP, 0x18:8"]
F0_O3["stack_object_relay_owner / O3 COPY<br/>ram:0xa20b02<br/>writes RCX<br/>inputs u_a20c00:8"]
F1_V2(["stack_pointer_relay / V2 local entry<br/>RCX"])
class F1_V2 entryPoint;
F2_V2(("stack_relay_leaf_writer / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F2_V2 entryPointOrigin;
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F1_V2 -.->|call input / may| F0_V4
F0_O1 -->|value / def-use / must| F0_V8
F0_O1 -->|value / def-use / must| F0_V9
F0_O2 -->|value / def-use / must| F0_V10
F0_V2 -->|value / def-use / must| F0_O1
F0_V3 -->|value / def-use / must| F0_O2
F0_V4 -->|value / def-use / must| F0_O3
F2_V2 -.->|call input / may| F1_V2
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
F2_V1(["stack_relay_leaf_writer / V1 SSA output<br/>u_a20e00:8<br/>def O1"])
F2_V2(("stack_relay_leaf_writer / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F2_V2 entryPointOrigin;
F2_O1["stack_relay_leaf_writer / O1 INT_ADD<br/>ram:0xa20d00<br/>writes u_a20e00:8<br/>inputs RCX, 0x8:8"]
F2_O2["stack_relay_leaf_writer / O2 STORE<br/>ram:0xa20d01<br/>inputs 0x1:8, u_a20e00:8, 0x6b:4"]
class F2_O2 loadStoreOperation;
F2_V1 -->|address / must| F2_O2
F2_V2 -->|value / def-use / must| F2_O1
F2_O1 -->|value / def-use / must| F2_V1
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

