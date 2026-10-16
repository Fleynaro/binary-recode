# Global DFG Integration Report: BackwardAddressJoinKeepsAcyclicGuardedPhi

A non-null-style branch assigns an adjusted RAX value in a later-address block, then joins an unchanged fallthrough state at an earlier address. The CFG must preserve both edge-indexed states without inventing a loop.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["backward_address_join<br/>ram:0xc100"])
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
| backward_address_join | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| backward_address_join | ram:0xc100 | 4 | 8 | 11 | 0 | 0 | yes |

## Query observations

- The join reads an edge-indexed RAX PHI with both predecessor edges.
- The later-address adjustment block is not labeled a loop header and retains its exact selector guard.
- The unchanged and incremented values remain separate inputs to the joined machine state.

## Function backward_address_join

Entry: ram:0xc100; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t backward_address_join(uint64_t selector, uint64_t value) {
    uint64_t joined;
    if (selector != 0U) {
        value += 1U;
    }
    joined = value;
    return joined;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xc100 | 0 | INT_NOTEQUAL | u_10:1 | selector, 0x0:8 |
| ram:0xc101 | 0 | CBRANCH | — | 0xc105:8, u_10:1 |
| ram:0xc102 | 0 | BRANCH | — | 0xc103:8 |
| ram:0xc103 | 0 | COPY | u_30:8 | RAX |
| ram:0xc104 | 0 | RETURN | — | 0x0:8 |
| ram:0xc105 | 0 | INT_ADD | u_20:8 | RAX, 0x1:8 |
| ram:0xc106 | 0 | COPY | RAX | u_20:8 |
| ram:0xc107 | 0 | BRANCH | — | 0xc103:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xc100 … ram:0xc101\nops=2"]
F0_B2["B2\nram:0xc102 … ram:0xc102\nops=1"]
F0_B3["B3\nram:0xc103 … ram:0xc104\nops=2"]
F0_B4["B4\nram:0xc105 … ram:0xc107\nops=3"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B4
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 unconditional / in-slot 0| F0_B3
F0_B4 -->|e5 unconditional / in-slot 1| F0_B3
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | selector != 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | selector == 0x0:8 | no |
| e4 | B2 | 0 | B3 | 0 | unconditional | true | no |
| e5 | B4 | 0 | B3 | 1 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V2["V2 SSA output\nu_30:8"]
F0_V5["V5 local entry\nselector"]
class F0_V5 entryPoint;
F0_V6["V6 constant\n0x0:8\n0x0"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0xc105:8\n0xc105"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0xc103:8\n0xc103"]
class F0_V8 constantValue;
F0_V9["V9 PHI\nRAX"]
F0_V10["V10 local entry\nRAX"]
class F0_V10 entryPoint;
F0_V11["V11 constant\n0x1:8\n0x1"]
class F0_V11 constantValue;
F0_O1["O1 INT_NOTEQUAL\nB1"]
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 BRANCH\nB2"]
F0_O4["O4 COPY\nB3"]
F0_O5["O5 RETURN\nB3"]
F0_O6["O6 INT_ADD\nB4"]
F0_O7["O7 COPY\nB4"]
F0_O8["O8 BRANCH\nB4"]
F0_V5 -->|input 0| F0_O1
F0_V6 -->|input 1| F0_O1
F0_V7 -->|input 0| F0_O2
F0_O1 -->|writes u_10:1 / input 1| F0_O2
F0_V8 -->|input 0| F0_O3
F0_V9 -->|input 0| F0_O4
F0_O4 -->|writes u_30:8| F0_V2
F0_V6 -->|input 0| F0_O5
F0_V10 -->|input 0| F0_O6
F0_V11 -->|input 1| F0_O6
F0_O6 -->|writes u_20:8 / input 0| F0_O7
F0_V8 -->|input 0| F0_O8
F0_V10 -->|phi e4 slot 0| F0_V9
F0_O7 -->|writes RAX / phi e5 slot 1| F0_V9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xc100 + 0 | INT_NOTEQUAL | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xc101 + 0 | CBRANCH | V7, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0xc102 + 0 | BRANCH | V8 | — | (true && selector == 0x0:8) | exact under CFG |
| O4 | B3 | ram:0xc103 + 0 | COPY | V9 | V2 | ((true && selector != 0x0:8) \|\| (true && selector == 0x0:8)) | exact under CFG |
| O5 | B3 | ram:0xc104 + 0 | RETURN | V6 | — | ((true && selector != 0x0:8) \|\| (true && selector == 0x0:8)) | exact under CFG |
| O6 | B4 | ram:0xc105 + 0 | INT_ADD | V10, V11 | V3 | (true && selector != 0x0:8) | exact under CFG |
| O7 | B4 | ram:0xc106 + 0 | COPY | V3 | V4 | (true && selector != 0x0:8) | exact under CFG |
| O8 | B4 | ram:0xc107 + 0 | BRANCH | V8 | — | (true && selector != 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_10:1 | O1 | — |  | yes |
| V2 | SSA output | u_30:8 | O4 | — |  | yes |
| V3 | SSA output | u_20:8 | O6 | — |  | yes |
| V4 | SSA output | RAX | O7 | — |  | yes |
| V5 | local entry | selector | — | — |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
| V7 | constant | 0xc105:8 | — | 0xc105 |  | yes |
| V8 | constant | 0xc103:8 | — | 0xc103 |  | yes |
| V9 | PHI | RAX | — | — | V10 via e4[slot 0], V4 via e5[slot 1] | yes |
| V10 | local entry | RAX | — | — |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| selector (register offset 0x8, 8 bytes) | O1 INT_NOTEQUAL input[0] | V5 | selector (register offset 0x8, 8 bytes) |
| selector (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V1 | u_10:1 |
| RAX (register offset 0x0, 8 bytes) | O4 COPY input[0] | V9 | RAX (register offset 0x0, 8 bytes) |
| RAX (register offset 0x0, 8 bytes) | O6 INT_ADD input[0] | V10 | RAX (register offset 0x0, 8 bytes) |
| RAX (register offset 0x0, 8 bytes) | O7 COPY input[0] | V3 | u_20:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | must read | Exact range and 8 byte facts agree |
| selector (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: backward_address_join / V9 PHI / RAX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **7**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(["backward_address_join / V3 SSA output<br/>u_20:8<br/>def O6"])
F0_V4(["backward_address_join / V4 SSA output<br/>RAX<br/>def O7"])
F0_V9(("backward_address_join / V9 PHI<br/>RAX<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V9 traversalOrigin;
F0_V10(["backward_address_join / V10 local entry<br/>RAX"])
class F0_V10 entryPoint;
F0_V11(["backward_address_join / V11 constant<br/>0x1:8<br/>0x1"])
class F0_V11 constantValue;
F0_O6["backward_address_join / O6 INT_ADD<br/>ram:0xc105<br/>writes u_20:8<br/>inputs RAX, 0x1:8"]
F0_O7["backward_address_join / O7 COPY<br/>ram:0xc106<br/>writes RAX<br/>inputs u_20:8"]
F0_O7 -->|value / def-use / must| F0_V3
F0_V9 -.->|PHI alternative / may| F0_V4
F0_V9 -.->|PHI alternative / may| F0_V10
F0_O6 -->|value / def-use / must| F0_V10
F0_O6 -->|value / def-use / must| F0_V11
F0_V3 -->|value / def-use / must| F0_O6
F0_V4 -->|value / def-use / must| F0_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V9_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: backward_address_join / V10 local entry<br/>RAX<br/>guard: unknown<br/>certainty: unknown"}}
F0_V10 -.->|incomplete frontier| F0_V9_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V9_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["backward_address_join / V2 SSA output<br/>u_30:8<br/>def O4"])
F0_V9(("backward_address_join / V9 PHI<br/>RAX<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V9 traversalOrigin;
F0_O4["backward_address_join / O4 COPY<br/>ram:0xc103<br/>writes u_30:8<br/>inputs RAX"]
F0_V9 -->|value / def-use / must| F0_O4
F0_O4 -->|value / def-use / must| F0_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

