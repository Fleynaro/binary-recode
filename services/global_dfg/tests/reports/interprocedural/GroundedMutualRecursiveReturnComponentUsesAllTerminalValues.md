# Global DFG Integration Report: GroundedMutualRecursiveReturnComponentUsesAllTerminalValues

Three functions call one another in a cycle. Each has a branch-local base return and otherwise returns the next function's RAX unchanged. The component fixed point must recover all three grounded return producers without treating the cycle itself as a source.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["grounded_mutual_return_A<br/>ram:0x2f3000"])
CALL_F1(["grounded_mutual_return_B<br/>ram:0x2f3100"])
CALL_F2(["grounded_mutual_return_C<br/>ram:0x2f3200"])
CALL_F3(["grounded_mutual_return_caller<br/>ram:0x2f3300"])
CALL_F0 -->|O5 at ram:0x2f3004 / direct| CALL_F1
CALL_F1 -->|O5 at ram:0x2f3104 / direct| CALL_F2
CALL_F2 -->|O5 at ram:0x2f3204 / direct| CALL_F0
CALL_F3 -->|O1 at ram:0x2f3300 / direct| CALL_F0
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
| grounded_mutual_return_A | none | no | none |
| grounded_mutual_return_B | none | no | none |
| grounded_mutual_return_C | none | no | none |
| grounded_mutual_return_caller | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| grounded_mutual_return_A | ram:0x2f3000 | 4 | 8 | 10 | 1 | 0 | yes |
| grounded_mutual_return_B | ram:0x2f3100 | 4 | 8 | 10 | 1 | 0 | yes |
| grounded_mutual_return_C | ram:0x2f3200 | 4 | 8 | 10 | 1 | 0 | yes |
| grounded_mutual_return_caller | ram:0x2f3300 | 2 | 3 | 4 | 1 | 0 | yes |

## Query observations

- The pinned call-component index places A, B, and C in one exact closed SCC; each local CFG has one direct internal CALL and no local cycle.
- A returns 0x41, B returns 0x52, and C returns 0x63 on independent base routes; their recursive routes relay RAX unchanged.
- All three grounded SSA producers are retained as May values; recursive activation predicates are widened while the caller's exact target selector remains, and no terminal depends on a recursive call effect.
- The recursive-reference mode independently contains all three grounded producers and an explicit Unknown cycle frontier.
- Backward traversal starts at the caller's RAX call effect and reaches the three component base producers; forward traversal reaches the caller's local RAX consumer.
- Arithmetic after a component CALL, indirect/open component edges, multiple local calls, and ungrounded cycles remain on the conservative resolver path.
- The component summary returned 3 alternatives from functions A, B, and C; the bounded reference result retained 4 alternatives and reason `call_depth_or_cycle`.

## Function grounded_mutual_return_A

