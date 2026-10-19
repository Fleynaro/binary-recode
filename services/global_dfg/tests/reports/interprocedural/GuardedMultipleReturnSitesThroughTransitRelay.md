# Global DFG Integration Report: GuardedMultipleReturnSitesThroughTransitRelay

A transit relay calls one leaf, then uses RCX to choose between two RETURN sites that forward the same implicit RAX value.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["multiple_return_caller<br/>ram:0x2f5000"])
CALL_F1(["multiple_return_relay<br/>ram:0x2f5100"])
CALL_F2(["multiple_return_leaf<br/>ram:0x2f5200"])
CALL_F0 -->|O1 at ram:0x2f5000 / direct| CALL_F1
CALL_F1 -->|O3 at ram:0x2f5102 / direct| CALL_F2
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
| multiple_return_caller | none | no | none |
| multiple_return_relay | none | no | none |
| multiple_return_leaf | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| multiple_return_caller | ram:0x2f5000 | 2 | 3 | 4 | 1 | 0 | yes |
| multiple_return_relay | ram:0x2f5100 | 5 | 6 | 6 | 1 | 0 | yes |
| multiple_return_leaf | ram:0x2f5200 | 1 | 2 | 3 | 0 | 0 | yes |

## Query observations

- Both local RETURN sites forward the exact same concrete leaf RAX definition.
- The two RCX branch routes remain a disjunction on the summarized RAX result.
- The backward traversal reaches the leaf producer through the relay and caller call effects.
- The traversal is complete because this fixture has closed direct targets and an acyclic relay body.

## Function multiple_return_caller

Entry: ram:0x2f5000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t multiple_return_relay(uint64_t value);

