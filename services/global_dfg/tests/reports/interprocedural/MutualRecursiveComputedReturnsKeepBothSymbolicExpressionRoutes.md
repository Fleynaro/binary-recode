# Global DFG Integration Report: MutualRecursiveComputedReturnsKeepBothSymbolicExpressionRoutes

Two functions call one another with a decreasing RCX argument. Each has a grounded constant base return and a recursive path that adds a different constant to the other function's RAX and then subtracts one. The query and traversal must preserve both operations in each finite symbolic expression chain without claiming a numeric fixed point.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["computed_scc_caller<br/>ram:0x2f7300"])
CALL_F1(["computed_scc_A<br/>ram:0x2f7100"])
CALL_F2(["computed_scc_B<br/>ram:0x2f7200"])
CALL_F0 -->|O1 at ram:0x2f7300 / direct| CALL_F1
CALL_F1 -->|O5 at ram:0x2f7104 / direct| CALL_F2
CALL_F2 -->|O5 at ram:0x2f7204 / direct| CALL_F1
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
| computed_scc_caller | none | no | none |
| computed_scc_A | none | no | none |
| computed_scc_B | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| computed_scc_caller | ram:0x2f7300 | 2 | 3 | 4 | 1 | 0 | yes |
| computed_scc_A | ram:0x2f7100 | 4 | 10 | 14 | 1 | 0 | yes |
| computed_scc_B | ram:0x2f7200 | 4 | 10 | 14 | 1 | 0 | yes |

## Query observations

- A returns 0xa1 on its base branch; its recursive branch obtains B's symbolic RAX, adds 3, then subtracts 1.
- B returns 0xb2 on its base branch; its recursive branch obtains A's symbolic RAX, adds 5, then subtracts 1.
- Each call-output query retains both the independent base producer and exact computed operation-output identity/content revision for that function.
- The bounded SCC solver grounds both members from their independent literal-copy bases and retains each ordered INT_ADD -> INT_SUB chain as original operation outputs and provenance references.
- The recursive-reference mode agrees on every caller producer, guard, certainty, and call context; no mode invents numeric values for the recursive equations.
- Backward traversal from the caller's RAX call effect reaches both computed SCC members; forward traversal from A's computed result reaches the caller's RAX consumer.
- Arithmetic results remain symbolic operation outputs. The report must not substitute them with constants or exact-copy relations.
- The symbolic component summary completed with 2 grounded members and 2 transform(s); caller resolution is complete with 2 alternatives (raw reference: 2 alternatives, complete), and the bounded backward slice visited 81 states.

## Function computed_scc_caller

