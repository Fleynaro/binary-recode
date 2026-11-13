# Global DFG Integration Report: IndirectReturnRelaySummaryRetainsResidualTargetFrontier

The same transit CALLIND now has two listed leaves plus a residual unknown target. The return summary must keep the two grounded RAX values and the explicit unresolved remainder together.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["indirect_return_caller<br/>ram:0x24300"])
CALL_F1(["indirect_return_relay<br/>ram:0x24200"])
CALL_F2(["indirect_return_leaf<br/>ram:0x24100"])
CALL_F3(["indirect_return_second_leaf<br/>ram:0x24180"])
CALL_F0 -->|O1 at ram:0x24300 / direct| CALL_F1
CALL_F1 -->|O1 at ram:0x24200 / listed candidate| CALL_F2
CALL_F1 -->|O1 at ram:0x24200 / listed candidate| CALL_F3
CALL_UNKNOWN_F1_C0{{"Residual target/effect unknown"}}
CALL_F1 -.->|O1 at ram:0x24200 / residual unknown| CALL_UNKNOWN_F1_C0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_UNKNOWN_F1_C0 unresolvedTarget;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| indirect_return_caller | none | no | none |
| indirect_return_relay | none | no | none |
| indirect_return_leaf | none | no | none |
| indirect_return_second_leaf | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| indirect_return_caller | function override | `indirect-return-relay-v1` | none | integer/pointer: RAX (register offset 0x0, 8 bytes) | 0 bytes | entry RSP + `0x0`, alignment 16 bytes | none |
| indirect_return_relay | function override | `indirect-return-relay-v1` | none | integer/pointer: RAX (register offset 0x0, 8 bytes) | 0 bytes | entry RSP + `0x0`, alignment 16 bytes | none |
| indirect_return_leaf | function override | `indirect-return-relay-v1` | none | integer/pointer: RAX (register offset 0x0, 8 bytes) | 0 bytes | entry RSP + `0x0`, alignment 16 bytes | none |
| indirect_return_second_leaf | function override | `indirect-return-relay-v1` | none | integer/pointer: RAX (register offset 0x0, 8 bytes) | 0 bytes | entry RSP + `0x0`, alignment 16 bytes | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| indirect_return_caller | ram:0x24300 | 2 | 3 | 4 | 1 | 0 | yes |
| indirect_return_relay | ram:0x24200 | 2 | 2 | 2 | 1 | 0 | yes |
| indirect_return_leaf | ram:0x24100 | 1 | 2 | 3 | 0 | 0 | yes |
| indirect_return_second_leaf | ram:0x24180 | 1 | 2 | 3 | 0 | 0 | yes |

## Query observations

- The query result retains both concrete target returns and an Unknown alternative for residual targets.
- Backward traversal marks the residual unresolved frontier while preserving both known provenance routes.

## Function indirect_return_caller

