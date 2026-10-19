# Global DFG Integration Report: GuardedBranchReturnsThroughTransitRelay

guarded_return_caller calls a branchy relay whose diamond reconverges before the child CALL, then receives one of two RAX constants selected by the leaf's RCX == 0 check.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["guarded_return_caller<br/>ram:0x2f2000"])
CALL_F1(["guarded_return_relay<br/>ram:0x2f2100"])
CALL_F2(["guarded_return_leaf<br/>ram:0x2f2200"])
CALL_F0 -->|O1 at ram:0x2f2000 / direct| CALL_F1
CALL_F1 -->|O4 at ram:0x2f2103 / direct| CALL_F2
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
| guarded_return_caller | none | no | none |
| guarded_return_relay | none | no | none |
| guarded_return_leaf | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| guarded_return_caller | ram:0x2f2000 | 2 | 3 | 4 | 1 | 0 | yes |
| guarded_return_relay | ram:0x2f2100 | 5 | 5 | 5 | 1 | 0 | yes |
| guarded_return_leaf | ram:0x2f2200 | 4 | 6 | 9 | 0 | 0 | yes |

## Query observations

- The zero predicate selects the 0x42 RAX producer; the nonzero path selects 0x21.
- The transit function branches on RCX but both arms reconverge before its sole child CALL.
- The relay has no local RAX write, memory effect, loop, or exceptional edge.
- Both exact values cross the guarded_return_relay -> guarded_return_leaf and guarded_return_caller -> guarded_return_relay boundaries with independent guards.
- The backward traversal from the caller's call effect reaches both leaf COPY operations through the relay CALL.
- The forward traversal reaches the caller's post-call COPY without inventing a local relay definition.

## Function guarded_return_caller

Entry: ram:0x2f2000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t guarded_return_relay(uint64_t value);

