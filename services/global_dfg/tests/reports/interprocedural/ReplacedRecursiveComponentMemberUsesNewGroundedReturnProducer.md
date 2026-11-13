# Global DFG Integration Report: ReplacedRecursiveComponentMemberUsesNewGroundedReturnProducer

A and B form a direct recursive return component with independently grounded constant exits. After the first query, B is replaced at the same function identity with a different base constant. The query-time fixed point, differential recursive reference, and caller-rooted traversal must use B's new graph revision and must not retain the replaced producer.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["revisioned_component_caller<br/>ram:0x2f7200"])
CALL_F1(["revisioned_component_A<br/>ram:0x2f7000"])
CALL_F2(["revisioned_component_B<br/>ram:0x2f7100"])
CALL_F0 -->|O1 at ram:0x2f7200 / direct| CALL_F1
CALL_F1 -->|O3 at ram:0x2f7002 / direct| CALL_F2
CALL_F2 -->|O3 at ram:0x2f7102 / direct| CALL_F1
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
| revisioned_component_caller | none | no | none |
| revisioned_component_A | none | no | none |
| revisioned_component_B | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| revisioned_component_caller | ram:0x2f7200 | 2 | 3 | 4 | 1 | 0 | yes |
| revisioned_component_A | ram:0x2f7000 | 4 | 6 | 7 | 1 | 0 | yes |
| revisioned_component_B | ram:0x2f7100 | 4 | 6 | 7 | 1 | 0 | yes |

## Query observations

- The initial A/B SCC summary resolves A's 0xa1 and B's 0xb2 terminal producers.
- B is replaced in the same live service under the same function identity but with a new graph revision.
- The rebuilt fixed point contains A's unchanged 0xa1 and B's replacement 0xc3 producer, with two recursive edges.
- Neither the summary, recursive-reference result, nor backward traversal retains a producer from B's previous revision.
- Backward traversal reaches the current A/B producers; forward traversal reaches the unchanged caller's observation.

## Function revisioned_component_caller