Entry: ram:0x2f3000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t return_A(uint64_t value) {
    if (value == 0U) return UINT64_C(0x41);
    return return_B(value - 1U);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f3000 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2f3001 | 0 | CBRANCH | — | 0x2f3006:8, u_20:1 |
| ram:0x2f3002 | 0 | INT_SUB | u_28:8 | RCX, 0x1:8 |
| ram:0x2f3003 | 0 | COPY | RCX | u_28:8 |
| ram:0x2f3004 | 0 | CALL | — | 0x2f3100:8 |
| ram:0x2f3005 | 0 | RETURN | — | 0x0:8 |
| ram:0x2f3006 | 0 | COPY | RAX | 0x41:8 |
| ram:0x2f3007 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x2f3000 … ram:0x2f3001\nops=2"]
F0_B2["B2\nram:0x2f3002 … ram:0x2f3004\nops=3"]
F0_B3["B3\nram:0x2f3005 … ram:0x2f3005\nops=1"]
F0_B4["B4\nram:0x2f3006 … ram:0x2f3007\nops=2"]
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
F0_V3["V3 SSA output\nRCX"]
F0_V4["V4 SSA output\nRAX"]
F0_V5["V5 local entry\nRCX"]
class F0_V5 entryPoint;
F0_V6["V6 constant\n0x0:8\n0x0"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x2f3006:8\n0x2f3006"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x1:8\n0x1"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x2f3100:8\n0x2f3100"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x41:8\n0x41"]
class F0_V10 constantValue;
F0_O1["O1 INT_EQUAL\nB1"]
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 INT_SUB\nB2"]
F0_O4["O4 COPY\nB2"]
F0_O5["O5 CALL\nB2"]
F0_O6["O6 RETURN\nB3"]
F0_O7["O7 COPY\nB4"]
F0_O8["O8 RETURN\nB4"]
F0_V5 -->|input 0| F0_O1
F0_V6 -->|input 1| F0_O1
F0_V7 -->|input 0| F0_O2
F0_O1 -->|writes u_20:1 / input 1| F0_O2
F0_V5 -->|input 0| F0_O3
F0_V8 -->|input 1| F0_O3
F0_O3 -->|writes u_28:8 / input 0| F0_O4
F0_O4 -->|writes RCX| F0_V3
F0_V9 -->|input 0| F0_O5
F0_V6 -->|input 0| F0_O6
F0_V10 -->|input 0| F0_O7
F0_O7 -->|writes RAX| F0_V4
F0_V6 -->|input 0| F0_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f3000 + 0 | INT_EQUAL | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f3001 + 0 | CBRANCH | V7, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f3002 + 0 | INT_SUB | V5, V8 | V2 | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x2f3003 + 0 | COPY | V2 | V3 | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B2 | ram:0x2f3004 + 0 | CALL | V9 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B3 | ram:0x2f3005 + 0 | RETURN | V6 | — | (true && RCX != 0x0:8) | exact under CFG |
| O7 | B4 | ram:0x2f3006 + 0 | COPY | V10 | V4 | (true && RCX == 0x0:8) | exact under CFG |
| O8 | B4 | ram:0x2f3007 + 0 | RETURN | V6 | — | (true && RCX == 0x0:8) | exact under CFG |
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
| V7 | constant | 0x2f3006:8 | — | 0x2f3006 |  | yes |
| V8 | constant | 0x1:8 | — | 0x1 |  | yes |
| V9 | constant | 0x2f3100:8 | — | 0x2f3100 |  | yes |
| V10 | constant | 0x41:8 | — | 0x41 |  | yes |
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
| grounded_mutual_return_A@ram:3092480/g:1/call:3092484:0 | 0 | O5 | V9 | 0x2f3100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function grounded_mutual_return_B

Entry: ram:0x2f3100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t return_B(uint64_t value) {
    if (value == 0U) return UINT64_C(0x52);
    return return_C(value - 1U);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f3100 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2f3101 | 0 | CBRANCH | — | 0x2f3106:8, u_20:1 |
| ram:0x2f3102 | 0 | INT_SUB | u_28:8 | RCX, 0x1:8 |
| ram:0x2f3103 | 0 | COPY | RCX | u_28:8 |
| ram:0x2f3104 | 0 | CALL | — | 0x2f3200:8 |
| ram:0x2f3105 | 0 | RETURN | — | 0x0:8 |
| ram:0x2f3106 | 0 | COPY | RAX | 0x52:8 |
| ram:0x2f3107 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x2f3100 … ram:0x2f3101\nops=2"]
F1_B2["B2\nram:0x2f3102 … ram:0x2f3104\nops=3"]
F1_B3["B3\nram:0x2f3105 … ram:0x2f3105\nops=1"]
F1_B4["B4\nram:0x2f3106 … ram:0x2f3107\nops=2"]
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
F1_V7["V7 constant\n0x2f3106:8\n0x2f3106"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x1:8\n0x1"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x2f3200:8\n0x2f3200"]
class F1_V9 constantValue;
F1_V10["V10 constant\n0x52:8\n0x52"]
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
| O1 | B1 | ram:0x2f3100 + 0 | INT_EQUAL | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f3101 + 0 | CBRANCH | V7, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f3102 + 0 | INT_SUB | V5, V8 | V2 | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x2f3103 + 0 | COPY | V2 | V3 | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B2 | ram:0x2f3104 + 0 | CALL | V9 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B3 | ram:0x2f3105 + 0 | RETURN | V6 | — | (true && RCX != 0x0:8) | exact under CFG |
| O7 | B4 | ram:0x2f3106 + 0 | COPY | V10 | V4 | (true && RCX == 0x0:8) | exact under CFG |
| O8 | B4 | ram:0x2f3107 + 0 | RETURN | V6 | — | (true && RCX == 0x0:8) | exact under CFG |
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
| V7 | constant | 0x2f3106:8 | — | 0x2f3106 |  | yes |
| V8 | constant | 0x1:8 | — | 0x1 |  | yes |
| V9 | constant | 0x2f3200:8 | — | 0x2f3200 |  | yes |
| V10 | constant | 0x52:8 | — | 0x52 |  | yes |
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
| grounded_mutual_return_B@ram:3092736/g:2/call:3092740:0 | 0 | O5 | V9 | 0x2f3200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function grounded_mutual_return_C

Entry: ram:0x2f3200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t return_C(uint64_t value) {
    if (value == 0U) return UINT64_C(0x63);
    return return_A(value - 1U);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f3200 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2f3201 | 0 | CBRANCH | — | 0x2f3206:8, u_20:1 |
| ram:0x2f3202 | 0 | INT_SUB | u_28:8 | RCX, 0x1:8 |
| ram:0x2f3203 | 0 | COPY | RCX | u_28:8 |
| ram:0x2f3204 | 0 | CALL | — | 0x2f3000:8 |
| ram:0x2f3205 | 0 | RETURN | — | 0x0:8 |
| ram:0x2f3206 | 0 | COPY | RAX | 0x63:8 |
| ram:0x2f3207 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x2f3200 … ram:0x2f3201\nops=2"]
F2_B2["B2\nram:0x2f3202 … ram:0x2f3204\nops=3"]
F2_B3["B3\nram:0x2f3205 … ram:0x2f3205\nops=1"]
F2_B4["B4\nram:0x2f3206 … ram:0x2f3207\nops=2"]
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
F2_V7["V7 constant\n0x2f3206:8\n0x2f3206"]
class F2_V7 constantValue;
F2_V8["V8 constant\n0x1:8\n0x1"]
class F2_V8 constantValue;
F2_V9["V9 constant\n0x2f3000:8\n0x2f3000"]
class F2_V9 constantValue;
F2_V10["V10 constant\n0x63:8\n0x63"]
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
| O1 | B1 | ram:0x2f3200 + 0 | INT_EQUAL | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f3201 + 0 | CBRANCH | V7, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f3202 + 0 | INT_SUB | V5, V8 | V2 | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x2f3203 + 0 | COPY | V2 | V3 | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B2 | ram:0x2f3204 + 0 | CALL | V9 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B3 | ram:0x2f3205 + 0 | RETURN | V6 | — | (true && RCX != 0x0:8) | exact under CFG |
| O7 | B4 | ram:0x2f3206 + 0 | COPY | V10 | V4 | (true && RCX == 0x0:8) | exact under CFG |
| O8 | B4 | ram:0x2f3207 + 0 | RETURN | V6 | — | (true && RCX == 0x0:8) | exact under CFG |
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
| V7 | constant | 0x2f3206:8 | — | 0x2f3206 |  | yes |
| V8 | constant | 0x1:8 | — | 0x1 |  | yes |
| V9 | constant | 0x2f3000:8 | — | 0x2f3000 |  | yes |
| V10 | constant | 0x63:8 | — | 0x63 |  | yes |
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
| grounded_mutual_return_C@ram:3092992/g:3/call:3092996:0 | 0 | O5 | V9 | 0x2f3000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function grounded_mutual_return_caller

Entry: ram:0x2f3300; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t caller(void) {
    uint64_t result = return_A(unknown_input);
    return result;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f3300 | 0 | CALL | — | 0x2f3000:8 |
| ram:0x2f3301 | 0 | COPY | u_40:8 | RAX |
| ram:0x2f3302 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x2f3300 … ram:0x2f3300\nops=1"]
F3_B2["B2\nram:0x2f3301 … ram:0x2f3302\nops=2"]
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
F3_V3["V3 constant\n0x2f3000:8\n0x2f3000"]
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
| O1 | B1 | ram:0x2f3300 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f3301 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x2f3302 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_40:8 | O2 | — |  | yes |
| V3 | constant | 0x2f3000:8 | — | 0x2f3000 |  | yes |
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
| grounded_mutual_return_caller@ram:3093248/g:4/call:3093248:0 | 0 | O1 | V3 | 0x2f3000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: grounded_mutual_return_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **13**; nodes: **13**; edges: **15**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(["grounded_mutual_return_A / V4 SSA output<br/>RAX<br/>def O7"])
F0_V10(["grounded_mutual_return_A / V10 constant<br/>0x41:8<br/>0x41"])
class F0_V10 constantValue;
F0_O5["grounded_mutual_return_A / O5 CALL<br/>ram:0x2f3004<br/>inputs 0x2f3100:8"]
F0_O7["grounded_mutual_return_A / O7 COPY<br/>ram:0x2f3006<br/>writes RAX<br/>inputs 0x41:8"]
F1_V4(["grounded_mutual_return_B / V4 SSA output<br/>RAX<br/>def O7"])
F1_V10(["grounded_mutual_return_B / V10 constant<br/>0x52:8<br/>0x52"])
class F1_V10 constantValue;
F1_O5["grounded_mutual_return_B / O5 CALL<br/>ram:0x2f3104<br/>inputs 0x2f3200:8"]
F1_O7["grounded_mutual_return_B / O7 COPY<br/>ram:0x2f3106<br/>writes RAX<br/>inputs 0x52:8"]
F2_V4(["grounded_mutual_return_C / V4 SSA output<br/>RAX<br/>def O7"])
F2_V10(["grounded_mutual_return_C / V10 constant<br/>0x63:8<br/>0x63"])
class F2_V10 constantValue;
F2_O7["grounded_mutual_return_C / O7 COPY<br/>ram:0x2f3206<br/>writes RAX<br/>inputs 0x63:8"]
F3_V1(("grounded_mutual_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F3_V1 traversalOrigin;
F3_O1["grounded_mutual_return_caller / O1 CALL<br/>ram:0x2f3300<br/>inputs 0x2f3000:8"]
F3_V1 -.->|call effect / return state / may / &#40;target&#40;grounded_mutual_return_A@ram:3092480&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;grounded_mutual_return_B@ram:3092736&#41;&#41; / call chain grounded_mutual_return_caller@ram:3093248/g:4/call:3093248:0| F0_V4
F3_V1 -.->|call effect / return state / may / &#40;target&#40;grounded_mutual_return_A@ram:3092480&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain grounded_mutual_return_caller@ram:3093248/g:4/call:3093248:0| F0_V4
F0_O7 -->|value / def-use / must / &#40;target&#40;grounded_mutual_return_A@ram:3092480&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;grounded_mutual_return_B@ram:3092736&#41;&#41; / call chain grounded_mutual_return_caller@ram:3093248/g:4/call:3093248:0| F0_V10
F0_O7 -->|value / def-use / must / &#40;target&#40;grounded_mutual_return_A@ram:3092480&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain grounded_mutual_return_caller@ram:3093248/g:4/call:3093248:0| F0_V10
F3_O1 -.->|call effect / return state / may / &#40;target&#40;grounded_mutual_return_A@ram:3092480&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;grounded_mutual_return_B@ram:3092736&#41;&#41;| F0_O5
F0_V4 -->|value / def-use / must / &#40;target&#40;grounded_mutual_return_A@ram:3092480&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;grounded_mutual_return_B@ram:3092736&#41;&#41; / call chain grounded_mutual_return_caller@ram:3093248/g:4/call:3093248:0| F0_O7
F0_V4 -->|value / def-use / must / &#40;target&#40;grounded_mutual_return_A@ram:3092480&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain grounded_mutual_return_caller@ram:3093248/g:4/call:3093248:0| F0_O7
F0_O5 -.->|call effect / return state / may / &#40;target&#40;grounded_mutual_return_A@ram:3092480&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;grounded_mutual_return_B@ram:3092736&#41;&#41;| F1_V4
F1_O7 -->|value / def-use / must / &#40;target&#40;grounded_mutual_return_A@ram:3092480&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;grounded_mutual_return_B@ram:3092736&#41;&#41; / call chain grounded_mutual_return_caller@ram:3093248/g:4/call:3093248:0 -&gt; grounded_mutual_return_A@ram:3092480/g:1/call:3092484:0| F1_V10
F0_O5 -.->|call effect / return state / may / &#40;target&#40;grounded_mutual_return_A@ram:3092480&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;grounded_mutual_return_B@ram:3092736&#41;&#41;| F1_O5
F1_V4 -->|value / def-use / must / &#40;target&#40;grounded_mutual_return_A@ram:3092480&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;grounded_mutual_return_B@ram:3092736&#41;&#41; / call chain grounded_mutual_return_caller@ram:3093248/g:4/call:3093248:0 -&gt; grounded_mutual_return_A@ram:3092480/g:1/call:3092484:0| F1_O7
F1_O5 -.->|call effect / return state / may / &#40;target&#40;grounded_mutual_return_A@ram:3092480&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;grounded_mutual_return_B@ram:3092736&#41;&#41;| F2_V4
F2_O7 -->|value / def-use / must / &#40;target&#40;grounded_mutual_return_A@ram:3092480&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;grounded_mutual_return_B@ram:3092736&#41;&#41; / call chain grounded_mutual_return_caller@ram:3093248/g:4/call:3093248:0 -&gt; grounded_mutual_return_A@ram:3092480/g:1/call:3092484:0 -&gt; grounded_mutual_return_B@ram:3092736/g:2/call:3092740:0| F2_V10
F2_V4 -->|value / def-use / must / &#40;target&#40;grounded_mutual_return_A@ram:3092480&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;grounded_mutual_return_B@ram:3092736&#41;&#41; / call chain grounded_mutual_return_caller@ram:3093248/g:4/call:3093248:0 -&gt; grounded_mutual_return_A@ram:3092480/g:1/call:3092484:0 -&gt; grounded_mutual_return_B@ram:3092736/g:2/call:3092740:0| F2_O7
F3_V1 -.->|call effect / return state / may / &#40;target&#40;grounded_mutual_return_A@ram:3092480&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;grounded_mutual_return_B@ram:3092736&#41;&#41;| F3_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V1(("grounded_mutual_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F3_V1 traversalOrigin;
F3_V2(["grounded_mutual_return_caller / V2 SSA output<br/>u_40:8<br/>def O2"])
F3_O2["grounded_mutual_return_caller / O2 COPY<br/>ram:0x2f3301<br/>writes u_40:8<br/>inputs RAX"]
F3_V1 -->|value / def-use / must| F3_O2
F3_O2 -->|value / def-use / must| F3_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
