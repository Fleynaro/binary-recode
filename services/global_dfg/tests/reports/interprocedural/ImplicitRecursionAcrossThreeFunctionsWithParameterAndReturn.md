# Global DFG Integration Report: ImplicitRecursionAcrossThreeFunctionsWithParameterAndReturn

recursive_A stops when its sole RCX parameter is zero, otherwise decrements RCX and calls recursive_B; recursive_B forwards to recursive_C, which calls recursive_A and returns its RAX result.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["recursive_A<br/>ram:0x13000"])
CALL_F1(["recursive_B<br/>ram:0x13100"])
CALL_F2(["recursive_C<br/>ram:0x13200"])
CALL_F0 -->|O5 at ram:0x13004 / direct| CALL_F1
CALL_F1 -->|O1 at ram:0x13100 / direct| CALL_F2
CALL_F2 -->|O1 at ram:0x13200 / direct| CALL_F0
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
| recursive_A | none | no | none |
| recursive_B | none | no | none |
| recursive_C | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| recursive_A | ram:0x13000 | 5 | 9 | 13 | 1 | 0 | yes |
| recursive_B | ram:0x13100 | 2 | 2 | 2 | 1 | 0 | yes |
| recursive_C | ram:0x13200 | 2 | 2 | 2 | 1 | 0 | yes |

## Query observations

- The fixture has one eight-byte argument in RCX; recursive_A compares it with zero and decrements it only on the recursive arm.
- A -> B receives recursive_A's updated RCX definition, while B -> C and C -> A resolve to each transit function's implicit RCX entry.
- The RAX exit query retains recursive_A's exact 0x42 base-case definition and an Unknown alternative for the re-entered call cycle.
- RCX traversal starts at recursive_A's post-decrement value and renders the A -> B -> C -> A parameter cycle as typed call-input edges through B and C; both directions stop at a reported recursion frontier. RAX traversal starts at the recursive call effect, traces backward to the exact base result and forward to its local consumer; each direction retains its resolver-reported incomplete reason.

## Function recursive_A

Entry: ram:0x13000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t recursive_B(uint64_t value);