void multiple_return_caller(uint64_t value) {
    uint64_t observed = multiple_return_relay(value);
    (void)observed;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f5000 | 0 | CALL | — | 0x2f5100:8 |
| ram:0x2f5001 | 0 | COPY | u_20:8 | RAX |
| ram:0x2f5002 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x2f5000 … ram:0x2f5000\nops=1"]
F0_B2["B2\nram:0x2f5001 … ram:0x2f5002\nops=2"]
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
F0_V2["V2 SSA output\nu_20:8"]
F0_V3["V3 constant\n0x2f5100:8\n0x2f5100"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x0:8\n0x0"]
class F0_V4 constantValue;
F0_O1["O1 CALL\nB1"]
F0_O2["O2 COPY\nB2"]
F0_O3["O3 RETURN\nB2"]
F0_V3 -->|input 0| F0_O1
F0_V1 -->|input 0| F0_O2
F0_O2 -->|writes u_20:8| F0_V2
F0_V4 -->|input 0| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f5000 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f5001 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x2f5002 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_20:8 | O2 | — |  | yes |
| V3 | constant | 0x2f5100:8 | — | 0x2f5100 |  | yes |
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
| multiple_return_caller@ram:3100672/g:3/call:3100672:0 | 0 | O1 | V3 | 0x2f5100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function multiple_return_relay

Entry: ram:0x2f5100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t multiple_return_leaf(void);

uint64_t multiple_return_relay(uint64_t value) {
    uint64_t saved_condition = value;
    uint64_t child_result = multiple_return_leaf();
    if (saved_condition != 0U) {
        return child_result;
    }
    return child_result;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f5100 | 0 | COPY | u_28:8 | RCX |
| ram:0x2f5101 | 0 | BRANCH | — | 0x2f5102:8 |
| ram:0x2f5102 | 0 | CALL | — | 0x2f5200:8 |
| ram:0x2f5103 | 0 | CBRANCH | — | 0x2f5105:8, u_28:8 |
| ram:0x2f5104 | 0 | RETURN | — | 0x0:8 |
| ram:0x2f5105 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x2f5100 … ram:0x2f5101\nops=2"]
F1_B2["B2\nram:0x2f5102 … ram:0x2f5102\nops=1"]
F1_B3["B3\nram:0x2f5103 … ram:0x2f5103\nops=1"]
F1_B4["B4\nram:0x2f5104 … ram:0x2f5104\nops=1"]
F1_B5["B5\nram:0x2f5105 … ram:0x2f5105\nops=1"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 unconditional / in-slot 0| F1_B2
F1_B2 -->|e3 unconditional / in-slot 0| F1_B3
F1_B3 -->|e4 taken / in-slot 0| F1_B5
F1_B3 -->|e5 fallthrough / in-slot 0| F1_B4
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
| e3 | B2 | 0 | B3 | 0 | unconditional | true | no |
| e4 | B3 | 0 | B5 | 0 | taken | RCX != 0 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | RCX == 0 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V2["V2 local entry\nRCX"]
class F1_V2 entryPoint;
F1_V3["V3 constant\n0x2f5102:8\n0x2f5102"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x2f5200:8\n0x2f5200"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x2f5105:8\n0x2f5105"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 BRANCH\nB1"]
F1_O3["O3 CALL\nB2"]
F1_O4["O4 CBRANCH\nB3"]
F1_O5["O5 RETURN\nB4"]
F1_O6["O6 RETURN\nB5"]
F1_V2 -->|input 0| F1_O1
F1_V3 -->|input 0| F1_O2
F1_V4 -->|input 0| F1_O3
F1_V5 -->|input 0| F1_O4
F1_O1 -->|writes u_28:8 / input 1| F1_O4
F1_V6 -->|input 0| F1_O5
F1_V6 -->|input 0| F1_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f5100 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f5101 + 0 | BRANCH | V3 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f5102 + 0 | CALL | V4 | — | true | exact under CFG |
| O4 | B3 | ram:0x2f5103 + 0 | CBRANCH | V5, V1 | — | true | exact under CFG |
| O5 | B4 | ram:0x2f5104 + 0 | RETURN | V6 | — | (true && RCX == 0) | exact under CFG |
| O6 | B5 | ram:0x2f5105 + 0 | RETURN | V6 | — | (true && RCX != 0) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_28:8 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x2f5102:8 | — | 0x2f5102 |  | yes |
| V4 | constant | 0x2f5200:8 | — | 0x2f5200 |  | yes |
| V5 | constant | 0x2f5105:8 | — | 0x2f5105 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V1 | u_28:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| multiple_return_relay@ram:3100928/g:2/call:3100930:0 | 0 | O3 | V4 | 0x2f5200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function multiple_return_leaf

Entry: ram:0x2f5200; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t multiple_return_leaf(uint64_t value) {
    return UINT64_C(0x91);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f5200 | 0 | COPY | RAX | 0x91:8 |
| ram:0x2f5201 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x2f5200 … ram:0x2f5201\nops=2"]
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
F2_V2["V2 constant\n0x91:8\n0x91"]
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
| O1 | B1 | ram:0x2f5200 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f5201 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | constant | 0x91:8 | — | 0x91 |  | yes |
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

### Traversal 1: multiple_return_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **7**; nodes: **6**; edges: **10**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("multiple_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_O1["multiple_return_caller / O1 CALL<br/>ram:0x2f5000<br/>inputs 0x2f5100:8"]
F2_V1(["multiple_return_leaf / V1 SSA output<br/>RAX<br/>def O1"])
F2_V2(["multiple_return_leaf / V2 constant<br/>0x91:8<br/>0x91"])
class F2_V2 constantValue;
F2_O1["multiple_return_leaf / O1 COPY<br/>ram:0x2f5200<br/>writes RAX<br/>inputs 0x91:8"]
F1_O3["multiple_return_relay / O3 CALL<br/>ram:0x2f5102<br/>inputs 0x2f5200:8"]
F0_V1 -.->|call effect / return state / may / &#40;target&#40;multiple_return_relay@ram:3100928&#41; &amp;&amp; register:8:8 != 0 &amp;&amp; target&#40;multiple_return_leaf@ram:3101184&#41;&#41;| F0_O1
F0_V1 -.->|call effect / return state / may / &#40;target&#40;multiple_return_relay@ram:3100928&#41; &amp;&amp; register:8:8 == 0 &amp;&amp; target&#40;multiple_return_leaf@ram:3101184&#41;&#41;| F0_O1
F1_O3 -.->|call effect / return state / may / &#40;target&#40;multiple_return_relay@ram:3100928&#41; &amp;&amp; register:8:8 != 0 &amp;&amp; target&#40;multiple_return_leaf@ram:3101184&#41;&#41;| F2_V1
F1_O3 -.->|call effect / return state / may / &#40;target&#40;multiple_return_relay@ram:3100928&#41; &amp;&amp; register:8:8 == 0 &amp;&amp; target&#40;multiple_return_leaf@ram:3101184&#41;&#41;| F2_V1
F2_O1 -->|value / def-use / must / &#40;target&#40;multiple_return_relay@ram:3100928&#41; &amp;&amp; register:8:8 != 0 &amp;&amp; target&#40;multiple_return_leaf@ram:3101184&#41;&#41; / call chain multiple_return_caller@ram:3100672/g:3/call:3100672:0 -&gt; multiple_return_relay@ram:3100928/g:2/call:3100930:0| F2_V2
F2_O1 -->|value / def-use / must / &#40;target&#40;multiple_return_relay@ram:3100928&#41; &amp;&amp; register:8:8 == 0 &amp;&amp; target&#40;multiple_return_leaf@ram:3101184&#41;&#41; / call chain multiple_return_caller@ram:3100672/g:3/call:3100672:0 -&gt; multiple_return_relay@ram:3100928/g:2/call:3100930:0| F2_V2
F2_V1 -->|value / def-use / must / &#40;target&#40;multiple_return_relay@ram:3100928&#41; &amp;&amp; register:8:8 != 0 &amp;&amp; target&#40;multiple_return_leaf@ram:3101184&#41;&#41; / call chain multiple_return_caller@ram:3100672/g:3/call:3100672:0 -&gt; multiple_return_relay@ram:3100928/g:2/call:3100930:0| F2_O1
F2_V1 -->|value / def-use / must / &#40;target&#40;multiple_return_relay@ram:3100928&#41; &amp;&amp; register:8:8 == 0 &amp;&amp; target&#40;multiple_return_leaf@ram:3101184&#41;&#41; / call chain multiple_return_caller@ram:3100672/g:3/call:3100672:0 -&gt; multiple_return_relay@ram:3100928/g:2/call:3100930:0| F2_O1
F0_O1 -.->|call effect / return state / may / &#40;target&#40;multiple_return_relay@ram:3100928&#41; &amp;&amp; register:8:8 != 0 &amp;&amp; target&#40;multiple_return_leaf@ram:3101184&#41;&#41;| F1_O3
F0_O1 -.->|call effect / return state / may / &#40;target&#40;multiple_return_relay@ram:3100928&#41; &amp;&amp; register:8:8 == 0 &amp;&amp; target&#40;multiple_return_leaf@ram:3101184&#41;&#41;| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("multiple_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["multiple_return_caller / V2 SSA output<br/>u_20:8<br/>def O2"])
F0_O2["multiple_return_caller / O2 COPY<br/>ram:0x2f5001<br/>writes u_20:8<br/>inputs RAX"]
F0_V1 -->|value / def-use / must| F0_O2
F0_O2 -->|value / def-use / must| F0_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

