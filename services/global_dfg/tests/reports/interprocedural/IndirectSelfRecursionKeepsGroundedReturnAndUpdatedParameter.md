# Global DFG Integration Report: IndirectSelfRecursionKeepsGroundedReturnAndUpdatedParameter

The function compares its one RCX parameter with zero, returns 0x42 on the base path, and otherwise decrements RCX before an indirect call. The test's closed query-time target overlay points that CALLIND back to the same function; the recursive return must retain both the grounded base value and an explicit cycle frontier.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["indirect_recursive_function<br/>ram:0x13400"])
CALL_F0 -->|O5 at ram:0x13404 / listed candidate| CALL_F0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| indirect_recursive_function | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| indirect_recursive_function | ram:0x13400 | 5 | 9 | 13 | 1 | 0 | yes |

## Query observations

- The recursive CALLIND has exactly one closed target supplied by the query-time overlay.
- The recursive call's RCX entry resolves to the exact COPY of the decremented parameter.
- Call-output resolution preserves the exact 0x42 RAX base return alongside a bounded Unknown cycle alternative.
- The base return guard belongs to the callee activation and is not conjoined with the caller's nonzero arm.
- Backward traversal reaches the base-return producer and forward traversal reaches the post-call RAX observation; both report the recursive frontier.

## Function indirect_recursive_function

