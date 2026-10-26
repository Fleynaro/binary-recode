# Global DFG Integration Report: MixedIdentityAndComputedRecursiveReturnsWithoutBaseRemainUngrounded

This negative A <-> B recursive SCC includes both an unchanged result route and computed arithmetic, but no independent return base. The bounded summary must stay ungrounded.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["ungrounded_mixed_recursive_caller<br/>ram:0x2fb300"])
CALL_F1(["ungrounded_mixed_recursive_A<br/>ram:0x2fb100"])
CALL_F2(["ungrounded_mixed_recursive_B<br/>ram:0x2fb200"])
CALL_F0 -->|O1 at ram:0x2fb300 / direct| CALL_F1
CALL_F1 -->|O3 at ram:0x2fb102 / direct| CALL_F2
CALL_F1 -->|O6 at ram:0x2fb105 / direct| CALL_F2
CALL_F2 -->|O1 at ram:0x2fb200 / direct| CALL_F1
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
| ungrounded_mixed_recursive_caller | none | no | none |
| ungrounded_mixed_recursive_A | none | no | none |
| ungrounded_mixed_recursive_B | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| ungrounded_mixed_recursive_caller | ram:0x2fb300 | 2 | 3 | 4 | 1 | 0 | yes |
| ungrounded_mixed_recursive_A | ram:0x2fb100 | 5 | 7 | 8 | 2 | 0 | yes |
| ungrounded_mixed_recursive_B | ram:0x2fb200 | 2 | 3 | 5 | 1 | 0 | yes |

## Query observations

- A has one identity and one computed return route to B; B returns A's result plus 11. There is no independent RETURN producer in either member.
- The component is structurally mixed, but neither an identity relay nor arithmetic can seed the least grounding fixed point.
- The caller receives a partial Unknown cycle frontier; the solver does not report a constant or complete transform result.

## Function ungrounded_mixed_recursive_caller

