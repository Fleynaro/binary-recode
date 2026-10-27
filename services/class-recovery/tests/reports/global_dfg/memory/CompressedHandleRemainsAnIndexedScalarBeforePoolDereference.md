# Global DFG Integration Report: CompressedHandleRemainsAnIndexedScalarBeforePoolDereference

A four-byte compressed handle is zero-extended, scaled by the fixed pool-entry stride, combined with a separate pool base, and dereferenced at +0x10. The index retains the affine slot equation rather than flattening the handle into a pointer or object displacement.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["compressed_handle_reader<br/>ram:0xa44000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-75a959d6304a739821e6d539f42ddcb60add40168a02a7ca374e0708acb149a3` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| compressed_handle_reader | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| compressed_handle_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| compressed_handle_reader | ram:0xa44000 | 1 | 9 | 14 | 0 | 2 | yes |

## Query observations

- The handle-to-pool route preserves the scale as an index and the payload as a child field.

## Function compressed_handle_reader

Entry: ram:0xa44000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct HandleOwner { unsigned int compressed_child; };
struct PoolEntry { unsigned char reserved[0x10]; unsigned int payload; };
unsigned int read_handle(HandleOwner *p, PoolEntry *pool) {
    unsigned int handle = p->compressed_child;
    return pool[handle].payload;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa44000 | 0 | INT_ADD | u_a44100:8 | RCX, 0x8:8 |
| ram:0xa44000 | 1 | LOAD | u_a44108:4 | 0x1:8, u_a44100:8 |
| ram:0xa44000 | 2 | INT_ZEXT | u_a44110:8 | u_a44108:4 |
| ram:0xa44000 | 3 | INT_MULT | u_a44118:8 | u_a44110:8, 0x10:8 |
| ram:0xa44000 | 4 | INT_ADD | u_a44120:8 | RDX, u_a44118:8 |
| ram:0xa44000 | 5 | INT_ADD | u_a44128:8 | u_a44120:8, 0x10:8 |
| ram:0xa44000 | 6 | LOAD | u_a44130:4 | 0x1:8, u_a44128:8 |
| ram:0xa44000 | 7 | COPY | register:0x0:4 | u_a44130:4 |
| ram:0xa44000 | 8 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa44000 … ram:0xa44000\nops=9"]
F0_ENTRY -->|entry e1| F0_B1
class F0_ENTRY entryPoint;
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
F0_V8["V8 SSA output\nregister:0x0:4"]
F0_V9["V9 local entry\nRCX"]
class F0_V9 entryPoint;
F0_V10["V10 constant\n0x8:8\n0x8"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x1:8\n0x1"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x10:8\n0x10"]
class F0_V12 constantValue;
F0_V13["V13 local entry\nRDX"]
class F0_V13 entryPoint;
F0_V14["V14 constant\n0x0:8\n0x0"]
class F0_V14 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_ZEXT\nB1"]
F0_O4["O4 INT_MULT\nB1"]
F0_O5["O5 INT_ADD\nB1"]
F0_O6["O6 INT_ADD\nB1"]
F0_O7["O7 LOAD\nB1"]
class F0_O7 loadStoreOperation;
F0_O8["O8 COPY\nB1"]
F0_O9["O9 RETURN\nB1"]
F0_V9 -->|input 0| F0_O1
F0_V10 -->|input 1| F0_O1
F0_V11 -->|input 0| F0_O2
F0_O1 -->|writes u_a44100:8 / input 1| F0_O2
F0_O2 -->|writes u_a44108:4 / input 0| F0_O3
F0_O3 -->|writes u_a44110:8 / input 0| F0_O4
F0_V12 -->|input 1| F0_O4
F0_V13 -->|input 0| F0_O5
F0_O4 -->|writes u_a44118:8 / input 1| F0_O5
F0_O5 -->|writes u_a44120:8 / input 0| F0_O6
F0_V12 -->|input 1| F0_O6
F0_V11 -->|input 0| F0_O7
F0_O6 -->|writes u_a44128:8 / input 1| F0_O7
F0_O7 -->|writes u_a44130:4 / input 0| F0_O8
F0_O8 -->|writes register:0x0:4| F0_V8
F0_V14 -->|input 0| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa44000 + 0 | INT_ADD | V9, V10 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa44000 + 1 | LOAD | V11, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa44000 + 2 | INT_ZEXT | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xa44000 + 3 | INT_MULT | V3, V12 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xa44000 + 4 | INT_ADD | V13, V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0xa44000 + 5 | INT_ADD | V5, V12 | V6 | true | exact under CFG |
| O7 | B1 | ram:0xa44000 + 6 | LOAD | V11, V6 | V7 | true | exact under CFG |
| O8 | B1 | ram:0xa44000 + 7 | COPY | V7 | V8 | true | exact under CFG |
| O9 | B1 | ram:0xa44000 + 8 | RETURN | V14 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a44100:8 | O1 | — |  | yes |
| V2 | SSA output | u_a44108:4 | O2 | — |  | yes |
| V3 | SSA output | u_a44110:8 | O3 | — |  | yes |
| V4 | SSA output | u_a44118:8 | O4 | — |  | yes |
| V5 | SSA output | u_a44120:8 | O5 | — |  | yes |
| V6 | SSA output | u_a44128:8 | O6 | — |  | yes |
| V7 | SSA output | u_a44130:4 | O7 | — |  | yes |
| V8 | SSA output | register:0x0:4 | O8 | — |  | yes |
| V9 | local entry | RCX | — | — |  | yes |
| V10 | constant | 0x8:8 | — | 0x8 |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0x10:8 | — | 0x10 |  | yes |
| V13 | local entry | RDX | — | — |  | yes |
| V14 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_a44100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ZEXT input[0] | V2 | u_a44108:4 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_MULT input[0] | V3 | u_a44110:8 |
| RDX (register offset 0x10, 8 bytes) | O5 INT_ADD input[0] | V13 | RDX (register offset 0x10, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O5 INT_ADD input[1] | V4 | u_a44118:8 |
| RDX (register offset 0x10, 8 bytes) | O6 INT_ADD input[0] | V5 | u_a44120:8 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V5 | u_a44120:8 |
| RDX (register offset 0x10, 8 bytes) | O7 LOAD input[1] | V6 | u_a44128:8 |
| RCX (register offset 0x8, 8 bytes) | O7 LOAD input[1] | V6 | u_a44128:8 |
| RDX (register offset 0x10, 8 bytes) | O8 COPY input[0] | V7 | u_a44130:4 |
| RCX (register offset 0x8, 8 bytes) | O8 COPY input[0] | V7 | u_a44130:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O7 | LOAD | V6 | V7 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: compressed_handle_reader / V2 SSA output / u_a44108:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["compressed_handle_reader / V1 SSA output<br/>u_a44100:8<br/>def O1"])
F0_V2(("compressed_handle_reader / V2 SSA output<br/>u_a44108:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V9(["compressed_handle_reader / V9 local entry<br/>RCX"])
class F0_V9 entryPoint;
F0_V10(["compressed_handle_reader / V10 constant<br/>0x8:8<br/>0x8"])
class F0_V10 constantValue;
F0_V11(["compressed_handle_reader / V11 constant<br/>0x1:8<br/>0x1"])
class F0_V11 constantValue;
F0_O1["compressed_handle_reader / O1 INT_ADD<br/>ram:0xa44000<br/>writes u_a44100:8<br/>inputs RCX, 0x8:8"]
F0_O2["compressed_handle_reader / O2 LOAD<br/>ram:0xa44000<br/>writes u_a44108:4<br/>inputs 0x1:8, u_a44100:8"]
class F0_O2 loadStoreOperation;
F0_O2 -->|address / must| F0_V1
F0_O1 -->|value / def-use / must| F0_V9
F0_O1 -->|value / def-use / must| F0_V10
F0_O2 -->|value / def-use / must| F0_V11
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **13**; nodes: **13**; edges: **12**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("compressed_handle_reader / V2 SSA output<br/>u_a44108:4<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V3(["compressed_handle_reader / V3 SSA output<br/>u_a44110:8<br/>def O3"])
F0_V4(["compressed_handle_reader / V4 SSA output<br/>u_a44118:8<br/>def O4"])
F0_V5(["compressed_handle_reader / V5 SSA output<br/>u_a44120:8<br/>def O5"])
F0_V6(["compressed_handle_reader / V6 SSA output<br/>u_a44128:8<br/>def O6"])
F0_V7(["compressed_handle_reader / V7 SSA output<br/>u_a44130:4<br/>def O7"])
F0_V8(["compressed_handle_reader / V8 SSA output<br/>register:0x0:4<br/>def O8"])
F0_O3["compressed_handle_reader / O3 INT_ZEXT<br/>ram:0xa44000<br/>writes u_a44110:8<br/>inputs u_a44108:4"]
F0_O4["compressed_handle_reader / O4 INT_MULT<br/>ram:0xa44000<br/>writes u_a44118:8<br/>inputs u_a44110:8, 0x10:8"]
F0_O5["compressed_handle_reader / O5 INT_ADD<br/>ram:0xa44000<br/>writes u_a44120:8<br/>inputs RDX, u_a44118:8"]
F0_O6["compressed_handle_reader / O6 INT_ADD<br/>ram:0xa44000<br/>writes u_a44128:8<br/>inputs u_a44120:8, 0x10:8"]
F0_O7["compressed_handle_reader / O7 LOAD<br/>ram:0xa44000<br/>writes u_a44130:4<br/>inputs 0x1:8, u_a44128:8"]
class F0_O7 loadStoreOperation;
F0_O8["compressed_handle_reader / O8 COPY<br/>ram:0xa44000<br/>writes register:0x0:4<br/>inputs u_a44130:4"]
F0_V2 -->|value / def-use / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O4
F0_V4 -->|value / def-use / must| F0_O5
F0_V5 -->|value / def-use / must| F0_O6
F0_V6 -->|address / must| F0_O7
F0_V7 -->|value / def-use / must| F0_O8
F0_O3 -->|value / def-use / must| F0_V3
F0_O4 -->|value / def-use / must| F0_V4
F0_O5 -->|value / def-use / must| F0_V5
F0_O6 -->|value / def-use / must| F0_V6
F0_O7 -->|value / def-use / must| F0_V7
F0_O8 -->|value / def-use / must| F0_V8
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: compressed_handle_reader / V2 / u_a44108:4 / selected bits [0,32)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["compressed_handle_reader / V2 SSA output<br/>u_a44108:4<br/>def O2<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_FRONTIER0(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: compressed_handle_reader / V2 SSA output<br/>u_a44108:4<br/>def O2<br/>selected bits: [0,32&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,32&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by compressed_handle_reader / O2 LOAD<br/>ram:0xa44000<br/>writes u_a44108:4<br/>inputs 0x1:8, u_a44100:8| VF0_B_FRONTIER0
VF0_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF0_B_STOP0
class VF0_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_B_FRONTIER0 flowFrontier;
class VF0_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **5**; transitions: **4**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N1(["compressed_handle_reader / V2 SSA output<br/>u_a44108:4<br/>def O2<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_N0(["compressed_handle_reader / V3 SSA output<br/>u_a44110:8<br/>def O3<br/>selected bits [0,32&#41;"])
VF0_F_N2(["compressed_handle_reader / V4 SSA output<br/>u_a44118:8<br/>def O4<br/>selected bits [0,64&#41;"])
VF0_F_N3(["compressed_handle_reader / V5 SSA output<br/>u_a44120:8<br/>def O5<br/>selected bits [0,64&#41;"])
VF0_F_N4(["compressed_handle_reader / V6 SSA output<br/>u_a44128:8<br/>def O6<br/>selected bits [0,64&#41;"])
VF0_F_N1 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ZEXT / role payload / INT_ZEXT preserves low bits / witnessed by compressed_handle_reader / O3 INT_ZEXT<br/>ram:0xa44000<br/>writes u_a44110:8<br/>inputs u_a44108:4| VF0_F_N0
VF0_F_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,64&#41; / INT_MULT / role payload / INT_MULT computes result bits from the selected input / conservative support / witnessed by compressed_handle_reader / O4 INT_MULT<br/>ram:0xa44000<br/>writes u_a44118:8<br/>inputs u_a44110:8, 0x10:8| VF0_F_N2
VF0_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by compressed_handle_reader / O5 INT_ADD<br/>ram:0xa44000<br/>writes u_a44120:8<br/>inputs RDX, u_a44118:8| VF0_F_N3
VF0_F_N3 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by compressed_handle_reader / O6 INT_ADD<br/>ram:0xa44000<br/>writes u_a44128:8<br/>inputs u_a44120:8, 0x10:8| VF0_F_N4
class VF0_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 2: compressed_handle_reader / V3 / u_a44110:8 / selected bits [32,64)

#### Backward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **1**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N0(["compressed_handle_reader / V3 SSA output<br/>u_a44110:8<br/>def O3<br/>selected bits [32,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_FRONTIER0(["Literal/architectural constant source"])
VF1_B_N0 -->|constant fill / source bits none to destination bits &#91;32,64&#41; / INT_ZEXT / role payload / fill value 0 / INT_ZEXT fills selected high bits with zero / witnessed by compressed_handle_reader / O3 INT_ZEXT<br/>ram:0xa44000<br/>writes u_a44110:8<br/>inputs u_a44108:4| VF1_B_FRONTIER0
class VF1_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_B_FRONTIER0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **4**; transitions: **3**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N1(["compressed_handle_reader / V3 SSA output<br/>u_a44110:8<br/>def O3<br/>selected bits [32,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_F_N0(["compressed_handle_reader / V4 SSA output<br/>u_a44118:8<br/>def O4<br/>selected bits [0,64&#41;"])
VF1_F_N2(["compressed_handle_reader / V5 SSA output<br/>u_a44120:8<br/>def O5<br/>selected bits [0,64&#41;"])
VF1_F_N3(["compressed_handle_reader / V6 SSA output<br/>u_a44128:8<br/>def O6<br/>selected bits [0,64&#41;"])
VF1_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;32,64&#41; to destination bits &#91;0,64&#41; / INT_MULT / role payload / INT_MULT computes result bits from the selected input / conservative support / witnessed by compressed_handle_reader / O4 INT_MULT<br/>ram:0xa44000<br/>writes u_a44118:8<br/>inputs u_a44110:8, 0x10:8| VF1_F_N0
VF1_F_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by compressed_handle_reader / O5 INT_ADD<br/>ram:0xa44000<br/>writes u_a44120:8<br/>inputs RDX, u_a44118:8| VF1_F_N2
VF1_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by compressed_handle_reader / O6 INT_ADD<br/>ram:0xa44000<br/>writes u_a44128:8<br/>inputs u_a44120:8, 0x10:8| VF1_F_N3
class VF1_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

