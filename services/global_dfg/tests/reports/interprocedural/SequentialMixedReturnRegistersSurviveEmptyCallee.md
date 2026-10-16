# Global DFG Integration Report: SequentialMixedReturnRegistersSurviveEmptyCallee

Three adjacent calls return two independent machine-state values before caller consumption: return_xmm_X defines XMM0_Da as the IEEE-754 bits for 2.0f, return_eax_Y defines EAX as 3, and empty_Z has only RETURN. The caller then converts EAX to float and adds it to XMM0_Da. Query-time call resolution proves Y preserves X's lane and Z preserves both values.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["return_xmm_X<br/>ram:0x12600"])
CALL_F1(["return_eax_Y<br/>ram:0x12700"])
CALL_F2(["empty_Z<br/>ram:0x12800"])
CALL_F3(["mixed_return_caller<br/>ram:0x12900"])
CALL_F3 -->|O1 at ram:0x12900 / direct| CALL_F0
CALL_F3 -->|O2 at ram:0x12901 / direct| CALL_F1
CALL_F3 -->|O3 at ram:0x12902 / direct| CALL_F2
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
| return_xmm_X | none | no | none |
| return_eax_Y | none | no | none |
| empty_Z | none | no | none |
| mixed_return_caller | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| return_xmm_X | ram:0x12600 | 1 | 2 | 3 | 0 | 0 | yes |
| return_eax_Y | ram:0x12700 | 1 | 2 | 3 | 0 | 0 | yes |
| empty_Z | ram:0x12800 | 1 | 1 | 1 | 0 | 0 | yes |
| mixed_return_caller | ram:0x12900 | 4 | 6 | 8 | 3 | 0 | yes |

## Query observations

- The caller performs CALL X, CALL Y, and CALL Z consecutively before the first register read.
- X returns the exact four-byte XMM0_Da COPY output containing 0x40000000, the binary32 encoding of 2.0f.
- Y returns the exact four-byte EAX COPY output containing integer 3 and does not write XMM0_Da.
- Z contains only RETURN. resolve_call_output for Z resolves EAX to Y's output and XMM0_Da through Y to X's output, with no unresolved remainder.
- The caller's INT2FLOAT consumes the post-Z EAX effect, and FLOAT_ADD consumes both the converted EAX and the post-Z XMM0_Da effect.
- The EAX traversal reaches Y and flows through conversion into FLOAT_ADD; the XMM0_Da traversal passes backward through the preserving callees to X and forward into the same FLOAT_ADD.
- Dashed interprocedural links retain the query's may proof state, while each queried return slice still has one complete resolved alternative.

## Function return_xmm_X

