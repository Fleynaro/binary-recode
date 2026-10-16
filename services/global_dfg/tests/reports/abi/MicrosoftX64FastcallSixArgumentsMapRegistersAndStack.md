# Global DFG Integration Report: MicrosoftX64FastcallSixArgumentsMapRegistersAndStack

A calls B with six Microsoft x64 fastcall arguments: positions zero through three use registers and positions four and five use stack slots.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| fastcall_A | microsoft-x64-fastcall-argument-map | yes | none |
| fastcall_B | none | no | none |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| fastcall_A | ram:0xd000 | 2 | 8 | 14 | 1 | 0 | yes |
| fastcall_B | ram:0xe000 | 1 | 13 | 19 | 0 | 0 | yes |

## Query observations

- The four register argument slots resolve to the caller's pre-call writes: RCX, XMM1, R8, and R9.
- Callee stack:0x28 resolves to the caller's outgoing stack:0x20 write after subtracting the 8-byte return address.
- Callee stack:0x30 resolves to the caller's outgoing stack:0x28 write after subtracting the 8-byte return address.
- Argument two retains the raw 64-bit IEEE-754 representation of the double value 2.5.

## Function fastcall_A

Entry: ram:0xd000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t __fastcall fastcall_B(uint64_t first, double second, uint64_t third,
                                uint64_t fourth, uint64_t fifth, uint64_t sixth);

extern uint64_t RCX;
extern double XMM1;
extern uint64_t R8;
extern uint64_t R9;

