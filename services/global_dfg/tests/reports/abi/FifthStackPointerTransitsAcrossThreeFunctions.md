# Global DFG Integration Report: FifthStackPointerTransitsAcrossThreeFunctions

A fifth pointer argument is stored in A's outgoing stack area, loaded and re-stored by B, then loaded by C before C reads a field at offset 0x30. Each edge uses explicit return-address and stack-pointer facts.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["stack_transit_A<br/>ram:0x18000"])
CALL_F1(["stack_transit_B<br/>ram:0x18100"])
CALL_F2(["stack_transit_C<br/>ram:0x18200"])
CALL_F0 -->|O3 at ram:0x18002 / direct| CALL_F1
CALL_F1 -->|O5 at ram:0x18104 / direct| CALL_F2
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
| stack_transit_A | stack_transit_win64_a | yes | none |
| stack_transit_B | stack_transit_win64_b | yes | none |
| stack_transit_C | stack_transit_win64_c | yes | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| stack_transit_A | ram:0x18000 | 2 | 4 | 7 | 1 | 1 | yes |
| stack_transit_B | ram:0x18100 | 2 | 6 | 9 | 1 | 2 | yes |
| stack_transit_C | ram:0x18200 | 1 | 6 | 11 | 0 | 2 | yes |

## Query observations

- A's caller STORE resolves as stack slot RSP+0x20 and reaches B's entry slot RSP+0x28.
- B's entry LOAD is explicitly stored at B's outgoing RSP+0x20 and resolves to C's incoming RSP+0x28.
- C reads a four-byte field at offset 0x30 through the pointer received as its fifth stack argument.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| stack_transit_A -> stack_transit_B | stack_transit_B | `stack:0x28:8` | M1 / stack_transit_B O2 LOAD | constant `0x6000` | stack_transit_A O2 STORE at [RSP + 0x20] | complete |
| stack_transit_B -> stack_transit_C | stack_transit_C | `stack:0x28:8` | M1 / stack_transit_C O2 LOAD | stack_transit_B SSA output V2 (`u_110:8`): local SSA value | stack_transit_B O4 STORE at [RSP + 0x20] | complete |

## Function stack_transit_A

