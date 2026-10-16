# Global DFG Integration Report: UnreachableCalleeExitsDoNotPolluteReturnOrMemory

The callee input contains a disconnected block that writes 0xdead to RAX and a global cell before RETURN. The only reachable exit writes 0x11; neither return nor memory resolution may include the dead producer.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["reachable_exit_caller<br/>ram:0x1b000"])
CALL_F1(["reachable_exit_callee<br/>ram:0x1b100"])
CALL_F0 -->|O1 at ram:0x1b000 / direct| CALL_F1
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
| reachable_exit_caller | none | no | none |
| reachable_exit_callee | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| reachable_exit_caller | ram:0x1b000 | 2 | 5 | 8 | 1 | 1 | yes |
| reachable_exit_callee | ram:0x1b100 | 3 | 7 | 10 | 0 | 2 | yes |

## Query observations

- RAX and the queried global cell resolve to the reachable 0x11 producer only.
- The disconnected 0xdead STORE and RETURN stay visible in the callee's local report but do not cross the call boundary.

## Function reachable_exit_caller

Entry: ram:0x1b000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t reachable_exit_caller(void) {
    uint64_t returned = reachable_exit_callee();
    return global_cell;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1b000 | 0 | CALL | — | 0x1b100:8 |
| ram:0x1b001 | 0 | COPY | u_20:8 | RAX |
| ram:0x1b002 | 0 | LOAD | u_28:4 | 0x1:8, 0x9000:8 |
| ram:0x1b003 | 0 | COPY | RAX | u_28:4 |
| ram:0x1b004 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x1b000 … ram:0x1b000\nops=1"]
F0_B2["B2\nram:0x1b001 … ram:0x1b004\nops=4"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unconditional / in-slot 0| F0_B2
class F0_ENTRY entryPoint;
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
F0_V1["V1 call effect\nRAX"]
F0_V2["V2 SSA output\nu_20:8"]
F0_V4["V4 SSA output\nRAX"]
F0_V5["V5 constant\n0x1b100:8\n0x1b100"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x1:8\n0x1"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x9000:8\n0x9000"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x0:8\n0x0"]
class F0_V8 constantValue;
F0_O1["O1 CALL\nB1"]
F0_O2["O2 COPY\nB2"]
F0_O3["O3 LOAD\nB2"]
class F0_O3 loadStoreOperation;
F0_O4["O4 COPY\nB2"]
F0_O5["O5 RETURN\nB2"]
F0_V5 -->|input 0| F0_O1
F0_V1 -->|input 0| F0_O2
F0_O2 -->|writes u_20:8| F0_V2
F0_V6 -->|input 0| F0_O3
F0_V7 -->|input 1| F0_O3
F0_O3 -->|writes u_28:4 / input 0| F0_O4
F0_O4 -->|writes RAX| F0_V4
F0_V8 -->|input 0| F0_O5
F0_GM_ram_36864_4{{"GLOBAL ram [0x9000, 0x9004&#41;"}}
class F0_GM_ram_36864_4 globalMemory;
F0_GM_ram_36864_4 -->|LOAD reads ram:0x9000 &#40;4 bytes&#41;| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1b000 + 0 | CALL | V5 | — | true | exact under CFG |
| O2 | B2 | ram:0x1b001 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x1b002 + 0 | LOAD | V6, V7 | V3 | true | exact under CFG |
| O4 | B2 | ram:0x1b003 + 0 | COPY | V3 | V4 | true | exact under CFG |
| O5 | B2 | ram:0x1b004 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_20:8 | O2 | — |  | yes |
| V3 | SSA output | u_28:4 | O3 | — |  | yes |
| V4 | SSA output | RAX | O4 | — |  | yes |
| V5 | constant | 0x1b100:8 | — | 0x1b100 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x9000:8 | — | 0x9000 |  | yes |
| V8 | constant | 0x0:8 | — | 0x0 |  | yes |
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

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| reachable_exit_caller@ram:110592/g:2/call:110592:0 | 0 | O1 | V5 | 0x1b100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V7 | V3 | 4 | none observed | yes |

## Function reachable_exit_callee

Entry: ram:0x1b100; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t reachable_exit_callee(void) {
    goto live;
dead:
    global_cell = 0xdead;
    return 0xdead;
live:
    global_cell = 0x11;
    return 0x11;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1b100 | 0 | BRANCH | — | 0x1b110:8 |
| ram:0x1b101 | 0 | COPY | RAX | 0xdead:8 |
| ram:0x1b102 | 0 | STORE | — | 0x1:8, 0x9000:8, 0xdead:4 |
| ram:0x1b103 | 0 | RETURN | — | 0x0:8 |
| ram:0x1b110 | 0 | COPY | RAX | 0x11:8 |
| ram:0x1b111 | 0 | STORE | — | 0x1:8, 0x9000:8, 0x11:4 |
| ram:0x1b112 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x1b100 … ram:0x1b100\nops=1"]
F1_B2["B2\nram:0x1b101 … ram:0x1b103\nops=3"]
F1_B3["B3\nram:0x1b110 … ram:0x1b112\nops=3"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 unconditional / in-slot 0| F1_B3
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V1["V1 SSA output\nRAX"]
F1_V2["V2 SSA output\nRAX"]
F1_V3["V3 constant\n0x1b110:8\n0x1b110"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0xdead:8\n0xdead"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x1:8\n0x1"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x9000:8\n0x9000"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0xdead:4\n0xdead"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x0:8\n0x0"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x11:8\n0x11"]
class F1_V9 constantValue;
F1_V10["V10 constant\n0x11:4\n0x11"]
class F1_V10 constantValue;
F1_O1["O1 BRANCH\nB1"]
F1_O2["O2 COPY\nB2"]
F1_O3["O3 STORE\nB2"]
class F1_O3 loadStoreOperation;
F1_O4["O4 RETURN\nB2"]
F1_O5["O5 COPY\nB3"]
F1_O6["O6 STORE\nB3"]
class F1_O6 loadStoreOperation;
F1_O7["O7 RETURN\nB3"]
F1_V3 -->|input 0| F1_O1
F1_V4 -->|input 0| F1_O2
F1_O2 -->|writes RAX| F1_V1
F1_V5 -->|input 0| F1_O3
F1_V6 -->|input 1| F1_O3
F1_V7 -->|input 2| F1_O3
F1_V8 -->|input 0| F1_O4
F1_V9 -->|input 0| F1_O5
F1_O5 -->|writes RAX| F1_V2
F1_V5 -->|input 0| F1_O6
F1_V6 -->|input 1| F1_O6
F1_V10 -->|input 2| F1_O6
F1_V8 -->|input 0| F1_O7
F1_GM_ram_36864_4{{"GLOBAL ram [0x9000, 0x9004&#41;"}}
class F1_GM_ram_36864_4 globalMemory;
F1_O3 -->|STORE writes ram:0x9000 &#40;4 bytes&#41;| F1_GM_ram_36864_4
F1_O6 -->|STORE writes ram:0x9000 &#40;4 bytes&#41;| F1_GM_ram_36864_4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1b100 + 0 | BRANCH | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x1b101 + 0 | COPY | V4 | V1 | unreachable | exact under CFG |
| O3 | B2 | ram:0x1b102 + 0 | STORE | V5, V6, V7 | — | unreachable | exact under CFG |
| O4 | B2 | ram:0x1b103 + 0 | RETURN | V8 | — | unreachable | exact under CFG |
| O5 | B3 | ram:0x1b110 + 0 | COPY | V9 | V2 | true | exact under CFG |
| O6 | B3 | ram:0x1b111 + 0 | STORE | V5, V6, V10 | — | true | exact under CFG |
| O7 | B3 | ram:0x1b112 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O2 | — |  | yes |
| V2 | SSA output | RAX | O5 | — |  | yes |
| V3 | constant | 0x1b110:8 | — | 0x1b110 |  | yes |
| V4 | constant | 0xdead:8 | — | 0xdead |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x9000:8 | — | 0x9000 |  | yes |
| V7 | constant | 0xdead:4 | — | 0xdead |  | yes |
| V8 | constant | 0x0:8 | — | 0x0 |  | yes |
| V9 | constant | 0x11:8 | — | 0x11 |  | yes |
| V10 | constant | 0x11:4 | — | 0x11 |  | yes |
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
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V6 | V7 | 4 | none observed | no |
| M2 | O6 | STORE | V6 | V10 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: reachable_exit_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V2(["reachable_exit_callee / V2 SSA output<br/>RAX<br/>def O5"])
F1_V9(["reachable_exit_callee / V9 constant<br/>0x11:8<br/>0x11"])
class F1_V9 constantValue;
F1_O5["reachable_exit_callee / O5 COPY<br/>ram:0x1b110<br/>writes RAX<br/>inputs 0x11:8"]
F0_V1(("reachable_exit_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V1 -.->|call effect / return state / may / target&#40;reachable_exit_callee@ram:110848&#41; / call chain reachable_exit_caller@ram:110592/g:2/call:110592:0| F1_V2
F1_O5 -->|value / def-use / must / target&#40;reachable_exit_callee@ram:110848&#41; / call chain reachable_exit_caller@ram:110592/g:2/call:110592:0| F1_V9
F1_V2 -->|value / def-use / must / target&#40;reachable_exit_callee@ram:110848&#41; / call chain reachable_exit_caller@ram:110592/g:2/call:110592:0| F1_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("reachable_exit_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["reachable_exit_caller / V2 SSA output<br/>u_20:8<br/>def O2"])
F0_O2["reachable_exit_caller / O2 COPY<br/>ram:0x1b001<br/>writes u_20:8<br/>inputs RAX"]
F0_V1 -->|value / def-use / must| F0_O2
F0_O2 -->|value / def-use / must| F0_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: reachable_exit_caller / V3 SSA output / u_28:4

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **6**; nodes: **6**; edges: **5**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("reachable_exit_caller / V3 SSA output<br/>u_28:4<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V5(["reachable_exit_caller / V5 constant<br/>0x1b100:8<br/>0x1b100"])
class F0_V5 constantValue;
F0_V6(["reachable_exit_caller / V6 constant<br/>0x1:8<br/>0x1"])
class F0_V6 constantValue;
F0_V7(["reachable_exit_caller / V7 constant<br/>0x9000:8<br/>0x9000"])
class F0_V7 constantValue;
F0_O1["reachable_exit_caller / O1 CALL<br/>ram:0x1b000<br/>inputs 0x1b100:8"]
F0_O3["reachable_exit_caller / O3 LOAD<br/>ram:0x1b002<br/>writes u_28:4<br/>inputs 0x1:8, 0x9000:8"]
class F0_O3 loadStoreOperation;
F0_O1 -->|value / def-use / must| F0_V5
F0_O3 -->|value / def-use / must| F0_V6
F0_O3 -->|address / must| F0_V7
F0_O3 -.->|memory contents / may| F0_O1
F0_V3 -->|value / def-use / must| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>node: reachable_exit_caller / V5 constant<br/>0x1b100:8<br/>0x1b100<br/>guard: unknown<br/>certainty: unknown"}}
F0_V5 -.->|incomplete frontier| F0_V3_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("reachable_exit_caller / V3 SSA output<br/>u_28:4<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V4(["reachable_exit_caller / V4 SSA output<br/>RAX<br/>def O4"])
F0_O4["reachable_exit_caller / O4 COPY<br/>ram:0x1b003<br/>writes RAX<br/>inputs u_28:4"]
F0_V3 -->|value / def-use / must| F0_O4
F0_O4 -->|value / def-use / must| F0_V4
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

