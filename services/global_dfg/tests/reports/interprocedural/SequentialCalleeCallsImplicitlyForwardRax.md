# Global DFG Integration Report: SequentialCalleeCallsImplicitlyForwardRax

sequence_caller calls constant_X and then increment_Y with adjacent CALL instructions. constant_X returns 0x41 in RAX; increment_Y receives that value through its implicit RAX entry, adds one, returns 0x42 in RAX, and the caller reads the result.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["constant_X<br/>ram:0x12300"])
CALL_F1(["increment_Y<br/>ram:0x12400"])
CALL_F2(["sequence_caller<br/>ram:0x12500"])
CALL_F2 -->|O1 at ram:0x12500 / direct| CALL_F0
CALL_F2 -->|O2 at ram:0x12501 / direct| CALL_F1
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
| constant_X | none | no | none |
| increment_Y | none | no | none |
| sequence_caller | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| constant_X | ram:0x12300 | 1 | 2 | 3 | 0 | 0 | yes |
| increment_Y | ram:0x12400 | 1 | 2 | 4 | 0 | 0 | yes |
| sequence_caller | ram:0x12500 | 3 | 4 | 5 | 2 | 0 | yes |

## Query observations

- The caller's CALL X and CALL Y operations are adjacent; there is no explicit RAX COPY between them.
- resolve_call_input for Y's eight-byte RAX entry resolves to constant_X's exact RAX operation output and constant 0x41.
- constant_X returns 0x41 through RAX; increment_Y consumes that local entry, adds one, and returns its RAX operation output.
- The caller's post-Y observation consumes the CALL Y RAX call-effect value, while no sparse caller-side CALL X effect is fabricated.
- Traversal starts at increment_Y's RAX local entry: backward reaches the first callee's constant producer, and forward reaches Y's arithmetic return and the caller's RAX read.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| sequence_caller@ram:75008/g:3/call:75009:0 | increment_Y | `RAX` | No direct callee LOAD supplied | constant_X SSA output V1 (`RAX`): local SSA value when `target(constant_X@ram:74496)` | No exact caller STORE in query provenance | complete |

## Function constant_X

