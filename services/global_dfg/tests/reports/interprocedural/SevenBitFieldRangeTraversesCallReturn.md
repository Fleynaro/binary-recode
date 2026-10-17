# Global DFG Integration Report: SevenBitFieldRangeTraversesCallReturn

Carries an unaligned seven-bit field from RCX through a masked shift, returns it in RAX, and observes it in the caller.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["bitfield_return_B<br/>ram:0x1e000"])
CALL_F1(["bitfield_return_A<br/>ram:0x1d000"])
CALL_F1 -->|O2 at ram:0x1d001 / direct| CALL_F0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| bitfield_return_B | none | no | none |
| bitfield_return_A | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| bitfield_return_B | ram:0x1e000 | 1 | 4 | 7 | 0 | 0 | yes |
| bitfield_return_A | ram:0x1d000 | 2 | 4 | 6 | 1 | 0 | yes |

## Query observations

- The callee transports only input bits [0,7) and places them in return bits [3,10).
- The RAX call effect must preserve that same selected interval with a matched call-site provenance route.
- Forward and backward diagrams must cross the same callee return boundary and continue to the caller use.

## Function bitfield_return_B

Entry: ram:0x1e000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t bitfield_return_B(uint64_t value) {
    return (value & 0x7fu) << 3;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1e000 | 0 | INT_AND | u_500:8 | RCX, 0x7f:8 |
| ram:0x1e001 | 0 | INT_LEFT | u_508:8 | u_500:8, 0x3:8 |
| ram:0x1e002 | 0 | COPY | RAX | u_508:8 |
| ram:0x1e003 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x1e000 … ram:0x1e003\nops=4"]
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
F0_V3["V3 SSA output\nRAX"]
F0_V4["V4 local entry\nRCX"]
class F0_V4 entryPoint;
F0_V5["V5 constant\n0x7f:8\n0x7f"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x3:8\n0x3"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x0:8\n0x0"]
class F0_V7 constantValue;
F0_O1["O1 INT_AND\nB1"]
F0_O2["O2 INT_LEFT\nB1"]
F0_O3["O3 COPY\nB1"]
F0_O4["O4 RETURN\nB1"]
F0_V4 -->|input 0| F0_O1
F0_V5 -->|input 1| F0_O1
F0_O1 -->|writes u_500:8 / input 0| F0_O2
F0_V6 -->|input 1| F0_O2
F0_O2 -->|writes u_508:8 / input 0| F0_O3
F0_O3 -->|writes RAX| F0_V3
F0_V7 -->|input 0| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1e000 + 0 | INT_AND | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x1e001 + 0 | INT_LEFT | V1, V6 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x1e002 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x1e003 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_500:8 | O1 | — |  | yes |
| V2 | SSA output | u_508:8 | O2 | — |  | yes |
| V3 | SSA output | RAX | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x7f:8 | — | 0x7f |  | yes |
| V6 | constant | 0x3:8 | — | 0x3 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_AND input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 INT_LEFT input[0] | V1 | u_500:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_508:8 |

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

## Function bitfield_return_A

Entry: ram:0x1d000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void bitfield_return_A(uint64_t value) {
    RCX = RDI;
    uint64_t field = bitfield_return_B(value);
    consume(field);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1d000 | 0 | COPY | RCX | RDI |
| ram:0x1d001 | 0 | CALL | — | 0x1e000:8 |
| ram:0x1d002 | 0 | COPY | u_510:8 | RAX |
| ram:0x1d003 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x1d000 … ram:0x1d001\nops=2"]
F1_B2["B2\nram:0x1d002 … ram:0x1d003\nops=2"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 unconditional / in-slot 0| F1_B2
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V1["V1 call effect\nRAX"]
F1_V2["V2 SSA output\nRCX"]
F1_V3["V3 SSA output\nu_510:8"]
F1_V4["V4 local entry\nRDI"]
class F1_V4 entryPoint;
F1_V5["V5 constant\n0x1e000:8\n0x1e000"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 CALL\nB1"]
F1_O3["O3 COPY\nB2"]
F1_O4["O4 RETURN\nB2"]
F1_V4 -->|input 0| F1_O1
F1_O1 -->|writes RCX| F1_V2
F1_V5 -->|input 0| F1_O2
F1_V1 -->|input 0| F1_O3
F1_O3 -->|writes u_510:8| F1_V3
F1_V6 -->|input 0| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1d000 + 0 | COPY | V4 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x1d001 + 0 | CALL | V5 | — | true | exact under CFG |
| O3 | B2 | ram:0x1d002 + 0 | COPY | V1 | V3 | true | exact under CFG |
| O4 | B2 | ram:0x1d003 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O2 | — |  | yes |
| V2 | SSA output | RCX | O1 | — |  | yes |
| V3 | SSA output | u_510:8 | O3 | — |  | yes |
| V4 | local entry | RDI | — | — |  | yes |
| V5 | constant | 0x1e000:8 | — | 0x1e000 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDI (register offset 0x38, 8 bytes) | O1 COPY input[0] | V4 | RDI (register offset 0x38, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RDI (register offset 0x38, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| bitfield_return_A@ram:118784/g:2/call:118785:0 | 0 | O2 | V5 | 0x1e000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: bitfield_return_B / V4 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **6**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V2(["bitfield_return_A / V2 SSA output<br/>RCX<br/>def O1"])
F1_V4(["bitfield_return_A / V4 local entry<br/>RDI"])
class F1_V4 entryPoint;
F1_O1["bitfield_return_A / O1 COPY<br/>ram:0x1d000<br/>writes RCX<br/>inputs RDI"]
F0_V4(("bitfield_return_B / V4 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 entryPointOrigin;
F0_V4 -.->|call input / may| F1_V2
F1_O1 -->|value / def-use / must| F1_V4
F1_V2 -->|value / def-use / must| F1_O1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **14**; nodes: **10**; edges: **9**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["bitfield_return_A / V1 call effect<br/>RAX<br/>def O2"])
F1_V3(["bitfield_return_A / V3 SSA output<br/>u_510:8<br/>def O3"])
F1_O3["bitfield_return_A / O3 COPY<br/>ram:0x1d002<br/>writes u_510:8<br/>inputs RAX"]
F0_V1(["bitfield_return_B / V1 SSA output<br/>u_500:8<br/>def O1"])
F0_V2(["bitfield_return_B / V2 SSA output<br/>u_508:8<br/>def O2"])
F0_V3(["bitfield_return_B / V3 SSA output<br/>RAX<br/>def O3"])
F0_V4(("bitfield_return_B / V4 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 entryPointOrigin;
F0_O1["bitfield_return_B / O1 INT_AND<br/>ram:0x1e000<br/>writes u_500:8<br/>inputs RCX, 0x7f:8"]
F0_O2["bitfield_return_B / O2 INT_LEFT<br/>ram:0x1e001<br/>writes u_508:8<br/>inputs u_500:8, 0x3:8"]
F0_O3["bitfield_return_B / O3 COPY<br/>ram:0x1e002<br/>writes RAX<br/>inputs u_508:8"]
F1_V1 -->|value / def-use / must| F1_O3
F1_O3 -->|value / def-use / must| F1_V3
F0_V1 -->|value / def-use / must| F0_O2
F0_V2 -->|value / def-use / must| F0_O3
F0_V3 -.->|call effect / return state / may| F1_V1
F0_V4 -->|value / def-use / must| F0_O1
F0_O1 -->|value / def-use / must| F0_V1
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: bitfield_return_A / V2 / RCX / selected bits [0,7)

#### Backward value-flow traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; visited states: **2**; transitions: **2**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["bitfield_return_A / V2 SSA output<br/>RCX<br/>def O1<br/>selected bits [0,7&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_N1(["bitfield_return_A / V4 local entry<br/>RDI<br/>selected bits [0,7&#41;"])
VF0_B_FRONTIER1(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: bitfield_return_A / V4 local entry<br/>RDI<br/>selected bits: [0,7&#41;<br/>certainty: unknown"])
VF0_B_N0 -->|exact identity / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / COPY / role payload / COPY / witnessed by bitfield_return_A / O1 COPY<br/>ram:0x1d000<br/>writes RCX<br/>inputs RDI| VF0_B_N1
VF0_B_N1 -.->|unresolved dependency / source bits none to destination bits &#91;0,7&#41; / role payload / Function-entry value has no matched caller binding in the installed graph set / mapping unresolved / unknown| VF0_B_FRONTIER1
VF0_B_N1 -.->|incomplete frontier / no_caller_for_implicit_entry / unknown| VF0_B_STOP0
class VF0_B_N0 valueFlowOrigin;
class VF0_B_N1 entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_B_FRONTIER1 flowFrontier;
class VF0_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **7**; transitions: **6**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N5(["bitfield_return_B / V1 SSA output<br/>u_500:8<br/>def O1<br/>selected bits [0,7&#41;"])
VF0_F_N4(["bitfield_return_B / V2 SSA output<br/>u_508:8<br/>def O2<br/>selected bits [3,10&#41;"])
VF0_F_N6(["bitfield_return_B / V3 SSA output<br/>RAX<br/>def O3<br/>selected bits [3,10&#41;"])
VF0_F_N2(["bitfield_return_B / V4 local entry<br/>RCX<br/>selected bits [0,7&#41;"])
VF0_F_N1(["bitfield_return_A / V1 call effect<br/>RAX<br/>def O2<br/>selected bits [3,10&#41;"])
VF0_F_N3(["bitfield_return_A / V2 SSA output<br/>RCX<br/>def O1<br/>selected bits [0,7&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_N0(["bitfield_return_A / V3 SSA output<br/>u_510:8<br/>def O3<br/>selected bits [3,10&#41;"])
VF0_F_N1 -.->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / COPY / role payload / COPY / may / calls bitfield_return_A@ram:118784/g:2/call:118785:0 / witnessed by bitfield_return_A / O3 COPY<br/>ram:0x1d002<br/>writes u_510:8<br/>inputs RAX| VF0_F_N0
VF0_F_N3 -.->|exact identity / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / calls bitfield_return_A@ram:118784/g:2/call:118785:0 / witnessed by bitfield_return_A / O2 CALL<br/>ram:0x1d001<br/>inputs 0x1e000:8| VF0_F_N2
VF0_F_N5 -.->|extract/compose / source bits &#91;0,7&#41; to destination bits &#91;3,10&#41; / INT_LEFT / role payload / INT_LEFT moves bits toward more significant positions / may / calls bitfield_return_A@ram:118784/g:2/call:118785:0 / witnessed by bitfield_return_B / O2 INT_LEFT<br/>ram:0x1e001<br/>writes u_508:8<br/>inputs u_500:8, 0x3:8| VF0_F_N4
VF0_F_N4 -.->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / COPY / role payload / COPY / may / calls bitfield_return_A@ram:118784/g:2/call:118785:0 / witnessed by bitfield_return_B / O3 COPY<br/>ram:0x1e002<br/>writes RAX<br/>inputs u_508:8| VF0_F_N6
VF0_F_N6 -.->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / calls bitfield_return_A@ram:118784/g:2/call:118785:0 / witnessed by bitfield_return_A / O2 CALL<br/>ram:0x1d001<br/>inputs 0x1e000:8| VF0_F_N1
VF0_F_N2 -.->|exact identity / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_AND / role payload / INT_AND constant-bit mapping / may / calls bitfield_return_A@ram:118784/g:2/call:118785:0 / witnessed by bitfield_return_B / O1 INT_AND<br/>ram:0x1e000<br/>writes u_500:8<br/>inputs RCX, 0x7f:8| VF0_F_N5
class VF0_F_N2 entryPoint;
class VF0_F_N3 valueFlowOrigin;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 2: bitfield_return_A / V1 / RAX / selected bits [3,10)

#### Backward value-flow traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; visited states: **7**; transitions: **7**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N4(["bitfield_return_B / V1 SSA output<br/>u_500:8<br/>def O1<br/>selected bits [0,7&#41;"])
VF1_B_N3(["bitfield_return_B / V2 SSA output<br/>u_508:8<br/>def O2<br/>selected bits [3,10&#41;"])
VF1_B_N5(["bitfield_return_B / V3 SSA output<br/>RAX<br/>def O3<br/>selected bits [3,10&#41;"])
VF1_B_N0(["bitfield_return_B / V4 local entry<br/>RCX<br/>selected bits [0,7&#41;"])
VF1_B_N6(["bitfield_return_A / V1 call effect<br/>RAX<br/>def O2<br/>selected bits [3,10&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_N1(["bitfield_return_A / V2 SSA output<br/>RCX<br/>def O1<br/>selected bits [0,7&#41;"])
VF1_B_N2(["bitfield_return_A / V4 local entry<br/>RDI<br/>selected bits [0,7&#41;"])
VF1_B_FRONTIER6(["External or unresolved source frontier"])
VF1_B_STOP0(["Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: bitfield_return_A / V4 local entry<br/>RDI<br/>selected bits: [0,7&#41;<br/>guard: target&#40;bitfield_return_B@ram:122880&#41;<br/>call chain: bitfield_return_A@ram:118784/g:2/call:118785:0<br/>certainty: unknown"])
VF1_B_N0 -.->|exact identity / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard target&#40;bitfield_return_B@ram:122880&#41; / calls bitfield_return_A@ram:118784/g:2/call:118785:0 / witnessed by bitfield_return_A / O2 CALL<br/>ram:0x1d001<br/>inputs 0x1e000:8| VF1_B_N1
VF1_B_N1 -.->|exact identity / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / COPY / role payload / COPY / may / guard target&#40;bitfield_return_B@ram:122880&#41; / calls bitfield_return_A@ram:118784/g:2/call:118785:0 / witnessed by bitfield_return_A / O1 COPY<br/>ram:0x1d000<br/>writes RCX<br/>inputs RDI| VF1_B_N2
VF1_B_N3 -.->|extract/compose / source bits &#91;0,7&#41; to destination bits &#91;3,10&#41; / INT_LEFT / role payload / INT_LEFT preimage / may / guard target&#40;bitfield_return_B@ram:122880&#41; / calls bitfield_return_A@ram:118784/g:2/call:118785:0 / witnessed by bitfield_return_B / O2 INT_LEFT<br/>ram:0x1e001<br/>writes u_508:8<br/>inputs u_500:8, 0x3:8| VF1_B_N4
VF1_B_N5 -.->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / COPY / role payload / COPY / may / guard target&#40;bitfield_return_B@ram:122880&#41; / calls bitfield_return_A@ram:118784/g:2/call:118785:0 / witnessed by bitfield_return_B / O3 COPY<br/>ram:0x1e002<br/>writes RAX<br/>inputs u_508:8| VF1_B_N3
VF1_B_N6 -.->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard target&#40;bitfield_return_B@ram:122880&#41; / calls bitfield_return_A@ram:118784/g:2/call:118785:0 / witnessed by bitfield_return_A / O2 CALL<br/>ram:0x1d001<br/>inputs 0x1e000:8| VF1_B_N5
VF1_B_N4 -.->|exact identity / source bits &#91;0,7&#41; to destination bits &#91;0,7&#41; / INT_AND / role payload / INT_AND constant-bit mapping / may / guard target&#40;bitfield_return_B@ram:122880&#41; / calls bitfield_return_A@ram:118784/g:2/call:118785:0 / witnessed by bitfield_return_B / O1 INT_AND<br/>ram:0x1e000<br/>writes u_500:8<br/>inputs RCX, 0x7f:8| VF1_B_N0
VF1_B_N2 -.->|unresolved dependency / source bits none to destination bits &#91;0,7&#41; / role payload / Function-entry value has no matched caller binding in the installed graph set / mapping unresolved / unknown / guard target&#40;bitfield_return_B@ram:122880&#41; / calls bitfield_return_A@ram:118784/g:2/call:118785:0| VF1_B_FRONTIER6
VF1_B_N2 -.->|incomplete frontier / no_caller_for_implicit_entry / unknown| VF1_B_STOP0
class VF1_B_N0 entryPoint;
class VF1_B_N2 entryPoint;
class VF1_B_N6 valueFlowOrigin;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_B_FRONTIER6 flowFrontier;
class VF1_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **2**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N1(["bitfield_return_A / V1 call effect<br/>RAX<br/>def O2<br/>selected bits [3,10&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_F_N0(["bitfield_return_A / V3 SSA output<br/>u_510:8<br/>def O3<br/>selected bits [3,10&#41;"])
VF1_F_N1 -->|exact identity / source bits &#91;3,10&#41; to destination bits &#91;3,10&#41; / COPY / role payload / COPY / witnessed by bitfield_return_A / O3 COPY<br/>ram:0x1d002<br/>writes u_510:8<br/>inputs RAX| VF1_F_N0
class VF1_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

