# Global DFG Integration Report: ExternalLifetimeContractDeclaresNoEnd

An exact-address external effect contract states that the call cannot end an existing object lifetime. The semantic view remains continuous while unrelated unknown memory effects stay outside this contract.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["external_lifetime_contract_reader<br/>ram:0xd54000"])
CALL_OUTSIDE_F0_C0["Direct target outside this report<br/>0xf14000"]
CALL_F0 -->|O5 at ram:0xd54000 / direct| CALL_OUTSIDE_F0_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_OUTSIDE_F0_C0 externalTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-1e80aaf96cf4ec6fe47777dbe6cccc96569452147f74d23ddd1f1e02a5910442` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| external_lifetime_contract_reader | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| external_lifetime_contract_reader | ram:0xd54000 | 1 | 9 | 12 | 1 | 2 | yes |

## Query observations

- The report compares two builds of identical Low P-code under distinct exact-address lifetime summaries.

## Function external_lifetime_contract_reader

Entry: ram:0xd54000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct fx_Object { unsigned int value; };
void inspect_external_call(fx_Object *p) {
    unsigned int before = p->value;
    external_call(p); // The external body is unavailable; only its narrow effect contract is supplied.
    unsigned int after = p->value;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd54000 | 0 | COPY | u_d540f8:8 | RCX |
| ram:0xd54000 | 1 | INT_ADD | u_d54100:8 | u_d540f8:8, 0x20:8 |
| ram:0xd54000 | 2 | LOAD | u_d54108:4 | 0x1:8, u_d54100:8 |
| ram:0xd54000 | 3 | COPY | u_d5410c:4 | u_d54108:4 |
| ram:0xd54000 | 4 | CALL | — | 0xf14000:8, RCX |
| ram:0xd54000 | 5 | INT_ADD | u_d54110:8 | u_d540f8:8, 0x20:8 |
| ram:0xd54000 | 6 | LOAD | u_d54118:4 | 0x1:8, u_d54110:8 |
| ram:0xd54000 | 7 | COPY | u_d5411c:4 | u_d54118:4 |
| ram:0xd54000 | 8 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd54000 … ram:0xd54000\nops=9"]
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
F0_V4["V4 SSA output\nu_d5410c:4"]
F0_V7["V7 SSA output\nu_d5411c:4"]
F0_V8["V8 local entry\nRCX"]
class F0_V8 entryPoint;
F0_V9["V9 constant\n0x20:8\n0x20"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x1:8\n0x1"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0xf14000:8\n0xf14000"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x0:8\n0x0"]
class F0_V12 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 LOAD\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 COPY\nB1"]
F0_O5["O5 CALL\nB1"]
F0_O6["O6 INT_ADD\nB1"]
F0_O7["O7 LOAD\nB1"]
class F0_O7 loadStoreOperation;
F0_O8["O8 COPY\nB1"]
F0_O9["O9 RETURN\nB1"]
F0_V8 -->|input 0| F0_O1
F0_O1 -->|writes u_d540f8:8 / input 0| F0_O2
F0_V9 -->|input 1| F0_O2
F0_V10 -->|input 0| F0_O3
F0_O2 -->|writes u_d54100:8 / input 1| F0_O3
F0_O3 -->|writes u_d54108:4 / input 0| F0_O4
F0_O4 -->|writes u_d5410c:4| F0_V4
F0_V11 -->|input 0| F0_O5
F0_V8 -->|input 1| F0_O5
F0_O1 -->|writes u_d540f8:8 / input 0| F0_O6
F0_V9 -->|input 1| F0_O6
F0_V10 -->|input 0| F0_O7
F0_O6 -->|writes u_d54110:8 / input 1| F0_O7
F0_O7 -->|writes u_d54118:4 / input 0| F0_O8
F0_O8 -->|writes u_d5411c:4| F0_V7
F0_V12 -->|input 0| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd54000 + 0 | COPY | V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd54000 + 1 | INT_ADD | V1, V9 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd54000 + 2 | LOAD | V10, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd54000 + 3 | COPY | V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xd54000 + 4 | CALL | V11, V8 | — | true | exact under CFG |
| O6 | B1 | ram:0xd54000 + 5 | INT_ADD | V1, V9 | V5 | true | exact under CFG |
| O7 | B1 | ram:0xd54000 + 6 | LOAD | V10, V5 | V6 | true | exact under CFG |
| O8 | B1 | ram:0xd54000 + 7 | COPY | V6 | V7 | true | exact under CFG |
| O9 | B1 | ram:0xd54000 + 8 | RETURN | V12 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d540f8:8 | O1 | — |  | yes |
| V2 | SSA output | u_d54100:8 | O2 | — |  | yes |
| V3 | SSA output | u_d54108:4 | O3 | — |  | yes |
| V4 | SSA output | u_d5410c:4 | O4 | — |  | yes |
| V5 | SSA output | u_d54110:8 | O6 | — |  | yes |
| V6 | SSA output | u_d54118:4 | O7 | — |  | yes |
| V7 | SSA output | u_d5411c:4 | O8 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x20:8 | — | 0x20 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0xf14000:8 | — | 0xf14000 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 INT_ADD input[0] | V1 | u_d540f8:8 |
| RCX (register offset 0x8, 8 bytes) | O3 LOAD input[1] | V2 | u_d54100:8 |
| RCX (register offset 0x8, 8 bytes) | O4 COPY input[0] | V3 | u_d54108:4 |
| RCX (register offset 0x8, 8 bytes) | O5 CALL input[1] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V1 | u_d540f8:8 |
| RCX (register offset 0x8, 8 bytes) | O7 LOAD input[1] | V5 | u_d54110:8 |
| RCX (register offset 0x8, 8 bytes) | O8 COPY input[0] | V6 | u_d54118:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| external_lifetime_contract_reader@ram:13975552/g:1/call:13975552:4 | 0 | O5 | V11 | 0xf14000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V2 | V3 | 4 | none observed | no |
| M2 | O7 | LOAD | V5 | V6 | 4 | M1 | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: external_lifetime_contract_reader / V3 SSA output / u_d54108:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **10**; nodes: **9**; edges: **8**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["external_lifetime_contract_reader / V1 SSA output<br/>u_d540f8:8<br/>def O1"])
F0_V2(["external_lifetime_contract_reader / V2 SSA output<br/>u_d54100:8<br/>def O2"])
F0_V3(("external_lifetime_contract_reader / V3 SSA output<br/>u_d54108:4<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V8(["external_lifetime_contract_reader / V8 local entry<br/>RCX"])
class F0_V8 entryPoint;
F0_V9(["external_lifetime_contract_reader / V9 constant<br/>0x20:8<br/>0x20"])
class F0_V9 constantValue;
F0_V10(["external_lifetime_contract_reader / V10 constant<br/>0x1:8<br/>0x1"])
class F0_V10 constantValue;
F0_O1["external_lifetime_contract_reader / O1 COPY<br/>ram:0xd54000<br/>writes u_d540f8:8<br/>inputs RCX"]
F0_O2["external_lifetime_contract_reader / O2 INT_ADD<br/>ram:0xd54000<br/>writes u_d54100:8<br/>inputs u_d540f8:8, 0x20:8"]
F0_O3["external_lifetime_contract_reader / O3 LOAD<br/>ram:0xd54000<br/>writes u_d54108:4<br/>inputs 0x1:8, u_d54100:8"]
class F0_O3 loadStoreOperation;
F0_O2 -->|value / def-use / must| F0_V1
F0_O3 -->|address / must| F0_V2
F0_O1 -->|value / def-use / must| F0_V8
F0_O2 -->|value / def-use / must| F0_V9
F0_O3 -->|value / def-use / must| F0_V10
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
F0_V3 -->|value / def-use / must| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: external_lifetime_contract_reader / V10 constant<br/>0x1:8<br/>0x1<br/>guard: unknown<br/>certainty: unknown"}}
F0_V10 -.->|incomplete frontier| F0_V3_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("external_lifetime_contract_reader / V3 SSA output<br/>u_d54108:4<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V4(["external_lifetime_contract_reader / V4 SSA output<br/>u_d5410c:4<br/>def O4"])
F0_O4["external_lifetime_contract_reader / O4 COPY<br/>ram:0xd54000<br/>writes u_d5410c:4<br/>inputs u_d54108:4"]
F0_V3 -->|value / def-use / must| F0_O4
F0_O4 -->|value / def-use / must| F0_V4
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: external_lifetime_contract_reader / V4 SSA output<br/>u_d5410c:4<br/>def O4<br/>guard: unknown<br/>certainty: unknown"}}
F0_V4 -.->|incomplete frontier| F0_V3_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: external_lifetime_contract_reader / V6 SSA output / u_d54118:4

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **12**; nodes: **11**; edges: **11**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["external_lifetime_contract_reader / V1 SSA output<br/>u_d540f8:8<br/>def O1"])
F0_V5(["external_lifetime_contract_reader / V5 SSA output<br/>u_d54110:8<br/>def O6"])
F0_V6(("external_lifetime_contract_reader / V6 SSA output<br/>u_d54118:4<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_V8(["external_lifetime_contract_reader / V8 local entry<br/>RCX"])
class F0_V8 entryPoint;
F0_V9(["external_lifetime_contract_reader / V9 constant<br/>0x20:8<br/>0x20"])
class F0_V9 constantValue;
F0_V10(["external_lifetime_contract_reader / V10 constant<br/>0x1:8<br/>0x1"])
class F0_V10 constantValue;
F0_V11(["external_lifetime_contract_reader / V11 constant<br/>0xf14000:8<br/>0xf14000"])
class F0_V11 constantValue;
F0_O1["external_lifetime_contract_reader / O1 COPY<br/>ram:0xd54000<br/>writes u_d540f8:8<br/>inputs RCX"]
F0_O5["external_lifetime_contract_reader / O5 CALL<br/>ram:0xd54000<br/>inputs 0xf14000:8, RCX"]
F0_O6["external_lifetime_contract_reader / O6 INT_ADD<br/>ram:0xd54000<br/>writes u_d54110:8<br/>inputs u_d540f8:8, 0x20:8"]
F0_O7["external_lifetime_contract_reader / O7 LOAD<br/>ram:0xd54000<br/>writes u_d54118:4<br/>inputs 0x1:8, u_d54110:8"]
class F0_O7 loadStoreOperation;
F0_O6 -->|value / def-use / must| F0_V1
F0_O7 -->|address / must| F0_V5
F0_O1 -->|value / def-use / must| F0_V8
F0_O5 -->|value / def-use / must| F0_V8
F0_O6 -->|value / def-use / must| F0_V9
F0_O7 -->|value / def-use / must| F0_V10
F0_O5 -->|value / def-use / must| F0_V11
F0_V1 -->|value / def-use / must| F0_O1
F0_O7 -.->|memory contents / unknown| F0_O5
F0_V5 -->|value / def-use / must| F0_O6
F0_V6 -->|value / def-use / must| F0_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V6_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>node: external_lifetime_contract_reader / V11 constant<br/>0xf14000:8<br/>0xf14000<br/>guard: unknown<br/>certainty: unknown"}}
F0_V11 -.->|incomplete frontier| F0_V6_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V6_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V6(("external_lifetime_contract_reader / V6 SSA output<br/>u_d54118:4<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_V7(["external_lifetime_contract_reader / V7 SSA output<br/>u_d5411c:4<br/>def O8"])
F0_O8["external_lifetime_contract_reader / O8 COPY<br/>ram:0xd54000<br/>writes u_d5411c:4<br/>inputs u_d54118:4"]
F0_V6 -->|value / def-use / must| F0_O8
F0_O8 -->|value / def-use / must| F0_V7
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