void guarded_return_caller(uint64_t value) {
    uint64_t observed = guarded_return_relay(value);
    (void)observed;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f2000 | 0 | CALL | — | 0x2f2100:8 |
| ram:0x2f2001 | 0 | COPY | u_28:8 | RAX |
| ram:0x2f2002 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x2f2000 … ram:0x2f2000\nops=1"]
F0_B2["B2\nram:0x2f2001 … ram:0x2f2002\nops=2"]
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
F0_V3["V3 constant\n0x2f2100:8\n0x2f2100"]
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
| O1 | B1 | ram:0x2f2000 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f2001 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x2f2002 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_28:8 | O2 | — |  | yes |
| V3 | constant | 0x2f2100:8 | — | 0x2f2100 |  | yes |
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
| guarded_return_caller@ram:3088384/g:3/call:3088384:0 | 0 | O1 | V3 | 0x2f2100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function guarded_return_relay

Entry: ram:0x2f2100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t guarded_return_leaf(uint64_t value);

uint64_t guarded_return_relay(uint64_t value) {
    if (value != 0U) {
        // The empty arms reconverge before the child call.
    } else {
        // This arm reaches the same child call.
    }
    return guarded_return_leaf(value);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f2100 | 0 | CBRANCH | — | 0x2f2102:8, register:0x8:8 |
| ram:0x2f2101 | 0 | BRANCH | — | 0x2f2103:8 |
| ram:0x2f2102 | 0 | BRANCH | — | 0x2f2103:8 |
| ram:0x2f2103 | 0 | CALL | — | 0x2f2200:8 |
| ram:0x2f2104 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x2f2100 … ram:0x2f2100\nops=1"]
F1_B2["B2\nram:0x2f2101 … ram:0x2f2101\nops=1"]
F1_B3["B3\nram:0x2f2102 … ram:0x2f2102\nops=1"]
F1_B4["B4\nram:0x2f2103 … ram:0x2f2103\nops=1"]
F1_B5["B5\nram:0x2f2104 … ram:0x2f2104\nops=1"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 taken / in-slot 0| F1_B3
F1_B1 -->|e3 fallthrough / in-slot 0| F1_B2
F1_B2 -->|e4 unconditional / in-slot 0| F1_B4
F1_B3 -->|e5 unconditional / in-slot 1| F1_B4
F1_B4 -->|e6 unconditional / in-slot 0| F1_B5
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | register:8:8 != 0 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | register:8:8 == 0 | no |
| e4 | B2 | 0 | B4 | 0 | unconditional | true | no |
| e5 | B3 | 0 | B4 | 1 | unconditional | true | no |
| e6 | B4 | 0 | B5 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V1["V1 constant\n0x2f2102:8\n0x2f2102"]
class F1_V1 constantValue;
F1_V2["V2 local entry\nregister:0x8:8"]
class F1_V2 entryPoint;
F1_V3["V3 constant\n0x2f2103:8\n0x2f2103"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x2f2200:8\n0x2f2200"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x0:8\n0x0"]
class F1_V5 constantValue;
F1_O1["O1 CBRANCH\nB1"]
F1_O2["O2 BRANCH\nB2"]
F1_O3["O3 BRANCH\nB3"]
F1_O4["O4 CALL\nB4"]
F1_O5["O5 RETURN\nB5"]
F1_V1 -->|input 0| F1_O1
F1_V2 -->|input 1| F1_O1
F1_V3 -->|input 0| F1_O2
F1_V3 -->|input 0| F1_O3
F1_V4 -->|input 0| F1_O4
F1_V5 -->|input 0| F1_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f2100 + 0 | CBRANCH | V1, V2 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f2101 + 0 | BRANCH | V3 | — | (true && register:8:8 == 0) | exact under CFG |
| O3 | B3 | ram:0x2f2102 + 0 | BRANCH | V3 | — | (true && register:8:8 != 0) | exact under CFG |
| O4 | B4 | ram:0x2f2103 + 0 | CALL | V4 | — | ((true && register:8:8 != 0) \|\| (true && register:8:8 == 0)) | exact under CFG |
| O5 | B5 | ram:0x2f2104 + 0 | RETURN | V5 | — | ((true && register:8:8 != 0) \|\| (true && register:8:8 == 0)) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x2f2102:8 | — | 0x2f2102 |  | yes |
| V2 | local entry | register:0x8:8 | — | — |  | yes |
| V3 | constant | 0x2f2103:8 | — | 0x2f2103 |  | yes |
| V4 | constant | 0x2f2200:8 | — | 0x2f2200 |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| unnamed register slice (register offset 0x8, 8 bytes) | O1 CBRANCH input[1] | V2 | unnamed register slice (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| unnamed register slice (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| guarded_return_relay@ram:3088640/g:2/call:3088643:0 | 0 | O4 | V4 | 0x2f2200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function guarded_return_leaf

Entry: ram:0x2f2200; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t guarded_return_leaf(uint64_t value) {
    if (value == 0U) {
        return UINT64_C(0x42);
    }
    return UINT64_C(0x21);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f2200 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2f2201 | 0 | CBRANCH | — | 0x2f2204:8, u_20:1 |
| ram:0x2f2202 | 0 | COPY | RAX | 0x21:8 |
| ram:0x2f2203 | 0 | BRANCH | — | 0x2f2205:8 |
| ram:0x2f2204 | 0 | COPY | RAX | 0x42:8 |
| ram:0x2f2205 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x2f2200 … ram:0x2f2201\nops=2"]
F2_B2["B2\nram:0x2f2202 … ram:0x2f2203\nops=2"]
F2_B3["B3\nram:0x2f2204 … ram:0x2f2204\nops=1"]
F2_B4["B4\nram:0x2f2205 … ram:0x2f2205\nops=1"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 taken / in-slot 0| F2_B3
F2_B1 -->|e3 fallthrough / in-slot 0| F2_B2
F2_B2 -->|e4 unconditional / in-slot 0| F2_B4
F2_B3 -->|e5 unconditional / in-slot 1| F2_B4
class F2_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | RCX == 0x0:8 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | RCX != 0x0:8 | no |
| e4 | B2 | 0 | B4 | 0 | unconditional | true | no |
| e5 | B3 | 0 | B4 | 1 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F2_V2["V2 SSA output\nRAX"]
F2_V3["V3 SSA output\nRAX"]
F2_V4["V4 local entry\nRCX"]
class F2_V4 entryPoint;
F2_V5["V5 constant\n0x0:8\n0x0"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x2f2204:8\n0x2f2204"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0x21:8\n0x21"]
class F2_V7 constantValue;
F2_V8["V8 constant\n0x2f2205:8\n0x2f2205"]
class F2_V8 constantValue;
F2_V9["V9 constant\n0x42:8\n0x42"]
class F2_V9 constantValue;
F2_O1["O1 INT_EQUAL\nB1"]
F2_O2["O2 CBRANCH\nB1"]
F2_O3["O3 COPY\nB2"]
F2_O4["O4 BRANCH\nB2"]
F2_O5["O5 COPY\nB3"]
F2_O6["O6 RETURN\nB4"]
F2_V4 -->|input 0| F2_O1
F2_V5 -->|input 1| F2_O1
F2_V6 -->|input 0| F2_O2
F2_O1 -->|writes u_20:1 / input 1| F2_O2
F2_V7 -->|input 0| F2_O3
F2_O3 -->|writes RAX| F2_V2
F2_V8 -->|input 0| F2_O4
F2_V9 -->|input 0| F2_O5
F2_O5 -->|writes RAX| F2_V3
F2_V5 -->|input 0| F2_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f2200 + 0 | INT_EQUAL | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f2201 + 0 | CBRANCH | V6, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f2202 + 0 | COPY | V7 | V2 | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x2f2203 + 0 | BRANCH | V8 | — | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0x2f2204 + 0 | COPY | V9 | V3 | (true && RCX == 0x0:8) | exact under CFG |
| O6 | B4 | ram:0x2f2205 + 0 | RETURN | V5 | — | ((true && RCX != 0x0:8) \|\| (true && RCX == 0x0:8)) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_20:1 | O1 | — |  | yes |
| V2 | SSA output | RAX | O3 | — |  | yes |
| V3 | SSA output | RAX | O5 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
| V6 | constant | 0x2f2204:8 | — | 0x2f2204 |  | yes |
| V7 | constant | 0x21:8 | — | 0x21 |  | yes |
| V8 | constant | 0x2f2205:8 | — | 0x2f2205 |  | yes |
| V9 | constant | 0x42:8 | — | 0x42 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V1 | u_20:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: guarded_return_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **7**; nodes: **9**; edges: **10**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("guarded_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_O1["guarded_return_caller / O1 CALL<br/>ram:0x2f2000<br/>inputs 0x2f2100:8"]
F2_V2(["guarded_return_leaf / V2 SSA output<br/>RAX<br/>def O3"])
F2_V3(["guarded_return_leaf / V3 SSA output<br/>RAX<br/>def O5"])
F2_V7(["guarded_return_leaf / V7 constant<br/>0x21:8<br/>0x21"])
class F2_V7 constantValue;
F2_V9(["guarded_return_leaf / V9 constant<br/>0x42:8<br/>0x42"])
class F2_V9 constantValue;
F2_O3["guarded_return_leaf / O3 COPY<br/>ram:0x2f2202<br/>writes RAX<br/>inputs 0x21:8"]
F2_O5["guarded_return_leaf / O5 COPY<br/>ram:0x2f2204<br/>writes RAX<br/>inputs 0x42:8"]
F1_O4["guarded_return_relay / O4 CALL<br/>ram:0x2f2103<br/>inputs 0x2f2200:8"]
F0_V1 -.->|call effect / return state / may / &#40;target&#40;guarded_return_relay@ram:3088640&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0&#41;&#41; &amp;&amp; target&#40;guarded_return_leaf@ram:3088896&#41; &amp;&amp; register:8:8 != 0x0:8&#41;| F0_O1
F0_V1 -.->|call effect / return state / may / &#40;target&#40;guarded_return_relay@ram:3088640&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0&#41;&#41; &amp;&amp; target&#40;guarded_return_leaf@ram:3088896&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F0_O1
F1_O4 -.->|call effect / return state / may / &#40;target&#40;guarded_return_relay@ram:3088640&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0&#41;&#41; &amp;&amp; target&#40;guarded_return_leaf@ram:3088896&#41; &amp;&amp; register:8:8 != 0x0:8&#41;| F2_V2
F1_O4 -.->|call effect / return state / may / &#40;target&#40;guarded_return_relay@ram:3088640&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0&#41;&#41; &amp;&amp; target&#40;guarded_return_leaf@ram:3088896&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F2_V3
F2_O3 -->|value / def-use / must / &#40;target&#40;guarded_return_relay@ram:3088640&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0&#41;&#41; &amp;&amp; target&#40;guarded_return_leaf@ram:3088896&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain guarded_return_caller@ram:3088384/g:3/call:3088384:0 -&gt; guarded_return_relay@ram:3088640/g:2/call:3088643:0| F2_V7
F2_O5 -->|value / def-use / must / &#40;target&#40;guarded_return_relay@ram:3088640&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0&#41;&#41; &amp;&amp; target&#40;guarded_return_leaf@ram:3088896&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_return_caller@ram:3088384/g:3/call:3088384:0 -&gt; guarded_return_relay@ram:3088640/g:2/call:3088643:0| F2_V9
F2_V2 -->|value / def-use / must / &#40;target&#40;guarded_return_relay@ram:3088640&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0&#41;&#41; &amp;&amp; target&#40;guarded_return_leaf@ram:3088896&#41; &amp;&amp; register:8:8 != 0x0:8&#41; / call chain guarded_return_caller@ram:3088384/g:3/call:3088384:0 -&gt; guarded_return_relay@ram:3088640/g:2/call:3088643:0| F2_O3
F2_V3 -->|value / def-use / must / &#40;target&#40;guarded_return_relay@ram:3088640&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0&#41;&#41; &amp;&amp; target&#40;guarded_return_leaf@ram:3088896&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain guarded_return_caller@ram:3088384/g:3/call:3088384:0 -&gt; guarded_return_relay@ram:3088640/g:2/call:3088643:0| F2_O5
F0_O1 -.->|call effect / return state / may / &#40;target&#40;guarded_return_relay@ram:3088640&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0&#41;&#41; &amp;&amp; target&#40;guarded_return_leaf@ram:3088896&#41; &amp;&amp; register:8:8 != 0x0:8&#41;| F1_O4
F0_O1 -.->|call effect / return state / may / &#40;target&#40;guarded_return_relay@ram:3088640&#41; &amp;&amp; &#40;&#40;true &amp;&amp; register:8:8 != 0&#41; &#124;&#124; &#40;true &amp;&amp; register:8:8 == 0&#41;&#41; &amp;&amp; target&#40;guarded_return_leaf@ram:3088896&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("guarded_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["guarded_return_caller / V2 SSA output<br/>u_28:8<br/>def O2"])
F0_O2["guarded_return_caller / O2 COPY<br/>ram:0x2f2001<br/>writes u_28:8<br/>inputs RAX"]
F0_V1 -->|value / def-use / must| F0_O2
F0_O2 -->|value / def-use / must| F0_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

