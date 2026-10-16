# Global DFG Integration Report: SimdWideStoreProjectsSecondLaneIntoNarrowLoad

Projects one 32-bit lane from a later narrow memory read back into the second lane of a 16-byte SIMD value.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["simd_wide_store_narrow_load<br/>ram:0x1a000"])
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
| simd_wide_store_narrow_load | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| simd_wide_store_narrow_load | ram:0x1a000 | 1 | 6 | 10 | 0 | 4 | yes |

## Query observations

- The 16-byte XMM0 value is stored at 0x6000; the later 4-byte LOAD at 0x6004 selects source bits [32,64).
- The explicit little-endian machine fact allows the memory byte interval to map to value bits without guessing.
- Backward traversal from the FLOAT_MULT result reaches the original 16-byte LOAD through the exact lane projection.
- FLOAT_MULT remains a computed dependency and is shown with its canonical P-code witness.

## Function simd_wide_store_narrow_load

Entry: ram:0x1a000; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void transform_second_lane(float4 *source, float4 *destination) {
    __m128 wide = load_16_bytes(source);
    store_16_bytes(destination, wide);
    float lane_1 = load_4_bytes((char *)destination + 4);
    store_4_bytes((char *)destination + 0x1000, lane_1 * 2.0f);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1a000 | 0 | LOAD | XMM0_vector | 0x1:8, 0x5000:8 |
| ram:0x1a001 | 0 | STORE | — | 0x1:8, 0x6000:8, XMM0_vector |
| ram:0x1a002 | 0 | LOAD | XMM1_Db | 0x1:8, 0x6004:8 |
| ram:0x1a003 | 0 | FLOAT_MULT | XMM1_Db | XMM1_Db, 0x40000000:4 |
| ram:0x1a004 | 0 | STORE | — | 0x1:8, 0x7000:8, XMM1_Db |
| ram:0x1a005 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x1a000 … ram:0x1a005\nops=6"]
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
F0_V4["V4 constant\n0x1:8\n0x1"]
class F0_V4 constantValue;
F0_V5["V5 constant\n0x5000:8\n0x5000"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x6000:8\n0x6000"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x6004:8\n0x6004"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x40000000:4\n0x40000000"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x7000:8\n0x7000"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x0:8\n0x0"]
class F0_V10 constantValue;
F0_O1["O1 LOAD\nB1"]
class F0_O1 loadStoreOperation;
F0_O2["O2 STORE\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 LOAD\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 FLOAT_MULT\nB1"]
F0_O5["O5 STORE\nB1"]
class F0_O5 loadStoreOperation;
F0_O6["O6 RETURN\nB1"]
F0_V4 -->|input 0| F0_O1
F0_V5 -->|input 1| F0_O1
F0_V4 -->|input 0| F0_O2
F0_V6 -->|input 1| F0_O2
F0_O1 -->|writes XMM0_vector / input 2| F0_O2
F0_V4 -->|input 0| F0_O3
F0_V7 -->|input 1| F0_O3
F0_O3 -->|writes XMM1_Db / input 0| F0_O4
F0_V8 -->|input 1| F0_O4
F0_V4 -->|input 0| F0_O5
F0_V9 -->|input 1| F0_O5
F0_O4 -->|writes XMM1_Db / input 2| F0_O5
F0_V10 -->|input 0| F0_O6
F0_GM_ram_20480_16{{"GLOBAL ram [0x5000, 0x5010&#41;"}}
class F0_GM_ram_20480_16 globalMemory;
F0_GM_ram_20480_16 -->|LOAD reads ram:0x5000 &#40;16 bytes&#41;| F0_O1
F0_GM_ram_24576_16{{"GLOBAL ram [0x6000, 0x6010&#41;"}}
class F0_GM_ram_24576_16 globalMemory;
F0_O2 -->|STORE writes ram:0x6000 &#40;16 bytes&#41;| F0_GM_ram_24576_16
F0_GM_ram_24580_4{{"GLOBAL ram [0x6004, 0x6008&#41;"}}
class F0_GM_ram_24580_4 globalMemory;
F0_GM_ram_24580_4 -->|LOAD reads ram:0x6004 &#40;4 bytes&#41;| F0_O3
F0_GM_ram_28672_4{{"GLOBAL ram [0x7000, 0x7004&#41;"}}
class F0_GM_ram_28672_4 globalMemory;
F0_O5 -->|STORE writes ram:0x7000 &#40;4 bytes&#41;| F0_GM_ram_28672_4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1a000 + 0 | LOAD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x1a001 + 0 | STORE | V4, V6, V1 | — | true | exact under CFG |
| O3 | B1 | ram:0x1a002 + 0 | LOAD | V4, V7 | V2 | true | exact under CFG |
| O4 | B1 | ram:0x1a003 + 0 | FLOAT_MULT | V2, V8 | V3 | true | exact under CFG |
| O5 | B1 | ram:0x1a004 + 0 | STORE | V4, V9, V3 | — | true | exact under CFG |
| O6 | B1 | ram:0x1a005 + 0 | RETURN | V10 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | XMM0_vector | O1 | — |  | yes |
| V2 | SSA output | XMM1_Db | O3 | — |  | yes |
| V3 | SSA output | XMM1_Db | O4 | — |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0x5000:8 | — | 0x5000 |  | yes |
| V6 | constant | 0x6000:8 | — | 0x6000 |  | yes |
| V7 | constant | 0x6004:8 | — | 0x6004 |  | yes |
| V8 | constant | 0x40000000:4 | — | 0x40000000 |  | yes |
| V9 | constant | 0x7000:8 | — | 0x7000 |  | yes |
| V10 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| XMM0_vector slice at byte +0 (register offset 0x100, 12 bytes) | proven no | 12 adjacent byte-level facts |
| XMM0_vector (register offset 0x100, 16 bytes) | proven no | Exact tracked range |
| XMM1_Db (register offset 0x10c, 4 bytes) | proven no | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | LOAD | V5 | V1 | 16 | none observed | no |
| M2 | O2 | STORE | V6 | V1 | 16 | M1 | no |
| M3 | O3 | LOAD | V7 | V2 | 4 | M2 | no |
| M4 | O5 | STORE | V9 | V3 | 4 | M3 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: simd_wide_store_narrow_load / V1 SSA output / XMM0_vector

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("simd_wide_store_narrow_load / V1 SSA output<br/>XMM0_vector<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V4(["simd_wide_store_narrow_load / V4 constant<br/>0x1:8<br/>0x1"])
class F0_V4 constantValue;
F0_V5(["simd_wide_store_narrow_load / V5 constant<br/>0x5000:8<br/>0x5000"])
class F0_V5 constantValue;
F0_O1["simd_wide_store_narrow_load / O1 LOAD<br/>ram:0x1a000<br/>writes XMM0_vector<br/>inputs 0x1:8, 0x5000:8"]
class F0_O1 loadStoreOperation;
F0_O1 -->|value / def-use / must| F0_V4
F0_O1 -->|address / must| F0_V5
F0_V1 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: simd_wide_store_narrow_load / V4 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F0_V4 -.->|incomplete frontier| F0_V1_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **7**; nodes: **7**; edges: **6**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("simd_wide_store_narrow_load / V1 SSA output<br/>XMM0_vector<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["simd_wide_store_narrow_load / V2 SSA output<br/>XMM1_Db<br/>def O3"])
F0_V3(["simd_wide_store_narrow_load / V3 SSA output<br/>XMM1_Db<br/>def O4"])
F0_O2["simd_wide_store_narrow_load / O2 STORE<br/>ram:0x1a001<br/>inputs 0x1:8, 0x6000:8, XMM0_vector"]
class F0_O2 loadStoreOperation;
F0_O3["simd_wide_store_narrow_load / O3 LOAD<br/>ram:0x1a002<br/>writes XMM1_Db<br/>inputs 0x1:8, 0x6004:8"]
class F0_O3 loadStoreOperation;
F0_O4["simd_wide_store_narrow_load / O4 FLOAT_MULT<br/>ram:0x1a003<br/>writes XMM1_Db<br/>inputs XMM1_Db, 0x40000000:4"]
F0_O5["simd_wide_store_narrow_load / O5 STORE<br/>ram:0x1a004<br/>inputs 0x1:8, 0x7000:8, XMM1_Db"]
class F0_O5 loadStoreOperation;
F0_V1 -->|value / def-use / must| F0_O2
F0_V2 -->|value / def-use / must| F0_O4
F0_V3 -->|value / def-use / must| F0_O5
F0_O2 -.->|memory contents / may| F0_O3
F0_O3 -->|value / def-use / must| F0_V2
F0_O4 -->|value / def-use / must| F0_V3
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: simd_wide_store_narrow_load / V1 / XMM0_vector / selected bits [32,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_N0(["simd_wide_store_narrow_load / V1 SSA output<br/>XMM0_vector<br/>def O1<br/>selected bits [32,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_N3(["simd_wide_store_narrow_load / V4 constant<br/>0x1:8<br/>0x1<br/>selected bits [32,64&#41;"])
VF0_FRONTIER0(["External or unresolved source frontier"])
VF0_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: simd_wide_store_narrow_load / V4 constant<br/>0x1:8<br/>0x1<br/>selected bits: [32,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_N0 -.->|unresolved dependency / source bits none to destination bits &#91;32,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by simd_wide_store_narrow_load / O1 LOAD<br/>ram:0x1a000<br/>writes XMM0_vector<br/>inputs 0x1:8, 0x5000:8| VF0_FRONTIER0
VF0_N3 -.->|incomplete frontier / unmodeled_dependency_relation / unknown| VF0_STOP0
class VF0_N0 valueFlowOrigin;
class VF0_N3 constantValue;
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_FRONTIER0 flowFrontier;
class VF0_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **3**; transitions: **4**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_N2(["simd_wide_store_narrow_load / O2 STORE<br/>ram:0x1a001<br/>inputs 0x1:8, 0x6000:8, XMM0_vector<br/>selected bits [32,64&#41;"])
VF0_N4(["simd_wide_store_narrow_load / O5 STORE<br/>ram:0x1a004<br/>inputs 0x1:8, 0x7000:8, XMM1_Db<br/>selected bits [0,32&#41;"])
VF0_N1(["simd_wide_store_narrow_load / V1 SSA output<br/>XMM0_vector<br/>def O1<br/>selected bits [32,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_N0(["simd_wide_store_narrow_load / V2 SSA output<br/>XMM1_Db<br/>def O3<br/>selected bits [0,32&#41;"])
VF0_N3(["simd_wide_store_narrow_load / V3 SSA output<br/>XMM1_Db<br/>def O4<br/>selected bits [0,32&#41;"])
VF0_N1 -->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / LOAD / role payload / Memory fragment projected through explicit byte order / witnessed by simd_wide_store_narrow_load / O3 LOAD<br/>ram:0x1a002<br/>writes XMM1_Db<br/>inputs 0x1:8, 0x6004:8, simd_wide_store_narrow_load / O2 STORE<br/>ram:0x1a001<br/>inputs 0x1:8, 0x6000:8, XMM0_vector| VF0_N0
VF0_N1 -->|exact identity / source bits &#91;32,64&#41; to destination bits &#91;32,64&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by simd_wide_store_narrow_load / O2 STORE<br/>ram:0x1a001<br/>inputs 0x1:8, 0x6000:8, XMM0_vector| VF0_N2
VF0_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / FLOAT_MULT / role payload / FLOAT_MULT computes result bits from the selected input / conservative support / witnessed by simd_wide_store_narrow_load / O4 FLOAT_MULT<br/>ram:0x1a003<br/>writes XMM1_Db<br/>inputs XMM1_Db, 0x40000000:4| VF0_N3
VF0_N3 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by simd_wide_store_narrow_load / O5 STORE<br/>ram:0x1a004<br/>inputs 0x1:8, 0x7000:8, XMM1_Db| VF0_N4
class VF0_N1 valueFlowOrigin;
class VF0_N2 loadStoreOperation;
class VF0_N4 loadStoreOperation;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 2: simd_wide_store_narrow_load / V3 / XMM1_Db / selected bits [0,32)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **4**; transitions: **4**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_N1(["simd_wide_store_narrow_load / V1 SSA output<br/>XMM0_vector<br/>def O1<br/>selected bits [32,64&#41;"])
VF1_N0(["simd_wide_store_narrow_load / V2 SSA output<br/>XMM1_Db<br/>def O3<br/>selected bits [0,32&#41;"])
VF1_N2(["simd_wide_store_narrow_load / V3 SSA output<br/>XMM1_Db<br/>def O4<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_N6(["simd_wide_store_narrow_load / V6 constant<br/>0x6000:8<br/>0x6000<br/>selected bits [0,32&#41;"])
VF1_N3(["simd_wide_store_narrow_load / V8 constant<br/>0x40000000:4<br/>0x40000000<br/>selected bits [0,32&#41;"])
VF1_FRONTIER3(["External or unresolved source frontier"])
VF1_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: simd_wide_store_narrow_load / V6 constant<br/>0x6000:8<br/>0x6000<br/>selected bits: [0,32&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF1_N0 -->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / LOAD / role payload / Memory fragment projected through explicit byte order / witnessed by simd_wide_store_narrow_load / O3 LOAD<br/>ram:0x1a002<br/>writes XMM1_Db<br/>inputs 0x1:8, 0x6004:8, simd_wide_store_narrow_load / O2 STORE<br/>ram:0x1a001<br/>inputs 0x1:8, 0x6000:8, XMM0_vector| VF1_N1
VF1_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / FLOAT_MULT / role payload / FLOAT_MULT computes result bits from the selected input / conservative support / witnessed by simd_wide_store_narrow_load / O4 FLOAT_MULT<br/>ram:0x1a003<br/>writes XMM1_Db<br/>inputs XMM1_Db, 0x40000000:4| VF1_N0
VF1_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / FLOAT_MULT / role payload / FLOAT_MULT computes result bits from the selected input / conservative support / witnessed by simd_wide_store_narrow_load / O4 FLOAT_MULT<br/>ram:0x1a003<br/>writes XMM1_Db<br/>inputs XMM1_Db, 0x40000000:4| VF1_N3
VF1_N1 -.->|unresolved dependency / source bits none to destination bits &#91;32,64&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by simd_wide_store_narrow_load / O1 LOAD<br/>ram:0x1a000<br/>writes XMM0_vector<br/>inputs 0x1:8, 0x5000:8| VF1_FRONTIER3
VF1_N6 -.->|incomplete frontier / unmodeled_dependency_relation / unknown| VF1_STOP0
class VF1_N2 valueFlowOrigin;
class VF1_N3 constantValue;
class VF1_N6 constantValue;
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_FRONTIER3 flowFrontier;
class VF1_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **1**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_N0(["simd_wide_store_narrow_load / O5 STORE<br/>ram:0x1a004<br/>inputs 0x1:8, 0x7000:8, XMM1_Db<br/>selected bits [0,32&#41;"])
VF1_N1(["simd_wide_store_narrow_load / V3 SSA output<br/>XMM1_Db<br/>def O4<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_N1 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by simd_wide_store_narrow_load / O5 STORE<br/>ram:0x1a004<br/>inputs 0x1:8, 0x7000:8, XMM1_Db| VF1_N0
class VF1_N0 loadStoreOperation;
class VF1_N1 valueFlowOrigin;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

