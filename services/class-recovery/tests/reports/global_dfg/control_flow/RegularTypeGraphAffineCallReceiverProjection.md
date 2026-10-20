# Global DFG Integration Report: RegularTypeGraphAffineCallReceiverProjection

The caller selects an element using `base + index * 0x20`, copies that computed pointer into RCX, and invokes a helper that reads four bytes at receiver offset +0x08. The semantic index must expose the caller-relative field equation while keeping the arithmetic dependency distinct from value identity.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["affine_receiver_indexed_caller<br/>ram:0x9e0000"])
CALL_F1(["affine_receiver_field_reader<br/>ram:0x9e1000"])
CALL_F0 -->|O5 at ram:0x9e0004 / direct| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-35c9eeab79831ab84d4e867aad9cd8985053c56736140147d072e889e656eec0` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| affine_receiver_indexed_caller | none | no | none |
| affine_receiver_field_reader | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| affine_receiver_indexed_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| affine_receiver_field_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| affine_receiver_indexed_caller | ram:0x9e0000 | 2 | 6 | 11 | 1 | 1 | yes |
| affine_receiver_field_reader | ram:0x9e1000 | 1 | 3 | 6 | 0 | 1 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| affine_receiver_indexed_caller@ram:10354688/g:1/call:10354692:0 | affine_receiver_field_reader | `RCX` | No direct callee LOAD supplied | affine_receiver_indexed_caller SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function affine_receiver_indexed_caller

Entry: ram:0x9e0000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Record { unsigned int reserved; unsigned int marker; unsigned int payload; unsigned char tail[0x14]; };
void affine_receiver_indexed_caller(Record *base, unsigned int index) {
    (void)base->marker;
    affine_receiver_field_reader((Record *)((char *)base + index * 0x20));
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e0000 | 0 | INT_ADD | u_9e0100:8 | RCX, 0x4:8 |
| ram:0x9e0001 | 0 | LOAD | u_9e0108:4 | 0x1:8, u_9e0100:8 |
| ram:0x9e0002 | 0 | PTRADD | u_9e0110:8 | RCX, register:0x10:4, 0x20:8 |
| ram:0x9e0003 | 0 | COPY | RCX | u_9e0110:8 |
| ram:0x9e0004 | 0 | CALL | — | 0x9e1000:8 |
| ram:0x9e0005 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x9e0000 … ram:0x9e0004\nops=5"]
F0_B2["B2\nram:0x9e0005 … ram:0x9e0005\nops=1"]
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
F0_V2["V2 SSA output\nu_9e0108:4"]
F0_V4["V4 SSA output\nRCX"]
F0_V5["V5 local entry\nRCX"]
class F0_V5 entryPoint;
F0_V6["V6 constant\n0x4:8\n0x4"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x1:8\n0x1"]
class F0_V7 constantValue;
F0_V8["V8 local entry\nregister:0x10:4"]
class F0_V8 entryPoint;
F0_V9["V9 constant\n0x20:8\n0x20"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x9e1000:8\n0x9e1000"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x0:8\n0x0"]
class F0_V11 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 PTRADD\nB1"]
F0_O4["O4 COPY\nB1"]
F0_O5["O5 CALL\nB1"]
F0_O6["O6 RETURN\nB2"]
F0_V5 -->|input 0| F0_O1
F0_V6 -->|input 1| F0_O1
F0_V7 -->|input 0| F0_O2
F0_O1 -->|writes u_9e0100:8 / input 1| F0_O2
F0_O2 -->|writes u_9e0108:4| F0_V2
F0_V5 -->|input 0| F0_O3
F0_V8 -->|input 1| F0_O3
F0_V9 -->|input 2| F0_O3
F0_O3 -->|writes u_9e0110:8 / input 0| F0_O4
F0_O4 -->|writes RCX| F0_V4
F0_V10 -->|input 0| F0_O5
F0_V11 -->|input 0| F0_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x9e0000 + 0 | INT_ADD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x9e0001 + 0 | LOAD | V7, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x9e0002 + 0 | PTRADD | V5, V8, V9 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x9e0003 + 0 | COPY | V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x9e0004 + 0 | CALL | V10 | — | true | exact under CFG |
| O6 | B2 | ram:0x9e0005 + 0 | RETURN | V11 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_9e0100:8 | O1 | — |  | yes |
| V2 | SSA output | u_9e0108:4 | O2 | — |  | yes |
| V3 | SSA output | u_9e0110:8 | O3 | — |  | yes |
| V4 | SSA output | RCX | O4 | — |  | yes |
| V5 | local entry | RCX | — | — |  | yes |
| V6 | constant | 0x4:8 | — | 0x4 |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
| V8 | local entry | register:0x10:4 | — | — |  | yes |
| V9 | constant | 0x20:8 | — | 0x20 |  | yes |
| V10 | constant | 0x9e1000:8 | — | 0x9e1000 |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_9e0100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 PTRADD input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O3 PTRADD input[1] | V8 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O4 COPY input[0] | V3 | u_9e0110:8 |
| RCX (register offset 0x8, 8 bytes) | O4 COPY input[0] | V3 | u_9e0110:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | must read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| affine_receiver_indexed_caller@ram:10354688/g:1/call:10354692:0 | 0 | O5 | V10 | 0x9e1000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function affine_receiver_field_reader

Entry: ram:0x9e1000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int affine_receiver_field_reader(Record *receiver) {
    return receiver->payload;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e1000 | 0 | INT_ADD | u_9e1100:8 | RCX, 0x8:8 |
| ram:0x9e1001 | 0 | LOAD | u_9e1108:4 | 0x1:8, u_9e1100:8 |
| ram:0x9e1002 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x9e1000 … ram:0x9e1002\nops=3"]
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
F1_V2["V2 SSA output\nu_9e1108:4"]
F1_V3["V3 local entry\nRCX"]
class F1_V3 entryPoint;
F1_V4["V4 constant\n0x8:8\n0x8"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x1:8\n0x1"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 RETURN\nB1"]
F1_V3 -->|input 0| F1_O1
F1_V4 -->|input 1| F1_O1
F1_V5 -->|input 0| F1_O2
F1_O1 -->|writes u_9e1100:8 / input 1| F1_O2
F1_O2 -->|writes u_9e1108:4| F1_V2
F1_V6 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x9e1000 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x9e1001 + 0 | LOAD | V5, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x9e1002 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_9e1100:8 | O1 | — |  | yes |
| V2 | SSA output | u_9e1108:4 | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x8:8 | — | 0x8 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_9e1100:8 |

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
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: affine_receiver_field_reader / V3 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **11**; nodes: **8**; edges: **7**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V3(("affine_receiver_field_reader / V3 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V3 entryPointOrigin;
F0_V3(["affine_receiver_indexed_caller / V3 SSA output<br/>u_9e0110:8<br/>def O3"])
F0_V4(["affine_receiver_indexed_caller / V4 SSA output<br/>RCX<br/>def O4"])
F0_V5(["affine_receiver_indexed_caller / V5 local entry<br/>RCX"])
class F0_V5 entryPoint;
F0_V8(["affine_receiver_indexed_caller / V8 local entry<br/>register:0x10:4"])
class F0_V8 entryPoint;
F0_V9(["affine_receiver_indexed_caller / V9 constant<br/>0x20:8<br/>0x20"])
class F0_V9 constantValue;
F0_O3["affine_receiver_indexed_caller / O3 PTRADD<br/>ram:0x9e0002<br/>writes u_9e0110:8<br/>inputs RCX, register:0x10:4, 0x20:8"]
F0_O4["affine_receiver_indexed_caller / O4 COPY<br/>ram:0x9e0003<br/>writes RCX<br/>inputs u_9e0110:8"]
F0_O4 -->|value / def-use / must| F0_V3
F1_V3 -.->|call input / may| F0_V4
F0_O3 -->|value / def-use / must| F0_V5
F0_O3 -->|value / def-use / must| F0_V8
F0_O3 -->|value / def-use / must| F0_V9
F0_V3 -->|value / def-use / must| F0_O3
F0_V4 -->|value / def-use / must| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["affine_receiver_field_reader / V1 SSA output<br/>u_9e1100:8<br/>def O1"])
F1_V2(["affine_receiver_field_reader / V2 SSA output<br/>u_9e1108:4<br/>def O2"])
F1_V3(("affine_receiver_field_reader / V3 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V3 entryPointOrigin;
F1_O1["affine_receiver_field_reader / O1 INT_ADD<br/>ram:0x9e1000<br/>writes u_9e1100:8<br/>inputs RCX, 0x8:8"]
F1_O2["affine_receiver_field_reader / O2 LOAD<br/>ram:0x9e1001<br/>writes u_9e1108:4<br/>inputs 0x1:8, u_9e1100:8"]
class F1_O2 loadStoreOperation;
F1_V1 -->|address / must| F1_O2
F1_V3 -->|value / def-use / must| F1_O1
F1_O1 -->|value / def-use / must| F1_V1
F1_O2 -->|value / def-use / must| F1_V2
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
