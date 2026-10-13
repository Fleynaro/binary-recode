# Global DFG Integration Report: MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument

A calls B with six Microsoft x64 fastcall arguments: positions zero through three use registers, argument two is a 32-bit float, and positions four and five use raw SP-relative STORE/LOAD operations.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["fastcall_A<br/>ram:0xd000"])
CALL_F1(["fastcall_B<br/>ram:0xe000"])
CALL_F0 -->|O9 at ram:0xd008 / direct| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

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
| fastcall_A | ram:0xd000 | 2 | 11 | 20 | 1 | 2 | yes |
| fastcall_B | ram:0xe000 | 1 | 17 | 26 | 0 | 2 | yes |

## Query observations

- The four register argument slots resolve to the caller's pre-call writes: RCX, XMM1, R8, and R9.
- Callee stack:0x28 resolves to the caller's outgoing stack:0x20 write after subtracting the 8-byte return address.
- Callee stack:0x30 resolves to the caller's outgoing stack:0x28 write after subtracting the 8-byte return address.
- Argument two retains the raw 32-bit IEEE-754 representation of the float value 2.5.
- The returned XMM0 value crosses the call-effect boundary and reaches a caller-side observation.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results. A raw `LOAD` reads memory contents, so its stack/global bytes do not appear as local entry-storage rows in the input table; the local graph keeps the `LOAD` and its address dependencies, while this query shows the caller-side memory source when it can be proven. Potential stack and global locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| fastcall_A@ram:53248/g:2/call:53256:0 | fastcall_B | `stack:0x28:8` | M1 / fastcall_B O6 LOAD | constant `0x55` | fastcall_A O6 STORE at [RSP + 0x20] | complete |
| fastcall_A@ram:53248/g:2/call:53256:0 | fastcall_B | `stack:0x30:8` | M2 / fastcall_B O9 LOAD | constant `0x66` | fastcall_A O8 STORE at [RSP + 0x28] | complete |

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
    // Keep the callee's XMM0 return observable in the caller continuation.
    volatile float observed_result = fastcall_B(RCX, XMM1, R8, R9, fifth, sixth);
    (void)observed_result;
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
| ram:0xd004 | 0 | INT_ADD | u_80:8 | RSP, 0x20:8 |
| ram:0xd005 | 0 | STORE | — | 0x1:8, u_80:8, 0x55:8 |
| ram:0xd006 | 0 | INT_ADD | u_88:8 | RSP, 0x28:8 |
| ram:0xd007 | 0 | STORE | — | 0x1:8, u_88:8, 0x66:8 |
| ram:0xd008 | 0 | CALL | — | 0xe000:8 |
| ram:0xd009 | 0 | COPY | u_b0:4 | XMM0 |
| ram:0xd00a | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd000 … ram:0xd008\nops=9"]
F0_B2["B2\nram:0xd009 … ram:0xd00a\nops=2"]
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
F0_V1["V1 call effect\nXMM0"]
F0_V2["V2 SSA output\nRCX"]
F0_V3["V3 SSA output\nXMM1"]
F0_V4["V4 SSA output\nR8"]
F0_V5["V5 SSA output\nR9"]
F0_V8["V8 SSA output\nu_b0:4"]
F0_V9["V9 constant\n0x11:8\n0x11"]
F0_V10["V10 constant\n0x40200000:4\n0x40200000"]
F0_V11["V11 constant\n0x33:8\n0x33"]
F0_V12["V12 constant\n0x44:8\n0x44"]
F0_V13["V13 local entry\nRSP"]
F0_V14["V14 constant\n0x20:8\n0x20"]
F0_V15["V15 constant\n0x1:8\n0x1"]
F0_V16["V16 constant\n0x55:8\n0x55"]
F0_V17["V17 constant\n0x28:8\n0x28"]
F0_V18["V18 constant\n0x66:8\n0x66"]
F0_V19["V19 constant\n0xe000:8\n0xe000"]
F0_V20["V20 constant\n0x0:8\n0x0"]
F0_O1["O1 COPY\nB1"]
F0_O2["O2 COPY\nB1"]
F0_O3["O3 COPY\nB1"]
F0_O4["O4 COPY\nB1"]
F0_O5["O5 INT_ADD\nB1"]
F0_O6["O6 STORE\nB1"]
F0_O7["O7 INT_ADD\nB1"]
F0_O8["O8 STORE\nB1"]
F0_O9["O9 CALL\nB1"]
F0_O10["O10 COPY\nB2"]
F0_O11["O11 RETURN\nB2"]
F0_V9 -->|input 0| F0_O1
F0_O1 -->|writes RCX| F0_V2
F0_V10 -->|input 0| F0_O2
F0_O2 -->|writes XMM1| F0_V3
F0_V11 -->|input 0| F0_O3
F0_O3 -->|writes R8| F0_V4
F0_V12 -->|input 0| F0_O4
F0_O4 -->|writes R9| F0_V5
F0_V13 -->|input 0| F0_O5
F0_V14 -->|input 1| F0_O5
F0_V15 -->|input 0| F0_O6
F0_O5 -->|writes u_80:8 / input 1| F0_O6
F0_V16 -->|input 2| F0_O6
F0_V13 -->|input 0| F0_O7
F0_V17 -->|input 1| F0_O7
F0_V15 -->|input 0| F0_O8
F0_O7 -->|writes u_88:8 / input 1| F0_O8
F0_V18 -->|input 2| F0_O8
F0_V19 -->|input 0| F0_O9
F0_V1 -->|input 0| F0_O10
F0_O10 -->|writes u_b0:4| F0_V8
F0_V20 -->|input 0| F0_O11
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd000 + 0 | COPY | V9 | V2 | true | exact under CFG |
| O2 | B1 | ram:0xd001 + 0 | COPY | V10 | V3 | true | exact under CFG |
| O3 | B1 | ram:0xd002 + 0 | COPY | V11 | V4 | true | exact under CFG |
| O4 | B1 | ram:0xd003 + 0 | COPY | V12 | V5 | true | exact under CFG |
| O5 | B1 | ram:0xd004 + 0 | INT_ADD | V13, V14 | V6 | true | exact under CFG |
| O6 | B1 | ram:0xd005 + 0 | STORE | V15, V6, V16 | — | true | exact under CFG |
| O7 | B1 | ram:0xd006 + 0 | INT_ADD | V13, V17 | V7 | true | exact under CFG |
| O8 | B1 | ram:0xd007 + 0 | STORE | V15, V7, V18 | — | true | exact under CFG |
| O9 | B1 | ram:0xd008 + 0 | CALL | V19 | — | true | exact under CFG |
| O10 | B2 | ram:0xd009 + 0 | COPY | V1 | V8 | true | exact under CFG |
| O11 | B2 | ram:0xd00a + 0 | RETURN | V20 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | XMM0 | O9 | — |  | yes |
| V2 | SSA output | RCX | O1 | — |  | yes |
| V3 | SSA output | XMM1 | O2 | — |  | yes |
| V4 | SSA output | R8 | O3 | — |  | yes |
| V5 | SSA output | R9 | O4 | — |  | yes |
| V6 | SSA output | u_80:8 | O5 | — |  | yes |
| V7 | SSA output | u_88:8 | O7 | — |  | yes |
| V8 | SSA output | u_b0:4 | O10 | — |  | yes |
| V9 | constant | 0x11:8 | — | 0x11 |  | yes |
| V10 | constant | 0x40200000:4 | — | 0x40200000 |  | yes |
| V11 | constant | 0x33:8 | — | 0x33 |  | yes |
| V12 | constant | 0x44:8 | — | 0x44 |  | yes |
| V13 | local entry | RSP | — | — |  | yes |
| V14 | constant | 0x20:8 | — | 0x20 |  | yes |
| V15 | constant | 0x1:8 | — | 0x1 |  | yes |
| V16 | constant | 0x55:8 | — | 0x55 |  | yes |
| V17 | constant | 0x28:8 | — | 0x28 |  | yes |
| V18 | constant | 0x66:8 | — | 0x66 |  | yes |
| V19 | constant | 0xe000:8 | — | 0xe000 |  | yes |
| V20 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O5 INT_ADD input[0] | V13 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O6 STORE input[1] | V6 | u_80:8 |
| RSP (register offset 0x20, 8 bytes) | O7 INT_ADD input[0] | V13 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O8 STORE input[1] | V7 | u_88:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |
| R8 (register offset 0x40, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| R9 (register offset 0x48, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| XMM0 (register offset 0x100, 4 bytes) | unknown | Exact range and 4 byte facts agree |
| XMM1 (register offset 0x108, 4 bytes) | proven no | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| fastcall_A@ram:53248/g:2/call:53256:0 | 0 | O9 | V19 | 0xe000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O6 | STORE | V6 | V16 | 8 | none observed | no |
| M2 | O8 | STORE | V7 | V18 | 8 | M1 | no |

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
| ram:0xe004 | 0 | INT_ADD | u_90:8 | RSP, 0x28:8 |
| ram:0xe005 | 0 | LOAD | u_a0:8 | 0x1:8, u_90:8 |
| ram:0xe006 | 0 | INT2FLOAT | u_28:4 | u_a0:8 |
| ram:0xe007 | 0 | INT_ADD | u_98:8 | RSP, 0x30:8 |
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
F1_V22["V22 local entry\nRSP"]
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
| V22 | local entry | RSP | — | — |  | yes |
| V23 | constant | 0x28:8 | — | 0x28 |  | yes |
| V24 | constant | 0x1:8 | — | 0x1 |  | yes |
| V25 | constant | 0x30:8 | — | 0x30 |  | yes |
| V26 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT2FLOAT input[0] | V17 | RCX (register offset 0x8, 8 bytes) |
| XMM1 (register offset 0x108, 4 bytes) | O2 FLOAT_ADD input[0] | V18 | XMM1 (register offset 0x108, 4 bytes) |
| R8 (register offset 0x40, 8 bytes) | O3 INT2FLOAT input[0] | V20 | R8 (register offset 0x40, 8 bytes) |
| R9 (register offset 0x48, 8 bytes) | O4 INT2FLOAT input[0] | V21 | R9 (register offset 0x48, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O5 INT_ADD input[0] | V22 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O6 LOAD input[1] | V5 | u_90:8 |
| RSP (register offset 0x20, 8 bytes) | O7 INT2FLOAT input[0] | V6 | u_a0:8 |
| RSP (register offset 0x20, 8 bytes) | O8 INT_ADD input[0] | V22 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O9 LOAD input[1] | V8 | u_98:8 |
| RSP (register offset 0x20, 8 bytes) | O10 INT2FLOAT input[0] | V9 | u_a8:8 |
| XMM1 (register offset 0x108, 4 bytes) | O11 FLOAT_ADD input[0] | V2 | u_38:4 |
| RCX (register offset 0x8, 8 bytes) | O11 FLOAT_ADD input[1] | V1 | u_10:4 |
| XMM1 (register offset 0x108, 4 bytes) | O12 FLOAT_ADD input[0] | V11 | u_40:4 |
| RCX (register offset 0x8, 8 bytes) | O12 FLOAT_ADD input[0] | V11 | u_40:4 |
| R8 (register offset 0x40, 8 bytes) | O12 FLOAT_ADD input[1] | V3 | u_18:4 |
| XMM1 (register offset 0x108, 4 bytes) | O13 FLOAT_ADD input[0] | V12 | u_48:4 |
| R8 (register offset 0x40, 8 bytes) | O13 FLOAT_ADD input[0] | V12 | u_48:4 |
| RCX (register offset 0x8, 8 bytes) | O13 FLOAT_ADD input[0] | V12 | u_48:4 |
| R9 (register offset 0x48, 8 bytes) | O13 FLOAT_ADD input[1] | V4 | u_20:4 |
| XMM1 (register offset 0x108, 4 bytes) | O14 FLOAT_ADD input[0] | V13 | u_50:4 |
| R8 (register offset 0x40, 8 bytes) | O14 FLOAT_ADD input[0] | V13 | u_50:4 |
| R9 (register offset 0x48, 8 bytes) | O14 FLOAT_ADD input[0] | V13 | u_50:4 |
| RCX (register offset 0x8, 8 bytes) | O14 FLOAT_ADD input[0] | V13 | u_50:4 |
| RSP (register offset 0x20, 8 bytes) | O14 FLOAT_ADD input[1] | V7 | u_28:4 |
| XMM1 (register offset 0x108, 4 bytes) | O15 FLOAT_ADD input[0] | V14 | u_58:4 |
| RSP (register offset 0x20, 8 bytes) | O15 FLOAT_ADD input[0] | V14 | u_58:4 |
| R8 (register offset 0x40, 8 bytes) | O15 FLOAT_ADD input[0] | V14 | u_58:4 |
| R9 (register offset 0x48, 8 bytes) | O15 FLOAT_ADD input[0] | V14 | u_58:4 |
| RCX (register offset 0x8, 8 bytes) | O15 FLOAT_ADD input[0] | V14 | u_58:4 |
| RSP (register offset 0x20, 8 bytes) | O15 FLOAT_ADD input[1] | V10 | u_30:4 |
| XMM1 (register offset 0x108, 4 bytes) | O16 COPY input[0] | V15 | u_60:4 |
| RSP (register offset 0x20, 8 bytes) | O16 COPY input[0] | V15 | u_60:4 |
| R8 (register offset 0x40, 8 bytes) | O16 COPY input[0] | V15 | u_60:4 |
| R9 (register offset 0x48, 8 bytes) | O16 COPY input[0] | V15 | u_60:4 |
| RCX (register offset 0x8, 8 bytes) | O16 COPY input[0] | V15 | u_60:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |
| R8 (register offset 0x40, 8 bytes) | must read | Exact range and 8 byte facts agree |
| R9 (register offset 0x48, 8 bytes) | must read | Exact range and 8 byte facts agree |
| XMM0 (register offset 0x100, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| XMM1 (register offset 0x108, 4 bytes) | must read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O6 | LOAD | V5 | V6 | 8 | none observed | no |
| M2 | O9 | LOAD | V8 | V9 | 8 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: fastcall_B / V22 local entry / RSP

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **3**; nodes: **2**; edges: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V13(["fastcall_A / V13 local entry<br/>RSP"])
F1_V22(("fastcall_B / V22 local entry<br/>RSP<br/>[TRAVERSAL ORIGIN]"))
F1_V22 -.->|call input / may| F0_V13
class F1_V22 traversalOrigin;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V22_BACKWARD_NOTE{{"Unresolved remainder: no_caller_for_implicit_entry"}}
F1_V22 -.->|incomplete frontier| F1_V22_BACKWARD_NOTE
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **27**; nodes: **22**; edges: **22**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["fastcall_A / V1 call effect<br/>XMM0<br/>def O9"])
F0_V8(["fastcall_A / V8 SSA output<br/>u_b0:4<br/>def O10"])
F0_O10["fastcall_A / O10 COPY<br/>ram:0xd009<br/>writes u_b0:4<br/>inputs XMM0"]
F1_V5(["fastcall_B / V5 SSA output<br/>u_90:8<br/>def O5"])
F1_V6(["fastcall_B / V6 SSA output<br/>u_a0:8<br/>def O6"])
F1_V7(["fastcall_B / V7 SSA output<br/>u_28:4<br/>def O7"])
F1_V8(["fastcall_B / V8 SSA output<br/>u_98:8<br/>def O8"])
F1_V9(["fastcall_B / V9 SSA output<br/>u_a8:8<br/>def O9"])
F1_V10(["fastcall_B / V10 SSA output<br/>u_30:4<br/>def O10"])
F1_V14(["fastcall_B / V14 SSA output<br/>u_58:4<br/>def O14"])
F1_V15(["fastcall_B / V15 SSA output<br/>u_60:4<br/>def O15"])
F1_V16(["fastcall_B / V16 SSA output<br/>XMM0<br/>def O16"])
F1_V22(("fastcall_B / V22 local entry<br/>RSP<br/>[TRAVERSAL ORIGIN]"))
F1_O5["fastcall_B / O5 INT_ADD<br/>ram:0xe004<br/>writes u_90:8<br/>inputs RSP, 0x28:8"]
F1_O6["fastcall_B / O6 LOAD<br/>ram:0xe005<br/>writes u_a0:8<br/>inputs 0x1:8, u_90:8"]
F1_O7["fastcall_B / O7 INT2FLOAT<br/>ram:0xe006<br/>writes u_28:4<br/>inputs u_a0:8"]
F1_O8["fastcall_B / O8 INT_ADD<br/>ram:0xe007<br/>writes u_98:8<br/>inputs RSP, 0x30:8"]
F1_O9["fastcall_B / O9 LOAD<br/>ram:0xe008<br/>writes u_a8:8<br/>inputs 0x1:8, u_98:8"]
F1_O10["fastcall_B / O10 INT2FLOAT<br/>ram:0xe009<br/>writes u_30:4<br/>inputs u_a8:8"]
F1_O14["fastcall_B / O14 FLOAT_ADD<br/>ram:0xe00d<br/>writes u_58:4<br/>inputs u_50:4, u_28:4"]
F1_O15["fastcall_B / O15 FLOAT_ADD<br/>ram:0xe00e<br/>writes u_60:4<br/>inputs u_58:4, u_30:4"]
F1_O16["fastcall_B / O16 COPY<br/>ram:0xe00f<br/>writes XMM0<br/>inputs u_60:4"]
F0_V1 -->|value / def-use / must| F0_O10
F0_O10 -->|value / def-use / must| F0_V8
F1_V5 -->|address / must| F1_O6
F1_V6 -->|value / def-use / must| F1_O7
F1_V7 -->|value / def-use / must| F1_O14
F1_V8 -->|address / must| F1_O9
F1_V9 -->|value / def-use / must| F1_O10
F1_V10 -->|value / def-use / must| F1_O15
F1_V14 -->|value / def-use / must| F1_O15
F1_V15 -->|value / def-use / must| F1_O16
F1_V16 -.->|call effect / return state / may| F0_V1
F1_V22 -->|value / def-use / must| F1_O5
F1_V22 -->|value / def-use / must| F1_O8
F1_O5 -->|value / def-use / must| F1_V5
F1_O6 -->|value / def-use / must| F1_V6
F1_O7 -->|value / def-use / must| F1_V7
F1_O8 -->|value / def-use / must| F1_V8
F1_O9 -->|value / def-use / must| F1_V9
F1_O10 -->|value / def-use / must| F1_V10
F1_O14 -->|value / def-use / must| F1_V14
F1_O15 -->|value / def-use / must| F1_V15
F1_O16 -->|value / def-use / must| F1_V16
class F1_V22 traversalOrigin;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
```

### Traversal 2: fastcall_B / V18 local entry / XMM1

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **4**; edges: **3**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V3(["fastcall_A / V3 SSA output<br/>XMM1<br/>def O2"])
F0_V10(["fastcall_A / V10 constant<br/>0x40200000:4<br/>0x40200000"])
F0_O2["fastcall_A / O2 COPY<br/>ram:0xd001<br/>writes XMM1<br/>inputs 0x40200000:4"]
F1_V18(("fastcall_B / V18 local entry<br/>XMM1<br/>[TRAVERSAL ORIGIN]"))
F1_V18 -.->|call input / may| F0_V3
F0_O2 -->|value / def-use / must| F0_V10
F0_V3 -->|value / def-use / must| F0_O2
class F1_V18 traversalOrigin;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **23**; nodes: **18**; edges: **17**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["fastcall_A / V1 call effect<br/>XMM0<br/>def O9"])
F0_V8(["fastcall_A / V8 SSA output<br/>u_b0:4<br/>def O10"])
F0_O10["fastcall_A / O10 COPY<br/>ram:0xd009<br/>writes u_b0:4<br/>inputs XMM0"]
F1_V2(["fastcall_B / V2 SSA output<br/>u_38:4<br/>def O2"])
F1_V11(["fastcall_B / V11 SSA output<br/>u_40:4<br/>def O11"])
F1_V12(["fastcall_B / V12 SSA output<br/>u_48:4<br/>def O12"])
F1_V13(["fastcall_B / V13 SSA output<br/>u_50:4<br/>def O13"])
F1_V14(["fastcall_B / V14 SSA output<br/>u_58:4<br/>def O14"])
F1_V15(["fastcall_B / V15 SSA output<br/>u_60:4<br/>def O15"])
F1_V16(["fastcall_B / V16 SSA output<br/>XMM0<br/>def O16"])
F1_V18(("fastcall_B / V18 local entry<br/>XMM1<br/>[TRAVERSAL ORIGIN]"))
F1_O2["fastcall_B / O2 FLOAT_ADD<br/>ram:0xe001<br/>writes u_38:4<br/>inputs XMM1, 0x0:4"]
F1_O11["fastcall_B / O11 FLOAT_ADD<br/>ram:0xe00a<br/>writes u_40:4<br/>inputs u_38:4, u_10:4"]
F1_O12["fastcall_B / O12 FLOAT_ADD<br/>ram:0xe00b<br/>writes u_48:4<br/>inputs u_40:4, u_18:4"]
F1_O13["fastcall_B / O13 FLOAT_ADD<br/>ram:0xe00c<br/>writes u_50:4<br/>inputs u_48:4, u_20:4"]
F1_O14["fastcall_B / O14 FLOAT_ADD<br/>ram:0xe00d<br/>writes u_58:4<br/>inputs u_50:4, u_28:4"]
F1_O15["fastcall_B / O15 FLOAT_ADD<br/>ram:0xe00e<br/>writes u_60:4<br/>inputs u_58:4, u_30:4"]
F1_O16["fastcall_B / O16 COPY<br/>ram:0xe00f<br/>writes XMM0<br/>inputs u_60:4"]
F0_V1 -->|value / def-use / must| F0_O10
F0_O10 -->|value / def-use / must| F0_V8
F1_V2 -->|value / def-use / must| F1_O11
F1_V11 -->|value / def-use / must| F1_O12
F1_V12 -->|value / def-use / must| F1_O13
F1_V13 -->|value / def-use / must| F1_O14
F1_V14 -->|value / def-use / must| F1_O15
F1_V15 -->|value / def-use / must| F1_O16
F1_V16 -.->|call effect / return state / may| F0_V1
F1_V18 -->|value / def-use / must| F1_O2
F1_O2 -->|value / def-use / must| F1_V2
F1_O11 -->|value / def-use / must| F1_V11
F1_O12 -->|value / def-use / must| F1_V12
F1_O13 -->|value / def-use / must| F1_V13
F1_O14 -->|value / def-use / must| F1_V14
F1_O15 -->|value / def-use / must| F1_V15
F1_O16 -->|value / def-use / must| F1_V16
class F1_V18 traversalOrigin;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
```

