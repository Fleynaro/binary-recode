# Global DFG Integration Report: PackedSignExtensionProjectsToSourceSignBit

The upper byte selected from a sign-extended one-byte LOAD depends on its original sign bit. The model projects the consumed source bit back to physical memory while retaining the one-to-many sign-extension relation as conservative support rather than bit equality.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["packed_sign_extension_reader<br/>ram:0x821c00"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-39fe7f5bb5e882759120ece393847597105f432e0ddd7053acbefa3665025e7e` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| packed_sign_extension_reader | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| packed_sign_extension_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| packed_sign_extension_reader | ram:0x821c00 | 1 | 9 | 14 | 0 | 1 | yes |

## Query observations

No interprocedural query was required for this report.


## Function packed_sign_extension_reader

Entry: ram:0x821c00; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
int read_signed_extension_bits(const unsigned char *p) {
    signed char raw = *(const signed char *)((const char *)p + 0x38);
    unsigned int extended = (unsigned int)(int)raw;
    return (extended >> 8) & 0xff;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x821c00 | 0 | INT_ADD | u_821d00:8 | RCX, 0x38:8 |
| ram:0x821c00 | 1 | LOAD | u_821d08:1 | 0x1:8, u_821d00:8 |
| ram:0x821c00 | 2 | INT_SEXT | u_821d10:4 | u_821d08:1 |
| ram:0x821c00 | 3 | INT_RIGHT | u_821d18:4 | u_821d10:4, 0x8:4 |
| ram:0x821c00 | 4 | INT_AND | u_821d20:4 | u_821d18:4, 0xff:4 |
| ram:0x821c00 | 5 | INT_ADD | u_821d28:4 | u_821d20:4, 0x1:4 |
| ram:0x821c00 | 6 | INT_ZEXT | u_821d30:8 | u_821d28:4 |
| ram:0x821c00 | 7 | COPY | RAX | u_821d30:8 |
| ram:0x821c00 | 8 | RETURN | — | RAX |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x821c00 … ram:0x821c00\nops=9"]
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
F0_V9["V9 local entry\nRCX"]
class F0_V9 entryPoint;
F0_V10["V10 constant\n0x38:8\n0x38"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x1:8\n0x1"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x8:4\n0x8"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0xff:4\n0xff"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x1:4\n0x1"]
class F0_V14 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_SEXT\nB1"]
F0_O4["O4 INT_RIGHT\nB1"]
F0_O5["O5 INT_AND\nB1"]
F0_O6["O6 INT_ADD\nB1"]
F0_O7["O7 INT_ZEXT\nB1"]
F0_O8["O8 COPY\nB1"]
F0_O9["O9 RETURN\nB1"]
F0_V9 -->|input 0| F0_O1
F0_V10 -->|input 1| F0_O1
F0_V11 -->|input 0| F0_O2
F0_O1 -->|writes u_821d00:8 / input 1| F0_O2
F0_O2 -->|writes u_821d08:1 / input 0| F0_O3
F0_O3 -->|writes u_821d10:4 / input 0| F0_O4
F0_V12 -->|input 1| F0_O4
F0_O4 -->|writes u_821d18:4 / input 0| F0_O5
F0_V13 -->|input 1| F0_O5
F0_O5 -->|writes u_821d20:4 / input 0| F0_O6
F0_V14 -->|input 1| F0_O6
F0_O6 -->|writes u_821d28:4 / input 0| F0_O7
F0_O7 -->|writes u_821d30:8 / input 0| F0_O8
F0_O8 -->|writes RAX / input 0| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x821c00 + 0 | INT_ADD | V9, V10 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x821c00 + 1 | LOAD | V11, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x821c00 + 2 | INT_SEXT | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x821c00 + 3 | INT_RIGHT | V3, V12 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x821c00 + 4 | INT_AND | V4, V13 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x821c00 + 5 | INT_ADD | V5, V14 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x821c00 + 6 | INT_ZEXT | V6 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x821c00 + 7 | COPY | V7 | V8 | true | exact under CFG |
| O9 | B1 | ram:0x821c00 + 8 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_821d00:8 | O1 | — |  | yes |
| V2 | SSA output | u_821d08:1 | O2 | — |  | yes |
| V3 | SSA output | u_821d10:4 | O3 | — |  | yes |
| V4 | SSA output | u_821d18:4 | O4 | — |  | yes |
| V5 | SSA output | u_821d20:4 | O5 | — |  | yes |
| V6 | SSA output | u_821d28:4 | O6 | — |  | yes |
| V7 | SSA output | u_821d30:8 | O7 | — |  | yes |
| V8 | SSA output | RAX | O8 | — |  | yes |
| V9 | local entry | RCX | — | — |  | yes |
| V10 | constant | 0x38:8 | — | 0x38 |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0x8:4 | — | 0x8 |  | yes |
| V13 | constant | 0xff:4 | — | 0xff |  | yes |
| V14 | constant | 0x1:4 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_821d00:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_SEXT input[0] | V2 | u_821d08:1 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_RIGHT input[0] | V3 | u_821d10:4 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_AND input[0] | V4 | u_821d18:4 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V5 | u_821d20:4 |
| RCX (register offset 0x8, 8 bytes) | O7 INT_ZEXT input[0] | V6 | u_821d28:4 |
| RCX (register offset 0x8, 8 bytes) | O8 COPY input[0] | V7 | u_821d30:8 |
| RCX (register offset 0x8, 8 bytes) | O9 RETURN input[0] | V8 | RAX (register offset 0x0, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 1 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: packed_sign_extension_reader / V2 SSA output / u_821d08:1

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["packed_sign_extension_reader / V1 SSA output<br/>u_821d00:8<br/>def O1"])
F0_V2(("packed_sign_extension_reader / V2 SSA output<br/>u_821d08:1<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V9(["packed_sign_extension_reader / V9 local entry<br/>RCX"])
class F0_V9 entryPoint;
F0_V10(["packed_sign_extension_reader / V10 constant<br/>0x38:8<br/>0x38"])
class F0_V10 constantValue;
F0_V11(["packed_sign_extension_reader / V11 constant<br/>0x1:8<br/>0x1"])
class F0_V11 constantValue;
F0_O1["packed_sign_extension_reader / O1 INT_ADD<br/>ram:0x821c00<br/>writes u_821d00:8<br/>inputs RCX, 0x38:8"]
F0_O2["packed_sign_extension_reader / O2 LOAD<br/>ram:0x821c00<br/>writes u_821d08:1<br/>inputs 0x1:8, u_821d00:8"]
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

Completeness: **complete**; reason: `none`; traversed states: **14**; nodes: **14**; edges: **13**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("packed_sign_extension_reader / V2 SSA output<br/>u_821d08:1<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V3(["packed_sign_extension_reader / V3 SSA output<br/>u_821d10:4<br/>def O3"])
F0_V4(["packed_sign_extension_reader / V4 SSA output<br/>u_821d18:4<br/>def O4"])
F0_V5(["packed_sign_extension_reader / V5 SSA output<br/>u_821d20:4<br/>def O5"])
F0_V6(["packed_sign_extension_reader / V6 SSA output<br/>u_821d28:4<br/>def O6"])
F0_V7(["packed_sign_extension_reader / V7 SSA output<br/>u_821d30:8<br/>def O7"])
F0_V8(["packed_sign_extension_reader / V8 SSA output<br/>RAX<br/>def O8"])
F0_O3["packed_sign_extension_reader / O3 INT_SEXT<br/>ram:0x821c00<br/>writes u_821d10:4<br/>inputs u_821d08:1"]
F0_O4["packed_sign_extension_reader / O4 INT_RIGHT<br/>ram:0x821c00<br/>writes u_821d18:4<br/>inputs u_821d10:4, 0x8:4"]
F0_O5["packed_sign_extension_reader / O5 INT_AND<br/>ram:0x821c00<br/>writes u_821d20:4<br/>inputs u_821d18:4, 0xff:4"]
F0_O6["packed_sign_extension_reader / O6 INT_ADD<br/>ram:0x821c00<br/>writes u_821d28:4<br/>inputs u_821d20:4, 0x1:4"]
F0_O7["packed_sign_extension_reader / O7 INT_ZEXT<br/>ram:0x821c00<br/>writes u_821d30:8<br/>inputs u_821d28:4"]
F0_O8["packed_sign_extension_reader / O8 COPY<br/>ram:0x821c00<br/>writes RAX<br/>inputs u_821d30:8"]
F0_O9["packed_sign_extension_reader / O9 RETURN<br/>ram:0x821c00<br/>inputs RAX"]
F0_V2 -->|value / def-use / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O4
F0_V4 -->|value / def-use / must| F0_O5
F0_V5 -->|value / def-use / must| F0_O6
F0_V6 -->|value / def-use / must| F0_O7
F0_V7 -->|value / def-use / must| F0_O8
F0_V8 -->|value / def-use / must| F0_O9
F0_O3 -->|value / def-use / must| F0_V3
F0_O4 -->|value / def-use / must| F0_V4
F0_O5 -->|value / def-use / must| F0_V5
F0_O6 -->|value / def-use / must| F0_V6
F0_O7 -->|value / def-use / must| F0_V7
F0_O8 -->|value / def-use / must| F0_V8
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: packed_sign_extension_reader / V2 / u_821d08:1 / selected bits [0,8)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["packed_sign_extension_reader / V2 SSA output<br/>u_821d08:1<br/>def O2<br/>selected bits [0,8&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_FRONTIER0(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: packed_sign_extension_reader / V2 SSA output<br/>u_821d08:1<br/>def O2<br/>selected bits: [0,8&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,8&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by packed_sign_extension_reader / O2 LOAD<br/>ram:0x821c00<br/>writes u_821d08:1<br/>inputs 0x1:8, u_821d00:8| VF0_B_FRONTIER0
VF0_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF0_B_STOP0
class VF0_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_B_FRONTIER0 flowFrontier;
class VF0_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **8**; transitions: **7**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N1(["packed_sign_extension_reader / V2 SSA output<br/>u_821d08:1<br/>def O2<br/>selected bits [0,8&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_N3(["packed_sign_extension_reader / V2 SSA output<br/>u_821d08:1<br/>def O2<br/>selected bits [7,8&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_F_N0(["packed_sign_extension_reader / V3 SSA output<br/>u_821d10:4<br/>def O3<br/>selected bits [0,8&#41;"])
VF0_F_N2(["packed_sign_extension_reader / V3 SSA output<br/>u_821d10:4<br/>def O3<br/>selected bits [8,32&#41;"])
VF0_F_N4(["packed_sign_extension_reader / V4 SSA output<br/>u_821d18:4<br/>def O4<br/>selected bits [0,24&#41;"])
VF0_F_N6(["packed_sign_extension_reader / V4 SSA output<br/>u_821d18:4<br/>def O4<br/>selected bits [0,8&#41;"])
VF0_F_N5(["packed_sign_extension_reader / V5 SSA output<br/>u_821d20:4<br/>def O5<br/>selected bits [0,8&#41;"])
VF0_F_N7(["packed_sign_extension_reader / V6 SSA output<br/>u_821d28:4<br/>def O6<br/>selected bits [0,32&#41;"])
VF0_F_N8(["packed_sign_extension_reader / V7 SSA output<br/>u_821d30:8<br/>def O7<br/>selected bits [0,32&#41;"])
VF0_F_N9(["packed_sign_extension_reader / V8 SSA output<br/>RAX<br/>def O8<br/>selected bits [0,32&#41;"])
VF0_F_N1 -->|exact identity / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / INT_SEXT / role payload / INT_SEXT preserves low bits / witnessed by packed_sign_extension_reader / O3 INT_SEXT<br/>ram:0x821c00<br/>writes u_821d10:4<br/>inputs u_821d08:1| VF0_F_N0
VF0_F_N3 -.->|sign-bit replication / source bits &#91;7,8&#41; to destination bits &#91;8,32&#41; / INT_SEXT / role payload / INT_SEXT replicates the source sign bit / conservative support / witnessed by packed_sign_extension_reader / O3 INT_SEXT<br/>ram:0x821c00<br/>writes u_821d10:4<br/>inputs u_821d08:1| VF0_F_N2
VF0_F_N2 -->|extract/compose / source bits &#91;8,32&#41; to destination bits &#91;0,24&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by packed_sign_extension_reader / O4 INT_RIGHT<br/>ram:0x821c00<br/>writes u_821d18:4<br/>inputs u_821d10:4, 0x8:4| VF0_F_N4
VF0_F_N6 -->|exact identity / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by packed_sign_extension_reader / O5 INT_AND<br/>ram:0x821c00<br/>writes u_821d20:4<br/>inputs u_821d18:4, 0xff:4| VF0_F_N5
VF0_F_N5 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,8&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by packed_sign_extension_reader / O6 INT_ADD<br/>ram:0x821c00<br/>writes u_821d28:4<br/>inputs u_821d20:4, 0x1:4| VF0_F_N7
VF0_F_N7 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ZEXT / role payload / INT_ZEXT preserves low bits / witnessed by packed_sign_extension_reader / O7 INT_ZEXT<br/>ram:0x821c00<br/>writes u_821d30:8<br/>inputs u_821d28:4| VF0_F_N8
VF0_F_N8 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / COPY / role payload / COPY / witnessed by packed_sign_extension_reader / O8 COPY<br/>ram:0x821c00<br/>writes RAX<br/>inputs u_821d30:8| VF0_F_N9
class VF0_F_N1 valueFlowOrigin;
class VF0_F_N3 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 2: packed_sign_extension_reader / V3 / u_821d10:4 / selected bits [8,32)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **2**; transitions: **2**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N1(["packed_sign_extension_reader / V2 SSA output<br/>u_821d08:1<br/>def O2<br/>selected bits [7,8&#41;"])
VF1_B_N0(["packed_sign_extension_reader / V3 SSA output<br/>u_821d10:4<br/>def O3<br/>selected bits [8,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_FRONTIER1(["External or unresolved source frontier"])
VF1_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: packed_sign_extension_reader / V3 SSA output<br/>u_821d10:4<br/>def O3<br/>selected bits: [8,32&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF1_B_N0 -.->|sign-bit replication / source bits &#91;7,8&#41; to destination bits &#91;8,32&#41; / INT_SEXT / role payload / INT_SEXT high bits depend on the source sign bit / conservative support / witnessed by packed_sign_extension_reader / O3 INT_SEXT<br/>ram:0x821c00<br/>writes u_821d10:4<br/>inputs u_821d08:1| VF1_B_N1
VF1_B_N1 -.->|unresolved dependency / source bits none to destination bits &#91;7,8&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by packed_sign_extension_reader / O2 LOAD<br/>ram:0x821c00<br/>writes u_821d08:1<br/>inputs 0x1:8, u_821d00:8| VF1_B_FRONTIER1
VF1_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF1_B_STOP0
class VF1_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_B_FRONTIER1 flowFrontier;
class VF1_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **6**; transitions: **5**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N1(["packed_sign_extension_reader / V3 SSA output<br/>u_821d10:4<br/>def O3<br/>selected bits [8,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_F_N0(["packed_sign_extension_reader / V4 SSA output<br/>u_821d18:4<br/>def O4<br/>selected bits [0,24&#41;"])
VF1_F_N3(["packed_sign_extension_reader / V4 SSA output<br/>u_821d18:4<br/>def O4<br/>selected bits [0,8&#41;"])
VF1_F_N2(["packed_sign_extension_reader / V5 SSA output<br/>u_821d20:4<br/>def O5<br/>selected bits [0,8&#41;"])
VF1_F_N4(["packed_sign_extension_reader / V6 SSA output<br/>u_821d28:4<br/>def O6<br/>selected bits [0,32&#41;"])
VF1_F_N5(["packed_sign_extension_reader / V7 SSA output<br/>u_821d30:8<br/>def O7<br/>selected bits [0,32&#41;"])
VF1_F_N6(["packed_sign_extension_reader / V8 SSA output<br/>RAX<br/>def O8<br/>selected bits [0,32&#41;"])
VF1_F_N1 -->|extract/compose / source bits &#91;8,32&#41; to destination bits &#91;0,24&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by packed_sign_extension_reader / O4 INT_RIGHT<br/>ram:0x821c00<br/>writes u_821d18:4<br/>inputs u_821d10:4, 0x8:4| VF1_F_N0
VF1_F_N3 -->|exact identity / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by packed_sign_extension_reader / O5 INT_AND<br/>ram:0x821c00<br/>writes u_821d20:4<br/>inputs u_821d18:4, 0xff:4| VF1_F_N2
VF1_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,8&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by packed_sign_extension_reader / O6 INT_ADD<br/>ram:0x821c00<br/>writes u_821d28:4<br/>inputs u_821d20:4, 0x1:4| VF1_F_N4
VF1_F_N4 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ZEXT / role payload / INT_ZEXT preserves low bits / witnessed by packed_sign_extension_reader / O7 INT_ZEXT<br/>ram:0x821c00<br/>writes u_821d30:8<br/>inputs u_821d28:4| VF1_F_N5
VF1_F_N5 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / COPY / role payload / COPY / witnessed by packed_sign_extension_reader / O8 COPY<br/>ram:0x821c00<br/>writes RAX<br/>inputs u_821d30:8| VF1_F_N6
class VF1_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

