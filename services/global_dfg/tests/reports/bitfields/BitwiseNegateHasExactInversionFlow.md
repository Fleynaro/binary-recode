# Global DFG Integration Report: BitwiseNegateHasExactInversionFlow

Distinguishes P-code bitwise inversion from arithmetic two's-complement negation.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["bitwise_negate_range<br/>ram:0x1f100"])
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
| bitwise_negate_range | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| bitwise_negate_range | ram:0x1f100 | 1 | 5 | 7 | 0 | 2 | yes |

## Query observations

- P-code INT_NEGATE maps each source bit to the same destination bit with inversion semantics.
- The selected unaligned range [3,10) is exact in both forward and backward queries.
- INT_2COMP remains computed carry support: an output bit depends on the input prefix through that bit.
- The route must not be reduced to a copy or confused with INT_NEGATE.

## Function bitwise_negate_range

Entry: ram:0x1f100; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint16_t invert_selected_bits(uint16_t source) {
    uint16_t result = (uint16_t)~source;
    uint16_t arithmetic_negation = (uint16_t)(0u - source);
    store16(0x9020, result);
    store16(0x9022, arithmetic_negation);
    return result;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1f100 | 0 | INT_NEGATE | u_540:2 | source_word |
| ram:0x1f101 | 0 | INT_2COMP | u_548:2 | source_word |
| ram:0x1f102 | 0 | STORE | — | 0x1:8, 0x9020:8, u_540:2 |
| ram:0x1f103 | 0 | STORE | — | 0x1:8, 0x9022:8, u_548:2 |
| ram:0x1f104 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x1f100 … ram:0x1f104\nops=5"]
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
F0_V3["V3 local entry\nsource_word"]
class F0_V3 entryPoint;
F0_V4["V4 constant\n0x1:8\n0x1"]
class F0_V4 constantValue;
F0_V5["V5 constant\n0x9020:8\n0x9020"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x9022:8\n0x9022"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x0:8\n0x0"]
class F0_V7 constantValue;
F0_O1["O1 INT_NEGATE\nB1"]
F0_O2["O2 INT_2COMP\nB1"]
F0_O3["O3 STORE\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 STORE\nB1"]
class F0_O4 loadStoreOperation;
F0_O5["O5 RETURN\nB1"]
F0_V3 -->|input 0| F0_O1
F0_V3 -->|input 0| F0_O2
F0_V4 -->|input 0| F0_O3
F0_V5 -->|input 1| F0_O3
F0_O1 -->|writes u_540:2 / input 2| F0_O3
F0_V4 -->|input 0| F0_O4
F0_V6 -->|input 1| F0_O4
F0_O2 -->|writes u_548:2 / input 2| F0_O4
F0_V7 -->|input 0| F0_O5
F0_GM_ram_36896_2{{"GLOBAL ram [0x9020, 0x9022&#41;"}}
class F0_GM_ram_36896_2 globalMemory;
F0_O3 -->|STORE writes ram:0x9020 &#40;2 bytes&#41;| F0_GM_ram_36896_2
F0_GM_ram_36898_2{{"GLOBAL ram [0x9022, 0x9024&#41;"}}
class F0_GM_ram_36898_2 globalMemory;
F0_O4 -->|STORE writes ram:0x9022 &#40;2 bytes&#41;| F0_GM_ram_36898_2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1f100 + 0 | INT_NEGATE | V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x1f101 + 0 | INT_2COMP | V3 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x1f102 + 0 | STORE | V4, V5, V1 | — | true | exact under CFG |
| O4 | B1 | ram:0x1f103 + 0 | STORE | V4, V6, V2 | — | true | exact under CFG |
| O5 | B1 | ram:0x1f104 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_540:2 | O1 | — |  | yes |
| V2 | SSA output | u_548:2 | O2 | — |  | yes |
| V3 | local entry | source_word | — | — |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0x9020:8 | — | 0x9020 |  | yes |
| V6 | constant | 0x9022:8 | — | 0x9022 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| source_word (register offset 0xa0, 2 bytes) | O1 INT_NEGATE input[0] | V3 | source_word (register offset 0xa0, 2 bytes) |
| source_word (register offset 0xa0, 2 bytes) | O2 INT_2COMP input[0] | V3 | source_word (register offset 0xa0, 2 bytes) |
| source_word (register offset 0xa0, 2 bytes) | O3 STORE input[2] | V1 | u_540:2 |
| source_word (register offset 0xa0, 2 bytes) | O4 STORE input[2] | V2 | u_548:2 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| source_word (register offset 0xa0, 2 bytes) | must read | Exact range and 2 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V5 | V1 | 2 | none observed | no |
| M2 | O4 | STORE | V6 | V2 | 2 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: bitwise_negate_range / V1 SSA output / u_540:2

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **4**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("bitwise_negate_range / V1 SSA output<br/>u_540:2<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V3(["bitwise_negate_range / V3 local entry<br/>source_word"])
class F0_V3 entryPoint;
F0_O1["bitwise_negate_range / O1 INT_NEGATE<br/>ram:0x1f100<br/>writes u_540:2<br/>inputs source_word"]
F0_O1 -->|value / def-use / must| F0_V3
F0_V1 -->|value / def-use / must| F0_O1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **2**; nodes: **2**; edges: **1**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("bitwise_negate_range / V1 SSA output<br/>u_540:2<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_O3["bitwise_negate_range / O3 STORE<br/>ram:0x1f102<br/>inputs 0x1:8, 0x9020:8, u_540:2"]
class F0_O3 loadStoreOperation;
F0_V1 -->|value / def-use / must| F0_O3
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: bitwise_negate_range / V3 / source_word / selected bits [3,10)

#### Backward value-flow traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["bitwise_negate_range / V3 local entry<br/>source_word<br/>selected bits [3,10&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_FRONTIER0(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: bitwise_negate_range / V3 local entry<br/>source_word<br/>selected bits: [3,10&#41;<br/>certainty: unknown"])
VF0_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;3,10&#41; / role payload / Function-entry value has no matched caller binding in the installed graph set / mapping unresolved / unknown| VF0_B_FRONTIER0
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
VF0_F_N0(["bitwise_negate_range / O3 STORE<br/>ram:0x1f102<br/>inputs 0x1:8, 0x9020:8, u_540:2<br/>selected bits [3,10&#41;"])
VF0_F_N2(["bitwise_negate_range / O4 STORE<br/>ram:0x1f103<br/>inputs 0x1:8, 0x9022:8, u_548:2<br/>selected bits [3,16&#41;"])
VF0_F_N1(["bitwise_negate_range / V1 SSA output<br/>u_540:2<br/>def O1<br/>selected bits [3,10&#41;"])
VF0_F_N3(["bitwise_negate_range / V2 SSA output<br/>u_548:2<br/>def O2<br/>selected bits [3,16&#41;"])
VF0_F_N4(["bitwise_negate_range / V3 local entry<br/>source_word<br/>selected bits [3,10&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_N1 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by bitwise_negate_range / O3 STORE<br/>ram:0x1f102<br/>inputs 0x1:8, 0x9020:8, u_540:2| VF0_F_N0
VF0_F_N3 -->|exact identity / source bits &#91;3,16&#41; to destination bits &#91;3,16&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by bitwise_negate_range / O4 STORE<br/>ram:0x1f103<br/>inputs 0x1:8, 0x9022:8, u_548:2| VF0_F_N2
VF0_F_N4 -->|bit inversion / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / INT_NEGATE / role payload / INT_NEGATE inverts each selected bit / witnessed by bitwise_negate_range / O1 INT_NEGATE<br/>ram:0x1f100<br/>writes u_540:2<br/>inputs source_word| VF0_F_N1
VF0_F_N4 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;3,10&#41; to destination bits &#91;3,16&#41; / INT_2COMP / role payload / INT_2COMP carry/borrow support; destination bits are computed / conservative support / witnessed by bitwise_negate_range / O2 INT_2COMP<br/>ram:0x1f101<br/>writes u_548:2<br/>inputs source_word| VF0_F_N3
class VF0_F_N0 loadStoreOperation;
class VF0_F_N2 loadStoreOperation;
class VF0_F_N4 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 2: bitwise_negate_range / V1 / u_540:2 / selected bits [3,10)

#### Backward value-flow traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; visited states: **2**; transitions: **2**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N0(["bitwise_negate_range / V1 SSA output<br/>u_540:2<br/>def O1<br/>selected bits [3,10&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_N1(["bitwise_negate_range / V3 local entry<br/>source_word<br/>selected bits [3,10&#41;"])
VF1_B_FRONTIER1(["External or unresolved source frontier"])
VF1_B_STOP0(["Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: bitwise_negate_range / V3 local entry<br/>source_word<br/>selected bits: [3,10&#41;<br/>certainty: unknown"])
VF1_B_N0 -->|bit inversion / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / INT_NEGATE / role payload / INT_NEGATE inverts each selected bit / witnessed by bitwise_negate_range / O1 INT_NEGATE<br/>ram:0x1f100<br/>writes u_540:2<br/>inputs source_word| VF1_B_N1
VF1_B_N1 -.->|unresolved dependency / source bits none to destination bits &#91;3,10&#41; / role payload / Function-entry value has no matched caller binding in the installed graph set / mapping unresolved / unknown| VF1_B_FRONTIER1
VF1_B_N1 -.->|incomplete frontier / no_caller_for_implicit_entry / unknown| VF1_B_STOP0
class VF1_B_N0 valueFlowOrigin;
class VF1_B_N1 entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_B_FRONTIER1 flowFrontier;
class VF1_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **1**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N0(["bitwise_negate_range / O3 STORE<br/>ram:0x1f102<br/>inputs 0x1:8, 0x9020:8, u_540:2<br/>selected bits [3,10&#41;"])
VF1_F_N1(["bitwise_negate_range / V1 SSA output<br/>u_540:2<br/>def O1<br/>selected bits [3,10&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_F_N1 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by bitwise_negate_range / O3 STORE<br/>ram:0x1f102<br/>inputs 0x1:8, 0x9020:8, u_540:2| VF1_F_N0
class VF1_F_N0 loadStoreOperation;
class VF1_F_N1 valueFlowOrigin;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 3: bitwise_negate_range / V2 / u_548:2 / selected bits [3,10)

#### Backward value-flow traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; visited states: **2**; transitions: **2**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_B_N0(["bitwise_negate_range / V2 SSA output<br/>u_548:2<br/>def O2<br/>selected bits [3,10&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_B_N1(["bitwise_negate_range / V3 local entry<br/>source_word<br/>selected bits [0,10&#41;"])
VF2_B_FRONTIER1(["External or unresolved source frontier"])
VF2_B_STOP0(["Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: bitwise_negate_range / V3 local entry<br/>source_word<br/>selected bits: [0,10&#41;<br/>certainty: unknown"])
VF2_B_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,10&#41; to destination bits &#91;3,10&#41; / INT_2COMP / role payload / INT_2COMP output may depend on all lower input bits / conservative support / witnessed by bitwise_negate_range / O2 INT_2COMP<br/>ram:0x1f101<br/>writes u_548:2<br/>inputs source_word| VF2_B_N1
VF2_B_N1 -.->|unresolved dependency / source bits none to destination bits &#91;0,10&#41; / role payload / Function-entry value has no matched caller binding in the installed graph set / mapping unresolved / unknown| VF2_B_FRONTIER1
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
VF2_F_N0(["bitwise_negate_range / O4 STORE<br/>ram:0x1f103<br/>inputs 0x1:8, 0x9022:8, u_548:2<br/>selected bits [3,10&#41;"])
VF2_F_N1(["bitwise_negate_range / V2 SSA output<br/>u_548:2<br/>def O2<br/>selected bits [3,10&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_F_N1 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by bitwise_negate_range / O4 STORE<br/>ram:0x1f103<br/>inputs 0x1:8, 0x9022:8, u_548:2| VF2_F_N0
class VF2_F_N0 loadStoreOperation;
class VF2_F_N1 valueFlowOrigin;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

