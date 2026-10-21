# Global DFG Integration Report: IndirectMutualRecursionPreservesGroundedReturnAndUpdatedParameter

A and B form a recursive query-time CALLIND cycle; A also targets independent leaf C and an open residual candidate. A decrements RCX and has a guarded 0x55 base return, while C returns 0x66. The report separates the recursive B route, C's grounded leaf, A's base case, and the unknown residual target.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["mutual_indirect_A<br/>ram:0x13500"])
CALL_F1(["mutual_indirect_B<br/>ram:0x13600"])
CALL_F2(["mutual_indirect_C<br/>ram:0x13700"])
CALL_F0 -->|O5 at ram:0x13504 / listed candidate| CALL_F1
CALL_F0 -->|O5 at ram:0x13504 / listed candidate| CALL_F2
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O5 at ram:0x13504 / residual unknown| CALL_UNKNOWN_F0_C0
CALL_F1 -->|O1 at ram:0x13600 / listed candidate| CALL_F0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| mutual_indirect_A | none | no | none |
| mutual_indirect_B | none | no | none |
| mutual_indirect_C | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| mutual_indirect_A | ram:0x13500 | 5 | 9 | 13 | 1 | 0 | yes |
| mutual_indirect_B | ram:0x13600 | 2 | 2 | 2 | 1 | 0 | yes |
| mutual_indirect_C | ram:0x13700 | 1 | 2 | 3 | 0 | 0 | yes |

## Query observations

- The initial closed overlay routes A to B and B back to A; the expanded overlay lists B and C plus a residual target.
- A passes the exact decrement COPY to B; B's recursive call reads B's own RCX local-entry value.
- The expanded overlay preserves both grounded returns, 0x55 from A and 0x66 from C, beside Unknown alternatives.
- The recursive-reference query retains both grounded values and the unresolved status after target expansion.
- B's exact transit body may use the relay summary, while A's guarded branch remains on the general resolver.
- Backward traversal reaches A and C's return producers and anchors the residual frontier to A's CALLIND.

## Function mutual_indirect_A

Entry: ram:0x13500; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t mutual_indirect_A(uint64_t value);
uint64_t mutual_indirect_B(uint64_t value);
uint64_t mutual_indirect_C(void);

