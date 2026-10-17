# Global DFG Integration Report: M14InterproceduralAdjustorDeltaMinus0x10

An adjustor thunk subtracts 0x10 from its RCX receiver, passes the adjusted pointer to a separate base method, and the callee reads +0x20. The report must expose the contextual route whose net caller-relative field address is +0x10.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["m14_adjustor_thunk<br/>ram:0x81f000"])
CALL_F1(["m14_adjusted_base_method<br/>ram:0x81f100"])
CALL_F0 -->|O3 at ram:0x81f000 / direct| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-762aa5b00d8d31808cc4900faf419aeda5f807aa8090d82db505506c70b59b1f` (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| m14_adjustor_thunk | none | no | none |
| m14_adjusted_base_method | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| m14_adjustor_thunk | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| m14_adjusted_base_method | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| m14_adjustor_thunk | ram:0x81f000 | 1 | 4 | 6 | 1 | 0 | yes |
| m14_adjusted_base_method | ram:0x81f100 | 1 | 3 | 6 | 0 | 1 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| m14_adjustor_thunk@ram:8515584/g:2/call:8515584:2 | m14_adjusted_base_method | `RCX` | No direct callee LOAD supplied | m14_adjustor_thunk SSA output V2 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function m14_adjustor_thunk

Entry: ram:0x81f000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void adjustor(unsigned char *complete) {
    unsigned char *secondary = complete - 0x10;
    base_method(secondary);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x81f000 | 0 | INT_ADD | u_81f100:8 | RCX, 0xfffffffffffffff0:8 |
| ram:0x81f000 | 1 | COPY | RCX | u_81f100:8 |
| ram:0x81f000 | 2 | CALL | — | 0x81f100:8 |
| ram:0x81f000 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x81f000 … ram:0x81f000\nops=4"]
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
F0_V2["V2 SSA output\nRCX"]
F0_V3["V3 local entry\nRCX"]
class F0_V3 entryPoint;
F0_V4["V4 constant\n0xfffffffffffffff0:8\n0xfffffffffffffff0"]
class F0_V4 constantValue;
F0_V5["V5 constant\n0x81f100:8\n0x81f100"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x0:8\n0x0"]
class F0_V6 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 COPY\nB1"]
F0_O3["O3 CALL\nB1"]
F0_O4["O4 RETURN\nB1"]
F0_V3 -->|input 0| F0_O1
F0_V4 -->|input 1| F0_O1
F0_O1 -->|writes u_81f100:8 / input 0| F0_O2
F0_O2 -->|writes RCX| F0_V2
F0_V5 -->|input 0| F0_O3
F0_V6 -->|input 0| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x81f000 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x81f000 + 1 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x81f000 + 2 | CALL | V5 | — | true | exact under CFG |
| O4 | B1 | ram:0x81f000 + 3 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_81f100:8 | O1 | — |  | yes |
| V2 | SSA output | RCX | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0xfffffffffffffff0:8 | — | 0xfffffffffffffff0 |  | yes |
| V5 | constant | 0x81f100:8 | — | 0x81f100 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 COPY input[0] | V1 | u_81f100:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| m14_adjustor_thunk@ram:8515584/g:2/call:8515584:2 | 0 | O3 | V5 | 0x81f100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function m14_adjusted_base_method

Entry: ram:0x81f100; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int base_method(unsigned char *secondary) {
    return *(unsigned int *)(secondary + 0x20);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x81f100 | 0 | INT_ADD | u_81f200:8 | RCX, 0x20:8 |
| ram:0x81f100 | 1 | LOAD | u_81f208:4 | 0x1:8, u_81f200:8 |
| ram:0x81f100 | 2 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x81f100 … ram:0x81f100\nops=3"]
F1_ENTRY -->|entry e1| F1_B1
class F1_ENTRY entryPoint;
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
F1_V2["V2 SSA output\nu_81f208:4"]
F1_V3["V3 local entry\nRCX"]
class F1_V3 entryPoint;
F1_V4["V4 constant\n0x20:8\n0x20"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x1:8\n0x1"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 RETURN\nB1"]
F1_V3 -->|input 0| F1_O1
F1_V4 -->|input 1| F1_O1
F1_V5 -->|input 0| F1_O2
F1_O1 -->|writes u_81f200:8 / input 1| F1_O2
F1_O2 -->|writes u_81f208:4| F1_V2
F1_V6 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x81f100 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x81f100 + 1 | LOAD | V5, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x81f100 + 2 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_81f200:8 | O1 | — |  | yes |
| V2 | SSA output | u_81f208:4 | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x20:8 | — | 0x20 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_81f200:8 |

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
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: m14_adjusted_base_method / V3 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **9**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V3(("m14_adjusted_base_method / V3 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V3 entryPointOrigin;
F0_V1(["m14_adjustor_thunk / V1 SSA output<br/>u_81f100:8<br/>def O1"])
F0_V2(["m14_adjustor_thunk / V2 SSA output<br/>RCX<br/>def O2"])
F0_V3(["m14_adjustor_thunk / V3 local entry<br/>RCX"])
class F0_V3 entryPoint;
F0_V4(["m14_adjustor_thunk / V4 constant<br/>0xfffffffffffffff0:8<br/>0xfffffffffffffff0"])
class F0_V4 constantValue;
F0_O1["m14_adjustor_thunk / O1 INT_ADD<br/>ram:0x81f000<br/>writes u_81f100:8<br/>inputs RCX, 0xfffffffffffffff0:8"]
F0_O2["m14_adjustor_thunk / O2 COPY<br/>ram:0x81f000<br/>writes RCX<br/>inputs u_81f100:8"]
F0_O2 -->|value / def-use / must| F0_V1
F1_V3 -.->|call input / may| F0_V2
F0_O1 -->|value / def-use / must| F0_V3
F0_O1 -->|value / def-use / must| F0_V4
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: m14_adjustor_thunk / V3 local entry<br/>RCX<br/>guard: unknown<br/>certainty: unknown"}}
F0_V3 -.->|incomplete frontier| F1_V3_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["m14_adjusted_base_method / V1 SSA output<br/>u_81f200:8<br/>def O1"])
F1_V2(["m14_adjusted_base_method / V2 SSA output<br/>u_81f208:4<br/>def O2"])
F1_V3(("m14_adjusted_base_method / V3 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V3 entryPointOrigin;
F1_O1["m14_adjusted_base_method / O1 INT_ADD<br/>ram:0x81f100<br/>writes u_81f200:8<br/>inputs RCX, 0x20:8"]
F1_O2["m14_adjusted_base_method / O2 LOAD<br/>ram:0x81f100<br/>writes u_81f208:4<br/>inputs 0x1:8, u_81f200:8"]
class F1_O2 loadStoreOperation;
F1_V1 -->|address / must| F1_O2
F1_V3 -->|value / def-use / must| F1_O1
F1_O1 -->|value / def-use / must| F1_V1
F1_O2 -->|value / def-use / must| F1_V2
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

