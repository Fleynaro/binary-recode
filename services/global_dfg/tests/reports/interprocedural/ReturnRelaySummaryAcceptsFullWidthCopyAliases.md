# Global DFG Integration Report: ReturnRelaySummaryAcceptsFullWidthCopyAliases

The caller invokes a transit wrapper whose Low P-code copies the call result into an eight-byte unique temporary without writing RAX. The exact full-width read preserves the leaf result and must remain eligible for the iterative matched-continuation summary.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["copy_relay_caller<br/>ram:0x2f1000"])
CALL_F1(["copy_relay_wrapper<br/>ram:0x2f1100"])
CALL_F2(["copy_relay_leaf<br/>ram:0x2f1200"])
CALL_F0 -->|O1 at ram:0x2f1000 / direct| CALL_F1
CALL_F1 -->|O1 at ram:0x2f1100 / direct| CALL_F2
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
| copy_relay_caller | none | no | none |
| copy_relay_wrapper | none | no | none |
| copy_relay_leaf | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| copy_relay_caller | ram:0x2f1000 | 2 | 3 | 4 | 1 | 0 | yes |
| copy_relay_wrapper | ram:0x2f1100 | 2 | 3 | 4 | 1 | 0 | yes |
| copy_relay_leaf | ram:0x2f1200 | 1 | 2 | 3 | 0 | 0 | yes |

## Query observations

- The wrapper's full-width COPY reads RAX into unique space and does not write the returned register.
- The accelerated query and recursive reference resolve to the same leaf RAX definition and provenance.
- The matched caller-to-wrapper continuation remains present in the returned route.

## Function copy_relay_caller

