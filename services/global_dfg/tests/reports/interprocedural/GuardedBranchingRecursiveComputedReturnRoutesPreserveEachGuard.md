# Global DFG Integration Report: GuardedBranchingRecursiveComputedReturnRoutesPreserveEachGuard

A self-recursive function returns a literal at zero. One branch recursively returns the child value minus two; another returns the child value plus three. The resolver must retain branch-specific symbolic producers, guards, and call provenance.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["guarded_recursive_computed_return<br/>ram:0x2f8100"])
CALL_F1(["guarded_recursive_computed_return_caller<br/>ram:0x2f8200"])
CALL_F0 -->|O7 at ram:0x2f8106 / direct| CALL_F0
CALL_F0 -->|O12 at ram:0x2f810b / direct| CALL_F0
CALL_F1 -->|O1 at ram:0x2f8200 / direct| CALL_F0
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
| guarded_recursive_computed_return | none | no | none |
| guarded_recursive_computed_return_caller | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| guarded_recursive_computed_return | ram:0x2f8100 | 7 | 16 | 20 | 2 | 0 | yes |
| guarded_recursive_computed_return_caller | ram:0x2f8200 | 2 | 3 | 4 | 1 | 0 | yes |

## Query observations

- One recursive function has three exclusive return paths: a literal base, recursive RAX + 3, and recursive RAX - 2.
- The optimized SCC summary retains all exact SSA producers and keeps the arithmetic branches under distinct guards.
- The arithmetic operations and their own recursive call instructions remain provenance; no computed path is made into a literal.
- The recursive-reference mode retains the same three producers and agrees on their route guards for this finite fixture.
- Backward traversal from the caller RAX effect reaches each branch producer, and forward traversal reaches its consumer.

## Function guarded_recursive_computed_return

