# Global DFG Integration Report: OneCallsiteRetainsTwoGuardedInputAlternatives

Two mutually exclusive RCX definitions reach one callsite. The call-input result preserves both values and the disjunction of their path guards, while forward slices keep each source separate.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["guarded_shared_callsite<br/>ram:0x15000"])
CALL_F1(["guarded_shared_callee<br/>ram:0x15100"])
CALL_F0 -->|O5 at ram:0x15004 / direct| CALL_F1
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
| guarded_shared_callsite | none | no | none |
| guarded_shared_callee | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| guarded_shared_callsite | ram:0x15000 | 5 | 6 | 9 | 1 | 0 | yes |
| guarded_shared_callee | ram:0x15100 | 1 | 2 | 3 | 0 | 0 | yes |

## Query observations

- resolve_call_input returns both guarded RCX sources at the single callsite.
- The joined call guard contains both exact branch predicates, and traversal from either definition excludes the sibling definition.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| guarded_shared_callsite -> guarded_shared_callee | guarded_shared_callee | `RCX_input` | No direct callee LOAD supplied | guarded_shared_callsite SSA output V2 (`RCX_input`): local SSA value when `((true && register:128:1 != 0) \|\| (true && register:128:1 == 0))`<br/>guarded_shared_callsite SSA output V1 (`RCX_input`): local SSA value when `((true && register:128:1 != 0) \|\| (true && register:128:1 == 0))` | No exact caller STORE in query provenance | complete |

## Function guarded_shared_callsite