Entry: ram:0x13400; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t indirect_recursive(uint64_t value) {
    if (value == 0U) {
        return UINT64_C(0x42);
    }
    --value;
    // A closed analysis-owned indirect target resolves this call back to indirect_recursive.
    return indirect_recursive(value);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13400 | 0 | INT_EQUAL | u_30:1 | RCX, 0x0:8 |
| ram:0x13401 | 0 | CBRANCH | — | 0x13407:8, u_30:1 |
| ram:0x13402 | 0 | INT_SUB | u_38:8 | RCX, 0x1:8 |
| ram:0x13403 | 0 | COPY | RCX | u_38:8 |
| ram:0x13404 | 0 | CALLIND | — | 0x13400:8 |
| ram:0x13405 | 0 | COPY | u_40:8 | RAX |
| ram:0x13406 | 0 | BRANCH | — | 0x13408:8 |
| ram:0x13407 | 0 | COPY | RAX | 0x42:8 |
| ram:0x13408 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x13400 … ram:0x13401\nops=2"]
F0_B2["B2\nram:0x13402 … ram:0x13404\nops=3"]
F0_B3["B3\nram:0x13405 … ram:0x13406\nops=2"]
F0_B4["B4\nram:0x13407 … ram:0x13407\nops=1"]
F0_B5["B5\nram:0x13408 … ram:0x13408\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B4
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 unconditional / in-slot 0| F0_B3
F0_B3 -->|e5 unconditional / in-slot 0| F0_B5
F0_B4 -->|e6 unconditional / in-slot 1| F0_B5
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
| e5 | B3 | 0 | B5 | 0 | unconditional | true | no |
| e6 | B4 | 0 | B5 | 1 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nRAX"]
F0_V4["V4 SSA output\nRCX"]
F0_V5["V5 SSA output\nu_40:8"]
F0_V6["V6 SSA output\nRAX"]
F0_V7["V7 local entry\nRCX"]
class F0_V7 entryPoint;
F0_V8["V8 constant\n0x0:8\n0x0"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x13407:8\n0x13407"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x1:8\n0x1"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x13400:8\n0x13400"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x13408:8\n0x13408"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x42:8\n0x42"]
class F0_V13 constantValue;
F0_O1["O1 INT_EQUAL\nB1"]
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 INT_SUB\nB2"]
F0_O4["O4 COPY\nB2"]
F0_O5["O5 CALLIND\nB2"]
F0_O6["O6 COPY\nB3"]
F0_O7["O7 BRANCH\nB3"]
F0_O8["O8 COPY\nB4"]
F0_O9["O9 RETURN\nB5"]
F0_V7 -->|input 0| F0_O1
F0_V8 -->|input 1| F0_O1
F0_V9 -->|input 0| F0_O2
F0_O1 -->|writes u_30:1 / input 1| F0_O2
F0_V7 -->|input 0| F0_O3
F0_V10 -->|input 1| F0_O3
F0_O3 -->|writes u_38:8 / input 0| F0_O4
F0_O4 -->|writes RCX| F0_V4
F0_V11 -->|input 0| F0_O5
F0_V1 -->|input 0| F0_O6
F0_O6 -->|writes u_40:8| F0_V5
F0_V12 -->|input 0| F0_O7
F0_V13 -->|input 0| F0_O8
F0_O8 -->|writes RAX| F0_V6
F0_V8 -->|input 0| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13400 + 0 | INT_EQUAL | V7, V8 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x13401 + 0 | CBRANCH | V9, V2 | — | true | exact under CFG |
| O3 | B2 | ram:0x13402 + 0 | INT_SUB | V7, V10 | V3 | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x13403 + 0 | COPY | V3 | V4 | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B2 | ram:0x13404 + 0 | CALLIND | V11 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B3 | ram:0x13405 + 0 | COPY | V1 | V5 | (true && RCX != 0x0:8) | exact under CFG |
| O7 | B3 | ram:0x13406 + 0 | BRANCH | V12 | — | (true && RCX != 0x0:8) | exact under CFG |
| O8 | B4 | ram:0x13407 + 0 | COPY | V13 | V6 | (true && RCX == 0x0:8) | exact under CFG |
| O9 | B5 | ram:0x13408 + 0 | RETURN | V8 | — | ((true && RCX != 0x0:8) \|\| (true && RCX == 0x0:8)) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O5 | — |  | yes |
| V2 | SSA output | u_30:1 | O1 | — |  | yes |
| V3 | SSA output | u_38:8 | O3 | — |  | yes |
| V4 | SSA output | RCX | O4 | — |  | yes |
| V5 | SSA output | u_40:8 | O6 | — |  | yes |
| V6 | SSA output | RAX | O8 | — |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | constant | 0x0:8 | — | 0x0 |  | yes |
| V9 | constant | 0x13407:8 | — | 0x13407 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x13400:8 | — | 0x13400 |  | yes |
| V12 | constant | 0x13408:8 | — | 0x13408 |  | yes |
| V13 | constant | 0x42:8 | — | 0x42 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V2 | u_30:1 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_SUB input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 COPY input[0] | V3 | u_38:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| indirect_recursive_function@ram:78848/g:1/call:78852:0 | 1 | O5 | V11 | 0x13400 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: indirect_recursive_function / V1 call effect / RAX

#### Backward traversal

Completeness: **partial**; reason: `call_depth_or_cycle`; traversed states: **7**; nodes: **4**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("indirect_recursive_function / V1 call effect<br/>RAX<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V6(["indirect_recursive_function / V6 SSA output<br/>RAX<br/>def O8"])
F0_V13(["indirect_recursive_function / V13 constant<br/>0x42:8<br/>0x42"])
class F0_V13 constantValue;
F0_O8["indirect_recursive_function / O8 COPY<br/>ram:0x13407<br/>writes RAX<br/>inputs 0x42:8"]
F0_V1 -.->|call effect / return state / may / &#40;target&#40;indirect_recursive_function@ram:78848&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41; &amp;&amp; register:8:8 == 0x0:8 &amp;&amp; register:8:8 != 0x0:8&#41; / call chain indirect_recursive_function@ram:78848/g:1/call:78852:0| F0_V6
F0_V1 -.->|call effect / return state / may / &#40;target&#40;indirect_recursive_function@ram:78848&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41;&#41; / call chain indirect_recursive_function@ram:78848/g:1/call:78852:0| F0_V6
F0_O8 -->|value / def-use / must / &#40;target&#40;indirect_recursive_function@ram:78848&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41; &amp;&amp; register:8:8 == 0x0:8 &amp;&amp; register:8:8 != 0x0:8&#41; / call chain indirect_recursive_function@ram:78848/g:1/call:78852:0| F0_V13
F0_O8 -->|value / def-use / must / &#40;target&#40;indirect_recursive_function@ram:78848&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41;&#41; / call chain indirect_recursive_function@ram:78848/g:1/call:78852:0| F0_V13
F0_V6 -->|value / def-use / must / &#40;target&#40;indirect_recursive_function@ram:78848&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41; &amp;&amp; register:8:8 == 0x0:8 &amp;&amp; register:8:8 != 0x0:8&#41; / call chain indirect_recursive_function@ram:78848/g:1/call:78852:0| F0_O8
F0_V6 -->|value / def-use / must / &#40;target&#40;indirect_recursive_function@ram:78848&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41;&#41; / call chain indirect_recursive_function@ram:78848/g:1/call:78852:0| F0_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_or_cycle<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `call_depth_or_cycle`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("indirect_recursive_function / V1 call effect<br/>RAX<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V5(["indirect_recursive_function / V5 SSA output<br/>u_40:8<br/>def O6"])
F0_O6["indirect_recursive_function / O6 COPY<br/>ram:0x13405<br/>writes u_40:8<br/>inputs RAX"]
F0_V1 -->|value / def-use / must| F0_O6
F0_O6 -->|value / def-use / must| F0_V5
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_or_cycle<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_FORWARD_FRONTIER_0 traversalFrontier;
```
