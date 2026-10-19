# Global DFG Integration Report: S1_2ScalarRepeatedCallsiteReturns

Two callsites invoke the same scalar helper with distinct constants. The helper computes x+1 and returns it through RAX; input, result, and traversal relations must remain callsite-matched.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["scalar_increment_callee<br/>ram:0x832100"])
CALL_F1(["repeated_scalar_callsite_caller<br/>ram:0x832000"])
CALL_F1 -->|O2 at ram:0x832000 / direct| CALL_F0
CALL_F1 -->|O5 at ram:0x832000 / direct| CALL_F0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-4783059d2ae986460c156238b3d854470b280d869de17d15d4185b3f88511d25` (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| scalar_increment_callee | none | no | none |
| repeated_scalar_callsite_caller | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| scalar_increment_callee | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| repeated_scalar_callsite_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| scalar_increment_callee | ram:0x832100 | 1 | 1 | 3 | 0 | 0 | yes |
| repeated_scalar_callsite_caller | ram:0x832000 | 1 | 6 | 9 | 2 | 0 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| repeated_scalar_callsite_caller@ram:8593408/g:2/call:8593408:1 | scalar_increment_callee | `RCX` | No direct callee LOAD supplied | repeated_scalar_callsite_caller SSA output V3 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| repeated_scalar_callsite_caller@ram:8593408/g:2/call:8593408:4 | scalar_increment_callee | `RCX` | No direct callee LOAD supplied | repeated_scalar_callsite_caller SSA output V5 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function scalar_increment_callee

Entry: ram:0x832100; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t fx_increment(uint64_t x) {
    return x + 1;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x832100 | 0 | INT_ADD | RAX | RCX, 0x1:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x832100 … ram:0x832100\nops=1"]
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
F0_V1["V1 SSA output\nRAX"]
F0_V2["V2 local entry\nRCX"]
class F0_V2 entryPoint;
F0_V3["V3 constant\n0x1:8\n0x1"]
class F0_V3 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_V2 -->|input 0| F0_O1
F0_V3 -->|input 1| F0_O1
F0_O1 -->|writes RAX| F0_V1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x832100 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x1:8 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V2 | RCX (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function repeated_scalar_callsite_caller

Entry: ram:0x832000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void fx_two_calls(void) {
    uint64_t first = fx_increment(0x111);
    uint64_t second = fx_increment(0x222);
    observe(first);
    observe(second);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x832000 | 0 | COPY | RCX | 0x111:8 |
| ram:0x832000 | 1 | CALL | — | 0x832100:8 |
| ram:0x832000 | 2 | COPY | u_832100:8 | RAX |
| ram:0x832000 | 3 | COPY | RCX | 0x222:8 |
| ram:0x832000 | 4 | CALL | — | 0x832100:8 |
| ram:0x832000 | 5 | COPY | u_832108:8 | RAX |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x832000 … ram:0x832000\nops=6"]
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
F1_V1["V1 call effect\nRAX"]
F1_V2["V2 call effect\nRAX"]
F1_V3["V3 SSA output\nRCX"]
F1_V4["V4 SSA output\nu_832100:8"]
F1_V5["V5 SSA output\nRCX"]
F1_V6["V6 SSA output\nu_832108:8"]
F1_V7["V7 constant\n0x111:8\n0x111"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x832100:8\n0x832100"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x222:8\n0x222"]
class F1_V9 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 CALL\nB1"]
F1_O3["O3 COPY\nB1"]
F1_O4["O4 COPY\nB1"]
F1_O5["O5 CALL\nB1"]
F1_O6["O6 COPY\nB1"]
F1_V7 -->|input 0| F1_O1
F1_O1 -->|writes RCX| F1_V3
F1_V8 -->|input 0| F1_O2
F1_V1 -->|input 0| F1_O3
F1_O3 -->|writes u_832100:8| F1_V4
F1_V9 -->|input 0| F1_O4
F1_O4 -->|writes RCX| F1_V5
F1_V8 -->|input 0| F1_O5
F1_V2 -->|input 0| F1_O6
F1_O6 -->|writes u_832108:8| F1_V6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x832000 + 0 | COPY | V7 | V3 | true | exact under CFG |
| O2 | B1 | ram:0x832000 + 1 | CALL | V8 | — | true | exact under CFG |
| O3 | B1 | ram:0x832000 + 2 | COPY | V1 | V4 | true | exact under CFG |
| O4 | B1 | ram:0x832000 + 3 | COPY | V9 | V5 | true | exact under CFG |
| O5 | B1 | ram:0x832000 + 4 | CALL | V8 | — | true | exact under CFG |
| O6 | B1 | ram:0x832000 + 5 | COPY | V2 | V6 | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O2 | — |  | yes |
| V2 | call effect | RAX | O5 | — |  | yes |
| V3 | SSA output | RCX | O1 | — |  | yes |
| V4 | SSA output | u_832100:8 | O3 | — |  | yes |
| V5 | SSA output | RCX | O4 | — |  | yes |
| V6 | SSA output | u_832108:8 | O6 | — |  | yes |
| V7 | constant | 0x111:8 | — | 0x111 |  | yes |
| V8 | constant | 0x832100:8 | — | 0x832100 |  | yes |
| V9 | constant | 0x222:8 | — | 0x222 |  | yes |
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
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| repeated_scalar_callsite_caller@ram:8593408/g:2/call:8593408:1 | 0 | O2 | V8 | 0x832100 | virtual target/effect relation resolved at query time |
| repeated_scalar_callsite_caller@ram:8593408/g:2/call:8593408:4 | 0 | O5 | V8 | 0x832100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: scalar_increment_callee / V2 local entry / RCX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V3(["repeated_scalar_callsite_caller / V3 SSA output<br/>RCX<br/>def O1"])
F1_V5(["repeated_scalar_callsite_caller / V5 SSA output<br/>RCX<br/>def O4"])
F1_V7(["repeated_scalar_callsite_caller / V7 constant<br/>0x111:8<br/>0x111"])
class F1_V7 constantValue;
F1_V9(["repeated_scalar_callsite_caller / V9 constant<br/>0x222:8<br/>0x222"])
class F1_V9 constantValue;
F1_O1["repeated_scalar_callsite_caller / O1 COPY<br/>ram:0x832000<br/>writes RCX<br/>inputs 0x111:8"]
F1_O4["repeated_scalar_callsite_caller / O4 COPY<br/>ram:0x832000<br/>writes RCX<br/>inputs 0x222:8"]
F0_V2(("scalar_increment_callee / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 entryPointOrigin;
F0_V2 -.->|call input / may| F1_V3
F0_V2 -.->|call input / may| F1_V5
F1_O1 -->|value / def-use / must| F1_V7
F1_O4 -->|value / def-use / must| F1_V9
F1_V3 -->|value / def-use / must| F1_O1
F1_V5 -->|value / def-use / must| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **10**; nodes: **9**; edges: **8**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["repeated_scalar_callsite_caller / V1 call effect<br/>RAX<br/>def O2"])
F1_V2(["repeated_scalar_callsite_caller / V2 call effect<br/>RAX<br/>def O5"])
F1_V4(["repeated_scalar_callsite_caller / V4 SSA output<br/>u_832100:8<br/>def O3"])
F1_V6(["repeated_scalar_callsite_caller / V6 SSA output<br/>u_832108:8<br/>def O6"])
F1_O3["repeated_scalar_callsite_caller / O3 COPY<br/>ram:0x832000<br/>writes u_832100:8<br/>inputs RAX"]
F1_O6["repeated_scalar_callsite_caller / O6 COPY<br/>ram:0x832000<br/>writes u_832108:8<br/>inputs RAX"]
F0_V1(["scalar_increment_callee / V1 SSA output<br/>RAX<br/>def O1"])
F0_V2(("scalar_increment_callee / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 entryPointOrigin;
F0_O1["scalar_increment_callee / O1 INT_ADD<br/>ram:0x832100<br/>writes RAX<br/>inputs RCX, 0x1:8"]
F1_V1 -->|value / def-use / must| F1_O3
F1_V2 -->|value / def-use / must| F1_O6
F1_O3 -->|value / def-use / must| F1_V4
F1_O6 -->|value / def-use / must| F1_V6
F0_V1 -.->|call effect / return state / may| F1_V1
F0_V1 -.->|call effect / return state / may| F1_V2
F0_V2 -->|value / def-use / must| F0_O1
F0_O1 -->|value / def-use / must| F0_V1
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: repeated_scalar_callsite_caller / V3 / RCX / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **2**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["repeated_scalar_callsite_caller / V3 SSA output<br/>RCX<br/>def O1<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_N1(["repeated_scalar_callsite_caller / V7 constant<br/>0x111:8<br/>0x111<br/>selected bits [0,64&#41;"])
VF0_B_N0 -->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / witnessed by repeated_scalar_callsite_caller / O1 COPY<br/>ram:0x832000<br/>writes RCX<br/>inputs 0x111:8| VF0_B_N1
class VF0_B_N0 valueFlowOrigin;
class VF0_B_N1 constantValue;
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **5**; transitions: **4**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N4(["scalar_increment_callee / V1 SSA output<br/>RAX<br/>def O1<br/>selected bits [0,64&#41;"])
VF0_F_N2(["scalar_increment_callee / V2 local entry<br/>RCX<br/>selected bits [0,64&#41;"])
VF0_F_N1(["repeated_scalar_callsite_caller / V1 call effect<br/>RAX<br/>def O2<br/>selected bits [0,64&#41;"])
VF0_F_N3(["repeated_scalar_callsite_caller / V3 SSA output<br/>RCX<br/>def O1<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_N0(["repeated_scalar_callsite_caller / V4 SSA output<br/>u_832100:8<br/>def O3<br/>selected bits [0,64&#41;"])
VF0_F_N1 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / may / calls repeated_scalar_callsite_caller@ram:8593408/g:2/call:8593408:1 / witnessed by repeated_scalar_callsite_caller / O3 COPY<br/>ram:0x832000<br/>writes u_832100:8<br/>inputs RAX| VF0_F_N0
VF0_F_N3 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / calls repeated_scalar_callsite_caller@ram:8593408/g:2/call:8593408:1 / witnessed by repeated_scalar_callsite_caller / O2 CALL<br/>ram:0x832000<br/>inputs 0x832100:8| VF0_F_N2
VF0_F_N4 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / calls repeated_scalar_callsite_caller@ram:8593408/g:2/call:8593408:1 / witnessed by repeated_scalar_callsite_caller / O2 CALL<br/>ram:0x832000<br/>inputs 0x832100:8| VF0_F_N1
VF0_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / may / calls repeated_scalar_callsite_caller@ram:8593408/g:2/call:8593408:1 / witnessed by scalar_increment_callee / O1 INT_ADD<br/>ram:0x832100<br/>writes RAX<br/>inputs RCX, 0x1:8| VF0_F_N4
class VF0_F_N2 entryPoint;
class VF0_F_N3 valueFlowOrigin;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 2: repeated_scalar_callsite_caller / V2 / RAX / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **6**; transitions: **5**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N4(["scalar_increment_callee / V1 SSA output<br/>RAX<br/>def O1<br/>selected bits [0,64&#41;"])
VF1_B_N0(["scalar_increment_callee / V2 local entry<br/>RCX<br/>selected bits [0,64&#41;"])
VF1_B_N5(["scalar_increment_callee / V3 constant<br/>0x1:8<br/>0x1<br/>selected bits [0,64&#41;"])
VF1_B_N3(["repeated_scalar_callsite_caller / V2 call effect<br/>RAX<br/>def O5<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_N1(["repeated_scalar_callsite_caller / V5 SSA output<br/>RCX<br/>def O4<br/>selected bits [0,64&#41;"])
VF1_B_N2(["repeated_scalar_callsite_caller / V9 constant<br/>0x222:8<br/>0x222<br/>selected bits [0,64&#41;"])
VF1_B_N0 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard target&#40;scalar_increment_callee@ram:8593664&#41; / calls repeated_scalar_callsite_caller@ram:8593408/g:2/call:8593408:4 / witnessed by repeated_scalar_callsite_caller / O5 CALL<br/>ram:0x832000<br/>inputs 0x832100:8| VF1_B_N1
VF1_B_N1 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / may / guard target&#40;scalar_increment_callee@ram:8593664&#41; / calls repeated_scalar_callsite_caller@ram:8593408/g:2/call:8593408:4 / witnessed by repeated_scalar_callsite_caller / O4 COPY<br/>ram:0x832000<br/>writes RCX<br/>inputs 0x222:8| VF1_B_N2
VF1_B_N3 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard target&#40;scalar_increment_callee@ram:8593664&#41; / calls repeated_scalar_callsite_caller@ram:8593408/g:2/call:8593408:4 / witnessed by repeated_scalar_callsite_caller / O5 CALL<br/>ram:0x832000<br/>inputs 0x832100:8| VF1_B_N4
VF1_B_N4 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD output may depend on all lower input bits / conservative support / may / guard target&#40;scalar_increment_callee@ram:8593664&#41; / calls repeated_scalar_callsite_caller@ram:8593408/g:2/call:8593408:4 / witnessed by scalar_increment_callee / O1 INT_ADD<br/>ram:0x832100<br/>writes RAX<br/>inputs RCX, 0x1:8| VF1_B_N0
VF1_B_N4 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD output may depend on all lower input bits / conservative support / may / guard target&#40;scalar_increment_callee@ram:8593664&#41; / calls repeated_scalar_callsite_caller@ram:8593408/g:2/call:8593408:4 / witnessed by scalar_increment_callee / O1 INT_ADD<br/>ram:0x832100<br/>writes RAX<br/>inputs RCX, 0x1:8| VF1_B_N5
class VF1_B_N0 entryPoint;
class VF1_B_N2 constantValue;
class VF1_B_N3 valueFlowOrigin;
class VF1_B_N5 constantValue;
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **2**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N1(["repeated_scalar_callsite_caller / V2 call effect<br/>RAX<br/>def O5<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_F_N0(["repeated_scalar_callsite_caller / V6 SSA output<br/>u_832108:8<br/>def O6<br/>selected bits [0,64&#41;"])
VF1_F_N1 -->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / witnessed by repeated_scalar_callsite_caller / O6 COPY<br/>ram:0x832000<br/>writes u_832108:8<br/>inputs RAX| VF1_F_N0
class VF1_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

