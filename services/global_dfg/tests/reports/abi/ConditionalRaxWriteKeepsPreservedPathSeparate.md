# Global DFG Integration Report: ConditionalRaxWriteKeepsPreservedPathSeparate

A callee returns along two CFG exits: one writes RAX=0x2222 and one performs no RAX write. The caller's pre-call RAX=0x1111 remains a separate feasible path, or an explicit Unknown if preservation is unresolved.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["conditional_rax_caller<br/>ram:0x1d000"])
CALL_F1(["conditional_rax_callee<br/>ram:0x1d100"])
CALL_F0 -->|O3 at ram:0x1d002 / direct| CALL_F1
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
| conditional_rax_caller | none | no | none |
| conditional_rax_callee | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| conditional_rax_caller | ram:0x1d000 | 2 | 5 | 8 | 1 | 0 | yes |
| conditional_rax_callee | ram:0x1d100 | 3 | 4 | 5 | 0 | 0 | yes |

## Query observations

- The writing exit contributes 0x2222.
- The nonwriting exit is retained separately as caller preservation or a documented Unknown frontier.

## Function conditional_rax_caller

Entry: ram:0x1d000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t conditional_rax_caller(void) {
    uint64_t old = 0x1111;
    return conditional_rax_callee(1);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1d000 | 0 | COPY | RAX | 0x1111:8 |
| ram:0x1d001 | 0 | COPY | RCX | 0x1:8 |
| ram:0x1d002 | 0 | CALL | — | 0x1d100:8 |
| ram:0x1d003 | 0 | COPY | u_20:8 | RAX |
| ram:0x1d004 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x1d000 … ram:0x1d002\nops=3"]
F0_B2["B2\nram:0x1d003 … ram:0x1d004\nops=2"]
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
F0_V2["V2 SSA output\nRAX"]
F0_V3["V3 SSA output\nRCX"]
F0_V4["V4 SSA output\nu_20:8"]
F0_V5["V5 constant\n0x1111:8\n0x1111"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x1:8\n0x1"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x1d100:8\n0x1d100"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x0:8\n0x0"]
class F0_V8 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 COPY\nB1"]
F0_O3["O3 CALL\nB1"]
F0_O4["O4 COPY\nB2"]
F0_O5["O5 RETURN\nB2"]
F0_V5 -->|input 0| F0_O1
F0_O1 -->|writes RAX| F0_V2
F0_V6 -->|input 0| F0_O2
F0_O2 -->|writes RCX| F0_V3
F0_V7 -->|input 0| F0_O3
F0_V1 -->|input 0| F0_O4
F0_O4 -->|writes u_20:8| F0_V4
F0_V8 -->|input 0| F0_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1d000 + 0 | COPY | V5 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x1d001 + 0 | COPY | V6 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x1d002 + 0 | CALL | V7 | — | true | exact under CFG |
| O4 | B2 | ram:0x1d003 + 0 | COPY | V1 | V4 | true | exact under CFG |
| O5 | B2 | ram:0x1d004 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O3 | — |  | yes |
| V2 | SSA output | RAX | O1 | — |  | yes |
| V3 | SSA output | RCX | O2 | — |  | yes |
| V4 | SSA output | u_20:8 | O4 | — |  | yes |
| V5 | constant | 0x1111:8 | — | 0x1111 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x1d100:8 | — | 0x1d100 |  | yes |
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
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| conditional_rax_caller@ram:118784/g:2/call:118786:0 | 0 | O3 | V7 | 0x1d100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function conditional_rax_callee

Entry: ram:0x1d100; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t conditional_rax_callee(bool write) {
    if (write) return 0x2222;
    return old_rax;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1d100 | 0 | CBRANCH | — | 0x1d102:8, write_condition |
| ram:0x1d101 | 0 | RETURN | — | 0x0:8 |
| ram:0x1d102 | 0 | COPY | RAX | 0x2222:8 |
| ram:0x1d103 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x1d100 … ram:0x1d100\nops=1"]
F1_B2["B2\nram:0x1d101 … ram:0x1d101\nops=1"]
F1_B3["B3\nram:0x1d102 … ram:0x1d103\nops=2"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 taken / in-slot 0| F1_B3
F1_B1 -->|e3 fallthrough / in-slot 0| F1_B2
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | write_condition != 0 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | write_condition == 0 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V1["V1 SSA output\nRAX"]
F1_V2["V2 constant\n0x1d102:8\n0x1d102"]
class F1_V2 constantValue;
F1_V3["V3 local entry\nwrite_condition"]
class F1_V3 entryPoint;
F1_V4["V4 constant\n0x0:8\n0x0"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x2222:8\n0x2222"]
class F1_V5 constantValue;
F1_O1["O1 CBRANCH\nB1"]
F1_O2["O2 RETURN\nB2"]
F1_O3["O3 COPY\nB3"]
F1_O4["O4 RETURN\nB3"]
F1_V2 -->|input 0| F1_O1
F1_V3 -->|input 1| F1_O1
F1_V4 -->|input 0| F1_O2
F1_V5 -->|input 0| F1_O3
F1_O3 -->|writes RAX| F1_V1
F1_V4 -->|input 0| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1d100 + 0 | CBRANCH | V2, V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x1d101 + 0 | RETURN | V4 | — | (true && write_condition == 0) | exact under CFG |
| O3 | B3 | ram:0x1d102 + 0 | COPY | V5 | V1 | (true && write_condition != 0) | exact under CFG |
| O4 | B3 | ram:0x1d103 + 0 | RETURN | V4 | — | (true && write_condition != 0) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O3 | — |  | yes |
| V2 | constant | 0x1d102:8 | — | 0x1d102 |  | yes |
| V3 | local entry | write_condition | — | — |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
| V5 | constant | 0x2222:8 | — | 0x2222 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| write_condition (register offset 0x90, 1 byte) | O1 CBRANCH input[1] | V3 | write_condition (register offset 0x90, 1 byte) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| write_condition (register offset 0x90, 1 byte) | must read | Single byte-level fact |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: conditional_rax_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **8**; nodes: **8**; edges: **7**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["conditional_rax_callee / V1 SSA output<br/>RAX<br/>def O3"])
F1_V5(["conditional_rax_callee / V5 constant<br/>0x2222:8<br/>0x2222"])
class F1_V5 constantValue;
F1_O3["conditional_rax_callee / O3 COPY<br/>ram:0x1d102<br/>writes RAX<br/>inputs 0x2222:8"]
F0_V1(("conditional_rax_caller / V1 call effect<br/>RAX<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["conditional_rax_caller / V2 SSA output<br/>RAX<br/>def O1"])
F0_V5(["conditional_rax_caller / V5 constant<br/>0x1111:8<br/>0x1111"])
class F0_V5 constantValue;
F0_O1["conditional_rax_caller / O1 COPY<br/>ram:0x1d000<br/>writes RAX<br/>inputs 0x1111:8"]
F0_O3["conditional_rax_caller / O3 CALL<br/>ram:0x1d002<br/>inputs 0x1d100:8"]
F0_V1 -.->|call effect / return state / may / &#40;target&#40;conditional_rax_callee@ram:119040&#41; &amp;&amp; &#40;true &amp;&amp; register:144:1 != 0&#41;&#41; / call chain conditional_rax_caller@ram:118784/g:2/call:118786:0| F1_V1
F1_O3 -->|value / def-use / must / &#40;target&#40;conditional_rax_callee@ram:119040&#41; &amp;&amp; &#40;true &amp;&amp; register:144:1 != 0&#41;&#41; / call chain conditional_rax_caller@ram:118784/g:2/call:118786:0| F1_V5
F1_V1 -->|value / def-use / must / &#40;target&#40;conditional_rax_callee@ram:119040&#41; &amp;&amp; &#40;true &amp;&amp; register:144:1 != 0&#41;&#41; / call chain conditional_rax_caller@ram:118784/g:2/call:118786:0| F1_O3
F0_O3 -.->|call input / may / &#40;target&#40;conditional_rax_callee@ram:119040&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:144:1 == 0&#41; &amp;&amp; register:144:1 == 0&#41;&#41;| F0_V2
F0_O1 -->|value / def-use / must / &#40;target&#40;conditional_rax_callee@ram:119040&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:144:1 == 0&#41; &amp;&amp; register:144:1 == 0&#41;&#41;| F0_V5
F0_V2 -->|value / def-use / must / &#40;target&#40;conditional_rax_callee@ram:119040&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:144:1 == 0&#41; &amp;&amp; register:144:1 == 0&#41;&#41;| F0_O1
F0_V1 -.->|call effect / return state / may / &#40;target&#40;conditional_rax_callee@ram:119040&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:144:1 == 0&#41; &amp;&amp; register:144:1 == 0&#41;&#41; / call chain conditional_rax_caller@ram:118784/g:2/call:118786:0| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("conditional_rax_caller / V1 call effect<br/>RAX<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V4(["conditional_rax_caller / V4 SSA output<br/>u_20:8<br/>def O4"])
F0_O4["conditional_rax_caller / O4 COPY<br/>ram:0x1d003<br/>writes u_20:8<br/>inputs RAX"]
F0_V1 -->|value / def-use / must| F0_O4
F0_O4 -->|value / def-use / must| F0_V4
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
```