Entry: ram:0x2fb300; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t ungrounded_mixed_recursive_A(uint64_t n);
uint64_t ungrounded_mixed_recursive_caller(void) { return ungrounded_mixed_recursive_A(unknown); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2fb300 | 0 | CALL | — | 0x2fb100:8 |
| ram:0x2fb301 | 0 | COPY | u_28:8 | RAX |
| ram:0x2fb302 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x2fb300 … ram:0x2fb300\nops=1"]
F0_B2["B2\nram:0x2fb301 … ram:0x2fb302\nops=2"]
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
F0_V3["V3 constant\n0x2fb100:8\n0x2fb100"]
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
| O1 | B1 | ram:0x2fb300 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2fb301 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x2fb302 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_28:8 | O2 | — |  | yes |
| V3 | constant | 0x2fb100:8 | — | 0x2fb100 |  | yes |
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
| ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 | 0 | O1 | V3 | 0x2fb100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function ungrounded_mixed_recursive_A

Entry: ram:0x2fb100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t ungrounded_mixed_recursive_B(uint64_t n);
uint64_t ungrounded_mixed_recursive_A(uint64_t n) {
    if (n == 0) return ungrounded_mixed_recursive_B(n);
    return ungrounded_mixed_recursive_B(n) + 7;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2fb100 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2fb101 | 0 | CBRANCH | — | 0x2fb105:8, u_20:1 |
| ram:0x2fb102 | 0 | CALL | — | 0x2fb200:8 |
| ram:0x2fb103 | 0 | INT_ADD | RAX | RAX, 0x7:8 |
| ram:0x2fb104 | 0 | RETURN | — | 0x0:8 |
| ram:0x2fb105 | 0 | CALL | — | 0x2fb200:8 |
| ram:0x2fb106 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x2fb100 … ram:0x2fb101\nops=2"]
F1_B2["B2\nram:0x2fb102 … ram:0x2fb102\nops=1"]
F1_B3["B3\nram:0x2fb103 … ram:0x2fb104\nops=2"]
F1_B4["B4\nram:0x2fb105 … ram:0x2fb105\nops=1"]
F1_B5["B5\nram:0x2fb106 … ram:0x2fb106\nops=1"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 taken / in-slot 0| F1_B4
F1_B1 -->|e3 fallthrough / in-slot 0| F1_B2
F1_B2 -->|e4 unconditional / in-slot 0| F1_B3
F1_B4 -->|e5 unconditional / in-slot 0| F1_B5
class F1_ENTRY entryPoint;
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
| e5 | B4 | 0 | B5 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V1["V1 call effect\nRAX"]
F1_V3["V3 SSA output\nRAX"]
F1_V4["V4 local entry\nRCX"]
class F1_V4 entryPoint;
F1_V5["V5 constant\n0x0:8\n0x0"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x2fb105:8\n0x2fb105"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x2fb200:8\n0x2fb200"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x7:8\n0x7"]
class F1_V8 constantValue;
F1_O1["O1 INT_EQUAL\nB1"]
F1_O2["O2 CBRANCH\nB1"]
F1_O3["O3 CALL\nB2"]
F1_O4["O4 INT_ADD\nB3"]
F1_O5["O5 RETURN\nB3"]
F1_O6["O6 CALL\nB4"]
F1_O7["O7 RETURN\nB5"]
F1_V4 -->|input 0| F1_O1
F1_V5 -->|input 1| F1_O1
F1_V6 -->|input 0| F1_O2
F1_O1 -->|writes u_20:1 / input 1| F1_O2
F1_V7 -->|input 0| F1_O3
F1_V1 -->|input 0| F1_O4
F1_V8 -->|input 1| F1_O4
F1_O4 -->|writes RAX| F1_V3
F1_V5 -->|input 0| F1_O5
F1_V7 -->|input 0| F1_O6
F1_V5 -->|input 0| F1_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2fb100 + 0 | INT_EQUAL | V4, V5 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x2fb101 + 0 | CBRANCH | V6, V2 | — | true | exact under CFG |
| O3 | B2 | ram:0x2fb102 + 0 | CALL | V7 | — | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B3 | ram:0x2fb103 + 0 | INT_ADD | V1, V8 | V3 | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0x2fb104 + 0 | RETURN | V5 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B4 | ram:0x2fb105 + 0 | CALL | V7 | — | (true && RCX == 0x0:8) | exact under CFG |
| O7 | B5 | ram:0x2fb106 + 0 | RETURN | V5 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O3 | — |  | yes |
| V2 | SSA output | u_20:1 | O1 | — |  | yes |
| V3 | SSA output | RAX | O4 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
| V6 | constant | 0x2fb105:8 | — | 0x2fb105 |  | yes |
| V7 | constant | 0x2fb200:8 | — | 0x2fb200 |  | yes |
| V8 | constant | 0x7:8 | — | 0x7 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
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
| ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 | 0 | O3 | V7 | 0x2fb200 | virtual target/effect relation resolved at query time |
| ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125509:0 | 0 | O6 | V7 | 0x2fb200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function ungrounded_mixed_recursive_B

Entry: ram:0x2fb200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t ungrounded_mixed_recursive_A(uint64_t n);
uint64_t ungrounded_mixed_recursive_B(uint64_t n) { return ungrounded_mixed_recursive_A(n) + 11; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2fb200 | 0 | CALL | — | 0x2fb100:8 |
| ram:0x2fb201 | 0 | INT_ADD | RAX | RAX, 0xb:8 |
| ram:0x2fb202 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x2fb200 … ram:0x2fb200\nops=1"]
F2_B2["B2\nram:0x2fb201 … ram:0x2fb202\nops=2"]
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
F2_V2["V2 SSA output\nRAX"]
F2_V3["V3 constant\n0x2fb100:8\n0x2fb100"]
class F2_V3 constantValue;
F2_V4["V4 constant\n0xb:8\n0xb"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x0:8\n0x0"]
class F2_V5 constantValue;
F2_O1["O1 CALL\nB1"]
F2_O2["O2 INT_ADD\nB2"]
F2_O3["O3 RETURN\nB2"]
F2_V3 -->|input 0| F2_O1
F2_V1 -->|input 0| F2_O2
F2_V4 -->|input 1| F2_O2
F2_O2 -->|writes RAX| F2_V2
F2_V5 -->|input 0| F2_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2fb200 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2fb201 + 0 | INT_ADD | V1, V4 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x2fb202 + 0 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | RAX | O2 | — |  | yes |
| V3 | constant | 0x2fb100:8 | — | 0x2fb100 |  | yes |
| V4 | constant | 0xb:8 | — | 0xb |  | yes |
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
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 | 0 | O1 | V3 | 0x2fb100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: ungrounded_mixed_recursive_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **37**; nodes: **11**; edges: **38**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["ungrounded_mixed_recursive_A / V1 call effect<br/>RAX<br/>def O3"])
F1_V3(["ungrounded_mixed_recursive_A / V3 SSA output<br/>RAX<br/>def O4"])
F1_V8(["ungrounded_mixed_recursive_A / V8 constant<br/>0x7:8<br/>0x7"])
class F1_V8 constantValue;
F1_O4["ungrounded_mixed_recursive_A / O4 INT_ADD<br/>ram:0x2fb103<br/>writes RAX<br/>inputs RAX, 0x7:8"]
F1_O6["ungrounded_mixed_recursive_A / O6 CALL<br/>ram:0x2fb105<br/>inputs 0x2fb200:8"]
F2_V1(["ungrounded_mixed_recursive_B / V1 call effect<br/>RAX<br/>def O1"])
F2_V2(["ungrounded_mixed_recursive_B / V2 SSA output<br/>RAX<br/>def O2"])
F2_V4(["ungrounded_mixed_recursive_B / V4 constant<br/>0xb:8<br/>0xb"])
class F2_V4 constantValue;
F2_O1["ungrounded_mixed_recursive_B / O1 CALL<br/>ram:0x2fb200<br/>inputs 0x2fb100:8"]
F2_O2["ungrounded_mixed_recursive_B / O2 INT_ADD<br/>ram:0x2fb201<br/>writes RAX<br/>inputs RAX, 0xb:8"]
F0_V1(("ungrounded_mixed_recursive_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F1_O4 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0| F1_V1
F1_O4 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0| F1_V1
F1_O4 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0| F1_V1
F1_O4 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0| F1_V1
F2_V1 -.->|call effect / return state / may / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0| F1_V3
F2_V1 -.->|call effect / return state / may / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0| F1_V3
F2_V1 -.->|call effect / return state / may / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0| F1_V3
F0_V1 -.->|call effect / return state / may / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0| F1_V3
F1_O4 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0| F1_V8
F1_O4 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0| F1_V8
F1_O4 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0| F1_V8
F1_O4 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0| F1_V8
F1_V3 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0| F1_O4
F1_V3 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0| F1_O4
F1_V3 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0| F1_O4
F1_V3 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0| F1_O4
F2_O1 -.->|call effect / return state / may / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0| F1_O6
F2_O2 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125509:0| F2_V1
F2_O2 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0| F2_V1
F2_O2 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0| F2_V1
F2_O2 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0| F2_V1
F2_O2 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0| F2_V1
F1_V1 -.->|call effect / return state / may / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0| F2_V2
F1_V1 -.->|call effect / return state / may / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0| F2_V2
F1_V1 -.->|call effect / return state / may / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0| F2_V2
F1_V1 -.->|call effect / return state / may / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0| F2_V2
F1_O6 -.->|call effect / return state / may / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0| F2_V2
F2_O2 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125509:0| F2_V4
F2_O2 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0| F2_V4
F2_O2 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0| F2_V4
F2_O2 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0| F2_V4
F2_O2 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0| F2_V4
F2_V1 -.->|call effect / return state / may / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0| F2_O1
F2_V2 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125509:0| F2_O2
F2_V2 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0| F2_O2
F2_V2 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0| F2_O2
F2_V2 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0| F2_O2
F2_V2 -->|value / def-use / must / &#40;target&#40;ungrounded_mixed_recursive_A@ram:3125504&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;ungrounded_mixed_recursive_B@ram:3125760&#41;&#41; / call chain ungrounded_mixed_recursive_caller@ram:3126016/g:1/call:3126016:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0 -&gt; ungrounded_mixed_recursive_B@ram:3125760/g:3/call:3125760:0 -&gt; ungrounded_mixed_recursive_A@ram:3125504/g:2/call:3125506:0| F2_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_budget<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("ungrounded_mixed_recursive_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["ungrounded_mixed_recursive_caller / V2 SSA output<br/>u_28:8<br/>def O2"])
F0_O2["ungrounded_mixed_recursive_caller / O2 COPY<br/>ram:0x2fb301<br/>writes u_28:8<br/>inputs RAX"]
F0_V1 -->|value / def-use / must| F0_O2
F0_O2 -->|value / def-use / must| F0_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
