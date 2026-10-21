# Global DFG Integration Report: GroundedBranchingMutualRecursiveReturnComponentMergesAtSharedReturn

A chooses among a grounded base, B, and C, then all three RAX alternatives merge at one shared RETURN. The path-sensitive exit resolver must preserve each incoming alternative and the grounded component summary must resolve the shared join without treating it as a computed value.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["merged_branching_return_A<br/>ram:0x2f6000"])
CALL_F1(["merged_branching_return_B<br/>ram:0x2f6100"])
CALL_F2(["merged_branching_return_C<br/>ram:0x2f6200"])
CALL_F3(["merged_branching_return_caller<br/>ram:0x2f6300"])
CALL_F0 -->|O5 at ram:0x2f6004 / direct| CALL_F1
CALL_F0 -->|O7 at ram:0x2f6006 / direct| CALL_F2
CALL_F1 -->|O1 at ram:0x2f6100 / direct| CALL_F0
CALL_F2 -->|O1 at ram:0x2f6200 / direct| CALL_F0
CALL_F3 -->|O1 at ram:0x2f6300 / direct| CALL_F0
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
| merged_branching_return_A | none | no | none |
| merged_branching_return_B | none | no | none |
| merged_branching_return_C | none | no | none |
| merged_branching_return_caller | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| merged_branching_return_A | ram:0x2f6000 | 8 | 11 | 12 | 2 | 0 | yes |
| merged_branching_return_B | ram:0x2f6100 | 2 | 2 | 2 | 1 | 0 | yes |
| merged_branching_return_C | ram:0x2f6200 | 2 | 2 | 2 | 1 | 0 | yes |
| merged_branching_return_caller | ram:0x2f6300 | 2 | 2 | 3 | 1 | 0 | yes |

## Query observations

- A branches to B, C, or its grounded base; all three paths enter the same RETURN block.
- The exit resolver walks backward over every incoming CFG edge, so the shared join contributes each path alternative without inventing an exact copy.
- The bounded component fixed point cuts all four exact SCC call edges and returns A's grounded base as a May value.
- The summary result is complete; bounded graph traversal reaches the grounded producer and reports its cycle limit separately.
- Computed operations after a recursive CALL remain outside this identity-only proof and are covered by the transform fallback report.

## Function merged_branching_return_A