void __fastcall fastcall_A(void) {
    // Low P-code places logical positions zero through three into RCX, XMM1, R8, and R9.
    RCX = 0x11U;
    XMM1 = 2.5;
    R8 = 0x33U;
    R9 = 0x44U;

    // Positions four and five are written into the caller's outgoing stack area before the call.
    uint64_t fifth = 0x55U;
    uint64_t sixth = 0x66U;
    fastcall_B(RCX, XMM1, R8, R9, fifth, sixth);
    return;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd000 | 0 | COPY | RCX | 0x11:8 |
| ram:0xd001 | 0 | COPY | XMM1 | 0x4004000000000000:8 |
| ram:0xd002 | 0 | COPY | R8 | 0x33:8 |
| ram:0xd003 | 0 | COPY | R9 | 0x44:8 |
| ram:0xd004 | 0 | COPY | stack:0x20:8 | 0x55:8 |
| ram:0xd005 | 0 | COPY | stack:0x28:8 | 0x66:8 |
| ram:0xd006 | 0 | CALL | — | 0xe000:8 |
| ram:0xd007 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd000 … ram:0xd006\nops=7"]
F0_B2["B2\nram:0xd007 … ram:0xd007\nops=1"]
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
F0_V1["V1 SSA output\nRCX"]
F0_V2["V2 SSA output\nXMM1"]
F0_V3["V3 SSA output\nR8"]
F0_V4["V4 SSA output\nR9"]
F0_V5["V5 SSA output\nstack:0x20:8"]
F0_V6["V6 SSA output\nstack:0x28:8"]
F0_V7["V7 constant\n0x11:8\n0x11"]
F0_V8["V8 constant\n0x4004000000000000:8\n0x4004000000000000"]
F0_V9["V9 constant\n0x33:8\n0x33"]
F0_V10["V10 constant\n0x44:8\n0x44"]
F0_V11["V11 constant\n0x55:8\n0x55"]
F0_V12["V12 constant\n0x66:8\n0x66"]
F0_V13["V13 constant\n0xe000:8\n0xe000"]
F0_V14["V14 constant\n0x0:8\n0x0"]
F0_O1["O1 COPY\nB1"]
F0_O2["O2 COPY\nB1"]
F0_O3["O3 COPY\nB1"]
F0_O4["O4 COPY\nB1"]
F0_O5["O5 COPY\nB1"]
F0_O6["O6 COPY\nB1"]
F0_O7["O7 CALL\nB1"]
F0_O8["O8 RETURN\nB2"]
F0_V7 -->|input 0| F0_O1
F0_O1 -->|writes RCX| F0_V1
F0_V8 -->|input 0| F0_O2
F0_O2 -->|writes XMM1| F0_V2
F0_V9 -->|input 0| F0_O3
F0_O3 -->|writes R8| F0_V3
F0_V10 -->|input 0| F0_O4
F0_O4 -->|writes R9| F0_V4
F0_V11 -->|input 0| F0_O5
F0_O5 -->|writes stack:0x20:8| F0_V5
F0_V12 -->|input 0| F0_O6
F0_O6 -->|writes stack:0x28:8| F0_V6
F0_V13 -->|input 0| F0_O7
F0_V14 -->|input 0| F0_O8
class F0_V7 constantValue;
class F0_V8 constantValue;
class F0_V9 constantValue;
class F0_V10 constantValue;
class F0_V11 constantValue;
class F0_V12 constantValue;
class F0_V13 constantValue;
class F0_V14 constantValue;
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd000 + 0 | COPY | V7 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd001 + 0 | COPY | V8 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd002 + 0 | COPY | V9 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd003 + 0 | COPY | V10 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xd004 + 0 | COPY | V11 | V5 | true | exact under CFG |
| O6 | B1 | ram:0xd005 + 0 | COPY | V12 | V6 | true | exact under CFG |
| O7 | B1 | ram:0xd006 + 0 | CALL | V13 | — | true | exact under CFG |
| O8 | B2 | ram:0xd007 + 0 | RETURN | V14 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | RCX | O1 | — |  | yes |
| V2 | SSA output | XMM1 | O2 | — |  | yes |
| V3 | SSA output | R8 | O3 | — |  | yes |
| V4 | SSA output | R9 | O4 | — |  | yes |
| V5 | SSA output | stack:0x20:8 | O5 | — |  | yes |
| V6 | SSA output | stack:0x28:8 | O6 | — |  | yes |
| V7 | constant | 0x11:8 | — | 0x11 |  | yes |
| V8 | constant | 0x4004000000000000:8 | — | 0x4004000000000000 |  | yes |
| V9 | constant | 0x33:8 | — | 0x33 |  | yes |
| V10 | constant | 0x44:8 | — | 0x44 |  | yes |
| V11 | constant | 0x55:8 | — | 0x55 |  | yes |
| V12 | constant | 0x66:8 | — | 0x66 |  | yes |
| V13 | constant | 0xe000:8 | — | 0xe000 |  | yes |
| V14 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

| Storage | Operation | Input ordinal |
|---|---:|---:|

| Input storage | Local read certainty |
|---|---|
| XMM1 | proven no |
| R8 | proven no |
| R9 | proven no |
| RCX | proven no |
| stack:0x20:8 | proven no |
| stack:0x28:8 | proven no |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| fastcall_A@ram:53248/call:53254:0 | 0 | O7 | V13 | 0xe000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function fastcall_B

Entry: ram:0xe000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
double __fastcall fastcall_B(uint64_t first, double second, uint64_t third,
                                uint64_t fourth, uint64_t fifth, uint64_t sixth) {
    // The second position arrives in XMM1; the integer positions are converted only to make the sum explicit.
    // At callee entry, the pushed return address places fifth and sixth at [RSP + 0x28] and [RSP + 0x30].
    return (double)first + second + (double)third + (double)fourth + (double)fifth + (double)sixth;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe000 | 0 | INT2FLOAT | u_10:8 | RCX |
| ram:0xe001 | 0 | FLOAT_ADD | u_38:8 | XMM1, 0x0:8 |
| ram:0xe002 | 0 | INT2FLOAT | u_18:8 | R8 |
| ram:0xe003 | 0 | INT2FLOAT | u_20:8 | R9 |
| ram:0xe004 | 0 | INT2FLOAT | u_28:8 | stack:0x28:8 |
| ram:0xe005 | 0 | INT2FLOAT | u_30:8 | stack:0x30:8 |
| ram:0xe006 | 0 | FLOAT_ADD | u_40:8 | u_38:8, u_10:8 |
| ram:0xe007 | 0 | FLOAT_ADD | u_48:8 | u_40:8, u_18:8 |
| ram:0xe008 | 0 | FLOAT_ADD | u_50:8 | u_48:8, u_20:8 |
| ram:0xe009 | 0 | FLOAT_ADD | u_58:8 | u_50:8, u_28:8 |
| ram:0xe00a | 0 | FLOAT_ADD | u_60:8 | u_58:8, u_30:8 |
| ram:0xe00b | 0 | COPY | XMM0 | u_60:8 |
| ram:0xe00c | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xe000 … ram:0xe00c\nops=13"]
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
F1_V12["V12 SSA output\nXMM0"]
F1_V13["V13 local entry\nRCX"]
F1_V14["V14 local entry\nXMM1"]
F1_V15["V15 constant\n0x0:8\n0x0"]
F1_V16["V16 local entry\nR8"]
F1_V17["V17 local entry\nR9"]
F1_V18["V18 local entry\nstack:0x28:8"]
F1_V19["V19 local entry\nstack:0x30:8"]
F1_O1["O1 INT2FLOAT\nB1"]
F1_O2["O2 FLOAT_ADD\nB1"]
F1_O3["O3 INT2FLOAT\nB1"]
F1_O4["O4 INT2FLOAT\nB1"]
F1_O5["O5 INT2FLOAT\nB1"]
F1_O6["O6 INT2FLOAT\nB1"]
F1_O7["O7 FLOAT_ADD\nB1"]
F1_O8["O8 FLOAT_ADD\nB1"]
F1_O9["O9 FLOAT_ADD\nB1"]
F1_O10["O10 FLOAT_ADD\nB1"]
F1_O11["O11 FLOAT_ADD\nB1"]
F1_O12["O12 COPY\nB1"]
F1_O13["O13 RETURN\nB1"]
F1_V13 -->|input 0| F1_O1
F1_V14 -->|input 0| F1_O2
F1_V15 -->|input 1| F1_O2
F1_V16 -->|input 0| F1_O3
F1_V17 -->|input 0| F1_O4
F1_V18 -->|input 0| F1_O5
F1_V19 -->|input 0| F1_O6
F1_O2 -->|writes u_38:8 / input 0| F1_O7
F1_O1 -->|writes u_10:8 / input 1| F1_O7
F1_O7 -->|writes u_40:8 / input 0| F1_O8
F1_O3 -->|writes u_18:8 / input 1| F1_O8
F1_O8 -->|writes u_48:8 / input 0| F1_O9
F1_O4 -->|writes u_20:8 / input 1| F1_O9
F1_O9 -->|writes u_50:8 / input 0| F1_O10
F1_O5 -->|writes u_28:8 / input 1| F1_O10
F1_O10 -->|writes u_58:8 / input 0| F1_O11
F1_O6 -->|writes u_30:8 / input 1| F1_O11
F1_O11 -->|writes u_60:8 / input 0| F1_O12
F1_O12 -->|writes XMM0| F1_V12
F1_V15 -->|input 0| F1_O13
class F1_V15 constantValue;
class F1_V13 entryPoint;
class F1_V14 entryPoint;
class F1_V16 entryPoint;
class F1_V17 entryPoint;
class F1_V18 entryPoint;
class F1_V19 entryPoint;
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe000 + 0 | INT2FLOAT | V13 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xe001 + 0 | FLOAT_ADD | V14, V15 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xe002 + 0 | INT2FLOAT | V16 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xe003 + 0 | INT2FLOAT | V17 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xe004 + 0 | INT2FLOAT | V18 | V5 | true | exact under CFG |
| O6 | B1 | ram:0xe005 + 0 | INT2FLOAT | V19 | V6 | true | exact under CFG |
| O7 | B1 | ram:0xe006 + 0 | FLOAT_ADD | V2, V1 | V7 | true | exact under CFG |
| O8 | B1 | ram:0xe007 + 0 | FLOAT_ADD | V7, V3 | V8 | true | exact under CFG |
| O9 | B1 | ram:0xe008 + 0 | FLOAT_ADD | V8, V4 | V9 | true | exact under CFG |
| O10 | B1 | ram:0xe009 + 0 | FLOAT_ADD | V9, V5 | V10 | true | exact under CFG |
| O11 | B1 | ram:0xe00a + 0 | FLOAT_ADD | V10, V6 | V11 | true | exact under CFG |
| O12 | B1 | ram:0xe00b + 0 | COPY | V11 | V12 | true | exact under CFG |
| O13 | B1 | ram:0xe00c + 0 | RETURN | V15 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_10:8 | O1 | — |  | yes |
| V2 | SSA output | u_38:8 | O2 | — |  | yes |
| V3 | SSA output | u_18:8 | O3 | — |  | yes |
| V4 | SSA output | u_20:8 | O4 | — |  | yes |
| V5 | SSA output | u_28:8 | O5 | — |  | yes |
| V6 | SSA output | u_30:8 | O6 | — |  | yes |
| V7 | SSA output | u_40:8 | O7 | — |  | yes |
| V8 | SSA output | u_48:8 | O8 | — |  | yes |
| V9 | SSA output | u_50:8 | O9 | — |  | yes |
| V10 | SSA output | u_58:8 | O10 | — |  | yes |
| V11 | SSA output | u_60:8 | O11 | — |  | yes |
| V12 | SSA output | XMM0 | O12 | — |  | yes |
| V13 | local entry | RCX | — | — |  | yes |
| V14 | local entry | XMM1 | — | — |  | yes |
| V15 | constant | 0x0:8 | — | 0x0 |  | yes |
| V16 | local entry | R8 | — | — |  | yes |
| V17 | local entry | R9 | — | — |  | yes |
| V18 | local entry | stack:0x28:8 | — | — |  | yes |
| V19 | local entry | stack:0x30:8 | — | — |  | yes |
</details>

### Actual local input reads

| Storage | Operation | Input ordinal |
|---|---:|---:|
| RCX | O1 | 0 |
| XMM1 | O2 | 0 |
| R8 | O3 | 0 |
| R9 | O4 | 0 |
| stack:0x28:8 | O5 | 0 |
| stack:0x30:8 | O6 | 0 |
| u_38:8 | O7 | 0 |
| u_10:8 | O7 | 1 |
| u_40:8 | O8 | 0 |
| u_18:8 | O8 | 1 |
| u_48:8 | O9 | 0 |
| u_20:8 | O9 | 1 |
| u_50:8 | O10 | 0 |
| u_28:8 | O10 | 1 |
| u_58:8 | O11 | 0 |
| u_30:8 | O11 | 1 |
| u_60:8 | O12 | 0 |

| Input storage | Local read certainty |
|---|---|
| XMM0 | proven no |
| XMM1 | must read |
| R8 | must read |
| R9 | must read |
| RCX | must read |
| stack:0x28:8 | must read |
| stack:0x30:8 | must read |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

