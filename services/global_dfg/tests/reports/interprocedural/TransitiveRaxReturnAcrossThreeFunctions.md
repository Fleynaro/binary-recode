# Global DFG Integration Report: TransitiveRaxReturnAcrossThreeFunctions

return_C computes 0x42 in RAX, return_B returns directly from its child call without a local RAX copy, and return_A observes the value after both direct calls.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["return_A<br/>ram:0x12000"])
CALL_F1(["return_B<br/>ram:0x12100"])
CALL_F2(["return_C<br/>ram:0x12200"])
CALL_F0 -->|O1 at ram:0x12000 / direct| CALL_F1
CALL_F1 -->|O1 at ram:0x12100 / direct| CALL_F2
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
| return_A | none | no | none |
| return_B | none | no | none |
| return_C | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| return_A | ram:0x12000 | 2 | 3 | 4 | 1 | 0 | yes |
| return_B | ram:0x12100 | 2 | 2 | 2 | 1 | 0 | yes |
| return_C | ram:0x12200 | 1 | 3 | 5 | 0 | 0 | yes |

## Query observations

- C's arithmetic result is copied into the eight-byte RAX return slice.
- B contains only CALL and RETURN; no local read, write, or synthetic call-effect SSA value is created for RAX.
- A's query-time RAX resolution crosses B's exit, reaches C's concrete RAX definition, and returns that value to A.
- The forward and backward slices show B's CALL operation as the relay between C's value and A's caller-side call effect.
- The full forward slice reaches A's post-call COPY without inventing a B-local RAX definition.
- The backward slice from A's observation reaches C's producer through the transit-only B call boundary.
- B has no local entry-read row for RAX because its Low P-code has no RAX operand; query-time return resolution is a separate fact that reaches C's definition.
- A's post-call read consumes the caller-side effect; B's return value comes from query-time callee-exit resolution, not a parameter binding.

## Function return_A

Entry: ram:0x12000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t return_B(void);

