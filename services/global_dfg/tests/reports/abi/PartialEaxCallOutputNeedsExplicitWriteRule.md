# Global DFG Integration Report: PartialEaxCallOutputNeedsExplicitWriteRule

A modeled x64 zero-extension rule composes a four-byte EAX write into a complete RAX call result. The otherwise identical callee without that rule retains an unknown upper-half alternative and cannot reuse the caller's stale RAX value.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["eax_zero_extend_callee<br/>ram:0x16000"])
CALL_F1(["eax_unspecified_callee<br/>ram:0x16100"])
CALL_F2(["partial_eax_call_output<br/>ram:0x16200"])
CALL_F2 -->|O2 at ram:0x16201 / direct| CALL_F0
CALL_F2 -->|O4 at ram:0x16203 / direct| CALL_F1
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
| eax_zero_extend_callee | x64_explicit_eax_zero_extension | no | EAX -> RAX (zero extend high bits) |
| eax_unspecified_callee | none | no | none |
| partial_eax_call_output | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| eax_zero_extend_callee | ram:0x16000 | 1 | 3 | 5 | 0 | 0 | yes |
| eax_unspecified_callee | ram:0x16100 | 1 | 3 | 5 | 0 | 0 | yes |
| partial_eax_call_output | ram:0x16200 | 3 | 5 | 6 | 2 | 0 | yes |

## Query observations

- The explicit callee profile maps EAX writes to a zero-extended full RAX value.
- Without an EAX write rule, the upper RAX bytes remain unknown and the caller's pre-call seed is not reported as an exact result.

## Function eax_zero_extend_callee