Entry: ram:0x12600; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
float return_xmm_X(void) {
    // The four-byte XMM0_Da lane carries the scalar float return value 2.0f.
    return 2.0f;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x12600 | 0 | COPY | XMM0_Da | 0x40000000:4 |
| ram:0x12601 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x12600 … ram:0x12601\nops=2"]
F0_ENTRY -->|entry e1| F0_B1
class F0_ENTRY entryPoint;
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
F0_V1["V1 SSA output\nXMM0_Da"]
F0_V2["V2 constant\n0x40000000:4\n0x40000000"]
class F0_V2 constantValue;
F0_V3["V3 constant\n0x0:8\n0x0"]
class F0_V3 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 RETURN\nB1"]
F0_V2 -->|input 0| F0_O1
F0_O1 -->|writes XMM0_Da| F0_V1
F0_V3 -->|input 0| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x12600 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x12601 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | XMM0_Da | O1 | — |  | yes |
| V2 | constant | 0x40000000:4 | — | 0x40000000 |  | yes |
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
| XMM0_Da (register offset 0x100, 4 bytes) | proven no | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function return_eax_Y

Entry: ram:0x12700; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
int32_t return_eax_Y(void) {
    // Return the integer value in the low 32-bit EAX slice.
    return 3U;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x12700 | 0 | COPY | EAX | 0x3:4 |
| ram:0x12701 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x12700 … ram:0x12701\nops=2"]
F1_ENTRY -->|entry e1| F1_B1
class F1_ENTRY entryPoint;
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
F1_V1["V1 SSA output\nEAX"]
F1_V2["V2 constant\n0x3:4\n0x3"]
class F1_V2 constantValue;
F1_V3["V3 constant\n0x0:8\n0x0"]
class F1_V3 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 RETURN\nB1"]
F1_V2 -->|input 0| F1_O1
F1_O1 -->|writes EAX| F1_V1
F1_V3 -->|input 0| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x12700 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x12701 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | EAX | O1 | — |  | yes |
| V2 | constant | 0x3:4 | — | 0x3 |  | yes |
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
| EAX (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function empty_Z

Entry: ram:0x12800; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void empty_Z(void) {
    // Z has no body effect beyond returning; it defines neither EAX nor XMM0_Da.
    return;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x12800 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x12800 … ram:0x12800\nops=1"]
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
F2_V1["V1 constant\n0x0:8\n0x0"]
class F2_V1 constantValue;
F2_O1["O1 RETURN\nB1"]
F2_V1 -->|input 0| F2_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x12800 + 0 | RETURN | V1 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x0:8 | — | 0x0 |  | yes |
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

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function mixed_return_caller

Entry: ram:0x12900; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
float return_xmm_X(void);
int32_t return_eax_Y(void);
void empty_Z(void);
extern int32_t EAX;
extern float XMM0_Da;

void mixed_return_caller(void) {
    // These calls are adjacent in Low P-code; no caller-side register copy bridges them.
    return_xmm_X();
    return_eax_Y();
    empty_Z();

    // Read the post-Z EAX and XMM0_Da states, convert the integer, and combine both values.
    volatile float total = XMM0_Da + (float)EAX;
    (void)total;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x12900 | 0 | CALL | — | 0x12600:8 |
| ram:0x12901 | 0 | CALL | — | 0x12700:8 |
| ram:0x12902 | 0 | CALL | — | 0x12800:8 |
| ram:0x12903 | 0 | INT2FLOAT | EAX converted to float | EAX |
| ram:0x12904 | 0 | FLOAT_ADD | sum | XMM0_Da, EAX converted to float |
| ram:0x12905 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x12900 … ram:0x12900\nops=1"]
F3_B2["B2\nram:0x12901 … ram:0x12901\nops=1"]
F3_B3["B3\nram:0x12902 … ram:0x12902\nops=1"]
F3_B4["B4\nram:0x12903 … ram:0x12905\nops=3"]
F3_ENTRY -->|entry e1| F3_B1
F3_B1 -->|e2 unconditional / in-slot 0| F3_B2
F3_B2 -->|e3 unconditional / in-slot 0| F3_B3
F3_B3 -->|e4 unconditional / in-slot 0| F3_B4
class F3_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
| e3 | B2 | 0 | B3 | 0 | unconditional | true | no |
| e4 | B3 | 0 | B4 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F3_V1["V1 call effect\nEAX"]
F3_V2["V2 call effect\nXMM0_Da"]
F3_V4["V4 SSA output\nsum"]
F3_V5["V5 constant\n0x12600:8\n0x12600"]
class F3_V5 constantValue;
F3_V6["V6 constant\n0x12700:8\n0x12700"]
class F3_V6 constantValue;
F3_V7["V7 constant\n0x12800:8\n0x12800"]
class F3_V7 constantValue;
F3_V8["V8 constant\n0x0:8\n0x0"]
class F3_V8 constantValue;
F3_O1["O1 CALL\nB1"]
F3_O2["O2 CALL\nB2"]
F3_O3["O3 CALL\nB3"]
F3_O4["O4 INT2FLOAT\nB4"]
F3_O5["O5 FLOAT_ADD\nB4"]
F3_O6["O6 RETURN\nB4"]
F3_V5 -->|input 0| F3_O1
F3_V6 -->|input 0| F3_O2
F3_V7 -->|input 0| F3_O3
F3_V1 -->|input 0| F3_O4
F3_V2 -->|input 0| F3_O5
F3_O4 -->|writes EAX converted to float / input 1| F3_O5
F3_O5 -->|writes sum| F3_V4
F3_V8 -->|input 0| F3_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x12900 + 0 | CALL | V5 | — | true | exact under CFG |
| O2 | B2 | ram:0x12901 + 0 | CALL | V6 | — | true | exact under CFG |
| O3 | B3 | ram:0x12902 + 0 | CALL | V7 | — | true | exact under CFG |
| O4 | B4 | ram:0x12903 + 0 | INT2FLOAT | V1 | V3 | true | exact under CFG |
| O5 | B4 | ram:0x12904 + 0 | FLOAT_ADD | V2, V3 | V4 | true | exact under CFG |
| O6 | B4 | ram:0x12905 + 0 | RETURN | V8 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | EAX | O3 | — |  | yes |
| V2 | call effect | XMM0_Da | O3 | — |  | yes |
| V3 | SSA output | EAX converted to float | O4 | — |  | yes |
| V4 | SSA output | sum | O5 | — |  | yes |
| V5 | constant | 0x12600:8 | — | 0x12600 |  | yes |
| V6 | constant | 0x12700:8 | — | 0x12700 |  | yes |
| V7 | constant | 0x12800:8 | — | 0x12800 |  | yes |
| V8 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| EAX (register offset 0x0, 4 bytes) | unknown | Exact range and 4 byte facts agree |
| XMM0_Da (register offset 0x100, 4 bytes) | unknown | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| mixed_return_caller@ram:76032/g:4/call:76032:0 | 0 | O1 | V5 | 0x12600 | virtual target/effect relation resolved at query time |
| mixed_return_caller@ram:76032/g:4/call:76033:0 | 0 | O2 | V6 | 0x12700 | virtual target/effect relation resolved at query time |
| mixed_return_caller@ram:76032/g:4/call:76034:0 | 0 | O3 | V7 | 0x12800 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: mixed_return_caller / V1 call effect / EAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V1(("mixed_return_caller / V1 call effect<br/>EAX<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F3_V1 traversalOrigin;
F3_O3["mixed_return_caller / O3 CALL<br/>ram:0x12902<br/>inputs 0x12800:8"]
F1_V1(["return_eax_Y / V1 SSA output<br/>EAX<br/>def O1"])
F1_V2(["return_eax_Y / V2 constant<br/>0x3:4<br/>0x3"])
class F1_V2 constantValue;
F1_O1["return_eax_Y / O1 COPY<br/>ram:0x12700<br/>writes EAX<br/>inputs 0x3:4"]
F3_V1 -.->|call effect / return state / may / target&#40;empty_Z@ram:75776&#41; / call chain mixed_return_caller@ram:76032/g:4/call:76034:0| F3_O3
F3_O3 -.->|call input / may / &#40;target&#40;empty_Z@ram:75776&#41; &amp;&amp; target&#40;return_eax_Y@ram:75520&#41;&#41;| F1_V1
F1_O1 -->|value / def-use / must / &#40;target&#40;empty_Z@ram:75776&#41; &amp;&amp; target&#40;return_eax_Y@ram:75520&#41;&#41;| F1_V2
F1_V1 -->|value / def-use / must / &#40;target&#40;empty_Z@ram:75776&#41; &amp;&amp; target&#40;return_eax_Y@ram:75520&#41;&#41;| F1_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V1(("mixed_return_caller / V1 call effect<br/>EAX<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F3_V1 traversalOrigin;
F3_V3(["mixed_return_caller / V3 SSA output<br/>EAX converted to float<br/>def O4"])
F3_V4(["mixed_return_caller / V4 SSA output<br/>sum<br/>def O5"])
F3_O4["mixed_return_caller / O4 INT2FLOAT<br/>ram:0x12903<br/>writes EAX converted to float<br/>inputs EAX"]
F3_O5["mixed_return_caller / O5 FLOAT_ADD<br/>ram:0x12904<br/>writes sum<br/>inputs XMM0_Da, EAX converted to float"]
F3_V1 -->|value / def-use / must| F3_O4
F3_V3 -->|value / def-use / must| F3_O5
F3_O4 -->|value / def-use / must| F3_V3
F3_O5 -->|value / def-use / must| F3_V4
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: mixed_return_caller / V2 call effect / XMM0_Da

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V2(("mixed_return_caller / V2 call effect<br/>XMM0_Da<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F3_V2 traversalOrigin;
F3_O3["mixed_return_caller / O3 CALL<br/>ram:0x12902<br/>inputs 0x12800:8"]
F0_V1(["return_xmm_X / V1 SSA output<br/>XMM0_Da<br/>def O1"])
F0_V2(["return_xmm_X / V2 constant<br/>0x40000000:4<br/>0x40000000"])
class F0_V2 constantValue;
F0_O1["return_xmm_X / O1 COPY<br/>ram:0x12600<br/>writes XMM0_Da<br/>inputs 0x40000000:4"]
F3_V2 -.->|call effect / return state / may / target&#40;empty_Z@ram:75776&#41; / call chain mixed_return_caller@ram:76032/g:4/call:76034:0| F3_O3
F3_O3 -.->|call input / may / &#40;target&#40;empty_Z@ram:75776&#41; &amp;&amp; target&#40;return_eax_Y@ram:75520&#41; &amp;&amp; target&#40;return_xmm_X@ram:75264&#41;&#41;| F0_V1
F0_O1 -->|value / def-use / must / &#40;target&#40;empty_Z@ram:75776&#41; &amp;&amp; target&#40;return_eax_Y@ram:75520&#41; &amp;&amp; target&#40;return_xmm_X@ram:75264&#41;&#41;| F0_V2
F0_V1 -->|value / def-use / must / &#40;target&#40;empty_Z@ram:75776&#41; &amp;&amp; target&#40;return_eax_Y@ram:75520&#41; &amp;&amp; target&#40;return_xmm_X@ram:75264&#41;&#41;| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V2(("mixed_return_caller / V2 call effect<br/>XMM0_Da<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F3_V2 traversalOrigin;
F3_V4(["mixed_return_caller / V4 SSA output<br/>sum<br/>def O5"])
F3_O5["mixed_return_caller / O5 FLOAT_ADD<br/>ram:0x12904<br/>writes sum<br/>inputs XMM0_Da, EAX converted to float"]
F3_V2 -->|value / def-use / must| F3_O5
F3_O5 -->|value / def-use / must| F3_V4
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

