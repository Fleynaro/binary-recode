# Global DFG Integration Report: XmmSecondFloatLaneMemoryRoundTrip

Read one 16-byte vector from RAM address 0x2000 into XMM0, multiply only XMM0_Db (XMM0-relative byte offset 0x4, width 4) by 2.0f, preserve the other twelve bytes, and store all 16 bytes at the distinct RAM address 0x3000.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["xmm_second_lane_memory<br/>ram:0x11000"])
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
| xmm_second_lane_memory | x86_64_xmm_lane_preserves_other_vector_bytes | no | XMM0_Db -> XMM0 (preserve other bits) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| xmm_second_lane_memory | ram:0x11000 | 1 | 6 | 12 | 0 | 2 | yes |

## Query observations

- The memory-access facts are one 16-byte RAM LOAD at address 0x2000 and one separate 16-byte RAM STORE at address 0x3000.
- The memory table retains its compact ordered predecessor M1 on M2; exact constant intervals 0x2000..0x200f and 0x3000..0x300f are disjoint, so the predecessor does not represent a data dependency here.
- XMM0 is the full 16-byte register at provider offset 0x100; XMM0_Db is its four-byte slice at provider offset 0x104, therefore byte offset 0x4 within XMM0.
- FLOAT_MULT consumes only XMM0_Db and the binary32 constant 0x40000000, whose IEEE-754 value is 2.0f.
- The explicit preserve-unwritten-bits profile rule composes the changed Db lane with the original XMM0 bytes before the destination STORE.
- Backward traversal stops at the external 16-byte RAM LOAD because this fixture does not invent a preceding STORE; forward traversal from the changed lane is complete through the XMM0 composition to the destination STORE.

## Function xmm_second_lane_memory

Entry: ram:0x11000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
#include <string.h>

