# Global DFG Integration Report: UnsafeReturnRelayAliasesStayOnGeneralResolver

Three CALL/RETURN candidates contain respectively a partial-width COPY, an arithmetic result, and a local RAX write. The first two do not alter RAX but are outside the exact full-width-copy proof; the third changes the returned machine state. Every accelerated query is compared to the recursive reference.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["partial_copy_caller<br/>ram:0x2f2600"])
CALL_F1(["partial_copy_relay<br/>ram:0x2f2300"])
CALL_F2(["computed_copy_caller<br/>ram:0x2f2700"])
CALL_F3(["computed_copy_relay<br/>ram:0x2f2400"])
CALL_F4(["register_write_caller<br/>ram:0x2f2800"])
CALL_F5(["register_write_relay<br/>ram:0x2f2500"])
CALL_F6(["unsafe_relay_leaf<br/>ram:0x2f2200"])
CALL_F0 -->|O1 at ram:0x2f2600 / direct| CALL_F1
CALL_F1 -->|O1 at ram:0x2f2300 / direct| CALL_F6
CALL_F2 -->|O1 at ram:0x2f2700 / direct| CALL_F3
CALL_F3 -->|O1 at ram:0x2f2400 / direct| CALL_F6
CALL_F4 -->|O1 at ram:0x2f2800 / direct| CALL_F5
CALL_F5 -->|O1 at ram:0x2f2500 / direct| CALL_F6
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_F4 reportFunction;
class CALL_F5 reportFunction;
class CALL_F6 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| partial_copy_caller | none | no | none |
| partial_copy_relay | none | no | none |
| computed_copy_caller | none | no | none |
| computed_copy_relay | none | no | none |
| register_write_caller | none | no | none |
| register_write_relay | none | no | none |
| unsafe_relay_leaf | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| partial_copy_caller | ram:0x2f2600 | 2 | 3 | 4 | 1 | 0 | yes |
| partial_copy_relay | ram:0x2f2300 | 2 | 3 | 4 | 1 | 0 | yes |
| computed_copy_caller | ram:0x2f2700 | 2 | 3 | 4 | 1 | 0 | yes |
| computed_copy_relay | ram:0x2f2400 | 2 | 3 | 4 | 1 | 0 | yes |
| register_write_caller | ram:0x2f2800 | 2 | 3 | 4 | 1 | 0 | yes |
| register_write_relay | ram:0x2f2500 | 2 | 3 | 4 | 1 | 0 | yes |
| unsafe_relay_leaf | ram:0x2f2200 | 1 | 2 | 3 | 0 | 0 | yes |

## Query observations

- A partial-width unique COPY is not mistaken for a full-width transparent read.
- An INT_ADD by zero remains a computed operation and stays on the general resolver path.
- A local RAX write is preserved as the actual return value rather than the child's value.
- The first two cases resolve to the leaf's RAX producer; the write case resolves to the relay's 0x7719 producer.
- All three general results match the recursive-reference values, guards, certainty, and provenance.
- No rejected relay emits the iterative return-relay summary span.

## Function partial_copy_caller

