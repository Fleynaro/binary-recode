# Global DFG Integration Report: TailAdjustorThunkPreservesArgumentsAndReturnFrame

A calls an adjustor thunk with an RCX subobject pointer and an explicit fifth stack argument. B subtracts 0x10 from RCX and tail-branches to C. C reads both object fields, returns their sum in RAX, and consumes the original stack slot without an additional return-address push.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["adjustor_tail_caller<br/>ram:0x20000"])
CALL_F1(["adjustor_tail_thunk<br/>ram:0x20100"])
CALL_F2(["adjusted_target_method<br/>ram:0x20200"])
CALL_F0 -->|O4 at ram:0x20003 / direct| CALL_F1
CALL_F1 -->|O2 at ram:0x20101 / tail direct| CALL_F2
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
| adjustor_tail_caller | adjustor-tail-win64 | yes | none |
| adjustor_tail_thunk | adjustor-tail-win64 | yes | none |
| adjusted_target_method | adjustor-tail-win64 | yes | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| adjustor_tail_caller | ram:0x20000 | 2 | 6 | 11 | 1 | 1 | yes |
| adjustor_tail_thunk | ram:0x20100 | 1 | 2 | 4 | 1 | 0 | yes |
| adjusted_target_method | ram:0x20200 | 1 | 9 | 15 | 0 | 3 | yes |

## Query observations

- The C receiver is adjusted back to the complete object before its +0x20 access.
- The tail boundary maps the caller's fifth argument directly to C entry RSP+0x28, with no second stack shift.
- The caller call-output result is supplied by C's RAX producer through the B tail transfer.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| B tail transfer -> C entry | adjusted_target_method | `stack:0x28:8` | M1 / adjusted_target_method O2 LOAD | constant `0xf000` when `target(adjustor_tail_thunk@ram:131328)` | adjustor_tail_caller O3 STORE at [RSP + 0x20] | complete |

## Function adjustor_tail_caller

