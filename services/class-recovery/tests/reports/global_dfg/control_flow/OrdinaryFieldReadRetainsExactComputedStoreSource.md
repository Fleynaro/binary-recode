# Global DFG Integration Report: OrdinaryFieldReadRetainsExactComputedStoreSource

Two mutually exclusive branches store different computed dwords to the same ordinary object field at offset 0x18 before a joined read. The current-memory index must retain both exact SSA sources with full-width bit provenance, without claiming either arithmetic producer copied its input.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["ordinary_memory_state_source<br/>ram:0xa21200"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-ce6bb030d2874cacef5650c2d7728c0d11902f967a1e71ae69bd0bc6fd05b587` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| ordinary_memory_state_source | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| ordinary_memory_state_source | ram:0xa21200 | 4 | 11 | 16 | 0 | 3 | yes |

## Query observations

No interprocedural query was required for this report.


## Function ordinary_memory_state_source

Entry: ram:0xa21200; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Record { unsigned char reserved[0x18]; unsigned int value; };
unsigned int read_after_write(Record *p, unsigned int input, bool choose) {
    if (choose) p->value = input + 7;
    else p->value = input + 3;
    return p->value;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa21200 | 0 | INT_ADD | u_a21300:8 | RCX, 0x18:8 |
| ram:0xa21200 | 1 | INT_NOTEQUAL | u_a21308:1 | register:0x0:4, 0x0:4 |
| ram:0xa21200 | 2 | CBRANCH | — | 0xa21203:8, u_a21308:1 |
| ram:0xa21201 | 0 | INT_ADD | u_a21310:4 | register:0x10:4, 0x3:4 |
| ram:0xa21201 | 1 | STORE | — | 0x1:8, u_a21300:8, u_a21310:4 |
| ram:0xa21201 | 2 | BRANCH | — | 0xa21205:8 |
| ram:0xa21203 | 0 | INT_ADD | u_a21318:4 | register:0x10:4, 0x7:4 |
| ram:0xa21203 | 1 | STORE | — | 0x1:8, u_a21300:8, u_a21318:4 |
| ram:0xa21203 | 2 | BRANCH | — | 0xa21205:8 |
| ram:0xa21205 | 0 | LOAD | u_a21320:4 | 0x1:8, u_a21300:8 |
| ram:0xa21205 | 1 | RETURN | — | u_a21320:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa21200 … ram:0xa21200\nops=3"]
F0_B2["B2\nram:0xa21201 … ram:0xa21201\nops=3"]
F0_B3["B3\nram:0xa21203 … ram:0xa21203\nops=3"]
F0_B4["B4\nram:0xa21205 … ram:0xa21205\nops=2"]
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
| e2 | B1 | 0 | B3 | 0 | taken | register:0:4 != 0x0:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | register:0:4 == 0x0:4 | no |
| e4 | B2 | 0 | B4 | 0 | unconditional | true | no |
| e5 | B3 | 0 | B4 | 1 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V6["V6 local entry\nRCX"]
class F0_V6 entryPoint;
F0_V7["V7 constant\n0x18:8\n0x18"]
class F0_V7 constantValue;
F0_V8["V8 local entry\nregister:0x0:4"]
class F0_V8 entryPoint;
F0_V9["V9 constant\n0x0:4\n0x0"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0xa21203:8\n0xa21203"]
class F0_V10 constantValue;
F0_V11["V11 local entry\nregister:0x10:4"]
class F0_V11 entryPoint;
F0_V12["V12 constant\n0x3:4\n0x3"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x1:8\n0x1"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0xa21205:8\n0xa21205"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x7:4\n0x7"]
class F0_V15 constantValue;
F0_V16["V16 PHI\nu_a21300:8"]
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 INT_NOTEQUAL\nB1"]
F0_O3["O3 CBRANCH\nB1"]
F0_O4["O4 INT_ADD\nB2"]
F0_O5["O5 STORE\nB2"]
class F0_O5 loadStoreOperation;
F0_O6["O6 BRANCH\nB2"]
F0_O7["O7 INT_ADD\nB3"]
F0_O8["O8 STORE\nB3"]
class F0_O8 loadStoreOperation;
F0_O9["O9 BRANCH\nB3"]
F0_O10["O10 LOAD\nB4"]
class F0_O10 loadStoreOperation;
F0_O11["O11 RETURN\nB4"]
F0_V6 -->|input 0| F0_O1
F0_V7 -->|input 1| F0_O1
F0_V8 -->|input 0| F0_O2
F0_V9 -->|input 1| F0_O2
F0_V10 -->|input 0| F0_O3
F0_O2 -->|writes u_a21308:1 / input 1| F0_O3
F0_V11 -->|input 0| F0_O4
F0_V12 -->|input 1| F0_O4
F0_V13 -->|input 0| F0_O5
F0_O1 -->|writes u_a21300:8 / input 1| F0_O5
F0_O4 -->|writes u_a21310:4 / input 2| F0_O5
F0_V14 -->|input 0| F0_O6
F0_V11 -->|input 0| F0_O7
F0_V15 -->|input 1| F0_O7
F0_V13 -->|input 0| F0_O8
F0_O1 -->|writes u_a21300:8 / input 1| F0_O8
F0_O7 -->|writes u_a21318:4 / input 2| F0_O8
F0_V14 -->|input 0| F0_O9
F0_V13 -->|input 0| F0_O10
F0_V16 -->|input 1| F0_O10
F0_O10 -->|writes u_a21320:4 / input 0| F0_O11
F0_O1 -->|writes u_a21300:8 / phi e4 slot 0| F0_V16
F0_O1 -->|writes u_a21300:8 / phi e5 slot 1| F0_V16
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa21200 + 0 | INT_ADD | V6, V7 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa21200 + 1 | INT_NOTEQUAL | V8, V9 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa21200 + 2 | CBRANCH | V10, V2 | — | true | exact under CFG |
| O4 | B2 | ram:0xa21201 + 0 | INT_ADD | V11, V12 | V3 | (true && register:0:4 == 0x0:4) | exact under CFG |
| O5 | B2 | ram:0xa21201 + 1 | STORE | V13, V1, V3 | — | (true && register:0:4 == 0x0:4) | exact under CFG |
| O6 | B2 | ram:0xa21201 + 2 | BRANCH | V14 | — | (true && register:0:4 == 0x0:4) | exact under CFG |
| O7 | B3 | ram:0xa21203 + 0 | INT_ADD | V11, V15 | V4 | (true && register:0:4 != 0x0:4) | exact under CFG |
| O8 | B3 | ram:0xa21203 + 1 | STORE | V13, V1, V4 | — | (true && register:0:4 != 0x0:4) | exact under CFG |
| O9 | B3 | ram:0xa21203 + 2 | BRANCH | V14 | — | (true && register:0:4 != 0x0:4) | exact under CFG |
| O10 | B4 | ram:0xa21205 + 0 | LOAD | V13, V16 | V5 | ((true && register:0:4 != 0x0:4) \|\| (true && register:0:4 == 0x0:4)) | exact under CFG |
| O11 | B4 | ram:0xa21205 + 1 | RETURN | V5 | — | ((true && register:0:4 != 0x0:4) \|\| (true && register:0:4 == 0x0:4)) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a21300:8 | O1 | — |  | yes |
| V2 | SSA output | u_a21308:1 | O2 | — |  | yes |
| V3 | SSA output | u_a21310:4 | O4 | — |  | yes |
| V4 | SSA output | u_a21318:4 | O7 | — |  | yes |
| V5 | SSA output | u_a21320:4 | O10 | — |  | yes |
| V6 | local entry | RCX | — | — |  | yes |
| V7 | constant | 0x18:8 | — | 0x18 |  | yes |
| V8 | local entry | register:0x0:4 | — | — |  | yes |
| V9 | constant | 0x0:4 | — | 0x0 |  | yes |
| V10 | constant | 0xa21203:8 | — | 0xa21203 |  | yes |
| V11 | local entry | register:0x10:4 | — | — |  | yes |
| V12 | constant | 0x3:4 | — | 0x3 |  | yes |
| V13 | constant | 0x1:8 | — | 0x1 |  | yes |
| V14 | constant | 0xa21205:8 | — | 0xa21205 |  | yes |
| V15 | constant | 0x7:4 | — | 0x7 |  | yes |
| V16 | PHI | u_a21300:8 | — | — | V1 via e4[slot 0], V1 via e5[slot 1] | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V6 | RCX (register offset 0x8, 8 bytes) |
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | O2 INT_NOTEQUAL input[0] | V8 | RAX slice at byte +0 (register offset 0x0, 4 bytes) |
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | O3 CBRANCH input[1] | V2 | u_a21308:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O4 INT_ADD input[0] | V11 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O5 STORE input[1] | V1 | u_a21300:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O5 STORE input[2] | V3 | u_a21310:4 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 INT_ADD input[0] | V11 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O8 STORE input[1] | V1 | u_a21300:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O8 STORE input[2] | V4 | u_a21318:4 |
| RCX (register offset 0x8, 8 bytes) | O10 LOAD input[1] | V16 | u_a21300:8 |
| RCX (register offset 0x8, 8 bytes) | O11 RETURN input[0] | V5 | u_a21320:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | must read | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | must read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O5 | STORE | V1 | V3 | 4 | none observed | no |
| M2 | O8 | STORE | V1 | V4 | 4 | M1 | no |
| M3 | O10 | LOAD | V16 | V5 | 4 | M2 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: ordinary_memory_state_source / V16 PHI / u_a21300:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **6**; nodes: **5**; edges: **4**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["ordinary_memory_state_source / V1 SSA output<br/>u_a21300:8<br/>def O1"])
F0_V6(["ordinary_memory_state_source / V6 local entry<br/>RCX"])
class F0_V6 entryPoint;
F0_V7(["ordinary_memory_state_source / V7 constant<br/>0x18:8<br/>0x18"])
class F0_V7 constantValue;
F0_V16(("ordinary_memory_state_source / V16 PHI<br/>u_a21300:8<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V16 traversalOrigin;
F0_O1["ordinary_memory_state_source / O1 INT_ADD<br/>ram:0xa21200<br/>writes u_a21300:8<br/>inputs RCX, 0x18:8"]
F0_V16 -.->|PHI alternative / may| F0_V1
F0_O1 -->|value / def-use / must| F0_V6
F0_O1 -->|value / def-use / must| F0_V7
F0_V1 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V16_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V16_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V5(["ordinary_memory_state_source / V5 SSA output<br/>u_a21320:4<br/>def O10"])
F0_V16(("ordinary_memory_state_source / V16 PHI<br/>u_a21300:8<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V16 traversalOrigin;
F0_O10["ordinary_memory_state_source / O10 LOAD<br/>ram:0xa21205<br/>writes u_a21320:4<br/>inputs 0x1:8, u_a21300:8"]
class F0_O10 loadStoreOperation;
F0_O11["ordinary_memory_state_source / O11 RETURN<br/>ram:0xa21205<br/>inputs u_a21320:4"]
F0_V5 -->|value / def-use / must| F0_O11
F0_V16 -->|address / must| F0_O10
F0_O10 -->|value / def-use / must| F0_V5
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
