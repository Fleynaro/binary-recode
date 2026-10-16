# Global DFG Integration Report: LoadedPointerCreatesDistinctPointeeFieldOwner

A pointer slot and the object reached through its loaded contents produce distinct owner views and separate field-offset evidence.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["pointer_slot_child<br/>ram:0x970000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-ff29ec0e87c84918fb214c34e0f18e224399297c586e58dbc27ada7e4da69d02` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| pointer_slot_child | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| pointer_slot_child | ram:0x970000 | 1 | 5 | 8 | 0 | 2 | yes |

## Query observations

- Forward traversal from the first LOAD result reaches the child-address calculation and then the second LOAD's address input.

## Function pointer_slot_child

Entry: ram:0x970000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Child { unsigned int value_0x08; };
struct Owner { Child *field_0x00; };
unsigned int read_child(Owner *owner) { return owner->field_0x00->value_0x08; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x970000 | 0 | INT_ADD | u_970100:8 | RCX, 0x0:8 |
| ram:0x970000 | 1 | LOAD | u_970108:8 | 0x1:8, u_970100:8 |
| ram:0x970000 | 2 | INT_ADD | u_970110:8 | u_970108:8, 0x8:8 |
| ram:0x970000 | 3 | LOAD | u_970118:4 | 0x1:8, u_970110:8 |
| ram:0x970000 | 4 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x970000 … ram:0x970000\nops=5"]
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
F0_V4["V4 SSA output\nu_970118:4"]
F0_V5["V5 local entry\nRCX"]
class F0_V5 entryPoint;
F0_V6["V6 constant\n0x0:8\n0x0"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x1:8\n0x1"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x8:8\n0x8"]
class F0_V8 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_ADD\nB1"]
F0_O4["O4 LOAD\nB1"]
class F0_O4 loadStoreOperation;
F0_O5["O5 RETURN\nB1"]
F0_V5 -->|input 0| F0_O1
F0_V6 -->|input 1| F0_O1
F0_V7 -->|input 0| F0_O2
F0_O1 -->|writes u_970100:8 / input 1| F0_O2
F0_O2 -->|writes u_970108:8 / input 0| F0_O3
F0_V8 -->|input 1| F0_O3
F0_V7 -->|input 0| F0_O4
F0_O3 -->|writes u_970110:8 / input 1| F0_O4
F0_O4 -->|writes u_970118:4| F0_V4
F0_V6 -->|input 0| F0_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x970000 + 0 | INT_ADD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x970000 + 1 | LOAD | V7, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x970000 + 2 | INT_ADD | V2, V8 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x970000 + 3 | LOAD | V7, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x970000 + 4 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_970100:8 | O1 | — |  | yes |
| V2 | SSA output | u_970108:8 | O2 | — |  | yes |
| V3 | SSA output | u_970110:8 | O3 | — |  | yes |
| V4 | SSA output | u_970118:4 | O4 | — |  | yes |
| V5 | local entry | RCX | — | — |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
| V8 | constant | 0x8:8 | — | 0x8 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_970100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V2 | u_970108:8 |
| RCX (register offset 0x8, 8 bytes) | O4 LOAD input[1] | V3 | u_970110:8 |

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
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |
| M2 | O4 | LOAD | V3 | V4 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: pointer_slot_child / V2 SSA output / u_970108:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["pointer_slot_child / V1 SSA output<br/>u_970100:8<br/>def O1"])
F0_V2(("pointer_slot_child / V2 SSA output<br/>u_970108:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V5(["pointer_slot_child / V5 local entry<br/>RCX"])
class F0_V5 entryPoint;
F0_V6(["pointer_slot_child / V6 constant<br/>0x0:8<br/>0x0"])
class F0_V6 constantValue;
F0_V7(["pointer_slot_child / V7 constant<br/>0x1:8<br/>0x1"])
class F0_V7 constantValue;
F0_O1["pointer_slot_child / O1 INT_ADD<br/>ram:0x970000<br/>writes u_970100:8<br/>inputs RCX, 0x0:8"]
F0_O2["pointer_slot_child / O2 LOAD<br/>ram:0x970000<br/>writes u_970108:8<br/>inputs 0x1:8, u_970100:8"]
class F0_O2 loadStoreOperation;
F0_O2 -->|address / must| F0_V1
F0_O1 -->|value / def-use / must| F0_V5
F0_O1 -->|value / def-use / must| F0_V6
F0_O2 -->|value / def-use / must| F0_V7
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: pointer_slot_child / V7 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F0_V7 -.->|incomplete frontier| F0_V2_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("pointer_slot_child / V2 SSA output<br/>u_970108:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V3(["pointer_slot_child / V3 SSA output<br/>u_970110:8<br/>def O3"])
F0_V4(["pointer_slot_child / V4 SSA output<br/>u_970118:4<br/>def O4"])
F0_O3["pointer_slot_child / O3 INT_ADD<br/>ram:0x970000<br/>writes u_970110:8<br/>inputs u_970108:8, 0x8:8"]
F0_O4["pointer_slot_child / O4 LOAD<br/>ram:0x970000<br/>writes u_970118:4<br/>inputs 0x1:8, u_970110:8"]
class F0_O4 loadStoreOperation;
F0_V2 -->|value / def-use / must| F0_O3
F0_V3 -->|address / must| F0_O4
F0_O3 -->|value / def-use / must| F0_V3
F0_O4 -->|value / def-use / must| F0_V4
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

