# Global DFG Integration Report: RecursiveReturnValueTransformRejectsGroundedRelayFixedPoint

The function returns 0x41 on its base route, but adds one to RAX after the recursive call on the other route. This computed post-call operation is not an identity relay, so the grounded recursive-return accelerator must decline and retain the ordinary computed DFG value.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["computed_recursive_return<br/>ram:0x2f2000"])
CALL_F1(["computed_recursive_return_caller<br/>ram:0x2f2100"])
CALL_F0 -->|O3 at ram:0x2f2002 / direct| CALL_F0
CALL_F1 -->|O1 at ram:0x2f2100 / direct| CALL_F0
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
| computed_recursive_return | none | no | none |
| computed_recursive_return_caller | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| computed_recursive_return | ram:0x2f2000 | 4 | 7 | 10 | 1 | 0 | yes |
| computed_recursive_return_caller | ram:0x2f2100 | 2 | 2 | 2 | 1 | 0 | yes |

## Query observations

- The post-call INT_ADD writes RAX and therefore falls outside the exact recursive relay proof.
- The ordinary resolution retains the computed INT_ADD output as a symbolic value rather than substituting the base constant.
- The independent 0x41 base definition remains a separate grounded alternative.
- Backward traversal from the computed return follows its actual inputs; no exact-copy relation is introduced.
- The canonical traversal keeps its explicit recursive budget frontier because the query-time fixed-point proof declined.
- `resolve_call_output` selected symbolic return producer V3 from O4 at ram:0x2f2003; producer selection is complete, while its backward DFG traversal remains partial at the recursive dependency.

## Function computed_recursive_return