Entry: ram:0x15000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t guarded_shared_callsite(bool alternate) {
    const uint64_t input = alternate ? 0x222200 : 0x111100;
    return guarded_shared_callee(input);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x15000 | 0 | CBRANCH | — | 0x15003:8, alternate_condition |
| ram:0x15001 | 0 | COPY | RCX_input | 0x111100:8 |
| ram:0x15002 | 0 | BRANCH | — | 0x15004:8 |
| ram:0x15003 | 0 | COPY | RCX_input | 0x222200:8 |
| ram:0x15004 | 0 | CALL | — | 0x15100:8 |
| ram:0x15005 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x15000 … ram:0x15000\nops=1"]
F0_B2["B2\nram:0x15001 … ram:0x15002\nops=2"]
F0_B3["B3\nram:0x15003 … ram:0x15003\nops=1"]
F0_B4["B4\nram:0x15004 … ram:0x15004\nops=1"]
F0_B5["B5\nram:0x15005 … ram:0x15005\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 unconditional / in-slot 0| F0_B4
F0_B3 -->|e5 unconditional / in-slot 1| F0_B4
F0_B4 -->|e6 unconditional / in-slot 0| F0_B5
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | alternate_condition != 0 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | alternate_condition == 0 | no |
| e4 | B2 | 0 | B4 | 0 | unconditional | true | no |
| e5 | B3 | 0 | B4 | 1 | unconditional | true | no |
| e6 | B4 | 0 | B5 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 SSA output\nRCX_input"]
F0_V2["V2 SSA output\nRCX_input"]
F0_V3["V3 constant\n0x15003:8\n0x15003"]
class F0_V3 constantValue;
F0_V4["V4 local entry\nalternate_condition"]
class F0_V4 entryPoint;
F0_V5["V5 constant\n0x111100:8\n0x111100"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x15004:8\n0x15004"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x222200:8\n0x222200"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x15100:8\n0x15100"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x0:8\n0x0"]
class F0_V9 constantValue;
F0_O1["O1 CBRANCH\nB1"]
F0_O2["O2 COPY\nB2"]
F0_O3["O3 BRANCH\nB2"]
F0_O4["O4 COPY\nB3"]
F0_O5["O5 CALL\nB4"]
F0_O6["O6 RETURN\nB5"]
F0_V3 -->|input 0| F0_O1
F0_V4 -->|input 1| F0_O1
F0_V5 -->|input 0| F0_O2
F0_O2 -->|writes RCX_input| F0_V1
F0_V6 -->|input 0| F0_O3
F0_V7 -->|input 0| F0_O4
F0_O4 -->|writes RCX_input| F0_V2
F0_V8 -->|input 0| F0_O5
F0_V9 -->|input 0| F0_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x15000 + 0 | CBRANCH | V3, V4 | — | true | exact under CFG |
| O2 | B2 | ram:0x15001 + 0 | COPY | V5 | V1 | (true && alternate_condition == 0) | exact under CFG |
| O3 | B2 | ram:0x15002 + 0 | BRANCH | V6 | — | (true && alternate_condition == 0) | exact under CFG |
| O4 | B3 | ram:0x15003 + 0 | COPY | V7 | V2 | (true && alternate_condition != 0) | exact under CFG |
| O5 | B4 | ram:0x15004 + 0 | CALL | V8 | — | ((true && alternate_condition != 0) \|\| (true && alternate_condition == 0)) | exact under CFG |
| O6 | B5 | ram:0x15005 + 0 | RETURN | V9 | — | ((true && alternate_condition != 0) \|\| (true && alternate_condition == 0)) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RCX_input | O2 | — |  | yes |
| V2 | SSA output | RCX_input | O4 | — |  | yes |
| V3 | constant | 0x15003:8 | — | 0x15003 |  | yes |
| V4 | local entry | alternate_condition | — | — |  | yes |
| V5 | constant | 0x111100:8 | — | 0x111100 |  | yes |
| V6 | constant | 0x15004:8 | — | 0x15004 |  | yes |
| V7 | constant | 0x222200:8 | — | 0x222200 |  | yes |
| V8 | constant | 0x15100:8 | — | 0x15100 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| alternate_condition (register offset 0x80, 1 byte) | O1 CBRANCH input[1] | V4 | alternate_condition (register offset 0x80, 1 byte) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX_input (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| alternate_condition (register offset 0x80, 1 byte) | must read | Single byte-level fact |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| guarded_shared_callsite@ram:86016/g:2/call:86020:0 | 0 | O5 | V8 | 0x15100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function guarded_shared_callee

Entry: ram:0x15100; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t guarded_shared_callee(uint64_t input) {
    return input;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x15100 | 0 | COPY | RAX_return | RCX_input |
| ram:0x15101 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x15100 … ram:0x15101\nops=2"]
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
F1_V1["V1 SSA output\nRAX_return"]
F1_V2["V2 local entry\nRCX_input"]
class F1_V2 entryPoint;
F1_V3["V3 constant\n0x0:8\n0x0"]
class F1_V3 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 RETURN\nB1"]
F1_V2 -->|input 0| F1_O1
F1_O1 -->|writes RAX_return| F1_V1
F1_V3 -->|input 0| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x15100 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x15101 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX_return | O1 | — |  | yes |
| V2 | local entry | RCX_input | — | — |  | yes |
| V3 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX_input (register offset 0x8, 8 bytes) | O1 COPY input[0] | V2 | RCX_input (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX_return (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX_input (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: guarded_shared_callsite / V1 SSA output / RCX_input

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("guarded_shared_callsite / V1 SSA output<br/>RCX_input<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V5(["guarded_shared_callsite / V5 constant<br/>0x111100:8<br/>0x111100"])
class F0_V5 constantValue;
F0_O2["guarded_shared_callsite / O2 COPY<br/>ram:0x15001<br/>writes RCX_input<br/>inputs 0x111100:8"]
F0_O2 -->|value / def-use / must| F0_V5
F0_V1 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **16**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["guarded_shared_callee / V1 SSA output<br/>RAX_return<br/>def O1"])
F1_V2(["guarded_shared_callee / V2 local entry<br/>RCX_input"])
class F1_V2 entryPoint;
F1_O1["guarded_shared_callee / O1 COPY<br/>ram:0x15100<br/>writes RAX_return<br/>inputs RCX_input"]
F0_V1(("guarded_shared_callsite / V1 SSA output<br/>RCX_input<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F1_V2 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:128:1 != 0&#41; &#124;&#124; &#40;true &amp;&amp; register:128:1 == 0&#41;&#41; / call chain guarded_shared_callsite@ram:86016/g:2/call:86020:0| F1_O1
F1_O1 -->|value / def-use / must / &#40;&#40;true &amp;&amp; register:128:1 != 0&#41; &#124;&#124; &#40;true &amp;&amp; register:128:1 == 0&#41;&#41; / call chain guarded_shared_callsite@ram:86016/g:2/call:86020:0| F1_V1
F0_V1 -.->|call input / may / &#40;&#40;true &amp;&amp; register:128:1 != 0&#41; &#124;&#124; &#40;true &amp;&amp; register:128:1 == 0&#41;&#41; / call chain guarded_shared_callsite@ram:86016/g:2/call:86020:0| F1_V2
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

