# Global DFG Integration Report: ReturnRelayHonorsBudgetsAndDoesNotCachePartialResults

One exact three-relay route is queried with a call-depth limit and a visited-state limit that stop before the leaf. Both results expose their matching budget frontiers. A later default-policy query on the same caller reaches the exact leaf return, demonstrating that partial bounded results are query-local.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["budget_return_caller<br/>ram:0x2f2000"])
CALL_F1(["budget_return_relay_0<br/>ram:0x2f1b00"])
CALL_F2(["budget_return_relay_1<br/>ram:0x2f1c00"])
CALL_F3(["budget_return_relay_2<br/>ram:0x2f1d00"])
CALL_F4(["budget_return_leaf<br/>ram:0x2f1e00"])
CALL_F0 -->|O1 at ram:0x2f2000 / direct| CALL_F1
CALL_F1 -->|O1 at ram:0x2f1b00 / direct| CALL_F2
CALL_F2 -->|O1 at ram:0x2f1c00 / direct| CALL_F3
CALL_F3 -->|O1 at ram:0x2f1d00 / direct| CALL_F4
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_F4 reportFunction;
```

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| budget_return_caller | none | no | none |
| budget_return_relay_0 | none | no | none |
| budget_return_relay_1 | none | no | none |
| budget_return_relay_2 | none | no | none |
| budget_return_leaf | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| budget_return_caller | ram:0x2f2000 | 2 | 3 | 4 | 1 | 0 | yes |
| budget_return_relay_0 | ram:0x2f1b00 | 2 | 2 | 2 | 1 | 0 | yes |
| budget_return_relay_1 | ram:0x2f1c00 | 2 | 2 | 2 | 1 | 0 | yes |
| budget_return_relay_2 | ram:0x2f1d00 | 2 | 2 | 2 | 1 | 0 | yes |
| budget_return_leaf | ram:0x2f1e00 | 1 | 2 | 3 | 0 | 0 | yes |

## Query observations

- The depth-limited query returns a call_depth_budget frontier without exceeding its configured call depth.
- The state-limited query returns a visited_state_budget frontier without exceeding its state allowance.
- Both partial outcomes are recorded on the iterative relay summary span with the matching reason.
- A subsequent complete query on the same root reaches the exact leaf RAX output.
- Backward traversal reaches the leaf constant through all three matched call continuations; forward traversal reaches the caller's post-call observation.

## Function budget_return_caller

Entry: ram:0x2f2000; local graph revision: 5; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t budget_return_caller(void) {
    return budget_return_relay_0();
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f2000 | 0 | CALL | — | 0x2f1b00:8 |
| ram:0x2f2001 | 0 | COPY | u_2f2020:8 | RAX |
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
F0_V2["V2 SSA output\nu_2f2020:8"]
F0_V3["V3 constant\n0x2f1b00:8\n0x2f1b00"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x0:8\n0x0"]
class F0_V4 constantValue;
F0_O1["O1 CALL\nB1"]
F0_O2["O2 COPY\nB2"]
F0_O3["O3 RETURN\nB2"]
F0_V3 -->|input 0| F0_O1
F0_V1 -->|input 0| F0_O2
F0_O2 -->|writes u_2f2020:8| F0_V2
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
| V2 | SSA output | u_2f2020:8 | O2 | — |  | yes |
| V3 | constant | 0x2f1b00:8 | — | 0x2f1b00 |  | yes |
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
| budget_return_caller@ram:3088384/g:5/call:3088384:0 | 0 | O1 | V3 | 0x2f1b00 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function budget_return_relay_0

Entry: ram:0x2f1b00; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t budget_return_relay_0(void) {
    return budget_return_relay_1();
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f1b00 | 0 | CALL | — | 0x2f1c00:8 |
| ram:0x2f1b01 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x2f1b00 … ram:0x2f1b00\nops=1"]
F1_B2["B2\nram:0x2f1b01 … ram:0x2f1b01\nops=1"]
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
F1_V1["V1 constant\n0x2f1c00:8\n0x2f1c00"]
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
| O1 | B1 | ram:0x2f1b00 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f1b01 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x2f1c00:8 | — | 0x2f1c00 |  | yes |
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
| budget_return_relay_0@ram:3087104/g:1/call:3087104:0 | 0 | O1 | V1 | 0x2f1c00 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function budget_return_relay_1

Entry: ram:0x2f1c00; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t budget_return_relay_1(void) {
    return budget_return_relay_2();
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f1c00 | 0 | CALL | — | 0x2f1d00:8 |
| ram:0x2f1c01 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x2f1c00 … ram:0x2f1c00\nops=1"]
F2_B2["B2\nram:0x2f1c01 … ram:0x2f1c01\nops=1"]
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
F2_V1["V1 constant\n0x2f1d00:8\n0x2f1d00"]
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
| O1 | B1 | ram:0x2f1c00 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f1c01 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x2f1d00:8 | — | 0x2f1d00 |  | yes |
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
| budget_return_relay_1@ram:3087360/g:2/call:3087360:0 | 0 | O1 | V1 | 0x2f1d00 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function budget_return_relay_2

Entry: ram:0x2f1d00; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t budget_return_relay_2(void) {
    return budget_return_leaf();
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f1d00 | 0 | CALL | — | 0x2f1e00:8 |
| ram:0x2f1d01 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0x2f1d00 … ram:0x2f1d00\nops=1"]
F3_B2["B2\nram:0x2f1d01 … ram:0x2f1d01\nops=1"]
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
F3_V1["V1 constant\n0x2f1e00:8\n0x2f1e00"]
class F3_V1 constantValue;
F3_V2["V2 constant\n0x0:8\n0x0"]
class F3_V2 constantValue;
F3_O1["O1 CALL\nB1"]
F3_O2["O2 RETURN\nB2"]
F3_V1 -->|input 0| F3_O1
F3_V2 -->|input 0| F3_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f1d00 + 0 | CALL | V1 | — | true | exact under CFG |
| O2 | B2 | ram:0x2f1d01 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x2f1e00:8 | — | 0x2f1e00 |  | yes |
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
| budget_return_relay_2@ram:3087616/g:3/call:3087616:0 | 0 | O1 | V1 | 0x2f1e00 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function budget_return_leaf

Entry: ram:0x2f1e00; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t budget_return_leaf(void) { return 0x5a17; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x2f1e00 | 0 | COPY | RAX | 0x5a17:8 |
| ram:0x2f1e01 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F4_ENTRY([function entry])
F4_B1["B1\nram:0x2f1e00 … ram:0x2f1e01\nops=2"]
F4_ENTRY -->|entry e1| F4_B1
class F4_ENTRY entryPoint;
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
F4_V1["V1 SSA output\nRAX"]
F4_V2["V2 constant\n0x5a17:8\n0x5a17"]
class F4_V2 constantValue;
F4_V3["V3 constant\n0x0:8\n0x0"]
class F4_V3 constantValue;
F4_O1["O1 COPY\nB1"]
F4_O2["O2 RETURN\nB1"]
F4_V2 -->|input 0| F4_O1
F4_O1 -->|writes RAX| F4_V1
F4_V3 -->|input 0| F4_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x2f1e00 + 0 | COPY | V2 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x2f1e01 + 0 | RETURN | V3 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RAX | O1 | — |  | yes |
| V2 | constant | 0x5a17:8 | — | 0x5a17 |  | yes |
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

### Traversal 1: budget_return_caller / V1 call effect / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **8**; edges: **7**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("budget_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_O1["budget_return_caller / O1 CALL<br/>ram:0x2f2000<br/>inputs 0x2f1b00:8"]
F4_V1(["budget_return_leaf / V1 SSA output<br/>RAX<br/>def O1"])
F4_V2(["budget_return_leaf / V2 constant<br/>0x5a17:8<br/>0x5a17"])
class F4_V2 constantValue;
F4_O1["budget_return_leaf / O1 COPY<br/>ram:0x2f1e00<br/>writes RAX<br/>inputs 0x5a17:8"]
F1_O1["budget_return_relay_0 / O1 CALL<br/>ram:0x2f1b00<br/>inputs 0x2f1c00:8"]
F2_O1["budget_return_relay_1 / O1 CALL<br/>ram:0x2f1c00<br/>inputs 0x2f1d00:8"]
F3_O1["budget_return_relay_2 / O1 CALL<br/>ram:0x2f1d00<br/>inputs 0x2f1e00:8"]
F0_V1 -.->|call effect / return state / may / &#40;target&#40;budget_return_relay_0@ram:3087104&#41; &amp;&amp; target&#40;budget_return_relay_1@ram:3087360&#41; &amp;&amp; target&#40;budget_return_relay_2@ram:3087616&#41; &amp;&amp; target&#40;budget_return_leaf@ram:3087872&#41;&#41;| F0_O1
F3_O1 -.->|call effect / return state / may / &#40;target&#40;budget_return_relay_0@ram:3087104&#41; &amp;&amp; target&#40;budget_return_relay_1@ram:3087360&#41; &amp;&amp; target&#40;budget_return_relay_2@ram:3087616&#41; &amp;&amp; target&#40;budget_return_leaf@ram:3087872&#41;&#41;| F4_V1
F4_O1 -->|value / def-use / must / &#40;target&#40;budget_return_relay_0@ram:3087104&#41; &amp;&amp; target&#40;budget_return_relay_1@ram:3087360&#41; &amp;&amp; target&#40;budget_return_relay_2@ram:3087616&#41; &amp;&amp; target&#40;budget_return_leaf@ram:3087872&#41;&#41; / call chain budget_return_caller@ram:3088384/g:5/call:3088384:0 -&gt; budget_return_relay_0@ram:3087104/g:1/call:3087104:0 -&gt; budget_return_relay_1@ram:3087360/g:2/call:3087360:0 -&gt; budget_return_relay_2@ram:3087616/g:3/call:3087616:0| F4_V2
F4_V1 -->|value / def-use / must / &#40;target&#40;budget_return_relay_0@ram:3087104&#41; &amp;&amp; target&#40;budget_return_relay_1@ram:3087360&#41; &amp;&amp; target&#40;budget_return_relay_2@ram:3087616&#41; &amp;&amp; target&#40;budget_return_leaf@ram:3087872&#41;&#41; / call chain budget_return_caller@ram:3088384/g:5/call:3088384:0 -&gt; budget_return_relay_0@ram:3087104/g:1/call:3087104:0 -&gt; budget_return_relay_1@ram:3087360/g:2/call:3087360:0 -&gt; budget_return_relay_2@ram:3087616/g:3/call:3087616:0| F4_O1
F0_O1 -.->|call effect / return state / may / &#40;target&#40;budget_return_relay_0@ram:3087104&#41; &amp;&amp; target&#40;budget_return_relay_1@ram:3087360&#41; &amp;&amp; target&#40;budget_return_relay_2@ram:3087616&#41; &amp;&amp; target&#40;budget_return_leaf@ram:3087872&#41;&#41;| F1_O1
F1_O1 -.->|call effect / return state / may / &#40;target&#40;budget_return_relay_0@ram:3087104&#41; &amp;&amp; target&#40;budget_return_relay_1@ram:3087360&#41; &amp;&amp; target&#40;budget_return_relay_2@ram:3087616&#41; &amp;&amp; target&#40;budget_return_leaf@ram:3087872&#41;&#41;| F2_O1
F2_O1 -.->|call effect / return state / may / &#40;target&#40;budget_return_relay_0@ram:3087104&#41; &amp;&amp; target&#40;budget_return_relay_1@ram:3087360&#41; &amp;&amp; target&#40;budget_return_relay_2@ram:3087616&#41; &amp;&amp; target&#40;budget_return_leaf@ram:3087872&#41;&#41;| F3_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("budget_return_caller / V1 call effect<br/>RAX<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["budget_return_caller / V2 SSA output<br/>u_2f2020:8<br/>def O2"])
F0_O2["budget_return_caller / O2 COPY<br/>ram:0x2f2001<br/>writes u_2f2020:8<br/>inputs RAX"]
F0_V1 -->|value / def-use / must| F0_O2
F0_O2 -->|value / def-use / must| F0_V2
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
