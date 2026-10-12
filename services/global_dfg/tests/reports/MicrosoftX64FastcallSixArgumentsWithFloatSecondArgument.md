# Global DFG Integration Report: MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument

A calls B with six Microsoft x64 fastcall arguments: positions zero through three use registers, argument two is a 32-bit float, and positions four and five use raw SP-relative STORE/LOAD operations.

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
| fastcall_A | ram:0xd000 | 2 | 10 | 18 | 1 | 2 | yes |
| fastcall_B | ram:0xe000 | 1 | 17 | 26 | 0 | 2 | yes |

## Query observations

- The four register argument slots resolve to the caller's pre-call writes: RCX, XMM1, R8, and R9.
- Callee stack:0x28 resolves to the caller's outgoing stack:0x20 write after subtracting the 8-byte return address.
- Callee stack:0x30 resolves to the caller's outgoing stack:0x28 write after subtracting the 8-byte return address.
- Argument two retains the raw 32-bit IEEE-754 representation of the float value 2.5.

## Function fastcall_A

Entry: ram:0xd000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
float __fastcall fastcall_B(uint64_t first, float second, uint64_t third,
                                uint64_t fourth, uint64_t fifth, uint64_t sixth);

extern uint64_t RCX;
extern float XMM1;
extern uint64_t R8;
extern uint64_t R9;

