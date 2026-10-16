# Global DFG Integration Report: MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument

A calls B with six Microsoft x64 fastcall arguments: positions zero through three use registers, argument two is a 32-bit float, and positions four and five use raw SP-relative STORE/LOAD operations.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["fastcall_A<br/>ram:0xd000"])
CALL_F1(["fastcall_B<br/>ram:0xe000"])
CALL_F0 -->|O11 at ram:0xd00a / direct| CALL_F1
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

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| fastcall_A | service default | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| fastcall_B | service default | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| fastcall_A | ram:0xd000 | 2 | 15 | 28 | 1 | 2 | yes |
| fastcall_B | ram:0xe000 | 1 | 20 | 32 | 0 | 2 | yes |

## Query observations

- The four register argument positions resolve from RCX, XMM1, R8, and R9; the callee's RBX read is not bound as a formal argument.
- Callee stack:0x28 resolves to the caller's outgoing stack:0x20 write after subtracting the 8-byte return address.
- Callee stack:0x30 resolves to the caller's outgoing stack:0x28 write after subtracting the 8-byte return address.
- Argument two retains the raw 32-bit IEEE-754 representation of the float value 2.5.
- The returned XMM0 value crosses the call-effect boundary and reaches a caller-side observation.
- The callee writes RDX and the caller reads it after the call, but the configured convention returns no RDX value.
- XMM6 is preserved by Windows x64: even though the fixture callee writes it, the caller's post-call value resolves to its own pre-call definition.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| fastcall_A@ram:53248/g:2/call:53258:0 | fastcall_B | `stack:0x28:8` | M1 / fastcall_B O7 LOAD | constant `0x55` | fastcall_A O8 STORE at [RSP + 0x20] | complete |
| fastcall_A@ram:53248/g:2/call:53258:0 | fastcall_B | `stack:0x30:8` | M2 / fastcall_B O10 LOAD | constant `0x66` | fastcall_A O10 STORE at [RSP + 0x28] | complete |
| fastcall_A@ram:53248/g:2/call:53258:0 | fastcall_B | `RBX` | No direct callee LOAD supplied | unknown (`register:0x18:8`): target calling convention does not assign this storage to an argument when `target(fastcall_B@ram:57344)` | No exact caller STORE in query provenance | partial (`storage_not_an_argument_for_calling_convention`) |

## Function fastcall_A

Entry: ram:0xd000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
float __fastcall fastcall_B(uint64_t first, float second, uint64_t third,
                                uint64_t fourth, uint64_t fifth, uint64_t sixth);

extern uint64_t RCX;
extern uint64_t RBX;
extern uint64_t RDX;
extern float XMM1;
extern __m128 XMM6_vector;
extern uint64_t R8;
extern uint64_t R9;

