# Global DFG Integration Report: MaskedTypedGuardRetainsPackedSource

The payload read is guarded by a mask comparison over the packed flags field. The semantic predicate keeps the original LOAD occurrence, the constant mask, and the comparison constant as separate evidence.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["typed_mask_guard<br/>ram:0x81d000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-6dfa41546e7f89d3222f0ce4314dd922bf7e31ce4a7687215ec8976db45dd101` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| typed_mask_guard | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| typed_mask_guard | ram:0x81d000 | 3 | 11 | 17 | 0 | 2 | yes |

## Query observations

No interprocedural query was required for this report.


## Function typed_mask_guard

Entry: ram:0x81d000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct PackedFlags { unsigned int flags; unsigned int payload; };
unsigned int read_payload(PackedFlags *packet) {
    if (((packet->flags & 0x0f) & 0x0c) == 0x08) return packet->payload;
    return 0;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x81d000 | 0 | INT_ADD | u_81d100:8 | RCX, 0x8:8 |
| ram:0x81d000 | 1 | LOAD | u_81d108:4 | 0x1:8, u_81d100:8 |
| ram:0x81d000 | 2 | INT_AND | u_81d10c:4 | u_81d108:4, 0xf:4 |
| ram:0x81d000 | 3 | INT_AND | u_81d110:4 | u_81d10c:4, 0xc:4 |
| ram:0x81d000 | 4 | INT_EQUAL | u_81d114:1 | u_81d110:4, 0x8:4 |
| ram:0x81d000 | 5 | CBRANCH | — | 0x81d006:8, u_81d114:1 |
| ram:0x81d001 | 0 | RETURN | — | 0x0:8 |
| ram:0x81d006 | 0 | INT_ADD | u_81d120:8 | RCX, 0x10:8 |
| ram:0x81d006 | 1 | LOAD | u_81d128:4 | 0x1:8, u_81d120:8 |
| ram:0x81d006 | 2 | COPY | register:0x0:4 | u_81d128:4 |
| ram:0x81d006 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x81d000 … ram:0x81d000\nops=6"]
F0_B2["B2\nram:0x81d001 … ram:0x81d001\nops=1"]
F0_B3["B3\nram:0x81d006 … ram:0x81d006\nops=4"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v4[u_81d110:4] == 0x8:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v4[u_81d110:4] != 0x8:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V8["V8 SSA output\nregister:0x0:4"]
F0_V9["V9 local entry\nRCX"]
class F0_V9 entryPoint;
F0_V10["V10 constant\n0x8:8\n0x8"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x1:8\n0x1"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0xf:4\n0xf"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0xc:4\n0xc"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x8:4\n0x8"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x81d006:8\n0x81d006"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x0:8\n0x0"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0x10:8\n0x10"]
class F0_V17 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_AND\nB1"]
F0_O4["O4 INT_AND\nB1"]
F0_O5["O5 INT_EQUAL\nB1"]
F0_O6["O6 CBRANCH\nB1"]
F0_O7["O7 RETURN\nB2"]
F0_O8["O8 INT_ADD\nB3"]
F0_O9["O9 LOAD\nB3"]
class F0_O9 loadStoreOperation;
F0_O10["O10 COPY\nB3"]
F0_O11["O11 RETURN\nB3"]
F0_V9 -->|input 0| F0_O1
F0_V10 -->|input 1| F0_O1
F0_V11 -->|input 0| F0_O2
F0_O1 -->|writes u_81d100:8 / input 1| F0_O2
F0_O2 -->|writes u_81d108:4 / input 0| F0_O3
F0_V12 -->|input 1| F0_O3
F0_O3 -->|writes u_81d10c:4 / input 0| F0_O4
F0_V13 -->|input 1| F0_O4
F0_O4 -->|writes u_81d110:4 / input 0| F0_O5
F0_V14 -->|input 1| F0_O5
F0_V15 -->|input 0| F0_O6
F0_O5 -->|writes u_81d114:1 / input 1| F0_O6
F0_V16 -->|input 0| F0_O7
F0_V9 -->|input 0| F0_O8
F0_V17 -->|input 1| F0_O8
F0_V11 -->|input 0| F0_O9
F0_O8 -->|writes u_81d120:8 / input 1| F0_O9
F0_O9 -->|writes u_81d128:4 / input 0| F0_O10
F0_O10 -->|writes register:0x0:4| F0_V8
F0_V16 -->|input 0| F0_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x81d000 + 0 | INT_ADD | V9, V10 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x81d000 + 1 | LOAD | V11, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x81d000 + 2 | INT_AND | V2, V12 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x81d000 + 3 | INT_AND | V3, V13 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x81d000 + 4 | INT_EQUAL | V4, V14 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x81d000 + 5 | CBRANCH | V15, V5 | — | true | exact under CFG |
| O7 | B2 | ram:0x81d001 + 0 | RETURN | V16 | — | (true && value:v4[u_81d110:4] != 0x8:4) | exact under CFG |
| O8 | B3 | ram:0x81d006 + 0 | INT_ADD | V9, V17 | V6 | (true && value:v4[u_81d110:4] == 0x8:4) | exact under CFG |
| O9 | B3 | ram:0x81d006 + 1 | LOAD | V11, V6 | V7 | (true && value:v4[u_81d110:4] == 0x8:4) | exact under CFG |
| O10 | B3 | ram:0x81d006 + 2 | COPY | V7 | V8 | (true && value:v4[u_81d110:4] == 0x8:4) | exact under CFG |
| O11 | B3 | ram:0x81d006 + 3 | RETURN | V16 | — | (true && value:v4[u_81d110:4] == 0x8:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_81d100:8 | O1 | — |  | yes |
| V2 | SSA output | u_81d108:4 | O2 | — |  | yes |
| V3 | SSA output | u_81d10c:4 | O3 | — |  | yes |
| V4 | SSA output | u_81d110:4 | O4 | — |  | yes |
| V5 | SSA output | u_81d114:1 | O5 | — |  | yes |
| V6 | SSA output | u_81d120:8 | O8 | — |  | yes |
| V7 | SSA output | u_81d128:4 | O9 | — |  | yes |
| V8 | SSA output | register:0x0:4 | O10 | — |  | yes |
| V9 | local entry | RCX | — | — |  | yes |
| V10 | constant | 0x8:8 | — | 0x8 |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0xf:4 | — | 0xf |  | yes |
| V13 | constant | 0xc:4 | — | 0xc |  | yes |
| V14 | constant | 0x8:4 | — | 0x8 |  | yes |
| V15 | constant | 0x81d006:8 | — | 0x81d006 |  | yes |
| V16 | constant | 0x0:8 | — | 0x0 |  | yes |
| V17 | constant | 0x10:8 | — | 0x10 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_81d100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_AND input[0] | V2 | u_81d108:4 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_AND input[0] | V3 | u_81d10c:4 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_EQUAL input[0] | V4 | u_81d110:4 |
| RCX (register offset 0x8, 8 bytes) | O6 CBRANCH input[1] | V5 | u_81d114:1 |
| RCX (register offset 0x8, 8 bytes) | O8 INT_ADD input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O9 LOAD input[1] | V6 | u_81d120:8 |
| RCX (register offset 0x8, 8 bytes) | O10 COPY input[0] | V7 | u_81d128:4 |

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
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O9 | LOAD | V6 | V7 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: typed_mask_guard / V1 SSA output / u_81d100:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("typed_mask_guard / V1 SSA output<br/>u_81d100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V9(["typed_mask_guard / V9 local entry<br/>RCX"])
class F0_V9 entryPoint;
F0_V10(["typed_mask_guard / V10 constant<br/>0x8:8<br/>0x8"])
class F0_V10 constantValue;
F0_O1["typed_mask_guard / O1 INT_ADD<br/>ram:0x81d000<br/>writes u_81d100:8<br/>inputs RCX, 0x8:8"]
F0_O1 -->|value / def-use / must| F0_V9
F0_O1 -->|value / def-use / must| F0_V10
F0_V1 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: typed_mask_guard / V9 local entry<br/>RCX<br/>guard: unknown<br/>certainty: unknown"}}
F0_V9 -.->|incomplete frontier| F0_V1_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **10**; nodes: **10**; edges: **9**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("typed_mask_guard / V1 SSA output<br/>u_81d100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["typed_mask_guard / V2 SSA output<br/>u_81d108:4<br/>def O2"])
F0_V3(["typed_mask_guard / V3 SSA output<br/>u_81d10c:4<br/>def O3"])
F0_V4(["typed_mask_guard / V4 SSA output<br/>u_81d110:4<br/>def O4"])
F0_V5(["typed_mask_guard / V5 SSA output<br/>u_81d114:1<br/>def O5"])
F0_O2["typed_mask_guard / O2 LOAD<br/>ram:0x81d000<br/>writes u_81d108:4<br/>inputs 0x1:8, u_81d100:8"]
class F0_O2 loadStoreOperation;
F0_O3["typed_mask_guard / O3 INT_AND<br/>ram:0x81d000<br/>writes u_81d10c:4<br/>inputs u_81d108:4, 0xf:4"]
F0_O4["typed_mask_guard / O4 INT_AND<br/>ram:0x81d000<br/>writes u_81d110:4<br/>inputs u_81d10c:4, 0xc:4"]
F0_O5["typed_mask_guard / O5 INT_EQUAL<br/>ram:0x81d000<br/>writes u_81d114:1<br/>inputs u_81d110:4, 0x8:4"]
F0_O6["typed_mask_guard / O6 CBRANCH<br/>ram:0x81d000<br/>inputs 0x81d006:8, u_81d114:1"]
F0_V1 -->|address / must| F0_O2
F0_V2 -->|value / def-use / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O4
F0_V4 -->|value / def-use / must| F0_O5
F0_V5 -->|control / must| F0_O6
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F0_O4 -->|value / def-use / must| F0_V4
F0_O5 -->|value / def-use / must| F0_V5
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