Entry: ram:0x18000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void stack_transit_A(uint64_t a, uint64_t b, uint64_t c, uint64_t d, Payload *p) {
    stack_transit_B(a, b, c, d, p);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x18000 | 0 | INT_ADD | u_100:8 | RSP, 0x20:8 |
| ram:0x18001 | 0 | STORE | — | 0x1:8, u_100:8, 0x6000:8 |
| ram:0x18002 | 0 | CALL | — | 0x18100:8 |
| ram:0x18003 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x18000 … ram:0x18002\nops=3"]
F0_B2["B2\nram:0x18003 … ram:0x18003\nops=1"]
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
F0_V2["V2 local entry\nRSP"]
class F0_V2 entryPoint;
F0_V3["V3 constant\n0x20:8\n0x20"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x1:8\n0x1"]
class F0_V4 constantValue;
F0_V5["V5 constant\n0x6000:8\n0x6000"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x18100:8\n0x18100"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x0:8\n0x0"]
class F0_V7 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 STORE\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 CALL\nB1"]
F0_O4["O4 RETURN\nB2"]
F0_V2 -->|input 0| F0_O1
F0_V3 -->|input 1| F0_O1
F0_V4 -->|input 0| F0_O2
F0_O1 -->|writes u_100:8 / input 1| F0_O2
F0_V5 -->|input 2| F0_O2
F0_V6 -->|input 0| F0_O3
F0_V7 -->|input 0| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x18000 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x18001 + 0 | STORE | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0x18002 + 0 | CALL | V6 | — | true | exact under CFG |
| O4 | B2 | ram:0x18003 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_100:8 | O1 | — |  | yes |
| V2 | local entry | RSP | — | — |  | yes |
| V3 | constant | 0x20:8 | — | 0x20 |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0x6000:8 | — | 0x6000 |  | yes |
| V6 | constant | 0x18100:8 | — | 0x18100 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x18, 8 bytes) | O1 INT_ADD input[0] | V2 | RSP (register offset 0x18, 8 bytes) |
| RSP (register offset 0x18, 8 bytes) | O2 STORE input[1] | V1 | u_100:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RSP (register offset 0x18, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| stack_transit_A@ram:98304/g:3/call:98306:0 | 0 | O3 | V6 | 0x18100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V5 | 8 | none observed | no |

## Function stack_transit_B

Entry: ram:0x18100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void stack_transit_B(uint64_t a, uint64_t b, uint64_t c, uint64_t d, Payload *p) {
    stack_transit_C(a, b, c, d, p);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x18100 | 0 | INT_ADD | u_108:8 | RSP, 0x28:8 |
| ram:0x18101 | 0 | LOAD | u_110:8 | 0x1:8, u_108:8 |
| ram:0x18102 | 0 | INT_ADD | u_118:8 | RSP, 0x20:8 |
| ram:0x18103 | 0 | STORE | — | 0x1:8, u_118:8, u_110:8 |
| ram:0x18104 | 0 | CALL | — | 0x18200:8 |
| ram:0x18105 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x18100 … ram:0x18104\nops=5"]
F1_B2["B2\nram:0x18105 … ram:0x18105\nops=1"]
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
F1_V4["V4 local entry\nRSP"]
class F1_V4 entryPoint;
F1_V5["V5 constant\n0x28:8\n0x28"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x1:8\n0x1"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x20:8\n0x20"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x18200:8\n0x18200"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x0:8\n0x0"]
class F1_V9 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 INT_ADD\nB1"]
F1_O4["O4 STORE\nB1"]
class F1_O4 loadStoreOperation;
F1_O5["O5 CALL\nB1"]
F1_O6["O6 RETURN\nB2"]
F1_V4 -->|input 0| F1_O1
F1_V5 -->|input 1| F1_O1
F1_V6 -->|input 0| F1_O2
F1_O1 -->|writes u_108:8 / input 1| F1_O2
F1_V4 -->|input 0| F1_O3
F1_V7 -->|input 1| F1_O3
F1_V6 -->|input 0| F1_O4
F1_O3 -->|writes u_118:8 / input 1| F1_O4
F1_O2 -->|writes u_110:8 / input 2| F1_O4
F1_V8 -->|input 0| F1_O5
F1_V9 -->|input 0| F1_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x18100 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x18101 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x18102 + 0 | INT_ADD | V4, V7 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x18103 + 0 | STORE | V6, V3, V2 | — | true | exact under CFG |
| O5 | B1 | ram:0x18104 + 0 | CALL | V8 | — | true | exact under CFG |
| O6 | B2 | ram:0x18105 + 0 | RETURN | V9 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_108:8 | O1 | — |  | yes |
| V2 | SSA output | u_110:8 | O2 | — |  | yes |
| V3 | SSA output | u_118:8 | O3 | — |  | yes |
| V4 | local entry | RSP | — | — |  | yes |
| V5 | constant | 0x28:8 | — | 0x28 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x20:8 | — | 0x20 |  | yes |
| V8 | constant | 0x18200:8 | — | 0x18200 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x18, 8 bytes) | O1 INT_ADD input[0] | V4 | RSP (register offset 0x18, 8 bytes) |
| RSP (register offset 0x18, 8 bytes) | O2 LOAD input[1] | V1 | u_108:8 |
| RSP (register offset 0x18, 8 bytes) | O3 INT_ADD input[0] | V4 | RSP (register offset 0x18, 8 bytes) |
| RSP (register offset 0x18, 8 bytes) | O4 STORE input[1] | V3 | u_118:8 |
| RSP (register offset 0x18, 8 bytes) | O4 STORE input[2] | V2 | u_110:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RSP (register offset 0x18, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| stack_transit_B@ram:98560/g:2/call:98564:0 | 0 | O5 | V8 | 0x18200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |
| M2 | O4 | STORE | V3 | V2 | 8 | M1 | no |

## Function stack_transit_C

Entry: ram:0x18200; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t stack_transit_C(uint64_t a, uint64_t b, uint64_t c, uint64_t d, Payload *p) {
    return p->field_0x30;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x18200 | 0 | INT_ADD | u_120:8 | RSP, 0x28:8 |
| ram:0x18201 | 0 | LOAD | u_128:8 | 0x1:8, u_120:8 |
| ram:0x18202 | 0 | INT_ADD | u_130:8 | u_128:8, 0x30:8 |
| ram:0x18203 | 0 | LOAD | u_138:4 | 0x1:4, u_130:8 |
| ram:0x18204 | 0 | COPY | EAX | u_138:4 |
| ram:0x18205 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x18200 … ram:0x18205\nops=6"]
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
F2_V5["V5 SSA output\nEAX"]
F2_V6["V6 local entry\nRSP"]
class F2_V6 entryPoint;
F2_V7["V7 constant\n0x28:8\n0x28"]
class F2_V7 constantValue;
F2_V8["V8 constant\n0x1:8\n0x1"]
class F2_V8 constantValue;
F2_V9["V9 constant\n0x30:8\n0x30"]
class F2_V9 constantValue;
F2_V10["V10 constant\n0x1:4\n0x1"]
class F2_V10 constantValue;
F2_V11["V11 constant\n0x0:8\n0x0"]
class F2_V11 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 INT_ADD\nB1"]
F2_O4["O4 LOAD\nB1"]
class F2_O4 loadStoreOperation;
F2_O5["O5 COPY\nB1"]
F2_O6["O6 RETURN\nB1"]
F2_V6 -->|input 0| F2_O1
F2_V7 -->|input 1| F2_O1
F2_V8 -->|input 0| F2_O2
F2_O1 -->|writes u_120:8 / input 1| F2_O2
F2_O2 -->|writes u_128:8 / input 0| F2_O3
F2_V9 -->|input 1| F2_O3
F2_V10 -->|input 0| F2_O4
F2_O3 -->|writes u_130:8 / input 1| F2_O4
F2_O4 -->|writes u_138:4 / input 0| F2_O5
F2_O5 -->|writes EAX| F2_V5
F2_V11 -->|input 0| F2_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x18200 + 0 | INT_ADD | V6, V7 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x18201 + 0 | LOAD | V8, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x18202 + 0 | INT_ADD | V2, V9 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x18203 + 0 | LOAD | V10, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x18204 + 0 | COPY | V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x18205 + 0 | RETURN | V11 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_120:8 | O1 | — |  | yes |
| V2 | SSA output | u_128:8 | O2 | — |  | yes |
| V3 | SSA output | u_130:8 | O3 | — |  | yes |
| V4 | SSA output | u_138:4 | O4 | — |  | yes |
| V5 | SSA output | EAX | O5 | — |  | yes |
| V6 | local entry | RSP | — | — |  | yes |
| V7 | constant | 0x28:8 | — | 0x28 |  | yes |
| V8 | constant | 0x1:8 | — | 0x1 |  | yes |
| V9 | constant | 0x30:8 | — | 0x30 |  | yes |
| V10 | constant | 0x1:4 | — | 0x1 |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x18, 8 bytes) | O1 INT_ADD input[0] | V6 | RSP (register offset 0x18, 8 bytes) |
| RSP (register offset 0x18, 8 bytes) | O2 LOAD input[1] | V1 | u_120:8 |
| RSP (register offset 0x18, 8 bytes) | O3 INT_ADD input[0] | V2 | u_128:8 |
| RSP (register offset 0x18, 8 bytes) | O4 LOAD input[1] | V3 | u_130:8 |
| RSP (register offset 0x18, 8 bytes) | O5 COPY input[0] | V4 | u_138:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| EAX (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RSP (register offset 0x18, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |
| M2 | O4 | LOAD | V3 | V4 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: stack_transit_C / V2 SSA output / u_128:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **28**; nodes: **27**; edges: **30**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["stack_transit_A / V1 SSA output<br/>u_100:8<br/>def O1"])
F0_V2(["stack_transit_A / V2 local entry<br/>RSP"])
class F0_V2 entryPoint;
F0_V3(["stack_transit_A / V3 constant<br/>0x20:8<br/>0x20"])
class F0_V3 constantValue;
F0_V4(["stack_transit_A / V4 constant<br/>0x1:8<br/>0x1"])
class F0_V4 constantValue;
F0_V5(["stack_transit_A / V5 constant<br/>0x6000:8<br/>0x6000"])
class F0_V5 constantValue;
F0_O1["stack_transit_A / O1 INT_ADD<br/>ram:0x18000<br/>writes u_100:8<br/>inputs RSP, 0x20:8"]
F0_O2["stack_transit_A / O2 STORE<br/>ram:0x18001<br/>inputs 0x1:8, u_100:8, 0x6000:8"]
class F0_O2 loadStoreOperation;
F0_O3["stack_transit_A / O3 CALL<br/>ram:0x18002<br/>inputs 0x18100:8"]
F1_V1(["stack_transit_B / V1 SSA output<br/>u_108:8<br/>def O1"])
F1_V2(["stack_transit_B / V2 SSA output<br/>u_110:8<br/>def O2"])
F1_V3(["stack_transit_B / V3 SSA output<br/>u_118:8<br/>def O3"])
F1_V4(["stack_transit_B / V4 local entry<br/>RSP"])
class F1_V4 entryPoint;
F1_V5(["stack_transit_B / V5 constant<br/>0x28:8<br/>0x28"])
class F1_V5 constantValue;
F1_V6(["stack_transit_B / V6 constant<br/>0x1:8<br/>0x1"])
class F1_V6 constantValue;
F1_V7(["stack_transit_B / V7 constant<br/>0x20:8<br/>0x20"])
class F1_V7 constantValue;
F1_O1["stack_transit_B / O1 INT_ADD<br/>ram:0x18100<br/>writes u_108:8<br/>inputs RSP, 0x28:8"]
F1_O2["stack_transit_B / O2 LOAD<br/>ram:0x18101<br/>writes u_110:8<br/>inputs 0x1:8, u_108:8"]
class F1_O2 loadStoreOperation;
F1_O3["stack_transit_B / O3 INT_ADD<br/>ram:0x18102<br/>writes u_118:8<br/>inputs RSP, 0x20:8"]
F1_O4["stack_transit_B / O4 STORE<br/>ram:0x18103<br/>inputs 0x1:8, u_118:8, u_110:8"]
class F1_O4 loadStoreOperation;
F1_O5["stack_transit_B / O5 CALL<br/>ram:0x18104<br/>inputs 0x18200:8"]
F2_V1(["stack_transit_C / V1 SSA output<br/>u_120:8<br/>def O1"])
F2_V2(("stack_transit_C / V2 SSA output<br/>u_128:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F2_V2 traversalOrigin;
F2_V6(["stack_transit_C / V6 local entry<br/>RSP"])
class F2_V6 entryPoint;
F2_V7(["stack_transit_C / V7 constant<br/>0x28:8<br/>0x28"])
class F2_V7 constantValue;
F2_V8(["stack_transit_C / V8 constant<br/>0x1:8<br/>0x1"])
class F2_V8 constantValue;
F2_O1["stack_transit_C / O1 INT_ADD<br/>ram:0x18200<br/>writes u_120:8<br/>inputs RSP, 0x28:8"]
F2_O2["stack_transit_C / O2 LOAD<br/>ram:0x18201<br/>writes u_128:8<br/>inputs 0x1:8, u_120:8"]
class F2_O2 loadStoreOperation;
F0_O2 -->|address / must| F0_V1
F0_O1 -->|value / def-use / must| F0_V2
F1_V4 -.->|call input / may| F0_V2
F0_O1 -->|value / def-use / must| F0_V3
F0_O2 -->|value / def-use / must| F0_V4
F0_O2 -->|value / def-use / must| F0_V5
F0_V1 -->|value / def-use / must| F0_O1
F0_O3 -.->|call input / may / call chain stack_transit_A@ram:98304/g:3/call:98306:0| F0_O2
F1_O2 -.->|call input / may / call chain stack_transit_A@ram:98304/g:3/call:98306:0| F0_O3
F1_O2 -->|address / must| F1_V1
F1_O4 -->|value / def-use / must| F1_V2
F1_O4 -->|address / must| F1_V3
F1_O1 -->|value / def-use / must| F1_V4
F1_O3 -->|value / def-use / must| F1_V4
F2_V6 -.->|call input / may| F1_V4
F1_O1 -->|value / def-use / must| F1_V5
F1_O2 -->|value / def-use / must| F1_V6
F1_O4 -->|value / def-use / must| F1_V6
F1_O3 -->|value / def-use / must| F1_V7
F1_V1 -->|value / def-use / must| F1_O1
F1_V2 -->|value / def-use / must| F1_O2
F1_V3 -->|value / def-use / must| F1_O3
F1_O5 -.->|call input / may / call chain stack_transit_B@ram:98560/g:2/call:98564:0| F1_O4
F2_O2 -.->|call input / may / call chain stack_transit_B@ram:98560/g:2/call:98564:0| F1_O5
F2_O2 -->|address / must| F2_V1
F2_O1 -->|value / def-use / must| F2_V6
F2_O1 -->|value / def-use / must| F2_V7
F2_O2 -->|value / def-use / must| F2_V8
F2_V1 -->|value / def-use / must| F2_O1
F2_V2 -->|value / def-use / must| F2_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: stack_transit_B / V7 constant<br/>0x20:8<br/>0x20<br/>guard: unknown<br/>certainty: unknown"}}
F1_V7 -.->|incomplete frontier| F2_V2_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **21**; nodes: **7**; edges: **6**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V2(("stack_transit_C / V2 SSA output<br/>u_128:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F2_V2 traversalOrigin;
F2_V3(["stack_transit_C / V3 SSA output<br/>u_130:8<br/>def O3"])
F2_V4(["stack_transit_C / V4 SSA output<br/>u_138:4<br/>def O4"])
F2_V5(["stack_transit_C / V5 SSA output<br/>EAX<br/>def O5"])
F2_O3["stack_transit_C / O3 INT_ADD<br/>ram:0x18202<br/>writes u_130:8<br/>inputs u_128:8, 0x30:8"]
F2_O4["stack_transit_C / O4 LOAD<br/>ram:0x18203<br/>writes u_138:4<br/>inputs 0x1:4, u_130:8"]
class F2_O4 loadStoreOperation;
F2_O5["stack_transit_C / O5 COPY<br/>ram:0x18204<br/>writes EAX<br/>inputs u_138:4"]
F2_V2 -->|value / def-use / must| F2_O3
F2_V3 -->|address / must| F2_O4
F2_V4 -->|value / def-use / must| F2_O5
F2_O3 -->|value / def-use / must| F2_V3
F2_O4 -->|value / def-use / must| F2_V4
F2_O5 -->|value / def-use / must| F2_V5
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

