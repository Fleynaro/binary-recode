# Global DFG Integration Report: M14ThunkDeltaMinus0x10

A receiver is adjusted by -0x10 and then advanced by +0x20 before a field read. The semantic graph must retain each address step as a signed relation while reporting the net field offset.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["m14_adjusted_receiver_reader<br/>ram:0x81e000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-3c23d932051982e4c0555421c92f9ff75e66e8086237f43d07a7184b8768db87` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| m14_adjusted_receiver_reader | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| m14_adjusted_receiver_reader | ram:0x81e000 | 1 | 5 | 9 | 0 | 1 | yes |

## Query observations

No interprocedural query was required for this report.


## Function m14_adjusted_receiver_reader

Entry: ram:0x81e000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int read_adjusted(unsigned char *complete) {
    unsigned char *view = complete - 0x10;
    return *(unsigned int *)(view + 0x20);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x81e000 | 0 | INT_ADD | u_81e100:8 | RCX, 0xfffffffffffffff0:8 |
| ram:0x81e000 | 1 | INT_ADD | u_81e108:8 | u_81e100:8, 0x20:8 |
| ram:0x81e000 | 2 | LOAD | u_81e110:4 | 0x1:8, u_81e108:8 |
| ram:0x81e000 | 3 | COPY | register:0x0:4 | u_81e110:4 |
| ram:0x81e000 | 4 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x81e000 … ram:0x81e000\nops=5"]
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
F0_V4["V4 SSA output\nregister:0x0:4"]
F0_V5["V5 local entry\nRCX"]
class F0_V5 entryPoint;
F0_V6["V6 constant\n0xfffffffffffffff0:8\n0xfffffffffffffff0"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x20:8\n0x20"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x1:8\n0x1"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x0:8\n0x0"]
class F0_V9 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 LOAD\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 COPY\nB1"]
F0_O5["O5 RETURN\nB1"]
F0_V5 -->|input 0| F0_O1
F0_V6 -->|input 1| F0_O1
F0_O1 -->|writes u_81e100:8 / input 0| F0_O2
F0_V7 -->|input 1| F0_O2
F0_V8 -->|input 0| F0_O3
F0_O2 -->|writes u_81e108:8 / input 1| F0_O3
F0_O3 -->|writes u_81e110:4 / input 0| F0_O4
F0_O4 -->|writes register:0x0:4| F0_V4
F0_V9 -->|input 0| F0_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x81e000 + 0 | INT_ADD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x81e000 + 1 | INT_ADD | V1, V7 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x81e000 + 2 | LOAD | V8, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x81e000 + 3 | COPY | V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x81e000 + 4 | RETURN | V9 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_81e100:8 | O1 | — |  | yes |
| V2 | SSA output | u_81e108:8 | O2 | — |  | yes |
| V3 | SSA output | u_81e110:4 | O3 | — |  | yes |
| V4 | SSA output | register:0x0:4 | O4 | — |  | yes |
| V5 | local entry | RCX | — | — |  | yes |
| V6 | constant | 0xfffffffffffffff0:8 | — | 0xfffffffffffffff0 |  | yes |
| V7 | constant | 0x20:8 | — | 0x20 |  | yes |
| V8 | constant | 0x1:8 | — | 0x1 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 INT_ADD input[0] | V1 | u_81e100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 LOAD input[1] | V2 | u_81e108:8 |
| RCX (register offset 0x8, 8 bytes) | O4 COPY input[0] | V3 | u_81e110:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V2 | V3 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: m14_adjusted_receiver_reader / V1 SSA output / u_81e100:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("m14_adjusted_receiver_reader / V1 SSA output<br/>u_81e100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V5(["m14_adjusted_receiver_reader / V5 local entry<br/>RCX"])
class F0_V5 entryPoint;
F0_V6(["m14_adjusted_receiver_reader / V6 constant<br/>0xfffffffffffffff0:8<br/>0xfffffffffffffff0"])
class F0_V6 constantValue;
F0_O1["m14_adjusted_receiver_reader / O1 INT_ADD<br/>ram:0x81e000<br/>writes u_81e100:8<br/>inputs RCX, 0xfffffffffffffff0:8"]
F0_O1 -->|value / def-use / must| F0_V5
F0_O1 -->|value / def-use / must| F0_V6
F0_V1 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: m14_adjusted_receiver_reader / V5 local entry<br/>RCX<br/>guard: unknown<br/>certainty: unknown"}}
F0_V5 -.->|incomplete frontier| F0_V1_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **7**; nodes: **7**; edges: **6**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("m14_adjusted_receiver_reader / V1 SSA output<br/>u_81e100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["m14_adjusted_receiver_reader / V2 SSA output<br/>u_81e108:8<br/>def O2"])
F0_V3(["m14_adjusted_receiver_reader / V3 SSA output<br/>u_81e110:4<br/>def O3"])
F0_V4(["m14_adjusted_receiver_reader / V4 SSA output<br/>register:0x0:4<br/>def O4"])
F0_O2["m14_adjusted_receiver_reader / O2 INT_ADD<br/>ram:0x81e000<br/>writes u_81e108:8<br/>inputs u_81e100:8, 0x20:8"]
F0_O3["m14_adjusted_receiver_reader / O3 LOAD<br/>ram:0x81e000<br/>writes u_81e110:4<br/>inputs 0x1:8, u_81e108:8"]
class F0_O3 loadStoreOperation;
F0_O4["m14_adjusted_receiver_reader / O4 COPY<br/>ram:0x81e000<br/>writes register:0x0:4<br/>inputs u_81e110:4"]
F0_V1 -->|value / def-use / must| F0_O2
F0_V2 -->|address / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O4
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F0_O4 -->|value / def-use / must| F0_V4
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

