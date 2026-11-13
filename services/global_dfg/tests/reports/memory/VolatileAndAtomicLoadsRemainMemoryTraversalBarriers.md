# Global DFG Integration Report: VolatileAndAtomicLoadsRemainMemoryTraversalBarriers

Two functions each store a known constant before loading the same range. One LOAD is volatile and the other is atomic; backward value traversal must preserve each access as an explicit uncertainty barrier even though the graph contains no earlier unknown call.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["volatile_load_barrier<br/>ram:0x91c000"])
CALL_F1(["atomic_load_barrier<br/>ram:0x91d000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| volatile_load_barrier | none | no | none |
| atomic_load_barrier | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| volatile_load_barrier | ram:0x91c000 | 1 | 4 | 5 | 0 | 2 | yes |
| atomic_load_barrier | ram:0x91d000 | 1 | 4 | 5 | 0 | 2 | yes |

## Query observations

- A volatile LOAD reports the volatile_memory_access frontier even when a known STORE precedes it.
- An atomic LOAD independently reports atomic_memory_access for the same reason.
- The service keeps both operations and their stored values in the canonical graphs; the traversal result does not claim that an externally observable or concurrent read is an exact snapshot.

## Function volatile_load_barrier

Entry: ram:0x91c000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t volatile_load_barrier(void) {
    *(uint32_t *)0xa600 = 0x42;
    return *(volatile uint32_t *)0xa600;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x91c000 | 0 | STORE | — | 0x1:8, 0xa600:8, 0x42:4 |
| ram:0x91c001 | 0 | LOAD | volatile read value | 0x1:8, 0xa600:8 |
| ram:0x91c002 | 0 | COPY | volatile return value | volatile read value |
| ram:0x91c003 | 0 | RETURN | — | volatile return value |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x91c000 … ram:0x91c003\nops=4"]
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
F0_V3["V3 constant\n0x1:8\n0x1"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0xa600:8\n0xa600"]
class F0_V4 constantValue;
F0_V5["V5 constant\n0x42:4\n0x42"]
class F0_V5 constantValue;
F0_O1["O1 STORE\nB1"]
class F0_O1 loadStoreOperation;
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 COPY\nB1"]
F0_O4["O4 RETURN\nB1"]
F0_V3 -->|input 0| F0_O1
F0_V4 -->|input 1| F0_O1
F0_V5 -->|input 2| F0_O1
F0_V3 -->|input 0| F0_O2
F0_V4 -->|input 1| F0_O2
F0_O2 -->|writes volatile read value / input 0| F0_O3
F0_O3 -->|writes volatile return value / input 0| F0_O4
F0_GM_ram_42496_4{{"GLOBAL ram [0xa600, 0xa604&#41;"}}
class F0_GM_ram_42496_4 globalMemory;
F0_O1 -->|STORE writes ram:0xa600 &#40;4 bytes&#41;| F0_GM_ram_42496_4
F0_GM_ram_42496_4 -->|LOAD reads ram:0xa600 &#40;4 bytes&#41;| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x91c000 + 0 | STORE | V3, V4, V5 | — | true | exact under CFG |
| O2 | B1 | ram:0x91c001 + 0 | LOAD [volatile] | V3, V4 | V1 | true | exact under CFG |
| O3 | B1 | ram:0x91c002 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O4 | B1 | ram:0x91c003 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | volatile read value | O2 | — |  | yes |
| V2 | SSA output | volatile return value | O3 | — |  | yes |
| V3 | constant | 0x1:8 | — | 0x1 |  | yes |
| V4 | constant | 0xa600:8 | — | 0xa600 |  | yes |
| V5 | constant | 0x42:4 | — | 0x42 |  | yes |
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
| volatile return value (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | STORE | V4 | V5 | 4 | none observed | no |
| M2 | O2 | LOAD | V4 | V1 | 4 | M1 | no |

## Function atomic_load_barrier

Entry: ram:0x91d000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t atomic_load_barrier(void) {
    *(uint32_t *)0xa700 = 0x24;
    return atomic_load((uint32_t *)0xa700);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x91d000 | 0 | STORE | — | 0x1:8, 0xa700:8, 0x24:4 |
| ram:0x91d001 | 0 | LOAD | atomic read value | 0x1:8, 0xa700:8 |
| ram:0x91d002 | 0 | COPY | atomic return value | atomic read value |
| ram:0x91d003 | 0 | RETURN | — | atomic return value |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x91d000 … ram:0x91d003\nops=4"]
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
F1_V3["V3 constant\n0x1:8\n0x1"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0xa700:8\n0xa700"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x24:4\n0x24"]
class F1_V5 constantValue;
F1_O1["O1 STORE\nB1"]
class F1_O1 loadStoreOperation;
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 COPY\nB1"]
F1_O4["O4 RETURN\nB1"]
F1_V3 -->|input 0| F1_O1
F1_V4 -->|input 1| F1_O1
F1_V5 -->|input 2| F1_O1
F1_V3 -->|input 0| F1_O2
F1_V4 -->|input 1| F1_O2
F1_O2 -->|writes atomic read value / input 0| F1_O3
F1_O3 -->|writes atomic return value / input 0| F1_O4
F1_GM_ram_42752_4{{"GLOBAL ram [0xa700, 0xa704&#41;"}}
class F1_GM_ram_42752_4 globalMemory;
F1_O1 -->|STORE writes ram:0xa700 &#40;4 bytes&#41;| F1_GM_ram_42752_4
F1_GM_ram_42752_4 -->|LOAD reads ram:0xa700 &#40;4 bytes&#41;| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x91d000 + 0 | STORE | V3, V4, V5 | — | true | exact under CFG |
| O2 | B1 | ram:0x91d001 + 0 | LOAD [atomic] | V3, V4 | V1 | true | exact under CFG |
| O3 | B1 | ram:0x91d002 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O4 | B1 | ram:0x91d003 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | atomic read value | O2 | — |  | yes |
| V2 | SSA output | atomic return value | O3 | — |  | yes |
| V3 | constant | 0x1:8 | — | 0x1 |  | yes |
| V4 | constant | 0xa700:8 | — | 0xa700 |  | yes |
| V5 | constant | 0x24:4 | — | 0x24 |  | yes |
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
| atomic return value (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | STORE | V4 | V5 | 4 | none observed | no |
| M2 | O2 | LOAD | V4 | V1 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: volatile_load_barrier / V1 SSA output / volatile read value

#### Backward traversal

Completeness: **partial**; reason: `volatile_memory_access`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("volatile_load_barrier / V1 SSA output<br/>volatile read value<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V3(["volatile_load_barrier / V3 constant<br/>0x1:8<br/>0x1"])
class F0_V3 constantValue;
F0_V4(["volatile_load_barrier / V4 constant<br/>0xa600:8<br/>0xa600"])
class F0_V4 constantValue;
F0_O2["volatile_load_barrier / O2 LOAD<br/>ram:0x91c001<br/>writes volatile read value<br/>inputs 0x1:8, 0xa600:8"]
class F0_O2 loadStoreOperation;
F0_O2 -->|value / def-use / must| F0_V3
F0_O2 -->|address / must| F0_V4
F0_V1 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: volatile_memory_access<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("volatile_load_barrier / V1 SSA output<br/>volatile read value<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["volatile_load_barrier / V2 SSA output<br/>volatile return value<br/>def O3"])
F0_O3["volatile_load_barrier / O3 COPY<br/>ram:0x91c002<br/>writes volatile return value<br/>inputs volatile read value"]
F0_O4["volatile_load_barrier / O4 RETURN<br/>ram:0x91c003<br/>inputs volatile return value"]
F0_V1 -->|value / def-use / must| F0_O3
F0_V2 -->|value / def-use / must| F0_O4
F0_O3 -->|value / def-use / must| F0_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: atomic_load_barrier / V1 SSA output / atomic read value

#### Backward traversal

Completeness: **partial**; reason: `atomic_memory_access`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(("atomic_load_barrier / V1 SSA output<br/>atomic read value<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_V3(["atomic_load_barrier / V3 constant<br/>0x1:8<br/>0x1"])
class F1_V3 constantValue;
F1_V4(["atomic_load_barrier / V4 constant<br/>0xa700:8<br/>0xa700"])
class F1_V4 constantValue;
F1_O2["atomic_load_barrier / O2 LOAD<br/>ram:0x91d001<br/>writes atomic read value<br/>inputs 0x1:8, 0xa700:8"]
class F1_O2 loadStoreOperation;
F1_O2 -->|value / def-use / must| F1_V3
F1_O2 -->|address / must| F1_V4
F1_V1 -->|value / def-use / must| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: atomic_memory_access<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(("atomic_load_barrier / V1 SSA output<br/>atomic read value<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_V2(["atomic_load_barrier / V2 SSA output<br/>atomic return value<br/>def O3"])
F1_O3["atomic_load_barrier / O3 COPY<br/>ram:0x91d002<br/>writes atomic return value<br/>inputs atomic read value"]
F1_O4["atomic_load_barrier / O4 RETURN<br/>ram:0x91d003<br/>inputs atomic return value"]
F1_V1 -->|value / def-use / must| F1_O3
F1_V2 -->|value / def-use / must| F1_O4
F1_O3 -->|value / def-use / must| F1_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