uint64_t mutual_indirect_A(uint64_t value) {
    if (value == 0U) {
        return UINT64_C(0x55);
    }
    --value;
    return mutual_indirect_B(value); // known candidate beside a residual target
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13500 | 0 | INT_EQUAL | u_30:1 | RCX, 0x0:8 |
| ram:0x13501 | 0 | CBRANCH | — | 0x13507:8, u_30:1 |
| ram:0x13502 | 0 | INT_SUB | u_38:8 | RCX, 0x1:8 |
| ram:0x13503 | 0 | COPY | RCX | u_38:8 |
| ram:0x13504 | 0 | CALLIND | — | 0x13600:8 |
| ram:0x13505 | 0 | COPY | u_40:8 | RAX |
| ram:0x13506 | 0 | BRANCH | — | 0x13508:8 |
| ram:0x13507 | 0 | COPY | RAX | 0x55:8 |
| ram:0x13508 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x13500 … ram:0x13501\nops=2"]
F0_B2["B2\nram:0x13502 … ram:0x13504\nops=3"]
F0_B3["B3\nram:0x13505 … ram:0x13506\nops=2"]
F0_B4["B4\nram:0x13507 … ram:0x13507\nops=1"]
F0_B5["B5\nram:0x13508 … ram:0x13508\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B4
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 unconditional / in-slot 0| F0_B3
F0_B3 -->|e5 unconditional / in-slot 0| F0_B5
F0_B4 -->|e6 unconditional / in-slot 1| F0_B5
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
| e5 | B3 | 0 | B5 | 0 | unconditional | true | no |
| e6 | B4 | 0 | B5 | 1 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nRAX"]
F0_V4["V4 SSA output\nRCX"]
F0_V5["V5 SSA output\nu_40:8"]
F0_V6["V6 SSA output\nRAX"]
F0_V7["V7 local entry\nRCX"]
class F0_V7 entryPoint;
F0_V8["V8 constant\n0x0:8\n0x0"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x13507:8\n0x13507"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x1:8\n0x1"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x13600:8\n0x13600"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x13508:8\n0x13508"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x55:8\n0x55"]
class F0_V13 constantValue;
F0_O1["O1 INT_EQUAL\nB1"]
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 INT_SUB\nB2"]
F0_O4["O4 COPY\nB2"]
F0_O5["O5 CALLIND\nB2"]
F0_O6["O6 COPY\nB3"]
F0_O7["O7 BRANCH\nB3"]
F0_O8["O8 COPY\nB4"]
F0_O9["O9 RETURN\nB5"]
F0_V7 -->|input 0| F0_O1
F0_V8 -->|input 1| F0_O1
F0_V9 -->|input 0| F0_O2
F0_O1 -->|writes u_30:1 / input 1| F0_O2
F0_V7 -->|input 0| F0_O3
F0_V10 -->|input 1| F0_O3
F0_O3 -->|writes u_38:8 / input 0| F0_O4
F0_O4 -->|writes RCX| F0_V4
F0_V11 -->|input 0| F0_O5
F0_V1 -->|input 0| F0_O6
F0_O6 -->|writes u_40:8| F0_V5
F0_V12 -->|input 0| F0_O7
F0_V13 -->|input 0| F0_O8
F0_O8 -->|writes RAX| F0_V6
F0_V8 -->|input 0| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x13500 + 0 | INT_EQUAL | V7, V8 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x13501 + 0 | CBRANCH | V9, V2 | — | true | exact under CFG |
| O3 | B2 | ram:0x13502 + 0 | INT_SUB | V7, V10 | V3 | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x13503 + 0 | COPY | V3 | V4 | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B2 | ram:0x13504 + 0 | CALLIND | V11 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B3 | ram:0x13505 + 0 | COPY | V1 | V5 | (true && RCX != 0x0:8) | exact under CFG |
| O7 | B3 | ram:0x13506 + 0 | BRANCH | V12 | — | (true && RCX != 0x0:8) | exact under CFG |
| O8 | B4 | ram:0x13507 + 0 | COPY | V13 | V6 | (true && RCX == 0x0:8) | exact under CFG |
| O9 | B5 | ram:0x13508 + 0 | RETURN | V8 | — | ((true && RCX != 0x0:8) \|\| (true && RCX == 0x0:8)) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O5 | — |  | yes |
| V2 | SSA output | u_30:1 | O1 | — |  | yes |
| V3 | SSA output | u_38:8 | O3 | — |  | yes |
| V4 | SSA output | RCX | O4 | — |  | yes |
| V5 | SSA output | u_40:8 | O6 | — |  | yes |
| V6 | SSA output | RAX | O8 | — |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | constant | 0x0:8 | — | 0x0 |  | yes |
| V9 | constant | 0x13507:8 | — | 0x13507 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x13600:8 | — | 0x13600 |  | yes |
| V12 | constant | 0x13508:8 | — | 0x13508 |  | yes |
| V13 | constant | 0x55:8 | — | 0x55 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V2 | u_30:1 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_SUB input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 COPY input[0] | V3 | u_38:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mutual_indirect_A@ram:79104/g:1/call:79108:0 | 1 | O5 | V11 | 0x13600 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function mutual_indirect_B

Entry: ram:0x13600; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t mutual_indirect_B(uint64_t value) {
    return mutual_indirect_A(value); // closes the dynamic CALLIND cycle
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13600 | 0 | CALLIND | — | 0x13500:8 |
| ram:0x13601 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x13600 … ram:0x13600\nops=1"]
F1_B2["B2\nram:0x13601 … ram:0x13601\nops=1"]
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
F1_V1["V1 constant\n0x13500:8\n0x13500"]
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
| O1 | B1 | ram:0x13600 + 0 | CALLIND | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x13601 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x13500:8 | — | 0x13500 |  | yes |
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
| mutual_indirect_B@ram:79360/g:2/call:79360:0 | 1 | O1 | V1 | 0x13500 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function mutual_indirect_C

Entry: ram:0x13700; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t mutual_indirect_C(void) {
    return UINT64_C(0x66); // independent known indirect candidate
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13700 | 0 | COPY | RAX | 0x66:8 |
| ram:0x13701 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x13700 … ram:0x13701\nops=2"]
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
F2_V2["V2 constant\n0x66:8\n0x66"]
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
| O1 | B1 | ram:0x13700 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x13701 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | constant | 0x66:8 | — | 0x66 |  | yes |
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

### Traversal 1: mutual_indirect_A / V4 SSA output / RCX

#### Backward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **39**; nodes: **7**; edges: **13**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(["mutual_indirect_A / V3 SSA output<br/>u_38:8<br/>def O3"])
F0_V4(("mutual_indirect_A / V4 SSA output<br/>RCX<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V7(["mutual_indirect_A / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_V10(["mutual_indirect_A / V10 constant<br/>0x1:8<br/>0x1"])
class F0_V10 constantValue;
F0_O3["mutual_indirect_A / O3 INT_SUB<br/>ram:0x13502<br/>writes u_38:8<br/>inputs RCX, 0x1:8"]
F0_O4["mutual_indirect_A / O4 COPY<br/>ram:0x13503<br/>writes RCX<br/>inputs u_38:8"]
F1_O1["mutual_indirect_B / O1 CALLIND<br/>ram:0x13600<br/>inputs 0x13500:8"]
F0_O4 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41;| F0_V3
F0_O4 -->|value / def-use / must| F0_V3
F1_O1 -.->|call input / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41;| F0_V4
F0_O3 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41;| F0_V7
F0_O3 -->|value / def-use / must| F0_V7
F0_O3 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41;| F0_V10
F0_O3 -->|value / def-use / must| F0_V10
F0_V3 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41;| F0_O3
F0_V3 -->|value / def-use / must| F0_O3
F0_V4 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41;| F0_O4
F0_V4 -->|value / def-use / must| F0_O4
F0_V7 -.->|call input / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41;| F1_O1
F0_V7 -.->|call input / may| F1_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_budget<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **477**; nodes: **9**; edges: **36**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["mutual_indirect_A / V2 SSA output<br/>u_30:1<br/>def O1"])
F0_V3(["mutual_indirect_A / V3 SSA output<br/>u_38:8<br/>def O3"])
F0_V4(("mutual_indirect_A / V4 SSA output<br/>RCX<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V7(["mutual_indirect_A / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_O1["mutual_indirect_A / O1 INT_EQUAL<br/>ram:0x13500<br/>writes u_30:1<br/>inputs RCX, 0x0:8"]
F0_O2["mutual_indirect_A / O2 CBRANCH<br/>ram:0x13501<br/>inputs 0x13507:8, u_30:1"]
F0_O3["mutual_indirect_A / O3 INT_SUB<br/>ram:0x13502<br/>writes u_38:8<br/>inputs RCX, 0x1:8"]
F0_O4["mutual_indirect_A / O4 COPY<br/>ram:0x13503<br/>writes RCX<br/>inputs u_38:8"]
F1_O1["mutual_indirect_B / O1 CALLIND<br/>ram:0x13600<br/>inputs 0x13500:8"]
F0_O5["mutual_indirect_A / O5 CALLIND<br/>ram:0x13504<br/>inputs 0x13600:8"]
F0_V2 -->|control / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_O2
F0_V2 -->|control / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_O2
F0_V2 -->|control / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_O2
F0_V2 -->|control / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_O2
F0_V3 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_O4
F0_V3 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_O4
F0_V3 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_O4
F0_V3 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_O4
F0_V4 -.->|call input / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0| F1_O1
F0_V4 -.->|call input / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0| F1_O1
F0_V4 -.->|call input / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0| F1_O1
F0_V4 -.->|call input / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0| F1_O1
F0_V7 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_O1
F0_V7 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_O1
F0_V7 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_O1
F0_V7 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_O1
F0_V7 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_O3
F0_V7 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_O3
F0_V7 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_O3
F0_V7 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_O3
F0_O1 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_V2
F0_O1 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_V2
F0_O1 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_V2
F0_O1 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_V2
F0_O3 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_V3
F0_O3 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_V3
F0_O3 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_V3
F0_O3 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_V3
F0_O4 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_V4
F0_O4 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_V4
F0_O4 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_V4
F0_O4 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_V4
F1_O1 -.->|call input / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_V7
F1_O1 -.->|call input / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_V7
F1_O1 -.->|call input / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_V7
F1_O1 -.->|call input / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_V7
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_or_cycle<br/>node: mutual_indirect_A / O5 CALLIND<br/>ram:0x13504<br/>inputs 0x13600:8<br/>guard: unknown<br/>call chain: mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0 -&gt; mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0<br/>certainty: unknown"}}
F0_O5 -.->|incomplete frontier| F0_V4_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: mutual_indirect_A / V1 call effect / RAX

#### Backward traversal

Completeness: **partial**; reason: `residual_call_target`; traversed states: **10**; nodes: **9**; edges: **14**; frontiers: **2**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("mutual_indirect_A / V1 call effect<br/>RAX<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V6(["mutual_indirect_A / V6 SSA output<br/>RAX<br/>def O8"])
F0_V13(["mutual_indirect_A / V13 constant<br/>0x55:8<br/>0x55"])
class F0_V13 constantValue;
F0_O5["mutual_indirect_A / O5 CALLIND<br/>ram:0x13504<br/>inputs 0x13600:8"]
F0_O8["mutual_indirect_A / O8 COPY<br/>ram:0x13507<br/>writes RAX<br/>inputs 0x55:8"]
F1_O1["mutual_indirect_B / O1 CALLIND<br/>ram:0x13600<br/>inputs 0x13500:8"]
F2_V1(["mutual_indirect_C / V1 SSA output<br/>RAX<br/>def O1"])
F2_V2(["mutual_indirect_C / V2 constant<br/>0x66:8<br/>0x66"])
class F2_V2 constantValue;
F2_O1["mutual_indirect_C / O1 COPY<br/>ram:0x13700<br/>writes RAX<br/>inputs 0x66:8"]
F1_O1 -.->|call effect / return state / may / &#40;target&#40;mutual_indirect_B@ram:79360&#41; &amp;&amp; target&#40;mutual_indirect_A@ram:79104&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F0_V6
F0_O8 -->|value / def-use / must / &#40;target&#40;mutual_indirect_B@ram:79360&#41; &amp;&amp; target&#40;mutual_indirect_A@ram:79104&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_V13
F0_V1 -.->|call effect / return state / may / &#40;target&#40;mutual_indirect_B@ram:79360&#41; &amp;&amp; target&#40;mutual_indirect_A@ram:79104&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41; &amp;&amp; target&#40;mutual_indirect_C@ram:79616&#41; &amp;&amp; register:8:8 != 0x0:8&#41;| F0_O5
F0_V1 -.->|call effect / return state / may / &#40;target&#40;mutual_indirect_B@ram:79360&#41; &amp;&amp; target&#40;mutual_indirect_A@ram:79104&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F0_O5
F1_O1 -.->|call effect / return state / may / &#40;target&#40;mutual_indirect_B@ram:79360&#41; &amp;&amp; target&#40;mutual_indirect_A@ram:79104&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41; &amp;&amp; target&#40;mutual_indirect_C@ram:79616&#41; &amp;&amp; register:8:8 != 0x0:8&#41;| F0_O5
F0_V6 -->|value / def-use / must / &#40;target&#40;mutual_indirect_B@ram:79360&#41; &amp;&amp; target&#40;mutual_indirect_A@ram:79104&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F0_O8
F0_O5 -.->|call effect / return state / may / &#40;target&#40;mutual_indirect_B@ram:79360&#41; &amp;&amp; target&#40;mutual_indirect_A@ram:79104&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41; &amp;&amp; target&#40;mutual_indirect_C@ram:79616&#41; &amp;&amp; register:8:8 != 0x0:8&#41;| F1_O1
F0_O5 -.->|call effect / return state / may / &#40;target&#40;mutual_indirect_B@ram:79360&#41; &amp;&amp; target&#40;mutual_indirect_A@ram:79104&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F1_O1
F0_V1 -.->|call effect / return state / may / target&#40;mutual_indirect_C@ram:79616&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0| F2_V1
F0_O5 -.->|call effect / return state / may / &#40;target&#40;mutual_indirect_B@ram:79360&#41; &amp;&amp; target&#40;mutual_indirect_A@ram:79104&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41; &amp;&amp; target&#40;mutual_indirect_C@ram:79616&#41; &amp;&amp; register:8:8 != 0x0:8&#41;| F2_V1
F2_O1 -->|value / def-use / must / &#40;target&#40;mutual_indirect_B@ram:79360&#41; &amp;&amp; target&#40;mutual_indirect_A@ram:79104&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41; &amp;&amp; target&#40;mutual_indirect_C@ram:79616&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F2_V2
F2_O1 -->|value / def-use / must / target&#40;mutual_indirect_C@ram:79616&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0| F2_V2
F2_V1 -->|value / def-use / must / &#40;target&#40;mutual_indirect_B@ram:79360&#41; &amp;&amp; target&#40;mutual_indirect_A@ram:79104&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41; &amp;&amp; target&#40;mutual_indirect_C@ram:79616&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0 -&gt; mutual_indirect_B@ram:79360/g:2/call:79360:0| F2_O1
F2_V1 -->|value / def-use / must / target&#40;mutual_indirect_C@ram:79616&#41; / call chain mutual_indirect_A@ram:79104/g:1/call:79108:0| F2_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: residual_call_target<br/>node: mutual_indirect_A / O5 CALLIND<br/>ram:0x13504<br/>inputs 0x13600:8<br/>guard: &#40;target&#40;mutual_indirect_B@ram:79360&#41; &amp;&amp; register:8:8 != 0x0:8&#41;<br/>call chain: mutual_indirect_A@ram:79104/g:1/call:79108:0<br/>certainty: unknown"}}
F0_O5 -.->|incomplete frontier| F0_V1_BACKWARD_FRONTIER_0
F0_V1_BACKWARD_FRONTIER_1{{"Traversal frontier<br/>reason: residual_call_target<br/>node: mutual_indirect_A / O5 CALLIND<br/>ram:0x13504<br/>inputs 0x13600:8<br/>certainty: unknown"}}
F0_O5 -.->|incomplete frontier| F0_V1_BACKWARD_FRONTIER_1
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
class F0_V1_BACKWARD_FRONTIER_1 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `residual_unknown_call_target`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("mutual_indirect_A / V1 call effect<br/>RAX<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V5(["mutual_indirect_A / V5 SSA output<br/>u_40:8<br/>def O6"])
F0_O6["mutual_indirect_A / O6 COPY<br/>ram:0x13505<br/>writes u_40:8<br/>inputs RAX"]
F0_O5["mutual_indirect_A / O5 CALLIND<br/>ram:0x13504<br/>inputs 0x13600:8"]
F0_V1 -->|value / def-use / must| F0_O6
F0_O6 -->|value / def-use / must| F0_V5
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: residual_unknown_call_target<br/>node: mutual_indirect_A / O5 CALLIND<br/>ram:0x13504<br/>inputs 0x13600:8<br/>certainty: unknown"}}
F0_O5 -.->|incomplete frontier| F0_V1_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_FORWARD_FRONTIER_0 traversalFrontier;
```
