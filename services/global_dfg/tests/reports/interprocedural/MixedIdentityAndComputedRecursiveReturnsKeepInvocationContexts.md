# Global DFG Integration Report: MixedIdentityAndComputedRecursiveReturnsKeepInvocationContexts

This grounded A <-> B Low P-code SCC mixes an unchanged recursive return edge with computed return edges. The report should show all exact terminal producer paths while keeping caller and callee guards in their own invocation contexts.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["mixed_recursive_caller<br/>ram:0x2fa300"])
CALL_F1(["mixed_recursive_A<br/>ram:0x2fa100"])
CALL_F2(["mixed_recursive_B<br/>ram:0x2fa200"])
CALL_F0 -->|O2 at ram:0x2fa301 / direct| CALL_F1
CALL_F1 -->|O7 at ram:0x2fa106 / direct| CALL_F2
CALL_F1 -->|O11 at ram:0x2fa10a / direct| CALL_F2
CALL_F2 -->|O5 at ram:0x2fa204 / direct| CALL_F1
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
| mixed_recursive_caller | none | no | none |
| mixed_recursive_A | none | no | none |
| mixed_recursive_B | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| mixed_recursive_caller | ram:0x2fa300 | 2 | 4 | 6 | 1 | 0 | yes |
| mixed_recursive_A | ram:0x2fa100 | 7 | 14 | 16 | 2 | 0 | yes |
| mixed_recursive_B | ram:0x2fa200 | 4 | 9 | 13 | 1 | 0 | yes |

## Query observations

- A has a base return, an unchanged call-result route to B, and a separate computed B()+5 route; B has a base return and a computed A()+11 route.
- The identity-only subgraph is acyclic (A -> B), while computed routes close the A <-> B call-graph SCC.
- The iterative query retains A's base and computed producers plus B's base and computed producers reached through A's unchanged-return call.
- B's source-local guard stays on the producer; A's identity-call branch predicate is attached as a separate invocation context, not conjoined across activations.
- Every returned producer preserves exact operation/callsite provenance. Identity-transferred alternatives are MAY, and no arithmetic result is folded or labeled as a copy.
- The recursive-reference mode exposes the same four concrete producer identities, while it may retain a conservative cycle frontier.

## Function mixed_recursive_caller

