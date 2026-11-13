# Global DFG Integration Report: SubpiecePieceAndZeroExtensionPreserveBitCoordinates

Shows exact low/high extraction and recomposition, then distinguishes INT_ZEXT zero fill from copied input bits.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["subpiece_piece_zext<br/>ram:0x1c000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| subpiece_piece_zext | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| subpiece_piece_zext | ram:0x1c000 | 1 | 7 | 11 | 0 | 2 | yes |

## Query observations

- SUBPIECE at byte offset 0 maps input bits [0,32) and offset 4 maps input bits [32,64) to each result's [0,32).
- PIECE places the high operand in [32,64) and low operand in [0,32) without changing their contents.
- INT_ZEXT preserves low bits and supplies high bits [32,64) as known zero.
- Both the source-to-consumer and result-to-origin diagrams preserve these exact intervals.

## Function subpiece_piece_zext

Entry: ram:0x1c000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t compose_halves(uint64_t source) {
    uint32_t low = (uint32_t)source;
    uint32_t high = (uint32_t)(source >> 32);
    uint64_t joined = ((uint64_t)high << 32) | low;
    uint64_t widened_low = (uint64_t)low;
    store64(0x9000, joined);
    store64(0x9010, widened_low);
    return joined;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1c000 | 0 | SUBPIECE | u_400:4 | RAX_source, 0x0:4 |
| ram:0x1c001 | 0 | SUBPIECE | u_404:4 | RAX_source, 0x4:4 |
| ram:0x1c002 | 0 | PIECE | u_408:8 | u_404:4, u_400:4 |
| ram:0x1c003 | 0 | INT_ZEXT | u_410:8 | u_400:4 |
| ram:0x1c004 | 0 | STORE | — | 0x1:8, 0x9000:8, u_408:8 |
| ram:0x1c005 | 0 | STORE | — | 0x1:8, 0x9010:8, u_410:8 |
| ram:0x1c006 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x1c000 … ram:0x1c006\nops=7"]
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
F0_V5["V5 local entry\nRAX_source"]
class F0_V5 entryPoint;
F0_V6["V6 constant\n0x0:4\n0x0"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x4:4\n0x4"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x1:8\n0x1"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x9000:8\n0x9000"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x9010:8\n0x9010"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x0:8\n0x0"]
class F0_V11 constantValue;
F0_O1["O1 SUBPIECE\nB1"]
F0_O2["O2 SUBPIECE\nB1"]
F0_O3["O3 PIECE\nB1"]
F0_O4["O4 INT_ZEXT\nB1"]
F0_O5["O5 STORE\nB1"]
class F0_O5 loadStoreOperation;
F0_O6["O6 STORE\nB1"]
class F0_O6 loadStoreOperation;
F0_O7["O7 RETURN\nB1"]
F0_V5 -->|input 0| F0_O1
F0_V6 -->|input 1| F0_O1
F0_V5 -->|input 0| F0_O2
F0_V7 -->|input 1| F0_O2
F0_O2 -->|writes u_404:4 / input 0| F0_O3
F0_O1 -->|writes u_400:4 / input 1| F0_O3
F0_O1 -->|writes u_400:4 / input 0| F0_O4
F0_V8 -->|input 0| F0_O5
F0_V9 -->|input 1| F0_O5
F0_O3 -->|writes u_408:8 / input 2| F0_O5
F0_V8 -->|input 0| F0_O6
F0_V10 -->|input 1| F0_O6
F0_O4 -->|writes u_410:8 / input 2| F0_O6
F0_V11 -->|input 0| F0_O7
F0_GM_ram_36864_8{{"GLOBAL ram [0x9000, 0x9008&#41;"}}
class F0_GM_ram_36864_8 globalMemory;
F0_O5 -->|STORE writes ram:0x9000 &#40;8 bytes&#41;| F0_GM_ram_36864_8
F0_GM_ram_36880_8{{"GLOBAL ram [0x9010, 0x9018&#41;"}}
class F0_GM_ram_36880_8 globalMemory;
F0_O6 -->|STORE writes ram:0x9010 &#40;8 bytes&#41;| F0_GM_ram_36880_8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1c000 + 0 | SUBPIECE | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x1c001 + 0 | SUBPIECE | V5, V7 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x1c002 + 0 | PIECE | V2, V1 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x1c003 + 0 | INT_ZEXT | V1 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x1c004 + 0 | STORE | V8, V9, V3 | — | true | exact under CFG |
| O6 | B1 | ram:0x1c005 + 0 | STORE | V8, V10, V4 | — | true | exact under CFG |
| O7 | B1 | ram:0x1c006 + 0 | RETURN | V11 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_400:4 | O1 | — |  | yes |
| V2 | SSA output | u_404:4 | O2 | — |  | yes |
| V3 | SSA output | u_408:8 | O3 | — |  | yes |
| V4 | SSA output | u_410:8 | O4 | — |  | yes |
| V5 | local entry | RAX_source | — | — |  | yes |
| V6 | constant | 0x0:4 | — | 0x0 |  | yes |
| V7 | constant | 0x4:4 | — | 0x4 |  | yes |
| V8 | constant | 0x1:8 | — | 0x1 |  | yes |
| V9 | constant | 0x9000:8 | — | 0x9000 |  | yes |
| V10 | constant | 0x9010:8 | — | 0x9010 |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RAX_source (register offset 0x300, 8 bytes) | O1 SUBPIECE input[0] | V5 | RAX_source (register offset 0x300, 8 bytes) |
| RAX_source (register offset 0x300, 8 bytes) | O2 SUBPIECE input[0] | V5 | RAX_source (register offset 0x300, 8 bytes) |
| RAX_source (register offset 0x300, 8 bytes) | O3 PIECE input[0] | V2 | u_404:4 |
| RAX_source (register offset 0x300, 8 bytes) | O3 PIECE input[1] | V1 | u_400:4 |
| RAX_source (register offset 0x300, 8 bytes) | O4 INT_ZEXT input[0] | V1 | u_400:4 |
| RAX_source (register offset 0x300, 8 bytes) | O5 STORE input[2] | V3 | u_408:8 |
| RAX_source (register offset 0x300, 8 bytes) | O6 STORE input[2] | V4 | u_410:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX_source (register offset 0x300, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O5 | STORE | V9 | V3 | 8 | none observed | no |
| M2 | O6 | STORE | V10 | V4 | 8 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: subpiece_piece_zext / V5 local entry / RAX_source

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V5(("subpiece_piece_zext / V5 local entry<br/>RAX_source<br/>[TRAVERSAL ORIGIN]"))
class F0_V5 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V5_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V5_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **11**; nodes: **11**; edges: **11**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["subpiece_piece_zext / V1 SSA output<br/>u_400:4<br/>def O1"])
F0_V2(["subpiece_piece_zext / V2 SSA output<br/>u_404:4<br/>def O2"])
F0_V3(["subpiece_piece_zext / V3 SSA output<br/>u_408:8<br/>def O3"])
F0_V4(["subpiece_piece_zext / V4 SSA output<br/>u_410:8<br/>def O4"])
F0_V5(("subpiece_piece_zext / V5 local entry<br/>RAX_source<br/>[TRAVERSAL ORIGIN]"))
class F0_V5 entryPointOrigin;
F0_O1["subpiece_piece_zext / O1 SUBPIECE<br/>ram:0x1c000<br/>writes u_400:4<br/>inputs RAX_source, 0x0:4"]
F0_O2["subpiece_piece_zext / O2 SUBPIECE<br/>ram:0x1c001<br/>writes u_404:4<br/>inputs RAX_source, 0x4:4"]
F0_O3["subpiece_piece_zext / O3 PIECE<br/>ram:0x1c002<br/>writes u_408:8<br/>inputs u_404:4, u_400:4"]
F0_O4["subpiece_piece_zext / O4 INT_ZEXT<br/>ram:0x1c003<br/>writes u_410:8<br/>inputs u_400:4"]
F0_O5["subpiece_piece_zext / O5 STORE<br/>ram:0x1c004<br/>inputs 0x1:8, 0x9000:8, u_408:8"]
class F0_O5 loadStoreOperation;
F0_O6["subpiece_piece_zext / O6 STORE<br/>ram:0x1c005<br/>inputs 0x1:8, 0x9010:8, u_410:8"]
class F0_O6 loadStoreOperation;
F0_V1 -->|value / def-use / must| F0_O3
F0_V1 -->|value / def-use / must| F0_O4
F0_V2 -->|value / def-use / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O5
F0_V4 -->|value / def-use / must| F0_O6
F0_V5 -->|value / def-use / must| F0_O1
F0_V5 -->|value / def-use / must| F0_O2
F0_O1 -->|value / def-use / must| F0_V1
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F0_O4 -->|value / def-use / must| F0_V4
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: subpiece_piece_zext / V5 / RAX_source / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["subpiece_piece_zext / V5 local entry<br/>RAX_source<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_FRONTIER0(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: subpiece_piece_zext / V5 local entry<br/>RAX_source<br/>selected bits: [0,64&#41;<br/>certainty: unknown"])
VF0_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,64&#41; / role payload / Function-entry value has no matched caller binding in the installed graph set / mapping unresolved / unknown| VF0_B_FRONTIER0
VF0_B_N0 -.->|incomplete frontier / no_caller_for_implicit_entry / unknown| VF0_B_STOP0
class VF0_B_N0 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_B_FRONTIER0 flowFrontier;
class VF0_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **6**; transitions: **8**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N5(["subpiece_piece_zext / O5 STORE<br/>ram:0x1c004<br/>inputs 0x1:8, 0x9000:8, u_408:8<br/>selected bits [0,32&#41;"])
VF0_F_N6(["subpiece_piece_zext / O5 STORE<br/>ram:0x1c004<br/>inputs 0x1:8, 0x9000:8, u_408:8<br/>selected bits [32,64&#41;"])
VF0_F_N7(["subpiece_piece_zext / O6 STORE<br/>ram:0x1c005<br/>inputs 0x1:8, 0x9010:8, u_410:8<br/>selected bits [0,32&#41;"])
VF0_F_N1(["subpiece_piece_zext / V1 SSA output<br/>u_400:4<br/>def O1<br/>selected bits [0,32&#41;"])
VF0_F_N4(["subpiece_piece_zext / V2 SSA output<br/>u_404:4<br/>def O2<br/>selected bits [0,32&#41;"])
VF0_F_N0(["subpiece_piece_zext / V3 SSA output<br/>u_408:8<br/>def O3<br/>selected bits [0,32&#41;"])
VF0_F_N3(["subpiece_piece_zext / V3 SSA output<br/>u_408:8<br/>def O3<br/>selected bits [32,64&#41;"])
VF0_F_N2(["subpiece_piece_zext / V4 SSA output<br/>u_410:8<br/>def O4<br/>selected bits [0,32&#41;"])
VF0_F_N8(["subpiece_piece_zext / V5 local entry<br/>RAX_source<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_F_N9(["subpiece_piece_zext / V5 local entry<br/>RAX_source<br/>selected bits [32,64&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_F_N1 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / PIECE / role payload / PIECE places the low operand / witnessed by subpiece_piece_zext / O3 PIECE<br/>ram:0x1c002<br/>writes u_408:8<br/>inputs u_404:4, u_400:4| VF0_F_N0
VF0_F_N1 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ZEXT / role payload / INT_ZEXT preserves low bits / witnessed by subpiece_piece_zext / O4 INT_ZEXT<br/>ram:0x1c003<br/>writes u_410:8<br/>inputs u_400:4| VF0_F_N2
VF0_F_N4 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;32,64&#41; / PIECE / role payload / PIECE places the high operand / witnessed by subpiece_piece_zext / O3 PIECE<br/>ram:0x1c002<br/>writes u_408:8<br/>inputs u_404:4, u_400:4| VF0_F_N3
VF0_F_N0 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by subpiece_piece_zext / O5 STORE<br/>ram:0x1c004<br/>inputs 0x1:8, 0x9000:8, u_408:8| VF0_F_N5
VF0_F_N3 -->|exact identity / source bits &#91;32,64&#41; to destination bits &#91;32,64&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by subpiece_piece_zext / O5 STORE<br/>ram:0x1c004<br/>inputs 0x1:8, 0x9000:8, u_408:8| VF0_F_N6
VF0_F_N2 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by subpiece_piece_zext / O6 STORE<br/>ram:0x1c005<br/>inputs 0x1:8, 0x9010:8, u_410:8| VF0_F_N7
VF0_F_N8 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x0 / witnessed by subpiece_piece_zext / O1 SUBPIECE<br/>ram:0x1c000<br/>writes u_400:4<br/>inputs RAX_source, 0x0:4| VF0_F_N1
VF0_F_N9 -->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x4 / witnessed by subpiece_piece_zext / O2 SUBPIECE<br/>ram:0x1c001<br/>writes u_404:4<br/>inputs RAX_source, 0x4:4| VF0_F_N4
class VF0_F_N5 loadStoreOperation;
class VF0_F_N6 loadStoreOperation;
class VF0_F_N7 loadStoreOperation;
class VF0_F_N8 entryPointOrigin;
class VF0_F_N9 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 2: subpiece_piece_zext / V3 / u_408:8 / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; visited states: **5**; transitions: **6**; structured frontiers: **2**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N1(["subpiece_piece_zext / V1 SSA output<br/>u_400:4<br/>def O1<br/>selected bits [0,32&#41;"])
VF1_B_N3(["subpiece_piece_zext / V2 SSA output<br/>u_404:4<br/>def O2<br/>selected bits [0,32&#41;"])
VF1_B_N0(["subpiece_piece_zext / V3 SSA output<br/>u_408:8<br/>def O3<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF1_B_N2(["subpiece_piece_zext / V3 SSA output<br/>u_408:8<br/>def O3<br/>selected bits [32,64&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF1_B_N4(["subpiece_piece_zext / V5 local entry<br/>RAX_source<br/>selected bits [0,32&#41;"])
VF1_B_N5(["subpiece_piece_zext / V5 local entry<br/>RAX_source<br/>selected bits [32,64&#41;"])
VF1_B_FRONTIER4(["External or unresolved source frontier"])
VF1_B_FRONTIER5(["External or unresolved source frontier"])
VF1_B_STOP0(["Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: subpiece_piece_zext / V5 local entry<br/>RAX_source<br/>selected bits: [0,32&#41;<br/>certainty: unknown"])
VF1_B_STOP1(["Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: subpiece_piece_zext / V5 local entry<br/>RAX_source<br/>selected bits: [32,64&#41;<br/>certainty: unknown"])
VF1_B_N0 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / PIECE / role payload / PIECE places the low operand / witnessed by subpiece_piece_zext / O3 PIECE<br/>ram:0x1c002<br/>writes u_408:8<br/>inputs u_404:4, u_400:4| VF1_B_N1
VF1_B_N2 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;32,64&#41; / PIECE / role payload / PIECE places the high operand / witnessed by subpiece_piece_zext / O3 PIECE<br/>ram:0x1c002<br/>writes u_408:8<br/>inputs u_404:4, u_400:4| VF1_B_N3
VF1_B_N1 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x0 / witnessed by subpiece_piece_zext / O1 SUBPIECE<br/>ram:0x1c000<br/>writes u_400:4<br/>inputs RAX_source, 0x0:4| VF1_B_N4
VF1_B_N3 -->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x4 / witnessed by subpiece_piece_zext / O2 SUBPIECE<br/>ram:0x1c001<br/>writes u_404:4<br/>inputs RAX_source, 0x4:4| VF1_B_N5
VF1_B_N4 -.->|unresolved dependency / source bits none to destination bits &#91;0,32&#41; / role payload / Function-entry value has no matched caller binding in the installed graph set / mapping unresolved / unknown| VF1_B_FRONTIER4
VF1_B_N5 -.->|unresolved dependency / source bits none to destination bits &#91;32,64&#41; / role payload / Function-entry value has no matched caller binding in the installed graph set / mapping unresolved / unknown| VF1_B_FRONTIER5
VF1_B_N4 -.->|incomplete frontier / no_caller_for_implicit_entry / unknown| VF1_B_STOP0
VF1_B_N5 -.->|incomplete frontier / no_caller_for_implicit_entry / unknown| VF1_B_STOP1
class VF1_B_N0 valueFlowOrigin;
class VF1_B_N2 valueFlowOrigin;
class VF1_B_N4 entryPoint;
class VF1_B_N5 entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_B_FRONTIER4 flowFrontier;
class VF1_B_FRONTIER5 flowFrontier;
class VF1_B_STOP0 flowFrontier;
class VF1_B_STOP1 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **1**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N0(["subpiece_piece_zext / O5 STORE<br/>ram:0x1c004<br/>inputs 0x1:8, 0x9000:8, u_408:8<br/>selected bits [0,64&#41;"])
VF1_F_N1(["subpiece_piece_zext / V3 SSA output<br/>u_408:8<br/>def O3<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_F_N1 -->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by subpiece_piece_zext / O5 STORE<br/>ram:0x1c004<br/>inputs 0x1:8, 0x9000:8, u_408:8| VF1_F_N0
class VF1_F_N0 loadStoreOperation;
class VF1_F_N1 valueFlowOrigin;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 3: subpiece_piece_zext / V4 / u_410:8 / selected bits [32,64)

#### Backward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **1**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_B_N0(["subpiece_piece_zext / V4 SSA output<br/>u_410:8<br/>def O4<br/>selected bits [32,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_B_FRONTIER0(["Literal/architectural constant source"])
VF2_B_N0 -->|constant fill / source bits none to destination bits &#91;32,64&#41; / INT_ZEXT / role payload / fill value 0 / INT_ZEXT fills selected high bits with zero / witnessed by subpiece_piece_zext / O4 INT_ZEXT<br/>ram:0x1c003<br/>writes u_410:8<br/>inputs u_400:4| VF2_B_FRONTIER0
class VF2_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF2_B_FRONTIER0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **1**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_F_N0(["subpiece_piece_zext / O6 STORE<br/>ram:0x1c005<br/>inputs 0x1:8, 0x9010:8, u_410:8<br/>selected bits [32,64&#41;"])
VF2_F_N1(["subpiece_piece_zext / V4 SSA output<br/>u_410:8<br/>def O4<br/>selected bits [32,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_F_N1 -->|exact identity / source bits &#91;32,64&#41; to destination bits &#91;32,64&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by subpiece_piece_zext / O6 STORE<br/>ram:0x1c005<br/>inputs 0x1:8, 0x9010:8, u_410:8| VF2_F_N0
class VF2_F_N0 loadStoreOperation;
class VF2_F_N1 valueFlowOrigin;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

