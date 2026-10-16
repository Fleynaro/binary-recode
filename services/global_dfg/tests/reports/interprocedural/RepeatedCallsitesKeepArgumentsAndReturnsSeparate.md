# Global DFG Integration Report: RepeatedCallsitesKeepArgumentsAndReturnsSeparate

Two direct callsites invoke one helper with distinct RCX constants, save the returned values independently, and add them. Query and traversal results must retain the selected callsite rather than cross-wire contexts.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["repeated_callsite_caller<br/>ram:0x1a000"])
CALL_F1(["repeated_callsite_helper<br/>ram:0x1a100"])
CALL_F0 -->|O2 at ram:0x1a001 / direct| CALL_F1
CALL_F0 -->|O5 at ram:0x1a004 / direct| CALL_F1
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
| repeated_callsite_caller | none | no | none |
| repeated_callsite_helper | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| repeated_callsite_caller | ram:0x1a000 | 3 | 9 | 12 | 2 | 0 | yes |
| repeated_callsite_helper | ram:0x1a100 | 1 | 3 | 5 | 0 | 0 | yes |

## Query observations

- The two call-input queries return only their own constants: 0x111 and 0x222.
- Both call-output queries reach the same helper body while retaining separate caller callsite identities.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| first helper call | repeated_callsite_helper | `RCX` | No direct callee LOAD supplied | repeated_callsite_caller SSA output V3 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| second helper call | repeated_callsite_helper | `RCX` | No direct callee LOAD supplied | repeated_callsite_caller SSA output V5 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function repeated_callsite_caller

