# Global DFG Integration Report: UngroundedIndirectRecursiveReturnComponentRemainsUnknown

Two functions form an exact recursive CALLIND cycle using closed analysis-owned target facts. Each writes a different RAX constant before its call, but the call effect overwrites that state. Neither function has an independent return producer, so the solver must not treat the constants or the recursive edges as a grounded value.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["ungrounded_indirect_caller<br/>ram:0x2f6200"])
CALL_F1(["ungrounded_indirect_A<br/>ram:0x2f6000"])
CALL_F2(["ungrounded_indirect_B<br/>ram:0x2f6100"])
CALL_F0 -->|O1 at ram:0x2f6200 / direct| CALL_F1
CALL_F1 -->|O2 at ram:0x2f6001 / listed candidate| CALL_F2
CALL_F2 -->|O2 at ram:0x2f6101 / listed candidate| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| ungrounded_indirect_caller | none | no | none |
| ungrounded_indirect_A | none | no | none |
| ungrounded_indirect_B | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| ungrounded_indirect_caller | ram:0x2f6200 | 2 | 3 | 4 | 1 | 0 | yes |
| ungrounded_indirect_A | ram:0x2f6000 | 2 | 3 | 4 | 1 | 0 | yes |
| ungrounded_indirect_B | ram:0x2f6100 | 2 | 3 | 4 | 1 | 0 | yes |

## Query observations

- A and B form one exact two-member CALLIND component after the producer publishes closed target facts.
- Each member writes a constant before CALLIND, but the call effect replaces RAX before RETURN.
- The fixed-point proof reports ungrounded_component and emits no concrete terminal producer.
- The caller retains one Unknown cycle frontier; backward traversal stops conservatively while forward traversal reaches its local RAX consumer.

## Function ungrounded_indirect_caller

Entry: ram:0x2f6200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t ungrounded_indirect_A(void);
uint64_t ungrounded_indirect_caller(void) {
    return ungrounded_indirect_A();
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f6200 | 0 | CALL | — | 0x2f6000:8 |
| ram:0x2f6201 | 0 | COPY | u_40:8 | RAX |
| ram:0x2f6202 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x2f6200 … ram:0x2f6200\nops=1"]
F0_B2["B2\nram:0x2f6201 … ram:0x2f6202\nops=2"]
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
F0_V2["V2 SSA output\nu_40:8"]
F0_V3["V3 constant\n0x2f6000:8\n0x2f6000"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x0:8\n0x0"]
class F0_V4 constantValue;
F0_O1["O1 CALL\nB1"]
F0_O2["O2 COPY\nB2"]
F0_O3["O3 RETURN\nB2"]
F0_V3 -->|input 0| F0_O1
F0_V1 -->|input 0| F0_O2
F0_O2 -->|writes u_40:8| F0_V2
F0_V4 -->|input 0| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f6200 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f6201 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x2f6202 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_40:8 | O2 | — |  | yes |
| V3 | constant | 0x2f6000:8 | — | 0x2f6000 |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| ungrounded_indirect_caller@ram:3105280/g:3/call:3105280:0 | 0 | O1 | V3 | 0x2f6000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function ungrounded_indirect_A

Entry: ram:0x2f6000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t ungrounded_indirect_B(void);
uint64_t ungrounded_indirect_A(void) {
    // The staged constant is overwritten by CALLIND before RETURN.
    return ungrounded_indirect_B();
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f6000 | 0 | COPY | RAX | 0xd1:8 |
| ram:0x2f6001 | 0 | CALLIND | — | register:0x50:8 |
| ram:0x2f6002 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x2f6000 … ram:0x2f6001\nops=2"]
F1_B2["B2\nram:0x2f6002 … ram:0x2f6002\nops=1"]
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
F1_V1["V1 SSA output\nRAX"]
F1_V2["V2 constant\n0xd1:8\n0xd1"]
class F1_V2 constantValue;
F1_V3["V3 local entry\nregister:0x50:8"]
class F1_V3 entryPoint;
F1_V4["V4 constant\n0x0:8\n0x0"]
class F1_V4 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 CALLIND\nB1"]
F1_O3["O3 RETURN\nB2"]
F1_V2 -->|input 0| F1_O1
F1_O1 -->|writes RAX| F1_V1
F1_V3 -->|input 0| F1_O2
F1_V4 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f6000 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f6001 + 0 | CALLIND | V3 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f6002 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | constant | 0xd1:8 | — | 0xd1 |  | yes |
| V3 | local entry | register:0x50:8 | — | — |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| unnamed register slice (register offset 0x50, 8 bytes) | O2 CALLIND input[0] | V3 | unnamed register slice (register offset 0x50, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| unnamed register slice (register offset 0x50, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| ungrounded_indirect_A@ram:3104768/g:1/call:3104769:0 | 1 | O2 | V3 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function ungrounded_indirect_B

Entry: ram:0x2f6100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t ungrounded_indirect_A(void);
uint64_t ungrounded_indirect_B(void) {
    // The staged constant is overwritten by CALLIND before RETURN.
    return ungrounded_indirect_A();
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f6100 | 0 | COPY | RAX | 0xe2:8 |
| ram:0x2f6101 | 0 | CALLIND | — | register:0x50:8 |
| ram:0x2f6102 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x2f6100 … ram:0x2f6101\nops=2"]
F2_B2["B2\nram:0x2f6102 … ram:0x2f6102\nops=1"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 unconditional / in-slot 0| F2_B2
class F2_ENTRY entryPoint;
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
F2_V1["V1 SSA output\nRAX"]
F2_V2["V2 constant\n0xe2:8\n0xe2"]
class F2_V2 constantValue;
F2_V3["V3 local entry\nregister:0x50:8"]
class F2_V3 entryPoint;
F2_V4["V4 constant\n0x0:8\n0x0"]
class F2_V4 constantValue;
F2_O1["O1 COPY\nB1"]
F2_O2["O2 CALLIND\nB1"]
F2_O3["O3 RETURN\nB2"]
F2_V2 -->|input 0| F2_O1
F2_O1 -->|writes RAX| F2_V1
F2_V3 -->|input 0| F2_O2
F2_V4 -->|input 0| F2_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f6100 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f6101 + 0 | CALLIND | V3 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f6102 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | constant | 0xe2:8 | — | 0xe2 |  | yes |
| V3 | local entry | register:0x50:8 | — | — |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| unnamed register slice (register offset 0x50, 8 bytes) | O2 CALLIND input[0] | V3 | unnamed register slice (register offset 0x50, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| unnamed register slice (register offset 0x50, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| ungrounded_indirect_B@ram:3105024/g:2/call:3105025:0 | 1 | O2 | V3 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: ungrounded_indirect_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **partial**; reason: `call_depth_or_cycle`; traversed states: **1**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("ungrounded_indirect_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_or_cycle<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("ungrounded_indirect_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["ungrounded_indirect_caller / V2 SSA output<br/>u_40:8<br/>def O2"])
F0_O2["ungrounded_indirect_caller / O2 COPY<br/>ram:0x2f6201<br/>writes u_40:8<br/>inputs RAX"]
F0_V1 -->|value / def-use / must| F0_O2
F0_O2 -->|value / def-use / must| F0_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