Entry: ram:0x2f8100; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t guarded_recursive_computed_return(uint64_t value) {
    if (value == 0U) return UINT64_C(0x51);
    if (value == 1U) return guarded_recursive_computed_return(value - 1U) - 2U;
    return guarded_recursive_computed_return(value - 1U) + 3U;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f8100 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2f8101 | 0 | CBRANCH | — | 0x2f810e:8, u_20:1 |
| ram:0x2f8102 | 0 | INT_EQUAL | u_21:1 | RCX, 0x1:8 |
| ram:0x2f8103 | 0 | CBRANCH | — | 0x2f8109:8, u_21:1 |
| ram:0x2f8104 | 0 | INT_SUB | u_28:8 | RCX, 0x1:8 |
| ram:0x2f8105 | 0 | COPY | RCX | u_28:8 |
| ram:0x2f8106 | 0 | CALL | — | 0x2f8100:8 |
| ram:0x2f8107 | 0 | INT_ADD | RAX | RAX, 0x3:8 |
| ram:0x2f8108 | 0 | RETURN | — | 0x0:8 |
| ram:0x2f8109 | 0 | INT_SUB | u_28:8 | RCX, 0x1:8 |
| ram:0x2f810a | 0 | COPY | RCX | u_28:8 |
| ram:0x2f810b | 0 | CALL | — | 0x2f8100:8 |
| ram:0x2f810c | 0 | INT_SUB | RAX | RAX, 0x2:8 |
| ram:0x2f810d | 0 | RETURN | — | 0x0:8 |
| ram:0x2f810e | 0 | COPY | RAX | 0x51:8 |
| ram:0x2f810f | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x2f8100 … ram:0x2f8101\nops=2"]
F0_B2["B2\nram:0x2f8102 … ram:0x2f8103\nops=2"]
F0_B3["B3\nram:0x2f8104 … ram:0x2f8106\nops=3"]
F0_B4["B4\nram:0x2f8107 … ram:0x2f8108\nops=2"]
F0_B5["B5\nram:0x2f8109 … ram:0x2f810b\nops=3"]
F0_B6["B6\nram:0x2f810c … ram:0x2f810d\nops=2"]
F0_B7["B7\nram:0x2f810e … ram:0x2f810f\nops=2"]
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
F0_V1["V1 call effect\nRAX"]
F0_V2["V2 call effect\nRAX"]
F0_V6["V6 SSA output\nRCX"]
F0_V7["V7 SSA output\nRAX"]
F0_V9["V9 SSA output\nRCX"]
F0_V10["V10 SSA output\nRAX"]
F0_V11["V11 SSA output\nRAX"]
F0_V12["V12 local entry\nRCX"]
class F0_V12 entryPoint;
F0_V13["V13 constant\n0x0:8\n0x0"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x2f810e:8\n0x2f810e"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x1:8\n0x1"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x2f8109:8\n0x2f8109"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0x2f8100:8\n0x2f8100"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x3:8\n0x3"]
class F0_V18 constantValue;
F0_V19["V19 constant\n0x2:8\n0x2"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0x51:8\n0x51"]
class F0_V20 constantValue;
F0_O1["O1 INT_EQUAL\nB1"]
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 INT_EQUAL\nB2"]
F0_O4["O4 CBRANCH\nB2"]
F0_O5["O5 INT_SUB\nB3"]
F0_O6["O6 COPY\nB3"]
F0_O7["O7 CALL\nB3"]
F0_O8["O8 INT_ADD\nB4"]
F0_O9["O9 RETURN\nB4"]
F0_O10["O10 INT_SUB\nB5"]
F0_O11["O11 COPY\nB5"]
F0_O12["O12 CALL\nB5"]
F0_O13["O13 INT_SUB\nB6"]
F0_O14["O14 RETURN\nB6"]
F0_O15["O15 COPY\nB7"]
F0_O16["O16 RETURN\nB7"]
F0_V12 -->|input 0| F0_O1
F0_V13 -->|input 1| F0_O1
F0_V14 -->|input 0| F0_O2
F0_O1 -->|writes u_20:1 / input 1| F0_O2
F0_V12 -->|input 0| F0_O3
F0_V15 -->|input 1| F0_O3
F0_V16 -->|input 0| F0_O4
F0_O3 -->|writes u_21:1 / input 1| F0_O4
F0_V12 -->|input 0| F0_O5
F0_V15 -->|input 1| F0_O5
F0_O5 -->|writes u_28:8 / input 0| F0_O6
F0_O6 -->|writes RCX| F0_V6
F0_V17 -->|input 0| F0_O7
F0_V1 -->|input 0| F0_O8
F0_V18 -->|input 1| F0_O8
F0_O8 -->|writes RAX| F0_V7
F0_V13 -->|input 0| F0_O9
F0_V12 -->|input 0| F0_O10
F0_V15 -->|input 1| F0_O10
F0_O10 -->|writes u_28:8 / input 0| F0_O11
F0_O11 -->|writes RCX| F0_V9
F0_V17 -->|input 0| F0_O12
F0_V2 -->|input 0| F0_O13
F0_V19 -->|input 1| F0_O13
F0_O13 -->|writes RAX| F0_V10
F0_V13 -->|input 0| F0_O14
F0_V20 -->|input 0| F0_O15
F0_O15 -->|writes RAX| F0_V11
F0_V13 -->|input 0| F0_O16
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f8100 + 0 | INT_EQUAL | V12, V13 | V3 | true | exact under CFG |
| O2 | B1 | ram:0x2f8101 + 0 | CBRANCH | V14, V3 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f8102 + 0 | INT_EQUAL | V12, V15 | V4 | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x2f8103 + 0 | CBRANCH | V16, V4 | — | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0x2f8104 + 0 | INT_SUB | V12, V15 | V5 | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O6 | B3 | ram:0x2f8105 + 0 | COPY | V5 | V6 | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O7 | B3 | ram:0x2f8106 + 0 | CALL | V17 | — | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O8 | B4 | ram:0x2f8107 + 0 | INT_ADD | V1, V18 | V7 | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O9 | B4 | ram:0x2f8108 + 0 | RETURN | V13 | — | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O10 | B5 | ram:0x2f8109 + 0 | INT_SUB | V12, V15 | V8 | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O11 | B5 | ram:0x2f810a + 0 | COPY | V8 | V9 | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O12 | B5 | ram:0x2f810b + 0 | CALL | V17 | — | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O13 | B6 | ram:0x2f810c + 0 | INT_SUB | V2, V19 | V10 | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O14 | B6 | ram:0x2f810d + 0 | RETURN | V13 | — | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O15 | B7 | ram:0x2f810e + 0 | COPY | V20 | V11 | (true && RCX == 0x0:8) | exact under CFG |
| O16 | B7 | ram:0x2f810f + 0 | RETURN | V13 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O7 | — |  | yes |
| V2 | call effect | RAX | O12 | — |  | yes |
| V3 | SSA output | u_20:1 | O1 | — |  | yes |
| V4 | SSA output | u_21:1 | O3 | — |  | yes |
| V5 | SSA output | u_28:8 | O5 | — |  | yes |
| V6 | SSA output | RCX | O6 | — |  | yes |
| V7 | SSA output | RAX | O8 | — |  | yes |
| V8 | SSA output | u_28:8 | O10 | — |  | yes |
| V9 | SSA output | RCX | O11 | — |  | yes |
| V10 | SSA output | RAX | O13 | — |  | yes |
| V11 | SSA output | RAX | O15 | — |  | yes |
| V12 | local entry | RCX | — | — |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
| V14 | constant | 0x2f810e:8 | — | 0x2f810e |  | yes |
| V15 | constant | 0x1:8 | — | 0x1 |  | yes |
| V16 | constant | 0x2f8109:8 | — | 0x2f8109 |  | yes |
| V17 | constant | 0x2f8100:8 | — | 0x2f8100 |  | yes |
| V18 | constant | 0x3:8 | — | 0x3 |  | yes |
| V19 | constant | 0x2:8 | — | 0x2 |  | yes |
| V20 | constant | 0x51:8 | — | 0x51 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V12 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V3 | u_20:1 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V12 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V4 | u_21:1 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_SUB input[0] | V12 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O6 COPY input[0] | V5 | u_28:8 |
| RCX (register offset 0x8, 8 bytes) | O10 INT_SUB input[0] | V12 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O11 COPY input[0] | V8 | u_28:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 | 0 | O7 | V17 | 0x2f8100 | virtual target/effect relation resolved at query time |
| guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 | 0 | O12 | V17 | 0x2f8100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function guarded_recursive_computed_return_caller

Entry: ram:0x2f8200; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t caller(void) {
    return guarded_recursive_computed_return(unknown_value);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f8200 | 0 | CALL | — | 0x2f8100:8 |
| ram:0x2f8201 | 0 | COPY | u_40:8 | RAX |
| ram:0x2f8202 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x2f8200 … ram:0x2f8200\nops=1"]
F1_B2["B2\nram:0x2f8201 … ram:0x2f8202\nops=2"]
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
F1_V1["V1 call effect\nRAX"]
F1_V2["V2 SSA output\nu_40:8"]
F1_V3["V3 constant\n0x2f8100:8\n0x2f8100"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x0:8\n0x0"]
class F1_V4 constantValue;
F1_O1["O1 CALL\nB1"]
F1_O2["O2 COPY\nB2"]
F1_O3["O3 RETURN\nB2"]
F1_V3 -->|input 0| F1_O1
F1_V1 -->|input 0| F1_O2
F1_O2 -->|writes u_40:8| F1_V2
F1_V4 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f8200 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f8201 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x2f8202 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_40:8 | O2 | — |  | yes |
| V3 | constant | 0x2f8100:8 | — | 0x2f8100 |  | yes |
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
| guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 | 0 | O1 | V3 | 0x2f8100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: guarded_recursive_computed_return_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **78**; nodes: **12**; edges: **77**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["guarded_recursive_computed_return / V1 call effect<br/>RAX<br/>def O7"])
F0_V2(["guarded_recursive_computed_return / V2 call effect<br/>RAX<br/>def O12"])
F0_V7(["guarded_recursive_computed_return / V7 SSA output<br/>RAX<br/>def O8"])
F0_V10(["guarded_recursive_computed_return / V10 SSA output<br/>RAX<br/>def O13"])
F0_V11(["guarded_recursive_computed_return / V11 SSA output<br/>RAX<br/>def O15"])
F0_V18(["guarded_recursive_computed_return / V18 constant<br/>0x3:8<br/>0x3"])
class F0_V18 constantValue;
F0_V19(["guarded_recursive_computed_return / V19 constant<br/>0x2:8<br/>0x2"])
class F0_V19 constantValue;
F0_V20(["guarded_recursive_computed_return / V20 constant<br/>0x51:8<br/>0x51"])
class F0_V20 constantValue;
F0_O8["guarded_recursive_computed_return / O8 INT_ADD<br/>ram:0x2f8107<br/>writes RAX<br/>inputs RAX, 0x3:8"]
F0_O13["guarded_recursive_computed_return / O13 INT_SUB<br/>ram:0x2f810c<br/>writes RAX<br/>inputs RAX, 0x2:8"]
F0_O15["guarded_recursive_computed_return / O15 COPY<br/>ram:0x2f810e<br/>writes RAX<br/>inputs 0x51:8"]
F1_V1(("guarded_recursive_computed_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F0_O8 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V1
F0_O8 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0| F0_V1
F0_O8 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V1
F0_O8 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V1
F0_O8 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V1
F0_O8 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V1
F0_O8 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V1
F0_O13 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V2
F0_O13 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V2
F0_O13 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V2
F0_O13 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V2
F0_O13 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0| F0_V2
F0_O13 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V2
F0_O13 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V2
F0_V1 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V7
F0_V1 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V7
F0_V1 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V7
F0_V2 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V7
F0_V2 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V7
F0_V2 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V7
F1_V1 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0| F0_V7
F0_V1 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V10
F0_V1 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V10
F0_V1 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V10
F0_V2 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V10
F0_V2 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V10
F0_V2 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V10
F1_V1 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0| F0_V10
F0_V1 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V11
F0_V1 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V11
F0_V1 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V11
F0_V2 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V11
F0_V2 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V11
F0_V2 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V11
F1_V1 -.->|call effect / return state / may / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0| F0_V11
F0_O8 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V18
F0_O8 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0| F0_V18
F0_O8 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V18
F0_O8 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V18
F0_O8 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V18
F0_O8 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V18
F0_O8 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V18
F0_O13 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V19
F0_O13 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V19
F0_O13 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V19
F0_O13 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V19
F0_O13 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0| F0_V19
F0_O13 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V19
F0_O13 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V19
F0_O15 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V20
F0_O15 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V20
F0_O15 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V20
F0_O15 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_V20
F0_O15 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V20
F0_O15 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_V20
F0_O15 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0| F0_V20
F0_V7 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_O8
F0_V7 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0| F0_O8
F0_V7 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_O8
F0_V7 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_O8
F0_V7 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_O8
F0_V7 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_O8
F0_V7 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_O8
F0_V10 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_O13
F0_V10 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_O13
F0_V10 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_O13
F0_V10 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_O13
F0_V10 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0| F0_O13
F0_V10 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_O13
F0_V10 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_O13
F0_V11 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_O15
F0_V11 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_O15
F0_V11 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_O15
F0_V11 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113222:0| F0_O15
F0_V11 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_O15
F0_V11 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0 -&gt; guarded_recursive_computed_return@ram:3113216/g:1/call:3113227:0| F0_O15
F0_V11 -->|value / def-use / must / &#40;target&#40;guarded_recursive_computed_return@ram:3113216&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_recursive_computed_return_caller@ram:3113472/g:2/call:3113472:0| F0_O15
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_budget<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(("guarded_recursive_computed_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_V2(["guarded_recursive_computed_return_caller / V2 SSA output<br/>u_40:8<br/>def O2"])
F1_O2["guarded_recursive_computed_return_caller / O2 COPY<br/>ram:0x2f8201<br/>writes u_40:8<br/>inputs RAX"]
F1_V1 -->|value / def-use / must| F1_O2
F1_O2 -->|value / def-use / must| F1_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