Entry: ram:0x2f2000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t computed_recursive_return(uint64_t value) {
    if (value == 0U) {
        return UINT64_C(0x41);
    }
    return computed_recursive_return(value) + 1U;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f2000 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2f2001 | 0 | CBRANCH | — | 0x2f2005:8, u_20:1 |
| ram:0x2f2002 | 0 | CALL | — | 0x2f2000:8 |
| ram:0x2f2003 | 0 | INT_ADD | RAX | RAX, 0x1:8 |
| ram:0x2f2004 | 0 | RETURN | — | 0x0:8 |
| ram:0x2f2005 | 0 | COPY | RAX | 0x41:8 |
| ram:0x2f2006 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x2f2000 … ram:0x2f2001\nops=2"]
F0_B2["B2\nram:0x2f2002 … ram:0x2f2002\nops=1"]
F0_B3["B3\nram:0x2f2003 … ram:0x2f2004\nops=2"]
F0_B4["B4\nram:0x2f2005 … ram:0x2f2006\nops=2"]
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
F0_V1["V1 call effect\nRAX"]
F0_V3["V3 SSA output\nRAX"]
F0_V4["V4 SSA output\nRAX"]
F0_V5["V5 local entry\nRCX"]
class F0_V5 entryPoint;
F0_V6["V6 constant\n0x0:8\n0x0"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x2f2005:8\n0x2f2005"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x2f2000:8\n0x2f2000"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x1:8\n0x1"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x41:8\n0x41"]
class F0_V10 constantValue;
F0_O1["O1 INT_EQUAL\nB1"]
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 CALL\nB2"]
F0_O4["O4 INT_ADD\nB3"]
F0_O5["O5 RETURN\nB3"]
F0_O6["O6 COPY\nB4"]
F0_O7["O7 RETURN\nB4"]
F0_V5 -->|input 0| F0_O1
F0_V6 -->|input 1| F0_O1
F0_V7 -->|input 0| F0_O2
F0_O1 -->|writes u_20:1 / input 1| F0_O2
F0_V8 -->|input 0| F0_O3
F0_V1 -->|input 0| F0_O4
F0_V9 -->|input 1| F0_O4
F0_O4 -->|writes RAX| F0_V3
F0_V6 -->|input 0| F0_O5
F0_V10 -->|input 0| F0_O6
F0_O6 -->|writes RAX| F0_V4
F0_V6 -->|input 0| F0_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f2000 + 0 | INT_EQUAL | V5, V6 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x2f2001 + 0 | CBRANCH | V7, V2 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f2002 + 0 | CALL | V8 | — | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B3 | ram:0x2f2003 + 0 | INT_ADD | V1, V9 | V3 | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0x2f2004 + 0 | RETURN | V6 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B4 | ram:0x2f2005 + 0 | COPY | V10 | V4 | (true && RCX == 0x0:8) | exact under CFG |
| O7 | B4 | ram:0x2f2006 + 0 | RETURN | V6 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O3 | — |  | yes |
| V2 | SSA output | u_20:1 | O1 | — |  | yes |
| V3 | SSA output | RAX | O4 | — |  | yes |
| V4 | SSA output | RAX | O6 | — |  | yes |
| V5 | local entry | RCX | — | — |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
| V7 | constant | 0x2f2005:8 | — | 0x2f2005 |  | yes |
| V8 | constant | 0x2f2000:8 | — | 0x2f2000 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x41:8 | — | 0x41 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V2 | u_20:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| computed_recursive_return@ram:3088384/g:1/call:3088386:0 | 0 | O3 | V8 | 0x2f2000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function computed_recursive_return_caller

Entry: ram:0x2f2100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t caller(void) {
    return computed_recursive_return(unknown_input);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f2100 | 0 | CALL | — | 0x2f2000:8 |
| ram:0x2f2101 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x2f2100 … ram:0x2f2100\nops=1"]
F1_B2["B2\nram:0x2f2101 … ram:0x2f2101\nops=1"]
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
F1_V1["V1 constant\n0x2f2000:8\n0x2f2000"]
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
| O1 | B1 | ram:0x2f2100 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f2101 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x2f2000:8 | — | 0x2f2000 |  | yes |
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
| computed_recursive_return_caller@ram:3088640/g:2/call:3088640:0 | 0 | O1 | V1 | 0x2f2000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: computed_recursive_return / V3 SSA output / RAX

#### Backward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **60**; nodes: **7**; edges: **59**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["computed_recursive_return / V1 call effect<br/>RAX<br/>def O3"])
F0_V3(("computed_recursive_return / V3 SSA output<br/>RAX<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V4(["computed_recursive_return / V4 SSA output<br/>RAX<br/>def O6"])
F0_V9(["computed_recursive_return / V9 constant<br/>0x1:8<br/>0x1"])
class F0_V9 constantValue;
F0_V10(["computed_recursive_return / V10 constant<br/>0x41:8<br/>0x41"])
class F0_V10 constantValue;
F0_O4["computed_recursive_return / O4 INT_ADD<br/>ram:0x2f2003<br/>writes RAX<br/>inputs RAX, 0x1:8"]
F0_O6["computed_recursive_return / O6 COPY<br/>ram:0x2f2005<br/>writes RAX<br/>inputs 0x41:8"]
F0_O4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V1
F0_O4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V1
F0_O4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V1
F0_O4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V1
F0_O4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V1
F0_O4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V1
F0_O4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V1
F0_O4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V1
F0_O4 -->|value / def-use / must| F0_V1
F0_V1 -.->|call effect / return state / may / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V3
F0_V1 -.->|call effect / return state / may / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V3
F0_V1 -.->|call effect / return state / may / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V3
F0_V1 -.->|call effect / return state / may / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V3
F0_V1 -.->|call effect / return state / may / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V3
F0_V1 -.->|call effect / return state / may / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V3
F0_V1 -.->|call effect / return state / may / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V3
F0_V1 -.->|call effect / return state / may / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V3
F0_V1 -.->|call effect / return state / may / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V4
F0_V1 -.->|call effect / return state / may / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V4
F0_V1 -.->|call effect / return state / may / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V4
F0_V1 -.->|call effect / return state / may / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V4
F0_V1 -.->|call effect / return state / may / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V4
F0_V1 -.->|call effect / return state / may / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V4
F0_V1 -.->|call effect / return state / may / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V4
F0_V1 -.->|call effect / return state / may / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V4
F0_O4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V9
F0_O4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V9
F0_O4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V9
F0_O4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V9
F0_O4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V9
F0_O4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V9
F0_O4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V9
F0_O4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V9
F0_O4 -->|value / def-use / must| F0_V9
F0_O6 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V10
F0_O6 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V10
F0_O6 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V10
F0_O6 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V10
F0_O6 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V10
F0_O6 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V10
F0_O6 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V10
F0_O6 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_V10
F0_V3 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_O4
F0_V3 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_O4
F0_V3 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_O4
F0_V3 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_O4
F0_V3 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_O4
F0_V3 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_O4
F0_V3 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_O4
F0_V3 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_O4
F0_V3 -->|value / def-use / must| F0_O4
F0_V4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_O6
F0_V4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_O6
F0_V4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_O6
F0_V4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_O6
F0_V4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_O6
F0_V4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_O6
F0_V4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0 -&gt; computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_O6
F0_V4 -->|value / def-use / must / &#40;target&#40;computed_recursive_return@ram:3088384&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_recursive_return@ram:3088384/g:1/call:3088386:0| F0_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_budget<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `visited_state_budget`; traversed states: **4096**; nodes: **3**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["computed_recursive_return / V1 call effect<br/>RAX<br/>def O3"])
F0_V3(("computed_recursive_return / V3 SSA output<br/>RAX<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_O4["computed_recursive_return / O4 INT_ADD<br/>ram:0x2f2003<br/>writes RAX<br/>inputs RAX, 0x1:8"]
F0_V1 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41;| F0_O4
F0_V3 -.->|call effect / return state / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41;| F0_V1
F0_O4 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41;| F0_V3
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: visited_state_budget<br/>node: computed_recursive_return / V1 call effect<br/>RAX<br/>def O3<br/>guard: &#40;true &amp;&amp; register:8:8 != 0x0:8&#41;<br/>certainty: unknown"}}
F0_V1 -.->|incomplete frontier| F0_V3_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_FORWARD_FRONTIER_0 traversalFrontier;
```