void __fastcall fastcall_A(void) {
    // Low P-code places logical positions zero through three into RCX, XMM1, R8, and R9.
    RCX = 0x11U;
    XMM1 = 2.5f;
    R8 = 0x33U;
    R9 = 0x44U;
    RBX = 0xb0U; // The callee's body reads this, but the selected ABI does not assign it as an argument.
    XMM6_vector = (__m128){0x1234U};

    // Positions four and five are written by stores whose addresses are derived from the pre-call stack pointer.
    uint64_t fifth = 0x55U;
    uint64_t sixth = 0x66U;
    // Keep the callee's XMM0 return observable in the caller continuation.
    volatile float observed_result = fastcall_B(RCX, XMM1, R8, R9, fifth, sixth);
    (void)observed_result;
    volatile uint64_t ignored_nonreturn_register = RDX;
    (void)ignored_nonreturn_register;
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
| ram:0xd004 | 0 | COPY | RBX | 0xb0:8 |
| ram:0xd005 | 0 | COPY | XMM6 | 0x1234:16 |
| ram:0xd006 | 0 | INT_ADD | u_80:8 | RSP, 0x20:8 |
| ram:0xd007 | 0 | STORE | — | 0x1:8, u_80:8, 0x55:8 |
| ram:0xd008 | 0 | INT_ADD | u_88:8 | RSP, 0x28:8 |
| ram:0xd009 | 0 | STORE | — | 0x1:8, u_88:8, 0x66:8 |
| ram:0xd00a | 0 | CALL | — | 0xe000:8 |
| ram:0xd00b | 0 | COPY | u_b0:4 | XMM0 |
| ram:0xd00c | 0 | COPY | u_c0:8 | RDX |
| ram:0xd00d | 0 | COPY | u_c8:16 | XMM6 |
| ram:0xd00e | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd000 … ram:0xd00a\nops=11"]
F0_B2["B2\nram:0xd00b … ram:0xd00e\nops=4"]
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
F0_V1["V1 call effect\nRDX"]
F0_V2["V2 call effect\nXMM0"]
F0_V3["V3 call effect\nXMM6"]
F0_V4["V4 SSA output\nRCX"]
F0_V5["V5 SSA output\nXMM1"]
F0_V6["V6 SSA output\nR8"]
F0_V7["V7 SSA output\nR9"]
F0_V8["V8 SSA output\nRBX"]
F0_V9["V9 SSA output\nXMM6"]
F0_V12["V12 SSA output\nu_b0:4"]
F0_V13["V13 SSA output\nu_c0:8"]
F0_V14["V14 SSA output\nu_c8:16"]
F0_V15["V15 constant\n0x11:8\n0x11"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x40200000:4\n0x40200000"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0x33:8\n0x33"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x44:8\n0x44"]
class F0_V18 constantValue;
F0_V19["V19 constant\n0xb0:8\n0xb0"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0x1234:16\n0x1234"]
class F0_V20 constantValue;
F0_V21["V21 local entry\nRSP"]
class F0_V21 entryPoint;
F0_V22["V22 constant\n0x20:8\n0x20"]
class F0_V22 constantValue;
F0_V23["V23 constant\n0x1:8\n0x1"]
class F0_V23 constantValue;
F0_V24["V24 constant\n0x55:8\n0x55"]
class F0_V24 constantValue;
F0_V25["V25 constant\n0x28:8\n0x28"]
class F0_V25 constantValue;
F0_V26["V26 constant\n0x66:8\n0x66"]
class F0_V26 constantValue;
F0_V27["V27 constant\n0xe000:8\n0xe000"]
class F0_V27 constantValue;
F0_V28["V28 constant\n0x0:8\n0x0"]
class F0_V28 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 COPY\nB1"]
F0_O3["O3 COPY\nB1"]
F0_O4["O4 COPY\nB1"]
F0_O5["O5 COPY\nB1"]
F0_O6["O6 COPY\nB1"]
F0_O7["O7 INT_ADD\nB1"]
F0_O8["O8 STORE\nB1"]
class F0_O8 loadStoreOperation;
F0_O9["O9 INT_ADD\nB1"]
F0_O10["O10 STORE\nB1"]
class F0_O10 loadStoreOperation;
F0_O11["O11 CALL\nB1"]
F0_O12["O12 COPY\nB2"]
F0_O13["O13 COPY\nB2"]
F0_O14["O14 COPY\nB2"]
F0_O15["O15 RETURN\nB2"]
F0_V15 -->|input 0| F0_O1
F0_O1 -->|writes RCX| F0_V4
F0_V16 -->|input 0| F0_O2
F0_O2 -->|writes XMM1| F0_V5
F0_V17 -->|input 0| F0_O3
F0_O3 -->|writes R8| F0_V6
F0_V18 -->|input 0| F0_O4
F0_O4 -->|writes R9| F0_V7
F0_V19 -->|input 0| F0_O5
F0_O5 -->|writes RBX| F0_V8
F0_V20 -->|input 0| F0_O6
F0_O6 -->|writes XMM6| F0_V9
F0_V21 -->|input 0| F0_O7
F0_V22 -->|input 1| F0_O7
F0_V23 -->|input 0| F0_O8
F0_O7 -->|writes u_80:8 / input 1| F0_O8
F0_V24 -->|input 2| F0_O8
F0_V21 -->|input 0| F0_O9
F0_V25 -->|input 1| F0_O9
F0_V23 -->|input 0| F0_O10
F0_O9 -->|writes u_88:8 / input 1| F0_O10
F0_V26 -->|input 2| F0_O10
F0_V27 -->|input 0| F0_O11
F0_V2 -->|input 0| F0_O12
F0_O12 -->|writes u_b0:4| F0_V12
F0_V1 -->|input 0| F0_O13
F0_O13 -->|writes u_c0:8| F0_V13
F0_V3 -->|input 0| F0_O14
F0_O14 -->|writes u_c8:16| F0_V14
F0_V28 -->|input 0| F0_O15
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd000 + 0 | COPY | V15 | V4 | true | exact under CFG |
| O2 | B1 | ram:0xd001 + 0 | COPY | V16 | V5 | true | exact under CFG |
| O3 | B1 | ram:0xd002 + 0 | COPY | V17 | V6 | true | exact under CFG |
| O4 | B1 | ram:0xd003 + 0 | COPY | V18 | V7 | true | exact under CFG |
| O5 | B1 | ram:0xd004 + 0 | COPY | V19 | V8 | true | exact under CFG |
| O6 | B1 | ram:0xd005 + 0 | COPY | V20 | V9 | true | exact under CFG |
| O7 | B1 | ram:0xd006 + 0 | INT_ADD | V21, V22 | V10 | true | exact under CFG |
| O8 | B1 | ram:0xd007 + 0 | STORE | V23, V10, V24 | — | true | exact under CFG |
| O9 | B1 | ram:0xd008 + 0 | INT_ADD | V21, V25 | V11 | true | exact under CFG |
| O10 | B1 | ram:0xd009 + 0 | STORE | V23, V11, V26 | — | true | exact under CFG |
| O11 | B1 | ram:0xd00a + 0 | CALL | V27 | — | true | exact under CFG |
| O12 | B2 | ram:0xd00b + 0 | COPY | V2 | V12 | true | exact under CFG |
| O13 | B2 | ram:0xd00c + 0 | COPY | V1 | V13 | true | exact under CFG |
| O14 | B2 | ram:0xd00d + 0 | COPY | V3 | V14 | true | exact under CFG |
| O15 | B2 | ram:0xd00e + 0 | RETURN | V28 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RDX | O11 | — |  | yes |
| V2 | call effect | XMM0 | O11 | — |  | yes |
| V3 | call effect | XMM6 | O11 | — |  | yes |
| V4 | SSA output | RCX | O1 | — |  | yes |
| V5 | SSA output | XMM1 | O2 | — |  | yes |
| V6 | SSA output | R8 | O3 | — |  | yes |
| V7 | SSA output | R9 | O4 | — |  | yes |
| V8 | SSA output | RBX | O5 | — |  | yes |
| V9 | SSA output | XMM6 | O6 | — |  | yes |
| V10 | SSA output | u_80:8 | O7 | — |  | yes |
| V11 | SSA output | u_88:8 | O9 | — |  | yes |
| V12 | SSA output | u_b0:4 | O12 | — |  | yes |
| V13 | SSA output | u_c0:8 | O13 | — |  | yes |
| V14 | SSA output | u_c8:16 | O14 | — |  | yes |
| V15 | constant | 0x11:8 | — | 0x11 |  | yes |
| V16 | constant | 0x40200000:4 | — | 0x40200000 |  | yes |
| V17 | constant | 0x33:8 | — | 0x33 |  | yes |
| V18 | constant | 0x44:8 | — | 0x44 |  | yes |
| V19 | constant | 0xb0:8 | — | 0xb0 |  | yes |
| V20 | constant | 0x1234:16 | — | 0x1234 |  | yes |
| V21 | local entry | RSP | — | — |  | yes |
| V22 | constant | 0x20:8 | — | 0x20 |  | yes |
| V23 | constant | 0x1:8 | — | 0x1 |  | yes |
| V24 | constant | 0x55:8 | — | 0x55 |  | yes |
| V25 | constant | 0x28:8 | — | 0x28 |  | yes |
| V26 | constant | 0x66:8 | — | 0x66 |  | yes |
| V27 | constant | 0xe000:8 | — | 0xe000 |  | yes |
| V28 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O7 INT_ADD input[0] | V21 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O8 STORE input[1] | V10 | u_80:8 |
| RSP (register offset 0x20, 8 bytes) | O9 INT_ADD input[0] | V21 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O10 STORE input[1] | V11 | u_88:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | unknown | Exact range and 8 byte facts agree |
| RBX (register offset 0x18, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |
| R8 (register offset 0x40, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| R9 (register offset 0x48, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| XMM0 (register offset 0x100, 4 bytes) | unknown | Exact range and 4 byte facts agree |
| XMM1 (register offset 0x108, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| XMM6 slice at byte +0 (register offset 0x130, 8 bytes) | proven no | 8 adjacent byte-level facts |
| XMM6 (register offset 0x130, 16 bytes) | proven no | Exact tracked range |
| XMM6 slice at byte +8 (register offset 0x138, 8 bytes) | proven no | 8 adjacent byte-level facts |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| fastcall_A@ram:53248/g:2/call:53258:0 | 0 | O11 | V27 | 0xe000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O8 | STORE | V10 | V24 | 8 | none observed | no |
| M2 | O10 | STORE | V11 | V26 | 8 | M1 | no |

## Function fastcall_B

Entry: ram:0xe000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
float __fastcall fastcall_B(uint64_t first, float second, uint64_t third,
                                uint64_t fourth, uint64_t fifth, uint64_t sixth) {
    extern uint64_t RBX;
    extern uint64_t RDX;
    extern __m128 XMM6_vector;
    // The second position arrives as a 32-bit float in XMM1; integer positions are converted only to show their flow.
    // At callee entry, the pushed return address places fifth and sixth at [RSP + 0x28] and [RSP + 0x30].
    (void)RBX; // Reading an unassigned register remains an unresolved machine-state observation.
    RDX = 0xdeadU; // RDX is volatile, but this calling convention has no RDX return slot.
    XMM6_vector = (__m128){0xdeadbeefU}; // XMM6 is preserved, so the caller retains its pre-call state.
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
| ram:0xe004 | 0 | COPY | u_b8:8 | RBX |
| ram:0xe005 | 0 | INT_ADD | u_90:8 | RSP, 0x28:8 |
| ram:0xe006 | 0 | LOAD | u_a0:8 | 0x1:8, u_90:8 |
| ram:0xe007 | 0 | INT2FLOAT | u_28:4 | u_a0:8 |
| ram:0xe008 | 0 | INT_ADD | u_98:8 | RSP, 0x30:8 |
| ram:0xe009 | 0 | LOAD | u_a8:8 | 0x1:8, u_98:8 |
| ram:0xe00a | 0 | INT2FLOAT | u_30:4 | u_a8:8 |
| ram:0xe00b | 0 | FLOAT_ADD | u_40:4 | u_38:4, u_10:4 |
| ram:0xe00c | 0 | FLOAT_ADD | u_48:4 | u_40:4, u_18:4 |
| ram:0xe00d | 0 | FLOAT_ADD | u_50:4 | u_48:4, u_20:4 |
| ram:0xe00e | 0 | FLOAT_ADD | u_58:4 | u_50:4, u_28:4 |
| ram:0xe00f | 0 | FLOAT_ADD | u_60:4 | u_58:4, u_30:4 |
| ram:0xe010 | 0 | COPY | XMM0 | u_60:4 |
| ram:0xe011 | 0 | COPY | RDX | 0xdead:8 |
| ram:0xe012 | 0 | COPY | XMM6 | 0xdeadbeef:16 |
| ram:0xe013 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xe000 … ram:0xe013\nops=20"]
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
F1_V5["V5 SSA output\nu_b8:8"]
F1_V17["V17 SSA output\nXMM0"]
F1_V18["V18 SSA output\nRDX"]
F1_V19["V19 SSA output\nXMM6"]
F1_V20["V20 local entry\nRCX"]
class F1_V20 entryPoint;
F1_V21["V21 local entry\nXMM1"]
class F1_V21 entryPoint;
F1_V22["V22 constant\n0x0:4\n0x0"]
class F1_V22 constantValue;
F1_V23["V23 local entry\nR8"]
class F1_V23 entryPoint;
F1_V24["V24 local entry\nR9"]
class F1_V24 entryPoint;
F1_V25["V25 local entry\nRBX"]
class F1_V25 entryPoint;
F1_V26["V26 local entry\nRSP"]
class F1_V26 entryPoint;
F1_V27["V27 constant\n0x28:8\n0x28"]
class F1_V27 constantValue;
F1_V28["V28 constant\n0x1:8\n0x1"]
class F1_V28 constantValue;
F1_V29["V29 constant\n0x30:8\n0x30"]
class F1_V29 constantValue;
F1_V30["V30 constant\n0xdead:8\n0xdead"]
class F1_V30 constantValue;
F1_V31["V31 constant\n0xdeadbeef:16\n0xdeadbeef"]
class F1_V31 constantValue;
F1_V32["V32 constant\n0x0:8\n0x0"]
class F1_V32 constantValue;
F1_O1["O1 INT2FLOAT\nB1"]
F1_O2["O2 FLOAT_ADD\nB1"]
F1_O3["O3 INT2FLOAT\nB1"]
F1_O4["O4 INT2FLOAT\nB1"]
F1_O5["O5 COPY\nB1"]
F1_O6["O6 INT_ADD\nB1"]
F1_O7["O7 LOAD\nB1"]
class F1_O7 loadStoreOperation;
F1_O8["O8 INT2FLOAT\nB1"]
F1_O9["O9 INT_ADD\nB1"]
F1_O10["O10 LOAD\nB1"]
class F1_O10 loadStoreOperation;
F1_O11["O11 INT2FLOAT\nB1"]
F1_O12["O12 FLOAT_ADD\nB1"]
F1_O13["O13 FLOAT_ADD\nB1"]
F1_O14["O14 FLOAT_ADD\nB1"]
F1_O15["O15 FLOAT_ADD\nB1"]
F1_O16["O16 FLOAT_ADD\nB1"]
F1_O17["O17 COPY\nB1"]
F1_O18["O18 COPY\nB1"]
F1_O19["O19 COPY\nB1"]
F1_O20["O20 RETURN\nB1"]
F1_V20 -->|input 0| F1_O1
F1_V21 -->|input 0| F1_O2
F1_V22 -->|input 1| F1_O2
F1_V23 -->|input 0| F1_O3
F1_V24 -->|input 0| F1_O4
F1_V25 -->|input 0| F1_O5
F1_O5 -->|writes u_b8:8| F1_V5
F1_V26 -->|input 0| F1_O6
F1_V27 -->|input 1| F1_O6
F1_V28 -->|input 0| F1_O7
F1_O6 -->|writes u_90:8 / input 1| F1_O7
F1_O7 -->|writes u_a0:8 / input 0| F1_O8
F1_V26 -->|input 0| F1_O9
F1_V29 -->|input 1| F1_O9
F1_V28 -->|input 0| F1_O10
F1_O9 -->|writes u_98:8 / input 1| F1_O10
F1_O10 -->|writes u_a8:8 / input 0| F1_O11
F1_O2 -->|writes u_38:4 / input 0| F1_O12
F1_O1 -->|writes u_10:4 / input 1| F1_O12
F1_O12 -->|writes u_40:4 / input 0| F1_O13
F1_O3 -->|writes u_18:4 / input 1| F1_O13
F1_O13 -->|writes u_48:4 / input 0| F1_O14
F1_O4 -->|writes u_20:4 / input 1| F1_O14
F1_O14 -->|writes u_50:4 / input 0| F1_O15
F1_O8 -->|writes u_28:4 / input 1| F1_O15
F1_O15 -->|writes u_58:4 / input 0| F1_O16
F1_O11 -->|writes u_30:4 / input 1| F1_O16
F1_O16 -->|writes u_60:4 / input 0| F1_O17
F1_O17 -->|writes XMM0| F1_V17
F1_V30 -->|input 0| F1_O18
F1_O18 -->|writes RDX| F1_V18
F1_V31 -->|input 0| F1_O19
F1_O19 -->|writes XMM6| F1_V19
F1_V32 -->|input 0| F1_O20
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xe000 + 0 | INT2FLOAT | V20 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xe001 + 0 | FLOAT_ADD | V21, V22 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xe002 + 0 | INT2FLOAT | V23 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xe003 + 0 | INT2FLOAT | V24 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xe004 + 0 | COPY | V25 | V5 | true | exact under CFG |
| O6 | B1 | ram:0xe005 + 0 | INT_ADD | V26, V27 | V6 | true | exact under CFG |
| O7 | B1 | ram:0xe006 + 0 | LOAD | V28, V6 | V7 | true | exact under CFG |
| O8 | B1 | ram:0xe007 + 0 | INT2FLOAT | V7 | V8 | true | exact under CFG |
| O9 | B1 | ram:0xe008 + 0 | INT_ADD | V26, V29 | V9 | true | exact under CFG |
| O10 | B1 | ram:0xe009 + 0 | LOAD | V28, V9 | V10 | true | exact under CFG |
| O11 | B1 | ram:0xe00a + 0 | INT2FLOAT | V10 | V11 | true | exact under CFG |
| O12 | B1 | ram:0xe00b + 0 | FLOAT_ADD | V2, V1 | V12 | true | exact under CFG |
| O13 | B1 | ram:0xe00c + 0 | FLOAT_ADD | V12, V3 | V13 | true | exact under CFG |
| O14 | B1 | ram:0xe00d + 0 | FLOAT_ADD | V13, V4 | V14 | true | exact under CFG |
| O15 | B1 | ram:0xe00e + 0 | FLOAT_ADD | V14, V8 | V15 | true | exact under CFG |
| O16 | B1 | ram:0xe00f + 0 | FLOAT_ADD | V15, V11 | V16 | true | exact under CFG |
| O17 | B1 | ram:0xe010 + 0 | COPY | V16 | V17 | true | exact under CFG |
| O18 | B1 | ram:0xe011 + 0 | COPY | V30 | V18 | true | exact under CFG |
| O19 | B1 | ram:0xe012 + 0 | COPY | V31 | V19 | true | exact under CFG |
| O20 | B1 | ram:0xe013 + 0 | RETURN | V32 | — | true | exact under CFG |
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
| V5 | SSA output | u_b8:8 | O5 | — |  | yes |
| V6 | SSA output | u_90:8 | O6 | — |  | yes |
| V7 | SSA output | u_a0:8 | O7 | — |  | yes |
| V8 | SSA output | u_28:4 | O8 | — |  | yes |
| V9 | SSA output | u_98:8 | O9 | — |  | yes |
| V10 | SSA output | u_a8:8 | O10 | — |  | yes |
| V11 | SSA output | u_30:4 | O11 | — |  | yes |
| V12 | SSA output | u_40:4 | O12 | — |  | yes |
| V13 | SSA output | u_48:4 | O13 | — |  | yes |
| V14 | SSA output | u_50:4 | O14 | — |  | yes |
| V15 | SSA output | u_58:4 | O15 | — |  | yes |
| V16 | SSA output | u_60:4 | O16 | — |  | yes |
| V17 | SSA output | XMM0 | O17 | — |  | yes |
| V18 | SSA output | RDX | O18 | — |  | yes |
| V19 | SSA output | XMM6 | O19 | — |  | yes |
| V20 | local entry | RCX | — | — |  | yes |
| V21 | local entry | XMM1 | — | — |  | yes |
| V22 | constant | 0x0:4 | — | 0x0 |  | yes |
| V23 | local entry | R8 | — | — |  | yes |
| V24 | local entry | R9 | — | — |  | yes |
| V25 | local entry | RBX | — | — |  | yes |
| V26 | local entry | RSP | — | — |  | yes |
| V27 | constant | 0x28:8 | — | 0x28 |  | yes |
| V28 | constant | 0x1:8 | — | 0x1 |  | yes |
| V29 | constant | 0x30:8 | — | 0x30 |  | yes |
| V30 | constant | 0xdead:8 | — | 0xdead |  | yes |
| V31 | constant | 0xdeadbeef:16 | — | 0xdeadbeef |  | yes |
| V32 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT2FLOAT input[0] | V20 | RCX (register offset 0x8, 8 bytes) |
| XMM1 (register offset 0x108, 4 bytes) | O2 FLOAT_ADD input[0] | V21 | XMM1 (register offset 0x108, 4 bytes) |
| R8 (register offset 0x40, 8 bytes) | O3 INT2FLOAT input[0] | V23 | R8 (register offset 0x40, 8 bytes) |
| R9 (register offset 0x48, 8 bytes) | O4 INT2FLOAT input[0] | V24 | R9 (register offset 0x48, 8 bytes) |
| RBX (register offset 0x18, 8 bytes) | O5 COPY input[0] | V25 | RBX (register offset 0x18, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O6 INT_ADD input[0] | V26 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O7 LOAD input[1] | V6 | u_90:8 |
| RSP (register offset 0x20, 8 bytes) | O8 INT2FLOAT input[0] | V7 | u_a0:8 |
| RSP (register offset 0x20, 8 bytes) | O9 INT_ADD input[0] | V26 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O10 LOAD input[1] | V9 | u_98:8 |
| RSP (register offset 0x20, 8 bytes) | O11 INT2FLOAT input[0] | V10 | u_a8:8 |
| XMM1 (register offset 0x108, 4 bytes) | O12 FLOAT_ADD input[0] | V2 | u_38:4 |
| RCX (register offset 0x8, 8 bytes) | O12 FLOAT_ADD input[1] | V1 | u_10:4 |
| XMM1 (register offset 0x108, 4 bytes) | O13 FLOAT_ADD input[0] | V12 | u_40:4 |
| RCX (register offset 0x8, 8 bytes) | O13 FLOAT_ADD input[0] | V12 | u_40:4 |
| R8 (register offset 0x40, 8 bytes) | O13 FLOAT_ADD input[1] | V3 | u_18:4 |
| XMM1 (register offset 0x108, 4 bytes) | O14 FLOAT_ADD input[0] | V13 | u_48:4 |
| R8 (register offset 0x40, 8 bytes) | O14 FLOAT_ADD input[0] | V13 | u_48:4 |
| RCX (register offset 0x8, 8 bytes) | O14 FLOAT_ADD input[0] | V13 | u_48:4 |
| R9 (register offset 0x48, 8 bytes) | O14 FLOAT_ADD input[1] | V4 | u_20:4 |
| XMM1 (register offset 0x108, 4 bytes) | O15 FLOAT_ADD input[0] | V14 | u_50:4 |
| R8 (register offset 0x40, 8 bytes) | O15 FLOAT_ADD input[0] | V14 | u_50:4 |
| R9 (register offset 0x48, 8 bytes) | O15 FLOAT_ADD input[0] | V14 | u_50:4 |
| RCX (register offset 0x8, 8 bytes) | O15 FLOAT_ADD input[0] | V14 | u_50:4 |
| RSP (register offset 0x20, 8 bytes) | O15 FLOAT_ADD input[1] | V8 | u_28:4 |
| XMM1 (register offset 0x108, 4 bytes) | O16 FLOAT_ADD input[0] | V15 | u_58:4 |
| RSP (register offset 0x20, 8 bytes) | O16 FLOAT_ADD input[0] | V15 | u_58:4 |
| R8 (register offset 0x40, 8 bytes) | O16 FLOAT_ADD input[0] | V15 | u_58:4 |
| R9 (register offset 0x48, 8 bytes) | O16 FLOAT_ADD input[0] | V15 | u_58:4 |
| RCX (register offset 0x8, 8 bytes) | O16 FLOAT_ADD input[0] | V15 | u_58:4 |
| RSP (register offset 0x20, 8 bytes) | O16 FLOAT_ADD input[1] | V11 | u_30:4 |
| XMM1 (register offset 0x108, 4 bytes) | O17 COPY input[0] | V16 | u_60:4 |
| RSP (register offset 0x20, 8 bytes) | O17 COPY input[0] | V16 | u_60:4 |
| R8 (register offset 0x40, 8 bytes) | O17 COPY input[0] | V16 | u_60:4 |
| R9 (register offset 0x48, 8 bytes) | O17 COPY input[0] | V16 | u_60:4 |
| RCX (register offset 0x8, 8 bytes) | O17 COPY input[0] | V16 | u_60:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RBX (register offset 0x18, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |
| R8 (register offset 0x40, 8 bytes) | must read | Exact range and 8 byte facts agree |
| R9 (register offset 0x48, 8 bytes) | must read | Exact range and 8 byte facts agree |
| XMM0 (register offset 0x100, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| XMM1 (register offset 0x108, 4 bytes) | must read | Exact range and 4 byte facts agree |
| XMM6 slice at byte +0 (register offset 0x130, 8 bytes) | proven no | 8 adjacent byte-level facts |
| XMM6 (register offset 0x130, 16 bytes) | proven no | Exact tracked range |
| XMM6 slice at byte +8 (register offset 0x138, 8 bytes) | proven no | 8 adjacent byte-level facts |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O7 | LOAD | V6 | V7 | 8 | none observed | no |
| M2 | O10 | LOAD | V9 | V10 | 8 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: fastcall_B / V26 local entry / RSP

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V26(("fastcall_B / V26 local entry<br/>RSP<br/>[TRAVERSAL ORIGIN]"))
class F1_V26 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V26_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: fastcall_B / V26 local entry<br/>RSP<br/>guard: unknown<br/>certainty: unknown"}}
F1_V26 -.->|incomplete frontier| F1_V26_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V26_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **26**; nodes: **22**; edges: **22**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["fastcall_A / V2 call effect<br/>XMM0<br/>def O11"])
F0_V12(["fastcall_A / V12 SSA output<br/>u_b0:4<br/>def O12"])
F0_O12["fastcall_A / O12 COPY<br/>ram:0xd00b<br/>writes u_b0:4<br/>inputs XMM0"]
F1_V6(["fastcall_B / V6 SSA output<br/>u_90:8<br/>def O6"])
F1_V7(["fastcall_B / V7 SSA output<br/>u_a0:8<br/>def O7"])
F1_V8(["fastcall_B / V8 SSA output<br/>u_28:4<br/>def O8"])
F1_V9(["fastcall_B / V9 SSA output<br/>u_98:8<br/>def O9"])
F1_V10(["fastcall_B / V10 SSA output<br/>u_a8:8<br/>def O10"])
F1_V11(["fastcall_B / V11 SSA output<br/>u_30:4<br/>def O11"])
F1_V15(["fastcall_B / V15 SSA output<br/>u_58:4<br/>def O15"])
F1_V16(["fastcall_B / V16 SSA output<br/>u_60:4<br/>def O16"])
F1_V17(["fastcall_B / V17 SSA output<br/>XMM0<br/>def O17"])
F1_V26(("fastcall_B / V26 local entry<br/>RSP<br/>[TRAVERSAL ORIGIN]"))
class F1_V26 entryPointOrigin;
F1_O6["fastcall_B / O6 INT_ADD<br/>ram:0xe005<br/>writes u_90:8<br/>inputs RSP, 0x28:8"]
F1_O7["fastcall_B / O7 LOAD<br/>ram:0xe006<br/>writes u_a0:8<br/>inputs 0x1:8, u_90:8"]
class F1_O7 loadStoreOperation;
F1_O8["fastcall_B / O8 INT2FLOAT<br/>ram:0xe007<br/>writes u_28:4<br/>inputs u_a0:8"]
F1_O9["fastcall_B / O9 INT_ADD<br/>ram:0xe008<br/>writes u_98:8<br/>inputs RSP, 0x30:8"]
F1_O10["fastcall_B / O10 LOAD<br/>ram:0xe009<br/>writes u_a8:8<br/>inputs 0x1:8, u_98:8"]
class F1_O10 loadStoreOperation;
F1_O11["fastcall_B / O11 INT2FLOAT<br/>ram:0xe00a<br/>writes u_30:4<br/>inputs u_a8:8"]
F1_O15["fastcall_B / O15 FLOAT_ADD<br/>ram:0xe00e<br/>writes u_58:4<br/>inputs u_50:4, u_28:4"]
F1_O16["fastcall_B / O16 FLOAT_ADD<br/>ram:0xe00f<br/>writes u_60:4<br/>inputs u_58:4, u_30:4"]
F1_O17["fastcall_B / O17 COPY<br/>ram:0xe010<br/>writes XMM0<br/>inputs u_60:4"]
F0_V2 -->|value / def-use / must| F0_O12
F0_O12 -->|value / def-use / must| F0_V12
F1_V6 -->|address / must| F1_O7
F1_V7 -->|value / def-use / must| F1_O8
F1_V8 -->|value / def-use / must| F1_O15
F1_V9 -->|address / must| F1_O10
F1_V10 -->|value / def-use / must| F1_O11
F1_V11 -->|value / def-use / must| F1_O16
F1_V15 -->|value / def-use / must| F1_O16
F1_V16 -->|value / def-use / must| F1_O17
F1_V17 -.->|call effect / return state / may| F0_V2
F1_V26 -->|value / def-use / must| F1_O6
F1_V26 -->|value / def-use / must| F1_O9
F1_O6 -->|value / def-use / must| F1_V6
F1_O7 -->|value / def-use / must| F1_V7
F1_O8 -->|value / def-use / must| F1_V8
F1_O9 -->|value / def-use / must| F1_V9
F1_O10 -->|value / def-use / must| F1_V10
F1_O11 -->|value / def-use / must| F1_V11
F1_O15 -->|value / def-use / must| F1_V15
F1_O16 -->|value / def-use / must| F1_V16
F1_O17 -->|value / def-use / must| F1_V17
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: fastcall_B / V21 local entry / XMM1

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V5(["fastcall_A / V5 SSA output<br/>XMM1<br/>def O2"])
F0_V16(["fastcall_A / V16 constant<br/>0x40200000:4<br/>0x40200000"])
class F0_V16 constantValue;
F0_O2["fastcall_A / O2 COPY<br/>ram:0xd001<br/>writes XMM1<br/>inputs 0x40200000:4"]
F1_V21(("fastcall_B / V21 local entry<br/>XMM1<br/>[TRAVERSAL ORIGIN]"))
class F1_V21 entryPointOrigin;
F1_V21 -.->|call input / may| F0_V5
F0_O2 -->|value / def-use / must| F0_V16
F0_V5 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **22**; nodes: **18**; edges: **17**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["fastcall_A / V2 call effect<br/>XMM0<br/>def O11"])
F0_V12(["fastcall_A / V12 SSA output<br/>u_b0:4<br/>def O12"])
F0_O12["fastcall_A / O12 COPY<br/>ram:0xd00b<br/>writes u_b0:4<br/>inputs XMM0"]
F1_V2(["fastcall_B / V2 SSA output<br/>u_38:4<br/>def O2"])
F1_V12(["fastcall_B / V12 SSA output<br/>u_40:4<br/>def O12"])
F1_V13(["fastcall_B / V13 SSA output<br/>u_48:4<br/>def O13"])
F1_V14(["fastcall_B / V14 SSA output<br/>u_50:4<br/>def O14"])
F1_V15(["fastcall_B / V15 SSA output<br/>u_58:4<br/>def O15"])
F1_V16(["fastcall_B / V16 SSA output<br/>u_60:4<br/>def O16"])
F1_V17(["fastcall_B / V17 SSA output<br/>XMM0<br/>def O17"])
F1_V21(("fastcall_B / V21 local entry<br/>XMM1<br/>[TRAVERSAL ORIGIN]"))
class F1_V21 entryPointOrigin;
F1_O2["fastcall_B / O2 FLOAT_ADD<br/>ram:0xe001<br/>writes u_38:4<br/>inputs XMM1, 0x0:4"]
F1_O12["fastcall_B / O12 FLOAT_ADD<br/>ram:0xe00b<br/>writes u_40:4<br/>inputs u_38:4, u_10:4"]
F1_O13["fastcall_B / O13 FLOAT_ADD<br/>ram:0xe00c<br/>writes u_48:4<br/>inputs u_40:4, u_18:4"]
F1_O14["fastcall_B / O14 FLOAT_ADD<br/>ram:0xe00d<br/>writes u_50:4<br/>inputs u_48:4, u_20:4"]
F1_O15["fastcall_B / O15 FLOAT_ADD<br/>ram:0xe00e<br/>writes u_58:4<br/>inputs u_50:4, u_28:4"]
F1_O16["fastcall_B / O16 FLOAT_ADD<br/>ram:0xe00f<br/>writes u_60:4<br/>inputs u_58:4, u_30:4"]
F1_O17["fastcall_B / O17 COPY<br/>ram:0xe010<br/>writes XMM0<br/>inputs u_60:4"]
F0_V2 -->|value / def-use / must| F0_O12
F0_O12 -->|value / def-use / must| F0_V12
F1_V2 -->|value / def-use / must| F1_O12
F1_V12 -->|value / def-use / must| F1_O13
F1_V13 -->|value / def-use / must| F1_O14
F1_V14 -->|value / def-use / must| F1_O15
F1_V15 -->|value / def-use / must| F1_O16
F1_V16 -->|value / def-use / must| F1_O17
F1_V17 -.->|call effect / return state / may| F0_V2
F1_V21 -->|value / def-use / must| F1_O2
F1_O2 -->|value / def-use / must| F1_V2
F1_O12 -->|value / def-use / must| F1_V12
F1_O13 -->|value / def-use / must| F1_V13
F1_O14 -->|value / def-use / must| F1_V14
F1_O15 -->|value / def-use / must| F1_V15
F1_O16 -->|value / def-use / must| F1_V16
F1_O17 -->|value / def-use / must| F1_V17
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 3: fastcall_B / V25 local entry / RBX

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **2**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V25(("fastcall_B / V25 local entry<br/>RBX<br/>[TRAVERSAL ORIGIN]"))
class F1_V25 entryPointOrigin;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V25_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>node: fastcall_B / V25 local entry<br/>RBX<br/>guard: unknown<br/>certainty: unknown"}}
F1_V25 -.->|incomplete frontier| F1_V25_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V25_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **7**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V5(["fastcall_B / V5 SSA output<br/>u_b8:8<br/>def O5"])
F1_V25(("fastcall_B / V25 local entry<br/>RBX<br/>[TRAVERSAL ORIGIN]"))
class F1_V25 entryPointOrigin;
F1_O5["fastcall_B / O5 COPY<br/>ram:0xe004<br/>writes u_b8:8<br/>inputs RBX"]
F1_V25 -->|value / def-use / must| F1_O5
F1_O5 -->|value / def-use / must| F1_V5
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 4: fastcall_A / V1 call effect / RDX

#### Backward traversal

Completeness: **partial**; reason: `storage_is_not_a_return_register`; traversed states: **1**; nodes: **1**; edges: **0**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("fastcall_A / V1 call effect<br/>RDX<br/>def O11<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: storage_is_not_a_return_register<br/>node: fastcall_A / V1 call effect<br/>RDX<br/>def O11<br/>guard: unknown<br/>certainty: unknown"}}
F0_V1 -.->|incomplete frontier| F0_V1_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("fastcall_A / V1 call effect<br/>RDX<br/>def O11<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V13(["fastcall_A / V13 SSA output<br/>u_c0:8<br/>def O13"])
F0_O13["fastcall_A / O13 COPY<br/>ram:0xd00c<br/>writes u_c0:8<br/>inputs RDX"]
F0_V1 -->|value / def-use / must| F0_O13
F0_O13 -->|value / def-use / must| F0_V13
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