uint64_t recursive_A(uint64_t value) {
    if (value == 0U) {
        return UINT64_C(0x42);
    }
    --value;
    // The sole parameter re-enters recursive_A after passing through B and C.
    uint64_t result = recursive_B(value);
    return result;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13000 | 0 | INT_EQUAL | u_30:1 | RCX, 0x0:8 |
| ram:0x13001 | 0 | CBRANCH | — | 0x13007:8, u_30:1 |
| ram:0x13002 | 0 | INT_SUB | u_38:8 | RCX, 0x1:8 |
| ram:0x13003 | 0 | COPY | RCX | u_38:8 |
| ram:0x13004 | 0 | CALL | — | 0x13100:8 |
| ram:0x13005 | 0 | COPY | u_40:8 | RAX |
| ram:0x13006 | 0 | BRANCH | — | 0x13008:8 |
| ram:0x13007 | 0 | COPY | RAX | 0x42:8 |
| ram:0x13008 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x13000 … ram:0x13001\nops=2"]
F0_B2["B2\nram:0x13002 … ram:0x13004\nops=3"]
F0_B3["B3\nram:0x13005 … ram:0x13006\nops=2"]
F0_B4["B4\nram:0x13007 … ram:0x13007\nops=1"]
F0_B5["B5\nram:0x13008 … ram:0x13008\nops=1"]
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
F0_V9["V9 constant\n0x13007:8\n0x13007"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x1:8\n0x1"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x13100:8\n0x13100"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x13008:8\n0x13008"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x42:8\n0x42"]
class F0_V13 constantValue;
F0_O1["O1 INT_EQUAL\nB1"]
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 INT_SUB\nB2"]
F0_O4["O4 COPY\nB2"]
F0_O5["O5 CALL\nB2"]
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
| O1 | B1 | ram:0x13000 + 0 | INT_EQUAL | V7, V8 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x13001 + 0 | CBRANCH | V9, V2 | — | true | exact under CFG |
| O3 | B2 | ram:0x13002 + 0 | INT_SUB | V7, V10 | V3 | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x13003 + 0 | COPY | V3 | V4 | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B2 | ram:0x13004 + 0 | CALL | V11 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B3 | ram:0x13005 + 0 | COPY | V1 | V5 | (true && RCX != 0x0:8) | exact under CFG |
| O7 | B3 | ram:0x13006 + 0 | BRANCH | V12 | — | (true && RCX != 0x0:8) | exact under CFG |
| O8 | B4 | ram:0x13007 + 0 | COPY | V13 | V6 | (true && RCX == 0x0:8) | exact under CFG |
| O9 | B5 | ram:0x13008 + 0 | RETURN | V8 | — | ((true && RCX != 0x0:8) \|\| (true && RCX == 0x0:8)) | exact under CFG |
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
| V9 | constant | 0x13007:8 | — | 0x13007 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x13100:8 | — | 0x13100 |  | yes |
| V12 | constant | 0x13008:8 | — | 0x13008 |  | yes |
| V13 | constant | 0x42:8 | — | 0x42 |  | yes |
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
| recursive_A@ram:77824/g:3/call:77828:0 | 0 | O5 | V11 | 0x13100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function recursive_B

Entry: ram:0x13100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t recursive_C(uint64_t value);

uint64_t recursive_B(uint64_t value) {
    // B has no local parameter copy; its call boundary forwards RCX and relays the child's RAX return.
    return recursive_C(value);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13100 | 0 | CALL | — | 0x13200:8 |
| ram:0x13101 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x13100 … ram:0x13100\nops=1"]
F1_B2["B2\nram:0x13101 … ram:0x13101\nops=1"]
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
F1_V1["V1 constant\n0x13200:8\n0x13200"]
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
| O1 | B1 | ram:0x13100 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x13101 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x13200:8 | — | 0x13200 |  | yes |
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
| recursive_B@ram:78080/g:2/call:78080:0 | 0 | O1 | V1 | 0x13200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function recursive_C

Entry: ram:0x13200; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t recursive_A(uint64_t value);

uint64_t recursive_C(uint64_t value) {
    // C closes the cycle with one forwarded argument and returns the recursive call's RAX state.
    return recursive_A(value);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x13200 | 0 | CALL | — | 0x13000:8 |
| ram:0x13201 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x13200 … ram:0x13200\nops=1"]
F2_B2["B2\nram:0x13201 … ram:0x13201\nops=1"]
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
F2_V1["V1 constant\n0x13000:8\n0x13000"]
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
| O1 | B1 | ram:0x13200 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x13201 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x13000:8 | — | 0x13000 |  | yes |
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
| recursive_C@ram:78336/g:1/call:78336:0 | 0 | O1 | V1 | 0x13000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: recursive_A / V4 SSA output / RCX

#### Backward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **27**; nodes: **8**; edges: **15**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(["recursive_A / V3 SSA output<br/>u_38:8<br/>def O3"])
F0_V4(("recursive_A / V4 SSA output<br/>RCX<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V7(["recursive_A / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_V10(["recursive_A / V10 constant<br/>0x1:8<br/>0x1"])
class F0_V10 constantValue;
F0_O3["recursive_A / O3 INT_SUB<br/>ram:0x13002<br/>writes u_38:8<br/>inputs RCX, 0x1:8"]
F0_O4["recursive_A / O4 COPY<br/>ram:0x13003<br/>writes RCX<br/>inputs u_38:8"]
F1_O1["recursive_B / O1 CALL<br/>ram:0x13100<br/>inputs 0x13200:8"]
F2_O1["recursive_C / O1 CALL<br/>ram:0x13200<br/>inputs 0x13000:8"]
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
F2_O1 -.->|call input / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41;| F1_O1
F2_O1 -.->|call input / may| F1_O1
F0_V7 -.->|call input / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41;| F2_O1
F0_V7 -.->|call input / may| F2_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_budget<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **56**; nodes: **10**; edges: **21**; frontiers: **3**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["recursive_A / V2 SSA output<br/>u_30:1<br/>def O1"])
F0_V3(["recursive_A / V3 SSA output<br/>u_38:8<br/>def O3"])
F0_V4(("recursive_A / V4 SSA output<br/>RCX<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V7(["recursive_A / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_O1["recursive_A / O1 INT_EQUAL<br/>ram:0x13000<br/>writes u_30:1<br/>inputs RCX, 0x0:8"]
F0_O2["recursive_A / O2 CBRANCH<br/>ram:0x13001<br/>inputs 0x13007:8, u_30:1"]
F0_O3["recursive_A / O3 INT_SUB<br/>ram:0x13002<br/>writes u_38:8<br/>inputs RCX, 0x1:8"]
F0_O4["recursive_A / O4 COPY<br/>ram:0x13003<br/>writes RCX<br/>inputs u_38:8"]
F1_O1["recursive_B / O1 CALL<br/>ram:0x13100<br/>inputs 0x13200:8"]
F2_O1["recursive_C / O1 CALL<br/>ram:0x13200<br/>inputs 0x13000:8"]
F0_O5["recursive_A / O5 CALL<br/>ram:0x13004<br/>inputs 0x13100:8"]
F0_V2 -->|control / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0| F0_O2
F0_V2 -->|control / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0 -&gt; recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0| F0_O2
F0_V3 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0| F0_O4
F0_V3 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0 -&gt; recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0| F0_O4
F0_V4 -.->|call input / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0| F1_O1
F0_V4 -.->|call input / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0 -&gt; recursive_A@ram:77824/g:3/call:77828:0| F1_O1
F0_V4 -.->|call input / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0 -&gt; recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0 -&gt; recursive_A@ram:77824/g:3/call:77828:0| F1_O1
F0_V7 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0| F0_O1
F0_V7 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0 -&gt; recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0| F0_O1
F0_V7 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0| F0_O3
F0_V7 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0 -&gt; recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0| F0_O3
F0_O1 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0| F0_V2
F0_O1 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0 -&gt; recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0| F0_V2
F0_O3 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0| F0_V3
F0_O3 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0 -&gt; recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0| F0_V3
F0_O4 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0| F0_V4
F0_O4 -->|value / def-use / must / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0 -&gt; recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0| F0_V4
F1_O1 -.->|call input / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0| F2_O1
F1_O1 -.->|call input / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0 -&gt; recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0| F2_O1
F2_O1 -.->|call input / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0| F0_V7
F2_O1 -.->|call input / may / &#40;true &amp;&amp; register:8:8 != 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0 -&gt; recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0| F0_V7
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_budget<br/>node: recursive_A / O5 CALL<br/>ram:0x13004<br/>inputs 0x13100:8<br/>guard: &#40;register:8:8 != 0x0:8 &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41; &amp;&amp; target&#40;recursive_B@ram:78080&#41; &amp;&amp; target&#40;recursive_C@ram:78336&#41;&#41;<br/>certainty: unknown"}}
F0_O5 -.->|incomplete frontier| F0_V4_FORWARD_FRONTIER_0
F0_V4_FORWARD_FRONTIER_1{{"Traversal frontier<br/>reason: call_depth_budget<br/>node: recursive_A / O5 CALL<br/>ram:0x13004<br/>inputs 0x13100:8<br/>guard: &#40;register:8:8 != 0x0:8 &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0x0:8&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0x0:8&#41;&#41; &amp;&amp; target&#40;recursive_B@ram:78080&#41;&#41;<br/>certainty: unknown"}}
F0_O5 -.->|incomplete frontier| F0_V4_FORWARD_FRONTIER_1
F0_V4_FORWARD_FRONTIER_2{{"Traversal frontier<br/>reason: call_depth_or_cycle<br/>node: recursive_A / O5 CALL<br/>ram:0x13004<br/>inputs 0x13100:8<br/>guard: unknown<br/>certainty: unknown"}}
F0_O5 -.->|incomplete frontier| F0_V4_FORWARD_FRONTIER_2
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_FORWARD_FRONTIER_0 traversalFrontier;
class F0_V4_FORWARD_FRONTIER_1 traversalFrontier;
class F0_V4_FORWARD_FRONTIER_2 traversalFrontier;
```

### Traversal 2: recursive_A / V1 call effect / RAX

#### Backward traversal

Completeness: **partial**; reason: `call_depth_or_cycle`; traversed states: **4**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("recursive_A / V1 call effect<br/>RAX<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V6(["recursive_A / V6 SSA output<br/>RAX<br/>def O8"])
F0_V13(["recursive_A / V13 constant<br/>0x42:8<br/>0x42"])
class F0_V13 constantValue;
F0_O5["recursive_A / O5 CALL<br/>ram:0x13004<br/>inputs 0x13100:8"]
F0_O8["recursive_A / O8 COPY<br/>ram:0x13007<br/>writes RAX<br/>inputs 0x42:8"]
F1_O1["recursive_B / O1 CALL<br/>ram:0x13100<br/>inputs 0x13200:8"]
F2_O1["recursive_C / O1 CALL<br/>ram:0x13200<br/>inputs 0x13000:8"]
F2_O1 -.->|call effect / return state / may / &#40;target&#40;recursive_B@ram:78080&#41; &amp;&amp; target&#40;recursive_C@ram:78336&#41; &amp;&amp; target&#40;recursive_A@ram:77824&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F0_V6
F0_O8 -->|value / def-use / must / &#40;target&#40;recursive_B@ram:78080&#41; &amp;&amp; target&#40;recursive_C@ram:78336&#41; &amp;&amp; target&#40;recursive_A@ram:77824&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0| F0_V13
F0_V1 -.->|call effect / return state / may / &#40;target&#40;recursive_B@ram:78080&#41; &amp;&amp; target&#40;recursive_C@ram:78336&#41; &amp;&amp; target&#40;recursive_A@ram:77824&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F0_O5
F0_V6 -->|value / def-use / must / &#40;target&#40;recursive_B@ram:78080&#41; &amp;&amp; target&#40;recursive_C@ram:78336&#41; &amp;&amp; target&#40;recursive_A@ram:77824&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain recursive_A@ram:77824/g:3/call:77828:0 -&gt; recursive_B@ram:78080/g:2/call:78080:0 -&gt; recursive_C@ram:78336/g:1/call:78336:0| F0_O8
F0_O5 -.->|call effect / return state / may / &#40;target&#40;recursive_B@ram:78080&#41; &amp;&amp; target&#40;recursive_C@ram:78336&#41; &amp;&amp; target&#40;recursive_A@ram:77824&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F1_O1
F1_O1 -.->|call effect / return state / may / &#40;target&#40;recursive_B@ram:78080&#41; &amp;&amp; target&#40;recursive_C@ram:78336&#41; &amp;&amp; target&#40;recursive_A@ram:77824&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F2_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_or_cycle<br/>node: recursive_C / O1 CALL<br/>ram:0x13200<br/>inputs 0x13000:8<br/>guard: unknown<br/>call chain: recursive_A@ram:77824/g:3/call:77828:0<br/>certainty: unknown"}}
F2_O1 -.->|incomplete frontier| F0_V1_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `call_depth_or_cycle`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("recursive_A / V1 call effect<br/>RAX<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V5(["recursive_A / V5 SSA output<br/>u_40:8<br/>def O6"])
F0_O6["recursive_A / O6 COPY<br/>ram:0x13005<br/>writes u_40:8<br/>inputs RAX"]
F0_O5["recursive_A / O5 CALL<br/>ram:0x13004<br/>inputs 0x13100:8"]
F0_V1 -->|value / def-use / must| F0_O6
F0_O6 -->|value / def-use / must| F0_V5
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_or_cycle<br/>node: recursive_A / O5 CALL<br/>ram:0x13004<br/>inputs 0x13100:8<br/>guard: unknown<br/>certainty: unknown"}}
F0_O5 -.->|incomplete frontier| F0_V1_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_FORWARD_FRONTIER_0 traversalFrontier;
```

