# Global DFG Integration Report: IndirectCallAddressTargetsTwoFunctionsAndTraversesBoth

external_dispatch passes one RCX argument to a CALLIND at ram:0x13402. External analysis maps that exact instruction to multiply_by_two at ram:0x13500 and increment_by_one at ram:0x13600. Their RAX results are joined at the caller: one multiplies the argument by two and the other adds one.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["multiply_by_two<br/>ram:0x13500"])
CALL_F1(["increment_by_one<br/>ram:0x13600"])
CALL_F2(["external_dispatch<br/>ram:0x13400"])
CALL_F2 -->|O3 at ram:0x13402 / listed candidate| CALL_F1
CALL_F2 -->|O3 at ram:0x13402 / listed candidate| CALL_F0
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
| multiply_by_two | none | no | none |
| increment_by_one | none | no | none |
| external_dispatch | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| multiply_by_two | ram:0x13500 | 1 | 2 | 4 | 0 | 0 | yes |
| increment_by_one | ram:0x13600 | 1 | 2 | 4 | 0 | 0 | yes |
| external_dispatch | ram:0x13400 | 2 | 5 | 7 | 1 | 0 | yes |

## Query observations

- The CALLIND target expression is dynamic in Low P-code; the service receives only its instruction address and two candidate function entry addresses.
- The target addresses are recorded before either callee graph is installed, then resolve to exactly two function identities when both bodies are published.
- The exact target set is exhaustive after both graph builds, so the call output has no residual unknown alternative.
- CALLIND resolves the same eight-byte RCX definition as the entry argument for both candidate functions.
- resolve_call_output returns multiply_by_two's RAX operation output and increment_by_one's RAX operation output as separate alternatives.
- The parameter-rooted forward traversal branches to both callee RCX entries and both arithmetic outputs before reaching the caller's RAX observation.
- The return-rooted backward traversal shows both callee RAX definitions flowing into the single caller-side CALLIND effect.
- Portable snapshot reconstruction retains both address-based targets and their exhaustive status.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| external_dispatch@ram:78848/g:1/call:78850:0 | multiply_by_two | `RCX` | No direct callee LOAD supplied | external_dispatch SSA output V2 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| external_dispatch@ram:78848/g:1/call:78850:0 | increment_by_one | `RCX` | No direct callee LOAD supplied | external_dispatch SSA output V2 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function multiply_by_two