void return_A(void) {
    // Preserve the returned value in a local observation so the call effect has a real Low P-code consumer.
    uint64_t observed = return_B();
    (void)observed;
    return;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x12000 | 0 | CALL | — | 0x12100:8 |
| ram:0x12001 | 0 | COPY | u_28:8 | RAX |
| ram:0x12002 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x12000 … ram:0x12000\nops=1"]
F0_B2["B2\nram:0x12001 … ram:0x12002\nops=2"]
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
F0_V2["V2 SSA output\nu_28:8"]
F0_V3["V3 constant\n0x12100:8\n0x12100"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x0:8\n0x0"]
class F0_V4 constantValue;
F0_O1["O1 CALL\nB1"]
F0_O2["O2 COPY\nB2"]
F0_O3["O3 RETURN\nB2"]
F0_V3 -->|input 0| F0_O1
F0_V1 -->|input 0| F0_O2
F0_O2 -->|writes u_28:8| F0_V2
F0_V4 -->|input 0| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x12000 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x12001 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x12002 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_28:8 | O2 | — |  | yes |
| V3 | constant | 0x12100:8 | — | 0x12100 |  | yes |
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
| return_A@ram:73728/g:3/call:73728:0 | 0 | O1 | V3 | 0x12100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function return_B

Entry: ram:0x12100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t return_C(void);

uint64_t return_B(void) {
    // The child call's RAX is the return state even though no local Low P-code instruction reads or copies it.
    return return_C();
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x12100 | 0 | CALL | — | 0x12200:8 |
| ram:0x12101 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x12100 … ram:0x12100\nops=1"]
F1_B2["B2\nram:0x12101 … ram:0x12101\nops=1"]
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
F1_V1["V1 constant\n0x12200:8\n0x12200"]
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
| O1 | B1 | ram:0x12100 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x12101 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x12200:8 | — | 0x12200 |  | yes |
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
| return_B@ram:73984/g:2/call:73984:0 | 0 | O1 | V1 | 0x12200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function return_C

Entry: ram:0x12200; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t return_C(void) {
    // The Low P-code computes a concrete result, then copies it into the ABI return register RAX.
    return UINT64_C(0x20) + UINT64_C(0x22);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x12200 | 0 | INT_ADD | u_20:8 | 0x20:8, 0x22:8 |
| ram:0x12201 | 0 | COPY | RAX | u_20:8 |
| ram:0x12202 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x12200 … ram:0x12202\nops=3"]
F2_ENTRY -->|entry e1| F2_B1
class F2_ENTRY entryPoint;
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
F2_V2["V2 SSA output\nRAX"]
F2_V3["V3 constant\n0x20:8\n0x20"]
class F2_V3 constantValue;
F2_V4["V4 constant\n0x22:8\n0x22"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x0:8\n0x0"]
class F2_V5 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 COPY\nB1"]
F2_O3["O3 RETURN\nB1"]
F2_V3 -->|input 0| F2_O1
F2_V4 -->|input 1| F2_O1
F2_O1 -->|writes u_20:8 / input 0| F2_O2
F2_O2 -->|writes RAX| F2_V2
F2_V5 -->|input 0| F2_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x12200 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x12201 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x12202 + 0 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_20:8 | O1 | — |  | yes |
| V2 | SSA output | RAX | O2 | — |  | yes |
| V3 | constant | 0x20:8 | — | 0x20 |  | yes |
| V4 | constant | 0x22:8 | — | 0x22 |  | yes |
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
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: return_A / V1 call effect / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **7**; nodes: **9**; edges: **8**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("return_A / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_O1["return_A / O1 CALL<br/>ram:0x12000<br/>inputs 0x12100:8"]
F1_O1["return_B / O1 CALL<br/>ram:0x12100<br/>inputs 0x12200:8"]
F2_V1(["return_C / V1 SSA output<br/>u_20:8<br/>def O1"])
F2_V2(["return_C / V2 SSA output<br/>RAX<br/>def O2"])
F2_V3(["return_C / V3 constant<br/>0x20:8<br/>0x20"])
class F2_V3 constantValue;
F2_V4(["return_C / V4 constant<br/>0x22:8<br/>0x22"])
class F2_V4 constantValue;
F2_O1["return_C / O1 INT_ADD<br/>ram:0x12200<br/>writes u_20:8<br/>inputs 0x20:8, 0x22:8"]
F2_O2["return_C / O2 COPY<br/>ram:0x12201<br/>writes RAX<br/>inputs u_20:8"]
F0_V1 -.->|call effect / return state / may / &#40;target&#40;return_B@ram:73984&#41; &amp;&amp; target&#40;return_C@ram:74240&#41;&#41;| F0_O1
F0_O1 -.->|call effect / return state / may / &#40;target&#40;return_B@ram:73984&#41; &amp;&amp; target&#40;return_C@ram:74240&#41;&#41;| F1_O1
F2_O2 -->|value / def-use / must / &#40;target&#40;return_B@ram:73984&#41; &amp;&amp; target&#40;return_C@ram:74240&#41;&#41; / call chain return_A@ram:73728/g:3/call:73728:0 -&gt; return_B@ram:73984/g:2/call:73984:0| F2_V1
F1_O1 -.->|call effect / return state / may / &#40;target&#40;return_B@ram:73984&#41; &amp;&amp; target&#40;return_C@ram:74240&#41;&#41;| F2_V2
F2_O1 -->|value / def-use / must / &#40;target&#40;return_B@ram:73984&#41; &amp;&amp; target&#40;return_C@ram:74240&#41;&#41; / call chain return_A@ram:73728/g:3/call:73728:0 -&gt; return_B@ram:73984/g:2/call:73984:0| F2_V3
F2_O1 -->|value / def-use / must / &#40;target&#40;return_B@ram:73984&#41; &amp;&amp; target&#40;return_C@ram:74240&#41;&#41; / call chain return_A@ram:73728/g:3/call:73728:0 -&gt; return_B@ram:73984/g:2/call:73984:0| F2_V4
F2_V1 -->|value / def-use / must / &#40;target&#40;return_B@ram:73984&#41; &amp;&amp; target&#40;return_C@ram:74240&#41;&#41; / call chain return_A@ram:73728/g:3/call:73728:0 -&gt; return_B@ram:73984/g:2/call:73984:0| F2_O1
F2_V2 -->|value / def-use / must / &#40;target&#40;return_B@ram:73984&#41; &amp;&amp; target&#40;return_C@ram:74240&#41;&#41; / call chain return_A@ram:73728/g:3/call:73728:0 -&gt; return_B@ram:73984/g:2/call:73984:0| F2_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("return_A / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["return_A / V2 SSA output<br/>u_28:8<br/>def O2"])
F0_O2["return_A / O2 COPY<br/>ram:0x12001<br/>writes u_28:8<br/>inputs RAX"]
F0_V1 -->|value / def-use / must| F0_O2
F0_O2 -->|value / def-use / must| F0_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

