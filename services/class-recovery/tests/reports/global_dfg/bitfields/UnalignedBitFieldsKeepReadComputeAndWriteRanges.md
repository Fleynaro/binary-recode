# Global DFG Integration Report: UnalignedBitFieldsKeepReadComputeAndWriteRanges

One unaligned 16-bit memory container holds adjacent 3-, 7-, and 6-bit uses. The middle field is shifted, masked, incremented, inserted back at bit offset three, and stored without widening its logical field span.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["unaligned_bit_fields<br/>ram:0x9b0000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-9668ae5daf3a29f7a6be61237a9426fe04a6af775886b02c4c35a1dc66258c6d` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| unaligned_bit_fields | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| unaligned_bit_fields | ram:0x9b0000 | 1 | 14 | 27 | 0 | 2 | yes |

## Query observations

No interprocedural query was required for this report.


## Function unaligned_bit_fields

Entry: ram:0x9b0000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct PackedFlags { unsigned short low:3; unsigned short mode:7; unsigned short tail:6; };
void update(PackedFlags *p) {
    p->low += 1;
    p->mode += 1;
    write_16_bits((addr)p + 3, compose(p->low, p->mode, p->tail));
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9b0000 | 0 | INT_ADD | u_9b0100:8 | RCX, 0x3:8 |
| ram:0x9b0000 | 1 | LOAD | u_9b0108:2 | 0x1:8, u_9b0100:8 |
| ram:0x9b0000 | 2 | INT_AND | u_9b0110:2 | u_9b0108:2, 0x7:2 |
| ram:0x9b0000 | 3 | INT_ADD | u_9b0112:2 | u_9b0110:2, 0x1:2 |
| ram:0x9b0000 | 4 | INT_RIGHT | u_9b0114:2 | u_9b0108:2, 0x3:2 |
| ram:0x9b0000 | 5 | INT_AND | u_9b0116:2 | u_9b0114:2, 0x7f:2 |
| ram:0x9b0000 | 6 | INT_ADD | u_9b0118:2 | u_9b0116:2, 0x1:2 |
| ram:0x9b0000 | 7 | INT_RIGHT | u_9b011a:2 | u_9b0108:2, 0xa:2 |
| ram:0x9b0000 | 8 | INT_AND | u_9b011c:2 | u_9b011a:2, 0x3f:2 |
| ram:0x9b0000 | 9 | INSERT | u_9b0120:2 | u_9b0108:2, u_9b0112:2, 0x0:4, 0x3:4 |
| ram:0x9b0000 | 10 | INSERT | u_9b0122:2 | u_9b0120:2, u_9b0118:2, 0x3:4, 0x7:4 |
| ram:0x9b0000 | 11 | INSERT | u_9b0124:2 | u_9b0122:2, u_9b011c:2, 0xa:4, 0x6:4 |
| ram:0x9b0000 | 12 | STORE | — | 0x1:8, u_9b0100:8, u_9b0124:2 |
| ram:0x9b0000 | 13 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x9b0000 … ram:0x9b0000\nops=14"]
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
F0_V13["V13 local entry\nRCX"]
class F0_V13 entryPoint;
F0_V14["V14 constant\n0x3:8\n0x3"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x1:8\n0x1"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x7:2\n0x7"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0x1:2\n0x1"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x3:2\n0x3"]
class F0_V18 constantValue;
F0_V19["V19 constant\n0x7f:2\n0x7f"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0xa:2\n0xa"]
class F0_V20 constantValue;
F0_V21["V21 constant\n0x3f:2\n0x3f"]
class F0_V21 constantValue;
F0_V22["V22 constant\n0x0:4\n0x0"]
class F0_V22 constantValue;
F0_V23["V23 constant\n0x3:4\n0x3"]
class F0_V23 constantValue;
F0_V24["V24 constant\n0x7:4\n0x7"]
class F0_V24 constantValue;
F0_V25["V25 constant\n0xa:4\n0xa"]
class F0_V25 constantValue;
F0_V26["V26 constant\n0x6:4\n0x6"]
class F0_V26 constantValue;
F0_V27["V27 constant\n0x0:8\n0x0"]
class F0_V27 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_AND\nB1"]
F0_O4["O4 INT_ADD\nB1"]
F0_O5["O5 INT_RIGHT\nB1"]
F0_O6["O6 INT_AND\nB1"]
F0_O7["O7 INT_ADD\nB1"]
F0_O8["O8 INT_RIGHT\nB1"]
F0_O9["O9 INT_AND\nB1"]
F0_O10["O10 INSERT\nB1"]
F0_O11["O11 INSERT\nB1"]
F0_O12["O12 INSERT\nB1"]
F0_O13["O13 STORE\nB1"]
class F0_O13 loadStoreOperation;
F0_O14["O14 RETURN\nB1"]
F0_V13 -->|input 0| F0_O1
F0_V14 -->|input 1| F0_O1
F0_V15 -->|input 0| F0_O2
F0_O1 -->|writes u_9b0100:8 / input 1| F0_O2
F0_O2 -->|writes u_9b0108:2 / input 0| F0_O3
F0_V16 -->|input 1| F0_O3
F0_O3 -->|writes u_9b0110:2 / input 0| F0_O4
F0_V17 -->|input 1| F0_O4
F0_O2 -->|writes u_9b0108:2 / input 0| F0_O5
F0_V18 -->|input 1| F0_O5
F0_O5 -->|writes u_9b0114:2 / input 0| F0_O6
F0_V19 -->|input 1| F0_O6
F0_O6 -->|writes u_9b0116:2 / input 0| F0_O7
F0_V17 -->|input 1| F0_O7
F0_O2 -->|writes u_9b0108:2 / input 0| F0_O8
F0_V20 -->|input 1| F0_O8
F0_O8 -->|writes u_9b011a:2 / input 0| F0_O9
F0_V21 -->|input 1| F0_O9
F0_O2 -->|writes u_9b0108:2 / input 0| F0_O10
F0_O4 -->|writes u_9b0112:2 / input 1| F0_O10
F0_V22 -->|input 2| F0_O10
F0_V23 -->|input 3| F0_O10
F0_O10 -->|writes u_9b0120:2 / input 0| F0_O11
F0_O7 -->|writes u_9b0118:2 / input 1| F0_O11
F0_V23 -->|input 2| F0_O11
F0_V24 -->|input 3| F0_O11
F0_O11 -->|writes u_9b0122:2 / input 0| F0_O12
F0_O9 -->|writes u_9b011c:2 / input 1| F0_O12
F0_V25 -->|input 2| F0_O12
F0_V26 -->|input 3| F0_O12
F0_V15 -->|input 0| F0_O13
F0_O1 -->|writes u_9b0100:8 / input 1| F0_O13
F0_O12 -->|writes u_9b0124:2 / input 2| F0_O13
F0_V27 -->|input 0| F0_O14
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x9b0000 + 0 | INT_ADD | V13, V14 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x9b0000 + 1 | LOAD | V15, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x9b0000 + 2 | INT_AND | V2, V16 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x9b0000 + 3 | INT_ADD | V3, V17 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x9b0000 + 4 | INT_RIGHT | V2, V18 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x9b0000 + 5 | INT_AND | V5, V19 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x9b0000 + 6 | INT_ADD | V6, V17 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x9b0000 + 7 | INT_RIGHT | V2, V20 | V8 | true | exact under CFG |
| O9 | B1 | ram:0x9b0000 + 8 | INT_AND | V8, V21 | V9 | true | exact under CFG |
| O10 | B1 | ram:0x9b0000 + 9 | INSERT | V2, V4, V22, V23 | V10 | true | exact under CFG |
| O11 | B1 | ram:0x9b0000 + 10 | INSERT | V10, V7, V23, V24 | V11 | true | exact under CFG |
| O12 | B1 | ram:0x9b0000 + 11 | INSERT | V11, V9, V25, V26 | V12 | true | exact under CFG |
| O13 | B1 | ram:0x9b0000 + 12 | STORE | V15, V1, V12 | — | true | exact under CFG |
| O14 | B1 | ram:0x9b0000 + 13 | RETURN | V27 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_9b0100:8 | O1 | — |  | yes |
| V2 | SSA output | u_9b0108:2 | O2 | — |  | yes |
| V3 | SSA output | u_9b0110:2 | O3 | — |  | yes |
| V4 | SSA output | u_9b0112:2 | O4 | — |  | yes |
| V5 | SSA output | u_9b0114:2 | O5 | — |  | yes |
| V6 | SSA output | u_9b0116:2 | O6 | — |  | yes |
| V7 | SSA output | u_9b0118:2 | O7 | — |  | yes |
| V8 | SSA output | u_9b011a:2 | O8 | — |  | yes |
| V9 | SSA output | u_9b011c:2 | O9 | — |  | yes |
| V10 | SSA output | u_9b0120:2 | O10 | — |  | yes |
| V11 | SSA output | u_9b0122:2 | O11 | — |  | yes |
| V12 | SSA output | u_9b0124:2 | O12 | — |  | yes |
| V13 | local entry | RCX | — | — |  | yes |
| V14 | constant | 0x3:8 | — | 0x3 |  | yes |
| V15 | constant | 0x1:8 | — | 0x1 |  | yes |
| V16 | constant | 0x7:2 | — | 0x7 |  | yes |
| V17 | constant | 0x1:2 | — | 0x1 |  | yes |
| V18 | constant | 0x3:2 | — | 0x3 |  | yes |
| V19 | constant | 0x7f:2 | — | 0x7f |  | yes |
| V20 | constant | 0xa:2 | — | 0xa |  | yes |
| V21 | constant | 0x3f:2 | — | 0x3f |  | yes |
| V22 | constant | 0x0:4 | — | 0x0 |  | yes |
| V23 | constant | 0x3:4 | — | 0x3 |  | yes |
| V24 | constant | 0x7:4 | — | 0x7 |  | yes |
| V25 | constant | 0xa:4 | — | 0xa |  | yes |
| V26 | constant | 0x6:4 | — | 0x6 |  | yes |
| V27 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V13 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_9b0100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_AND input[0] | V2 | u_9b0108:2 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V3 | u_9b0110:2 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_RIGHT input[0] | V2 | u_9b0108:2 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_AND input[0] | V5 | u_9b0114:2 |
| RCX (register offset 0x8, 8 bytes) | O7 INT_ADD input[0] | V6 | u_9b0116:2 |
| RCX (register offset 0x8, 8 bytes) | O8 INT_RIGHT input[0] | V2 | u_9b0108:2 |
| RCX (register offset 0x8, 8 bytes) | O9 INT_AND input[0] | V8 | u_9b011a:2 |
| RCX (register offset 0x8, 8 bytes) | O10 INSERT input[0] | V2 | u_9b0108:2 |
| RCX (register offset 0x8, 8 bytes) | O10 INSERT input[1] | V4 | u_9b0112:2 |
| RCX (register offset 0x8, 8 bytes) | O11 INSERT input[0] | V10 | u_9b0120:2 |
| RCX (register offset 0x8, 8 bytes) | O11 INSERT input[1] | V7 | u_9b0118:2 |
| RCX (register offset 0x8, 8 bytes) | O12 INSERT input[0] | V11 | u_9b0122:2 |
| RCX (register offset 0x8, 8 bytes) | O12 INSERT input[1] | V9 | u_9b011c:2 |
| RCX (register offset 0x8, 8 bytes) | O13 STORE input[1] | V1 | u_9b0100:8 |
| RCX (register offset 0x8, 8 bytes) | O13 STORE input[2] | V12 | u_9b0124:2 |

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
| M1 | O2 | LOAD | V1 | V2 | 2 | none observed | no |
| M2 | O13 | STORE | V1 | V12 | 2 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: unaligned_bit_fields / V6 SSA output / u_9b0116:2

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **14**; nodes: **13**; edges: **12**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["unaligned_bit_fields / V1 SSA output<br/>u_9b0100:8<br/>def O1"])
F0_V2(["unaligned_bit_fields / V2 SSA output<br/>u_9b0108:2<br/>def O2"])
F0_V5(["unaligned_bit_fields / V5 SSA output<br/>u_9b0114:2<br/>def O5"])
F0_V6(("unaligned_bit_fields / V6 SSA output<br/>u_9b0116:2<br/>def O6<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_V13(["unaligned_bit_fields / V13 local entry<br/>RCX"])
class F0_V13 entryPoint;
F0_V14(["unaligned_bit_fields / V14 constant<br/>0x3:8<br/>0x3"])
class F0_V14 constantValue;
F0_V15(["unaligned_bit_fields / V15 constant<br/>0x1:8<br/>0x1"])
class F0_V15 constantValue;
F0_V18(["unaligned_bit_fields / V18 constant<br/>0x3:2<br/>0x3"])
class F0_V18 constantValue;
F0_V19(["unaligned_bit_fields / V19 constant<br/>0x7f:2<br/>0x7f"])
class F0_V19 constantValue;
F0_O1["unaligned_bit_fields / O1 INT_ADD<br/>ram:0x9b0000<br/>writes u_9b0100:8<br/>inputs RCX, 0x3:8"]
F0_O2["unaligned_bit_fields / O2 LOAD<br/>ram:0x9b0000<br/>writes u_9b0108:2<br/>inputs 0x1:8, u_9b0100:8"]
class F0_O2 loadStoreOperation;
F0_O5["unaligned_bit_fields / O5 INT_RIGHT<br/>ram:0x9b0000<br/>writes u_9b0114:2<br/>inputs u_9b0108:2, 0x3:2"]
F0_O6["unaligned_bit_fields / O6 INT_AND<br/>ram:0x9b0000<br/>writes u_9b0116:2<br/>inputs u_9b0114:2, 0x7f:2"]
F0_O2 -->|address / must| F0_V1
F0_O5 -->|value / def-use / must| F0_V2
F0_O6 -->|value / def-use / must| F0_V5
F0_O1 -->|value / def-use / must| F0_V13
F0_O1 -->|value / def-use / must| F0_V14
F0_O2 -->|value / def-use / must| F0_V15
F0_O5 -->|value / def-use / must| F0_V18
F0_O6 -->|value / def-use / must| F0_V19
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_V5 -->|value / def-use / must| F0_O5
F0_V6 -->|value / def-use / must| F0_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V6_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: unaligned_bit_fields / V15 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F0_V15 -.->|incomplete frontier| F0_V6_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V6_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **8**; nodes: **8**; edges: **7**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V6(("unaligned_bit_fields / V6 SSA output<br/>u_9b0116:2<br/>def O6<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_V7(["unaligned_bit_fields / V7 SSA output<br/>u_9b0118:2<br/>def O7"])
F0_V11(["unaligned_bit_fields / V11 SSA output<br/>u_9b0122:2<br/>def O11"])
F0_V12(["unaligned_bit_fields / V12 SSA output<br/>u_9b0124:2<br/>def O12"])
F0_O7["unaligned_bit_fields / O7 INT_ADD<br/>ram:0x9b0000<br/>writes u_9b0118:2<br/>inputs u_9b0116:2, 0x1:2"]
F0_O11["unaligned_bit_fields / O11 INSERT<br/>ram:0x9b0000<br/>writes u_9b0122:2<br/>inputs u_9b0120:2, u_9b0118:2, 0x3:4, 0x7:4"]
F0_O12["unaligned_bit_fields / O12 INSERT<br/>ram:0x9b0000<br/>writes u_9b0124:2<br/>inputs u_9b0122:2, u_9b011c:2, 0xa:4, 0x6:4"]
F0_O13["unaligned_bit_fields / O13 STORE<br/>ram:0x9b0000<br/>inputs 0x1:8, u_9b0100:8, u_9b0124:2"]
class F0_O13 loadStoreOperation;
F0_V6 -->|value / def-use / must| F0_O7
F0_V7 -->|value / def-use / must| F0_O11
F0_V11 -->|value / def-use / must| F0_O12
F0_V12 -->|value / def-use / must| F0_O13
F0_O7 -->|value / def-use / must| F0_V7
F0_O11 -->|value / def-use / must| F0_V11
F0_O12 -->|value / def-use / must| F0_V12
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V6_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: unaligned_bit_fields / O13 STORE<br/>ram:0x9b0000<br/>inputs 0x1:8, u_9b0100:8, u_9b0124:2<br/>guard: unknown<br/>certainty: unknown"}}
F0_O13 -.->|incomplete frontier| F0_V6_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V6_FORWARD_FRONTIER_0 traversalFrontier;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: unaligned_bit_fields / V2 / u_9b0108:2 / selected bits [0,16)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_N0(["unaligned_bit_fields / V2 SSA output<br/>u_9b0108:2<br/>def O2<br/>selected bits [0,16&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_FRONTIER0(["External or unresolved source frontier"])
VF0_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: unaligned_bit_fields / V2 SSA output<br/>u_9b0108:2<br/>def O2<br/>selected bits: [0,16&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,16&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by unaligned_bit_fields / O2 LOAD<br/>ram:0x9b0000<br/>writes u_9b0108:2<br/>inputs 0x1:8, u_9b0100:8| VF0_FRONTIER0
VF0_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF0_STOP0
class VF0_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_FRONTIER0 flowFrontier;
class VF0_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **16**; transitions: **18**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_N26(["unaligned_bit_fields / O10 INSERT<br/>ram:0x9b0000<br/>writes u_9b0120:2<br/>inputs u_9b0108:2, u_9b0112:2, 0x0:4, 0x3:4<br/>selected bits [0,16&#41;"])
VF0_N22(["unaligned_bit_fields / O13 STORE<br/>ram:0x9b0000<br/>inputs 0x1:8, u_9b0100:8, u_9b0124:2<br/>selected bits [0,3&#41;"])
VF0_N23(["unaligned_bit_fields / O13 STORE<br/>ram:0x9b0000<br/>inputs 0x1:8, u_9b0100:8, u_9b0124:2<br/>selected bits [10,16&#41;"])
VF0_N24(["unaligned_bit_fields / O13 STORE<br/>ram:0x9b0000<br/>inputs 0x1:8, u_9b0100:8, u_9b0124:2<br/>selected bits [3,10&#41;"])
VF0_N8(["unaligned_bit_fields / V10 SSA output<br/>u_9b0120:2<br/>def O10<br/>selected bits [0,3&#41;"])
VF0_N19(["unaligned_bit_fields / V10 SSA output<br/>u_9b0120:2<br/>def O10<br/>selected bits [10,16&#41;"])
VF0_N6(["unaligned_bit_fields / V10 SSA output<br/>u_9b0120:2<br/>def O10<br/>selected bits [3,16&#41;"])
VF0_N17(["unaligned_bit_fields / V11 SSA output<br/>u_9b0122:2<br/>def O11<br/>selected bits [0,3&#41;"])
VF0_N18(["unaligned_bit_fields / V11 SSA output<br/>u_9b0122:2<br/>def O11<br/>selected bits [10,16&#41;"])
VF0_N13(["unaligned_bit_fields / V11 SSA output<br/>u_9b0122:2<br/>def O11<br/>selected bits [3,10&#41;"])
VF0_N20(["unaligned_bit_fields / V12 SSA output<br/>u_9b0124:2<br/>def O12<br/>selected bits [0,3&#41;"])
VF0_N16(["unaligned_bit_fields / V12 SSA output<br/>u_9b0124:2<br/>def O12<br/>selected bits [10,16&#41;"])
VF0_N21(["unaligned_bit_fields / V12 SSA output<br/>u_9b0124:2<br/>def O12<br/>selected bits [3,10&#41;"])
VF0_N1(["unaligned_bit_fields / V2 SSA output<br/>u_9b0108:2<br/>def O2<br/>selected bits [0,3&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_N5(["unaligned_bit_fields / V2 SSA output<br/>u_9b0108:2<br/>def O2<br/>selected bits [10,16&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_N3(["unaligned_bit_fields / V2 SSA output<br/>u_9b0108:2<br/>def O2<br/>selected bits [3,16&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_N0(["unaligned_bit_fields / V3 SSA output<br/>u_9b0110:2<br/>def O3<br/>selected bits [0,3&#41;"])
VF0_N7(["unaligned_bit_fields / V4 SSA output<br/>u_9b0112:2<br/>def O4<br/>selected bits [0,16&#41;"])
VF0_N9(["unaligned_bit_fields / V4 SSA output<br/>u_9b0112:2<br/>def O4<br/>selected bits [0,3&#41;"])
VF0_N2(["unaligned_bit_fields / V5 SSA output<br/>u_9b0114:2<br/>def O5<br/>selected bits [0,13&#41;"])
VF0_N11(["unaligned_bit_fields / V5 SSA output<br/>u_9b0114:2<br/>def O5<br/>selected bits [0,7&#41;"])
VF0_N10(["unaligned_bit_fields / V6 SSA output<br/>u_9b0116:2<br/>def O6<br/>selected bits [0,7&#41;"])
VF0_N12(["unaligned_bit_fields / V7 SSA output<br/>u_9b0118:2<br/>def O7<br/>selected bits [0,16&#41;"])
VF0_N14(["unaligned_bit_fields / V7 SSA output<br/>u_9b0118:2<br/>def O7<br/>selected bits [0,7&#41;"])
VF0_N4(["unaligned_bit_fields / V8 SSA output<br/>u_9b011a:2<br/>def O8<br/>selected bits [0,6&#41;"])
VF0_N15(["unaligned_bit_fields / V9 SSA output<br/>u_9b011c:2<br/>def O9<br/>selected bits [0,6&#41;"])
VF0_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: unaligned_bit_fields / O10 INSERT<br/>ram:0x9b0000<br/>writes u_9b0120:2<br/>inputs u_9b0108:2, u_9b0112:2, 0x0:4, 0x3:4<br/>selected bits: [0,16&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_N1 -->|exact identity / source bits &#91;0,3&#41; to destination bits &#91;0,3&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by unaligned_bit_fields / O3 INT_AND<br/>ram:0x9b0000<br/>writes u_9b0110:2<br/>inputs u_9b0108:2, 0x7:2| VF0_N0
VF0_N3 -->|extract/compose / source bits &#91;3,16&#41; to destination bits &#91;0,13&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by unaligned_bit_fields / O5 INT_RIGHT<br/>ram:0x9b0000<br/>writes u_9b0114:2<br/>inputs u_9b0108:2, 0x3:2| VF0_N2
VF0_N5 -->|extract/compose / source bits &#91;10,16&#41; to destination bits &#91;0,6&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by unaligned_bit_fields / O8 INT_RIGHT<br/>ram:0x9b0000<br/>writes u_9b011a:2<br/>inputs u_9b0108:2, 0xa:2| VF0_N4
VF0_N3 -->|extract/compose / source bits &#91;3,16&#41; to destination bits &#91;3,16&#41; / INSERT / role payload / INSERT preserves base bits above the replaced interval / witnessed by unaligned_bit_fields / O10 INSERT<br/>ram:0x9b0000<br/>writes u_9b0120:2<br/>inputs u_9b0108:2, u_9b0112:2, 0x0:4, 0x3:4| VF0_N6
VF0_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,3&#41; to destination bits &#91;0,16&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by unaligned_bit_fields / O4 INT_ADD<br/>ram:0x9b0000<br/>writes u_9b0112:2<br/>inputs u_9b0110:2, 0x1:2| VF0_N7
VF0_N9 -->|extract/compose / source bits &#91;0,3&#41; to destination bits &#91;0,3&#41; / INSERT / role payload / INSERT composes the selected source bits into the destination interval / witnessed by unaligned_bit_fields / O10 INSERT<br/>ram:0x9b0000<br/>writes u_9b0120:2<br/>inputs u_9b0108:2, u_9b0112:2, 0x0:4, 0x3:4| VF0_N8
VF0_N11 -->|exact identity / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by unaligned_bit_fields / O6 INT_AND<br/>ram:0x9b0000<br/>writes u_9b0116:2<br/>inputs u_9b0114:2, 0x7f:2| VF0_N10
VF0_N10 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,7&#41; to destination bits &#91;0,16&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by unaligned_bit_fields / O7 INT_ADD<br/>ram:0x9b0000<br/>writes u_9b0118:2<br/>inputs u_9b0116:2, 0x1:2| VF0_N12
VF0_N14 -->|extract/compose / source bits &#91;0,7&#41; to destination bits &#91;3,10&#41; / INSERT / role payload / INSERT composes the selected source bits into the destination interval / witnessed by unaligned_bit_fields / O11 INSERT<br/>ram:0x9b0000<br/>writes u_9b0122:2<br/>inputs u_9b0120:2, u_9b0118:2, 0x3:4, 0x7:4| VF0_N13
VF0_N4 -->|exact identity / source bits &#91;0,6&#41; to destination bits &#91;0,6&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by unaligned_bit_fields / O9 INT_AND<br/>ram:0x9b0000<br/>writes u_9b011c:2<br/>inputs u_9b011a:2, 0x3f:2| VF0_N15
VF0_N15 -->|extract/compose / source bits &#91;0,6&#41; to destination bits &#91;10,16&#41; / INSERT / role payload / INSERT composes the selected source bits into the destination interval / witnessed by unaligned_bit_fields / O12 INSERT<br/>ram:0x9b0000<br/>writes u_9b0124:2<br/>inputs u_9b0122:2, u_9b011c:2, 0xa:4, 0x6:4| VF0_N16
VF0_N8 -->|extract/compose / source bits &#91;0,3&#41; to destination bits &#91;0,3&#41; / INSERT / role payload / INSERT preserves base bits below the replaced interval / witnessed by unaligned_bit_fields / O11 INSERT<br/>ram:0x9b0000<br/>writes u_9b0122:2<br/>inputs u_9b0120:2, u_9b0118:2, 0x3:4, 0x7:4| VF0_N17
VF0_N19 -->|extract/compose / source bits &#91;10,16&#41; to destination bits &#91;10,16&#41; / INSERT / role payload / INSERT preserves base bits above the replaced interval / witnessed by unaligned_bit_fields / O11 INSERT<br/>ram:0x9b0000<br/>writes u_9b0122:2<br/>inputs u_9b0120:2, u_9b0118:2, 0x3:4, 0x7:4| VF0_N18
VF0_N17 -->|extract/compose / source bits &#91;0,3&#41; to destination bits &#91;0,3&#41; / INSERT / role payload / INSERT preserves base bits below the replaced interval / witnessed by unaligned_bit_fields / O12 INSERT<br/>ram:0x9b0000<br/>writes u_9b0124:2<br/>inputs u_9b0122:2, u_9b011c:2, 0xa:4, 0x6:4| VF0_N20
VF0_N13 -->|extract/compose / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / INSERT / role payload / INSERT preserves base bits below the replaced interval / witnessed by unaligned_bit_fields / O12 INSERT<br/>ram:0x9b0000<br/>writes u_9b0124:2<br/>inputs u_9b0122:2, u_9b011c:2, 0xa:4, 0x6:4| VF0_N21
VF0_N20 -->|exact identity / source bits &#91;0,3&#41; to destination bits &#91;0,3&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by unaligned_bit_fields / O13 STORE<br/>ram:0x9b0000<br/>inputs 0x1:8, u_9b0100:8, u_9b0124:2| VF0_N22
VF0_N16 -->|exact identity / source bits &#91;10,16&#41; to destination bits &#91;10,16&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by unaligned_bit_fields / O13 STORE<br/>ram:0x9b0000<br/>inputs 0x1:8, u_9b0100:8, u_9b0124:2| VF0_N23
VF0_N21 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by unaligned_bit_fields / O13 STORE<br/>ram:0x9b0000<br/>inputs 0x1:8, u_9b0100:8, u_9b0124:2| VF0_N24
VF0_N26 -.->|incomplete frontier / unmodeled_dependency_relation / unknown| VF0_STOP0
class VF0_N1 valueFlowOrigin;
class VF0_N22 loadStoreOperation;
class VF0_N23 loadStoreOperation;
class VF0_N24 loadStoreOperation;
class VF0_N3 valueFlowOrigin;
class VF0_N5 valueFlowOrigin;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_STOP0 flowFrontier;
```

#### Value-flow selection 2: unaligned_bit_fields / V6 / u_9b0116:2 / selected bits [0,7)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **3**; transitions: **3**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_N1(["unaligned_bit_fields / V2 SSA output<br/>u_9b0108:2<br/>def O2<br/>selected bits [3,10&#41;"])
VF1_N0(["unaligned_bit_fields / V5 SSA output<br/>u_9b0114:2<br/>def O5<br/>selected bits [0,7&#41;"])
VF1_N2(["unaligned_bit_fields / V6 SSA output<br/>u_9b0116:2<br/>def O6<br/>selected bits [0,7&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_FRONTIER2(["External or unresolved source frontier"])
VF1_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: unaligned_bit_fields / V6 SSA output<br/>u_9b0116:2<br/>def O6<br/>selected bits: [0,7&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF1_N0 -->|extract/compose / source bits &#91;3,10&#41; to destination bits &#91;0,7&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by unaligned_bit_fields / O5 INT_RIGHT<br/>ram:0x9b0000<br/>writes u_9b0114:2<br/>inputs u_9b0108:2, 0x3:2| VF1_N1
VF1_N2 -->|exact identity / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by unaligned_bit_fields / O6 INT_AND<br/>ram:0x9b0000<br/>writes u_9b0116:2<br/>inputs u_9b0114:2, 0x7f:2| VF1_N0
VF1_N1 -.->|unresolved dependency / source bits none to destination bits &#91;3,10&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by unaligned_bit_fields / O2 LOAD<br/>ram:0x9b0000<br/>writes u_9b0108:2<br/>inputs 0x1:8, u_9b0100:8| VF1_FRONTIER2
VF1_N2 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF1_STOP0
class VF1_N2 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_FRONTIER2 flowFrontier;
class VF1_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **4**; transitions: **4**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_N7(["unaligned_bit_fields / O13 STORE<br/>ram:0x9b0000<br/>inputs 0x1:8, u_9b0100:8, u_9b0124:2<br/>selected bits [0,7&#41;"])
VF1_N5(["unaligned_bit_fields / O13 STORE<br/>ram:0x9b0000<br/>inputs 0x1:8, u_9b0100:8, u_9b0124:2<br/>selected bits [3,10&#41;"])
VF1_N2(["unaligned_bit_fields / V11 SSA output<br/>u_9b0122:2<br/>def O11<br/>selected bits [3,10&#41;"])
VF1_N4(["unaligned_bit_fields / V12 SSA output<br/>u_9b0124:2<br/>def O12<br/>selected bits [3,10&#41;"])
VF1_N1(["unaligned_bit_fields / V6 SSA output<br/>u_9b0116:2<br/>def O6<br/>selected bits [0,7&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_N0(["unaligned_bit_fields / V7 SSA output<br/>u_9b0118:2<br/>def O7<br/>selected bits [0,16&#41;"])
VF1_N3(["unaligned_bit_fields / V7 SSA output<br/>u_9b0118:2<br/>def O7<br/>selected bits [0,7&#41;"])
VF1_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: unaligned_bit_fields / O13 STORE<br/>ram:0x9b0000<br/>inputs 0x1:8, u_9b0100:8, u_9b0124:2<br/>selected bits: [0,7&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF1_N1 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,7&#41; to destination bits &#91;0,16&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by unaligned_bit_fields / O7 INT_ADD<br/>ram:0x9b0000<br/>writes u_9b0118:2<br/>inputs u_9b0116:2, 0x1:2| VF1_N0
VF1_N3 -->|extract/compose / source bits &#91;0,7&#41; to destination bits &#91;3,10&#41; / INSERT / role payload / INSERT composes the selected source bits into the destination interval / witnessed by unaligned_bit_fields / O11 INSERT<br/>ram:0x9b0000<br/>writes u_9b0122:2<br/>inputs u_9b0120:2, u_9b0118:2, 0x3:4, 0x7:4| VF1_N2
VF1_N2 -->|extract/compose / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / INSERT / role payload / INSERT preserves base bits below the replaced interval / witnessed by unaligned_bit_fields / O12 INSERT<br/>ram:0x9b0000<br/>writes u_9b0124:2<br/>inputs u_9b0122:2, u_9b011c:2, 0xa:4, 0x6:4| VF1_N4
VF1_N4 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by unaligned_bit_fields / O13 STORE<br/>ram:0x9b0000<br/>inputs 0x1:8, u_9b0100:8, u_9b0124:2| VF1_N5
VF1_N7 -.->|incomplete frontier / unmodeled_dependency_relation / unknown| VF1_STOP0
class VF1_N1 valueFlowOrigin;
class VF1_N5 loadStoreOperation;
class VF1_N7 loadStoreOperation;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_STOP0 flowFrontier;
```

#### Value-flow selection 3: unaligned_bit_fields / V7 / u_9b0118:2 / selected bits [0,7)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **5**; transitions: **5**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_N4(["unaligned_bit_fields / V17 constant<br/>0x1:2<br/>0x1<br/>selected bits [0,7&#41;"])
VF2_N1(["unaligned_bit_fields / V2 SSA output<br/>u_9b0108:2<br/>def O2<br/>selected bits [3,10&#41;"])
VF2_N0(["unaligned_bit_fields / V5 SSA output<br/>u_9b0114:2<br/>def O5<br/>selected bits [0,7&#41;"])
VF2_N2(["unaligned_bit_fields / V6 SSA output<br/>u_9b0116:2<br/>def O6<br/>selected bits [0,7&#41;"])
VF2_N3(["unaligned_bit_fields / V7 SSA output<br/>u_9b0118:2<br/>def O7<br/>selected bits [0,7&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_FRONTIER4(["External or unresolved source frontier"])
VF2_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: unaligned_bit_fields / V7 SSA output<br/>u_9b0118:2<br/>def O7<br/>selected bits: [0,7&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF2_N0 -->|extract/compose / source bits &#91;3,10&#41; to destination bits &#91;0,7&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by unaligned_bit_fields / O5 INT_RIGHT<br/>ram:0x9b0000<br/>writes u_9b0114:2<br/>inputs u_9b0108:2, 0x3:2| VF2_N1
VF2_N2 -->|exact identity / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by unaligned_bit_fields / O6 INT_AND<br/>ram:0x9b0000<br/>writes u_9b0116:2<br/>inputs u_9b0114:2, 0x7f:2| VF2_N0
VF2_N3 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_ADD / role payload / INT_ADD output may depend on all lower input bits / conservative support / witnessed by unaligned_bit_fields / O7 INT_ADD<br/>ram:0x9b0000<br/>writes u_9b0118:2<br/>inputs u_9b0116:2, 0x1:2| VF2_N2
VF2_N3 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_ADD / role payload / INT_ADD output may depend on all lower input bits / conservative support / witnessed by unaligned_bit_fields / O7 INT_ADD<br/>ram:0x9b0000<br/>writes u_9b0118:2<br/>inputs u_9b0116:2, 0x1:2| VF2_N4
VF2_N1 -.->|unresolved dependency / source bits none to destination bits &#91;3,10&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by unaligned_bit_fields / O2 LOAD<br/>ram:0x9b0000<br/>writes u_9b0108:2<br/>inputs 0x1:8, u_9b0100:8| VF2_FRONTIER4
VF2_N3 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF2_STOP0
class VF2_N3 valueFlowOrigin;
class VF2_N4 constantValue;
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF2_FRONTIER4 flowFrontier;
class VF2_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; visited states: **3**; transitions: **3**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_N5(["unaligned_bit_fields / O13 STORE<br/>ram:0x9b0000<br/>inputs 0x1:8, u_9b0100:8, u_9b0124:2<br/>selected bits [0,7&#41;"])
VF2_N3(["unaligned_bit_fields / O13 STORE<br/>ram:0x9b0000<br/>inputs 0x1:8, u_9b0100:8, u_9b0124:2<br/>selected bits [3,10&#41;"])
VF2_N0(["unaligned_bit_fields / V11 SSA output<br/>u_9b0122:2<br/>def O11<br/>selected bits [3,10&#41;"])
VF2_N2(["unaligned_bit_fields / V12 SSA output<br/>u_9b0124:2<br/>def O12<br/>selected bits [3,10&#41;"])
VF2_N1(["unaligned_bit_fields / V7 SSA output<br/>u_9b0118:2<br/>def O7<br/>selected bits [0,7&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_STOP0(["Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: unaligned_bit_fields / O13 STORE<br/>ram:0x9b0000<br/>inputs 0x1:8, u_9b0100:8, u_9b0124:2<br/>selected bits: [0,7&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF2_N1 -->|extract/compose / source bits &#91;0,7&#41; to destination bits &#91;3,10&#41; / INSERT / role payload / INSERT composes the selected source bits into the destination interval / witnessed by unaligned_bit_fields / O11 INSERT<br/>ram:0x9b0000<br/>writes u_9b0122:2<br/>inputs u_9b0120:2, u_9b0118:2, 0x3:4, 0x7:4| VF2_N0
VF2_N0 -->|extract/compose / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / INSERT / role payload / INSERT preserves base bits below the replaced interval / witnessed by unaligned_bit_fields / O12 INSERT<br/>ram:0x9b0000<br/>writes u_9b0124:2<br/>inputs u_9b0122:2, u_9b011c:2, 0xa:4, 0x6:4| VF2_N2
VF2_N2 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by unaligned_bit_fields / O13 STORE<br/>ram:0x9b0000<br/>inputs 0x1:8, u_9b0100:8, u_9b0124:2| VF2_N3
VF2_N5 -.->|incomplete frontier / unmodeled_dependency_relation / unknown| VF2_STOP0
class VF2_N1 valueFlowOrigin;
class VF2_N3 loadStoreOperation;
class VF2_N5 loadStoreOperation;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF2_STOP0 flowFrontier;
```

