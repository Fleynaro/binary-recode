# Global DFG Integration Report: S1_7SignedUnsignedOrderingGuards

The guards compare object fields with signed and unsigned ordering. One payload executes on the taken edge; the other executes after the unsigned comparison fails.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["signed_ordering_guard<br/>ram:0x821000"])
CALL_F1(["unsigned_fallthrough_guard<br/>ram:0x822000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-f16a046db419d9b27521662a1faeef89672be22d77e947f10f49ae92bdb1c451` (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| signed_ordering_guard | none | no | none |
| unsigned_fallthrough_guard | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| signed_ordering_guard | ram:0x821000 | 3 | 9 | 13 | 0 | 2 | yes |
| unsigned_fallthrough_guard | ram:0x822000 | 3 | 9 | 13 | 0 | 2 | yes |

## Query observations

No interprocedural query was required for this report.


## Function signed_ordering_guard

Entry: ram:0x821000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct SignedRecord { int discriminator; unsigned int payload; };
unsigned int read_if_negative(SignedRecord *object) {
    if (object->discriminator < 0) return object->payload;
    return 0;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x821000 | 0 | INT_ADD | u_821100:8 | RCX, 0x8:8 |
| ram:0x821000 | 1 | LOAD | u_821108:4 | 0x1:8, u_821100:8 |
| ram:0x821000 | 2 | INT_SLESS | u_82110c:1 | u_821108:4, 0x0:4 |
| ram:0x821000 | 3 | CBRANCH | — | 0x821003:8, u_82110c:1 |
| ram:0x821001 | 0 | RETURN | — | 0x0:8 |
| ram:0x821003 | 0 | INT_ADD | u_821110:8 | RCX, 0x10:8 |
| ram:0x821003 | 1 | LOAD | u_821118:4 | 0x1:8, u_821110:8 |
| ram:0x821003 | 2 | COPY | register:0x0:4 | u_821118:4 |
| ram:0x821003 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x821000 … ram:0x821000\nops=4"]
F0_B2["B2\nram:0x821001 … ram:0x821001\nops=1"]
F0_B3["B3\nram:0x821003 … ram:0x821003\nops=4"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_821108:4] <s 0x0:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_821108:4] >=s 0x0:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V6["V6 SSA output\nregister:0x0:4"]
F0_V7["V7 local entry\nRCX"]
class F0_V7 entryPoint;
F0_V8["V8 constant\n0x8:8\n0x8"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x1:8\n0x1"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x0:4\n0x0"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x821003:8\n0x821003"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x0:8\n0x0"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x10:8\n0x10"]
class F0_V13 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_SLESS\nB1"]
F0_O4["O4 CBRANCH\nB1"]
F0_O5["O5 RETURN\nB2"]
F0_O6["O6 INT_ADD\nB3"]
F0_O7["O7 LOAD\nB3"]
class F0_O7 loadStoreOperation;
F0_O8["O8 COPY\nB3"]
F0_O9["O9 RETURN\nB3"]
F0_V7 -->|input 0| F0_O1
F0_V8 -->|input 1| F0_O1
F0_V9 -->|input 0| F0_O2
F0_O1 -->|writes u_821100:8 / input 1| F0_O2
F0_O2 -->|writes u_821108:4 / input 0| F0_O3
F0_V10 -->|input 1| F0_O3
F0_V11 -->|input 0| F0_O4
F0_O3 -->|writes u_82110c:1 / input 1| F0_O4
F0_V12 -->|input 0| F0_O5
F0_V7 -->|input 0| F0_O6
F0_V13 -->|input 1| F0_O6
F0_V9 -->|input 0| F0_O7
F0_O6 -->|writes u_821110:8 / input 1| F0_O7
F0_O7 -->|writes u_821118:4 / input 0| F0_O8
F0_O8 -->|writes register:0x0:4| F0_V6
F0_V12 -->|input 0| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x821000 + 0 | INT_ADD | V7, V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x821000 + 1 | LOAD | V9, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x821000 + 2 | INT_SLESS | V2, V10 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x821000 + 3 | CBRANCH | V11, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x821001 + 0 | RETURN | V12 | — | (true && value:v2[u_821108:4] >=s 0x0:4) | exact under CFG |
| O6 | B3 | ram:0x821003 + 0 | INT_ADD | V7, V13 | V4 | (true && value:v2[u_821108:4] <s 0x0:4) | exact under CFG |
| O7 | B3 | ram:0x821003 + 1 | LOAD | V9, V4 | V5 | (true && value:v2[u_821108:4] <s 0x0:4) | exact under CFG |
| O8 | B3 | ram:0x821003 + 2 | COPY | V5 | V6 | (true && value:v2[u_821108:4] <s 0x0:4) | exact under CFG |
| O9 | B3 | ram:0x821003 + 3 | RETURN | V12 | — | (true && value:v2[u_821108:4] <s 0x0:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_821100:8 | O1 | — |  | yes |
| V2 | SSA output | u_821108:4 | O2 | — |  | yes |
| V3 | SSA output | u_82110c:1 | O3 | — |  | yes |
| V4 | SSA output | u_821110:8 | O6 | — |  | yes |
| V5 | SSA output | u_821118:4 | O7 | — |  | yes |
| V6 | SSA output | register:0x0:4 | O8 | — |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | constant | 0x8:8 | — | 0x8 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x0:4 | — | 0x0 |  | yes |
| V11 | constant | 0x821003:8 | — | 0x821003 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
| V13 | constant | 0x10:8 | — | 0x10 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_821100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_SLESS input[0] | V2 | u_821108:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_82110c:1 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O7 LOAD input[1] | V4 | u_821110:8 |
| RCX (register offset 0x8, 8 bytes) | O8 COPY input[0] | V5 | u_821118:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O7 | LOAD | V4 | V5 | 4 | M1 | no |

## Function unsigned_fallthrough_guard

Entry: ram:0x822000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct UnsignedRecord { unsigned int discriminator; unsigned int payload; };
unsigned int read_if_at_least_five(UnsignedRecord *object) {
    if (object->discriminator < 5) return 0;
    return object->payload;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x822000 | 0 | INT_ADD | u_822100:8 | RCX, 0x8:8 |
| ram:0x822000 | 1 | LOAD | u_822108:4 | 0x1:8, u_822100:8 |
| ram:0x822000 | 2 | INT_LESS | u_82210c:1 | u_822108:4, 0x5:4 |
| ram:0x822000 | 3 | CBRANCH | — | 0x822003:8, u_82210c:1 |
| ram:0x822003 | 0 | RETURN | — | 0x0:8 |
| ram:0x822001 | 0 | INT_ADD | u_822110:8 | RCX, 0x10:8 |
| ram:0x822001 | 1 | LOAD | u_822118:4 | 0x1:8, u_822110:8 |
| ram:0x822001 | 2 | COPY | register:0x0:4 | u_822118:4 |
| ram:0x822001 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x822000 … ram:0x822000\nops=4"]
F1_B2["B2\nram:0x822001 … ram:0x822001\nops=4"]
F1_B3["B3\nram:0x822003 … ram:0x822003\nops=1"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 taken / in-slot 0| F1_B3
F1_B1 -->|e3 fallthrough / in-slot 0| F1_B2
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_822108:4] <u 0x5:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_822108:4] >=u 0x5:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V6["V6 SSA output\nregister:0x0:4"]
F1_V7["V7 local entry\nRCX"]
class F1_V7 entryPoint;
F1_V8["V8 constant\n0x8:8\n0x8"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x1:8\n0x1"]
class F1_V9 constantValue;
F1_V10["V10 constant\n0x5:4\n0x5"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0x822003:8\n0x822003"]
class F1_V11 constantValue;
F1_V12["V12 constant\n0x10:8\n0x10"]
class F1_V12 constantValue;
F1_V13["V13 constant\n0x0:8\n0x0"]
class F1_V13 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 INT_LESS\nB1"]
F1_O4["O4 CBRANCH\nB1"]
F1_O5["O5 INT_ADD\nB2"]
F1_O6["O6 LOAD\nB2"]
class F1_O6 loadStoreOperation;
F1_O7["O7 COPY\nB2"]
F1_O8["O8 RETURN\nB2"]
F1_O9["O9 RETURN\nB3"]
F1_V7 -->|input 0| F1_O1
F1_V8 -->|input 1| F1_O1
F1_V9 -->|input 0| F1_O2
F1_O1 -->|writes u_822100:8 / input 1| F1_O2
F1_O2 -->|writes u_822108:4 / input 0| F1_O3
F1_V10 -->|input 1| F1_O3
F1_V11 -->|input 0| F1_O4
F1_O3 -->|writes u_82210c:1 / input 1| F1_O4
F1_V7 -->|input 0| F1_O5
F1_V12 -->|input 1| F1_O5
F1_V9 -->|input 0| F1_O6
F1_O5 -->|writes u_822110:8 / input 1| F1_O6
F1_O6 -->|writes u_822118:4 / input 0| F1_O7
F1_O7 -->|writes register:0x0:4| F1_V6
F1_V13 -->|input 0| F1_O8
F1_V13 -->|input 0| F1_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x822000 + 0 | INT_ADD | V7, V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x822000 + 1 | LOAD | V9, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x822000 + 2 | INT_LESS | V2, V10 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x822000 + 3 | CBRANCH | V11, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x822001 + 0 | INT_ADD | V7, V12 | V4 | (true && value:v2[u_822108:4] >=u 0x5:4) | exact under CFG |
| O6 | B2 | ram:0x822001 + 1 | LOAD | V9, V4 | V5 | (true && value:v2[u_822108:4] >=u 0x5:4) | exact under CFG |
| O7 | B2 | ram:0x822001 + 2 | COPY | V5 | V6 | (true && value:v2[u_822108:4] >=u 0x5:4) | exact under CFG |
| O8 | B2 | ram:0x822001 + 3 | RETURN | V13 | — | (true && value:v2[u_822108:4] >=u 0x5:4) | exact under CFG |
| O9 | B3 | ram:0x822003 + 0 | RETURN | V13 | — | (true && value:v2[u_822108:4] <u 0x5:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_822100:8 | O1 | — |  | yes |
| V2 | SSA output | u_822108:4 | O2 | — |  | yes |
| V3 | SSA output | u_82210c:1 | O3 | — |  | yes |
| V4 | SSA output | u_822110:8 | O5 | — |  | yes |
| V5 | SSA output | u_822118:4 | O6 | — |  | yes |
| V6 | SSA output | register:0x0:4 | O7 | — |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | constant | 0x8:8 | — | 0x8 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x5:4 | — | 0x5 |  | yes |
| V11 | constant | 0x822003:8 | — | 0x822003 |  | yes |
| V12 | constant | 0x10:8 | — | 0x10 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_822100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_LESS input[0] | V2 | u_822108:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_82210c:1 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O6 LOAD input[1] | V4 | u_822110:8 |
| RCX (register offset 0x8, 8 bytes) | O7 COPY input[0] | V5 | u_822118:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O6 | LOAD | V4 | V5 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: signed_ordering_guard / V1 SSA output / u_821100:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("signed_ordering_guard / V1 SSA output<br/>u_821100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V7(["signed_ordering_guard / V7 local entry<br/>RCX"])
class F0_V7 entryPoint;
F0_V8(["signed_ordering_guard / V8 constant<br/>0x8:8<br/>0x8"])
class F0_V8 constantValue;
F0_O1["signed_ordering_guard / O1 INT_ADD<br/>ram:0x821000<br/>writes u_821100:8<br/>inputs RCX, 0x8:8"]
F0_O1 -->|value / def-use / must| F0_V7
F0_O1 -->|value / def-use / must| F0_V8
F0_V1 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: signed_ordering_guard / V7 local entry<br/>RCX<br/>guard: unknown<br/>certainty: unknown"}}
F0_V7 -.->|incomplete frontier| F0_V1_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **6**; nodes: **6**; edges: **5**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("signed_ordering_guard / V1 SSA output<br/>u_821100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["signed_ordering_guard / V2 SSA output<br/>u_821108:4<br/>def O2"])
F0_V3(["signed_ordering_guard / V3 SSA output<br/>u_82110c:1<br/>def O3"])
F0_O2["signed_ordering_guard / O2 LOAD<br/>ram:0x821000<br/>writes u_821108:4<br/>inputs 0x1:8, u_821100:8"]
class F0_O2 loadStoreOperation;
F0_O3["signed_ordering_guard / O3 INT_SLESS<br/>ram:0x821000<br/>writes u_82110c:1<br/>inputs u_821108:4, 0x0:4"]
F0_O4["signed_ordering_guard / O4 CBRANCH<br/>ram:0x821000<br/>inputs 0x821003:8, u_82110c:1"]
F0_V1 -->|address / must| F0_O2
F0_V2 -->|value / def-use / must| F0_O3
F0_V3 -->|control / must| F0_O4
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