Entry: ram:0x2f1000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t copy_relay_caller(void) {
    return copy_relay_wrapper();
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f1000 | 0 | CALL | — | 0x2f1100:8 |
| ram:0x2f1001 | 0 | COPY | u_2f1020:8 | RAX |
| ram:0x2f1002 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x2f1000 … ram:0x2f1000\nops=1"]
F0_B2["B2\nram:0x2f1001 … ram:0x2f1002\nops=2"]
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
F0_V2["V2 SSA output\nu_2f1020:8"]
F0_V3["V3 constant\n0x2f1100:8\n0x2f1100"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x0:8\n0x0"]
class F0_V4 constantValue;
F0_O1["O1 CALL\nB1"]
F0_O2["O2 COPY\nB2"]
F0_O3["O3 RETURN\nB2"]
F0_V3 -->|input 0| F0_O1
F0_V1 -->|input 0| F0_O2
F0_O2 -->|writes u_2f1020:8| F0_V2
F0_V4 -->|input 0| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f1000 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f1001 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x2f1002 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_2f1020:8 | O2 | — |  | yes |
| V3 | constant | 0x2f1100:8 | — | 0x2f1100 |  | yes |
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
| copy_relay_caller@ram:3084288/g:3/call:3084288:0 | 0 | O1 | V3 | 0x2f1100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function copy_relay_wrapper

Entry: ram:0x2f1100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t copy_relay_wrapper(void) {
    // Low P-code copies RAX to a unique temporary without changing it.
    return copy_relay_leaf();
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f1100 | 0 | CALL | — | 0x2f1200:8 |
| ram:0x2f1101 | 0 | COPY | u_2f1120:8 | RAX |
| ram:0x2f1102 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x2f1100 … ram:0x2f1100\nops=1"]
F1_B2["B2\nram:0x2f1101 … ram:0x2f1102\nops=2"]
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
F1_V2["V2 SSA output\nu_2f1120:8"]
F1_V3["V3 constant\n0x2f1200:8\n0x2f1200"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x0:8\n0x0"]
class F1_V4 constantValue;
F1_O1["O1 CALL\nB1"]
F1_O2["O2 COPY\nB2"]
F1_O3["O3 RETURN\nB2"]
F1_V3 -->|input 0| F1_O1
F1_V1 -->|input 0| F1_O2
F1_O2 -->|writes u_2f1120:8| F1_V2
F1_V4 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f1100 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f1101 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x2f1102 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_2f1120:8 | O2 | — |  | yes |
| V3 | constant | 0x2f1200:8 | — | 0x2f1200 |  | yes |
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
| copy_relay_wrapper@ram:3084544/g:2/call:3084544:0 | 0 | O1 | V3 | 0x2f1200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function copy_relay_leaf

Entry: ram:0x2f1200; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t copy_relay_leaf(void) {
    return 0x6b2d;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f1200 | 0 | COPY | RAX | 0x6b2d:8 |
| ram:0x2f1201 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x2f1200 … ram:0x2f1201\nops=2"]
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
F2_V1["V1 SSA output\nRAX"]
F2_V2["V2 constant\n0x6b2d:8\n0x6b2d"]
class F2_V2 constantValue;
F2_V3["V3 constant\n0x0:8\n0x0"]
class F2_V3 constantValue;
F2_O1["O1 COPY\nB1"]
F2_O2["O2 RETURN\nB1"]
F2_V2 -->|input 0| F2_O1
F2_O1 -->|writes RAX| F2_V1
F2_V3 -->|input 0| F2_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f1200 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f1201 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | constant | 0x6b2d:8 | — | 0x6b2d |  | yes |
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


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: copy_relay_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **6**; edges: **5**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("copy_relay_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_O1["copy_relay_caller / O1 CALL<br/>ram:0x2f1000<br/>inputs 0x2f1100:8"]
F2_V1(["copy_relay_leaf / V1 SSA output<br/>RAX<br/>def O1"])
F2_V2(["copy_relay_leaf / V2 constant<br/>0x6b2d:8<br/>0x6b2d"])
class F2_V2 constantValue;
F2_O1["copy_relay_leaf / O1 COPY<br/>ram:0x2f1200<br/>writes RAX<br/>inputs 0x6b2d:8"]
F1_O1["copy_relay_wrapper / O1 CALL<br/>ram:0x2f1100<br/>inputs 0x2f1200:8"]
F0_V1 -.->|call effect / return state / may / &#40;target&#40;copy_relay_wrapper@ram:3084544&#41; &amp;&amp; target&#40;copy_relay_leaf@ram:3084800&#41;&#41;| F0_O1
F1_O1 -.->|call effect / return state / may / &#40;target&#40;copy_relay_wrapper@ram:3084544&#41; &amp;&amp; target&#40;copy_relay_leaf@ram:3084800&#41;&#41;| F2_V1
F2_O1 -->|value / def-use / must / &#40;target&#40;copy_relay_wrapper@ram:3084544&#41; &amp;&amp; target&#40;copy_relay_leaf@ram:3084800&#41;&#41; / call chain copy_relay_caller@ram:3084288/g:3/call:3084288:0 -&gt; copy_relay_wrapper@ram:3084544/g:2/call:3084544:0| F2_V2
F2_V1 -->|value / def-use / must / &#40;target&#40;copy_relay_wrapper@ram:3084544&#41; &amp;&amp; target&#40;copy_relay_leaf@ram:3084800&#41;&#41; / call chain copy_relay_caller@ram:3084288/g:3/call:3084288:0 -&gt; copy_relay_wrapper@ram:3084544/g:2/call:3084544:0| F2_O1
F0_O1 -.->|call effect / return state / may / &#40;target&#40;copy_relay_wrapper@ram:3084544&#41; &amp;&amp; target&#40;copy_relay_leaf@ram:3084800&#41;&#41;| F1_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("copy_relay_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["copy_relay_caller / V2 SSA output<br/>u_2f1020:8<br/>def O2"])
F0_O2["copy_relay_caller / O2 COPY<br/>ram:0x2f1001<br/>writes u_2f1020:8<br/>inputs RAX"]
F0_V1 -->|value / def-use / must| F0_O2
F0_O2 -->|value / def-use / must| F0_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