Entry: ram:0x13500; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t multiply_by_two(uint64_t value) {
    // This indirect-call candidate returns the incoming argument multiplied by two through RAX.
    return value * UINT64_C(2);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13500 | 0 | INT_MULT | RAX | RCX, 0x2:8 |
| ram:0x13501 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x13500 … ram:0x13501\nops=2"]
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
F0_V3["V3 constant\n0x2:8\n0x2"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x0:8\n0x0"]
class F0_V4 constantValue;
F0_O1["O1 INT_MULT\nB1"]
F0_O2["O2 RETURN\nB1"]
F0_V2 -->|input 0| F0_O1
F0_V3 -->|input 1| F0_O1
F0_O1 -->|writes RAX| F0_V1
F0_V4 -->|input 0| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13500 + 0 | INT_MULT | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x13501 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x2:8 | — | 0x2 |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_MULT input[0] | V2 | RCX (register offset 0x8, 8 bytes) |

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

## Function increment_by_one

Entry: ram:0x13600; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t increment_by_one(uint64_t value) {
    // This distinct indirect-call candidate returns the same incoming argument plus one through RAX.
    return value + UINT64_C(1);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13600 | 0 | INT_ADD | RAX | RCX, 0x1:8 |
| ram:0x13601 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x13600 … ram:0x13601\nops=2"]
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
F1_V2["V2 local entry\nRCX"]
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
| O1 | B1 | ram:0x13600 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x13601 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x1:8 | — | 0x1 |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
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

## Function external_dispatch

Entry: ram:0x13400; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t external_dispatch(uint64_t value, uintptr_t unknown_target) {
    // External target analysis associates the CALLIND instruction with both possible function entries.
    RCX = value;
    RAX = ((uint64_t (*)(uint64_t))unknown_target)(value);
    volatile uint64_t observed = RAX;
    return observed;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13400 | 0 | COPY | RCX | 0x27:8 |
| ram:0x13401 | 0 | COPY | u_50:8 | 0x7000:8 |
| ram:0x13402 | 0 | CALLIND | — | u_50:8 |
| ram:0x13403 | 0 | COPY | observed result | RAX |
| ram:0x13404 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x13400 … ram:0x13402\nops=3"]
F2_B2["B2\nram:0x13403 … ram:0x13404\nops=2"]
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
F2_V1["V1 call effect\nRAX"]
F2_V2["V2 SSA output\nRCX"]
F2_V4["V4 SSA output\nobserved result"]
F2_V5["V5 constant\n0x27:8\n0x27"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x7000:8\n0x7000"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0x0:8\n0x0"]
class F2_V7 constantValue;
F2_O1["O1 COPY\nB1"]
F2_O2["O2 COPY\nB1"]
F2_O3["O3 CALLIND\nB1"]
F2_O4["O4 COPY\nB2"]
F2_O5["O5 RETURN\nB2"]
F2_V5 -->|input 0| F2_O1
F2_O1 -->|writes RCX| F2_V2
F2_V6 -->|input 0| F2_O2
F2_O2 -->|writes u_50:8 / input 0| F2_O3
F2_V1 -->|input 0| F2_O4
F2_O4 -->|writes observed result| F2_V4
F2_V7 -->|input 0| F2_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13400 + 0 | COPY | V5 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x13401 + 0 | COPY | V6 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x13402 + 0 | CALLIND | V3 | — | true | exact under CFG |
| O4 | B2 | ram:0x13403 + 0 | COPY | V1 | V4 | true | exact under CFG |
| O5 | B2 | ram:0x13404 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O3 | — |  | yes |
| V2 | SSA output | RCX | O1 | — |  | yes |
| V3 | SSA output | u_50:8 | O2 | — |  | yes |
| V4 | SSA output | observed result | O4 | — |  | yes |
| V5 | constant | 0x27:8 | — | 0x27 |  | yes |
| V6 | constant | 0x7000:8 | — | 0x7000 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| external_dispatch@ram:78848/g:1/call:78850:0 | 1 | O3 | V3 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: external_dispatch / V2 SSA output / RCX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V2(("external_dispatch / V2 SSA output<br/>RCX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F2_V2 traversalOrigin;
F2_V5(["external_dispatch / V5 constant<br/>0x27:8<br/>0x27"])
class F2_V5 constantValue;
F2_O1["external_dispatch / O1 COPY<br/>ram:0x13400<br/>writes RCX<br/>inputs 0x27:8"]
F2_O1 -->|value / def-use / must| F2_V5
F2_V2 -->|value / def-use / must| F2_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **24**; nodes: **10**; edges: **10**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["external_dispatch / V1 call effect<br/>RAX<br/>def O3"])
F2_V2(("external_dispatch / V2 SSA output<br/>RCX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F2_V2 traversalOrigin;
F2_V4(["external_dispatch / V4 SSA output<br/>observed result<br/>def O4"])
F2_O4["external_dispatch / O4 COPY<br/>ram:0x13403<br/>writes observed result<br/>inputs RAX"]
F1_V1(["increment_by_one / V1 SSA output<br/>RAX<br/>def O1"])
F1_V2(["increment_by_one / V2 local entry<br/>RCX"])
class F1_V2 entryPoint;
F1_O1["increment_by_one / O1 INT_ADD<br/>ram:0x13600<br/>writes RAX<br/>inputs RCX, 0x1:8"]
F0_V1(["multiply_by_two / V1 SSA output<br/>RAX<br/>def O1"])
F0_V2(["multiply_by_two / V2 local entry<br/>RCX"])
class F0_V2 entryPoint;
F0_O1["multiply_by_two / O1 INT_MULT<br/>ram:0x13500<br/>writes RAX<br/>inputs RCX, 0x2:8"]
F2_V1 -->|value / def-use / must| F2_O4
F2_V2 -.->|call input / may / call chain external_dispatch@ram:78848/g:1/call:78850:0| F1_V2
F2_V2 -.->|call input / may / call chain external_dispatch@ram:78848/g:1/call:78850:0| F0_V2
F2_O4 -->|value / def-use / must| F2_V4
F1_V1 -.->|call effect / return state / may / call chain external_dispatch@ram:78848/g:1/call:78850:0| F2_V1
F1_V2 -->|value / def-use / must / call chain external_dispatch@ram:78848/g:1/call:78850:0| F1_O1
F1_O1 -->|value / def-use / must / call chain external_dispatch@ram:78848/g:1/call:78850:0| F1_V1
F0_V1 -.->|call effect / return state / may / call chain external_dispatch@ram:78848/g:1/call:78850:0| F2_V1
F0_V2 -->|value / def-use / must / call chain external_dispatch@ram:78848/g:1/call:78850:0| F0_O1
F0_O1 -->|value / def-use / must / call chain external_dispatch@ram:78848/g:1/call:78850:0| F0_V1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: external_dispatch / V1 call effect / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **17**; nodes: **12**; edges: **14**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(("external_dispatch / V1 call effect<br/>RAX<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F2_V1 traversalOrigin;
F2_V2(["external_dispatch / V2 SSA output<br/>RCX<br/>def O1"])
F2_V5(["external_dispatch / V5 constant<br/>0x27:8<br/>0x27"])
class F2_V5 constantValue;
F2_O1["external_dispatch / O1 COPY<br/>ram:0x13400<br/>writes RCX<br/>inputs 0x27:8"]
F1_V1(["increment_by_one / V1 SSA output<br/>RAX<br/>def O1"])
F1_V2(["increment_by_one / V2 local entry<br/>RCX"])
class F1_V2 entryPoint;
F1_V3(["increment_by_one / V3 constant<br/>0x1:8<br/>0x1"])
class F1_V3 constantValue;
F1_O1["increment_by_one / O1 INT_ADD<br/>ram:0x13600<br/>writes RAX<br/>inputs RCX, 0x1:8"]
F0_V1(["multiply_by_two / V1 SSA output<br/>RAX<br/>def O1"])
F0_V2(["multiply_by_two / V2 local entry<br/>RCX"])
class F0_V2 entryPoint;
F0_V3(["multiply_by_two / V3 constant<br/>0x2:8<br/>0x2"])
class F0_V3 constantValue;
F0_O1["multiply_by_two / O1 INT_MULT<br/>ram:0x13500<br/>writes RAX<br/>inputs RCX, 0x2:8"]
F1_V2 -.->|call input / may / target&#40;increment_by_one@ram:79360&#41;| F2_V2
F0_V2 -.->|call input / may / target&#40;multiply_by_two@ram:79104&#41;| F2_V2
F2_O1 -->|value / def-use / must / target&#40;increment_by_one@ram:79360&#41;| F2_V5
F2_O1 -->|value / def-use / must / target&#40;multiply_by_two@ram:79104&#41;| F2_V5
F2_V2 -->|value / def-use / must / target&#40;increment_by_one@ram:79360&#41;| F2_O1
F2_V2 -->|value / def-use / must / target&#40;multiply_by_two@ram:79104&#41;| F2_O1
F2_V1 -.->|call effect / return state / may / target&#40;increment_by_one@ram:79360&#41; / call chain external_dispatch@ram:78848/g:1/call:78850:0| F1_V1
F1_O1 -->|value / def-use / must / target&#40;increment_by_one@ram:79360&#41; / call chain external_dispatch@ram:78848/g:1/call:78850:0| F1_V2
F1_O1 -->|value / def-use / must / target&#40;increment_by_one@ram:79360&#41; / call chain external_dispatch@ram:78848/g:1/call:78850:0| F1_V3
F1_V1 -->|value / def-use / must / target&#40;increment_by_one@ram:79360&#41; / call chain external_dispatch@ram:78848/g:1/call:78850:0| F1_O1
F2_V1 -.->|call effect / return state / may / target&#40;multiply_by_two@ram:79104&#41; / call chain external_dispatch@ram:78848/g:1/call:78850:0| F0_V1
F0_O1 -->|value / def-use / must / target&#40;multiply_by_two@ram:79104&#41; / call chain external_dispatch@ram:78848/g:1/call:78850:0| F0_V2
F0_O1 -->|value / def-use / must / target&#40;multiply_by_two@ram:79104&#41; / call chain external_dispatch@ram:78848/g:1/call:78850:0| F0_V3
F0_V1 -->|value / def-use / must / target&#40;multiply_by_two@ram:79104&#41; / call chain external_dispatch@ram:78848/g:1/call:78850:0| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(("external_dispatch / V1 call effect<br/>RAX<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F2_V1 traversalOrigin;
F2_V4(["external_dispatch / V4 SSA output<br/>observed result<br/>def O4"])
F2_O4["external_dispatch / O4 COPY<br/>ram:0x13403<br/>writes observed result<br/>inputs RAX"]
F2_V1 -->|value / def-use / must| F2_O4
F2_O4 -->|value / def-use / must| F2_V4
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