Entry: ram:0x1a000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t repeated_callsite_caller(void) {
    uint64_t first = repeated_callsite_helper(0x111);
    uint64_t second = repeated_callsite_helper(0x222);
    return first + second;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1a000 | 0 | COPY | RCX | 0x111:8 |
| ram:0x1a001 | 0 | CALL | — | 0x1a100:8 |
| ram:0x1a002 | 0 | COPY | u_20:8 | register:0x0:8 |
| ram:0x1a003 | 0 | COPY | RCX | 0x222:8 |
| ram:0x1a004 | 0 | CALL | — | 0x1a100:8 |
| ram:0x1a005 | 0 | COPY | u_28:8 | register:0x0:8 |
| ram:0x1a006 | 0 | INT_ADD | u_30:8 | u_20:8, u_28:8 |
| ram:0x1a007 | 0 | COPY | register:0x0:8 | u_30:8 |
| ram:0x1a008 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x1a000 … ram:0x1a001\nops=2"]
F0_B2["B2\nram:0x1a002 … ram:0x1a004\nops=3"]
F0_B3["B3\nram:0x1a005 … ram:0x1a008\nops=4"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unconditional / in-slot 0| F0_B2
F0_B2 -->|e3 unconditional / in-slot 0| F0_B3
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
| e3 | B2 | 0 | B3 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nregister:0x0:8"]
F0_V2["V2 call effect\nregister:0x0:8"]
F0_V3["V3 SSA output\nRCX"]
F0_V5["V5 SSA output\nRCX"]
F0_V8["V8 SSA output\nregister:0x0:8"]
F0_V9["V9 constant\n0x111:8\n0x111"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x1a100:8\n0x1a100"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x222:8\n0x222"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x0:8\n0x0"]
class F0_V12 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 CALL\nB1"]
F0_O3["O3 COPY\nB2"]
F0_O4["O4 COPY\nB2"]
F0_O5["O5 CALL\nB2"]
F0_O6["O6 COPY\nB3"]
F0_O7["O7 INT_ADD\nB3"]
F0_O8["O8 COPY\nB3"]
F0_O9["O9 RETURN\nB3"]
F0_V9 -->|input 0| F0_O1
F0_O1 -->|writes RCX| F0_V3
F0_V10 -->|input 0| F0_O2
F0_V1 -->|input 0| F0_O3
F0_V11 -->|input 0| F0_O4
F0_O4 -->|writes RCX| F0_V5
F0_V10 -->|input 0| F0_O5
F0_V2 -->|input 0| F0_O6
F0_O3 -->|writes u_20:8 / input 0| F0_O7
F0_O6 -->|writes u_28:8 / input 1| F0_O7
F0_O7 -->|writes u_30:8 / input 0| F0_O8
F0_O8 -->|writes register:0x0:8| F0_V8
F0_V12 -->|input 0| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1a000 + 0 | COPY | V9 | V3 | true | exact under CFG |
| O2 | B1 | ram:0x1a001 + 0 | CALL | V10 | — | true | exact under CFG |
| O3 | B2 | ram:0x1a002 + 0 | COPY | V1 | V4 | true | exact under CFG |
| O4 | B2 | ram:0x1a003 + 0 | COPY | V11 | V5 | true | exact under CFG |
| O5 | B2 | ram:0x1a004 + 0 | CALL | V10 | — | true | exact under CFG |
| O6 | B3 | ram:0x1a005 + 0 | COPY | V2 | V6 | true | exact under CFG |
| O7 | B3 | ram:0x1a006 + 0 | INT_ADD | V4, V6 | V7 | true | exact under CFG |
| O8 | B3 | ram:0x1a007 + 0 | COPY | V7 | V8 | true | exact under CFG |
| O9 | B3 | ram:0x1a008 + 0 | RETURN | V12 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | register:0x0:8 | O2 | — |  | yes |
| V2 | call effect | register:0x0:8 | O5 | — |  | yes |
| V3 | SSA output | RCX | O1 | — |  | yes |
| V4 | SSA output | u_20:8 | O3 | — |  | yes |
| V5 | SSA output | RCX | O4 | — |  | yes |
| V6 | SSA output | u_28:8 | O6 | — |  | yes |
| V7 | SSA output | u_30:8 | O7 | — |  | yes |
| V8 | SSA output | register:0x0:8 | O8 | — |  | yes |
| V9 | constant | 0x111:8 | — | 0x111 |  | yes |
| V10 | constant | 0x1a100:8 | — | 0x1a100 |  | yes |
| V11 | constant | 0x222:8 | — | 0x222 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| unnamed register slice (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| repeated_callsite_caller@ram:106496/g:2/call:106497:0 | 0 | O2 | V10 | 0x1a100 | virtual target/effect relation resolved at query time |
| repeated_callsite_caller@ram:106496/g:2/call:106500:0 | 0 | O5 | V10 | 0x1a100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function repeated_callsite_helper

Entry: ram:0x1a100; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t repeated_callsite_helper(uint64_t value) {
    return value + 1;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1a100 | 0 | INT_ADD | u_40:8 | RCX, 0x1:8 |
| ram:0x1a101 | 0 | COPY | RAX | u_40:8 |
| ram:0x1a102 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x1a100 … ram:0x1a102\nops=3"]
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
F1_V2["V2 SSA output\nRAX"]
F1_V3["V3 local entry\nRCX"]
class F1_V3 entryPoint;
F1_V4["V4 constant\n0x1:8\n0x1"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x0:8\n0x0"]
class F1_V5 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 COPY\nB1"]
F1_O3["O3 RETURN\nB1"]
F1_V3 -->|input 0| F1_O1
F1_V4 -->|input 1| F1_O1
F1_O1 -->|writes u_40:8 / input 0| F1_O2
F1_O2 -->|writes RAX| F1_V2
F1_V5 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1a100 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x1a101 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x1a102 + 0 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_40:8 | O1 | — |  | yes |
| V2 | SSA output | RAX | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 COPY input[0] | V1 | u_40:8 |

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


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: repeated_callsite_caller / V4 SSA output / u_20:8

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **13**; nodes: **12**; edges: **11**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["repeated_callsite_caller / V1 call effect<br/>register:0x0:8<br/>def O2"])
F0_V3(["repeated_callsite_caller / V3 SSA output<br/>RCX<br/>def O1"])
F0_V4(("repeated_callsite_caller / V4 SSA output<br/>u_20:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V9(["repeated_callsite_caller / V9 constant<br/>0x111:8<br/>0x111"])
class F0_V9 constantValue;
F0_O1["repeated_callsite_caller / O1 COPY<br/>ram:0x1a000<br/>writes RCX<br/>inputs 0x111:8"]
F0_O3["repeated_callsite_caller / O3 COPY<br/>ram:0x1a002<br/>writes u_20:8<br/>inputs register:0x0:8"]
F1_V1(["repeated_callsite_helper / V1 SSA output<br/>u_40:8<br/>def O1"])
F1_V2(["repeated_callsite_helper / V2 SSA output<br/>RAX<br/>def O2"])
F1_V3(["repeated_callsite_helper / V3 local entry<br/>RCX"])
class F1_V3 entryPoint;
F1_V4(["repeated_callsite_helper / V4 constant<br/>0x1:8<br/>0x1"])
class F1_V4 constantValue;
F1_O1["repeated_callsite_helper / O1 INT_ADD<br/>ram:0x1a100<br/>writes u_40:8<br/>inputs RCX, 0x1:8"]
F1_O2["repeated_callsite_helper / O2 COPY<br/>ram:0x1a101<br/>writes RAX<br/>inputs u_40:8"]
F0_O3 -->|value / def-use / must| F0_V1
F1_V3 -.->|call input / may / target&#40;repeated_callsite_helper@ram:106752&#41;| F0_V3
F0_O1 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41;| F0_V9
F0_V3 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41;| F0_O1
F0_V4 -->|value / def-use / must| F0_O3
F1_O2 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106497:0| F1_V1
F0_V1 -.->|call effect / return state / may / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106497:0| F1_V2
F1_O1 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106497:0| F1_V3
F1_O1 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106497:0| F1_V4
F1_V1 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106497:0| F1_O1
F1_V2 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106497:0| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(("repeated_callsite_caller / V4 SSA output<br/>u_20:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V7(["repeated_callsite_caller / V7 SSA output<br/>u_30:8<br/>def O7"])
F0_V8(["repeated_callsite_caller / V8 SSA output<br/>register:0x0:8<br/>def O8"])
F0_O7["repeated_callsite_caller / O7 INT_ADD<br/>ram:0x1a006<br/>writes u_30:8<br/>inputs u_20:8, u_28:8"]
F0_O8["repeated_callsite_caller / O8 COPY<br/>ram:0x1a007<br/>writes register:0x0:8<br/>inputs u_30:8"]
F0_V4 -->|value / def-use / must| F0_O7
F0_V7 -->|value / def-use / must| F0_O8
F0_O7 -->|value / def-use / must| F0_V7
F0_O8 -->|value / def-use / must| F0_V8
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: repeated_callsite_caller / V6 SSA output / u_28:8

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **13**; nodes: **12**; edges: **11**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["repeated_callsite_caller / V2 call effect<br/>register:0x0:8<br/>def O5"])
F0_V5(["repeated_callsite_caller / V5 SSA output<br/>RCX<br/>def O4"])
F0_V6(("repeated_callsite_caller / V6 SSA output<br/>u_28:8<br/>def O6<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_V11(["repeated_callsite_caller / V11 constant<br/>0x222:8<br/>0x222"])
class F0_V11 constantValue;
F0_O4["repeated_callsite_caller / O4 COPY<br/>ram:0x1a003<br/>writes RCX<br/>inputs 0x222:8"]
F0_O6["repeated_callsite_caller / O6 COPY<br/>ram:0x1a005<br/>writes u_28:8<br/>inputs register:0x0:8"]
F1_V1(["repeated_callsite_helper / V1 SSA output<br/>u_40:8<br/>def O1"])
F1_V2(["repeated_callsite_helper / V2 SSA output<br/>RAX<br/>def O2"])
F1_V3(["repeated_callsite_helper / V3 local entry<br/>RCX"])
class F1_V3 entryPoint;
F1_V4(["repeated_callsite_helper / V4 constant<br/>0x1:8<br/>0x1"])
class F1_V4 constantValue;
F1_O1["repeated_callsite_helper / O1 INT_ADD<br/>ram:0x1a100<br/>writes u_40:8<br/>inputs RCX, 0x1:8"]
F1_O2["repeated_callsite_helper / O2 COPY<br/>ram:0x1a101<br/>writes RAX<br/>inputs u_40:8"]
F0_O6 -->|value / def-use / must| F0_V2
F1_V3 -.->|call input / may / target&#40;repeated_callsite_helper@ram:106752&#41;| F0_V5
F0_O4 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41;| F0_V11
F0_V5 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41;| F0_O4
F0_V6 -->|value / def-use / must| F0_O6
F1_O2 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106500:0| F1_V1
F0_V2 -.->|call effect / return state / may / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106500:0| F1_V2
F1_O1 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106500:0| F1_V3
F1_O1 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106500:0| F1_V4
F1_V1 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106500:0| F1_O1
F1_V2 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106500:0| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V6(("repeated_callsite_caller / V6 SSA output<br/>u_28:8<br/>def O6<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_V7(["repeated_callsite_caller / V7 SSA output<br/>u_30:8<br/>def O7"])
F0_V8(["repeated_callsite_caller / V8 SSA output<br/>register:0x0:8<br/>def O8"])
F0_O7["repeated_callsite_caller / O7 INT_ADD<br/>ram:0x1a006<br/>writes u_30:8<br/>inputs u_20:8, u_28:8"]
F0_O8["repeated_callsite_caller / O8 COPY<br/>ram:0x1a007<br/>writes register:0x0:8<br/>inputs u_30:8"]
F0_V6 -->|value / def-use / must| F0_O7
F0_V7 -->|value / def-use / must| F0_O8
F0_O7 -->|value / def-use / must| F0_V7
F0_O8 -->|value / def-use / must| F0_V8
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 3: repeated_callsite_caller / V7 SSA output / u_30:8

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **28**; nodes: **20**; edges: **25**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["repeated_callsite_caller / V1 call effect<br/>register:0x0:8<br/>def O2"])
F0_V2(["repeated_callsite_caller / V2 call effect<br/>register:0x0:8<br/>def O5"])
F0_V3(["repeated_callsite_caller / V3 SSA output<br/>RCX<br/>def O1"])
F0_V4(["repeated_callsite_caller / V4 SSA output<br/>u_20:8<br/>def O3"])
F0_V5(["repeated_callsite_caller / V5 SSA output<br/>RCX<br/>def O4"])
F0_V6(["repeated_callsite_caller / V6 SSA output<br/>u_28:8<br/>def O6"])
F0_V7(("repeated_callsite_caller / V7 SSA output<br/>u_30:8<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F0_V7 traversalOrigin;
F0_V9(["repeated_callsite_caller / V9 constant<br/>0x111:8<br/>0x111"])
class F0_V9 constantValue;
F0_V11(["repeated_callsite_caller / V11 constant<br/>0x222:8<br/>0x222"])
class F0_V11 constantValue;
F0_O1["repeated_callsite_caller / O1 COPY<br/>ram:0x1a000<br/>writes RCX<br/>inputs 0x111:8"]
F0_O3["repeated_callsite_caller / O3 COPY<br/>ram:0x1a002<br/>writes u_20:8<br/>inputs register:0x0:8"]
F0_O4["repeated_callsite_caller / O4 COPY<br/>ram:0x1a003<br/>writes RCX<br/>inputs 0x222:8"]
F0_O6["repeated_callsite_caller / O6 COPY<br/>ram:0x1a005<br/>writes u_28:8<br/>inputs register:0x0:8"]
F0_O7["repeated_callsite_caller / O7 INT_ADD<br/>ram:0x1a006<br/>writes u_30:8<br/>inputs u_20:8, u_28:8"]
F1_V1(["repeated_callsite_helper / V1 SSA output<br/>u_40:8<br/>def O1"])
F1_V2(["repeated_callsite_helper / V2 SSA output<br/>RAX<br/>def O2"])
F1_V3(["repeated_callsite_helper / V3 local entry<br/>RCX"])
class F1_V3 entryPoint;
F1_V4(["repeated_callsite_helper / V4 constant<br/>0x1:8<br/>0x1"])
class F1_V4 constantValue;
F1_O1["repeated_callsite_helper / O1 INT_ADD<br/>ram:0x1a100<br/>writes u_40:8<br/>inputs RCX, 0x1:8"]
F1_O2["repeated_callsite_helper / O2 COPY<br/>ram:0x1a101<br/>writes RAX<br/>inputs u_40:8"]
F0_O3 -->|value / def-use / must| F0_V1
F0_O6 -->|value / def-use / must| F0_V2
F1_V3 -.->|call input / may / target&#40;repeated_callsite_helper@ram:106752&#41;| F0_V3
F0_O7 -->|value / def-use / must| F0_V4
F1_V3 -.->|call input / may / target&#40;repeated_callsite_helper@ram:106752&#41;| F0_V5
F0_O7 -->|value / def-use / must| F0_V6
F0_O1 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41;| F0_V9
F0_O4 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41;| F0_V11
F0_V3 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41;| F0_O1
F0_V4 -->|value / def-use / must| F0_O3
F0_V5 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41;| F0_O4
F0_V6 -->|value / def-use / must| F0_O6
F0_V7 -->|value / def-use / must| F0_O7
F1_O2 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106497:0| F1_V1
F1_O2 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106500:0| F1_V1
F0_V1 -.->|call effect / return state / may / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106497:0| F1_V2
F0_V2 -.->|call effect / return state / may / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106500:0| F1_V2
F1_O1 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106497:0| F1_V3
F1_O1 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106500:0| F1_V3
F1_O1 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106497:0| F1_V4
F1_O1 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106500:0| F1_V4
F1_V1 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106497:0| F1_O1
F1_V1 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106500:0| F1_O1
F1_V2 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106497:0| F1_O2
F1_V2 -->|value / def-use / must / target&#40;repeated_callsite_helper@ram:106752&#41; / call chain repeated_callsite_caller@ram:106496/g:2/call:106500:0| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V7(("repeated_callsite_caller / V7 SSA output<br/>u_30:8<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F0_V7 traversalOrigin;
F0_V8(["repeated_callsite_caller / V8 SSA output<br/>register:0x0:8<br/>def O8"])
F0_O8["repeated_callsite_caller / O8 COPY<br/>ram:0x1a007<br/>writes register:0x0:8<br/>inputs u_30:8"]
F0_V7 -->|value / def-use / must| F0_O8
F0_O8 -->|value / def-use / must| F0_V8
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

