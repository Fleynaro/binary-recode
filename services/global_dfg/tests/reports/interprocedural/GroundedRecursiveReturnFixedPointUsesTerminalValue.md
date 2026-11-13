# Global DFG Integration Report: GroundedRecursiveReturnFixedPointUsesTerminalValue

A self-recursive function returns 0x42 on its base route. Its other route decrements RCX, calls itself, and returns the child's RAX unchanged. The iterative resolver solves the return equation from the grounded base producer and omits the non-returning recursive route from the returned value set.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["grounded_recursive_return<br/>ram:0x2f1000"])
CALL_F1(["grounded_recursive_return_caller<br/>ram:0x2f1100"])
CALL_F0 -->|O5 at ram:0x2f1004 / direct| CALL_F0
CALL_F1 -->|O1 at ram:0x2f1100 / direct| CALL_F0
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
| grounded_recursive_return | none | no | none |
| grounded_recursive_return_caller | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| grounded_recursive_return | ram:0x2f1000 | 4 | 8 | 10 | 1 | 0 | yes |
| grounded_recursive_return_caller | ram:0x2f1100 | 2 | 2 | 2 | 1 | 0 | yes |

## Query observations

- The recursive body has one exact direct self-call, one independent base RETURN, and no local CFG cycle.
- The least fixed point contains only the real RAX producer for 0x42; no value is derived from the recursive edge itself.
- The returned value guard is widened to true because a stopping predicate from a deeper activation is not a caller-local guard.
- The canonical forward slice still shows its bounded cycle frontier; the return summary is query-time and does not rewrite the local DFG.
- The recursive-reference query retains an explicit cycle Unknown but contains the same grounded producer.
- Arithmetic after the recursive call, open targets, unsupported exits, and local loops are outside this proof shape.
- `resolve_call_output` returned `RAX` producer V4 from the literal COPY at ram:0x2f1006, guard `target(grounded_recursive_return@ram:3084288)`, certainty `May`, and no unresolved returned-value remainder.
- The raw recursive-reference result had 3 alternatives and remained incomplete with `call_depth_or_cycle`; it still contained the same V4 producer.

## Function grounded_recursive_return

