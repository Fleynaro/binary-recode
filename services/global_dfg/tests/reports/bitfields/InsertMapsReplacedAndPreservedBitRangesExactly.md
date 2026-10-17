# Global DFG Integration Report: InsertMapsReplacedAndPreservedBitRangesExactly

Maps a four-byte source lane into a 128-bit value while retaining exact identity ranges from the base.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["insert_exact_lane_mapping<br/>ram:0x1c800"])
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
| insert_exact_lane_mapping | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| insert_exact_lane_mapping | ram:0x1c800 | 1 | 3 | 7 | 0 | 1 | yes |

## Query observations

- INSERT replaces result bits [32,64) with input bits [0,32).
- The base retains exact identity ranges [0,32) and [64,128).
- Forward and backward queries agree on the same range mappings; arithmetic influence is not fabricated.

## Function insert_exact_lane_mapping

Entry: ram:0x1c800; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Vector4 { float lane_0; float lane_1; float lane_2; float lane_3; };
void replace_lane_1(Vector4 *base, float lane) {
    Vector4 result = *base;
    result.lane_1 = lane;
    store_16_bytes(0x9100, result);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1c800 | 0 | INSERT | u_600:16 | XMM0_base, lane_Da, 0x20:4, 0x20:4 |
| ram:0x1c801 | 0 | STORE | — | 0x1:8, 0x9100:8, u_600:16 |
| ram:0x1c802 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x1c800 … ram:0x1c802\nops=3"]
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
F0_V2["V2 local entry\nXMM0_base"]
class F0_V2 entryPoint;
F0_V3["V3 local entry\nlane_Da"]
class F0_V3 entryPoint;
F0_V4["V4 constant\n0x20:4\n0x20"]
class F0_V4 constantValue;
F0_V5["V5 constant\n0x1:8\n0x1"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x9100:8\n0x9100"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x0:8\n0x0"]
class F0_V7 constantValue;
F0_O1["O1 INSERT\nB1"]
F0_O2["O2 STORE\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 RETURN\nB1"]
F0_V2 -->|input 0| F0_O1
F0_V3 -->|input 1| F0_O1
F0_V4 -->|input 2| F0_O1
F0_V4 -->|input 3| F0_O1
F0_V5 -->|input 0| F0_O2
F0_V6 -->|input 1| F0_O2
F0_O1 -->|writes u_600:16 / input 2| F0_O2
F0_V7 -->|input 0| F0_O3
F0_GM_ram_37120_16{{"GLOBAL ram [0x9100, 0x9110&#41;"}}
class F0_GM_ram_37120_16 globalMemory;
F0_O2 -->|STORE writes ram:0x9100 &#40;16 bytes&#41;| F0_GM_ram_37120_16
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1c800 + 0 | INSERT | V2, V3, V4, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x1c801 + 0 | STORE | V5, V6, V1 | — | true | exact under CFG |
| O3 | B1 | ram:0x1c802 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_600:16 | O1 | — |  | yes |
| V2 | local entry | XMM0_base | — | — |  | yes |
| V3 | local entry | lane_Da | — | — |  | yes |
| V4 | constant | 0x20:4 | — | 0x20 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x9100:8 | — | 0x9100 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| XMM0_base (register offset 0x100, 16 bytes) | O1 INSERT input[0] | V2 | XMM0_base (register offset 0x100, 16 bytes) |
| lane_Da (register offset 0x120, 4 bytes) | O1 INSERT input[1] | V3 | lane_Da (register offset 0x120, 4 bytes) |
| XMM0_base (register offset 0x100, 16 bytes) | O2 STORE input[2] | V1 | u_600:16 |
| lane_Da (register offset 0x120, 4 bytes) | O2 STORE input[2] | V1 | u_600:16 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| XMM0_base (register offset 0x100, 16 bytes) | must read | Exact range and 16 byte facts agree |
| lane_Da (register offset 0x120, 4 bytes) | must read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V6 | V1 | 16 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: insert_exact_lane_mapping / V3 local entry / lane_Da

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("insert_exact_lane_mapping / V3 local entry<br/>lane_Da<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["insert_exact_lane_mapping / V1 SSA output<br/>u_600:16<br/>def O1"])
F0_V3(("insert_exact_lane_mapping / V3 local entry<br/>lane_Da<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 entryPointOrigin;
F0_O1["insert_exact_lane_mapping / O1 INSERT<br/>ram:0x1c800<br/>writes u_600:16<br/>inputs XMM0_base, lane_Da, 0x20:4, 0x20:4"]
F0_O2["insert_exact_lane_mapping / O2 STORE<br/>ram:0x1c801<br/>inputs 0x1:8, 0x9100:8, u_600:16"]
class F0_O2 loadStoreOperation;
F0_V1 -->|value / def-use / must| F0_O2
F0_V3 -->|value / def-use / must| F0_O1
F0_O1 -->|value / def-use / must| F0_V1
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: insert_exact_lane_mapping / V2 / XMM0_base / selected bits [0,128)

#### Backward value-flow traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["insert_exact_lane_mapping / V2 local entry<br/>XMM0_base<br/>selected bits [0,128&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_FRONTIER0(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: insert_exact_lane_mapping / V2 local entry<br/>XMM0_base<br/>selected bits: [0,128&#41;<br/>certainty: unknown"])
VF0_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,128&#41; / role payload / Function-entry value has no matched caller binding in the installed graph set / mapping unresolved / unknown| VF0_B_FRONTIER0
VF0_B_N0 -.->|incomplete frontier / no_caller_for_implicit_entry / unknown| VF0_B_STOP0
class VF0_B_N0 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_B_FRONTIER0 flowFrontier;
class VF0_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **3**; transitions: **4**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N0(["insert_exact_lane_mapping / O2 STORE<br/>ram:0x1c801<br/>inputs 0x1:8, 0x9100:8, u_600:16<br/>selected bits [0,32&#41;"])
VF0_F_N2(["insert_exact_lane_mapping / O2 STORE<br/>ram:0x1c801<br/>inputs 0x1:8, 0x9100:8, u_600:16<br/>selected bits [64,128&#41;"])
VF0_F_N1(["insert_exact_lane_mapping / V1 SSA output<br/>u_600:16<br/>def O1<br/>selected bits [0,32&#41;"])
VF0_F_N3(["insert_exact_lane_mapping / V1 SSA output<br/>u_600:16<br/>def O1<br/>selected bits [64,128&#41;"])
VF0_F_N4(["insert_exact_lane_mapping / V2 local entry<br/>XMM0_base<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_F_N5(["insert_exact_lane_mapping / V2 local entry<br/>XMM0_base<br/>selected bits [64,128&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_F_N1 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by insert_exact_lane_mapping / O2 STORE<br/>ram:0x1c801<br/>inputs 0x1:8, 0x9100:8, u_600:16| VF0_F_N0
VF0_F_N3 -->|exact identity / source bits &#91;64,128&#41; to destination bits &#91;64,128&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by insert_exact_lane_mapping / O2 STORE<br/>ram:0x1c801<br/>inputs 0x1:8, 0x9100:8, u_600:16| VF0_F_N2
VF0_F_N4 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INSERT / role payload / INSERT preserves base bits below the replaced interval / witnessed by insert_exact_lane_mapping / O1 INSERT<br/>ram:0x1c800<br/>writes u_600:16<br/>inputs XMM0_base, lane_Da, 0x20:4, 0x20:4| VF0_F_N1
VF0_F_N5 -->|extract/compose / source bits &#91;64,128&#41; to destination bits &#91;64,128&#41; / INSERT / role payload / INSERT preserves base bits above the replaced interval / witnessed by insert_exact_lane_mapping / O1 INSERT<br/>ram:0x1c800<br/>writes u_600:16<br/>inputs XMM0_base, lane_Da, 0x20:4, 0x20:4| VF0_F_N3
class VF0_F_N0 loadStoreOperation;
class VF0_F_N2 loadStoreOperation;
class VF0_F_N4 entryPointOrigin;
class VF0_F_N5 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 2: insert_exact_lane_mapping / V3 / lane_Da / selected bits [0,32)

#### Backward value-flow traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N0(["insert_exact_lane_mapping / V3 local entry<br/>lane_Da<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_FRONTIER0(["External or unresolved source frontier"])
VF1_B_STOP0(["Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: insert_exact_lane_mapping / V3 local entry<br/>lane_Da<br/>selected bits: [0,32&#41;<br/>certainty: unknown"])
VF1_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,32&#41; / role payload / Function-entry value has no matched caller binding in the installed graph set / mapping unresolved / unknown| VF1_B_FRONTIER0
VF1_B_N0 -.->|incomplete frontier / no_caller_for_implicit_entry / unknown| VF1_B_STOP0
class VF1_B_N0 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_B_FRONTIER0 flowFrontier;
class VF1_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **2**; transitions: **2**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N0(["insert_exact_lane_mapping / O2 STORE<br/>ram:0x1c801<br/>inputs 0x1:8, 0x9100:8, u_600:16<br/>selected bits [32,64&#41;"])
VF1_F_N1(["insert_exact_lane_mapping / V1 SSA output<br/>u_600:16<br/>def O1<br/>selected bits [32,64&#41;"])
VF1_F_N2(["insert_exact_lane_mapping / V3 local entry<br/>lane_Da<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_F_N1 -->|exact identity / source bits &#91;32,64&#41; to destination bits &#91;32,64&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by insert_exact_lane_mapping / O2 STORE<br/>ram:0x1c801<br/>inputs 0x1:8, 0x9100:8, u_600:16| VF1_F_N0
VF1_F_N2 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;32,64&#41; / INSERT / role payload / INSERT composes the selected source bits into the destination interval / witnessed by insert_exact_lane_mapping / O1 INSERT<br/>ram:0x1c800<br/>writes u_600:16<br/>inputs XMM0_base, lane_Da, 0x20:4, 0x20:4| VF1_F_N1
class VF1_F_N0 loadStoreOperation;
class VF1_F_N2 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 3: insert_exact_lane_mapping / V1 / u_600:16 / selected bits [32,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; visited states: **2**; transitions: **2**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_B_N0(["insert_exact_lane_mapping / V1 SSA output<br/>u_600:16<br/>def O1<br/>selected bits [32,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_B_N1(["insert_exact_lane_mapping / V3 local entry<br/>lane_Da<br/>selected bits [0,32&#41;"])
VF2_B_FRONTIER1(["External or unresolved source frontier"])
VF2_B_STOP0(["Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: insert_exact_lane_mapping / V3 local entry<br/>lane_Da<br/>selected bits: [0,32&#41;<br/>certainty: unknown"])
VF2_B_N0 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;32,64&#41; / INSERT / role payload / INSERT composes the selected source bits into the destination interval / witnessed by insert_exact_lane_mapping / O1 INSERT<br/>ram:0x1c800<br/>writes u_600:16<br/>inputs XMM0_base, lane_Da, 0x20:4, 0x20:4| VF2_B_N1
VF2_B_N1 -.->|unresolved dependency / source bits none to destination bits &#91;0,32&#41; / role payload / Function-entry value has no matched caller binding in the installed graph set / mapping unresolved / unknown| VF2_B_FRONTIER1
VF2_B_N1 -.->|incomplete frontier / no_caller_for_implicit_entry / unknown| VF2_B_STOP0
class VF2_B_N0 valueFlowOrigin;
class VF2_B_N1 entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF2_B_FRONTIER1 flowFrontier;
class VF2_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **1**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_F_N0(["insert_exact_lane_mapping / O2 STORE<br/>ram:0x1c801<br/>inputs 0x1:8, 0x9100:8, u_600:16<br/>selected bits [32,64&#41;"])
VF2_F_N1(["insert_exact_lane_mapping / V1 SSA output<br/>u_600:16<br/>def O1<br/>selected bits [32,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_F_N1 -->|exact identity / source bits &#91;32,64&#41; to destination bits &#91;32,64&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by insert_exact_lane_mapping / O2 STORE<br/>ram:0x1c801<br/>inputs 0x1:8, 0x9100:8, u_600:16| VF2_F_N0
class VF2_F_N0 loadStoreOperation;
class VF2_F_N1 valueFlowOrigin;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

