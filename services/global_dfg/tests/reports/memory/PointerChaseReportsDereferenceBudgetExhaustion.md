# Global DFG Integration Report: PointerChaseReportsDereferenceBudgetExhaustion

A nested pointer read is queried with a zero-dereference budget and again with a sufficient budget. The first query preserves an explicit incomplete frontier; the second reaches the stored field constant through both pointer LOADs.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["pointer_chase_budget<br/>ram:0x17000"])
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
| pointer_chase_budget | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| pointer_chase_budget | ram:0x17000 | 1 | 8 | 14 | 0 | 4 | yes |

## Query observations

- With maximum_pointer_dereference_depth = 0, resolution reports pointer_dereference_depth_budget and an Unknown alternative.
- With maximum_pointer_dereference_depth = 4, the same memory-content query resolves to constant 0x66 and retains the pointer-producing LOAD in provenance.

## Function pointer_chase_budget

Entry: ram:0x17000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t pointer_chase_budget(void) {
    struct Root *object = (struct Root *)0x4000;
    struct Child *child = object->field_0x20;
    return child->field_0x8;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x17000 | 0 | COPY | object_pointer | 0x4000:8 |
| ram:0x17001 | 0 | STORE | — | 0x1:8, 0x4020:8, 0x5000:8 |
| ram:0x17002 | 0 | STORE | — | 0x1:8, 0x5008:8, 0x66:4 |
| ram:0x17003 | 0 | INT_ADD | u_20:8 | object_pointer, 0x20:8 |
| ram:0x17004 | 0 | LOAD | u_28:8 | 0x1:8, u_20:8 |
| ram:0x17005 | 0 | INT_ADD | u_30:8 | u_28:8, 0x8:8 |
| ram:0x17006 | 0 | LOAD | u_38:4 | 0x1:8, u_30:8 |
| ram:0x17007 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x17000 … ram:0x17007\nops=8"]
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
F0_V5["V5 SSA output\nu_38:4"]
F0_V6["V6 constant\n0x4000:8\n0x4000"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x1:8\n0x1"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x4020:8\n0x4020"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x5000:8\n0x5000"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x5008:8\n0x5008"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x66:4\n0x66"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x20:8\n0x20"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x8:8\n0x8"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x0:8\n0x0"]
class F0_V14 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 STORE\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 STORE\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 INT_ADD\nB1"]
F0_O5["O5 LOAD\nB1"]
class F0_O5 loadStoreOperation;
F0_O6["O6 INT_ADD\nB1"]
F0_O7["O7 LOAD\nB1"]
class F0_O7 loadStoreOperation;
F0_O8["O8 RETURN\nB1"]
F0_V6 -->|input 0| F0_O1
F0_V7 -->|input 0| F0_O2
F0_V8 -->|input 1| F0_O2
F0_V9 -->|input 2| F0_O2
F0_V7 -->|input 0| F0_O3
F0_V10 -->|input 1| F0_O3
F0_V11 -->|input 2| F0_O3
F0_O1 -->|writes object_pointer / input 0| F0_O4
F0_V12 -->|input 1| F0_O4
F0_V7 -->|input 0| F0_O5
F0_O4 -->|writes u_20:8 / input 1| F0_O5
F0_O5 -->|writes u_28:8 / input 0| F0_O6
F0_V13 -->|input 1| F0_O6
F0_V7 -->|input 0| F0_O7
F0_O6 -->|writes u_30:8 / input 1| F0_O7
F0_O7 -->|writes u_38:4| F0_V5
F0_V14 -->|input 0| F0_O8
F0_GM_ram_16416_8{{"GLOBAL ram [0x4020, 0x4028&#41;"}}
class F0_GM_ram_16416_8 globalMemory;
F0_O2 -->|STORE writes ram:0x4020 &#40;8 bytes&#41;| F0_GM_ram_16416_8
F0_GM_ram_20488_4{{"GLOBAL ram [0x5008, 0x500c&#41;"}}
class F0_GM_ram_20488_4 globalMemory;
F0_O3 -->|STORE writes ram:0x5008 &#40;4 bytes&#41;| F0_GM_ram_20488_4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x17000 + 0 | COPY | V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x17001 + 0 | STORE | V7, V8, V9 | — | true | exact under CFG |
| O3 | B1 | ram:0x17002 + 0 | STORE | V7, V10, V11 | — | true | exact under CFG |
| O4 | B1 | ram:0x17003 + 0 | INT_ADD | V1, V12 | V2 | true | exact under CFG |
| O5 | B1 | ram:0x17004 + 0 | LOAD | V7, V2 | V3 | true | exact under CFG |
| O6 | B1 | ram:0x17005 + 0 | INT_ADD | V3, V13 | V4 | true | exact under CFG |
| O7 | B1 | ram:0x17006 + 0 | LOAD | V7, V4 | V5 | true | exact under CFG |
| O8 | B1 | ram:0x17007 + 0 | RETURN | V14 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | object_pointer | O1 | — |  | yes |
| V2 | SSA output | u_20:8 | O4 | — |  | yes |
| V3 | SSA output | u_28:8 | O5 | — |  | yes |
| V4 | SSA output | u_30:8 | O6 | — |  | yes |
| V5 | SSA output | u_38:4 | O7 | — |  | yes |
| V6 | constant | 0x4000:8 | — | 0x4000 |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
| V8 | constant | 0x4020:8 | — | 0x4020 |  | yes |
| V9 | constant | 0x5000:8 | — | 0x5000 |  | yes |
| V10 | constant | 0x5008:8 | — | 0x5008 |  | yes |
| V11 | constant | 0x66:4 | — | 0x66 |  | yes |
| V12 | constant | 0x20:8 | — | 0x20 |  | yes |
| V13 | constant | 0x8:8 | — | 0x8 |  | yes |
| V14 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| object_pointer (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V8 | V9 | 8 | none observed | no |
| M2 | O3 | STORE | V10 | V11 | 4 | M1 | no |
| M3 | O5 | LOAD | V2 | V3 | 8 | M2 | no |
| M4 | O7 | LOAD | V4 | V5 | 4 | M3 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: pointer_chase_budget / V3 SSA output / u_28:8

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **12**; nodes: **12**; edges: **13**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["pointer_chase_budget / V1 SSA output<br/>object_pointer<br/>def O1"])
F0_V2(["pointer_chase_budget / V2 SSA output<br/>u_20:8<br/>def O4"])
F0_V3(("pointer_chase_budget / V3 SSA output<br/>u_28:8<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V6(["pointer_chase_budget / V6 constant<br/>0x4000:8<br/>0x4000"])
class F0_V6 constantValue;
F0_V7(["pointer_chase_budget / V7 constant<br/>0x1:8<br/>0x1"])
class F0_V7 constantValue;
F0_V8(["pointer_chase_budget / V8 constant<br/>0x4020:8<br/>0x4020"])
class F0_V8 constantValue;
F0_V9(["pointer_chase_budget / V9 constant<br/>0x5000:8<br/>0x5000"])
class F0_V9 constantValue;
F0_V12(["pointer_chase_budget / V12 constant<br/>0x20:8<br/>0x20"])
class F0_V12 constantValue;
F0_O1["pointer_chase_budget / O1 COPY<br/>ram:0x17000<br/>writes object_pointer<br/>inputs 0x4000:8"]
F0_O2["pointer_chase_budget / O2 STORE<br/>ram:0x17001<br/>inputs 0x1:8, 0x4020:8, 0x5000:8"]
class F0_O2 loadStoreOperation;
F0_O4["pointer_chase_budget / O4 INT_ADD<br/>ram:0x17003<br/>writes u_20:8<br/>inputs object_pointer, 0x20:8"]
F0_O5["pointer_chase_budget / O5 LOAD<br/>ram:0x17004<br/>writes u_28:8<br/>inputs 0x1:8, u_20:8"]
class F0_O5 loadStoreOperation;
F0_O4 -->|value / def-use / must| F0_V1
F0_O5 -->|address / must| F0_V2
F0_O1 -->|value / def-use / must| F0_V6
F0_O2 -->|value / def-use / must| F0_V7
F0_O5 -->|value / def-use / must| F0_V7
F0_O2 -->|address / must| F0_V8
F0_O2 -->|value / def-use / must| F0_V9
F0_O4 -->|value / def-use / must| F0_V12
F0_V1 -->|value / def-use / must| F0_O1
F0_O5 -->|memory contents / must| F0_O1
F0_O5 -->|memory contents / must| F0_O2
F0_V2 -->|value / def-use / must| F0_O4
F0_V3 -->|value / def-use / must| F0_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("pointer_chase_budget / V3 SSA output<br/>u_28:8<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V4(["pointer_chase_budget / V4 SSA output<br/>u_30:8<br/>def O6"])
F0_V5(["pointer_chase_budget / V5 SSA output<br/>u_38:4<br/>def O7"])
F0_O6["pointer_chase_budget / O6 INT_ADD<br/>ram:0x17005<br/>writes u_30:8<br/>inputs u_28:8, 0x8:8"]
F0_O7["pointer_chase_budget / O7 LOAD<br/>ram:0x17006<br/>writes u_38:4<br/>inputs 0x1:8, u_30:8"]
class F0_O7 loadStoreOperation;
F0_V3 -->|value / def-use / must| F0_O6
F0_V4 -->|address / must| F0_O7
F0_O6 -->|value / def-use / must| F0_V4
F0_O7 -->|value / def-use / must| F0_V5
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

