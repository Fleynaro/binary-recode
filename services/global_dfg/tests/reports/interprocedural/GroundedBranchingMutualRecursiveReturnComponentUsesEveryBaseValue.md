# Global DFG Integration Report: GroundedBranchingMutualRecursiveReturnComponentUsesEveryBaseValue

A has a base return and two mutually exclusive recursive routes: one calls B and one calls C. B and C each have a base return and recurse to A. Each recursive CALL result is returned unchanged on a disjoint CFG continuation, so the SCC fixed point should collect all three grounded constants.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["grounded_branching_return_A<br/>ram:0x2f5000"])
CALL_F1(["grounded_branching_return_B<br/>ram:0x2f5100"])
CALL_F2(["grounded_branching_return_C<br/>ram:0x2f5200"])
CALL_F3(["grounded_branching_return_caller<br/>ram:0x2f5300"])
CALL_F0 -->|O7 at ram:0x2f5006 / direct| CALL_F1
CALL_F0 -->|O11 at ram:0x2f500a / direct| CALL_F2
CALL_F1 -->|O5 at ram:0x2f5104 / direct| CALL_F0
CALL_F2 -->|O5 at ram:0x2f5204 / direct| CALL_F0
CALL_F3 -->|O1 at ram:0x2f5300 / direct| CALL_F0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| grounded_branching_return_A | none | no | none |
| grounded_branching_return_B | none | no | none |
| grounded_branching_return_C | none | no | none |
| grounded_branching_return_caller | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| grounded_branching_return_A | ram:0x2f5000 | 7 | 14 | 15 | 2 | 0 | yes |
| grounded_branching_return_B | ram:0x2f5100 | 4 | 8 | 10 | 1 | 0 | yes |
| grounded_branching_return_C | ram:0x2f5200 | 4 | 8 | 10 | 1 | 0 | yes |
| grounded_branching_return_caller | ram:0x2f5300 | 2 | 3 | 4 | 1 | 0 | yes |

## Query observations

- The SCC is not one successor cycle: A has separate branches to B and C, while both B and C call back to A.
- A's two recursive call sites use disjoint return paths, while B and C each relay their result through an unchanged direct call.
- The fixed point retains the grounded A, B, and C base producers as May values and preserves the caller's exact target selector.
- The recursive-reference evaluator contains all three base producers plus its explicit cycle frontier.
- Backward traversal from the caller's RAX effect reaches each terminal producer; forward traversal reaches the local consumer.
- Shared identity-only return merges are also supported; computed transforms, indirect/open SCC targets, and ungrounded components remain conservative.

## Function grounded_branching_return_A

