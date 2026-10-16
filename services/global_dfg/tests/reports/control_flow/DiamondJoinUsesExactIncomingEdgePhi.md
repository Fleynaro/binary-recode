# Global DFG Integration Report: DiamondJoinUsesExactIncomingEdgePhi

A conditional diamond assigns different values to one temporary and consumes the merged value after the join.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["diamond_phi<br/>ram:0xc000"])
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
| diamond_phi | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| diamond_phi | ram:0xc000 | 4 | 7 | 11 | 0 | 0 | yes |

## Query observations

- The join PHI retains exactly two inputs and two distinct incoming-edge identities.
- Both PHI edges target the block that consumes the merged temporary.
- The incoming definitions carry constants 0x11 and 0x22 on separate diamond arms.

## Function diamond_phi

Entry: ram:0xc000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t diamond_phi(uint64_t selector) {
    uint64_t merged;

    // The two arms intentionally define the same machine temporary with different values.
    if (selector == 0U) {
        merged = 0x11U;
    } else {
        merged = 0x22U;
    }

    // The value read here must be the PHI whose slots correspond to both predecessor edges.
    return merged;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xc000 | 0 | INT_EQUAL | u_10:1 | selector, 0x0:8 |
| ram:0xc001 | 0 | CBRANCH | — | 0xc004:8, u_10:1 |
| ram:0xc002 | 0 | COPY | u_20:8 | 0x22:8 |
| ram:0xc003 | 0 | BRANCH | — | 0xc005:8 |
| ram:0xc004 | 0 | COPY | u_20:8 | 0x11:8 |
| ram:0xc005 | 0 | COPY | return_value | u_20:8 |
| ram:0xc006 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xc000 … ram:0xc001\nops=2"]
F0_B2["B2\nram:0xc002 … ram:0xc003\nops=2"]
F0_B3["B3\nram:0xc004 … ram:0xc004\nops=1"]
F0_B4["B4\nram:0xc005 … ram:0xc006\nops=2"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 unconditional / in-slot 0| F0_B4
F0_B3 -->|e5 unconditional / in-slot 1| F0_B4
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | selector == 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | selector != 0x0:8 | no |
| e4 | B2 | 0 | B4 | 0 | unconditional | true | no |
| e5 | B3 | 0 | B4 | 1 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V4["V4 SSA output\nreturn_value"]
F0_V5["V5 local entry\nselector"]
class F0_V5 entryPoint;
F0_V6["V6 constant\n0x0:8\n0x0"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0xc004:8\n0xc004"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x22:8\n0x22"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0xc005:8\n0xc005"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x11:8\n0x11"]
class F0_V10 constantValue;
F0_V11["V11 PHI\nu_20:8"]
F0_O1["O1 INT_EQUAL\nB1"]
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 COPY\nB2"]
F0_O4["O4 BRANCH\nB2"]
F0_O5["O5 COPY\nB3"]
F0_O6["O6 COPY\nB4"]
F0_O7["O7 RETURN\nB4"]
F0_V5 -->|input 0| F0_O1
F0_V6 -->|input 1| F0_O1
F0_V7 -->|input 0| F0_O2
F0_O1 -->|writes u_10:1 / input 1| F0_O2
F0_V8 -->|input 0| F0_O3
F0_V9 -->|input 0| F0_O4
F0_V10 -->|input 0| F0_O5
F0_V11 -->|input 0| F0_O6
F0_O6 -->|writes return_value| F0_V4
F0_V6 -->|input 0| F0_O7
F0_O3 -->|writes u_20:8 / phi e4 slot 0| F0_V11
F0_O5 -->|writes u_20:8 / phi e5 slot 1| F0_V11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xc000 + 0 | INT_EQUAL | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xc001 + 0 | CBRANCH | V7, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0xc002 + 0 | COPY | V8 | V2 | (true && selector != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0xc003 + 0 | BRANCH | V9 | — | (true && selector != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0xc004 + 0 | COPY | V10 | V3 | (true && selector == 0x0:8) | exact under CFG |
| O6 | B4 | ram:0xc005 + 0 | COPY | V11 | V4 | ((true && selector != 0x0:8) \|\| (true && selector == 0x0:8)) | exact under CFG |
| O7 | B4 | ram:0xc006 + 0 | RETURN | V6 | — | ((true && selector != 0x0:8) \|\| (true && selector == 0x0:8)) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_10:1 | O1 | — |  | yes |
| V2 | SSA output | u_20:8 | O3 | — |  | yes |
| V3 | SSA output | u_20:8 | O5 | — |  | yes |
| V4 | SSA output | return_value | O6 | — |  | yes |
| V5 | local entry | selector | — | — |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
| V7 | constant | 0xc004:8 | — | 0xc004 |  | yes |
| V8 | constant | 0x22:8 | — | 0x22 |  | yes |
| V9 | constant | 0xc005:8 | — | 0xc005 |  | yes |
| V10 | constant | 0x11:8 | — | 0x11 |  | yes |
| V11 | PHI | u_20:8 | — | — | V2 via e4[slot 0], V3 via e5[slot 1] | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| selector (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V5 | selector (register offset 0x8, 8 bytes) |
| selector (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V1 | u_10:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| return_value (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| selector (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: diamond_phi / V11 PHI / u_20:8

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **7**; nodes: **7**; edges: **6**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["diamond_phi / V2 SSA output<br/>u_20:8<br/>def O3"])
F0_V3(["diamond_phi / V3 SSA output<br/>u_20:8<br/>def O5"])
F0_V8(["diamond_phi / V8 constant<br/>0x22:8<br/>0x22"])
class F0_V8 constantValue;
F0_V10(["diamond_phi / V10 constant<br/>0x11:8<br/>0x11"])
class F0_V10 constantValue;
F0_V11(("diamond_phi / V11 PHI<br/>u_20:8<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V11 traversalOrigin;
F0_O3["diamond_phi / O3 COPY<br/>ram:0xc002<br/>writes u_20:8<br/>inputs 0x22:8"]
F0_O5["diamond_phi / O5 COPY<br/>ram:0xc004<br/>writes u_20:8<br/>inputs 0x11:8"]
F0_V11 -.->|PHI alternative / may| F0_V2
F0_V11 -.->|PHI alternative / may| F0_V3
F0_O3 -->|value / def-use / must| F0_V8
F0_O5 -->|value / def-use / must| F0_V10
F0_V2 -->|value / def-use / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(["diamond_phi / V4 SSA output<br/>return_value<br/>def O6"])
F0_V11(("diamond_phi / V11 PHI<br/>u_20:8<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V11 traversalOrigin;
F0_O6["diamond_phi / O6 COPY<br/>ram:0xc005<br/>writes return_value<br/>inputs u_20:8"]
F0_V11 -->|value / def-use / must| F0_O6
F0_O6 -->|value / def-use / must| F0_V4
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