Entry: ram:0x2f2600; local graph revision: 5; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void partial_copy_caller(void) {
    uint64_t observed = partial_copy_relay();
    (void)observed;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f2600 | 0 | CALL | — | 0x2f2300:8 |
| ram:0x2f2601 | 0 | COPY | u_2f2620:8 | RAX |
| ram:0x2f2602 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x2f2600 … ram:0x2f2600\nops=1"]
F0_B2["B2\nram:0x2f2601 … ram:0x2f2602\nops=2"]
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
F0_V2["V2 SSA output\nu_2f2620:8"]
F0_V3["V3 constant\n0x2f2300:8\n0x2f2300"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x0:8\n0x0"]
class F0_V4 constantValue;
F0_O1["O1 CALL\nB1"]
F0_O2["O2 COPY\nB2"]
F0_O3["O3 RETURN\nB2"]
F0_V3 -->|input 0| F0_O1
F0_V1 -->|input 0| F0_O2
F0_O2 -->|writes u_2f2620:8| F0_V2
F0_V4 -->|input 0| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f2600 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f2601 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x2f2602 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_2f2620:8 | O2 | — |  | yes |
| V3 | constant | 0x2f2300:8 | — | 0x2f2300 |  | yes |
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
| partial_copy_caller@ram:3089920/g:5/call:3089920:0 | 0 | O1 | V3 | 0x2f2300 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function partial_copy_relay

Entry: ram:0x2f2300; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t partial_copy_relay(void) {
    uint64_t value = unsafe_relay_leaf();
    // Low P-code captures only the low four bytes in unique space.
    return value;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f2300 | 0 | CALL | — | 0x2f2200:8 |
| ram:0x2f2301 | 0 | COPY | u_2f2320:4 | RAX |
| ram:0x2f2302 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x2f2300 … ram:0x2f2300\nops=1"]
F1_B2["B2\nram:0x2f2301 … ram:0x2f2302\nops=2"]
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
F1_V2["V2 SSA output\nu_2f2320:4"]
F1_V3["V3 constant\n0x2f2200:8\n0x2f2200"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x0:8\n0x0"]
class F1_V4 constantValue;
F1_O1["O1 CALL\nB1"]
F1_O2["O2 COPY\nB2"]
F1_O3["O3 RETURN\nB2"]
F1_V3 -->|input 0| F1_O1
F1_V1 -->|input 0| F1_O2
F1_O2 -->|writes u_2f2320:4| F1_V2
F1_V4 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f2300 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f2301 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x2f2302 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_2f2320:4 | O2 | — |  | yes |
| V3 | constant | 0x2f2200:8 | — | 0x2f2200 |  | yes |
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
| partial_copy_relay@ram:3089152/g:2/call:3089152:0 | 0 | O1 | V3 | 0x2f2200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function computed_copy_caller

Entry: ram:0x2f2700; local graph revision: 6; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void computed_copy_caller(void) {
    uint64_t observed = computed_copy_relay();
    (void)observed;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f2700 | 0 | CALL | — | 0x2f2400:8 |
| ram:0x2f2701 | 0 | COPY | u_2f2720:8 | RAX |
| ram:0x2f2702 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x2f2700 … ram:0x2f2700\nops=1"]
F2_B2["B2\nram:0x2f2701 … ram:0x2f2702\nops=2"]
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
F2_V1["V1 call effect\nRAX"]
F2_V2["V2 SSA output\nu_2f2720:8"]
F2_V3["V3 constant\n0x2f2400:8\n0x2f2400"]
class F2_V3 constantValue;
F2_V4["V4 constant\n0x0:8\n0x0"]
class F2_V4 constantValue;
F2_O1["O1 CALL\nB1"]
F2_O2["O2 COPY\nB2"]
F2_O3["O3 RETURN\nB2"]
F2_V3 -->|input 0| F2_O1
F2_V1 -->|input 0| F2_O2
F2_O2 -->|writes u_2f2720:8| F2_V2
F2_V4 -->|input 0| F2_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f2700 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f2701 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x2f2702 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_2f2720:8 | O2 | — |  | yes |
| V3 | constant | 0x2f2400:8 | — | 0x2f2400 |  | yes |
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
| computed_copy_caller@ram:3090176/g:6/call:3090176:0 | 0 | O1 | V3 | 0x2f2400 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function computed_copy_relay

Entry: ram:0x2f2400; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t computed_copy_relay(void) {
    uint64_t value = unsafe_relay_leaf();
    uint64_t discarded = value + 0;
    return value;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f2400 | 0 | CALL | — | 0x2f2200:8 |
| ram:0x2f2401 | 0 | INT_ADD | u_2f2420:8 | RAX, 0x0:8 |
| ram:0x2f2402 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x2f2400 … ram:0x2f2400\nops=1"]
F3_B2["B2\nram:0x2f2401 … ram:0x2f2402\nops=2"]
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
F3_V2["V2 SSA output\nu_2f2420:8"]
F3_V3["V3 constant\n0x2f2200:8\n0x2f2200"]
class F3_V3 constantValue;
F3_V4["V4 constant\n0x0:8\n0x0"]
class F3_V4 constantValue;
F3_O1["O1 CALL\nB1"]
F3_O2["O2 INT_ADD\nB2"]
F3_O3["O3 RETURN\nB2"]
F3_V3 -->|input 0| F3_O1
F3_V1 -->|input 0| F3_O2
F3_V4 -->|input 1| F3_O2
F3_O2 -->|writes u_2f2420:8| F3_V2
F3_V4 -->|input 0| F3_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f2400 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f2401 + 0 | INT_ADD | V1, V4 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x2f2402 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_2f2420:8 | O2 | — |  | yes |
| V3 | constant | 0x2f2200:8 | — | 0x2f2200 |  | yes |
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
| computed_copy_relay@ram:3089408/g:3/call:3089408:0 | 0 | O1 | V3 | 0x2f2200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function register_write_caller

Entry: ram:0x2f2800; local graph revision: 7; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void register_write_caller(void) {
    uint64_t observed = register_write_relay();
    (void)observed;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f2800 | 0 | CALL | — | 0x2f2500:8 |
| ram:0x2f2801 | 0 | COPY | u_2f2820:8 | RAX |
| ram:0x2f2802 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F4_ENTRY([function entry])
F4_B1["B1\nram:0x2f2800 … ram:0x2f2800\nops=1"]
F4_B2["B2\nram:0x2f2801 … ram:0x2f2802\nops=2"]
F4_ENTRY -->|entry e1| F4_B1
F4_B1 -->|e2 unconditional / in-slot 0| F4_B2
class F4_ENTRY entryPoint;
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
F4_V1["V1 call effect\nRAX"]
F4_V2["V2 SSA output\nu_2f2820:8"]
F4_V3["V3 constant\n0x2f2500:8\n0x2f2500"]
class F4_V3 constantValue;
F4_V4["V4 constant\n0x0:8\n0x0"]
class F4_V4 constantValue;
F4_O1["O1 CALL\nB1"]
F4_O2["O2 COPY\nB2"]
F4_O3["O3 RETURN\nB2"]
F4_V3 -->|input 0| F4_O1
F4_V1 -->|input 0| F4_O2
F4_O2 -->|writes u_2f2820:8| F4_V2
F4_V4 -->|input 0| F4_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f2800 + 0 | CALL | V3 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f2801 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B2 | ram:0x2f2802 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O1 | — |  | yes |
| V2 | SSA output | u_2f2820:8 | O2 | — |  | yes |
| V3 | constant | 0x2f2500:8 | — | 0x2f2500 |  | yes |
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
| register_write_caller@ram:3090432/g:7/call:3090432:0 | 0 | O1 | V3 | 0x2f2500 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function register_write_relay

Entry: ram:0x2f2500; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t register_write_relay(void) {
    (void)unsafe_relay_leaf();
    // Low P-code replaces RAX after the child returns.
    return 0x7719;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f2500 | 0 | CALL | — | 0x2f2200:8 |
| ram:0x2f2501 | 0 | COPY | RAX | 0x7719:8 |
| ram:0x2f2502 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F5_ENTRY([function entry])
F5_B1["B1\nram:0x2f2500 … ram:0x2f2500\nops=1"]
F5_B2["B2\nram:0x2f2501 … ram:0x2f2502\nops=2"]
F5_ENTRY -->|entry e1| F5_B1
F5_B1 -->|e2 unconditional / in-slot 0| F5_B2
class F5_ENTRY entryPoint;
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
F5_V1["V1 SSA output\nRAX"]
F5_V2["V2 constant\n0x2f2200:8\n0x2f2200"]
class F5_V2 constantValue;
F5_V3["V3 constant\n0x7719:8\n0x7719"]
class F5_V3 constantValue;
F5_V4["V4 constant\n0x0:8\n0x0"]
class F5_V4 constantValue;
F5_O1["O1 CALL\nB1"]
F5_O2["O2 COPY\nB2"]
F5_O3["O3 RETURN\nB2"]
F5_V2 -->|input 0| F5_O1
F5_V3 -->|input 0| F5_O2
F5_O2 -->|writes RAX| F5_V1
F5_V4 -->|input 0| F5_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f2500 + 0 | CALL | V2 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f2501 + 0 | COPY | V3 | V1 | true | exact under CFG |
| O3 | B2 | ram:0x2f2502 + 0 | RETURN | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O2 | — |  | yes |
| V2 | constant | 0x2f2200:8 | — | 0x2f2200 |  | yes |
| V3 | constant | 0x7719:8 | — | 0x7719 |  | yes |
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
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| register_write_relay@ram:3089664/g:4/call:3089664:0 | 0 | O1 | V2 | 0x2f2200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function unsafe_relay_leaf

Entry: ram:0x2f2200; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t unsafe_relay_leaf(void) { return 0x6b2d; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f2200 | 0 | COPY | RAX | 0x6b2d:8 |
| ram:0x2f2201 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F6_ENTRY([function entry])
F6_B1["B1\nram:0x2f2200 … ram:0x2f2201\nops=2"]
F6_ENTRY -->|entry e1| F6_B1
class F6_ENTRY entryPoint;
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
F6_V1["V1 SSA output\nRAX"]
F6_V2["V2 constant\n0x6b2d:8\n0x6b2d"]
class F6_V2 constantValue;
F6_V3["V3 constant\n0x0:8\n0x0"]
class F6_V3 constantValue;
F6_O1["O1 COPY\nB1"]
F6_O2["O2 RETURN\nB1"]
F6_V2 -->|input 0| F6_O1
F6_O1 -->|writes RAX| F6_V1
F6_V3 -->|input 0| F6_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f2200 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f2201 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | constant | 0x6b2d:8 | — | 0x6b2d |  | yes |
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

### Traversal 1: partial_copy_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **6**; edges: **5**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("partial_copy_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_O1["partial_copy_caller / O1 CALL<br/>ram:0x2f2600<br/>inputs 0x2f2300:8"]
F1_O1["partial_copy_relay / O1 CALL<br/>ram:0x2f2300<br/>inputs 0x2f2200:8"]
F6_V1(["unsafe_relay_leaf / V1 SSA output<br/>RAX<br/>def O1"])
F6_V2(["unsafe_relay_leaf / V2 constant<br/>0x6b2d:8<br/>0x6b2d"])
class F6_V2 constantValue;
F6_O1["unsafe_relay_leaf / O1 COPY<br/>ram:0x2f2200<br/>writes RAX<br/>inputs 0x6b2d:8"]
F0_V1 -.->|call effect / return state / may / &#40;target&#40;partial_copy_relay@ram:3089152&#41; &amp;&amp; target&#40;unsafe_relay_leaf@ram:3088896&#41;&#41;| F0_O1
F0_O1 -.->|call effect / return state / may / &#40;target&#40;partial_copy_relay@ram:3089152&#41; &amp;&amp; target&#40;unsafe_relay_leaf@ram:3088896&#41;&#41;| F1_O1
F1_O1 -.->|call effect / return state / may / &#40;target&#40;partial_copy_relay@ram:3089152&#41; &amp;&amp; target&#40;unsafe_relay_leaf@ram:3088896&#41;&#41;| F6_V1
F6_O1 -->|value / def-use / must / &#40;target&#40;partial_copy_relay@ram:3089152&#41; &amp;&amp; target&#40;unsafe_relay_leaf@ram:3088896&#41;&#41; / call chain partial_copy_caller@ram:3089920/g:5/call:3089920:0 -&gt; partial_copy_relay@ram:3089152/g:2/call:3089152:0| F6_V2
F6_V1 -->|value / def-use / must / &#40;target&#40;partial_copy_relay@ram:3089152&#41; &amp;&amp; target&#40;unsafe_relay_leaf@ram:3088896&#41;&#41; / call chain partial_copy_caller@ram:3089920/g:5/call:3089920:0 -&gt; partial_copy_relay@ram:3089152/g:2/call:3089152:0| F6_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("partial_copy_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["partial_copy_caller / V2 SSA output<br/>u_2f2620:8<br/>def O2"])
F0_O2["partial_copy_caller / O2 COPY<br/>ram:0x2f2601<br/>writes u_2f2620:8<br/>inputs RAX"]
F0_V1 -->|value / def-use / must| F0_O2
F0_O2 -->|value / def-use / must| F0_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: computed_copy_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **6**; edges: **5**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(("computed_copy_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F2_V1 traversalOrigin;
F2_O1["computed_copy_caller / O1 CALL<br/>ram:0x2f2700<br/>inputs 0x2f2400:8"]
F3_O1["computed_copy_relay / O1 CALL<br/>ram:0x2f2400<br/>inputs 0x2f2200:8"]
F6_V1(["unsafe_relay_leaf / V1 SSA output<br/>RAX<br/>def O1"])
F6_V2(["unsafe_relay_leaf / V2 constant<br/>0x6b2d:8<br/>0x6b2d"])
class F6_V2 constantValue;
F6_O1["unsafe_relay_leaf / O1 COPY<br/>ram:0x2f2200<br/>writes RAX<br/>inputs 0x6b2d:8"]
F2_V1 -.->|call effect / return state / may / &#40;target&#40;computed_copy_relay@ram:3089408&#41; &amp;&amp; target&#40;unsafe_relay_leaf@ram:3088896&#41;&#41;| F2_O1
F2_O1 -.->|call effect / return state / may / &#40;target&#40;computed_copy_relay@ram:3089408&#41; &amp;&amp; target&#40;unsafe_relay_leaf@ram:3088896&#41;&#41;| F3_O1
F3_O1 -.->|call effect / return state / may / &#40;target&#40;computed_copy_relay@ram:3089408&#41; &amp;&amp; target&#40;unsafe_relay_leaf@ram:3088896&#41;&#41;| F6_V1
F6_O1 -->|value / def-use / must / &#40;target&#40;computed_copy_relay@ram:3089408&#41; &amp;&amp; target&#40;unsafe_relay_leaf@ram:3088896&#41;&#41; / call chain computed_copy_caller@ram:3090176/g:6/call:3090176:0 -&gt; computed_copy_relay@ram:3089408/g:3/call:3089408:0| F6_V2
F6_V1 -->|value / def-use / must / &#40;target&#40;computed_copy_relay@ram:3089408&#41; &amp;&amp; target&#40;unsafe_relay_leaf@ram:3088896&#41;&#41; / call chain computed_copy_caller@ram:3090176/g:6/call:3090176:0 -&gt; computed_copy_relay@ram:3089408/g:3/call:3089408:0| F6_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(("computed_copy_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F2_V1 traversalOrigin;
F2_V2(["computed_copy_caller / V2 SSA output<br/>u_2f2720:8<br/>def O2"])
F2_O2["computed_copy_caller / O2 COPY<br/>ram:0x2f2701<br/>writes u_2f2720:8<br/>inputs RAX"]
F2_V1 -->|value / def-use / must| F2_O2
F2_O2 -->|value / def-use / must| F2_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 3: register_write_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F4_V1(("register_write_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F4_V1 traversalOrigin;
F5_V1(["register_write_relay / V1 SSA output<br/>RAX<br/>def O2"])
F5_V3(["register_write_relay / V3 constant<br/>0x7719:8<br/>0x7719"])
class F5_V3 constantValue;
F5_O2["register_write_relay / O2 COPY<br/>ram:0x2f2501<br/>writes RAX<br/>inputs 0x7719:8"]
F4_V1 -.->|call effect / return state / may / target&#40;register_write_relay@ram:3089664&#41; / call chain register_write_caller@ram:3090432/g:7/call:3090432:0| F5_V1
F5_O2 -->|value / def-use / must / target&#40;register_write_relay@ram:3089664&#41; / call chain register_write_caller@ram:3090432/g:7/call:3090432:0| F5_V3
F5_V1 -->|value / def-use / must / target&#40;register_write_relay@ram:3089664&#41; / call chain register_write_caller@ram:3090432/g:7/call:3090432:0| F5_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F4_V1(("register_write_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F4_V1 traversalOrigin;
F4_V2(["register_write_caller / V2 SSA output<br/>u_2f2820:8<br/>def O2"])
F4_O2["register_write_caller / O2 COPY<br/>ram:0x2f2801<br/>writes u_2f2820:8<br/>inputs RAX"]
F4_V1 -->|value / def-use / must| F4_O2
F4_O2 -->|value / def-use / must| F4_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