Entry: ram:0x16000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t eax_zero_extend_callee(void) {
    const uint32_t low_result = 0xa1b2c3d4;
    return (uint64_t)low_result;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x16000 | 0 | COPY | EAX | 0xa1b2c3d4:4 |
| ram:0x16001 | 0 | COPY | u_40:8 | RAX |
| ram:0x16002 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x16000 … ram:0x16002\nops=3"]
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
F0_V2["V2 SSA output\nu_40:8"]
F0_V3["V3 constant\n0xa1b2c3d4:4\n0xa1b2c3d4"]
class F0_V3 constantValue;
F0_V4["V4 register composition\nRAX"]
F0_V5["V5 constant\n0x0:8\n0x0"]
class F0_V5 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 COPY\nB1"]
F0_O3["O3 RETURN\nB1"]
F0_V3 -->|input 0| F0_O1
F0_V4 -->|input 0| F0_O2
F0_O2 -->|writes u_40:8| F0_V2
F0_V5 -->|input 0| F0_O3
F0_O1 -->|writes EAX / newly written bits| F0_V4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x16000 + 0 | COPY | V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x16001 + 0 | COPY | V4 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x16002 + 0 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | EAX | O1 | — |  | yes |
| V2 | SSA output | u_40:8 | O2 | — |  | yes |
| V3 | constant | 0xa1b2c3d4:4 | — | 0xa1b2c3d4 |  | yes |
| V4 | register composition | RAX | O1 | — | V1; write EAX; zero extend high bits | yes |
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
| EAX (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RAX (register offset 0x0, 8 bytes) | proven no | Exact tracked range |
| RAX slice at byte +4 (register offset 0x4, 4 bytes) | proven no | 4 adjacent byte-level facts |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function eax_unspecified_callee

Entry: ram:0x16100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t eax_unspecified_callee(void) {
    const uint32_t low_result = 0xa1b2c3d4;
    return observe_full_RAX_after_partial_write(low_result);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x16100 | 0 | COPY | EAX | 0xa1b2c3d4:4 |
| ram:0x16101 | 0 | COPY | u_48:8 | RAX |
| ram:0x16102 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x16100 … ram:0x16102\nops=3"]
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
F1_V1["V1 SSA output\nEAX"]
F1_V2["V2 SSA output\nu_48:8"]
F1_V3["V3 constant\n0xa1b2c3d4:4\n0xa1b2c3d4"]
class F1_V3 constantValue;
F1_V4["V4 unknown\nRAX"]
F1_V5["V5 constant\n0x0:8\n0x0"]
class F1_V5 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 COPY\nB1"]
F1_O3["O3 RETURN\nB1"]
F1_V3 -->|input 0| F1_O1
F1_O1 -->|writes EAX| F1_V1
F1_V4 -->|input 0| F1_O2
F1_O2 -->|writes u_48:8| F1_V2
F1_V5 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x16100 + 0 | COPY | V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x16101 + 0 | COPY | V4 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x16102 + 0 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | EAX | O1 | — |  | yes |
| V2 | SSA output | u_48:8 | O2 | — |  | yes |
| V3 | constant | 0xa1b2c3d4:4 | — | 0xa1b2c3d4 |  | yes |
| V4 | unknown | RAX | — | — |  | yes |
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
| EAX (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RAX (register offset 0x0, 8 bytes) | proven no | Exact tracked range |
| RAX slice at byte +4 (register offset 0x4, 4 bytes) | proven no | 4 adjacent byte-level facts |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function partial_eax_call_output

Entry: ram:0x16200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void partial_eax_call_output(void) {
    RAX = 0x1122334455667788;
    eax_zero_extend_callee();
    RAX = 0x1122334455667788;
    eax_unspecified_callee();
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x16200 | 0 | COPY | RAX | 0x1122334455667788:8 |
| ram:0x16201 | 0 | CALL | — | 0x16000:8 |
| ram:0x16202 | 0 | COPY | RAX | 0x1122334455667788:8 |
| ram:0x16203 | 0 | CALL | — | 0x16100:8 |
| ram:0x16204 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x16200 … ram:0x16201\nops=2"]
F2_B2["B2\nram:0x16202 … ram:0x16203\nops=2"]
F2_B3["B3\nram:0x16204 … ram:0x16204\nops=1"]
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
F2_V1["V1 SSA output\nRAX"]
F2_V2["V2 SSA output\nRAX"]
F2_V3["V3 constant\n0x1122334455667788:8\n0x1122334455667788"]
class F2_V3 constantValue;
F2_V4["V4 constant\n0x16000:8\n0x16000"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x16100:8\n0x16100"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x0:8\n0x0"]
class F2_V6 constantValue;
F2_O1["O1 COPY\nB1"]
F2_O2["O2 CALL\nB1"]
F2_O3["O3 COPY\nB2"]
F2_O4["O4 CALL\nB2"]
F2_O5["O5 RETURN\nB3"]
F2_V3 -->|input 0| F2_O1
F2_O1 -->|writes RAX| F2_V1
F2_V4 -->|input 0| F2_O2
F2_V3 -->|input 0| F2_O3
F2_O3 -->|writes RAX| F2_V2
F2_V5 -->|input 0| F2_O4
F2_V6 -->|input 0| F2_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x16200 + 0 | COPY | V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x16201 + 0 | CALL | V4 | — | true | exact under CFG |
| O3 | B2 | ram:0x16202 + 0 | COPY | V3 | V2 | true | exact under CFG |
| O4 | B2 | ram:0x16203 + 0 | CALL | V5 | — | true | exact under CFG |
| O5 | B3 | ram:0x16204 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | SSA output | RAX | O3 | — |  | yes |
| V3 | constant | 0x1122334455667788:8 | — | 0x1122334455667788 |  | yes |
| V4 | constant | 0x16000:8 | — | 0x16000 |  | yes |
| V5 | constant | 0x16100:8 | — | 0x16100 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| EAX (register offset 0x0, 4 bytes) | proven no | 4 adjacent byte-level facts |
| RAX (register offset 0x0, 8 bytes) | proven no | Exact tracked range |
| RAX slice at byte +4 (register offset 0x4, 4 bytes) | proven no | 4 adjacent byte-level facts |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| partial_eax_call_output@ram:90624/g:3/call:90625:0 | 0 | O2 | V4 | 0x16000 | virtual target/effect relation resolved at query time |
| partial_eax_call_output@ram:90624/g:3/call:90627:0 | 0 | O4 | V5 | 0x16100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: eax_zero_extend_callee / V4 register composition / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["eax_zero_extend_callee / V1 SSA output<br/>EAX<br/>def O1"])
F0_V3(["eax_zero_extend_callee / V3 constant<br/>0xa1b2c3d4:4<br/>0xa1b2c3d4"])
class F0_V3 constantValue;
F0_V4(("eax_zero_extend_callee / V4 register composition<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_O1["eax_zero_extend_callee / O1 COPY<br/>ram:0x16000<br/>writes EAX<br/>inputs 0xa1b2c3d4:4"]
F0_V4 -->|value / def-use / must| F0_V1
F0_O1 -->|value / def-use / must| F0_V3
F0_V1 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **partial**; reason: `candidate_may_modify_storage`; traversed states: **7**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["eax_zero_extend_callee / V2 SSA output<br/>u_40:8<br/>def O2"])
F0_V4(("eax_zero_extend_callee / V4 register composition<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_O2["eax_zero_extend_callee / O2 COPY<br/>ram:0x16001<br/>writes u_40:8<br/>inputs RAX"]
F0_V4 -->|value / def-use / must| F0_O2
F0_O2 -->|value / def-use / must| F0_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: candidate_may_modify_storage<br/>node: eax_zero_extend_callee / V2 SSA output<br/>u_40:8<br/>def O2<br/>guard: unknown<br/>certainty: unknown"}}
F0_V2 -.->|incomplete frontier| F0_V4_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_FORWARD_FRONTIER_0 traversalFrontier;
```

