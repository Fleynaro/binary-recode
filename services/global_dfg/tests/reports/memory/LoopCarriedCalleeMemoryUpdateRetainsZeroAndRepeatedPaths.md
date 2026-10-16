# Global DFG Integration Report: LoopCarriedCalleeMemoryUpdateRetainsZeroAndRepeatedPaths

The driver initializes a memory counter to zero, conditionally calls an increment helper in a loop, and reloads it after the exit. The graph must preserve the zero-iteration path and a bounded repeated-update frontier instead of claiming one exact counter value.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["loop_memory_driver<br/>ram:0x21000"])
CALL_F1(["loop_memory_increment<br/>ram:0x21100"])
CALL_F0 -->|O5 at ram:0x21004 / direct| CALL_F1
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
| loop_memory_driver | none | no | none |
| loop_memory_increment | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| loop_memory_driver | ram:0x21000 | 5 | 9 | 12 | 1 | 2 | yes |
| loop_memory_increment | ram:0x21100 | 1 | 4 | 6 | 0 | 2 | yes |

## Query observations

- The queried result stays within 128 visited states.
- The zero-iteration initializer remains one feasible source.
- A repeated callee STORE remains an alternative or a documented Unknown frontier; it is never collapsed to one increment.

## Function loop_memory_driver