Entry: ram:0x2f7300; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t computed_scc_A(uint64_t value);
uint64_t computed_scc_caller(void) {
    return computed_scc_A(unknown_input);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f7300 | 0 | CALL | — | 0x2f7100:8 |
| ram:0x2f7301 | 0 | COPY | u_40:8 | RAX |
| ram:0x2f7302 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x2f7300 … ram:0x2f7300\nops=1"]
F0_B2["B2\nram:0x2f7301 … ram:0x2f7302\nops=2"]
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
F0_V2["V2 SSA output\nu_40:8"]
F0_V3["V3 constant\n0x2f7100:8\n0x2f7100"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x0:8\n0x0"]
class F0_V4 constantValue;
F0_O1["O1 CALL\nB1"]
F0_O2["O2 COPY\nB2"]
F0_O3["O3 RETURN\nB2"]
F0_V3 -->|input 0| F0_O1
F0_V1 -->|input 0| F0_O2
F0_O2 -->|writes u_40:8| F0_V2
F0_V4 -->|input 0| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f7300 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f7301 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x2f7302 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_40:8 | O2 | — |  | yes |
| V3 | constant | 0x2f7100:8 | — | 0x2f7100 |  | yes |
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
| computed_scc_caller@ram:3109632/g:3/call:3109632:0 | 0 | O1 | V3 | 0x2f7100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function computed_scc_A

Entry: ram:0x2f7100; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t computed_scc_B(uint64_t value);
uint64_t computed_scc_A(uint64_t value) {
    if (value == 0U) return UINT64_C(0xa1);
    return (computed_scc_B(value - 1U) + 3U) - 1U;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f7100 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2f7101 | 0 | CBRANCH | — | 0x2f7108:8, u_20:1 |
| ram:0x2f7102 | 0 | INT_SUB | u_28:8 | RCX, 0x1:8 |
| ram:0x2f7103 | 0 | COPY | RCX | u_28:8 |
| ram:0x2f7104 | 0 | CALL | — | 0x2f7200:8 |
| ram:0x2f7105 | 0 | INT_ADD | RAX | RAX, 0x3:8 |
| ram:0x2f7106 | 0 | INT_SUB | RAX | RAX, 0x1:8 |
| ram:0x2f7107 | 0 | RETURN | — | 0x0:8 |
| ram:0x2f7108 | 0 | COPY | RAX | 0xa1:8 |
| ram:0x2f7109 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x2f7100 … ram:0x2f7101\nops=2"]
F1_B2["B2\nram:0x2f7102 … ram:0x2f7104\nops=3"]
F1_B3["B3\nram:0x2f7105 … ram:0x2f7107\nops=3"]
F1_B4["B4\nram:0x2f7108 … ram:0x2f7109\nops=2"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 taken / in-slot 0| F1_B4
F1_B1 -->|e3 fallthrough / in-slot 0| F1_B2
F1_B2 -->|e4 unconditional / in-slot 0| F1_B3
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
</details>

### Local DFG

```mermaid
flowchart LR
F1_V1["V1 call effect\nRAX"]
F1_V4["V4 SSA output\nRCX"]
F1_V6["V6 SSA output\nRAX"]
F1_V7["V7 SSA output\nRAX"]
F1_V8["V8 local entry\nRCX"]
class F1_V8 entryPoint;
F1_V9["V9 constant\n0x0:8\n0x0"]
class F1_V9 constantValue;
F1_V10["V10 constant\n0x2f7108:8\n0x2f7108"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0x1:8\n0x1"]
class F1_V11 constantValue;
F1_V12["V12 constant\n0x2f7200:8\n0x2f7200"]
class F1_V12 constantValue;
F1_V13["V13 constant\n0x3:8\n0x3"]
class F1_V13 constantValue;
F1_V14["V14 constant\n0xa1:8\n0xa1"]
class F1_V14 constantValue;
F1_O1["O1 INT_EQUAL\nB1"]
F1_O2["O2 CBRANCH\nB1"]
F1_O3["O3 INT_SUB\nB2"]
F1_O4["O4 COPY\nB2"]
F1_O5["O5 CALL\nB2"]
F1_O6["O6 INT_ADD\nB3"]
F1_O7["O7 INT_SUB\nB3"]
F1_O8["O8 RETURN\nB3"]
F1_O9["O9 COPY\nB4"]
F1_O10["O10 RETURN\nB4"]
F1_V8 -->|input 0| F1_O1
F1_V9 -->|input 1| F1_O1
F1_V10 -->|input 0| F1_O2
F1_O1 -->|writes u_20:1 / input 1| F1_O2
F1_V8 -->|input 0| F1_O3
F1_V11 -->|input 1| F1_O3
F1_O3 -->|writes u_28:8 / input 0| F1_O4
F1_O4 -->|writes RCX| F1_V4
F1_V12 -->|input 0| F1_O5
F1_V1 -->|input 0| F1_O6
F1_V13 -->|input 1| F1_O6
F1_O6 -->|writes RAX / input 0| F1_O7
F1_V11 -->|input 1| F1_O7
F1_O7 -->|writes RAX| F1_V6
F1_V9 -->|input 0| F1_O8
F1_V14 -->|input 0| F1_O9
F1_O9 -->|writes RAX| F1_V7
F1_V9 -->|input 0| F1_O10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f7100 + 0 | INT_EQUAL | V8, V9 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x2f7101 + 0 | CBRANCH | V10, V2 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f7102 + 0 | INT_SUB | V8, V11 | V3 | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x2f7103 + 0 | COPY | V3 | V4 | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B2 | ram:0x2f7104 + 0 | CALL | V12 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B3 | ram:0x2f7105 + 0 | INT_ADD | V1, V13 | V5 | (true && RCX != 0x0:8) | exact under CFG |
| O7 | B3 | ram:0x2f7106 + 0 | INT_SUB | V5, V11 | V6 | (true && RCX != 0x0:8) | exact under CFG |
| O8 | B3 | ram:0x2f7107 + 0 | RETURN | V9 | — | (true && RCX != 0x0:8) | exact under CFG |
| O9 | B4 | ram:0x2f7108 + 0 | COPY | V14 | V7 | (true && RCX == 0x0:8) | exact under CFG |
| O10 | B4 | ram:0x2f7109 + 0 | RETURN | V9 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O5 | — |  | yes |
| V2 | SSA output | u_20:1 | O1 | — |  | yes |
| V3 | SSA output | u_28:8 | O3 | — |  | yes |
| V4 | SSA output | RCX | O4 | — |  | yes |
| V5 | SSA output | RAX | O6 | — |  | yes |
| V6 | SSA output | RAX | O7 | — |  | yes |
| V7 | SSA output | RAX | O9 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
| V10 | constant | 0x2f7108:8 | — | 0x2f7108 |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0x2f7200:8 | — | 0x2f7200 |  | yes |
| V13 | constant | 0x3:8 | — | 0x3 |  | yes |
| V14 | constant | 0xa1:8 | — | 0xa1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V2 | u_20:1 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_SUB input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 COPY input[0] | V3 | u_28:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| computed_scc_A@ram:3109120/g:1/call:3109124:0 | 0 | O5 | V12 | 0x2f7200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function computed_scc_B

Entry: ram:0x2f7200; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t computed_scc_A(uint64_t value);
uint64_t computed_scc_B(uint64_t value) {
    if (value == 0U) return UINT64_C(0xb2);
    return (computed_scc_A(value - 1U) + 5U) - 1U;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f7200 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2f7201 | 0 | CBRANCH | — | 0x2f7208:8, u_20:1 |
| ram:0x2f7202 | 0 | INT_SUB | u_28:8 | RCX, 0x1:8 |
| ram:0x2f7203 | 0 | COPY | RCX | u_28:8 |
| ram:0x2f7204 | 0 | CALL | — | 0x2f7100:8 |
| ram:0x2f7205 | 0 | INT_ADD | RAX | RAX, 0x5:8 |
| ram:0x2f7206 | 0 | INT_SUB | RAX | RAX, 0x1:8 |
| ram:0x2f7207 | 0 | RETURN | — | 0x0:8 |
| ram:0x2f7208 | 0 | COPY | RAX | 0xb2:8 |
| ram:0x2f7209 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x2f7200 … ram:0x2f7201\nops=2"]
F2_B2["B2\nram:0x2f7202 … ram:0x2f7204\nops=3"]
F2_B3["B3\nram:0x2f7205 … ram:0x2f7207\nops=3"]
F2_B4["B4\nram:0x2f7208 … ram:0x2f7209\nops=2"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 taken / in-slot 0| F2_B4
F2_B1 -->|e3 fallthrough / in-slot 0| F2_B2
F2_B2 -->|e4 unconditional / in-slot 0| F2_B3
class F2_ENTRY entryPoint;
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
F2_V1["V1 call effect\nRAX"]
F2_V4["V4 SSA output\nRCX"]
F2_V6["V6 SSA output\nRAX"]
F2_V7["V7 SSA output\nRAX"]
F2_V8["V8 local entry\nRCX"]
class F2_V8 entryPoint;
F2_V9["V9 constant\n0x0:8\n0x0"]
class F2_V9 constantValue;
F2_V10["V10 constant\n0x2f7208:8\n0x2f7208"]
class F2_V10 constantValue;
F2_V11["V11 constant\n0x1:8\n0x1"]
class F2_V11 constantValue;
F2_V12["V12 constant\n0x2f7100:8\n0x2f7100"]
class F2_V12 constantValue;
F2_V13["V13 constant\n0x5:8\n0x5"]
class F2_V13 constantValue;
F2_V14["V14 constant\n0xb2:8\n0xb2"]
class F2_V14 constantValue;
F2_O1["O1 INT_EQUAL\nB1"]
F2_O2["O2 CBRANCH\nB1"]
F2_O3["O3 INT_SUB\nB2"]
F2_O4["O4 COPY\nB2"]
F2_O5["O5 CALL\nB2"]
F2_O6["O6 INT_ADD\nB3"]
F2_O7["O7 INT_SUB\nB3"]
F2_O8["O8 RETURN\nB3"]
F2_O9["O9 COPY\nB4"]
F2_O10["O10 RETURN\nB4"]
F2_V8 -->|input 0| F2_O1
F2_V9 -->|input 1| F2_O1
F2_V10 -->|input 0| F2_O2
F2_O1 -->|writes u_20:1 / input 1| F2_O2
F2_V8 -->|input 0| F2_O3
F2_V11 -->|input 1| F2_O3
F2_O3 -->|writes u_28:8 / input 0| F2_O4
F2_O4 -->|writes RCX| F2_V4
F2_V12 -->|input 0| F2_O5
F2_V1 -->|input 0| F2_O6
F2_V13 -->|input 1| F2_O6
F2_O6 -->|writes RAX / input 0| F2_O7
F2_V11 -->|input 1| F2_O7
F2_O7 -->|writes RAX| F2_V6
F2_V9 -->|input 0| F2_O8
F2_V14 -->|input 0| F2_O9
F2_O9 -->|writes RAX| F2_V7
F2_V9 -->|input 0| F2_O10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f7200 + 0 | INT_EQUAL | V8, V9 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x2f7201 + 0 | CBRANCH | V10, V2 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f7202 + 0 | INT_SUB | V8, V11 | V3 | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x2f7203 + 0 | COPY | V3 | V4 | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B2 | ram:0x2f7204 + 0 | CALL | V12 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B3 | ram:0x2f7205 + 0 | INT_ADD | V1, V13 | V5 | (true && RCX != 0x0:8) | exact under CFG |
| O7 | B3 | ram:0x2f7206 + 0 | INT_SUB | V5, V11 | V6 | (true && RCX != 0x0:8) | exact under CFG |
| O8 | B3 | ram:0x2f7207 + 0 | RETURN | V9 | — | (true && RCX != 0x0:8) | exact under CFG |
| O9 | B4 | ram:0x2f7208 + 0 | COPY | V14 | V7 | (true && RCX == 0x0:8) | exact under CFG |
| O10 | B4 | ram:0x2f7209 + 0 | RETURN | V9 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O5 | — |  | yes |
| V2 | SSA output | u_20:1 | O1 | — |  | yes |
| V3 | SSA output | u_28:8 | O3 | — |  | yes |
| V4 | SSA output | RCX | O4 | — |  | yes |
| V5 | SSA output | RAX | O6 | — |  | yes |
| V6 | SSA output | RAX | O7 | — |  | yes |
| V7 | SSA output | RAX | O9 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
| V10 | constant | 0x2f7208:8 | — | 0x2f7208 |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0x2f7100:8 | — | 0x2f7100 |  | yes |
| V13 | constant | 0x5:8 | — | 0x5 |  | yes |
| V14 | constant | 0xb2:8 | — | 0xb2 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V2 | u_20:1 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_SUB input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 COPY input[0] | V3 | u_28:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| computed_scc_B@ram:3109376/g:2/call:3109380:0 | 0 | O5 | V12 | 0x2f7100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: computed_scc_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **81**; nodes: **21**; edges: **80**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["computed_scc_A / V1 call effect<br/>RAX<br/>def O5"])
F1_V5(["computed_scc_A / V5 SSA output<br/>RAX<br/>def O6"])
F1_V6(["computed_scc_A / V6 SSA output<br/>RAX<br/>def O7"])
F1_V7(["computed_scc_A / V7 SSA output<br/>RAX<br/>def O9"])
F1_V11(["computed_scc_A / V11 constant<br/>0x1:8<br/>0x1"])
class F1_V11 constantValue;
F1_V13(["computed_scc_A / V13 constant<br/>0x3:8<br/>0x3"])
class F1_V13 constantValue;
F1_V14(["computed_scc_A / V14 constant<br/>0xa1:8<br/>0xa1"])
class F1_V14 constantValue;
F1_O6["computed_scc_A / O6 INT_ADD<br/>ram:0x2f7105<br/>writes RAX<br/>inputs RAX, 0x3:8"]
F1_O7["computed_scc_A / O7 INT_SUB<br/>ram:0x2f7106<br/>writes RAX<br/>inputs RAX, 0x1:8"]
F1_O9["computed_scc_A / O9 COPY<br/>ram:0x2f7108<br/>writes RAX<br/>inputs 0xa1:8"]
F2_V1(["computed_scc_B / V1 call effect<br/>RAX<br/>def O5"])
F2_V5(["computed_scc_B / V5 SSA output<br/>RAX<br/>def O6"])
F2_V6(["computed_scc_B / V6 SSA output<br/>RAX<br/>def O7"])
F2_V7(["computed_scc_B / V7 SSA output<br/>RAX<br/>def O9"])
F2_V11(["computed_scc_B / V11 constant<br/>0x1:8<br/>0x1"])
class F2_V11 constantValue;
F2_V13(["computed_scc_B / V13 constant<br/>0x5:8<br/>0x5"])
class F2_V13 constantValue;
F2_V14(["computed_scc_B / V14 constant<br/>0xb2:8<br/>0xb2"])
class F2_V14 constantValue;
F2_O6["computed_scc_B / O6 INT_ADD<br/>ram:0x2f7205<br/>writes RAX<br/>inputs RAX, 0x5:8"]
F2_O7["computed_scc_B / O7 INT_SUB<br/>ram:0x2f7206<br/>writes RAX<br/>inputs RAX, 0x1:8"]
F2_O9["computed_scc_B / O9 COPY<br/>ram:0x2f7208<br/>writes RAX<br/>inputs 0xb2:8"]
F0_V1(("computed_scc_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F1_O6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V1
F1_O6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V1
F1_O6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V1
F1_O6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0| F1_V1
F1_O7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V5
F1_O7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V5
F1_O7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V5
F1_O7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0| F1_V5
F2_V1 -.->|call effect / return state / may / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V6
F2_V1 -.->|call effect / return state / may / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V6
F2_V1 -.->|call effect / return state / may / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V6
F0_V1 -.->|call effect / return state / may / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0| F1_V6
F2_V1 -.->|call effect / return state / may / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V7
F2_V1 -.->|call effect / return state / may / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V7
F2_V1 -.->|call effect / return state / may / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V7
F0_V1 -.->|call effect / return state / may / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0| F1_V7
F1_O7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V11
F1_O7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V11
F1_O7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V11
F1_O7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0| F1_V11
F1_O6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V13
F1_O6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V13
F1_O6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V13
F1_O6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0| F1_V13
F1_O9 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V14
F1_O9 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V14
F1_O9 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_V14
F1_O9 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0| F1_V14
F1_V5 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_O6
F1_V5 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_O6
F1_V5 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_O6
F1_V5 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0| F1_O6
F1_V6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_O7
F1_V6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_O7
F1_V6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_O7
F1_V6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0| F1_O7
F1_V7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_O9
F1_V7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_O9
F1_V7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0| F1_O9
F1_V7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0| F1_O9
F2_O6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V1
F2_O6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V1
F2_O6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V1
F2_O6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V1
F2_O7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V5
F2_O7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V5
F2_O7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V5
F2_O7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V5
F1_V1 -.->|call effect / return state / may / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V6
F1_V1 -.->|call effect / return state / may / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V6
F1_V1 -.->|call effect / return state / may / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V6
F1_V1 -.->|call effect / return state / may / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V6
F1_V1 -.->|call effect / return state / may / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V7
F1_V1 -.->|call effect / return state / may / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V7
F1_V1 -.->|call effect / return state / may / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V7
F1_V1 -.->|call effect / return state / may / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V7
F2_O7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V11
F2_O7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V11
F2_O7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V11
F2_O7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V11
F2_O6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V13
F2_O6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V13
F2_O6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V13
F2_O6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V13
F2_O9 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V14
F2_O9 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V14
F2_O9 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V14
F2_O9 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_V14
F2_V5 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_O6
F2_V5 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_O6
F2_V5 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_O6
F2_V5 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_O6
F2_V6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_O7
F2_V6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_O7
F2_V6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_O7
F2_V6 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41;&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_O7
F2_V7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_O9
F2_V7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_O9
F2_V7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_O9
F2_V7 -->|value / def-use / must / &#40;target&#40;computed_scc_A@ram:3109120&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;computed_scc_B@ram:3109376&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain computed_scc_caller@ram:3109632/g:3/call:3109632:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0 -&gt; computed_scc_B@ram:3109376/g:2/call:3109380:0 -&gt; computed_scc_A@ram:3109120/g:1/call:3109124:0| F2_O9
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
F0_V1(("computed_scc_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["computed_scc_caller / V2 SSA output<br/>u_40:8<br/>def O2"])
F0_O2["computed_scc_caller / O2 COPY<br/>ram:0x2f7301<br/>writes u_40:8<br/>inputs RAX"]
F0_V1 -->|value / def-use / must| F0_O2
F0_O2 -->|value / def-use / must| F0_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