Entry: ram:0x12300; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t constant_X(void) {
    // Return one concrete value through the architectural return register.
    return UINT64_C(0x41);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x12300 | 0 | COPY | RAX | 0x41:8 |
| ram:0x12301 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x12300 … ram:0x12301\nops=2"]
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
F0_V2["V2 constant\n0x41:8\n0x41"]
class F0_V2 constantValue;
F0_V3["V3 constant\n0x0:8\n0x0"]
class F0_V3 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 RETURN\nB1"]
F0_V2 -->|input 0| F0_O1
F0_O1 -->|writes RAX| F0_V1
F0_V3 -->|input 0| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x12300 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x12301 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | constant | 0x41:8 | — | 0x41 |  | yes |
| V3 | constant | 0x0:8 | — | 0x0 |  | yes |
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

## Function increment_Y

Entry: ram:0x12400; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t increment_Y(void) {
    // This fixture's Low P-code reads the incoming RAX state directly and increments it in place.
    // The caller does not emit a register copy or argument setup between the two calls.
    return RAX + UINT64_C(1);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x12400 | 0 | INT_ADD | RAX | RAX, 0x1:8 |
| ram:0x12401 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x12400 … ram:0x12401\nops=2"]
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
F1_V1["V1 SSA output\nRAX"]
F1_V2["V2 local entry\nRAX"]
class F1_V2 entryPoint;
F1_V3["V3 constant\n0x1:8\n0x1"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x0:8\n0x0"]
class F1_V4 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 RETURN\nB1"]
F1_V2 -->|input 0| F1_O1
F1_V3 -->|input 1| F1_O1
F1_O1 -->|writes RAX| F1_V1
F1_V4 -->|input 0| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x12400 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x12401 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | local entry | RAX | — | — |  | yes |
| V3 | constant | 0x1:8 | — | 0x1 |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RAX (register offset 0x0, 8 bytes) | O1 INT_ADD input[0] | V2 | RAX (register offset 0x0, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function sequence_caller

Entry: ram:0x12500; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t constant_X(void);
uint64_t increment_Y(void);

void sequence_caller(void) {
    // These calls are adjacent in Low P-code; X's return register is Y's implicit incoming machine state.
    constant_X();
    increment_Y();

    // Read the result returned by Y after it increments the inherited RAX value.
    volatile uint64_t observed = RAX;
    (void)observed;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x12500 | 0 | CALL | — | 0x12300:8 |
| ram:0x12501 | 0 | CALL | — | 0x12400:8 |
| ram:0x12502 | 0 | COPY | u_20:8 | RAX |
| ram:0x12503 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x12500 … ram:0x12500\nops=1"]
F2_B2["B2\nram:0x12501 … ram:0x12501\nops=1"]
F2_B3["B3\nram:0x12502 … ram:0x12503\nops=2"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 unconditional / in-slot 0| F2_B2
F2_B2 -->|e3 unconditional / in-slot 0| F2_B3
class F2_ENTRY entryPoint;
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
F2_V1["V1 call effect\nRAX"]
F2_V2["V2 SSA output\nu_20:8"]
F2_V3["V3 constant\n0x12300:8\n0x12300"]
class F2_V3 constantValue;
F2_V4["V4 constant\n0x12400:8\n0x12400"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x0:8\n0x0"]
class F2_V5 constantValue;
F2_O1["O1 CALL\nB1"]
F2_O2["O2 CALL\nB2"]
F2_O3["O3 COPY\nB3"]
F2_O4["O4 RETURN\nB3"]
F2_V3 -->|input 0| F2_O1
F2_V4 -->|input 0| F2_O2
F2_V1 -->|input 0| F2_O3
F2_O3 -->|writes u_20:8| F2_V2
F2_V5 -->|input 0| F2_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x12500 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x12501 + 0 | CALL | V4 | — | true | exact under CFG |
| O3 | B3 | ram:0x12502 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O4 | B3 | ram:0x12503 + 0 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O2 | — |  | yes |
| V2 | SSA output | u_20:8 | O3 | — |  | yes |
| V3 | constant | 0x12300:8 | — | 0x12300 |  | yes |
| V4 | constant | 0x12400:8 | — | 0x12400 |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| sequence_caller@ram:75008/g:3/call:75008:0 | 0 | O1 | V3 | 0x12300 | virtual target/effect relation resolved at query time |
| sequence_caller@ram:75008/g:3/call:75009:0 | 0 | O2 | V4 | 0x12400 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: increment_Y / V2 local entry / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["constant_X / V1 SSA output<br/>RAX<br/>def O1"])
F0_V2(["constant_X / V2 constant<br/>0x41:8<br/>0x41"])
class F0_V2 constantValue;
F0_O1["constant_X / O1 COPY<br/>ram:0x12300<br/>writes RAX<br/>inputs 0x41:8"]
F1_V2(("increment_Y / V2 local entry<br/>RAX<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 entryPointOrigin;
F1_V2 -.->|call input / may / target&#40;constant_X@ram:74496&#41;| F0_V1
F0_O1 -->|value / def-use / must / target&#40;constant_X@ram:74496&#41;| F0_V2
F0_V1 -->|value / def-use / must / target&#40;constant_X@ram:74496&#41;| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **6**; nodes: **6**; edges: **5**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["increment_Y / V1 SSA output<br/>RAX<br/>def O1"])
F1_V2(("increment_Y / V2 local entry<br/>RAX<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 entryPointOrigin;
F1_O1["increment_Y / O1 INT_ADD<br/>ram:0x12400<br/>writes RAX<br/>inputs RAX, 0x1:8"]
F2_V1(["sequence_caller / V1 call effect<br/>RAX<br/>def O2"])
F2_V2(["sequence_caller / V2 SSA output<br/>u_20:8<br/>def O3"])
F2_O3["sequence_caller / O3 COPY<br/>ram:0x12502<br/>writes u_20:8<br/>inputs RAX"]
F1_V1 -.->|call effect / return state / may| F2_V1
F1_V2 -->|value / def-use / must| F1_O1
F1_O1 -->|value / def-use / must| F1_V1
F2_V1 -->|value / def-use / must| F2_O3
F2_O3 -->|value / def-use / must| F2_V2
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