Entry: ram:0x2f1000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t grounded_recursive_return(uint64_t value) {
    if (value == 0U) {
        return UINT64_C(0x42);
    }
    --value;
    return grounded_recursive_return(value);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f1000 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2f1001 | 0 | CBRANCH | — | 0x2f1006:8, u_20:1 |
| ram:0x2f1002 | 0 | INT_SUB | u_28:8 | RCX, 0x1:8 |
| ram:0x2f1003 | 0 | COPY | RCX | u_28:8 |
| ram:0x2f1004 | 0 | CALL | — | 0x2f1000:8 |
| ram:0x2f1005 | 0 | RETURN | — | 0x0:8 |
| ram:0x2f1006 | 0 | COPY | RAX | 0x42:8 |
| ram:0x2f1007 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x2f1000 … ram:0x2f1001\nops=2"]
F0_B2["B2\nram:0x2f1002 … ram:0x2f1004\nops=3"]
F0_B3["B3\nram:0x2f1005 … ram:0x2f1005\nops=1"]
F0_B4["B4\nram:0x2f1006 … ram:0x2f1007\nops=2"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B4
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 unconditional / in-slot 0| F0_B3
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | taken | RCX == 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | RCX != 0x0:8 | no |
| e4 | B2 | 0 | B3 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V3["V3 SSA output\nRCX"]
F0_V4["V4 SSA output\nRAX"]
F0_V5["V5 local entry\nRCX"]
class F0_V5 entryPoint;
F0_V6["V6 constant\n0x0:8\n0x0"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x2f1006:8\n0x2f1006"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x1:8\n0x1"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x2f1000:8\n0x2f1000"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x42:8\n0x42"]
class F0_V10 constantValue;
F0_O1["O1 INT_EQUAL\nB1"]
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 INT_SUB\nB2"]
F0_O4["O4 COPY\nB2"]
F0_O5["O5 CALL\nB2"]
F0_O6["O6 RETURN\nB3"]
F0_O7["O7 COPY\nB4"]
F0_O8["O8 RETURN\nB4"]
F0_V5 -->|input 0| F0_O1
F0_V6 -->|input 1| F0_O1
F0_V7 -->|input 0| F0_O2
F0_O1 -->|writes u_20:1 / input 1| F0_O2
F0_V5 -->|input 0| F0_O3
F0_V8 -->|input 1| F0_O3
F0_O3 -->|writes u_28:8 / input 0| F0_O4
F0_O4 -->|writes RCX| F0_V3
F0_V9 -->|input 0| F0_O5
F0_V6 -->|input 0| F0_O6
F0_V10 -->|input 0| F0_O7
F0_O7 -->|writes RAX| F0_V4
F0_V6 -->|input 0| F0_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f1000 + 0 | INT_EQUAL | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f1001 + 0 | CBRANCH | V7, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f1002 + 0 | INT_SUB | V5, V8 | V2 | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x2f1003 + 0 | COPY | V2 | V3 | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B2 | ram:0x2f1004 + 0 | CALL | V9 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B3 | ram:0x2f1005 + 0 | RETURN | V6 | — | (true && RCX != 0x0:8) | exact under CFG |
| O7 | B4 | ram:0x2f1006 + 0 | COPY | V10 | V4 | (true && RCX == 0x0:8) | exact under CFG |
| O8 | B4 | ram:0x2f1007 + 0 | RETURN | V6 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_20:1 | O1 | — |  | yes |
| V2 | SSA output | u_28:8 | O3 | — |  | yes |
| V3 | SSA output | RCX | O4 | — |  | yes |
| V4 | SSA output | RAX | O7 | — |  | yes |
| V5 | local entry | RCX | — | — |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
| V7 | constant | 0x2f1006:8 | — | 0x2f1006 |  | yes |
| V8 | constant | 0x1:8 | — | 0x1 |  | yes |
| V9 | constant | 0x2f1000:8 | — | 0x2f1000 |  | yes |
| V10 | constant | 0x42:8 | — | 0x42 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V1 | u_20:1 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_SUB input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 COPY input[0] | V2 | u_28:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| grounded_recursive_return@ram:3084288/g:1/call:3084292:0 | 0 | O5 | V9 | 0x2f1000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function grounded_recursive_return_caller

Entry: ram:0x2f1100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t caller(void) {
    return grounded_recursive_return(unknown_input);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f1100 | 0 | CALL | — | 0x2f1000:8 |
| ram:0x2f1101 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x2f1100 … ram:0x2f1100\nops=1"]
F1_B2["B2\nram:0x2f1101 … ram:0x2f1101\nops=1"]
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
F1_V1["V1 constant\n0x2f1000:8\n0x2f1000"]
class F1_V1 constantValue;
F1_V2["V2 constant\n0x0:8\n0x0"]
class F1_V2 constantValue;
F1_O1["O1 CALL\nB1"]
F1_O2["O2 RETURN\nB2"]
F1_V1 -->|input 0| F1_O1
F1_V2 -->|input 0| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f1100 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f1101 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x2f1000:8 | — | 0x2f1000 |  | yes |
| V2 | constant | 0x0:8 | — | 0x0 |  | yes |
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

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| grounded_recursive_return_caller@ram:3084544/g:2/call:3084544:0 | 0 | O1 | V1 | 0x2f1000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: grounded_recursive_return / V4 SSA output / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(("grounded_recursive_return / V4 SSA output<br/>RAX<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V10(["grounded_recursive_return / V10 constant<br/>0x42:8<br/>0x42"])
class F0_V10 constantValue;
F0_O7["grounded_recursive_return / O7 COPY<br/>ram:0x2f1006<br/>writes RAX<br/>inputs 0x42:8"]
F0_O7 -->|value / def-use / must| F0_V10
F0_V4 -->|value / def-use / must| F0_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **partial**; reason: `call_depth_or_cycle`; traversed states: **1228**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(("grounded_recursive_return / V4 SSA output<br/>RAX<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_or_cycle<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_FORWARD_FRONTIER_0 traversalFrontier;
```