Entry: ram:0x2f6000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t return_B(uint64_t value);
uint64_t return_C(uint64_t value);
uint64_t return_A(uint64_t value) {
    if (value == 0U) return UINT64_C(0xd4);
    return value == 1U ? return_C(value) : return_B(value);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f6000 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2f6001 | 0 | CBRANCH | — | 0x2f6008:8, u_20:1 |
| ram:0x2f6002 | 0 | INT_EQUAL | u_20:1 | RCX, 0x1:8 |
| ram:0x2f6003 | 0 | CBRANCH | — | 0x2f6006:8, u_20:1 |
| ram:0x2f6004 | 0 | CALL | — | 0x2f6100:8 |
| ram:0x2f6005 | 0 | BRANCH | — | 0x2f600a:8 |
| ram:0x2f6006 | 0 | CALL | — | 0x2f6200:8 |
| ram:0x2f6007 | 0 | BRANCH | — | 0x2f600a:8 |
| ram:0x2f6008 | 0 | COPY | RAX | 0xd4:8 |
| ram:0x2f6009 | 0 | BRANCH | — | 0x2f600a:8 |
| ram:0x2f600a | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x2f6000 … ram:0x2f6001\nops=2"]
F0_B2["B2\nram:0x2f6002 … ram:0x2f6003\nops=2"]
F0_B3["B3\nram:0x2f6004 … ram:0x2f6004\nops=1"]
F0_B4["B4\nram:0x2f6005 … ram:0x2f6005\nops=1"]
F0_B5["B5\nram:0x2f6006 … ram:0x2f6006\nops=1"]
F0_B6["B6\nram:0x2f6007 … ram:0x2f6007\nops=1"]
F0_B7["B7\nram:0x2f6008 … ram:0x2f6009\nops=2"]
F0_B8["B8\nram:0x2f600a … ram:0x2f600a\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B7
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B2 -->|e4 taken / in-slot 0| F0_B5
F0_B2 -->|e5 fallthrough / in-slot 0| F0_B3
F0_B3 -->|e6 unconditional / in-slot 0| F0_B4
F0_B4 -->|e7 unconditional / in-slot 0| F0_B8
F0_B5 -->|e8 unconditional / in-slot 0| F0_B6
F0_B6 -->|e9 unconditional / in-slot 1| F0_B8
F0_B7 -->|e10 unconditional / in-slot 2| F0_B8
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
| e7 | B4 | 0 | B8 | 0 | unconditional | true | no |
| e8 | B5 | 0 | B6 | 0 | unconditional | true | no |
| e9 | B6 | 0 | B8 | 1 | unconditional | true | no |
| e10 | B7 | 0 | B8 | 2 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V3["V3 SSA output\nRAX"]
F0_V4["V4 local entry\nRCX"]
class F0_V4 entryPoint;
F0_V5["V5 constant\n0x0:8\n0x0"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x2f6008:8\n0x2f6008"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x1:8\n0x1"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x2f6006:8\n0x2f6006"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x2f6100:8\n0x2f6100"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x2f600a:8\n0x2f600a"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x2f6200:8\n0x2f6200"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0xd4:8\n0xd4"]
class F0_V12 constantValue;
F0_O1["O1 INT_EQUAL\nB1"]
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 INT_EQUAL\nB2"]
F0_O4["O4 CBRANCH\nB2"]
F0_O5["O5 CALL\nB3"]
F0_O6["O6 BRANCH\nB4"]
F0_O7["O7 CALL\nB5"]
F0_O8["O8 BRANCH\nB6"]
F0_O9["O9 COPY\nB7"]
F0_O10["O10 BRANCH\nB7"]
F0_O11["O11 RETURN\nB8"]
F0_V4 -->|input 0| F0_O1
F0_V5 -->|input 1| F0_O1
F0_V6 -->|input 0| F0_O2
F0_O1 -->|writes u_20:1 / input 1| F0_O2
F0_V4 -->|input 0| F0_O3
F0_V7 -->|input 1| F0_O3
F0_V8 -->|input 0| F0_O4
F0_O3 -->|writes u_20:1 / input 1| F0_O4
F0_V9 -->|input 0| F0_O5
F0_V10 -->|input 0| F0_O6
F0_V11 -->|input 0| F0_O7
F0_V10 -->|input 0| F0_O8
F0_V12 -->|input 0| F0_O9
F0_O9 -->|writes RAX| F0_V3
F0_V10 -->|input 0| F0_O10
F0_V5 -->|input 0| F0_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f6000 + 0 | INT_EQUAL | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f6001 + 0 | CBRANCH | V6, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f6002 + 0 | INT_EQUAL | V4, V7 | V2 | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x2f6003 + 0 | CBRANCH | V8, V2 | — | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0x2f6004 + 0 | CALL | V9 | — | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O6 | B4 | ram:0x2f6005 + 0 | BRANCH | V10 | — | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O7 | B5 | ram:0x2f6006 + 0 | CALL | V11 | — | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O8 | B6 | ram:0x2f6007 + 0 | BRANCH | V10 | — | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O9 | B7 | ram:0x2f6008 + 0 | COPY | V12 | V3 | (true && RCX == 0x0:8) | exact under CFG |
| O10 | B7 | ram:0x2f6009 + 0 | BRANCH | V10 | — | (true && RCX == 0x0:8) | exact under CFG |
| O11 | B8 | ram:0x2f600a + 0 | RETURN | V5 | — | (((true && RCX != 0x0:8) && RCX != 0x1:8) \|\| ((true && RCX != 0x0:8) && RCX == 0x1:8) \|\| (true && RCX == 0x0:8)) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_20:1 | O1 | — |  | yes |
| V2 | SSA output | u_20:1 | O3 | — |  | yes |
| V3 | SSA output | RAX | O9 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
| V6 | constant | 0x2f6008:8 | — | 0x2f6008 |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
| V8 | constant | 0x2f6006:8 | — | 0x2f6006 |  | yes |
| V9 | constant | 0x2f6100:8 | — | 0x2f6100 |  | yes |
| V10 | constant | 0x2f600a:8 | — | 0x2f600a |  | yes |
| V11 | constant | 0x2f6200:8 | — | 0x2f6200 |  | yes |
| V12 | constant | 0xd4:8 | — | 0xd4 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V1 | u_20:1 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V2 | u_20:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| merged_branching_return_A@ram:3104768/g:1/call:3104772:0 | 0 | O5 | V9 | 0x2f6100 | virtual target/effect relation resolved at query time |
| merged_branching_return_A@ram:3104768/g:1/call:3104774:0 | 0 | O7 | V11 | 0x2f6200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function merged_branching_return_B

Entry: ram:0x2f6100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t return_A(uint64_t value);
uint64_t return_B(uint64_t value) { return return_A(value); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f6100 | 0 | CALL | — | 0x2f6000:8 |
| ram:0x2f6101 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x2f6100 … ram:0x2f6100\nops=1"]
F1_B2["B2\nram:0x2f6101 … ram:0x2f6101\nops=1"]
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
F1_V1["V1 constant\n0x2f6000:8\n0x2f6000"]
class F1_V1 constantValue;
F1_V2["V2 constant\n0x0:8\n0x0"]
class F1_V2 constantValue;
F1_O1["O1 CALL\nB1"]
F1_O2["O2 RETURN\nB2"]
F1_V1 -->|input 0| F1_O1
F1_V2 -->|input 0| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f6100 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f6101 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x2f6000:8 | — | 0x2f6000 |  | yes |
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
| merged_branching_return_B@ram:3105024/g:2/call:3105024:0 | 0 | O1 | V1 | 0x2f6000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function merged_branching_return_C

Entry: ram:0x2f6200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t return_A(uint64_t value);
uint64_t return_C(uint64_t value) { return return_A(value); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f6200 | 0 | CALL | — | 0x2f6000:8 |
| ram:0x2f6201 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x2f6200 … ram:0x2f6200\nops=1"]
F2_B2["B2\nram:0x2f6201 … ram:0x2f6201\nops=1"]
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
F2_V1["V1 constant\n0x2f6000:8\n0x2f6000"]
class F2_V1 constantValue;
F2_V2["V2 constant\n0x0:8\n0x0"]
class F2_V2 constantValue;
F2_O1["O1 CALL\nB1"]
F2_O2["O2 RETURN\nB2"]
F2_V1 -->|input 0| F2_O1
F2_V2 -->|input 0| F2_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f6200 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f6201 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x2f6000:8 | — | 0x2f6000 |  | yes |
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
| merged_branching_return_C@ram:3105280/g:3/call:3105280:0 | 0 | O1 | V1 | 0x2f6000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function merged_branching_return_caller

Entry: ram:0x2f6300; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t caller(void) { return return_A(unknown_input); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f6300 | 0 | CALL | — | 0x2f6000:8 |
| ram:0x2f6301 | 0 | COPY | u_40:8 | RAX |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x2f6300 … ram:0x2f6300\nops=1"]
F3_B2["B2\nram:0x2f6301 … ram:0x2f6301\nops=1"]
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
F3_V3["V3 constant\n0x2f6000:8\n0x2f6000"]
class F3_V3 constantValue;
F3_O1["O1 CALL\nB1"]
F3_O2["O2 COPY\nB2"]
F3_V3 -->|input 0| F3_O1
F3_V1 -->|input 0| F3_O2
F3_O2 -->|writes u_40:8| F3_V2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f6300 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f6301 + 0 | COPY | V1 | V2 | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_40:8 | O2 | — |  | yes |
| V3 | constant | 0x2f6000:8 | — | 0x2f6000 |  | yes |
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
| merged_branching_return_caller@ram:3105536/g:4/call:3105536:0 | 0 | O1 | V3 | 0x2f6000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: merged_branching_return_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **partial**; reason: `call_depth_or_cycle`; traversed states: **10**; nodes: **4**; edges: **9**; frontiers: **2**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(["merged_branching_return_A / V3 SSA output<br/>RAX<br/>def O9"])
F0_V12(["merged_branching_return_A / V12 constant<br/>0xd4:8<br/>0xd4"])
class F0_V12 constantValue;
F0_O9["merged_branching_return_A / O9 COPY<br/>ram:0x2f6008<br/>writes RAX<br/>inputs 0xd4:8"]
F3_V1(("merged_branching_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F3_V1 traversalOrigin;
F1_O1["merged_branching_return_B / O1 CALL<br/>ram:0x2f6100<br/>inputs 0x2f6000:8"]
F2_O1["merged_branching_return_C / O1 CALL<br/>ram:0x2f6200<br/>inputs 0x2f6000:8"]
F3_V1 -.->|call effect / return state / may / &#40;target&#40;merged_branching_return_A@ram:3104768&#41; &amp;&amp; &#40;&#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &amp;&amp; register:8:8 != 0x1:8&#41; &#124;&#124; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &amp;&amp; register:8:8 == 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41; &amp;&amp; target&#40;merged_branching_return_B@ram:3105024&#41; &amp;&amp; register:8:8 == 0x0:8 &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain merged_branching_return_caller@ram:3105536/g:4/call:3105536:0| F0_V3
F3_V1 -.->|call effect / return state / may / &#40;target&#40;merged_branching_return_A@ram:3104768&#41; &amp;&amp; &#40;&#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &amp;&amp; register:8:8 != 0x1:8&#41; &#124;&#124; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &amp;&amp; register:8:8 == 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41; &amp;&amp; target&#40;merged_branching_return_C@ram:3105280&#41; &amp;&amp; register:8:8 == 0x0:8 &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain merged_branching_return_caller@ram:3105536/g:4/call:3105536:0| F0_V3
F3_V1 -.->|call effect / return state / may / &#40;target&#40;merged_branching_return_A@ram:3104768&#41; &amp;&amp; &#40;&#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &amp;&amp; register:8:8 != 0x1:8&#41; &#124;&#124; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &amp;&amp; register:8:8 == 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41;&#41; / call chain merged_branching_return_caller@ram:3105536/g:4/call:3105536:0| F0_V3
F0_O9 -->|value / def-use / must / &#40;target&#40;merged_branching_return_A@ram:3104768&#41; &amp;&amp; &#40;&#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &amp;&amp; register:8:8 != 0x1:8&#41; &#124;&#124; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &amp;&amp; register:8:8 == 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41; &amp;&amp; target&#40;merged_branching_return_B@ram:3105024&#41; &amp;&amp; register:8:8 == 0x0:8 &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain merged_branching_return_caller@ram:3105536/g:4/call:3105536:0| F0_V12
F0_O9 -->|value / def-use / must / &#40;target&#40;merged_branching_return_A@ram:3104768&#41; &amp;&amp; &#40;&#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &amp;&amp; register:8:8 != 0x1:8&#41; &#124;&#124; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &amp;&amp; register:8:8 == 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41; &amp;&amp; target&#40;merged_branching_return_C@ram:3105280&#41; &amp;&amp; register:8:8 == 0x0:8 &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain merged_branching_return_caller@ram:3105536/g:4/call:3105536:0| F0_V12
F0_O9 -->|value / def-use / must / &#40;target&#40;merged_branching_return_A@ram:3104768&#41; &amp;&amp; &#40;&#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &amp;&amp; register:8:8 != 0x1:8&#41; &#124;&#124; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &amp;&amp; register:8:8 == 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41;&#41; / call chain merged_branching_return_caller@ram:3105536/g:4/call:3105536:0| F0_V12
F0_V3 -->|value / def-use / must / &#40;target&#40;merged_branching_return_A@ram:3104768&#41; &amp;&amp; &#40;&#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &amp;&amp; register:8:8 != 0x1:8&#41; &#124;&#124; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &amp;&amp; register:8:8 == 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41; &amp;&amp; target&#40;merged_branching_return_B@ram:3105024&#41; &amp;&amp; register:8:8 == 0x0:8 &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain merged_branching_return_caller@ram:3105536/g:4/call:3105536:0| F0_O9
F0_V3 -->|value / def-use / must / &#40;target&#40;merged_branching_return_A@ram:3104768&#41; &amp;&amp; &#40;&#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &amp;&amp; register:8:8 != 0x1:8&#41; &#124;&#124; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &amp;&amp; register:8:8 == 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41; &amp;&amp; target&#40;merged_branching_return_C@ram:3105280&#41; &amp;&amp; register:8:8 == 0x0:8 &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8&#41; / call chain merged_branching_return_caller@ram:3105536/g:4/call:3105536:0| F0_O9
F0_V3 -->|value / def-use / must / &#40;target&#40;merged_branching_return_A@ram:3104768&#41; &amp;&amp; &#40;&#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &amp;&amp; register:8:8 != 0x1:8&#41; &#124;&#124; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &amp;&amp; register:8:8 == 0x1:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41;&#41; / call chain merged_branching_return_caller@ram:3105536/g:4/call:3105536:0| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F3_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_or_cycle<br/>node: merged_branching_return_B / O1 CALL<br/>ram:0x2f6100<br/>inputs 0x2f6000:8<br/>guard: unknown<br/>call chain: merged_branching_return_caller@ram:3105536/g:4/call:3105536:0<br/>certainty: unknown"}}
F1_O1 -.->|incomplete frontier| F3_V1_BACKWARD_FRONTIER_0
F3_V1_BACKWARD_FRONTIER_1{{"Traversal frontier<br/>reason: call_depth_or_cycle<br/>node: merged_branching_return_C / O1 CALL<br/>ram:0x2f6200<br/>inputs 0x2f6000:8<br/>guard: unknown<br/>call chain: merged_branching_return_caller@ram:3105536/g:4/call:3105536:0<br/>certainty: unknown"}}
F2_O1 -.->|incomplete frontier| F3_V1_BACKWARD_FRONTIER_1
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F3_V1_BACKWARD_FRONTIER_0 traversalFrontier;
class F3_V1_BACKWARD_FRONTIER_1 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V1(("merged_branching_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F3_V1 traversalOrigin;
F3_V2(["merged_branching_return_caller / V2 SSA output<br/>u_40:8<br/>def O2"])
F3_O2["merged_branching_return_caller / O2 COPY<br/>ram:0x2f6301<br/>writes u_40:8<br/>inputs RAX"]
F3_V1 -->|value / def-use / must| F3_O2
F3_O2 -->|value / def-use / must| F3_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
