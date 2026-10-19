# Global DFG Integration Report: SemanticXmmLaneClassRecovery

A packed field read selects the second 32-bit lane from a full XMM load, computes that lane, and writes the recomposed 128-bit value to another object offset.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["xmm_lane_round_trip<br/>ram:0x820000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-1c476efe05a7b8401373d527bc90de83334b19302cbb3a3c7f3c0f829514bcc1` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| xmm_lane_round_trip | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| xmm_lane_round_trip | ram:0x820000 | 1 | 8 | 14 | 0 | 2 | yes |

## Query observations

No interprocedural query was required for this report.


## Function xmm_lane_round_trip

Entry: ram:0x820000; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct PackedVector { float lane_0; float lane_1; float lane_2; float lane_3; };
void transform(PackedVector *source, PackedVector *destination) {
    PackedVector value = load_16_bytes(source);
    value.lane_1 = value.lane_1 * 2.0f;
    store_16_bytes(destination, value);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x820000 | 0 | INT_ADD | u_820010:8 | RCX, 0x20:8 |
| ram:0x820000 | 1 | LOAD | XMM0_vector | 0x1:8, u_820010:8 |
| ram:0x820000 | 2 | SUBPIECE | u_820040:4 | XMM0_vector, 0x4:4 |
| ram:0x820000 | 3 | FLOAT_MULT | u_820044:4 | u_820040:4, 0x40000000:4 |
| ram:0x820000 | 4 | INSERT | register:0x108:16 | XMM0_vector, u_820044:4, 0x20:4, 0x20:4 |
| ram:0x820000 | 5 | INT_ADD | u_820060:8 | RCX, 0x40:8 |
| ram:0x820000 | 6 | STORE | — | 0x1:8, u_820060:8, register:0x108:16 |
| ram:0x820000 | 7 | COPY | register:0x0:4 | u_820044:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x820000 … ram:0x820000\nops=8"]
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
F0_V7["V7 SSA output\nregister:0x0:4"]
F0_V8["V8 local entry\nRCX"]
class F0_V8 entryPoint;
F0_V9["V9 constant\n0x20:8\n0x20"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x1:8\n0x1"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x4:4\n0x4"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x40000000:4\n0x40000000"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x20:4\n0x20"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x40:8\n0x40"]
class F0_V14 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 SUBPIECE\nB1"]
F0_O4["O4 FLOAT_MULT\nB1"]
F0_O5["O5 INSERT\nB1"]
F0_O6["O6 INT_ADD\nB1"]
F0_O7["O7 STORE\nB1"]
class F0_O7 loadStoreOperation;
F0_O8["O8 COPY\nB1"]
F0_V8 -->|input 0| F0_O1
F0_V9 -->|input 1| F0_O1
F0_V10 -->|input 0| F0_O2
F0_O1 -->|writes u_820010:8 / input 1| F0_O2
F0_O2 -->|writes XMM0_vector / input 0| F0_O3
F0_V11 -->|input 1| F0_O3
F0_O3 -->|writes u_820040:4 / input 0| F0_O4
F0_V12 -->|input 1| F0_O4
F0_O2 -->|writes XMM0_vector / input 0| F0_O5
F0_O4 -->|writes u_820044:4 / input 1| F0_O5
F0_V13 -->|input 2| F0_O5
F0_V13 -->|input 3| F0_O5
F0_V8 -->|input 0| F0_O6
F0_V14 -->|input 1| F0_O6
F0_V10 -->|input 0| F0_O7
F0_O6 -->|writes u_820060:8 / input 1| F0_O7
F0_O5 -->|writes register:0x108:16 / input 2| F0_O7
F0_O4 -->|writes u_820044:4 / input 0| F0_O8
F0_O8 -->|writes register:0x0:4| F0_V7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x820000 + 0 | INT_ADD | V8, V9 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x820000 + 1 | LOAD | V10, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x820000 + 2 | SUBPIECE | V2, V11 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x820000 + 3 | FLOAT_MULT | V3, V12 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x820000 + 4 | INSERT | V2, V4, V13, V13 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x820000 + 5 | INT_ADD | V8, V14 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x820000 + 6 | STORE | V10, V6, V5 | — | true | exact under CFG |
| O8 | B1 | ram:0x820000 + 7 | COPY | V4 | V7 | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_820010:8 | O1 | — |  | yes |
| V2 | SSA output | XMM0_vector | O2 | — |  | yes |
| V3 | SSA output | u_820040:4 | O3 | — |  | yes |
| V4 | SSA output | u_820044:4 | O4 | — |  | yes |
| V5 | SSA output | register:0x108:16 | O5 | — |  | yes |
| V6 | SSA output | u_820060:8 | O6 | — |  | yes |
| V7 | SSA output | register:0x0:4 | O8 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x20:8 | — | 0x20 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x4:4 | — | 0x4 |  | yes |
| V12 | constant | 0x40000000:4 | — | 0x40000000 |  | yes |
| V13 | constant | 0x20:4 | — | 0x20 |  | yes |
| V14 | constant | 0x40:8 | — | 0x40 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_820010:8 |
| RCX (register offset 0x8, 8 bytes) | O3 SUBPIECE input[0] | V2 | XMM0_vector (register offset 0x100, 16 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 FLOAT_MULT input[0] | V3 | u_820040:4 |
| RCX (register offset 0x8, 8 bytes) | O5 INSERT input[0] | V2 | XMM0_vector (register offset 0x100, 16 bytes) |
| RCX (register offset 0x8, 8 bytes) | O5 INSERT input[1] | V4 | u_820044:4 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O7 STORE input[1] | V6 | u_820060:8 |
| RCX (register offset 0x8, 8 bytes) | O7 STORE input[2] | V5 | unnamed register slice (register offset 0x108, 16 bytes) |
| RCX (register offset 0x8, 8 bytes) | O8 COPY input[0] | V4 | u_820044:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| XMM0 (register offset 0x100, 4 bytes) | proven no | 4 adjacent byte-level facts |
| XMM0_vector (register offset 0x100, 16 bytes) | proven no | Exact tracked range |
| XMM0_Qa slice at byte +4 (register offset 0x104, 4 bytes) | proven no | 4 adjacent byte-level facts |
| XMM1 (register offset 0x108, 4 bytes) | proven no | 4 adjacent byte-level facts |
| unnamed register slice (register offset 0x108, 16 bytes) | proven no | Exact tracked range |
| XMM1_Qa slice at byte +4 (register offset 0x10c, 4 bytes) | proven no | 4 adjacent byte-level facts |
| XMM2_Qa (register offset 0x110, 8 bytes) | proven no | 8 adjacent byte-level facts |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 16 | none observed | no |
| M2 | O7 | STORE | V6 | V5 | 16 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: xmm_lane_round_trip / V2 SSA output / XMM0_vector

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["xmm_lane_round_trip / V1 SSA output<br/>u_820010:8<br/>def O1"])
F0_V2(("xmm_lane_round_trip / V2 SSA output<br/>XMM0_vector<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V8(["xmm_lane_round_trip / V8 local entry<br/>RCX"])
class F0_V8 entryPoint;
F0_V9(["xmm_lane_round_trip / V9 constant<br/>0x20:8<br/>0x20"])
class F0_V9 constantValue;
F0_V10(["xmm_lane_round_trip / V10 constant<br/>0x1:8<br/>0x1"])
class F0_V10 constantValue;
F0_O1["xmm_lane_round_trip / O1 INT_ADD<br/>ram:0x820000<br/>writes u_820010:8<br/>inputs RCX, 0x20:8"]
F0_O2["xmm_lane_round_trip / O2 LOAD<br/>ram:0x820000<br/>writes XMM0_vector<br/>inputs 0x1:8, u_820010:8"]
class F0_O2 loadStoreOperation;
F0_O2 -->|address / must| F0_V1
F0_O1 -->|value / def-use / must| F0_V8
F0_O1 -->|value / def-use / must| F0_V9
F0_O2 -->|value / def-use / must| F0_V10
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

Completeness: **complete**; reason: `none`; traversed states: **10**; nodes: **10**; edges: **10**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("xmm_lane_round_trip / V2 SSA output<br/>XMM0_vector<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V3(["xmm_lane_round_trip / V3 SSA output<br/>u_820040:4<br/>def O3"])
F0_V4(["xmm_lane_round_trip / V4 SSA output<br/>u_820044:4<br/>def O4"])
F0_V5(["xmm_lane_round_trip / V5 SSA output<br/>register:0x108:16<br/>def O5"])
F0_V7(["xmm_lane_round_trip / V7 SSA output<br/>register:0x0:4<br/>def O8"])
F0_O3["xmm_lane_round_trip / O3 SUBPIECE<br/>ram:0x820000<br/>writes u_820040:4<br/>inputs XMM0_vector, 0x4:4"]
F0_O4["xmm_lane_round_trip / O4 FLOAT_MULT<br/>ram:0x820000<br/>writes u_820044:4<br/>inputs u_820040:4, 0x40000000:4"]
F0_O5["xmm_lane_round_trip / O5 INSERT<br/>ram:0x820000<br/>writes register:0x108:16<br/>inputs XMM0_vector, u_820044:4, 0x20:4, 0x20:4"]
F0_O7["xmm_lane_round_trip / O7 STORE<br/>ram:0x820000<br/>inputs 0x1:8, u_820060:8, register:0x108:16"]
class F0_O7 loadStoreOperation;
F0_O8["xmm_lane_round_trip / O8 COPY<br/>ram:0x820000<br/>writes register:0x0:4<br/>inputs u_820044:4"]
F0_V2 -->|value / def-use / must| F0_O3
F0_V2 -->|value / def-use / must| F0_O5
F0_V3 -->|value / def-use / must| F0_O4
F0_V4 -->|value / def-use / must| F0_O5
F0_V4 -->|value / def-use / must| F0_O8
F0_V5 -->|value / def-use / must| F0_O7
F0_O3 -->|value / def-use / must| F0_V3
F0_O4 -->|value / def-use / must| F0_V4
F0_O5 -->|value / def-use / must| F0_V5
F0_O8 -->|value / def-use / must| F0_V7
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: xmm_lane_round_trip / V2 / XMM0_vector / selected bits [32,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["xmm_lane_round_trip / V2 SSA output<br/>XMM0_vector<br/>def O2<br/>selected bits [32,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_FRONTIER0(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: xmm_lane_round_trip / V2 SSA output<br/>XMM0_vector<br/>def O2<br/>selected bits: [32,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;32,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by xmm_lane_round_trip / O2 LOAD<br/>ram:0x820000<br/>writes XMM0_vector<br/>inputs 0x1:8, u_820010:8| VF0_B_FRONTIER0
VF0_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF0_B_STOP0
class VF0_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_B_FRONTIER0 flowFrontier;
class VF0_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **5**; transitions: **5**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N5(["xmm_lane_round_trip / O7 STORE<br/>ram:0x820000<br/>inputs 0x1:8, u_820060:8, register:0x108:16<br/>selected bits [32,64&#41;"])
VF0_F_N1(["xmm_lane_round_trip / V2 SSA output<br/>XMM0_vector<br/>def O2<br/>selected bits [32,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_N0(["xmm_lane_round_trip / V3 SSA output<br/>u_820040:4<br/>def O3<br/>selected bits [0,32&#41;"])
VF0_F_N2(["xmm_lane_round_trip / V4 SSA output<br/>u_820044:4<br/>def O4<br/>selected bits [0,32&#41;"])
VF0_F_N3(["xmm_lane_round_trip / V5 SSA output<br/>register:0x108:16<br/>def O5<br/>selected bits [32,64&#41;"])
VF0_F_N4(["xmm_lane_round_trip / V7 SSA output<br/>register:0x0:4<br/>def O8<br/>selected bits [0,32&#41;"])
VF0_F_N1 -->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x4 / witnessed by xmm_lane_round_trip / O3 SUBPIECE<br/>ram:0x820000<br/>writes u_820040:4<br/>inputs XMM0_vector, 0x4:4| VF0_F_N0
VF0_F_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / FLOAT_MULT / role payload / FLOAT_MULT computes result bits from the selected input / conservative support / witnessed by xmm_lane_round_trip / O4 FLOAT_MULT<br/>ram:0x820000<br/>writes u_820044:4<br/>inputs u_820040:4, 0x40000000:4| VF0_F_N2
VF0_F_N2 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;32,64&#41; / INSERT / role payload / INSERT composes the selected source bits into the destination interval / witnessed by xmm_lane_round_trip / O5 INSERT<br/>ram:0x820000<br/>writes register:0x108:16<br/>inputs XMM0_vector, u_820044:4, 0x20:4, 0x20:4| VF0_F_N3
VF0_F_N2 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / COPY / role payload / COPY / witnessed by xmm_lane_round_trip / O8 COPY<br/>ram:0x820000<br/>writes register:0x0:4<br/>inputs u_820044:4| VF0_F_N4
VF0_F_N3 -->|exact identity / source bits &#91;32,64&#41; to destination bits &#91;32,64&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by xmm_lane_round_trip / O7 STORE<br/>ram:0x820000<br/>inputs 0x1:8, u_820060:8, register:0x108:16| VF0_F_N5
class VF0_F_N1 valueFlowOrigin;
class VF0_F_N5 loadStoreOperation;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 2: xmm_lane_round_trip / V3 / u_820040:4 / selected bits [0,32)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **2**; transitions: **2**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N1(["xmm_lane_round_trip / V2 SSA output<br/>XMM0_vector<br/>def O2<br/>selected bits [32,64&#41;"])
VF1_B_N0(["xmm_lane_round_trip / V3 SSA output<br/>u_820040:4<br/>def O3<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_FRONTIER1(["External or unresolved source frontier"])
VF1_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: xmm_lane_round_trip / V3 SSA output<br/>u_820040:4<br/>def O3<br/>selected bits: [0,32&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF1_B_N0 -->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x4 / witnessed by xmm_lane_round_trip / O3 SUBPIECE<br/>ram:0x820000<br/>writes u_820040:4<br/>inputs XMM0_vector, 0x4:4| VF1_B_N1
VF1_B_N1 -.->|unresolved dependency / source bits none to destination bits &#91;32,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by xmm_lane_round_trip / O2 LOAD<br/>ram:0x820000<br/>writes XMM0_vector<br/>inputs 0x1:8, u_820010:8| VF1_B_FRONTIER1
VF1_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF1_B_STOP0
class VF1_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_B_FRONTIER1 flowFrontier;
class VF1_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **4**; transitions: **4**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N4(["xmm_lane_round_trip / O7 STORE<br/>ram:0x820000<br/>inputs 0x1:8, u_820060:8, register:0x108:16<br/>selected bits [32,64&#41;"])
VF1_F_N1(["xmm_lane_round_trip / V3 SSA output<br/>u_820040:4<br/>def O3<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_F_N0(["xmm_lane_round_trip / V4 SSA output<br/>u_820044:4<br/>def O4<br/>selected bits [0,32&#41;"])
VF1_F_N2(["xmm_lane_round_trip / V5 SSA output<br/>register:0x108:16<br/>def O5<br/>selected bits [32,64&#41;"])
VF1_F_N3(["xmm_lane_round_trip / V7 SSA output<br/>register:0x0:4<br/>def O8<br/>selected bits [0,32&#41;"])
VF1_F_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / FLOAT_MULT / role payload / FLOAT_MULT computes result bits from the selected input / conservative support / witnessed by xmm_lane_round_trip / O4 FLOAT_MULT<br/>ram:0x820000<br/>writes u_820044:4<br/>inputs u_820040:4, 0x40000000:4| VF1_F_N0
VF1_F_N0 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;32,64&#41; / INSERT / role payload / INSERT composes the selected source bits into the destination interval / witnessed by xmm_lane_round_trip / O5 INSERT<br/>ram:0x820000<br/>writes register:0x108:16<br/>inputs XMM0_vector, u_820044:4, 0x20:4, 0x20:4| VF1_F_N2
VF1_F_N0 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / COPY / role payload / COPY / witnessed by xmm_lane_round_trip / O8 COPY<br/>ram:0x820000<br/>writes register:0x0:4<br/>inputs u_820044:4| VF1_F_N3
VF1_F_N2 -->|exact identity / source bits &#91;32,64&#41; to destination bits &#91;32,64&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by xmm_lane_round_trip / O7 STORE<br/>ram:0x820000<br/>inputs 0x1:8, u_820060:8, register:0x108:16| VF1_F_N4
class VF1_F_N1 valueFlowOrigin;
class VF1_F_N4 loadStoreOperation;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 3: xmm_lane_round_trip / V4 / u_820044:4 / selected bits [0,32)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **4**; transitions: **4**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_B_N3(["xmm_lane_round_trip / V12 constant<br/>0x40000000:4<br/>0x40000000<br/>selected bits [0,32&#41;"])
VF2_B_N1(["xmm_lane_round_trip / V2 SSA output<br/>XMM0_vector<br/>def O2<br/>selected bits [32,64&#41;"])
VF2_B_N0(["xmm_lane_round_trip / V3 SSA output<br/>u_820040:4<br/>def O3<br/>selected bits [0,32&#41;"])
VF2_B_N2(["xmm_lane_round_trip / V4 SSA output<br/>u_820044:4<br/>def O4<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_B_FRONTIER3(["External or unresolved source frontier"])
VF2_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: xmm_lane_round_trip / V4 SSA output<br/>u_820044:4<br/>def O4<br/>selected bits: [0,32&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF2_B_N0 -->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x4 / witnessed by xmm_lane_round_trip / O3 SUBPIECE<br/>ram:0x820000<br/>writes u_820040:4<br/>inputs XMM0_vector, 0x4:4| VF2_B_N1
VF2_B_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / FLOAT_MULT / role payload / FLOAT_MULT computes result bits from the selected input / conservative support / witnessed by xmm_lane_round_trip / O4 FLOAT_MULT<br/>ram:0x820000<br/>writes u_820044:4<br/>inputs u_820040:4, 0x40000000:4| VF2_B_N0
VF2_B_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / FLOAT_MULT / role payload / FLOAT_MULT computes result bits from the selected input / conservative support / witnessed by xmm_lane_round_trip / O4 FLOAT_MULT<br/>ram:0x820000<br/>writes u_820044:4<br/>inputs u_820040:4, 0x40000000:4| VF2_B_N3
VF2_B_N1 -.->|unresolved dependency / source bits none to destination bits &#91;32,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by xmm_lane_round_trip / O2 LOAD<br/>ram:0x820000<br/>writes XMM0_vector<br/>inputs 0x1:8, u_820010:8| VF2_B_FRONTIER3
VF2_B_N2 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF2_B_STOP0
class VF2_B_N2 valueFlowOrigin;
class VF2_B_N3 constantValue;
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF2_B_FRONTIER3 flowFrontier;
class VF2_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **3**; transitions: **3**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_F_N3(["xmm_lane_round_trip / O7 STORE<br/>ram:0x820000<br/>inputs 0x1:8, u_820060:8, register:0x108:16<br/>selected bits [32,64&#41;"])
VF2_F_N1(["xmm_lane_round_trip / V4 SSA output<br/>u_820044:4<br/>def O4<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_F_N0(["xmm_lane_round_trip / V5 SSA output<br/>register:0x108:16<br/>def O5<br/>selected bits [32,64&#41;"])
VF2_F_N2(["xmm_lane_round_trip / V7 SSA output<br/>register:0x0:4<br/>def O8<br/>selected bits [0,32&#41;"])
VF2_F_N1 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;32,64&#41; / INSERT / role payload / INSERT composes the selected source bits into the destination interval / witnessed by xmm_lane_round_trip / O5 INSERT<br/>ram:0x820000<br/>writes register:0x108:16<br/>inputs XMM0_vector, u_820044:4, 0x20:4, 0x20:4| VF2_F_N0
VF2_F_N1 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / COPY / role payload / COPY / witnessed by xmm_lane_round_trip / O8 COPY<br/>ram:0x820000<br/>writes register:0x0:4<br/>inputs u_820044:4| VF2_F_N2
VF2_F_N0 -->|exact identity / source bits &#91;32,64&#41; to destination bits &#91;32,64&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by xmm_lane_round_trip / O7 STORE<br/>ram:0x820000<br/>inputs 0x1:8, u_820060:8, register:0x108:16| VF2_F_N3
class VF2_F_N1 valueFlowOrigin;
class VF2_F_N3 loadStoreOperation;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