Entry: ram:0x21000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t loop_memory_driver(bool run) {
    uint32_t counter = 0;
    while (run) loop_memory_increment(&counter);
    return counter;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x21000 | 0 | STORE | — | 0x1:8, 0x12000:8, 0x0:4 |
| ram:0x21001 | 0 | CBRANCH | — | 0x21003:8, loop_condition |
| ram:0x21002 | 0 | BRANCH | — | 0x21006:8 |
| ram:0x21003 | 0 | COPY | RCX_counter_address | 0x12000:8 |
| ram:0x21004 | 0 | CALL | — | 0x21100:8 |
| ram:0x21005 | 0 | CBRANCH | — | 0x21003:8, loop_condition |
| ram:0x21006 | 0 | LOAD | u_40:4 | 0x1:8, 0x12000:8 |
| ram:0x21007 | 0 | COPY | register:0x0:8 | u_40:4 |
| ram:0x21008 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x21000 … ram:0x21001\nops=2"]
F0_B2["B2\nram:0x21002 … ram:0x21002\nops=1"]
F0_B3["B3\nram:0x21003 … ram:0x21004\nops=2\nloop header"]
F0_B4["B4\nram:0x21005 … ram:0x21005\nops=1"]
F0_B5["B5\nram:0x21006 … ram:0x21008\nops=3"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 unconditional / in-slot 0| F0_B5
F0_B3 -->|e5 unconditional / in-slot 0| F0_B4
F0_B4 -->|e6 taken / in-slot 1| F0_B3
F0_B4 -->|e7 fallthrough / in-slot 1| F0_B5
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | loop_condition != 0 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | loop_condition == 0 | no |
| e4 | B2 | 0 | B5 | 0 | unconditional | true | no |
| e5 | B3 | 0 | B4 | 0 | unconditional | true | no |
| e6 | B4 | 0 | B3 | 1 | taken | value:v1 != 0 | yes |
| e7 | B4 | 1 | B5 | 1 | fallthrough | value:v1 == 0 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nloop_condition"]
F0_V2["V2 SSA output\nRCX_counter_address"]
F0_V4["V4 SSA output\nregister:0x0:8"]
F0_V5["V5 constant\n0x1:8\n0x1"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x12000:8\n0x12000"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x0:4\n0x0"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x21003:8\n0x21003"]
class F0_V8 constantValue;
F0_V9["V9 local entry\nloop_condition"]
class F0_V9 entryPoint;
F0_V10["V10 constant\n0x21006:8\n0x21006"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x21100:8\n0x21100"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x0:8\n0x0"]
class F0_V12 constantValue;
F0_O1["O1 STORE\nB1"]
class F0_O1 loadStoreOperation;
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 BRANCH\nB2"]
F0_O4["O4 COPY\nB3"]
F0_O5["O5 CALL\nB3"]
F0_O6["O6 CBRANCH\nB4"]
F0_O7["O7 LOAD\nB5"]
class F0_O7 loadStoreOperation;
F0_O8["O8 COPY\nB5"]
F0_O9["O9 RETURN\nB5"]
F0_V5 -->|input 0| F0_O1
F0_V6 -->|input 1| F0_O1
F0_V7 -->|input 2| F0_O1
F0_V8 -->|input 0| F0_O2
F0_V9 -->|input 1| F0_O2
F0_V10 -->|input 0| F0_O3
F0_V6 -->|input 0| F0_O4
F0_O4 -->|writes RCX_counter_address| F0_V2
F0_V11 -->|input 0| F0_O5
F0_V8 -->|input 0| F0_O6
F0_V1 -->|input 1| F0_O6
F0_V5 -->|input 0| F0_O7
F0_V6 -->|input 1| F0_O7
F0_O7 -->|writes u_40:4 / input 0| F0_O8
F0_O8 -->|writes register:0x0:8| F0_V4
F0_V12 -->|input 0| F0_O9
F0_GM_ram_73728_4{{"GLOBAL ram [0x12000, 0x12004&#41;"}}
class F0_GM_ram_73728_4 globalMemory;
F0_O1 -->|STORE writes ram:0x12000 &#40;4 bytes&#41;| F0_GM_ram_73728_4
F0_GM_ram_73728_4 -->|LOAD reads ram:0x12000 &#40;4 bytes&#41;| F0_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x21000 + 0 | STORE | V5, V6, V7 | — | true | exact under CFG |
| O2 | B1 | ram:0x21001 + 0 | CBRANCH | V8, V9 | — | true | exact under CFG |
| O3 | B2 | ram:0x21002 + 0 | BRANCH | V10 | — | (true && loop_condition == 0) | exact under CFG |
| O4 | B3 | ram:0x21003 + 0 | COPY | V6 | V2 | unknown(widened:(true && loop_condition != 0)) | incomplete |
| O5 | B3 | ram:0x21004 + 0 | CALL | V11 | — | unknown(widened:(true && loop_condition != 0)) | incomplete |
| O6 | B4 | ram:0x21005 + 0 | CBRANCH | V8, V1 | — | unknown(cfg_path) | incomplete |
| O7 | B5 | ram:0x21006 + 0 | LOAD | V5, V6 | V3 | unknown(widened:(true && loop_condition == 0)) | incomplete |
| O8 | B5 | ram:0x21007 + 0 | COPY | V3 | V4 | unknown(widened:(true && loop_condition == 0)) | incomplete |
| O9 | B5 | ram:0x21008 + 0 | RETURN | V12 | — | unknown(widened:(true && loop_condition == 0)) | incomplete |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | loop_condition | O5 | — |  | yes |
| V2 | SSA output | RCX_counter_address | O4 | — |  | yes |
| V3 | SSA output | u_40:4 | O7 | — |  | yes |
| V4 | SSA output | register:0x0:8 | O8 | — |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
| V6 | constant | 0x12000:8 | — | 0x12000 |  | yes |
| V7 | constant | 0x0:4 | — | 0x0 |  | yes |
| V8 | constant | 0x21003:8 | — | 0x21003 |  | yes |
| V9 | local entry | loop_condition | — | — |  | yes |
| V10 | constant | 0x21006:8 | — | 0x21006 |  | yes |
| V11 | constant | 0x21100:8 | — | 0x21100 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| loop_condition (register offset 0x90, 1 byte) | O2 CBRANCH input[1] | V9 | loop_condition (register offset 0x90, 1 byte) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| unnamed register slice (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX_counter_address (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| loop_condition (register offset 0x90, 1 byte) | must read | Single byte-level fact |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| loop_memory_driver@ram:135168/g:2/call:135172:0 | 0 | O5 | V11 | 0x21100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | STORE | V6 | V7 | 4 | none observed | no |
| M2 | O7 | LOAD | V6 | V3 | 4 | M1 | yes |

## Function loop_memory_increment

Entry: ram:0x21100; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void loop_memory_increment(uint32_t *counter) { *counter += 1; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x21100 | 0 | LOAD | u_30:4 | 0x1:8, RCX_counter_address |
| ram:0x21101 | 0 | INT_ADD | u_38:4 | u_30:4, 0x1:4 |
| ram:0x21102 | 0 | STORE | — | 0x1:8, RCX_counter_address, u_38:4 |
| ram:0x21103 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x21100 … ram:0x21103\nops=4"]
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
F1_V3["V3 constant\n0x1:8\n0x1"]
class F1_V3 constantValue;
F1_V4["V4 local entry\nRCX_counter_address"]
class F1_V4 entryPoint;
F1_V5["V5 constant\n0x1:4\n0x1"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_O1["O1 LOAD\nB1"]
class F1_O1 loadStoreOperation;
F1_O2["O2 INT_ADD\nB1"]
F1_O3["O3 STORE\nB1"]
class F1_O3 loadStoreOperation;
F1_O4["O4 RETURN\nB1"]
F1_V3 -->|input 0| F1_O1
F1_V4 -->|input 1| F1_O1
F1_O1 -->|writes u_30:4 / input 0| F1_O2
F1_V5 -->|input 1| F1_O2
F1_V3 -->|input 0| F1_O3
F1_V4 -->|input 1| F1_O3
F1_O2 -->|writes u_38:4 / input 2| F1_O3
F1_V6 -->|input 0| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x21100 + 0 | LOAD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x21101 + 0 | INT_ADD | V1, V5 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x21102 + 0 | STORE | V3, V4, V2 | — | true | exact under CFG |
| O4 | B1 | ram:0x21103 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_30:4 | O1 | — |  | yes |
| V2 | SSA output | u_38:4 | O2 | — |  | yes |
| V3 | constant | 0x1:8 | — | 0x1 |  | yes |
| V4 | local entry | RCX_counter_address | — | — |  | yes |
| V5 | constant | 0x1:4 | — | 0x1 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_counter_address (register offset 0x8, 8 bytes) | O1 LOAD input[1] | V4 | RCX_counter_address (register offset 0x8, 8 bytes) |
| RCX_counter_address (register offset 0x8, 8 bytes) | O2 INT_ADD input[0] | V1 | u_30:4 |
| RCX_counter_address (register offset 0x8, 8 bytes) | O3 STORE input[1] | V4 | RCX_counter_address (register offset 0x8, 8 bytes) |
| RCX_counter_address (register offset 0x8, 8 bytes) | O3 STORE input[2] | V2 | u_38:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX_counter_address (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | LOAD | V4 | V1 | 4 | none observed | no |
| M2 | O3 | STORE | V4 | V2 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: loop_memory_driver / V3 SSA output / u_40:4

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **8**; nodes: **8**; edges: **9**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("loop_memory_driver / V3 SSA output<br/>u_40:4<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V5(["loop_memory_driver / V5 constant<br/>0x1:8<br/>0x1"])
class F0_V5 constantValue;
F0_V6(["loop_memory_driver / V6 constant<br/>0x12000:8<br/>0x12000"])
class F0_V6 constantValue;
F0_V7(["loop_memory_driver / V7 constant<br/>0x0:4<br/>0x0"])
class F0_V7 constantValue;
F0_V11(["loop_memory_driver / V11 constant<br/>0x21100:8<br/>0x21100"])
class F0_V11 constantValue;
F0_O1["loop_memory_driver / O1 STORE<br/>ram:0x21000<br/>inputs 0x1:8, 0x12000:8, 0x0:4"]
class F0_O1 loadStoreOperation;
F0_O5["loop_memory_driver / O5 CALL<br/>ram:0x21004<br/>inputs 0x21100:8"]
F0_O7["loop_memory_driver / O7 LOAD<br/>ram:0x21006<br/>writes u_40:4<br/>inputs 0x1:8, 0x12000:8"]
class F0_O7 loadStoreOperation;
F0_O1 -->|value / def-use / must| F0_V5
F0_O7 -->|value / def-use / must| F0_V5
F0_O1 -->|address / must| F0_V6
F0_O7 -->|address / must| F0_V6
F0_O1 -->|value / def-use / must| F0_V7
F0_O5 -->|value / def-use / must| F0_V11
F0_O7 -.->|memory contents / may| F0_O1
F0_O7 -.->|memory contents / may| F0_O5
F0_V3 -->|value / def-use / must| F0_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>node: loop_memory_driver / V11 constant<br/>0x21100:8<br/>0x21100<br/>guard: unknown<br/>certainty: unknown"}}
F0_V11 -.->|incomplete frontier| F0_V3_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(("loop_memory_driver / V3 SSA output<br/>u_40:4<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V4(["loop_memory_driver / V4 SSA output<br/>register:0x0:8<br/>def O8"])
F0_O8["loop_memory_driver / O8 COPY<br/>ram:0x21007<br/>writes register:0x0:8<br/>inputs u_40:4"]
F0_V3 -->|value / def-use / must| F0_O8
F0_O8 -->|value / def-use / must| F0_V4
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