void scale_second_float_lane(void) {
    float lanes[4];

    // One 16-byte LOAD supplies all four 32-bit lanes from the exact source RAM address.
    memcpy(lanes, (const void *)0x2000, 16);

    // XMM0_Db is lane one: four bytes at XMM0-relative offset 0x4.
    lanes[1] *= 2.0f;

    // The updated vector is written as one 16-byte value to a distinct RAM address.
    memcpy((void *)0x3000, lanes, 16);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x11000 | 0 | LOAD | loaded 16-byte XMM vector | 0x1:8, 0x2000:8 |
| ram:0x11001 | 0 | COPY | XMM0 | loaded 16-byte XMM vector |
| ram:0x11002 | 0 | SUBPIECE | XMM0_Db | XMM0, 0x4:4 |
| ram:0x11003 | 0 | FLOAT_MULT | XMM0_Db | XMM0_Db, 0x40000000:4 |
| ram:0x11004 | 0 | STORE | — | 0x1:8, 0x3000:8, XMM0 |
| ram:0x11005 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x11000 … ram:0x11005\nops=6"]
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
F0_V5["V5 constant\n0x1:8\n0x1"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x2000:8\n0x2000"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x4:4\n0x4"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x40000000:4\n0x40000000"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x3000:8\n0x3000"]
class F0_V9 constantValue;
F0_V10["V10 register composition\nXMM0"]
F0_V11["V11 register composition\nXMM0"]
F0_V12["V12 constant\n0x0:8\n0x0"]
class F0_V12 constantValue;
F0_O1["O1 LOAD\nB1"]
class F0_O1 loadStoreOperation;
F0_O2["O2 COPY\nB1"]
F0_O3["O3 SUBPIECE\nB1"]
F0_O4["O4 FLOAT_MULT\nB1"]
F0_O5["O5 STORE\nB1"]
class F0_O5 loadStoreOperation;
F0_O6["O6 RETURN\nB1"]
F0_V5 -->|input 0| F0_O1
F0_V6 -->|input 1| F0_O1
F0_O1 -->|writes loaded 16-byte XMM vector / input 0| F0_O2
F0_O2 -->|writes XMM0 / input 0| F0_O3
F0_V7 -->|input 1| F0_O3
F0_O3 -->|writes XMM0_Db / input 0| F0_O4
F0_V8 -->|input 1| F0_O4
F0_V5 -->|input 0| F0_O5
F0_V9 -->|input 1| F0_O5
F0_V10 -->|input 2| F0_O5
F0_V12 -->|input 0| F0_O6
F0_V11 -->|preserved prior bits| F0_V10
F0_O4 -->|writes XMM0_Db / newly written bits| F0_V10
F0_O2 -->|writes XMM0 / preserved prior bits| F0_V11
F0_O3 -->|writes XMM0_Db / newly written bits| F0_V11
F0_GM_ram_8192_16{{"GLOBAL ram [0x2000, 0x2010&#41;"}}
class F0_GM_ram_8192_16 globalMemory;
F0_GM_ram_8192_16 -->|LOAD reads ram:0x2000 &#40;16 bytes&#41;| F0_O1
F0_GM_ram_12288_16{{"GLOBAL ram [0x3000, 0x3010&#41;"}}
class F0_GM_ram_12288_16 globalMemory;
F0_O5 -->|STORE writes ram:0x3000 &#40;16 bytes&#41;| F0_GM_ram_12288_16
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x11000 + 0 | LOAD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x11001 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x11002 + 0 | SUBPIECE | V2, V7 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x11003 + 0 | FLOAT_MULT | V3, V8 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x11004 + 0 | STORE | V5, V9, V10 | — | true | exact under CFG |
| O6 | B1 | ram:0x11005 + 0 | RETURN | V12 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | loaded 16-byte XMM vector | O1 | — |  | yes |
| V2 | SSA output | XMM0 | O2 | — |  | yes |
| V3 | SSA output | XMM0_Db | O3 | — |  | yes |
| V4 | SSA output | XMM0_Db | O4 | — |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x2000:8 | — | 0x2000 |  | yes |
| V7 | constant | 0x4:4 | — | 0x4 |  | yes |
| V8 | constant | 0x40000000:4 | — | 0x40000000 |  | yes |
| V9 | constant | 0x3000:8 | — | 0x3000 |  | yes |
| V10 | register composition | XMM0 | O4 | — | V11, V4; write XMM0_Db; preserve other bits | yes |
| V11 | register composition | XMM0 | O3 | — | V2, V3; write XMM0_Db; preserve other bits | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| XMM0 slice at byte +0 (register offset 0x100, 4 bytes) | proven no | 4 adjacent byte-level facts |
| XMM0 (register offset 0x100, 16 bytes) | proven no | Exact tracked range |
| XMM0_Db (register offset 0x104, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| XMM0 slice at byte +8 (register offset 0x108, 8 bytes) | proven no | 8 adjacent byte-level facts |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | LOAD | V6 | V1 | 16 | none observed | no |
| M2 | O5 | STORE | V9 | V10 | 16 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: xmm_second_lane_memory / V1 SSA output / loaded 16-byte XMM vector

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("xmm_second_lane_memory / V1 SSA output<br/>loaded 16-byte XMM vector<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V5(["xmm_second_lane_memory / V5 constant<br/>0x1:8<br/>0x1"])
class F0_V5 constantValue;
F0_V6(["xmm_second_lane_memory / V6 constant<br/>0x2000:8<br/>0x2000"])
class F0_V6 constantValue;
F0_O1["xmm_second_lane_memory / O1 LOAD<br/>ram:0x11000<br/>writes loaded 16-byte XMM vector<br/>inputs 0x1:8, 0x2000:8"]
class F0_O1 loadStoreOperation;
F0_O1 -->|value / def-use / must| F0_V5
F0_O1 -->|address / must| F0_V6
F0_V1 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: xmm_second_lane_memory / V5 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F0_V5 -.->|incomplete frontier| F0_V1_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **10**; nodes: **10**; edges: **11**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("xmm_second_lane_memory / V1 SSA output<br/>loaded 16-byte XMM vector<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["xmm_second_lane_memory / V2 SSA output<br/>XMM0<br/>def O2"])
F0_V3(["xmm_second_lane_memory / V3 SSA output<br/>XMM0_Db<br/>def O3"])
F0_V4(["xmm_second_lane_memory / V4 SSA output<br/>XMM0_Db<br/>def O4"])
F0_V10(["xmm_second_lane_memory / V10 register composition<br/>XMM0<br/>def O4"])
F0_V11(["xmm_second_lane_memory / V11 register composition<br/>XMM0<br/>def O3"])
F0_O2["xmm_second_lane_memory / O2 COPY<br/>ram:0x11001<br/>writes XMM0<br/>inputs loaded 16-byte XMM vector"]
F0_O3["xmm_second_lane_memory / O3 SUBPIECE<br/>ram:0x11002<br/>writes XMM0_Db<br/>inputs XMM0, 0x4:4"]
F0_O4["xmm_second_lane_memory / O4 FLOAT_MULT<br/>ram:0x11003<br/>writes XMM0_Db<br/>inputs XMM0_Db, 0x40000000:4"]
F0_O5["xmm_second_lane_memory / O5 STORE<br/>ram:0x11004<br/>inputs 0x1:8, 0x3000:8, XMM0"]
class F0_O5 loadStoreOperation;
F0_V1 -->|value / def-use / must| F0_O2
F0_V2 -->|value / def-use / must| F0_V11
F0_V2 -->|value / def-use / must| F0_O3
F0_V3 -->|value / def-use / must| F0_V11
F0_V3 -->|value / def-use / must| F0_O4
F0_V4 -->|value / def-use / must| F0_V10
F0_V10 -->|value / def-use / must| F0_O5
F0_V11 -->|value / def-use / must| F0_V10
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F0_O4 -->|value / def-use / must| F0_V4
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: xmm_second_lane_memory / V4 SSA output / XMM0_Db

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **12**; nodes: **12**; edges: **11**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["xmm_second_lane_memory / V1 SSA output<br/>loaded 16-byte XMM vector<br/>def O1"])
F0_V2(["xmm_second_lane_memory / V2 SSA output<br/>XMM0<br/>def O2"])
F0_V3(["xmm_second_lane_memory / V3 SSA output<br/>XMM0_Db<br/>def O3"])
F0_V4(("xmm_second_lane_memory / V4 SSA output<br/>XMM0_Db<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V5(["xmm_second_lane_memory / V5 constant<br/>0x1:8<br/>0x1"])
class F0_V5 constantValue;
F0_V6(["xmm_second_lane_memory / V6 constant<br/>0x2000:8<br/>0x2000"])
class F0_V6 constantValue;
F0_V7(["xmm_second_lane_memory / V7 constant<br/>0x4:4<br/>0x4"])
class F0_V7 constantValue;
F0_V8(["xmm_second_lane_memory / V8 constant<br/>0x40000000:4<br/>0x40000000"])
class F0_V8 constantValue;
F0_O1["xmm_second_lane_memory / O1 LOAD<br/>ram:0x11000<br/>writes loaded 16-byte XMM vector<br/>inputs 0x1:8, 0x2000:8"]
class F0_O1 loadStoreOperation;
F0_O2["xmm_second_lane_memory / O2 COPY<br/>ram:0x11001<br/>writes XMM0<br/>inputs loaded 16-byte XMM vector"]
F0_O3["xmm_second_lane_memory / O3 SUBPIECE<br/>ram:0x11002<br/>writes XMM0_Db<br/>inputs XMM0, 0x4:4"]
F0_O4["xmm_second_lane_memory / O4 FLOAT_MULT<br/>ram:0x11003<br/>writes XMM0_Db<br/>inputs XMM0_Db, 0x40000000:4"]
F0_O2 -->|value / def-use / must| F0_V1
F0_O3 -->|value / def-use / must| F0_V2
F0_O4 -->|value / def-use / must| F0_V3
F0_O1 -->|value / def-use / must| F0_V5
F0_O1 -->|address / must| F0_V6
F0_O3 -->|value / def-use / must| F0_V7
F0_O4 -->|value / def-use / must| F0_V8
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_V3 -->|value / def-use / must| F0_O3
F0_V4 -->|value / def-use / must| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: xmm_second_lane_memory / V5 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F0_V5 -.->|incomplete frontier| F0_V4_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(("xmm_second_lane_memory / V4 SSA output<br/>XMM0_Db<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V10(["xmm_second_lane_memory / V10 register composition<br/>XMM0<br/>def O4"])
F0_O5["xmm_second_lane_memory / O5 STORE<br/>ram:0x11004<br/>inputs 0x1:8, 0x3000:8, XMM0"]
class F0_O5 loadStoreOperation;
F0_V4 -->|value / def-use / must| F0_V10
F0_V10 -->|value / def-use / must| F0_O5
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 3: xmm_second_lane_memory / V10 register composition / XMM0

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **14**; nodes: **14**; edges: **15**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["xmm_second_lane_memory / V1 SSA output<br/>loaded 16-byte XMM vector<br/>def O1"])
F0_V2(["xmm_second_lane_memory / V2 SSA output<br/>XMM0<br/>def O2"])
F0_V3(["xmm_second_lane_memory / V3 SSA output<br/>XMM0_Db<br/>def O3"])
F0_V4(["xmm_second_lane_memory / V4 SSA output<br/>XMM0_Db<br/>def O4"])
F0_V5(["xmm_second_lane_memory / V5 constant<br/>0x1:8<br/>0x1"])
class F0_V5 constantValue;
F0_V6(["xmm_second_lane_memory / V6 constant<br/>0x2000:8<br/>0x2000"])
class F0_V6 constantValue;
F0_V7(["xmm_second_lane_memory / V7 constant<br/>0x4:4<br/>0x4"])
class F0_V7 constantValue;
F0_V8(["xmm_second_lane_memory / V8 constant<br/>0x40000000:4<br/>0x40000000"])
class F0_V8 constantValue;
F0_V10(("xmm_second_lane_memory / V10 register composition<br/>XMM0<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V10 traversalOrigin;
F0_V11(["xmm_second_lane_memory / V11 register composition<br/>XMM0<br/>def O3"])
F0_O1["xmm_second_lane_memory / O1 LOAD<br/>ram:0x11000<br/>writes loaded 16-byte XMM vector<br/>inputs 0x1:8, 0x2000:8"]
class F0_O1 loadStoreOperation;
F0_O2["xmm_second_lane_memory / O2 COPY<br/>ram:0x11001<br/>writes XMM0<br/>inputs loaded 16-byte XMM vector"]
F0_O3["xmm_second_lane_memory / O3 SUBPIECE<br/>ram:0x11002<br/>writes XMM0_Db<br/>inputs XMM0, 0x4:4"]
F0_O4["xmm_second_lane_memory / O4 FLOAT_MULT<br/>ram:0x11003<br/>writes XMM0_Db<br/>inputs XMM0_Db, 0x40000000:4"]
F0_O2 -->|value / def-use / must| F0_V1
F0_V11 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V2
F0_V11 -->|value / def-use / must| F0_V3
F0_O4 -->|value / def-use / must| F0_V3
F0_V10 -->|value / def-use / must| F0_V4
F0_O1 -->|value / def-use / must| F0_V5
F0_O1 -->|address / must| F0_V6
F0_O3 -->|value / def-use / must| F0_V7
F0_O4 -->|value / def-use / must| F0_V8
F0_V10 -->|value / def-use / must| F0_V11
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_V3 -->|value / def-use / must| F0_O3
F0_V4 -->|value / def-use / must| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V10_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: xmm_second_lane_memory / V3 SSA output<br/>XMM0_Db<br/>def O3<br/>guard: unknown<br/>certainty: unknown"}}
F0_V3 -.->|incomplete frontier| F0_V10_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V10_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **2**; nodes: **2**; edges: **1**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V10(("xmm_second_lane_memory / V10 register composition<br/>XMM0<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V10 traversalOrigin;
F0_O5["xmm_second_lane_memory / O5 STORE<br/>ram:0x11004<br/>inputs 0x1:8, 0x3000:8, XMM0"]
class F0_O5 loadStoreOperation;
F0_V10 -->|value / def-use / must| F0_O5
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

