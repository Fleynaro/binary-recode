# Global DFG Integration Report: RecursiveMemoryWriteRetainsGroundedBaseAndConservativeCycle

The caller seeds one shared RAM slot with 0x77, then calls a function that returns unchanged when RCX is zero. On the other branch the function recursively calls itself with unchanged RCX, writes 0x99 after that call, and returns. The bounded SCC equation starts from the independent entry-memory base, derives the constant overwrite to a fixed point, and keeps an explicit Unknown frontier for the unbounded recursive activation.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["recursive_memory_update<br/>ram:0x13800"])
CALL_F1(["recursive_memory_caller<br/>ram:0x13900"])
CALL_F0 -->|O3 at ram:0x13802 / direct| CALL_F0
CALL_F1 -->|O2 at ram:0x13901 / direct| CALL_F0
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
| recursive_memory_update | none | no | none |
| recursive_memory_caller | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| recursive_memory_update | ram:0x13800 | 4 | 6 | 8 | 1 | 1 | yes |
| recursive_memory_caller | ram:0x13900 | 2 | 4 | 6 | 1 | 2 | yes |

## Query observations

- The recursive function has a real RCX == 0 exit and a self-call path with no ranking/decrement evidence.
- The independent base grounds the memory equation with the caller's 0x77 bytes.
- The exact post-call four-byte STORE maps every grounded recursive child state to 0x99; the fixed point stabilizes in two iterations.
- The cycle frontier remains Unknown, so the concrete values are not claimed to exhaust every recursive execution.
- resolve_call_output returns constant 0x77 / (target(recursive_memory_update@ram:79872) && register:8:8 == const:0:8); constant 0x99 / (target(recursive_memory_update@ram:79872) && register:8:8 != const:0:8); Unknown / (target(recursive_memory_update@ram:79872) && register:8:8 != const:0:8); its completeness is partial (`recursive_memory_cycle_frontier`), so the concrete alternatives are not claimed exhaustive.
- The shared-memory backward traversal reaches both the caller seed and recursive writer; the forward traversal reaches the caller's post-call LOAD.

## Function recursive_memory_update