Entry: ram:0x24300; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t indirect_return_caller(void) {
    return indirect_return_relay();
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x24300 | 0 | CALL | — | 0x24200:8 |
| ram:0x24301 | 0 | COPY | u_20:8 | RAX |
| ram:0x24302 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x24300 … ram:0x24300\nops=1"]
F0_B2["B2\nram:0x24301 … ram:0x24302\nops=2"]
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
F0_V3["V3 constant\n0x24200:8\n0x24200"]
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
| O1 | B1 | ram:0x24300 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x24301 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x24302 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_20:8 | O2 | — |  | yes |
| V3 | constant | 0x24200:8 | — | 0x24200 |  | yes |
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
| indirect_return_caller@ram:148224/g:4/call:148224:0 | 0 | O1 | V3 | 0x24200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function indirect_return_relay

Entry: ram:0x24200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t indirect_return_relay(void) {
    // Two known implementations remain, plus an unknown target.
    return indirect_target();
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x24200 | 0 | CALLIND | — | 0x24100:8 |
| ram:0x24201 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x24200 … ram:0x24200\nops=1"]
F1_B2["B2\nram:0x24201 … ram:0x24201\nops=1"]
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
F1_V1["V1 constant\n0x24100:8\n0x24100"]
class F1_V1 constantValue;
F1_V2["V2 constant\n0x0:8\n0x0"]
class F1_V2 constantValue;
F1_O1["O1 CALLIND\nB1"]
F1_O2["O2 RETURN\nB2"]
F1_V1 -->|input 0| F1_O1
F1_V2 -->|input 0| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x24200 + 0 | CALLIND | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x24201 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x24100:8 | — | 0x24100 |  | yes |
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
| indirect_return_relay@ram:147968/g:3/call:147968:0 | 1 | O1 | V1 | 0x24100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function indirect_return_leaf

Entry: ram:0x24100; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t indirect_return_leaf(void) {
    return 0x4d31;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x24100 | 0 | COPY | RAX | 0x4d31:8 |
| ram:0x24101 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x24100 … ram:0x24101\nops=2"]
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
F2_V2["V2 constant\n0x4d31:8\n0x4d31"]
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
| O1 | B1 | ram:0x24100 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x24101 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | constant | 0x4d31:8 | — | 0x4d31 |  | yes |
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

## Function indirect_return_second_leaf

Entry: ram:0x24180; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t indirect_return_second_leaf(void) {
    return 0x9c72;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x24180 | 0 | COPY | RAX | 0x9c72:8 |
| ram:0x24181 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x24180 … ram:0x24181\nops=2"]
F3_ENTRY -->|entry e1| F3_B1
class F3_ENTRY entryPoint;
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
F3_V1["V1 SSA output\nRAX"]
F3_V2["V2 constant\n0x9c72:8\n0x9c72"]
class F3_V2 constantValue;
F3_V3["V3 constant\n0x0:8\n0x0"]
class F3_V3 constantValue;
F3_O1["O1 COPY\nB1"]
F3_O2["O2 RETURN\nB1"]
F3_V2 -->|input 0| F3_O1
F3_O1 -->|writes RAX| F3_V1
F3_V3 -->|input 0| F3_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x24180 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x24181 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | constant | 0x9c72:8 | — | 0x9c72 |  | yes |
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

### Traversal 1: indirect_return_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **partial**; reason: `residual_unknown_call_target`; traversed states: **7**; nodes: **9**; edges: **10**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("indirect_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_O1["indirect_return_caller / O1 CALL<br/>ram:0x24300<br/>inputs 0x24200:8"]
F2_V1(["indirect_return_leaf / V1 SSA output<br/>RAX<br/>def O1"])
F2_V2(["indirect_return_leaf / V2 constant<br/>0x4d31:8<br/>0x4d31"])
class F2_V2 constantValue;
F2_O1["indirect_return_leaf / O1 COPY<br/>ram:0x24100<br/>writes RAX<br/>inputs 0x4d31:8"]
F1_O1["indirect_return_relay / O1 CALLIND<br/>ram:0x24200<br/>inputs 0x24100:8"]
F3_V1(["indirect_return_second_leaf / V1 SSA output<br/>RAX<br/>def O1"])
F3_V2(["indirect_return_second_leaf / V2 constant<br/>0x9c72:8<br/>0x9c72"])
class F3_V2 constantValue;
F3_O1["indirect_return_second_leaf / O1 COPY<br/>ram:0x24180<br/>writes RAX<br/>inputs 0x9c72:8"]
F0_V1 -.->|call effect / return state / may / &#40;target&#40;indirect_return_relay@ram:147968&#41; &amp;&amp; target&#40;indirect_return_leaf@ram:147712&#41;&#41;| F0_O1
F0_V1 -.->|call effect / return state / may / &#40;target&#40;indirect_return_relay@ram:147968&#41; &amp;&amp; target&#40;indirect_return_second_leaf@ram:147840&#41;&#41;| F0_O1
F1_O1 -.->|call effect / return state / may / &#40;target&#40;indirect_return_relay@ram:147968&#41; &amp;&amp; target&#40;indirect_return_leaf@ram:147712&#41;&#41;| F2_V1
F2_O1 -->|value / def-use / must / &#40;target&#40;indirect_return_relay@ram:147968&#41; &amp;&amp; target&#40;indirect_return_leaf@ram:147712&#41;&#41; / call chain indirect_return_caller@ram:148224/g:4/call:148224:0 -&gt; indirect_return_relay@ram:147968/g:3/call:147968:0| F2_V2
F2_V1 -->|value / def-use / must / &#40;target&#40;indirect_return_relay@ram:147968&#41; &amp;&amp; target&#40;indirect_return_leaf@ram:147712&#41;&#41; / call chain indirect_return_caller@ram:148224/g:4/call:148224:0 -&gt; indirect_return_relay@ram:147968/g:3/call:147968:0| F2_O1
F0_O1 -.->|call effect / return state / may / &#40;target&#40;indirect_return_relay@ram:147968&#41; &amp;&amp; target&#40;indirect_return_leaf@ram:147712&#41;&#41;| F1_O1
F0_O1 -.->|call effect / return state / may / &#40;target&#40;indirect_return_relay@ram:147968&#41; &amp;&amp; target&#40;indirect_return_second_leaf@ram:147840&#41;&#41;| F1_O1
F1_O1 -.->|call effect / return state / may / &#40;target&#40;indirect_return_relay@ram:147968&#41; &amp;&amp; target&#40;indirect_return_second_leaf@ram:147840&#41;&#41;| F3_V1
F3_O1 -->|value / def-use / must / &#40;target&#40;indirect_return_relay@ram:147968&#41; &amp;&amp; target&#40;indirect_return_second_leaf@ram:147840&#41;&#41; / call chain indirect_return_caller@ram:148224/g:4/call:148224:0 -&gt; indirect_return_relay@ram:147968/g:3/call:147968:0| F3_V2
F3_V1 -->|value / def-use / must / &#40;target&#40;indirect_return_relay@ram:147968&#41; &amp;&amp; target&#40;indirect_return_second_leaf@ram:147840&#41;&#41; / call chain indirect_return_caller@ram:148224/g:4/call:148224:0 -&gt; indirect_return_relay@ram:147968/g:3/call:147968:0| F3_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: residual_call_target<br/>node: indirect_return_relay / O1 CALLIND<br/>ram:0x24200<br/>inputs 0x24100:8<br/>guard: target&#40;indirect_return_relay@ram:147968&#41;<br/>call chain: indirect_return_caller@ram:148224/g:4/call:148224:0<br/>certainty: unknown"}}
F1_O1 -.->|incomplete frontier| F0_V1_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("indirect_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["indirect_return_caller / V2 SSA output<br/>u_20:8<br/>def O2"])
F0_O2["indirect_return_caller / O2 COPY<br/>ram:0x24301<br/>writes u_20:8<br/>inputs RAX"]
F0_V1 -->|value / def-use / must| F0_O2
F0_O2 -->|value / def-use / must| F0_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