Entry: ram:0x2f7200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t revisioned_component_A(uint64_t value);
uint64_t revisioned_component_caller(void) {
    return revisioned_component_A(unknown_input);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f7200 | 0 | CALL | — | 0x2f7000:8 |
| ram:0x2f7201 | 0 | COPY | u_40:8 | RAX |
| ram:0x2f7202 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x2f7200 … ram:0x2f7200\nops=1"]
F0_B2["B2\nram:0x2f7201 … ram:0x2f7202\nops=2"]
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
F0_V3["V3 constant\n0x2f7000:8\n0x2f7000"]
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
| O1 | B1 | ram:0x2f7200 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f7201 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x2f7202 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_40:8 | O2 | — |  | yes |
| V3 | constant | 0x2f7000:8 | — | 0x2f7000 |  | yes |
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
| revisioned_component_caller@ram:3109376/g:3/call:3109376:0 | 0 | O1 | V3 | 0x2f7000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function revisioned_component_A

Entry: ram:0x2f7000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t revisioned_component_B(uint64_t value);
uint64_t revisioned_component_A(uint64_t value) {
    if (value == 0U) return UINT64_C(0xa1);
    return revisioned_component_B(value);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f7000 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2f7001 | 0 | CBRANCH | — | 0x2f7004:8, u_20:1 |
| ram:0x2f7002 | 0 | CALL | — | 0x2f7100:8 |
| ram:0x2f7003 | 0 | RETURN | — | 0x0:8 |
| ram:0x2f7004 | 0 | COPY | RAX | 0xa1:8 |
| ram:0x2f7005 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x2f7000 … ram:0x2f7001\nops=2"]
F1_B2["B2\nram:0x2f7002 … ram:0x2f7002\nops=1"]
F1_B3["B3\nram:0x2f7003 … ram:0x2f7003\nops=1"]
F1_B4["B4\nram:0x2f7004 … ram:0x2f7005\nops=2"]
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
F1_V2["V2 SSA output\nRAX"]
F1_V3["V3 local entry\nRCX"]
class F1_V3 entryPoint;
F1_V4["V4 constant\n0x0:8\n0x0"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x2f7004:8\n0x2f7004"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x2f7100:8\n0x2f7100"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0xa1:8\n0xa1"]
class F1_V7 constantValue;
F1_O1["O1 INT_EQUAL\nB1"]
F1_O2["O2 CBRANCH\nB1"]
F1_O3["O3 CALL\nB2"]
F1_O4["O4 RETURN\nB3"]
F1_O5["O5 COPY\nB4"]
F1_O6["O6 RETURN\nB4"]
F1_V3 -->|input 0| F1_O1
F1_V4 -->|input 1| F1_O1
F1_V5 -->|input 0| F1_O2
F1_O1 -->|writes u_20:1 / input 1| F1_O2
F1_V6 -->|input 0| F1_O3
F1_V4 -->|input 0| F1_O4
F1_V7 -->|input 0| F1_O5
F1_O5 -->|writes RAX| F1_V2
F1_V4 -->|input 0| F1_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f7000 + 0 | INT_EQUAL | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f7001 + 0 | CBRANCH | V5, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f7002 + 0 | CALL | V6 | — | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B3 | ram:0x2f7003 + 0 | RETURN | V4 | — | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B4 | ram:0x2f7004 + 0 | COPY | V7 | V2 | (true && RCX == 0x0:8) | exact under CFG |
| O6 | B4 | ram:0x2f7005 + 0 | RETURN | V4 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_20:1 | O1 | — |  | yes |
| V2 | SSA output | RAX | O5 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
| V5 | constant | 0x2f7004:8 | — | 0x2f7004 |  | yes |
| V6 | constant | 0x2f7100:8 | — | 0x2f7100 |  | yes |
| V7 | constant | 0xa1:8 | — | 0xa1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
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
| revisioned_component_A@ram:3108864/g:1/call:3108866:0 | 0 | O3 | V6 | 0x2f7100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function revisioned_component_B

Entry: ram:0x2f7100; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t revisioned_component_A(uint64_t value);
uint64_t revisioned_component_B(uint64_t value) {
    if (value == 0U) return UINT64_C(0xc3);
    return revisioned_component_A(value);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f7100 | 0 | INT_EQUAL | u_20:1 | RCX, 0x0:8 |
| ram:0x2f7101 | 0 | CBRANCH | — | 0x2f7104:8, u_20:1 |
| ram:0x2f7102 | 0 | CALL | — | 0x2f7000:8 |
| ram:0x2f7103 | 0 | RETURN | — | 0x0:8 |
| ram:0x2f7104 | 0 | COPY | RAX | 0xc3:8 |
| ram:0x2f7105 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x2f7100 … ram:0x2f7101\nops=2"]
F2_B2["B2\nram:0x2f7102 … ram:0x2f7102\nops=1"]
F2_B3["B3\nram:0x2f7103 … ram:0x2f7103\nops=1"]
F2_B4["B4\nram:0x2f7104 … ram:0x2f7105\nops=2"]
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
F2_V2["V2 SSA output\nRAX"]
F2_V3["V3 local entry\nRCX"]
class F2_V3 entryPoint;
F2_V4["V4 constant\n0x0:8\n0x0"]
class F2_V4 constantValue;
F2_V5["V5 constant\n0x2f7104:8\n0x2f7104"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x2f7000:8\n0x2f7000"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0xc3:8\n0xc3"]
class F2_V7 constantValue;
F2_O1["O1 INT_EQUAL\nB1"]
F2_O2["O2 CBRANCH\nB1"]
F2_O3["O3 CALL\nB2"]
F2_O4["O4 RETURN\nB3"]
F2_O5["O5 COPY\nB4"]
F2_O6["O6 RETURN\nB4"]
F2_V3 -->|input 0| F2_O1
F2_V4 -->|input 1| F2_O1
F2_V5 -->|input 0| F2_O2
F2_O1 -->|writes u_20:1 / input 1| F2_O2
F2_V6 -->|input 0| F2_O3
F2_V4 -->|input 0| F2_O4
F2_V7 -->|input 0| F2_O5
F2_O5 -->|writes RAX| F2_V2
F2_V4 -->|input 0| F2_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f7100 + 0 | INT_EQUAL | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f7101 + 0 | CBRANCH | V5, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x2f7102 + 0 | CALL | V6 | — | (true && RCX != 0x0:8) | exact under CFG |
| O4 | B3 | ram:0x2f7103 + 0 | RETURN | V4 | — | (true && RCX != 0x0:8) | exact under CFG |
| O5 | B4 | ram:0x2f7104 + 0 | COPY | V7 | V2 | (true && RCX == 0x0:8) | exact under CFG |
| O6 | B4 | ram:0x2f7105 + 0 | RETURN | V4 | — | (true && RCX == 0x0:8) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_20:1 | O1 | — |  | yes |
| V2 | SSA output | RAX | O5 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x0:8 | — | 0x0 |  | yes |
| V5 | constant | 0x2f7104:8 | — | 0x2f7104 |  | yes |
| V6 | constant | 0x2f7000:8 | — | 0x2f7000 |  | yes |
| V7 | constant | 0xc3:8 | — | 0xc3 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_EQUAL input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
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
| revisioned_component_B@ram:3109120/g:4/call:3109122:0 | 0 | O3 | V6 | 0x2f7000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: revisioned_component_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **10**; nodes: **9**; edges: **11**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V2(["revisioned_component_A / V2 SSA output<br/>RAX<br/>def O5"])
F1_V7(["revisioned_component_A / V7 constant<br/>0xa1:8<br/>0xa1"])
class F1_V7 constantValue;
F1_O3["revisioned_component_A / O3 CALL<br/>ram:0x2f7002<br/>inputs 0x2f7100:8"]
F1_O5["revisioned_component_A / O5 COPY<br/>ram:0x2f7004<br/>writes RAX<br/>inputs 0xa1:8"]
F2_V2(["revisioned_component_B / V2 SSA output<br/>RAX<br/>def O5"])
F2_V7(["revisioned_component_B / V7 constant<br/>0xc3:8<br/>0xc3"])
class F2_V7 constantValue;
F2_O5["revisioned_component_B / O5 COPY<br/>ram:0x2f7104<br/>writes RAX<br/>inputs 0xc3:8"]
F0_V1(("revisioned_component_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_O1["revisioned_component_caller / O1 CALL<br/>ram:0x2f7200<br/>inputs 0x2f7000:8"]
F0_V1 -.->|call effect / return state / may / &#40;target&#40;revisioned_component_A@ram:3108864&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;revisioned_component_B@ram:3109120&#41;&#41; / call chain revisioned_component_caller@ram:3109376/g:3/call:3109376:0| F1_V2
F0_V1 -.->|call effect / return state / may / &#40;target&#40;revisioned_component_A@ram:3108864&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain revisioned_component_caller@ram:3109376/g:3/call:3109376:0| F1_V2
F1_O5 -->|value / def-use / must / &#40;target&#40;revisioned_component_A@ram:3108864&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;revisioned_component_B@ram:3109120&#41;&#41; / call chain revisioned_component_caller@ram:3109376/g:3/call:3109376:0| F1_V7
F1_O5 -->|value / def-use / must / &#40;target&#40;revisioned_component_A@ram:3108864&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain revisioned_component_caller@ram:3109376/g:3/call:3109376:0| F1_V7
F0_O1 -.->|call effect / return state / may / &#40;target&#40;revisioned_component_A@ram:3108864&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;revisioned_component_B@ram:3109120&#41;&#41;| F1_O3
F1_V2 -->|value / def-use / must / &#40;target&#40;revisioned_component_A@ram:3108864&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;revisioned_component_B@ram:3109120&#41;&#41; / call chain revisioned_component_caller@ram:3109376/g:3/call:3109376:0| F1_O5
F1_V2 -->|value / def-use / must / &#40;target&#40;revisioned_component_A@ram:3108864&#41; &amp;&amp; register:8:8 == 0x0:8&#41; / call chain revisioned_component_caller@ram:3109376/g:3/call:3109376:0| F1_O5
F1_O3 -.->|call effect / return state / may / &#40;target&#40;revisioned_component_A@ram:3108864&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;revisioned_component_B@ram:3109120&#41;&#41;| F2_V2
F2_O5 -->|value / def-use / must / &#40;target&#40;revisioned_component_A@ram:3108864&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;revisioned_component_B@ram:3109120&#41;&#41; / call chain revisioned_component_caller@ram:3109376/g:3/call:3109376:0 -&gt; revisioned_component_A@ram:3108864/g:1/call:3108866:0| F2_V7
F2_V2 -->|value / def-use / must / &#40;target&#40;revisioned_component_A@ram:3108864&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;revisioned_component_B@ram:3109120&#41;&#41; / call chain revisioned_component_caller@ram:3109376/g:3/call:3109376:0 -&gt; revisioned_component_A@ram:3108864/g:1/call:3108866:0| F2_O5
F0_V1 -.->|call effect / return state / may / &#40;target&#40;revisioned_component_A@ram:3108864&#41; &amp;&amp; register:8:8 != 0x0:8 &amp;&amp; target&#40;revisioned_component_B@ram:3109120&#41;&#41;| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("revisioned_component_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["revisioned_component_caller / V2 SSA output<br/>u_40:8<br/>def O2"])
F0_O2["revisioned_component_caller / O2 COPY<br/>ram:0x2f7201<br/>writes u_40:8<br/>inputs RAX"]
F0_V1 -->|value / def-use / must| F0_O2
F0_O2 -->|value / def-use / must| F0_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