Entry: ram:0x13800; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void recursive_memory_update(void) {
    extern uint32_t shared_slot;
    if (RCX == 0U) {
        return;
    }
    // This recursion deliberately has no decrement, so the analyzer cannot prove that every call returns.
    recursive_memory_update();
    shared_slot = 0x99U;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13800 | 0 | INT_EQUAL | zero comparison | RCX, 0x0:8 |
| ram:0x13801 | 0 | CBRANCH | — | 0x13805:8, zero comparison |
| ram:0x13802 | 0 | CALL | — | 0x13800:8 |
| ram:0x13803 | 0 | STORE | — | 0x1:8, 0x7800:8, 0x99:4 |
| ram:0x13804 | 0 | RETURN | — | 0x0:8 |
| ram:0x13805 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x13800 … ram:0x13801\nops=2"]
F0_B2["B2\nram:0x13802 … ram:0x13802\nops=1"]
F0_B3["B3\nram:0x13803 … ram:0x13804\nops=2"]
F0_B4["B4\nram:0x13805 … ram:0x13805\nops=1"]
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
F0_V2["V2 local entry\nRCX"]
class F0_V2 entryPoint;
F0_V3["V3 constant\n0x0:8\n0x0"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x13805:8\n0x13805"]
class F0_V4 constantValue;
F0_V5["V5 constant\n0x13800:8\n0x13800"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x1:8\n0x1"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x7800:8\n0x7800"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x99:4\n0x99"]
class F0_V8 constantValue;
F0_O1["O1 INT_EQUAL\nB1"]
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 CALL\nB2"]
F0_O4["O4 STORE\nB3"]
class F0_O4 loadStoreOperation;
F0_O5["O5 RETURN\nB3"]
F0_O6["O6 RETURN\nB4"]
F0_V2 -->|input 0| F0_O1
F0_V3 -->|input 1| F0_O1
F0_V4 -->|input 0| F0_O2
F0_O1 -->|writes zero comparison / input 1| F0_O2
F0_V5 -->|input 0| F0_O3
F0_V6 -->|input 0| F0_O4
F0_V7 -->|input 1| F0_O4
F0_V8 -->|input 2| F0_O4
F0_V3 -->|input 0| F0_O5
F0_V3 -->|input 0| F0_O6
F0_GM_ram_30720_4{{"GLOBAL ram [0x7800, 0x7804&#41;"}}
class F0_GM_ram_30720_4 globalMemory;
F0_O4 -->|STORE writes ram:0x7800 &#40;4 bytes&#41;| F0_GM_ram_30720_4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13800 + 0 | INT_EQUAL | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x13801 + 0 | CBRANCH | V4, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x13802 + 0 | CALL | V5 | — | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B3 | ram:0x13803 + 0 | STORE | V6, V7, V8 | — | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0x13804 + 0 | RETURN | V3 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B4 | ram:0x13805 + 0 | RETURN | V3 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | zero comparison | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x0:8 | — | 0x0 |  | yes |
| V4 | constant | 0x13805:8 | — | 0x13805 |  | yes |
| V5 | constant | 0x13800:8 | — | 0x13800 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x7800:8 | — | 0x7800 |  | yes |
| V8 | constant | 0x99:4 | — | 0x99 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V1 | zero comparison |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| recursive_memory_update@ram:79872/g:1/call:79874:0 | 0 | O3 | V5 | 0x13800 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O4 | STORE | V7 | V8 | 4 | none observed | yes |

## Function recursive_memory_caller

Entry: ram:0x13900; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void recursive_memory_update(void);
extern uint32_t shared_slot;

void recursive_memory_caller(void) {
    shared_slot = 0x77U;
    recursive_memory_update();
    volatile uint32_t observed = shared_slot;
    (void)observed;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13900 | 0 | STORE | — | 0x1:8, 0x7800:8, 0x77:4 |
| ram:0x13901 | 0 | CALL | — | 0x13800:8 |
| ram:0x13902 | 0 | LOAD | post-call memory read | 0x1:8, 0x7800:8 |
| ram:0x13903 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x13900 … ram:0x13901\nops=2"]
F1_B2["B2\nram:0x13902 … ram:0x13903\nops=2"]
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
F1_V1["V1 SSA output\npost-call memory read"]
F1_V2["V2 constant\n0x1:8\n0x1"]
class F1_V2 constantValue;
F1_V3["V3 constant\n0x7800:8\n0x7800"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x77:4\n0x77"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x13800:8\n0x13800"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_O1["O1 STORE\nB1"]
class F1_O1 loadStoreOperation;
F1_O2["O2 CALL\nB1"]
F1_O3["O3 LOAD\nB2"]
class F1_O3 loadStoreOperation;
F1_O4["O4 RETURN\nB2"]
F1_V2 -->|input 0| F1_O1
F1_V3 -->|input 1| F1_O1
F1_V4 -->|input 2| F1_O1
F1_V5 -->|input 0| F1_O2
F1_V2 -->|input 0| F1_O3
F1_V3 -->|input 1| F1_O3
F1_O3 -->|writes post-call memory read| F1_V1
F1_V6 -->|input 0| F1_O4
F1_GM_ram_30720_4{{"GLOBAL ram [0x7800, 0x7804&#41;"}}
class F1_GM_ram_30720_4 globalMemory;
F1_O1 -->|STORE writes ram:0x7800 &#40;4 bytes&#41;| F1_GM_ram_30720_4
F1_GM_ram_30720_4 -->|LOAD reads ram:0x7800 &#40;4 bytes&#41;| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemory fill:#cfe2f3,stroke:#3d85c6,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13900 + 0 | STORE | V2, V3, V4 | — | true | exact under CFG |
| O2 | B1 | ram:0x13901 + 0 | CALL | V5 | — | true | exact under CFG |
| O3 | B2 | ram:0x13902 + 0 | LOAD | V2, V3 | V1 | true | exact under CFG |
| O4 | B2 | ram:0x13903 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | post-call memory read | O3 | — |  | yes |
| V2 | constant | 0x1:8 | — | 0x1 |  | yes |
| V3 | constant | 0x7800:8 | — | 0x7800 |  | yes |
| V4 | constant | 0x77:4 | — | 0x77 |  | yes |
| V5 | constant | 0x13800:8 | — | 0x13800 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| recursive_memory_caller@ram:80128/g:2/call:80129:0 | 0 | O2 | V5 | 0x13800 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O1 | STORE | V3 | V4 | 4 | none observed | no |
| M2 | O3 | LOAD | V3 | V1 | 4 | M1 | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: GLOBAL MEMORY / ram:0x7800 / 4 bytes

#### Backward traversal

Completeness: **partial**; reason: `global_memory_order_unknown`; traversed states: **9**; nodes: **9**; edges: **8**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
GlobalMemory_ram_30720_4(("GLOBAL MEMORY / ram [0x7800, 0x7804&#41; / 4 bytes<br/>[TRAVERSAL ORIGIN]"))
class GlobalMemory_ram_30720_4 globalMemoryOrigin;
F1_V2(["recursive_memory_caller / V2 constant<br/>0x1:8<br/>0x1"])
class F1_V2 constantValue;
F1_V3(["recursive_memory_caller / V3 constant<br/>0x7800:8<br/>0x7800"])
class F1_V3 constantValue;
F1_V4(["recursive_memory_caller / V4 constant<br/>0x77:4<br/>0x77"])
class F1_V4 constantValue;
F1_O1["recursive_memory_caller / O1 STORE<br/>ram:0x13900<br/>inputs 0x1:8, 0x7800:8, 0x77:4"]
class F1_O1 loadStoreOperation;
F0_V6(["recursive_memory_update / V6 constant<br/>0x1:8<br/>0x1"])
class F0_V6 constantValue;
F0_V7(["recursive_memory_update / V7 constant<br/>0x7800:8<br/>0x7800"])
class F0_V7 constantValue;
F0_V8(["recursive_memory_update / V8 constant<br/>0x99:4<br/>0x99"])
class F0_V8 constantValue;
F0_O4["recursive_memory_update / O4 STORE<br/>ram:0x13803<br/>inputs 0x1:8, 0x7800:8, 0x99:4"]
class F0_O4 loadStoreOperation;
F1_O1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F1_V2
F1_O1 -->|address / must / unknown&#40;global_memory_execution_context&#41;| F1_V3
F1_O1 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F1_V4
GlobalMemory_ram_30720_4 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x7800 &#40;4 bytes&#41;| F1_O1
F0_O4 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F0_V6
F0_O4 -->|address / must / unknown&#40;global_memory_execution_context&#41;| F0_V7
F0_O4 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F0_V8
GlobalMemory_ram_30720_4 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x7800 &#40;4 bytes&#41;| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef globalMemoryOrigin fill:#cfe2f3,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
GlobalMemory_ram_30720_4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: global_memory_order_unknown<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class GlobalMemory_ram_30720_4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `global_memory_order_unknown`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
GlobalMemory_ram_30720_4(("GLOBAL MEMORY / ram [0x7800, 0x7804&#41; / 4 bytes<br/>[TRAVERSAL ORIGIN]"))
class GlobalMemory_ram_30720_4 globalMemoryOrigin;
F1_V1(["recursive_memory_caller / V1 SSA output<br/>post-call memory read<br/>def O3"])
F1_O3["recursive_memory_caller / O3 LOAD<br/>ram:0x13902<br/>writes post-call memory read<br/>inputs 0x1:8, 0x7800:8"]
class F1_O3 loadStoreOperation;
GlobalMemory_ram_30720_4 -.->|global memory contents / may / unknown&#40;global_memory_execution_context&#41; / ram:0x7800 &#40;4 bytes&#41;| F1_O3
F1_O3 -->|value / def-use / must / unknown&#40;global_memory_execution_context&#41;| F1_V1
classDef globalMemoryOrigin fill:#cfe2f3,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
GlobalMemory_ram_30720_4_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: global_memory_order_unknown<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class GlobalMemory_ram_30720_4_FORWARD_FRONTIER_0 traversalFrontier;
```