Entry: ram:0x20000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t caller(Object *complete, Payload *extra) {
    return adjustor((char *)complete + 0x10, extra);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x20000 | 0 | COPY | RCX | 0xe010:8 |
| ram:0x20001 | 0 | INT_ADD | u_40:8 | RSP, 0x20:8 |
| ram:0x20002 | 0 | STORE | — | 0x1:8, u_40:8, 0xf000:8 |
| ram:0x20003 | 0 | CALL | — | 0x20100:8 |
| ram:0x20004 | 0 | COPY | u_80:8 | register:0x0:8 |
| ram:0x20005 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x20000 … ram:0x20003\nops=4"]
F0_B2["B2\nram:0x20004 … ram:0x20005\nops=2"]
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
F0_V1["V1 call effect\nregister:0x0:8"]
F0_V2["V2 SSA output\nRCX"]
F0_V4["V4 SSA output\nu_80:8"]
F0_V5["V5 constant\n0xe010:8\n0xe010"]
class F0_V5 constantValue;
F0_V6["V6 local entry\nRSP"]
class F0_V6 entryPoint;
F0_V7["V7 constant\n0x20:8\n0x20"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x1:8\n0x1"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0xf000:8\n0xf000"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x20100:8\n0x20100"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x0:8\n0x0"]
class F0_V11 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 STORE\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 CALL\nB1"]
F0_O5["O5 COPY\nB2"]
F0_O6["O6 RETURN\nB2"]
F0_V5 -->|input 0| F0_O1
F0_O1 -->|writes RCX| F0_V2
F0_V6 -->|input 0| F0_O2
F0_V7 -->|input 1| F0_O2
F0_V8 -->|input 0| F0_O3
F0_O2 -->|writes u_40:8 / input 1| F0_O3
F0_V9 -->|input 2| F0_O3
F0_V10 -->|input 0| F0_O4
F0_V1 -->|input 0| F0_O5
F0_O5 -->|writes u_80:8| F0_V4
F0_V11 -->|input 0| F0_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x20000 + 0 | COPY | V5 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x20001 + 0 | INT_ADD | V6, V7 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x20002 + 0 | STORE | V8, V3, V9 | — | true | exact under CFG |
| O4 | B1 | ram:0x20003 + 0 | CALL | V10 | — | true | exact under CFG |
| O5 | B2 | ram:0x20004 + 0 | COPY | V1 | V4 | true | exact under CFG |
| O6 | B2 | ram:0x20005 + 0 | RETURN | V11 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | register:0x0:8 | O4 | — |  | yes |
| V2 | SSA output | RCX | O1 | — |  | yes |
| V3 | SSA output | u_40:8 | O2 | — |  | yes |
| V4 | SSA output | u_80:8 | O5 | — |  | yes |
| V5 | constant | 0xe010:8 | — | 0xe010 |  | yes |
| V6 | local entry | RSP | — | — |  | yes |
| V7 | constant | 0x20:8 | — | 0x20 |  | yes |
| V8 | constant | 0x1:8 | — | 0x1 |  | yes |
| V9 | constant | 0xf000:8 | — | 0xf000 |  | yes |
| V10 | constant | 0x20100:8 | — | 0x20100 |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V6 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 STORE input[1] | V3 | u_40:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| unnamed register slice (register offset 0x0, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| adjustor_tail_caller@ram:131072/g:3/call:131075:0 | 0 | O4 | V10 | 0x20100 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V3 | V9 | 8 | none observed | no |

## Function adjustor_tail_thunk

Entry: ram:0x20100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t adjustor(char *base_subobject) {
    return target_method(base_subobject - 0x10); // tail transfer
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x20100 | 0 | INT_SUB | RCX | RCX, 0x10:8 |
| ram:0x20101 | 0 | BRANCH | — | 0x20200:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x20100 … ram:0x20101\nops=2"]
F1_ENTRY -->|entry e1| F1_B1
F1_EXT2["external ram:0x20200"]
F1_B1 -->|e2 unconditional| F1_EXT2
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | ram:0x20200 | — | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V1["V1 SSA output\nRCX"]
F1_V2["V2 local entry\nRCX"]
class F1_V2 entryPoint;
F1_V3["V3 constant\n0x10:8\n0x10"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x20200:8\n0x20200"]
class F1_V4 constantValue;
F1_O1["O1 INT_SUB\nB1"]
F1_O2["O2 BRANCH\nB1"]
F1_V2 -->|input 0| F1_O1
F1_V3 -->|input 1| F1_O1
F1_O1 -->|writes RCX| F1_V1
F1_V4 -->|input 0| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x20100 + 0 | INT_SUB | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x20101 + 0 | BRANCH | V4 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RCX | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x10:8 | — | 0x10 |  | yes |
| V4 | constant | 0x20200:8 | — | 0x20200 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_SUB input[0] | V2 | RCX (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | unknown | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| adjustor_tail_thunk@ram:131328/g:2/call:131329:0 | 2 | O2 | V4 | 0x20200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function adjusted_target_method

Entry: ram:0x20200; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t target_method(Object *self, Payload *extra) {
    return self->field_0x20 + extra->field_0x40;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x20200 | 0 | INT_ADD | u_48:8 | RSP, 0x28:8 |
| ram:0x20201 | 0 | LOAD | u_50:8 | 0x1:8, u_48:8 |
| ram:0x20202 | 0 | INT_ADD | u_58:8 | RCX, 0x20:8 |
| ram:0x20203 | 0 | LOAD | u_60:8 | 0x1:8, u_58:8 |
| ram:0x20204 | 0 | INT_ADD | u_68:8 | u_50:8, 0x40:8 |
| ram:0x20205 | 0 | LOAD | u_70:8 | 0x1:8, u_68:8 |
| ram:0x20206 | 0 | INT_ADD | u_78:8 | u_60:8, u_70:8 |
| ram:0x20207 | 0 | COPY | register:0x0:8 | u_78:8 |
| ram:0x20208 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x20200 … ram:0x20208\nops=9"]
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
F2_V8["V8 SSA output\nregister:0x0:8"]
F2_V9["V9 local entry\nRSP"]
class F2_V9 entryPoint;
F2_V10["V10 constant\n0x28:8\n0x28"]
class F2_V10 constantValue;
F2_V11["V11 constant\n0x1:8\n0x1"]
class F2_V11 constantValue;
F2_V12["V12 local entry\nRCX"]
class F2_V12 entryPoint;
F2_V13["V13 constant\n0x20:8\n0x20"]
class F2_V13 constantValue;
F2_V14["V14 constant\n0x40:8\n0x40"]
class F2_V14 constantValue;
F2_V15["V15 constant\n0x0:8\n0x0"]
class F2_V15 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 INT_ADD\nB1"]
F2_O4["O4 LOAD\nB1"]
class F2_O4 loadStoreOperation;
F2_O5["O5 INT_ADD\nB1"]
F2_O6["O6 LOAD\nB1"]
class F2_O6 loadStoreOperation;
F2_O7["O7 INT_ADD\nB1"]
F2_O8["O8 COPY\nB1"]
F2_O9["O9 RETURN\nB1"]
F2_V9 -->|input 0| F2_O1
F2_V10 -->|input 1| F2_O1
F2_V11 -->|input 0| F2_O2
F2_O1 -->|writes u_48:8 / input 1| F2_O2
F2_V12 -->|input 0| F2_O3
F2_V13 -->|input 1| F2_O3
F2_V11 -->|input 0| F2_O4
F2_O3 -->|writes u_58:8 / input 1| F2_O4
F2_O2 -->|writes u_50:8 / input 0| F2_O5
F2_V14 -->|input 1| F2_O5
F2_V11 -->|input 0| F2_O6
F2_O5 -->|writes u_68:8 / input 1| F2_O6
F2_O4 -->|writes u_60:8 / input 0| F2_O7
F2_O6 -->|writes u_70:8 / input 1| F2_O7
F2_O7 -->|writes u_78:8 / input 0| F2_O8
F2_O8 -->|writes register:0x0:8| F2_V8
F2_V15 -->|input 0| F2_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x20200 + 0 | INT_ADD | V9, V10 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x20201 + 0 | LOAD | V11, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x20202 + 0 | INT_ADD | V12, V13 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x20203 + 0 | LOAD | V11, V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x20204 + 0 | INT_ADD | V2, V14 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x20205 + 0 | LOAD | V11, V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x20206 + 0 | INT_ADD | V4, V6 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x20207 + 0 | COPY | V7 | V8 | true | exact under CFG |
| O9 | B1 | ram:0x20208 + 0 | RETURN | V15 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_48:8 | O1 | — |  | yes |
| V2 | SSA output | u_50:8 | O2 | — |  | yes |
| V3 | SSA output | u_58:8 | O3 | — |  | yes |
| V4 | SSA output | u_60:8 | O4 | — |  | yes |
| V5 | SSA output | u_68:8 | O5 | — |  | yes |
| V6 | SSA output | u_70:8 | O6 | — |  | yes |
| V7 | SSA output | u_78:8 | O7 | — |  | yes |
| V8 | SSA output | register:0x0:8 | O8 | — |  | yes |
| V9 | local entry | RSP | — | — |  | yes |
| V10 | constant | 0x28:8 | — | 0x28 |  | yes |
| V11 | constant | 0x1:8 | — | 0x1 |  | yes |
| V12 | local entry | RCX | — | — |  | yes |
| V13 | constant | 0x20:8 | — | 0x20 |  | yes |
| V14 | constant | 0x40:8 | — | 0x40 |  | yes |
| V15 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_ADD input[0] | V9 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 LOAD input[1] | V1 | u_48:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V12 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 LOAD input[1] | V3 | u_58:8 |
| RSP (register offset 0x20, 8 bytes) | O5 INT_ADD input[0] | V2 | u_50:8 |
| RSP (register offset 0x20, 8 bytes) | O6 LOAD input[1] | V5 | u_68:8 |
| RCX (register offset 0x8, 8 bytes) | O7 INT_ADD input[0] | V4 | u_60:8 |
| RSP (register offset 0x20, 8 bytes) | O7 INT_ADD input[1] | V6 | u_70:8 |
| RSP (register offset 0x20, 8 bytes) | O8 COPY input[0] | V7 | u_78:8 |
| RCX (register offset 0x8, 8 bytes) | O8 COPY input[0] | V7 | u_78:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| unnamed register slice (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 8 | none observed | no |
| M2 | O4 | LOAD | V3 | V4 | 8 | M1 | no |
| M3 | O6 | LOAD | V5 | V6 | 8 | M2 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: adjusted_target_method / V7 SSA output / u_78:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **40**; nodes: **36**; edges: **40**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["adjusted_target_method / V1 SSA output<br/>u_48:8<br/>def O1"])
F2_V2(["adjusted_target_method / V2 SSA output<br/>u_50:8<br/>def O2"])
F2_V3(["adjusted_target_method / V3 SSA output<br/>u_58:8<br/>def O3"])
F2_V4(["adjusted_target_method / V4 SSA output<br/>u_60:8<br/>def O4"])
F2_V5(["adjusted_target_method / V5 SSA output<br/>u_68:8<br/>def O5"])
F2_V6(["adjusted_target_method / V6 SSA output<br/>u_70:8<br/>def O6"])
F2_V7(("adjusted_target_method / V7 SSA output<br/>u_78:8<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F2_V7 traversalOrigin;
F2_V9(["adjusted_target_method / V9 local entry<br/>RSP"])
class F2_V9 entryPoint;
F2_V10(["adjusted_target_method / V10 constant<br/>0x28:8<br/>0x28"])
class F2_V10 constantValue;
F2_V11(["adjusted_target_method / V11 constant<br/>0x1:8<br/>0x1"])
class F2_V11 constantValue;
F2_V12(["adjusted_target_method / V12 local entry<br/>RCX"])
class F2_V12 entryPoint;
F2_V13(["adjusted_target_method / V13 constant<br/>0x20:8<br/>0x20"])
class F2_V13 constantValue;
F2_V14(["adjusted_target_method / V14 constant<br/>0x40:8<br/>0x40"])
class F2_V14 constantValue;
F2_O1["adjusted_target_method / O1 INT_ADD<br/>ram:0x20200<br/>writes u_48:8<br/>inputs RSP, 0x28:8"]
F2_O2["adjusted_target_method / O2 LOAD<br/>ram:0x20201<br/>writes u_50:8<br/>inputs 0x1:8, u_48:8"]
class F2_O2 loadStoreOperation;
F2_O3["adjusted_target_method / O3 INT_ADD<br/>ram:0x20202<br/>writes u_58:8<br/>inputs RCX, 0x20:8"]
F2_O4["adjusted_target_method / O4 LOAD<br/>ram:0x20203<br/>writes u_60:8<br/>inputs 0x1:8, u_58:8"]
class F2_O4 loadStoreOperation;
F2_O5["adjusted_target_method / O5 INT_ADD<br/>ram:0x20204<br/>writes u_68:8<br/>inputs u_50:8, 0x40:8"]
F2_O6["adjusted_target_method / O6 LOAD<br/>ram:0x20205<br/>writes u_70:8<br/>inputs 0x1:8, u_68:8"]
class F2_O6 loadStoreOperation;
F2_O7["adjusted_target_method / O7 INT_ADD<br/>ram:0x20206<br/>writes u_78:8<br/>inputs u_60:8, u_70:8"]
F0_V2(["adjustor_tail_caller / V2 SSA output<br/>RCX<br/>def O1"])
F0_V3(["adjustor_tail_caller / V3 SSA output<br/>u_40:8<br/>def O2"])
F0_V5(["adjustor_tail_caller / V5 constant<br/>0xe010:8<br/>0xe010"])
class F0_V5 constantValue;
F0_V6(["adjustor_tail_caller / V6 local entry<br/>RSP"])
class F0_V6 entryPoint;
F0_V7(["adjustor_tail_caller / V7 constant<br/>0x20:8<br/>0x20"])
class F0_V7 constantValue;
F0_V8(["adjustor_tail_caller / V8 constant<br/>0x1:8<br/>0x1"])
class F0_V8 constantValue;
F0_V9(["adjustor_tail_caller / V9 constant<br/>0xf000:8<br/>0xf000"])
class F0_V9 constantValue;
F0_O1["adjustor_tail_caller / O1 COPY<br/>ram:0x20000<br/>writes RCX<br/>inputs 0xe010:8"]
F0_O2["adjustor_tail_caller / O2 INT_ADD<br/>ram:0x20001<br/>writes u_40:8<br/>inputs RSP, 0x20:8"]
F0_O3["adjustor_tail_caller / O3 STORE<br/>ram:0x20002<br/>inputs 0x1:8, u_40:8, 0xf000:8"]
class F0_O3 loadStoreOperation;
F0_O4["adjustor_tail_caller / O4 CALL<br/>ram:0x20003<br/>inputs 0x20100:8"]
F1_V1(["adjustor_tail_thunk / V1 SSA output<br/>RCX<br/>def O1"])
F1_V2(["adjustor_tail_thunk / V2 local entry<br/>RCX"])
class F1_V2 entryPoint;
F1_V3(["adjustor_tail_thunk / V3 constant<br/>0x10:8<br/>0x10"])
class F1_V3 constantValue;
F1_O1["adjustor_tail_thunk / O1 INT_SUB<br/>ram:0x20100<br/>writes RCX<br/>inputs RCX, 0x10:8"]
F1_O2["adjustor_tail_thunk / O2 BRANCH<br/>ram:0x20101<br/>inputs 0x20200:8"]
F2_O2 -->|address / must| F2_V1
F2_O5 -->|value / def-use / must| F2_V2
F2_O4 -->|address / must| F2_V3
F2_O7 -->|value / def-use / must| F2_V4
F2_O6 -->|address / must| F2_V5
F2_O7 -->|value / def-use / must| F2_V6
F2_O1 -->|value / def-use / must| F2_V9
F2_O1 -->|value / def-use / must| F2_V10
F2_O2 -->|value / def-use / must| F2_V11
F2_O4 -->|value / def-use / must| F2_V11
F2_O6 -->|value / def-use / must| F2_V11
F2_O3 -->|value / def-use / must| F2_V12
F2_O3 -->|value / def-use / must| F2_V13
F2_O5 -->|value / def-use / must| F2_V14
F2_V1 -->|value / def-use / must| F2_O1
F2_V2 -->|value / def-use / must| F2_O2
F2_O6 -.->|memory contents / unknown| F2_O2
F2_V3 -->|value / def-use / must| F2_O3
F2_V4 -->|value / def-use / must| F2_O4
F2_V5 -->|value / def-use / must| F2_O5
F2_V6 -->|value / def-use / must| F2_O6
F2_V7 -->|value / def-use / must| F2_O7
F1_V2 -.->|call input / may| F0_V2
F0_O3 -->|address / must / target&#40;adjustor_tail_thunk@ram:131328&#41;| F0_V3
F0_O1 -->|value / def-use / must| F0_V5
F0_O2 -->|value / def-use / must / target&#40;adjustor_tail_thunk@ram:131328&#41;| F0_V6
F1_O2 -.->|call input / may| F0_V6
F0_O2 -->|value / def-use / must / target&#40;adjustor_tail_thunk@ram:131328&#41;| F0_V7
F0_O3 -->|value / def-use / must / target&#40;adjustor_tail_thunk@ram:131328&#41;| F0_V8
F0_O3 -->|value / def-use / must / target&#40;adjustor_tail_thunk@ram:131328&#41;| F0_V9
F0_V2 -->|value / def-use / must| F0_O1
F0_V3 -->|value / def-use / must / target&#40;adjustor_tail_thunk@ram:131328&#41;| F0_O2
F0_O4 -.->|call input / may / target&#40;adjustor_tail_thunk@ram:131328&#41; / call chain adjustor_tail_caller@ram:131072/g:3/call:131075:0 -&gt; adjustor_tail_thunk@ram:131328/g:2/call:131329:0| F0_O3
F1_O2 -.->|call input / may / target&#40;adjustor_tail_thunk@ram:131328&#41; / call chain adjustor_tail_caller@ram:131072/g:3/call:131075:0 -&gt; adjustor_tail_thunk@ram:131328/g:2/call:131329:0| F0_O4
F2_V12 -.->|call input / may| F1_V1
F1_O1 -->|value / def-use / must| F1_V2
F1_O1 -->|value / def-use / must| F1_V3
F1_V1 -->|value / def-use / must| F1_O1
F2_V9 -.->|call input / may| F1_O2
F2_O2 -.->|call input / may / target&#40;adjustor_tail_thunk@ram:131328&#41; / call chain adjustor_tail_caller@ram:131072/g:3/call:131075:0 -&gt; adjustor_tail_thunk@ram:131328/g:2/call:131329:0| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V7_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: adjustor_tail_caller / V5 constant<br/>0xe010:8<br/>0xe010<br/>guard: unknown<br/>certainty: unknown"}}
F0_V5 -.->|incomplete frontier| F2_V7_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V7_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **9**; nodes: **8**; edges: **7**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V7(("adjusted_target_method / V7 SSA output<br/>u_78:8<br/>def O7<br/>[TRAVERSAL ORIGIN]"))
class F2_V7 traversalOrigin;
F2_V8(["adjusted_target_method / V8 SSA output<br/>register:0x0:8<br/>def O8"])
F2_O8["adjusted_target_method / O8 COPY<br/>ram:0x20207<br/>writes register:0x0:8<br/>inputs u_78:8"]
F0_V1(["adjustor_tail_caller / V1 call effect<br/>register:0x0:8<br/>def O4"])
F0_V4(["adjustor_tail_caller / V4 SSA output<br/>u_80:8<br/>def O5"])
F0_O4["adjustor_tail_caller / O4 CALL<br/>ram:0x20003<br/>inputs 0x20100:8"]
F0_O5["adjustor_tail_caller / O5 COPY<br/>ram:0x20004<br/>writes u_80:8<br/>inputs register:0x0:8"]
F1_O2["adjustor_tail_thunk / O2 BRANCH<br/>ram:0x20101<br/>inputs 0x20200:8"]
F2_V7 -->|value / def-use / must| F2_O8
F2_V8 -.->|call effect / return state / may / &#40;target&#40;adjusted_target_method@ram:131584&#41; &amp;&amp; target&#40;adjustor_tail_thunk@ram:131328&#41;&#41;| F1_O2
F2_O8 -->|value / def-use / must| F2_V8
F0_V1 -->|value / def-use / must / &#40;target&#40;adjusted_target_method@ram:131584&#41; &amp;&amp; target&#40;adjustor_tail_thunk@ram:131328&#41;&#41;| F0_O5
F0_O4 -.->|call effect / return state / may / &#40;target&#40;adjusted_target_method@ram:131584&#41; &amp;&amp; target&#40;adjustor_tail_thunk@ram:131328&#41;&#41;| F0_V1
F0_O5 -->|value / def-use / must / &#40;target&#40;adjusted_target_method@ram:131584&#41; &amp;&amp; target&#40;adjustor_tail_thunk@ram:131328&#41;&#41;| F0_V4
F1_O2 -.->|call effect / return state / may / &#40;target&#40;adjusted_target_method@ram:131584&#41; &amp;&amp; target&#40;adjustor_tail_thunk@ram:131328&#41;&#41;| F0_O4
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