void __fastcall fastcall_A(void) {
    // Low P-code places logical positions zero through three into RCX, XMM1, R8, and R9.
    RCX = 0x11U;
    XMM1 = 2.5f;
    R8 = 0x33U;
    R9 = 0x44U;

    // Positions four and five are written by stores whose addresses are derived from the pre-call stack pointer.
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
| ram:0xd001 | 0 | COPY | XMM1 | 0x40200000:4 |
| ram:0xd002 | 0 | COPY | R8 | 0x33:8 |
| ram:0xd003 | 0 | COPY | R9 | 0x44:8 |
| ram:0xd004 | 0 | INT_ADD | u_80:8 | register:0x20:8, 0x20:8 |
| ram:0xd005 | 0 | STORE | — | 0x1:8, u_80:8, 0x55:8 |
| ram:0xd006 | 0 | INT_ADD | u_88:8 | register:0x20:8, 0x28:8 |
| ram:0xd007 | 0 | STORE | — | 0x1:8, u_88:8, 0x66:8 |
| ram:0xd008 | 0 | CALL | — | 0xe000:8 |
| ram:0xd009 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd000 … ram:0xd008\nops=9"]
F0_B2["B2\nram:0xd009 … ram:0xd009\nops=1"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unconditional / in-slot 0| F0_B2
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
F0_V7["V7 constant\n0x11:8\n0x11"]
F0_V8["V8 constant\n0x40200000:4\n0x40200000"]
F0_V9["V9 constant\n0x33:8\n0x33"]
F0_V10["V10 constant\n0x44:8\n0x44"]
F0_V11["V11 local entry\nregister:0x20:8"]
F0_V12["V12 constant\n0x20:8\n0x20"]
F0_V13["V13 constant\n0x1:8\n0x1"]
F0_V14["V14 constant\n0x55:8\n0x55"]
F0_V15["V15 constant\n0x28:8\n0x28"]
F0_V16["V16 constant\n0x66:8\n0x66"]
F0_V17["V17 constant\n0xe000:8\n0xe000"]
F0_V18["V18 constant\n0x0:8\n0x0"]
F0_O1["O1 COPY\nB1"]
F0_O2["O2 COPY\nB1"]
F0_O3["O3 COPY\nB1"]
F0_O4["O4 COPY\nB1"]
F0_O5["O5 INT_ADD\nB1"]
F0_O6["O6 STORE\nB1"]
F0_O7["O7 INT_ADD\nB1"]
F0_O8["O8 STORE\nB1"]
F0_O9["O9 CALL\nB1"]
F0_O10["O10 RETURN\nB2"]
F0_V7 -->|input 0| F0_O1
F0_O1 -->|writes RCX| F0_V1
F0_V8 -->|input 0| F0_O2
F0_O2 -->|writes XMM1| F0_V2
F0_V9 -->|input 0| F0_O3
F0_O3 -->|writes R8| F0_V3
F0_V10 -->|input 0| F0_O4
F0_O4 -->|writes R9| F0_V4
F0_V11 -->|input 0| F0_O5
F0_V12 -->|input 1| F0_O5
F0_V13 -->|input 0| F0_O6
F0_O5 -->|writes u_80:8 / input 1| F0_O6
F0_V14 -->|input 2| F0_O6
F0_V11 -->|input 0| F0_O7
F0_V15 -->|input 1| F0_O7
F0_V13 -->|input 0| F0_O8
F0_O7 -->|writes u_88:8 / input 1| F0_O8
F0_V16 -->|input 2| F0_O8
F0_V17 -->|input 0| F0_O9
F0_V18 -->|input 0| F0_O10
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd000 + 0 | COPY | V7 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd001 + 0 | COPY | V8 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd002 + 0 | COPY | V9 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd003 + 0 | COPY | V10 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xd004 + 0 | INT_ADD | V11, V12 | V5 | true | exact under CFG |
| O6 | B1 | ram:0xd005 + 0 | STORE | V13, V5, V14 | — | true | exact under CFG |
| O7 | B1 | ram:0xd006 + 0 | INT_ADD | V11, V15 | V6 | true | exact under CFG |
| O8 | B1 | ram:0xd007 + 0 | STORE | V13, V6, V16 | — | true | exact under CFG |
| O9 | B1 | ram:0xd008 + 0 | CALL | V17 | — | true | exact under CFG |
| O10 | B2 | ram:0xd009 + 0 | RETURN | V18 | — | true | exact under CFG |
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
| V5 | SSA output | u_80:8 | O5 | — |  | yes |
| V6 | SSA output | u_88:8 | O7 | — |  | yes |
| V7 | constant | 0x11:8 | — | 0x11 |  | yes |
| V8 | constant | 0x40200000:4 | — | 0x40200000 |  | yes |
| V9 | constant | 0x33:8 | — | 0x33 |  | yes |
| V10 | constant | 0x44:8 | — | 0x44 |  | yes |
| V11 | local entry | register:0x20:8 | — | — |  | yes |
| V12 | constant | 0x20:8 | — | 0x20 |  | yes |
| V13 | constant | 0x1:8 | — | 0x1 |  | yes |
| V14 | constant | 0x55:8 | — | 0x55 |  | yes |
| V15 | constant | 0x28:8 | — | 0x28 |  | yes |
| V16 | constant | 0x66:8 | — | 0x66 |  | yes |
| V17 | constant | 0xe000:8 | — | 0xe000 |  | yes |
| V18 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

| Storage | Operation | Input ordinal |
|---|---:|---:|
| register:0x20:8 | O5 | 0 |
| register:0x20:8 | O6 | 1 |
| register:0x20:8 | O7 | 0 |
| register:0x20:8 | O8 | 1 |

| Input storage | Local read certainty |
|---|---|
| register:0xa:1 | proven no |
| register:0xb:1 | proven no |
| register:0xc:1 | proven no |
| register:0xd:1 | proven no |
| register:0xe:1 | proven no |
| register:0xf:1 | proven no |
| register:0x108:1 | proven no |
| XMM1 | proven no |
| register:0x109:1 | proven no |
| register:0x10a:1 | proven no |
| register:0x10b:1 | proven no |
| register:0x20:1 | must read |
| register:0x20:8 | must read |
| register:0x21:1 | must read |
| register:0x22:1 | must read |
| register:0x23:1 | must read |
| register:0x24:1 | must read |
| register:0x25:1 | must read |
| register:0x26:1 | must read |
| register:0x27:1 | must read |
| register:0x40:1 | proven no |
| R8 | proven no |
| register:0x41:1 | proven no |
| register:0x42:1 | proven no |
| register:0x43:1 | proven no |
| register:0x44:1 | proven no |
| register:0x45:1 | proven no |
| register:0x46:1 | proven no |
| register:0x47:1 | proven no |
| register:0x48:1 | proven no |
| R9 | proven no |
| register:0x49:1 | proven no |
| register:0x4a:1 | proven no |
| register:0x4b:1 | proven no |
| register:0x4c:1 | proven no |
| register:0x4d:1 | proven no |
| register:0x4e:1 | proven no |
| register:0x4f:1 | proven no |
| register:0x8:1 | proven no |
| RCX | proven no |
| register:0x9:1 | proven no |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| fastcall_A@ram:53248/g:2/call:53256:0 | 0 | O9 | V17 | 0xe000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O6 | STORE | V5 | V14 | 8 | none observed | no |
| M2 | O8 | STORE | V6 | V16 | 8 | M1 | no |

## Function fastcall_B

Entry: ram:0xe000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
float __fastcall fastcall_B(uint64_t first, float second, uint64_t third,
                                uint64_t fourth, uint64_t fifth, uint64_t sixth) {
    // The second position arrives as a 32-bit float in XMM1; integer positions are converted only to show their flow.
    // At callee entry, the pushed return address places fifth and sixth at [RSP + 0x28] and [RSP + 0x30].
    return (float)first + second + (float)third + (float)fourth + (float)fifth + (float)sixth;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xe000 | 0 | INT2FLOAT | u_10:4 | RCX |
| ram:0xe001 | 0 | FLOAT_ADD | u_38:4 | XMM1, 0x0:4 |
| ram:0xe002 | 0 | INT2FLOAT | u_18:4 | R8 |
| ram:0xe003 | 0 | INT2FLOAT | u_20:4 | R9 |
| ram:0xe004 | 0 | INT_ADD | u_90:8 | register:0x20:8, 0x28:8 |
| ram:0xe005 | 0 | LOAD | u_a0:8 | 0x1:8, u_90:8 |
| ram:0xe006 | 0 | INT2FLOAT | u_28:4 | u_a0:8 |
| ram:0xe007 | 0 | INT_ADD | u_98:8 | register:0x20:8, 0x30:8 |
| ram:0xe008 | 0 | LOAD | u_a8:8 | 0x1:8, u_98:8 |
| ram:0xe009 | 0 | INT2FLOAT | u_30:4 | u_a8:8 |
| ram:0xe00a | 0 | FLOAT_ADD | u_40:4 | u_38:4, u_10:4 |
| ram:0xe00b | 0 | FLOAT_ADD | u_48:4 | u_40:4, u_18:4 |
| ram:0xe00c | 0 | FLOAT_ADD | u_50:4 | u_48:4, u_20:4 |
| ram:0xe00d | 0 | FLOAT_ADD | u_58:4 | u_50:4, u_28:4 |
| ram:0xe00e | 0 | FLOAT_ADD | u_60:4 | u_58:4, u_30:4 |
| ram:0xe00f | 0 | COPY | XMM0 | u_60:4 |
| ram:0xe010 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xe000 … ram:0xe010\nops=17"]
F1_ENTRY -->|entry e1| F1_B1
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
F1_V16["V16 SSA output\nXMM0"]
F1_V17["V17 local entry\nRCX"]
F1_V18["V18 local entry\nXMM1"]
F1_V19["V19 constant\n0x0:4\n0x0"]
F1_V20["V20 local entry\nR8"]
F1_V21["V21 local entry\nR9"]
F1_V22["V22 local entry\nregister:0x20:8"]
F1_V23["V23 constant\n0x28:8\n0x28"]
F1_V24["V24 constant\n0x1:8\n0x1"]
F1_V25["V25 constant\n0x30:8\n0x30"]
F1_V26["V26 constant\n0x0:8\n0x0"]
F1_O1["O1 INT2FLOAT\nB1"]
F1_O2["O2 FLOAT_ADD\nB1"]
F1_O3["O3 INT2FLOAT\nB1"]
F1_O4["O4 INT2FLOAT\nB1"]
F1_O5["O5 INT_ADD\nB1"]
F1_O6["O6 LOAD\nB1"]
F1_O7["O7 INT2FLOAT\nB1"]
F1_O8["O8 INT_ADD\nB1"]
F1_O9["O9 LOAD\nB1"]
F1_O10["O10 INT2FLOAT\nB1"]
F1_O11["O11 FLOAT_ADD\nB1"]
F1_O12["O12 FLOAT_ADD\nB1"]
F1_O13["O13 FLOAT_ADD\nB1"]
F1_O14["O14 FLOAT_ADD\nB1"]
F1_O15["O15 FLOAT_ADD\nB1"]
F1_O16["O16 COPY\nB1"]
F1_O17["O17 RETURN\nB1"]
F1_V17 -->|input 0| F1_O1
F1_V18 -->|input 0| F1_O2
F1_V19 -->|input 1| F1_O2
F1_V20 -->|input 0| F1_O3
F1_V21 -->|input 0| F1_O4
F1_V22 -->|input 0| F1_O5
F1_V23 -->|input 1| F1_O5
F1_V24 -->|input 0| F1_O6
F1_O5 -->|writes u_90:8 / input 1| F1_O6
F1_O6 -->|writes u_a0:8 / input 0| F1_O7
F1_V22 -->|input 0| F1_O8
F1_V25 -->|input 1| F1_O8
F1_V24 -->|input 0| F1_O9
F1_O8 -->|writes u_98:8 / input 1| F1_O9
F1_O9 -->|writes u_a8:8 / input 0| F1_O10
F1_O2 -->|writes u_38:4 / input 0| F1_O11
F1_O1 -->|writes u_10:4 / input 1| F1_O11
F1_O11 -->|writes u_40:4 / input 0| F1_O12
F1_O3 -->|writes u_18:4 / input 1| F1_O12
F1_O12 -->|writes u_48:4 / input 0| F1_O13
F1_O4 -->|writes u_20:4 / input 1| F1_O13
F1_O13 -->|writes u_50:4 / input 0| F1_O14
F1_O7 -->|writes u_28:4 / input 1| F1_O14
F1_O14 -->|writes u_58:4 / input 0| F1_O15
F1_O10 -->|writes u_30:4 / input 1| F1_O15
F1_O15 -->|writes u_60:4 / input 0| F1_O16
F1_O16 -->|writes XMM0| F1_V16
F1_V26 -->|input 0| F1_O17
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe000 + 0 | INT2FLOAT | V17 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xe001 + 0 | FLOAT_ADD | V18, V19 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xe002 + 0 | INT2FLOAT | V20 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xe003 + 0 | INT2FLOAT | V21 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xe004 + 0 | INT_ADD | V22, V23 | V5 | true | exact under CFG |
| O6 | B1 | ram:0xe005 + 0 | LOAD | V24, V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0xe006 + 0 | INT2FLOAT | V6 | V7 | true | exact under CFG |
| O8 | B1 | ram:0xe007 + 0 | INT_ADD | V22, V25 | V8 | true | exact under CFG |
| O9 | B1 | ram:0xe008 + 0 | LOAD | V24, V8 | V9 | true | exact under CFG |
| O10 | B1 | ram:0xe009 + 0 | INT2FLOAT | V9 | V10 | true | exact under CFG |
| O11 | B1 | ram:0xe00a + 0 | FLOAT_ADD | V2, V1 | V11 | true | exact under CFG |
| O12 | B1 | ram:0xe00b + 0 | FLOAT_ADD | V11, V3 | V12 | true | exact under CFG |
| O13 | B1 | ram:0xe00c + 0 | FLOAT_ADD | V12, V4 | V13 | true | exact under CFG |
| O14 | B1 | ram:0xe00d + 0 | FLOAT_ADD | V13, V7 | V14 | true | exact under CFG |
| O15 | B1 | ram:0xe00e + 0 | FLOAT_ADD | V14, V10 | V15 | true | exact under CFG |
| O16 | B1 | ram:0xe00f + 0 | COPY | V15 | V16 | true | exact under CFG |
| O17 | B1 | ram:0xe010 + 0 | RETURN | V26 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_10:4 | O1 | — |  | yes |
| V2 | SSA output | u_38:4 | O2 | — |  | yes |
| V3 | SSA output | u_18:4 | O3 | — |  | yes |
| V4 | SSA output | u_20:4 | O4 | — |  | yes |
| V5 | SSA output | u_90:8 | O5 | — |  | yes |
| V6 | SSA output | u_a0:8 | O6 | — |  | yes |
| V7 | SSA output | u_28:4 | O7 | — |  | yes |
| V8 | SSA output | u_98:8 | O8 | — |  | yes |
| V9 | SSA output | u_a8:8 | O9 | — |  | yes |
| V10 | SSA output | u_30:4 | O10 | — |  | yes |
| V11 | SSA output | u_40:4 | O11 | — |  | yes |
| V12 | SSA output | u_48:4 | O12 | — |  | yes |
| V13 | SSA output | u_50:4 | O13 | — |  | yes |
| V14 | SSA output | u_58:4 | O14 | — |  | yes |
| V15 | SSA output | u_60:4 | O15 | — |  | yes |
| V16 | SSA output | XMM0 | O16 | — |  | yes |
| V17 | local entry | RCX | — | — |  | yes |
| V18 | local entry | XMM1 | — | — |  | yes |
| V19 | constant | 0x0:4 | — | 0x0 |  | yes |
| V20 | local entry | R8 | — | — |  | yes |
| V21 | local entry | R9 | — | — |  | yes |
| V22 | local entry | register:0x20:8 | — | — |  | yes |
| V23 | constant | 0x28:8 | — | 0x28 |  | yes |
| V24 | constant | 0x1:8 | — | 0x1 |  | yes |
| V25 | constant | 0x30:8 | — | 0x30 |  | yes |
| V26 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

| Storage | Operation | Input ordinal |
|---|---:|---:|
| RCX | O1 | 0 |
| XMM1 | O2 | 0 |
| R8 | O3 | 0 |
| R9 | O4 | 0 |
| register:0x20:8 | O5 | 0 |
| register:0x20:8 | O6 | 1 |
| register:0x20:8 | O7 | 0 |
| register:0x20:8 | O8 | 0 |
| register:0x20:8 | O9 | 1 |
| register:0x20:8 | O10 | 0 |
| XMM1 | O11 | 0 |
| RCX | O11 | 1 |
| XMM1 | O12 | 0 |
| RCX | O12 | 0 |
| R8 | O12 | 1 |
| XMM1 | O13 | 0 |
| R8 | O13 | 0 |
| RCX | O13 | 0 |
| R9 | O13 | 1 |
| XMM1 | O14 | 0 |
| R8 | O14 | 0 |
| R9 | O14 | 0 |
| RCX | O14 | 0 |
| register:0x20:8 | O14 | 1 |
| XMM1 | O15 | 0 |
| register:0x20:8 | O15 | 0 |
| R8 | O15 | 0 |
| R9 | O15 | 0 |
| RCX | O15 | 0 |
| register:0x20:8 | O15 | 1 |
| XMM1 | O16 | 0 |
| register:0x20:8 | O16 | 0 |
| R8 | O16 | 0 |
| R9 | O16 | 0 |
| RCX | O16 | 0 |

| Input storage | Local read certainty |
|---|---|
| register:0xa:1 | must read |
| register:0xb:1 | must read |
| register:0xc:1 | must read |
| register:0xd:1 | must read |
| register:0xe:1 | must read |
| register:0xf:1 | must read |
| register:0x100:1 | proven no |
| XMM0 | proven no |
| register:0x101:1 | proven no |
| register:0x102:1 | proven no |
| register:0x103:1 | proven no |
| register:0x108:1 | must read |
| XMM1 | must read |
| register:0x109:1 | must read |
| register:0x10a:1 | must read |
| register:0x10b:1 | must read |
| register:0x20:1 | must read |
| register:0x20:8 | must read |
| register:0x21:1 | must read |
| register:0x22:1 | must read |
| register:0x23:1 | must read |
| register:0x24:1 | must read |
| register:0x25:1 | must read |
| register:0x26:1 | must read |
| register:0x27:1 | must read |
| register:0x40:1 | must read |
| R8 | must read |
| register:0x41:1 | must read |
| register:0x42:1 | must read |
| register:0x43:1 | must read |
| register:0x44:1 | must read |
| register:0x45:1 | must read |
| register:0x46:1 | must read |
| register:0x47:1 | must read |
| register:0x48:1 | must read |
| R9 | must read |
| register:0x49:1 | must read |
| register:0x4a:1 | must read |
| register:0x4b:1 | must read |
| register:0x4c:1 | must read |
| register:0x4d:1 | must read |
| register:0x4e:1 | must read |
| register:0x4f:1 | must read |
| register:0x8:1 | must read |
| RCX | must read |
| register:0x9:1 | must read |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O6 | LOAD | V5 | V6 | 8 | none observed | no |
| M2 | O9 | LOAD | V8 | V9 | 8 | M1 | no |