Entry: ram:0x2f5000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t return_B(uint64_t value);
uint64_t return_C(uint64_t value);
uint64_t return_A(uint64_t value) {
    if (value == 0U) return UINT64_C(0xa1);
    if (value == 1U) return return_C(value - 1U);
    return return_B(value - 1U);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f5000 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2f5001 | 0 | CBRANCH | — | 0x2f500c:8, u_20:1 |
| ram:0x2f5002 | 0 | INT_EQUAL | u_21:1 | RCX, 0x1:8 |
| ram:0x2f5003 | 0 | CBRANCH | — | 0x2f5008:8, u_21:1 |
| ram:0x2f5004 | 0 | INT_SUB | u_28:8 | RCX, 0x1:8 |
| ram:0x2f5005 | 0 | COPY | RCX | u_28:8 |
| ram:0x2f5006 | 0 | CALL | — | 0x2f5100:8 |
| ram:0x2f5007 | 0 | RETURN | — | 0x0:8 |
| ram:0x2f5008 | 0 | INT_SUB | u_28:8 | RCX, 0x1:8 |
| ram:0x2f5009 | 0 | COPY | RCX | u_28:8 |
| ram:0x2f500a | 0 | CALL | — | 0x2f5200:8 |
| ram:0x2f500b | 0 | RETURN | — | 0x0:8 |
| ram:0x2f500c | 0 | COPY | RAX | 0xa1:8 |
| ram:0x2f500d | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x2f5000 … ram:0x2f5001\nops=2"]
F0_B2["B2\nram:0x2f5002 … ram:0x2f5003\nops=2"]
F0_B3["B3\nram:0x2f5004 … ram:0x2f5006\nops=3"]
F0_B4["B4\nram:0x2f5007 … ram:0x2f5007\nops=1"]
F0_B5["B5\nram:0x2f5008 … ram:0x2f500a\nops=3"]
F0_B6["B6\nram:0x2f500b … ram:0x2f500b\nops=1"]
F0_B7["B7\nram:0x2f500c … ram:0x2f500d\nops=2"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B7
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 taken / in-slot 0| F0_B5
F0_B2 -->|e5 fallthrough / in-slot 0| F0_B3
F0_B3 -->|e6 unconditional / in-slot 0| F0_B4
F0_B5 -->|e7 unconditional / in-slot 0| F0_B6
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B7 | 0 | taken | RCX == 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | RCX != 0x0:8 | no |
| e4 | B2 | 0 | B5 | 0 | taken | RCX == 0x1:8 | no |
| e5 | B2 | 1 | B3 | 0 | fallthrough | RCX != 0x1:8 | no |
| e6 | B3 | 0 | B4 | 0 | unconditional | true | no |
| e7 | B5 | 0 | B6 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V4["V4 SSA output\nRCX"]
F0_V6["V6 SSA output\nRCX"]
F0_V7["V7 SSA output\nRAX"]
F0_V8["V8 local entry\nRCX"]
class F0_V8 entryPoint;
F0_V9["V9 constant\n0x0:8\n0x0"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x2f500c:8\n0x2f500c"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x1:8\n0x1"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x2f5008:8\n0x2f5008"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x2f5100:8\n0x2f5100"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x2f5200:8\n0x2f5200"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0xa1:8\n0xa1"]
class F0_V15 constantValue;
F0_O1["O1 INT_EQUAL\nB1"]
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 INT_EQUAL\nB2"]
F0_O4["O4 CBRANCH\nB2"]
F0_O5["O5 INT_SUB\nB3"]
F0_O6["O6 COPY\nB3"]
F0_O7["O7 CALL\nB3"]
F0_O8["O8 RETURN\nB4"]
F0_O9["O9 INT_SUB\nB5"]
F0_O10["O10 COPY\nB5"]
F0_O11["O11 CALL\nB5"]
F0_O12["O12 RETURN\nB6"]
F0_O13["O13 COPY\nB7"]
F0_O14["O14 RETURN\nB7"]
F0_V8 -->|input 0| F0_O1
F0_V9 -->|input 1| F0_O1
F0_V10 -->|input 0| F0_O2
F0_O1 -->|writes u_20:1 / input 1| F0_O2
F0_V8 -->|input 0| F0_O3
F0_V11 -->|input 1| F0_O3
F0_V12 -->|input 0| F0_O4
F0_O3 -->|writes u_21:1 / input 1| F0_O4
F0_V8 -->|input 0| F0_O5
F0_V11 -->|input 1| F0_O5
F0_O5 -->|writes u_28:8 / input 0| F0_O6
F0_O6 -->|writes RCX| F0_V4
F0_V13 -->|input 0| F0_O7
F0_V9 -->|input 0| F0_O8
F0_V8 -->|input 0| F0_O9
F0_V11 -->|input 1| F0_O9
F0_O9 -->|writes u_28:8 / input 0| F0_O10
F0_O10 -->|writes RCX| F0_V6
F0_V14 -->|input 0| F0_O11
F0_V9 -->|input 0| F0_O12
F0_V15 -->|input 0| F0_O13
F0_O13 -->|writes RAX| F0_V7
F0_V9 -->|input 0| F0_O14
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f5000 + 0 | INT_EQUAL | V8, V9 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f5001 + 0 | CBRANCH | V10, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f5002 + 0 | INT_EQUAL | V8, V11 | V2 | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x2f5003 + 0 | CBRANCH | V12, V2 | — | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0x2f5004 + 0 | INT_SUB | V8, V11 | V3 | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O6 | B3 | ram:0x2f5005 + 0 | COPY | V3 | V4 | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O7 | B3 | ram:0x2f5006 + 0 | CALL | V13 | — | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O8 | B4 | ram:0x2f5007 + 0 | RETURN | V9 | — | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O9 | B5 | ram:0x2f5008 + 0 | INT_SUB | V8, V11 | V5 | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O10 | B5 | ram:0x2f5009 + 0 | COPY | V5 | V6 | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O11 | B5 | ram:0x2f500a + 0 | CALL | V14 | — | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O12 | B6 | ram:0x2f500b + 0 | RETURN | V9 | — | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O13 | B7 | ram:0x2f500c + 0 | COPY | V15 | V7 | (true && RCX == 0x0:8) | exact under CFG |
| O14 | B7 | ram:0x2f500d + 0 | RETURN | V9 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_20:1 | O1 | — |  | yes |
| V2 | SSA output | u_21:1 | O3 | — |  | yes |
| V3 | SSA output | u_28:8 | O5 | — |  | yes |
| V4 | SSA output | RCX | O6 | — |  | yes |
| V5 | SSA output | u_28:8 | O9 | — |  | yes |
| V6 | SSA output | RCX | O10 | — |  | yes |
| V7 | SSA output | RAX | O13 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
| V10 | constant | 0x2f500c:8 | — | 0x2f500c |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | constant | 0x2f5008:8 | — | 0x2f5008 |  | yes |
| V13 | constant | 0x2f5100:8 | — | 0x2f5100 |  | yes |
| V14 | constant | 0x2f5200:8 | — | 0x2f5200 |  | yes |
| V15 | constant | 0xa1:8 | — | 0xa1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V1 | u_20:1 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V2 | u_21:1 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_SUB input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O6 COPY input[0] | V3 | u_28:8 |
| RCX (register offset 0x8, 8 bytes) | O9 INT_SUB input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 COPY input[0] | V5 | u_28:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| grounded_branching_return_A@ram:3100672/g:1/call:3100678:0 | 0 | O7 | V13 | 0x2f5100 | virtual target/effect relation resolved at query time |
| grounded_branching_return_A@ram:3100672/g:1/call:3100682:0 | 0 | O11 | V14 | 0x2f5200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function grounded_branching_return_B

Entry: ram:0x2f5100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t return_A(uint64_t value);
uint64_t return_B(uint64_t value) {
    if (value == 0U) return UINT64_C(0xb2);
    return return_A(value - 1U);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f5100 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2f5101 | 0 | CBRANCH | — | 0x2f5106:8, u_20:1 |
| ram:0x2f5102 | 0 | INT_SUB | u_28:8 | RCX, 0x1:8 |
| ram:0x2f5103 | 0 | COPY | RCX | u_28:8 |
| ram:0x2f5104 | 0 | CALL | — | 0x2f5000:8 |
| ram:0x2f5105 | 0 | RETURN | — | 0x0:8 |
| ram:0x2f5106 | 0 | COPY | RAX | 0xb2:8 |
| ram:0x2f5107 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x2f5100 … ram:0x2f5101\nops=2"]
F1_B2["B2\nram:0x2f5102 … ram:0x2f5104\nops=3"]
F1_B3["B3\nram:0x2f5105 … ram:0x2f5105\nops=1"]
F1_B4["B4\nram:0x2f5106 … ram:0x2f5107\nops=2"]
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
F1_V3["V3 SSA output\nRCX"]
F1_V4["V4 SSA output\nRAX"]
F1_V5["V5 local entry\nRCX"]
class F1_V5 entryPoint;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x2f5106:8\n0x2f5106"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x1:8\n0x1"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x2f5000:8\n0x2f5000"]
class F1_V9 constantValue;
F1_V10["V10 constant\n0xb2:8\n0xb2"]
class F1_V10 constantValue;
F1_O1["O1 INT_EQUAL\nB1"]
F1_O2["O2 CBRANCH\nB1"]
F1_O3["O3 INT_SUB\nB2"]
F1_O4["O4 COPY\nB2"]
F1_O5["O5 CALL\nB2"]
F1_O6["O6 RETURN\nB3"]
F1_O7["O7 COPY\nB4"]
F1_O8["O8 RETURN\nB4"]
F1_V5 -->|input 0| F1_O1
F1_V6 -->|input 1| F1_O1
F1_V7 -->|input 0| F1_O2
F1_O1 -->|writes u_20:1 / input 1| F1_O2
F1_V5 -->|input 0| F1_O3
F1_V8 -->|input 1| F1_O3
F1_O3 -->|writes u_28:8 / input 0| F1_O4
F1_O4 -->|writes RCX| F1_V3
F1_V9 -->|input 0| F1_O5
F1_V6 -->|input 0| F1_O6
F1_V10 -->|input 0| F1_O7
F1_O7 -->|writes RAX| F1_V4
F1_V6 -->|input 0| F1_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f5100 + 0 | INT_EQUAL | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f5101 + 0 | CBRANCH | V7, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f5102 + 0 | INT_SUB | V5, V8 | V2 | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x2f5103 + 0 | COPY | V2 | V3 | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B2 | ram:0x2f5104 + 0 | CALL | V9 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B3 | ram:0x2f5105 + 0 | RETURN | V6 | — | (true && RCX != 0x0:8) | exact under CFG |
| O7 | B4 | ram:0x2f5106 + 0 | COPY | V10 | V4 | (true && RCX == 0x0:8) | exact under CFG |
| O8 | B4 | ram:0x2f5107 + 0 | RETURN | V6 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_20:1 | O1 | — |  | yes |
| V2 | SSA output | u_28:8 | O3 | — |  | yes |
| V3 | SSA output | RCX | O4 | — |  | yes |
| V4 | SSA output | RAX | O7 | — |  | yes |
| V5 | local entry | RCX | — | — |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
| V7 | constant | 0x2f5106:8 | — | 0x2f5106 |  | yes |
| V8 | constant | 0x1:8 | — | 0x1 |  | yes |
| V9 | constant | 0x2f5000:8 | — | 0x2f5000 |  | yes |
| V10 | constant | 0xb2:8 | — | 0xb2 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V1 | u_20:1 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_SUB input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 COPY input[0] | V2 | u_28:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| grounded_branching_return_B@ram:3100928/g:2/call:3100932:0 | 0 | O5 | V9 | 0x2f5000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function grounded_branching_return_C

Entry: ram:0x2f5200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t return_A(uint64_t value);
uint64_t return_C(uint64_t value) {
    if (value == 0U) return UINT64_C(0xc3);
    return return_A(value - 1U);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f5200 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2f5201 | 0 | CBRANCH | — | 0x2f5206:8, u_20:1 |
| ram:0x2f5202 | 0 | INT_SUB | u_28:8 | RCX, 0x1:8 |
| ram:0x2f5203 | 0 | COPY | RCX | u_28:8 |
| ram:0x2f5204 | 0 | CALL | — | 0x2f5000:8 |
| ram:0x2f5205 | 0 | RETURN | — | 0x0:8 |
| ram:0x2f5206 | 0 | COPY | RAX | 0xc3:8 |
| ram:0x2f5207 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x2f5200 … ram:0x2f5201\nops=2"]
F2_B2["B2\nram:0x2f5202 … ram:0x2f5204\nops=3"]
F2_B3["B3\nram:0x2f5205 … ram:0x2f5205\nops=1"]
F2_B4["B4\nram:0x2f5206 … ram:0x2f5207\nops=2"]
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
F2_V3["V3 SSA output\nRCX"]
F2_V4["V4 SSA output\nRAX"]
F2_V5["V5 local entry\nRCX"]
class F2_V5 entryPoint;
F2_V6["V6 constant\n0x0:8\n0x0"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0x2f5206:8\n0x2f5206"]
class F2_V7 constantValue;
F2_V8["V8 constant\n0x1:8\n0x1"]
class F2_V8 constantValue;
F2_V9["V9 constant\n0x2f5000:8\n0x2f5000"]
class F2_V9 constantValue;
F2_V10["V10 constant\n0xc3:8\n0xc3"]
class F2_V10 constantValue;
F2_O1["O1 INT_EQUAL\nB1"]
F2_O2["O2 CBRANCH\nB1"]
F2_O3["O3 INT_SUB\nB2"]
F2_O4["O4 COPY\nB2"]
F2_O5["O5 CALL\nB2"]
F2_O6["O6 RETURN\nB3"]
F2_O7["O7 COPY\nB4"]
F2_O8["O8 RETURN\nB4"]
F2_V5 -->|input 0| F2_O1
F2_V6 -->|input 1| F2_O1
F2_V7 -->|input 0| F2_O2
F2_O1 -->|writes u_20:1 / input 1| F2_O2
F2_V5 -->|input 0| F2_O3
F2_V8 -->|input 1| F2_O3
F2_O3 -->|writes u_28:8 / input 0| F2_O4
F2_O4 -->|writes RCX| F2_V3
F2_V9 -->|input 0| F2_O5
F2_V6 -->|input 0| F2_O6
F2_V10 -->|input 0| F2_O7
F2_O7 -->|writes RAX| F2_V4
F2_V6 -->|input 0| F2_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f5200 + 0 | INT_EQUAL | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f5201 + 0 | CBRANCH | V7, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f5202 + 0 | INT_SUB | V5, V8 | V2 | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x2f5203 + 0 | COPY | V2 | V3 | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B2 | ram:0x2f5204 + 0 | CALL | V9 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B3 | ram:0x2f5205 + 0 | RETURN | V6 | — | (true && RCX != 0x0:8) | exact under CFG |
| O7 | B4 | ram:0x2f5206 + 0 | COPY | V10 | V4 | (true && RCX == 0x0:8) | exact under CFG |
| O8 | B4 | ram:0x2f5207 + 0 | RETURN | V6 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_20:1 | O1 | — |  | yes |
| V2 | SSA output | u_28:8 | O3 | — |  | yes |
| V3 | SSA output | RCX | O4 | — |  | yes |
| V4 | SSA output | RAX | O7 | — |  | yes |
| V5 | local entry | RCX | — | — |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
| V7 | constant | 0x2f5206:8 | — | 0x2f5206 |  | yes |
| V8 | constant | 0x1:8 | — | 0x1 |  | yes |
| V9 | constant | 0x2f5000:8 | — | 0x2f5000 |  | yes |
| V10 | constant | 0xc3:8 | — | 0xc3 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V1 | u_20:1 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_SUB input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 COPY input[0] | V2 | u_28:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| grounded_branching_return_C@ram:3101184/g:3/call:3101188:0 | 0 | O5 | V9 | 0x2f5000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function grounded_branching_return_caller

Entry: ram:0x2f5300; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t caller(void) {
    return return_A(unknown_input);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f5300 | 0 | CALL | — | 0x2f5000:8 |
| ram:0x2f5301 | 0 | COPY | u_40:8 | RAX |
| ram:0x2f5302 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x2f5300 … ram:0x2f5300\nops=1"]
F3_B2["B2\nram:0x2f5301 … ram:0x2f5302\nops=2"]
F3_ENTRY -->|entry e1| F3_B1
F3_B1 -->|e2 unconditional / in-slot 0| F3_B2
class F3_ENTRY entryPoint;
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
F3_V1["V1 call effect\nRAX"]
F3_V2["V2 SSA output\nu_40:8"]
F3_V3["V3 constant\n0x2f5000:8\n0x2f5000"]
class F3_V3 constantValue;
F3_V4["V4 constant\n0x0:8\n0x0"]
class F3_V4 constantValue;
F3_O1["O1 CALL\nB1"]
F3_O2["O2 COPY\nB2"]
F3_O3["O3 RETURN\nB2"]
F3_V3 -->|input 0| F3_O1
F3_V1 -->|input 0| F3_O2
F3_O2 -->|writes u_40:8| F3_V2
F3_V4 -->|input 0| F3_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f5300 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f5301 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x2f5302 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_40:8 | O2 | — |  | yes |
| V3 | constant | 0x2f5000:8 | — | 0x2f5000 |  | yes |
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
| grounded_branching_return_caller@ram:3101440/g:4/call:3101440:0 | 0 | O1 | V3 | 0x2f5000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: grounded_branching_return_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **22**; nodes: **15**; edges: **29**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V7(["grounded_branching_return_A / V7 SSA output<br/>RAX<br/>def O13"])
F0_V15(["grounded_branching_return_A / V15 constant<br/>0xa1:8<br/>0xa1"])
class F0_V15 constantValue;
F0_O7["grounded_branching_return_A / O7 CALL<br/>ram:0x2f5006<br/>inputs 0x2f5100:8"]
F0_O11["grounded_branching_return_A / O11 CALL<br/>ram:0x2f500a<br/>inputs 0x2f5200:8"]
F0_O13["grounded_branching_return_A / O13 COPY<br/>ram:0x2f500c<br/>writes RAX<br/>inputs 0xa1:8"]
F1_V4(["grounded_branching_return_B / V4 SSA output<br/>RAX<br/>def O7"])
F1_V10(["grounded_branching_return_B / V10 constant<br/>0xb2:8<br/>0xb2"])
class F1_V10 constantValue;
F1_O5["grounded_branching_return_B / O5 CALL<br/>ram:0x2f5104<br/>inputs 0x2f5000:8"]
F1_O7["grounded_branching_return_B / O7 COPY<br/>ram:0x2f5106<br/>writes RAX<br/>inputs 0xb2:8"]
F2_V4(["grounded_branching_return_C / V4 SSA output<br/>RAX<br/>def O7"])
F2_V10(["grounded_branching_return_C / V10 constant<br/>0xc3:8<br/>0xc3"])
class F2_V10 constantValue;
F2_O5["grounded_branching_return_C / O5 CALL<br/>ram:0x2f5204<br/>inputs 0x2f5000:8"]
F2_O7["grounded_branching_return_C / O7 COPY<br/>ram:0x2f5206<br/>writes RAX<br/>inputs 0xc3:8"]
F3_V1(("grounded_branching_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F3_V1 traversalOrigin;
F3_O1["grounded_branching_return_caller / O1 CALL<br/>ram:0x2f5300<br/>inputs 0x2f5000:8"]
F3_V1 -.->|call effect / return state / may / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;grounded_branching_return_B@ram:3100928&#41;&#41; / call chain grounded_branching_return_caller@ram:3101440/g:4/call:3101440:0| F0_V7
F3_V1 -.->|call effect / return state / may / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;grounded_branching_return_C@ram:3101184&#41;&#41; / call chain grounded_branching_return_caller@ram:3101440/g:4/call:3101440:0| F0_V7
F3_V1 -.->|call effect / return state / may / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain grounded_branching_return_caller@ram:3101440/g:4/call:3101440:0| F0_V7
F0_O13 -->|value / def-use / must / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;grounded_branching_return_B@ram:3100928&#41;&#41; / call chain grounded_branching_return_caller@ram:3101440/g:4/call:3101440:0| F0_V15
F0_O13 -->|value / def-use / must / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;grounded_branching_return_C@ram:3101184&#41;&#41; / call chain grounded_branching_return_caller@ram:3101440/g:4/call:3101440:0| F0_V15
F0_O13 -->|value / def-use / must / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain grounded_branching_return_caller@ram:3101440/g:4/call:3101440:0| F0_V15
F2_O5 -.->|call effect / return state / may / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;grounded_branching_return_C@ram:3101184&#41;&#41;| F0_O7
F3_O1 -.->|call effect / return state / may / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;grounded_branching_return_B@ram:3100928&#41;&#41;| F0_O7
F1_O5 -.->|call effect / return state / may / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;grounded_branching_return_B@ram:3100928&#41;&#41;| F0_O11
F3_O1 -.->|call effect / return state / may / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;grounded_branching_return_C@ram:3101184&#41;&#41;| F0_O11
F0_V7 -->|value / def-use / must / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;grounded_branching_return_B@ram:3100928&#41;&#41; / call chain grounded_branching_return_caller@ram:3101440/g:4/call:3101440:0| F0_O13
F0_V7 -->|value / def-use / must / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;grounded_branching_return_C@ram:3101184&#41;&#41; / call chain grounded_branching_return_caller@ram:3101440/g:4/call:3101440:0| F0_O13
F0_V7 -->|value / def-use / must / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain grounded_branching_return_caller@ram:3101440/g:4/call:3101440:0| F0_O13
F0_O7 -.->|call effect / return state / may / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;grounded_branching_return_B@ram:3100928&#41;&#41;| F1_V4
F0_O7 -.->|call effect / return state / may / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;grounded_branching_return_C@ram:3101184&#41;&#41;| F1_V4
F1_O7 -->|value / def-use / must / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;grounded_branching_return_B@ram:3100928&#41;&#41; / call chain grounded_branching_return_caller@ram:3101440/g:4/call:3101440:0 -&gt; grounded_branching_return_A@ram:3100672/g:1/call:3100678:0| F1_V10
F1_O7 -->|value / def-use / must / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;grounded_branching_return_C@ram:3101184&#41;&#41; / call chain grounded_branching_return_caller@ram:3101440/g:4/call:3101440:0 -&gt; grounded_branching_return_A@ram:3100672/g:1/call:3100682:0 -&gt; grounded_branching_return_C@ram:3101184/g:3/call:3101188:0 -&gt; grounded_branching_return_A@ram:3100672/g:1/call:3100678:0| F1_V10
F0_O7 -.->|call effect / return state / may / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;grounded_branching_return_B@ram:3100928&#41;&#41;| F1_O5
F1_V4 -->|value / def-use / must / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;grounded_branching_return_B@ram:3100928&#41;&#41; / call chain grounded_branching_return_caller@ram:3101440/g:4/call:3101440:0 -&gt; grounded_branching_return_A@ram:3100672/g:1/call:3100678:0| F1_O7
F1_V4 -->|value / def-use / must / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;grounded_branching_return_C@ram:3101184&#41;&#41; / call chain grounded_branching_return_caller@ram:3101440/g:4/call:3101440:0 -&gt; grounded_branching_return_A@ram:3100672/g:1/call:3100682:0 -&gt; grounded_branching_return_C@ram:3101184/g:3/call:3101188:0 -&gt; grounded_branching_return_A@ram:3100672/g:1/call:3100678:0| F1_O7
F0_O11 -.->|call effect / return state / may / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;grounded_branching_return_B@ram:3100928&#41;&#41;| F2_V4
F0_O11 -.->|call effect / return state / may / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;grounded_branching_return_C@ram:3101184&#41;&#41;| F2_V4
F2_O7 -->|value / def-use / must / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;grounded_branching_return_B@ram:3100928&#41;&#41; / call chain grounded_branching_return_caller@ram:3101440/g:4/call:3101440:0 -&gt; grounded_branching_return_A@ram:3100672/g:1/call:3100678:0 -&gt; grounded_branching_return_B@ram:3100928/g:2/call:3100932:0 -&gt; grounded_branching_return_A@ram:3100672/g:1/call:3100682:0| F2_V10
F2_O7 -->|value / def-use / must / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;grounded_branching_return_C@ram:3101184&#41;&#41; / call chain grounded_branching_return_caller@ram:3101440/g:4/call:3101440:0 -&gt; grounded_branching_return_A@ram:3100672/g:1/call:3100682:0| F2_V10
F0_O11 -.->|call effect / return state / may / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;grounded_branching_return_C@ram:3101184&#41;&#41;| F2_O5
F2_V4 -->|value / def-use / must / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;grounded_branching_return_B@ram:3100928&#41;&#41; / call chain grounded_branching_return_caller@ram:3101440/g:4/call:3101440:0 -&gt; grounded_branching_return_A@ram:3100672/g:1/call:3100678:0 -&gt; grounded_branching_return_B@ram:3100928/g:2/call:3100932:0 -&gt; grounded_branching_return_A@ram:3100672/g:1/call:3100682:0| F2_O7
F2_V4 -->|value / def-use / must / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;grounded_branching_return_C@ram:3101184&#41;&#41; / call chain grounded_branching_return_caller@ram:3101440/g:4/call:3101440:0 -&gt; grounded_branching_return_A@ram:3100672/g:1/call:3100682:0| F2_O7
F3_V1 -.->|call effect / return state / may / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;grounded_branching_return_B@ram:3100928&#41;&#41;| F3_O1
F3_V1 -.->|call effect / return state / may / &#40;target&#40;grounded_branching_return_A@ram:3100672&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;grounded_branching_return_C@ram:3101184&#41;&#41;| F3_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V1(("grounded_branching_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F3_V1 traversalOrigin;
F3_V2(["grounded_branching_return_caller / V2 SSA output<br/>u_40:8<br/>def O2"])
F3_O2["grounded_branching_return_caller / O2 COPY<br/>ram:0x2f5301<br/>writes u_40:8<br/>inputs RAX"]
F3_V1 -->|value / def-use / must| F3_O2
F3_O2 -->|value / def-use / must| F3_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