Entry: ram:0x2fa300; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t mixed_recursive_A(uint64_t n);
uint64_t mixed_recursive_caller(void) { return mixed_recursive_A(2); }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2fa300 | 0 | COPY | RCX | 0x2:8 |
| ram:0x2fa301 | 0 | CALL | — | 0x2fa100:8 |
| ram:0x2fa302 | 0 | COPY | u_40:8 | RAX |
| ram:0x2fa303 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x2fa300 … ram:0x2fa301\nops=2"]
F0_B2["B2\nram:0x2fa302 … ram:0x2fa303\nops=2"]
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
F0_V2["V2 SSA output\nRCX"]
F0_V3["V3 SSA output\nu_40:8"]
F0_V4["V4 constant\n0x2:8\n0x2"]
class F0_V4 constantValue;
F0_V5["V5 constant\n0x2fa100:8\n0x2fa100"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x0:8\n0x0"]
class F0_V6 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 CALL\nB1"]
F0_O3["O3 COPY\nB2"]
F0_O4["O4 RETURN\nB2"]
F0_V4 -->|input 0| F0_O1
F0_O1 -->|writes RCX| F0_V2
F0_V5 -->|input 0| F0_O2
F0_V1 -->|input 0| F0_O3
F0_O3 -->|writes u_40:8| F0_V3
F0_V6 -->|input 0| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2fa300 + 0 | COPY | V4 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x2fa301 + 0 | CALL | V5 | — | true | exact under CFG |
| O3 | B2 | ram:0x2fa302 + 0 | COPY | V1 | V3 | true | exact under CFG |
| O4 | B2 | ram:0x2fa303 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O2 | — |  | yes |
| V2 | SSA output | RCX | O1 | — |  | yes |
| V3 | SSA output | u_40:8 | O3 | — |  | yes |
| V4 | constant | 0x2:8 | — | 0x2 |  | yes |
| V5 | constant | 0x2fa100:8 | — | 0x2fa100 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 | 0 | O2 | V5 | 0x2fa100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function mixed_recursive_A

Entry: ram:0x2fa100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t mixed_recursive_B(uint64_t n);
uint64_t mixed_recursive_A(uint64_t n) {
    if (n == 0) return UINT64_C(0xa5);
    if (n == 1) return mixed_recursive_B(0);
    return mixed_recursive_B(n - 1) + 5;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2fa100 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2fa101 | 0 | CBRANCH | — | 0x2fa10c:8, u_20:1 |
| ram:0x2fa102 | 0 | INT_EQUAL | u_21:1 | RCX, 0x1:8 |
| ram:0x2fa103 | 0 | CBRANCH | — | 0x2fa109:8, u_21:1 |
| ram:0x2fa104 | 0 | INT_SUB | u_28:8 | RCX, 0x1:8 |
| ram:0x2fa105 | 0 | COPY | RCX | u_28:8 |
| ram:0x2fa106 | 0 | CALL | — | 0x2fa200:8 |
| ram:0x2fa107 | 0 | INT_ADD | RAX | RAX, 0x5:8 |
| ram:0x2fa108 | 0 | RETURN | — | 0x0:8 |
| ram:0x2fa109 | 0 | COPY | RCX | 0x0:8 |
| ram:0x2fa10a | 0 | CALL | — | 0x2fa200:8 |
| ram:0x2fa10b | 0 | RETURN | — | 0x0:8 |
| ram:0x2fa10c | 0 | COPY | RAX | 0xa5:8 |
| ram:0x2fa10d | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x2fa100 … ram:0x2fa101\nops=2"]
F1_B2["B2\nram:0x2fa102 … ram:0x2fa103\nops=2"]
F1_B3["B3\nram:0x2fa104 … ram:0x2fa106\nops=3"]
F1_B4["B4\nram:0x2fa107 … ram:0x2fa108\nops=2"]
F1_B5["B5\nram:0x2fa109 … ram:0x2fa10a\nops=2"]
F1_B6["B6\nram:0x2fa10b … ram:0x2fa10b\nops=1"]
F1_B7["B7\nram:0x2fa10c … ram:0x2fa10d\nops=2"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 taken / in-slot 0| F1_B7
F1_B1 -->|e3 fallthrough / in-slot 0| F1_B2
F1_B2 -->|e4 taken / in-slot 0| F1_B5
F1_B2 -->|e5 fallthrough / in-slot 0| F1_B3
F1_B3 -->|e6 unconditional / in-slot 0| F1_B4
F1_B5 -->|e7 unconditional / in-slot 0| F1_B6
class F1_ENTRY entryPoint;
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
F1_V1["V1 call effect\nRAX"]
F1_V5["V5 SSA output\nRCX"]
F1_V6["V6 SSA output\nRAX"]
F1_V7["V7 SSA output\nRCX"]
F1_V8["V8 SSA output\nRAX"]
F1_V9["V9 local entry\nRCX"]
class F1_V9 entryPoint;
F1_V10["V10 constant\n0x0:8\n0x0"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0x2fa10c:8\n0x2fa10c"]
class F1_V11 constantValue;
F1_V12["V12 constant\n0x1:8\n0x1"]
class F1_V12 constantValue;
F1_V13["V13 constant\n0x2fa109:8\n0x2fa109"]
class F1_V13 constantValue;
F1_V14["V14 constant\n0x2fa200:8\n0x2fa200"]
class F1_V14 constantValue;
F1_V15["V15 constant\n0x5:8\n0x5"]
class F1_V15 constantValue;
F1_V16["V16 constant\n0xa5:8\n0xa5"]
class F1_V16 constantValue;
F1_O1["O1 INT_EQUAL\nB1"]
F1_O2["O2 CBRANCH\nB1"]
F1_O3["O3 INT_EQUAL\nB2"]
F1_O4["O4 CBRANCH\nB2"]
F1_O5["O5 INT_SUB\nB3"]
F1_O6["O6 COPY\nB3"]
F1_O7["O7 CALL\nB3"]
F1_O8["O8 INT_ADD\nB4"]
F1_O9["O9 RETURN\nB4"]
F1_O10["O10 COPY\nB5"]
F1_O11["O11 CALL\nB5"]
F1_O12["O12 RETURN\nB6"]
F1_O13["O13 COPY\nB7"]
F1_O14["O14 RETURN\nB7"]
F1_V9 -->|input 0| F1_O1
F1_V10 -->|input 1| F1_O1
F1_V11 -->|input 0| F1_O2
F1_O1 -->|writes u_20:1 / input 1| F1_O2
F1_V9 -->|input 0| F1_O3
F1_V12 -->|input 1| F1_O3
F1_V13 -->|input 0| F1_O4
F1_O3 -->|writes u_21:1 / input 1| F1_O4
F1_V9 -->|input 0| F1_O5
F1_V12 -->|input 1| F1_O5
F1_O5 -->|writes u_28:8 / input 0| F1_O6
F1_O6 -->|writes RCX| F1_V5
F1_V14 -->|input 0| F1_O7
F1_V1 -->|input 0| F1_O8
F1_V15 -->|input 1| F1_O8
F1_O8 -->|writes RAX| F1_V6
F1_V10 -->|input 0| F1_O9
F1_V10 -->|input 0| F1_O10
F1_O10 -->|writes RCX| F1_V7
F1_V14 -->|input 0| F1_O11
F1_V10 -->|input 0| F1_O12
F1_V16 -->|input 0| F1_O13
F1_O13 -->|writes RAX| F1_V8
F1_V10 -->|input 0| F1_O14
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2fa100 + 0 | INT_EQUAL | V9, V10 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x2fa101 + 0 | CBRANCH | V11, V2 | — | true | exact under CFG |
| O3 | B2 | ram:0x2fa102 + 0 | INT_EQUAL | V9, V12 | V3 | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x2fa103 + 0 | CBRANCH | V13, V3 | — | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B3 | ram:0x2fa104 + 0 | INT_SUB | V9, V12 | V4 | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O6 | B3 | ram:0x2fa105 + 0 | COPY | V4 | V5 | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O7 | B3 | ram:0x2fa106 + 0 | CALL | V14 | — | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O8 | B4 | ram:0x2fa107 + 0 | INT_ADD | V1, V15 | V6 | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O9 | B4 | ram:0x2fa108 + 0 | RETURN | V10 | — | ((true && RCX != 0x0:8) && RCX != 0x1:8) | exact under CFG |
| O10 | B5 | ram:0x2fa109 + 0 | COPY | V10 | V7 | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O11 | B5 | ram:0x2fa10a + 0 | CALL | V14 | — | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O12 | B6 | ram:0x2fa10b + 0 | RETURN | V10 | — | ((true && RCX != 0x0:8) && RCX == 0x1:8) | exact under CFG |
| O13 | B7 | ram:0x2fa10c + 0 | COPY | V16 | V8 | (true && RCX == 0x0:8) | exact under CFG |
| O14 | B7 | ram:0x2fa10d + 0 | RETURN | V10 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O7 | — |  | yes |
| V2 | SSA output | u_20:1 | O1 | — |  | yes |
| V3 | SSA output | u_21:1 | O3 | — |  | yes |
| V4 | SSA output | u_28:8 | O5 | — |  | yes |
| V5 | SSA output | RCX | O6 | — |  | yes |
| V6 | SSA output | RAX | O8 | — |  | yes |
| V7 | SSA output | RCX | O10 | — |  | yes |
| V8 | SSA output | RAX | O13 | — |  | yes |
| V9 | local entry | RCX | — | — |  | yes |
| V10 | constant | 0x0:8 | — | 0x0 |  | yes |
| V11 | constant | 0x2fa10c:8 | — | 0x2fa10c |  | yes |
| V12 | constant | 0x1:8 | — | 0x1 |  | yes |
| V13 | constant | 0x2fa109:8 | — | 0x2fa109 |  | yes |
| V14 | constant | 0x2fa200:8 | — | 0x2fa200 |  | yes |
| V15 | constant | 0x5:8 | — | 0x5 |  | yes |
| V16 | constant | 0xa5:8 | — | 0xa5 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V2 | u_20:1 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_21:1 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_SUB input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O6 COPY input[0] | V4 | u_28:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mixed_recursive_A@ram:3121408/g:2/call:3121414:0 | 0 | O7 | V14 | 0x2fa200 | virtual target/effect relation resolved at query time |
| mixed_recursive_A@ram:3121408/g:2/call:3121418:0 | 0 | O11 | V14 | 0x2fa200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function mixed_recursive_B

Entry: ram:0x2fa200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t mixed_recursive_A(uint64_t n);
uint64_t mixed_recursive_B(uint64_t n) {
    if (n == 0) return UINT64_C(0xb6);
    return mixed_recursive_A(n - 1) + 11;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2fa200 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2fa201 | 0 | CBRANCH | — | 0x2fa207:8, u_20:1 |
| ram:0x2fa202 | 0 | INT_SUB | u_28:8 | RCX, 0x1:8 |
| ram:0x2fa203 | 0 | COPY | RCX | u_28:8 |
| ram:0x2fa204 | 0 | CALL | — | 0x2fa100:8 |
| ram:0x2fa205 | 0 | INT_ADD | RAX | RAX, 0xb:8 |
| ram:0x2fa206 | 0 | RETURN | — | 0x0:8 |
| ram:0x2fa207 | 0 | COPY | RAX | 0xb6:8 |
| ram:0x2fa208 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x2fa200 … ram:0x2fa201\nops=2"]
F2_B2["B2\nram:0x2fa202 … ram:0x2fa204\nops=3"]
F2_B3["B3\nram:0x2fa205 … ram:0x2fa206\nops=2"]
F2_B4["B4\nram:0x2fa207 … ram:0x2fa208\nops=2"]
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
F2_V5["V5 SSA output\nRAX"]
F2_V6["V6 SSA output\nRAX"]
F2_V7["V7 local entry\nRCX"]
class F2_V7 entryPoint;
F2_V8["V8 constant\n0x0:8\n0x0"]
class F2_V8 constantValue;
F2_V9["V9 constant\n0x2fa207:8\n0x2fa207"]
class F2_V9 constantValue;
F2_V10["V10 constant\n0x1:8\n0x1"]
class F2_V10 constantValue;
F2_V11["V11 constant\n0x2fa100:8\n0x2fa100"]
class F2_V11 constantValue;
F2_V12["V12 constant\n0xb:8\n0xb"]
class F2_V12 constantValue;
F2_V13["V13 constant\n0xb6:8\n0xb6"]
class F2_V13 constantValue;
F2_O1["O1 INT_EQUAL\nB1"]
F2_O2["O2 CBRANCH\nB1"]
F2_O3["O3 INT_SUB\nB2"]
F2_O4["O4 COPY\nB2"]
F2_O5["O5 CALL\nB2"]
F2_O6["O6 INT_ADD\nB3"]
F2_O7["O7 RETURN\nB3"]
F2_O8["O8 COPY\nB4"]
F2_O9["O9 RETURN\nB4"]
F2_V7 -->|input 0| F2_O1
F2_V8 -->|input 1| F2_O1
F2_V9 -->|input 0| F2_O2
F2_O1 -->|writes u_20:1 / input 1| F2_O2
F2_V7 -->|input 0| F2_O3
F2_V10 -->|input 1| F2_O3
F2_O3 -->|writes u_28:8 / input 0| F2_O4
F2_O4 -->|writes RCX| F2_V4
F2_V11 -->|input 0| F2_O5
F2_V1 -->|input 0| F2_O6
F2_V12 -->|input 1| F2_O6
F2_O6 -->|writes RAX| F2_V5
F2_V8 -->|input 0| F2_O7
F2_V13 -->|input 0| F2_O8
F2_O8 -->|writes RAX| F2_V6
F2_V8 -->|input 0| F2_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2fa200 + 0 | INT_EQUAL | V7, V8 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x2fa201 + 0 | CBRANCH | V9, V2 | — | true | exact under CFG |
| O3 | B2 | ram:0x2fa202 + 0 | INT_SUB | V7, V10 | V3 | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B2 | ram:0x2fa203 + 0 | COPY | V3 | V4 | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B2 | ram:0x2fa204 + 0 | CALL | V11 | — | (true && RCX != 0x0:8) | exact under CFG |
| O6 | B3 | ram:0x2fa205 + 0 | INT_ADD | V1, V12 | V5 | (true && RCX != 0x0:8) | exact under CFG |
| O7 | B3 | ram:0x2fa206 + 0 | RETURN | V8 | — | (true && RCX != 0x0:8) | exact under CFG |
| O8 | B4 | ram:0x2fa207 + 0 | COPY | V13 | V6 | (true && RCX == 0x0:8) | exact under CFG |
| O9 | B4 | ram:0x2fa208 + 0 | RETURN | V8 | — | (true && RCX == 0x0:8) | exact under CFG |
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
| V6 | SSA output | RAX | O8 | — |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | constant | 0x0:8 | — | 0x0 |  | yes |
| V9 | constant | 0x2fa207:8 | — | 0x2fa207 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x2fa100:8 | — | 0x2fa100 |  | yes |
| V12 | constant | 0xb:8 | — | 0xb |  | yes |
| V13 | constant | 0xb6:8 | — | 0xb6 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 CBRANCH input[1] | V2 | u_20:1 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_SUB input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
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
| mixed_recursive_B@ram:3121664/g:3/call:3121668:0 | 0 | O5 | V11 | 0x2fa100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: mixed_recursive_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **partial**; reason: `call_depth_budget`; traversed states: **204**; nodes: **18**; edges: **239**; frontiers: **5**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["mixed_recursive_A / V1 call effect<br/>RAX<br/>def O7"])
F1_V6(["mixed_recursive_A / V6 SSA output<br/>RAX<br/>def O8"])
F1_V8(["mixed_recursive_A / V8 SSA output<br/>RAX<br/>def O13"])
F1_V15(["mixed_recursive_A / V15 constant<br/>0x5:8<br/>0x5"])
class F1_V15 constantValue;
F1_V16(["mixed_recursive_A / V16 constant<br/>0xa5:8<br/>0xa5"])
class F1_V16 constantValue;
F1_O8["mixed_recursive_A / O8 INT_ADD<br/>ram:0x2fa107<br/>writes RAX<br/>inputs RAX, 0x5:8"]
F1_O11["mixed_recursive_A / O11 CALL<br/>ram:0x2fa10a<br/>inputs 0x2fa200:8"]
F1_O13["mixed_recursive_A / O13 COPY<br/>ram:0x2fa10c<br/>writes RAX<br/>inputs 0xa5:8"]
F2_V1(["mixed_recursive_B / V1 call effect<br/>RAX<br/>def O5"])
F2_V5(["mixed_recursive_B / V5 SSA output<br/>RAX<br/>def O6"])
F2_V6(["mixed_recursive_B / V6 SSA output<br/>RAX<br/>def O8"])
F2_V12(["mixed_recursive_B / V12 constant<br/>0xb:8<br/>0xb"])
class F2_V12 constantValue;
F2_V13(["mixed_recursive_B / V13 constant<br/>0xb6:8<br/>0xb6"])
class F2_V13 constantValue;
F2_O5["mixed_recursive_B / O5 CALL<br/>ram:0x2fa204<br/>inputs 0x2fa100:8"]
F2_O6["mixed_recursive_B / O6 INT_ADD<br/>ram:0x2fa205<br/>writes RAX<br/>inputs RAX, 0xb:8"]
F2_O8["mixed_recursive_B / O8 COPY<br/>ram:0x2fa207<br/>writes RAX<br/>inputs 0xb6:8"]
F0_V1(("mixed_recursive_caller / V1 call effect<br/>RAX<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_O2["mixed_recursive_caller / O2 CALL<br/>ram:0x2fa301<br/>inputs 0x2fa100:8"]
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V1
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V1
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V1
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V1
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V1
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V1
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V1
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0| F1_V1
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V1
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V1
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V1
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V1
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V1
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V6
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V6
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V6
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V6
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V6
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V6
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V6
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V6
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V6
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V6
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V6
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V6
F0_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0| F1_V6
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V8
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V8
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V8
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V8
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V8
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V8
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V8
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V8
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V8
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V8
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V8
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V8
F0_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0| F1_V8
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V15
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V15
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V15
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V15
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V15
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V15
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V15
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0| F1_V15
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V15
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V15
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V15
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V15
F1_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V15
F1_O13 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V16
F1_O13 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V16
F1_O13 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V16
F1_O13 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V16
F1_O13 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V16
F1_O13 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V16
F1_O13 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V16
F1_O13 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V16
F1_O13 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V16
F1_O13 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V16
F1_O13 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V16
F1_O13 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_V16
F1_O13 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0| F1_V16
F1_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O8
F1_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O8
F1_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O8
F1_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O8
F1_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O8
F1_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O8
F1_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O8
F1_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0| F1_O8
F1_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O8
F1_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O8
F1_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O8
F1_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O8
F1_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O8
F2_O5 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F1_O11
F2_O5 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F1_O11
F2_O5 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F1_O11
F2_O5 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F1_O11
F2_O5 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F1_O11
F2_O5 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F1_O11
F2_O5 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F1_O11
F2_O5 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F1_O11
F2_O5 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F1_O11
F2_O5 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F1_O11
F2_O5 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O11
F2_O5 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F1_O11
F2_O5 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O11
F2_O5 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F1_O11
F0_O2 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F1_O11
F0_O2 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41;| F1_O11
F1_V8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O13
F1_V8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O13
F1_V8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O13
F1_V8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O13
F1_V8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O13
F1_V8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O13
F1_V8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O13
F1_V8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O13
F1_V8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O13
F1_V8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O13
F1_V8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O13
F1_V8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F1_O13
F1_V8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0| F1_O13
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V1
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V1
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V1
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V1
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V1
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V1
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V1
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V1
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V1
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V1
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V1
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V1
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V1
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F2_V1
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V1
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V1
F1_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V5
F1_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V5
F1_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V5
F1_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V5
F1_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V5
F1_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V5
F1_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V5
F1_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V5
F1_O11 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V5
F1_O11 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V5
F1_O11 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V5
F1_O11 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V5
F2_O5 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V5
F2_O5 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V5
F2_O5 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41;| F2_V5
F2_O5 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F2_V5
F1_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V6
F1_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V6
F1_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V6
F1_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V6
F1_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V6
F1_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V6
F1_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V6
F1_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V6
F1_O11 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V6
F1_O11 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V6
F1_O11 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V6
F1_O11 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V6
F1_O11 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V6
F1_O11 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F2_V6
F1_O11 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F2_V6
F1_O11 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V6
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V12
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V12
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V12
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V12
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V12
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V12
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V12
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V12
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V12
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V12
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V12
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V12
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V12
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F2_V12
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V12
F2_O6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V12
F2_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V13
F2_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V13
F2_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V13
F2_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V13
F2_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V13
F2_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V13
F2_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V13
F2_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V13
F2_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V13
F2_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V13
F2_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V13
F2_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V13
F2_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_V13
F2_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V13
F2_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V13
F2_O8 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_V13
F1_O11 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O5
F1_O11 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O5
F1_O11 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41;| F2_O5
F1_O11 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F2_O5
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O5
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O5
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O5
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_O5
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O5
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O5
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O5
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_O5
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O5
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O5
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F2_O5
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_O5
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F2_O5
F2_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_O5
F2_V5 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_O6
F2_V5 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_O6
F2_V5 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_O6
F2_V5 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O6
F2_V5 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_O6
F2_V5 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O6
F2_V5 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O6
F2_V5 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O6
F2_V5 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O6
F2_V5 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O6
F2_V5 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O6
F2_V5 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_O6
F2_V5 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O6
F2_V5 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0| F2_O6
F2_V5 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_O6
F2_V5 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_O6
F2_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O8
F2_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O8
F2_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O8
F2_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O8
F2_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_O8
F2_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_O8
F2_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_O8
F2_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O8
F2_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_O8
F2_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O8
F2_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O8
F2_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_O8
F2_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 != 0x1:8 &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0| F2_O8
F2_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_O8
F2_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_O8
F2_V6 -->|value / def-use / must / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0| F2_O8
F0_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41; &amp;&amp; register:8:8 == 0x0:8&#41;| F0_O2
F0_V1 -.->|call effect / return state / may / &#40;target&#40;mixed_recursive_A@ram:3121408&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; register:8:8 == 0x1:8 &amp;&amp; target&#40;mixed_recursive_B@ram:3121664&#41;&#41;| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: call_depth_or_cycle<br/>node: mixed_recursive_A / O11 CALL<br/>ram:0x2fa10a<br/>inputs 0x2fa200:8<br/>guard: unknown<br/>call chain: mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0<br/>certainty: unknown"}}
F1_O11 -.->|incomplete frontier| F0_V1_BACKWARD_FRONTIER_0
F0_V1_BACKWARD_FRONTIER_1{{"Traversal frontier<br/>reason: call_depth_or_cycle<br/>node: mixed_recursive_A / O11 CALL<br/>ram:0x2fa10a<br/>inputs 0x2fa200:8<br/>guard: unknown<br/>call chain: mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0<br/>certainty: unknown"}}
F1_O11 -.->|incomplete frontier| F0_V1_BACKWARD_FRONTIER_1
F0_V1_BACKWARD_FRONTIER_2{{"Traversal frontier<br/>reason: call_depth_or_cycle<br/>node: mixed_recursive_A / O11 CALL<br/>ram:0x2fa10a<br/>inputs 0x2fa200:8<br/>guard: unknown<br/>call chain: mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0<br/>certainty: unknown"}}
F1_O11 -.->|incomplete frontier| F0_V1_BACKWARD_FRONTIER_2
F0_V1_BACKWARD_FRONTIER_3{{"Traversal frontier<br/>reason: call_depth_or_cycle<br/>node: mixed_recursive_A / O11 CALL<br/>ram:0x2fa10a<br/>inputs 0x2fa200:8<br/>guard: unknown<br/>call chain: mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0<br/>certainty: unknown"}}
F1_O11 -.->|incomplete frontier| F0_V1_BACKWARD_FRONTIER_3
F0_V1_BACKWARD_FRONTIER_4{{"Traversal frontier<br/>reason: call_depth_or_cycle<br/>node: mixed_recursive_A / O11 CALL<br/>ram:0x2fa10a<br/>inputs 0x2fa200:8<br/>guard: unknown<br/>call chain: mixed_recursive_caller@ram:3121920/g:1/call:3121921:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121414:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0 -&gt; mixed_recursive_A@ram:3121408/g:2/call:3121418:0 -&gt; mixed_recursive_B@ram:3121664/g:3/call:3121668:0<br/>certainty: unknown"}}
F1_O11 -.->|incomplete frontier| F0_V1_BACKWARD_FRONTIER_4
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
class F0_V1_BACKWARD_FRONTIER_1 traversalFrontier;
class F0_V1_BACKWARD_FRONTIER_2 traversalFrontier;
class F0_V1_BACKWARD_FRONTIER_3 traversalFrontier;
class F0_V1_BACKWARD_FRONTIER_4 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("mixed_recursive_caller / V1 call effect<br/>RAX<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V3(["mixed_recursive_caller / V3 SSA output<br/>u_40:8<br/>def O3"])
F0_O3["mixed_recursive_caller / O3 COPY<br/>ram:0x2fa302<br/>writes u_40:8<br/>inputs RAX"]
F0_V1 -->|value / def-use / must| F0_O3
F0_O3 -->|value / def-use / must| F0_V3
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
