# Global DFG Integration Report: DisjunctiveTypedGuardRoutes

The same payload load is reachable through a direct first-tag match or a second-tag match after the first comparison fails. The semantic context must preserve OR between routes and AND within the second route.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["typed_guard_disjunction<br/>ram:0x81c000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-37b0a555f54d1765032457c3e641e97fb6c1b728021b6f4e5444a5002383a967` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| typed_guard_disjunction | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| typed_guard_disjunction | ram:0x81c000 | 4 | 13 | 19 | 0 | 3 | yes |

## Query observations

No interprocedural query was required for this report.


## Function typed_guard_disjunction

Entry: ram:0x81c000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct GuardedAlternatives { unsigned int first; unsigned int second; unsigned int payload; };
unsigned int read_payload(GuardedAlternatives *object) {
    if (object->first == 1) return object->payload;
    if (object->second == 2) return object->payload;
    return 0;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x81c000 | 0 | INT_ADD | u_81c100:8 | RCX, 0x8:8 |
| ram:0x81c000 | 1 | LOAD | u_81c108:4 | 0x1:8, u_81c100:8 |
| ram:0x81c000 | 2 | INT_EQUAL | u_81c10c:1 | u_81c108:4, 0x1:4 |
| ram:0x81c000 | 3 | CBRANCH | — | 0x81c006:8, u_81c10c:1 |
| ram:0x81c001 | 0 | INT_ADD | u_81c110:8 | RCX, 0xc:8 |
| ram:0x81c001 | 1 | LOAD | u_81c118:4 | 0x1:8, u_81c110:8 |
| ram:0x81c001 | 2 | INT_EQUAL | u_81c11c:1 | u_81c118:4, 0x2:4 |
| ram:0x81c001 | 3 | CBRANCH | — | 0x81c006:8, u_81c11c:1 |
| ram:0x81c002 | 0 | RETURN | — | 0x0:8 |
| ram:0x81c006 | 0 | INT_ADD | u_81c120:8 | RCX, 0x10:8 |
| ram:0x81c006 | 1 | LOAD | u_81c128:4 | 0x1:8, u_81c120:8 |
| ram:0x81c006 | 2 | COPY | register:0x0:4 | u_81c128:4 |
| ram:0x81c006 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x81c000 … ram:0x81c000\nops=4"]
F0_B2["B2\nram:0x81c001 … ram:0x81c001\nops=4"]
F0_B3["B3\nram:0x81c002 … ram:0x81c002\nops=1"]
F0_B4["B4\nram:0x81c006 … ram:0x81c006\nops=4"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B4
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 taken / in-slot 1| F0_B4
F0_B2 -->|e5 fallthrough / in-slot 0| F0_B3
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | value:v2[u_81c108:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_81c108:4] != 0x1:4 | no |
| e4 | B2 | 0 | B4 | 1 | taken | value:v5[u_81c118:4] == 0x2:4 | no |
| e5 | B2 | 1 | B3 | 0 | fallthrough | value:v5[u_81c118:4] != 0x2:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V9["V9 SSA output\nregister:0x0:4"]
F0_V10["V10 local entry\nRCX"]
class F0_V10 entryPoint;
F0_V11["V11 constant\n0x8:8\n0x8"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x1:8\n0x1"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x1:4\n0x1"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x81c006:8\n0x81c006"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0xc:8\n0xc"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x2:4\n0x2"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0x0:8\n0x0"]
class F0_V17 constantValue;
F0_V18["V18 PHI\nRCX"]
F0_V19["V19 constant\n0x10:8\n0x10"]
class F0_V19 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_EQUAL\nB1"]
F0_O4["O4 CBRANCH\nB1"]
F0_O5["O5 INT_ADD\nB2"]
F0_O6["O6 LOAD\nB2"]
class F0_O6 loadStoreOperation;
F0_O7["O7 INT_EQUAL\nB2"]
F0_O8["O8 CBRANCH\nB2"]
F0_O9["O9 RETURN\nB3"]
F0_O10["O10 INT_ADD\nB4"]
F0_O11["O11 LOAD\nB4"]
class F0_O11 loadStoreOperation;
F0_O12["O12 COPY\nB4"]
F0_O13["O13 RETURN\nB4"]
F0_V10 -->|input 0| F0_O1
F0_V11 -->|input 1| F0_O1
F0_V12 -->|input 0| F0_O2
F0_O1 -->|writes u_81c100:8 / input 1| F0_O2
F0_O2 -->|writes u_81c108:4 / input 0| F0_O3
F0_V13 -->|input 1| F0_O3
F0_V14 -->|input 0| F0_O4
F0_O3 -->|writes u_81c10c:1 / input 1| F0_O4
F0_V10 -->|input 0| F0_O5
F0_V15 -->|input 1| F0_O5
F0_V12 -->|input 0| F0_O6
F0_O5 -->|writes u_81c110:8 / input 1| F0_O6
F0_O6 -->|writes u_81c118:4 / input 0| F0_O7
F0_V16 -->|input 1| F0_O7
F0_V14 -->|input 0| F0_O8
F0_O7 -->|writes u_81c11c:1 / input 1| F0_O8
F0_V17 -->|input 0| F0_O9
F0_V18 -->|input 0| F0_O10
F0_V19 -->|input 1| F0_O10
F0_V12 -->|input 0| F0_O11
F0_O10 -->|writes u_81c120:8 / input 1| F0_O11
F0_O11 -->|writes u_81c128:4 / input 0| F0_O12
F0_O12 -->|writes register:0x0:4| F0_V9
F0_V17 -->|input 0| F0_O13
F0_V10 -->|phi e2 slot 0| F0_V18
F0_V10 -->|phi e4 slot 1| F0_V18
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x81c000 + 0 | INT_ADD | V10, V11 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x81c000 + 1 | LOAD | V12, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x81c000 + 2 | INT_EQUAL | V2, V13 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x81c000 + 3 | CBRANCH | V14, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x81c001 + 0 | INT_ADD | V10, V15 | V4 | (true && value:v2[u_81c108:4] != 0x1:4) | exact under CFG |
| O6 | B2 | ram:0x81c001 + 1 | LOAD | V12, V4 | V5 | (true && value:v2[u_81c108:4] != 0x1:4) | exact under CFG |
| O7 | B2 | ram:0x81c001 + 2 | INT_EQUAL | V5, V16 | V6 | (true && value:v2[u_81c108:4] != 0x1:4) | exact under CFG |
| O8 | B2 | ram:0x81c001 + 3 | CBRANCH | V14, V6 | — | (true && value:v2[u_81c108:4] != 0x1:4) | exact under CFG |
| O9 | B3 | ram:0x81c002 + 0 | RETURN | V17 | — | ((true && value:v2[u_81c108:4] != 0x1:4) && value:v5[u_81c118:4] != 0x2:4) | exact under CFG |
| O10 | B4 | ram:0x81c006 + 0 | INT_ADD | V18, V19 | V7 | (((true && value:v2[u_81c108:4] != 0x1:4) && value:v5[u_81c118:4] == 0x2:4) \|\| (true && value:v2[u_81c108:4] == 0x1:4)) | exact under CFG |
| O11 | B4 | ram:0x81c006 + 1 | LOAD | V12, V7 | V8 | (((true && value:v2[u_81c108:4] != 0x1:4) && value:v5[u_81c118:4] == 0x2:4) \|\| (true && value:v2[u_81c108:4] == 0x1:4)) | exact under CFG |
| O12 | B4 | ram:0x81c006 + 2 | COPY | V8 | V9 | (((true && value:v2[u_81c108:4] != 0x1:4) && value:v5[u_81c118:4] == 0x2:4) \|\| (true && value:v2[u_81c108:4] == 0x1:4)) | exact under CFG |
| O13 | B4 | ram:0x81c006 + 3 | RETURN | V17 | — | (((true && value:v2[u_81c108:4] != 0x1:4) && value:v5[u_81c118:4] == 0x2:4) \|\| (true && value:v2[u_81c108:4] == 0x1:4)) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_81c100:8 | O1 | — |  | yes |
| V2 | SSA output | u_81c108:4 | O2 | — |  | yes |
| V3 | SSA output | u_81c10c:1 | O3 | — |  | yes |
| V4 | SSA output | u_81c110:8 | O5 | — |  | yes |
| V5 | SSA output | u_81c118:4 | O6 | — |  | yes |
| V6 | SSA output | u_81c11c:1 | O7 | — |  | yes |
| V7 | SSA output | u_81c120:8 | O10 | — |  | yes |
| V8 | SSA output | u_81c128:4 | O11 | — |  | yes |
| V9 | SSA output | register:0x0:4 | O12 | — |  | yes |
| V10 | local entry | RCX | — | — |  | yes |
| V11 | constant | 0x8:8 | — | 0x8 |  | yes |
| V12 | constant | 0x1:8 | — | 0x1 |  | yes |
| V13 | constant | 0x1:4 | — | 0x1 |  | yes |
| V14 | constant | 0x81c006:8 | — | 0x81c006 |  | yes |
| V15 | constant | 0xc:8 | — | 0xc |  | yes |
| V16 | constant | 0x2:4 | — | 0x2 |  | yes |
| V17 | constant | 0x0:8 | — | 0x0 |  | yes |
| V18 | PHI | RCX | — | — | V10 via e2[slot 0], V10 via e4[slot 1] | yes |
| V19 | constant | 0x10:8 | — | 0x10 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V10 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_81c100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_81c108:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_81c10c:1 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_ADD input[0] | V10 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O6 LOAD input[1] | V4 | u_81c110:8 |
| RCX (register offset 0x8, 8 bytes) | O7 INT_EQUAL input[0] | V5 | u_81c118:4 |
| RCX (register offset 0x8, 8 bytes) | O8 CBRANCH input[1] | V6 | u_81c11c:1 |
| RCX (register offset 0x8, 8 bytes) | O10 INT_ADD input[0] | V18 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O11 LOAD input[1] | V7 | u_81c120:8 |
| RCX (register offset 0x8, 8 bytes) | O12 COPY input[0] | V8 | u_81c128:4 |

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
| M2 | O6 | LOAD | V4 | V5 | 4 | M1 | no |
| M3 | O11 | LOAD | V7 | V8 | 4 | M2 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: typed_guard_disjunction / V18 PHI / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **5**; nodes: **2**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V10(["typed_guard_disjunction / V10 local entry<br/>RCX"])
class F0_V10 entryPoint;
F0_V18(("typed_guard_disjunction / V18 PHI<br/>RCX<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V18 traversalOrigin;
F0_V18 -.->|PHI alternative / may / value:v2&#91;u_81c108:4&#93; == 0x1:4| F0_V10
F0_V18 -.->|PHI alternative / may / value:v5&#91;u_81c118:4&#93; == 0x2:4| F0_V10
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V18_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: typed_guard_disjunction / V10 local entry<br/>RCX<br/>guard: unknown<br/>certainty: unknown"}}
F0_V10 -.->|incomplete frontier| F0_V18_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V18_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **7**; nodes: **7**; edges: **6**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V7(["typed_guard_disjunction / V7 SSA output<br/>u_81c120:8<br/>def O10"])
F0_V8(["typed_guard_disjunction / V8 SSA output<br/>u_81c128:4<br/>def O11"])
F0_V9(["typed_guard_disjunction / V9 SSA output<br/>register:0x0:4<br/>def O12"])
F0_V18(("typed_guard_disjunction / V18 PHI<br/>RCX<br/>2 incoming alternatives<br/>[TRAVERSAL ORIGIN]"))
class F0_V18 traversalOrigin;
F0_O10["typed_guard_disjunction / O10 INT_ADD<br/>ram:0x81c006<br/>writes u_81c120:8<br/>inputs RCX, 0x10:8"]
F0_O11["typed_guard_disjunction / O11 LOAD<br/>ram:0x81c006<br/>writes u_81c128:4<br/>inputs 0x1:8, u_81c120:8"]
class F0_O11 loadStoreOperation;
F0_O12["typed_guard_disjunction / O12 COPY<br/>ram:0x81c006<br/>writes register:0x0:4<br/>inputs u_81c128:4"]
F0_V7 -->|address / must| F0_O11
F0_V8 -->|value / def-use / must| F0_O12
F0_V18 -->|value / def-use / must| F0_O10
F0_O10 -->|value / def-use / must| F0_V7
F0_O11 -->|value / def-use / must| F0_V8
F0_O12 -->|value / def-use / must| F0_V9
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

