# Global DFG Integration Report: S1_14PartialEaxAndTruncatedPointerKeepMachineRanges

Partial AL writes preserve high RAX bytes only under an explicit rule. An EAX write zero-extends only when the machine profile says so; without that rule the caller's old upper half is Unknown. A pointer narrowed to 32 bits and widened again stays an opaque, separate owner view.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["s1_14_partial_register_caller<br/>ram:0xa51000"])
CALL_F1(["s1_14_al_preserving_callee<br/>ram:0xa51100"])
CALL_F2(["s1_14_eax_zero_extend_callee<br/>ram:0xa51200"])
CALL_F3(["s1_14_eax_without_write_rule<br/>ram:0xa51300"])
CALL_F4(["s1_14_truncated_pointer_reader<br/>ram:0xa51400"])
CALL_F0 -->|O2 at ram:0xa51001 / direct| CALL_F1
CALL_F0 -->|O5 at ram:0xa51004 / direct| CALL_F2
CALL_F0 -->|O8 at ram:0xa51007 / direct| CALL_F3
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_F4 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-dc06dbfefff2463d49ecfd69ffd765fc05ab0d15893d09d682fca01205d7d96a` (epoch 1) pinned to Global DFG target revision 5. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| s1_14_partial_register_caller | none | no | none |
| s1_14_al_preserving_callee | s1_14_al_preserving_callee.register-write-effects.v1 | yes | register:0x0:1 -> RAX (preserve other bits) |
| s1_14_eax_zero_extend_callee | s1_14_eax_zero_extend_callee.register-write-effects.v1 | yes | register:0x0:4 -> RAX (zero extend high bits) |
| s1_14_eax_without_write_rule | s1_14_eax_without_write_rule.register-write-effects.v1 | yes | none |
| s1_14_truncated_pointer_reader | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| s1_14_partial_register_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| s1_14_truncated_pointer_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| s1_14_partial_register_caller | ram:0xa51000 | 4 | 10 | 14 | 3 | 0 | yes |
| s1_14_al_preserving_callee | ram:0xa51100 | 1 | 3 | 6 | 0 | 0 | yes |
| s1_14_eax_zero_extend_callee | ram:0xa51200 | 1 | 3 | 5 | 0 | 0 | yes |
| s1_14_eax_without_write_rule | ram:0xa51300 | 1 | 3 | 5 | 0 | 0 | yes |
| s1_14_truncated_pointer_reader | ram:0xa51400 | 1 | 7 | 12 | 0 | 2 | yes |

## Query observations

No interprocedural query was required for this report.


## Function s1_14_partial_register_caller

Entry: ram:0xa51000; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void s1_14_partial_register_caller(void) {
    RAX = 0x1122334455667788; s1_14_al_preserving_callee();
    RAX = 0x1122334455667788; s1_14_eax_zero_extend_callee();
    RAX = 0x1122334455667788; s1_14_eax_without_write_rule();
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa51000 | 0 | COPY | RAX | 0x1122334455667788:8 |
| ram:0xa51001 | 0 | CALL | — | 0xa51100:8 |
| ram:0xa51002 | 0 | COPY | u_a51100:8 | RAX |
| ram:0xa51003 | 0 | COPY | RAX | 0x1122334455667788:8 |
| ram:0xa51004 | 0 | CALL | — | 0xa51200:8 |
| ram:0xa51005 | 0 | COPY | u_a51108:8 | RAX |
| ram:0xa51006 | 0 | COPY | RAX | 0x1122334455667788:8 |
| ram:0xa51007 | 0 | CALL | — | 0xa51300:8 |
| ram:0xa51008 | 0 | COPY | u_a51110:8 | RAX |
| ram:0xa51009 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa51000 … ram:0xa51001\nops=2"]
F0_B2["B2\nram:0xa51002 … ram:0xa51004\nops=3"]
F0_B3["B3\nram:0xa51005 … ram:0xa51007\nops=3"]
F0_B4["B4\nram:0xa51008 … ram:0xa51009\nops=2"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unconditional / in-slot 0| F0_B2
F0_B2 -->|e3 unconditional / in-slot 0| F0_B3
F0_B3 -->|e4 unconditional / in-slot 0| F0_B4
class F0_ENTRY entryPoint;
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
F0_V1["V1 call effect\nRAX"]
F0_V2["V2 call effect\nRAX"]
F0_V3["V3 call effect\nRAX"]
F0_V4["V4 SSA output\nRAX"]
F0_V5["V5 SSA output\nu_a51100:8"]
F0_V6["V6 SSA output\nRAX"]
F0_V7["V7 SSA output\nu_a51108:8"]
F0_V8["V8 SSA output\nRAX"]
F0_V9["V9 SSA output\nu_a51110:8"]
F0_V10["V10 constant\n0x1122334455667788:8\n0x1122334455667788"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0xa51100:8\n0xa51100"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0xa51200:8\n0xa51200"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0xa51300:8\n0xa51300"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x0:8\n0x0"]
class F0_V14 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 CALL\nB1"]
F0_O3["O3 COPY\nB2"]
F0_O4["O4 COPY\nB2"]
F0_O5["O5 CALL\nB2"]
F0_O6["O6 COPY\nB3"]
F0_O7["O7 COPY\nB3"]
F0_O8["O8 CALL\nB3"]
F0_O9["O9 COPY\nB4"]
F0_O10["O10 RETURN\nB4"]
F0_V10 -->|input 0| F0_O1
F0_O1 -->|writes RAX| F0_V4
F0_V11 -->|input 0| F0_O2
F0_V1 -->|input 0| F0_O3
F0_O3 -->|writes u_a51100:8| F0_V5
F0_V10 -->|input 0| F0_O4
F0_O4 -->|writes RAX| F0_V6
F0_V12 -->|input 0| F0_O5
F0_V2 -->|input 0| F0_O6
F0_O6 -->|writes u_a51108:8| F0_V7
F0_V10 -->|input 0| F0_O7
F0_O7 -->|writes RAX| F0_V8
F0_V13 -->|input 0| F0_O8
F0_V3 -->|input 0| F0_O9
F0_O9 -->|writes u_a51110:8| F0_V9
F0_V14 -->|input 0| F0_O10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa51000 + 0 | COPY | V10 | V4 | true | exact under CFG |
| O2 | B1 | ram:0xa51001 + 0 | CALL | V11 | — | true | exact under CFG |
| O3 | B2 | ram:0xa51002 + 0 | COPY | V1 | V5 | true | exact under CFG |
| O4 | B2 | ram:0xa51003 + 0 | COPY | V10 | V6 | true | exact under CFG |
| O5 | B2 | ram:0xa51004 + 0 | CALL | V12 | — | true | exact under CFG |
| O6 | B3 | ram:0xa51005 + 0 | COPY | V2 | V7 | true | exact under CFG |
| O7 | B3 | ram:0xa51006 + 0 | COPY | V10 | V8 | true | exact under CFG |
| O8 | B3 | ram:0xa51007 + 0 | CALL | V13 | — | true | exact under CFG |
| O9 | B4 | ram:0xa51008 + 0 | COPY | V3 | V9 | true | exact under CFG |
| O10 | B4 | ram:0xa51009 + 0 | RETURN | V14 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RAX | O2 | — |  | yes |
| V2 | call effect | RAX | O5 | — |  | yes |
| V3 | call effect | RAX | O8 | — |  | yes |
| V4 | SSA output | RAX | O1 | — |  | yes |
| V5 | SSA output | u_a51100:8 | O3 | — |  | yes |
| V6 | SSA output | RAX | O4 | — |  | yes |
| V7 | SSA output | u_a51108:8 | O6 | — |  | yes |
| V8 | SSA output | RAX | O7 | — |  | yes |
| V9 | SSA output | u_a51110:8 | O9 | — |  | yes |
| V10 | constant | 0x1122334455667788:8 | — | 0x1122334455667788 |  | yes |
| V11 | constant | 0xa51100:8 | — | 0xa51100 |  | yes |
| V12 | constant | 0xa51200:8 | — | 0xa51200 |  | yes |
| V13 | constant | 0xa51300:8 | — | 0xa51300 |  | yes |
| V14 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| s1_14_partial_register_caller@ram:10817536/g:4/call:10817537:0 | 0 | O2 | V11 | 0xa51100 | virtual target/effect relation resolved at query time |
| s1_14_partial_register_caller@ram:10817536/g:4/call:10817540:0 | 0 | O5 | V12 | 0xa51200 | virtual target/effect relation resolved at query time |
| s1_14_partial_register_caller@ram:10817536/g:4/call:10817543:0 | 0 | O8 | V13 | 0xa51300 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function s1_14_al_preserving_callee

Entry: ram:0xa51100; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t s1_14_al_preserving_callee(void) {
    // Low P-code writes AL; the explicit machine effect preserves RAX bits [8,64).
    return (old_RAX & ~0xffULL) | 0xaa;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa51100 | 0 | COPY | register:0x0:1 | 0xaa:1 |
| ram:0xa51101 | 0 | COPY | u_a51200:8 | RAX |
| ram:0xa51102 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xa51100 … ram:0xa51102\nops=3"]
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
F1_V2["V2 SSA output\nu_a51200:8"]
F1_V3["V3 constant\n0xaa:1\n0xaa"]
class F1_V3 constantValue;
F1_V4["V4 register composition\nRAX"]
F1_V5["V5 local entry\nRAX"]
class F1_V5 entryPoint;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 COPY\nB1"]
F1_O3["O3 RETURN\nB1"]
F1_V3 -->|input 0| F1_O1
F1_V4 -->|input 0| F1_O2
F1_O2 -->|writes u_a51200:8| F1_V2
F1_V6 -->|input 0| F1_O3
F1_V5 -->|preserved prior bits| F1_V4
F1_O1 -->|writes register:0x0:1 / newly written bits| F1_V4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa51100 + 0 | COPY | V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa51101 + 0 | COPY | V4 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa51102 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | register:0x0:1 | O1 | — |  | yes |
| V2 | SSA output | u_a51200:8 | O2 | — |  | yes |
| V3 | constant | 0xaa:1 | — | 0xaa |  | yes |
| V4 | register composition | RAX | O1 | — | V5, V1; write register:0x0:1; preserve other bits | yes |
| V5 | local entry | RAX | — | — |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RAX (register offset 0x0, 8 bytes) | O2 COPY input[0] | V4 | RAX (register offset 0x0, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 1 byte) | proven no | Single byte-level fact |
| RAX (register offset 0x0, 8 bytes) | must read | Exact tracked range |
| RAX slice at byte +1 (register offset 0x1, 7 bytes) | must read | 7 adjacent byte-level facts |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function s1_14_eax_zero_extend_callee

Entry: ram:0xa51200; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t s1_14_eax_zero_extend_callee(void) {
    // The machine profile specifies that a 32-bit EAX write clears RAX bits [32,64).
    return (uint64_t)0xa1b2c3d4U;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa51200 | 0 | COPY | register:0x0:4 | 0xa1b2c3d4:4 |
| ram:0xa51201 | 0 | COPY | u_a51300:8 | RAX |
| ram:0xa51202 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xa51200 … ram:0xa51202\nops=3"]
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
F2_V2["V2 SSA output\nu_a51300:8"]
F2_V3["V3 constant\n0xa1b2c3d4:4\n0xa1b2c3d4"]
class F2_V3 constantValue;
F2_V4["V4 register composition\nRAX"]
F2_V5["V5 constant\n0x0:8\n0x0"]
class F2_V5 constantValue;
F2_O1["O1 COPY\nB1"]
F2_O2["O2 COPY\nB1"]
F2_O3["O3 RETURN\nB1"]
F2_V3 -->|input 0| F2_O1
F2_V4 -->|input 0| F2_O2
F2_O2 -->|writes u_a51300:8| F2_V2
F2_V5 -->|input 0| F2_O3
F2_O1 -->|writes register:0x0:4 / newly written bits| F2_V4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa51200 + 0 | COPY | V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa51201 + 0 | COPY | V4 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa51202 + 0 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | register:0x0:4 | O1 | — |  | yes |
| V2 | SSA output | u_a51300:8 | O2 | — |  | yes |
| V3 | constant | 0xa1b2c3d4:4 | — | 0xa1b2c3d4 |  | yes |
| V4 | register composition | RAX | O1 | — | V1; write register:0x0:4; zero extend high bits | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact tracked range |
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function s1_14_eax_without_write_rule

Entry: ram:0xa51300; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint64_t s1_14_eax_without_write_rule(void) {
    EAX = 0xa1b2c3d4U;
    // Full RAX high bits stay unknown because this fixture supplies no write rule.
    return unknown_RAX;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa51300 | 0 | COPY | register:0x0:4 | 0xa1b2c3d4:4 |
| ram:0xa51301 | 0 | COPY | u_a51400:8 | RAX |
| ram:0xa51302 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F3_ENTRY([function entry])
F3_B1["B1\nram:0xa51300 … ram:0xa51302\nops=3"]
F3_ENTRY -->|entry e1| F3_B1
class F3_ENTRY entryPoint;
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
F3_V1["V1 SSA output\nregister:0x0:4"]
F3_V2["V2 SSA output\nu_a51400:8"]
F3_V3["V3 constant\n0xa1b2c3d4:4\n0xa1b2c3d4"]
class F3_V3 constantValue;
F3_V4["V4 unknown\nRAX"]
F3_V5["V5 constant\n0x0:8\n0x0"]
class F3_V5 constantValue;
F3_O1["O1 COPY\nB1"]
F3_O2["O2 COPY\nB1"]
F3_O3["O3 RETURN\nB1"]
F3_V3 -->|input 0| F3_O1
F3_O1 -->|writes register:0x0:4| F3_V1
F3_V4 -->|input 0| F3_O2
F3_O2 -->|writes u_a51400:8| F3_V2
F3_V5 -->|input 0| F3_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa51300 + 0 | COPY | V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa51301 + 0 | COPY | V4 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa51302 + 0 | RETURN | V5 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | register:0x0:4 | O1 | — |  | yes |
| V2 | SSA output | u_a51400:8 | O2 | — |  | yes |
| V3 | constant | 0xa1b2c3d4:4 | — | 0xa1b2c3d4 |  | yes |
| V4 | unknown | RAX | — | — |  | yes |
| V5 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact tracked range |
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|

## Function s1_14_truncated_pointer_reader

Entry: ram:0xa51400; local graph revision: 5; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void s1_14_truncated_pointer_reader(Wide *p) {
    (void)*(uint32_t *)((uintptr_t)p + 0x18);
    uint32_t low = (uint32_t)(uintptr_t)p;
    (void)*(uint32_t *)(uintptr_t)(low + 0x10);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa51400 | 0 | INT_ADD | u_a51500:8 | RCX, 0x18:8 |
| ram:0xa51400 | 1 | LOAD | u_a51508:4 | 0x1:8, u_a51500:8 |
| ram:0xa51400 | 2 | SUBPIECE | u_a51510:4 | RCX, 0x0:4 |
| ram:0xa51400 | 3 | INT_ZEXT | u_a51518:8 | u_a51510:4 |
| ram:0xa51400 | 4 | INT_ADD | u_a51520:8 | u_a51518:8, 0x10:8 |
| ram:0xa51400 | 5 | LOAD | u_a51528:4 | 0x1:8, u_a51520:8 |
| ram:0xa51400 | 6 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F4_ENTRY([function entry])
F4_B1["B1\nram:0xa51400 … ram:0xa51400\nops=7"]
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
F4_V2["V2 SSA output\nu_a51508:4"]
F4_V6["V6 SSA output\nu_a51528:4"]
F4_V7["V7 local entry\nRCX"]
class F4_V7 entryPoint;
F4_V8["V8 constant\n0x18:8\n0x18"]
class F4_V8 constantValue;
F4_V9["V9 constant\n0x1:8\n0x1"]
class F4_V9 constantValue;
F4_V10["V10 constant\n0x0:4\n0x0"]
class F4_V10 constantValue;
F4_V11["V11 constant\n0x10:8\n0x10"]
class F4_V11 constantValue;
F4_V12["V12 constant\n0x0:8\n0x0"]
class F4_V12 constantValue;
F4_O1["O1 INT_ADD\nB1"]
F4_O2["O2 LOAD\nB1"]
class F4_O2 loadStoreOperation;
F4_O3["O3 SUBPIECE\nB1"]
F4_O4["O4 INT_ZEXT\nB1"]
F4_O5["O5 INT_ADD\nB1"]
F4_O6["O6 LOAD\nB1"]
class F4_O6 loadStoreOperation;
F4_O7["O7 RETURN\nB1"]
F4_V7 -->|input 0| F4_O1
F4_V8 -->|input 1| F4_O1
F4_V9 -->|input 0| F4_O2
F4_O1 -->|writes u_a51500:8 / input 1| F4_O2
F4_O2 -->|writes u_a51508:4| F4_V2
F4_V7 -->|input 0| F4_O3
F4_V10 -->|input 1| F4_O3
F4_O3 -->|writes u_a51510:4 / input 0| F4_O4
F4_O4 -->|writes u_a51518:8 / input 0| F4_O5
F4_V11 -->|input 1| F4_O5
F4_V9 -->|input 0| F4_O6
F4_O5 -->|writes u_a51520:8 / input 1| F4_O6
F4_O6 -->|writes u_a51528:4| F4_V6
F4_V12 -->|input 0| F4_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa51400 + 0 | INT_ADD | V7, V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa51400 + 1 | LOAD | V9, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa51400 + 2 | SUBPIECE | V7, V10 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xa51400 + 3 | INT_ZEXT | V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0xa51400 + 4 | INT_ADD | V4, V11 | V5 | true | exact under CFG |
| O6 | B1 | ram:0xa51400 + 5 | LOAD | V9, V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0xa51400 + 6 | RETURN | V12 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a51500:8 | O1 | — |  | yes |
| V2 | SSA output | u_a51508:4 | O2 | — |  | yes |
| V3 | SSA output | u_a51510:4 | O3 | — |  | yes |
| V4 | SSA output | u_a51518:8 | O4 | — |  | yes |
| V5 | SSA output | u_a51520:8 | O5 | — |  | yes |
| V6 | SSA output | u_a51528:4 | O6 | — |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | constant | 0x18:8 | — | 0x18 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x0:4 | — | 0x0 |  | yes |
| V11 | constant | 0x10:8 | — | 0x10 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_a51500:8 |
| RCX (register offset 0x8, 8 bytes) | O3 SUBPIECE input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 INT_ZEXT input[0] | V3 | u_a51510:4 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_ADD input[0] | V4 | u_a51518:8 |
| RCX (register offset 0x8, 8 bytes) | O6 LOAD input[1] | V5 | u_a51520:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O6 | LOAD | V5 | V6 | 4 | M1 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: s1_14_al_preserving_callee / V5 local entry / RAX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V5(("s1_14_al_preserving_callee / V5 local entry<br/>RAX<br/>[TRAVERSAL ORIGIN]"))
class F1_V5 entryPointOrigin;
F0_V4(["s1_14_partial_register_caller / V4 SSA output<br/>RAX<br/>def O1"])
F0_V10(["s1_14_partial_register_caller / V10 constant<br/>0x1122334455667788:8<br/>0x1122334455667788"])
class F0_V10 constantValue;
F0_O1["s1_14_partial_register_caller / O1 COPY<br/>ram:0xa51000<br/>writes RAX<br/>inputs 0x1122334455667788:8"]
F1_V5 -.->|call input / may| F0_V4
F0_O1 -->|value / def-use / must| F0_V10
F0_V4 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **9**; nodes: **7**; edges: **6**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V2(["s1_14_al_preserving_callee / V2 SSA output<br/>u_a51200:8<br/>def O2"])
F1_V4(["s1_14_al_preserving_callee / V4 register composition<br/>RAX<br/>def O1"])
F1_V5(("s1_14_al_preserving_callee / V5 local entry<br/>RAX<br/>[TRAVERSAL ORIGIN]"))
class F1_V5 entryPointOrigin;
F1_O2["s1_14_al_preserving_callee / O2 COPY<br/>ram:0xa51101<br/>writes u_a51200:8<br/>inputs RAX"]
F0_V1(["s1_14_partial_register_caller / V1 call effect<br/>RAX<br/>def O2"])
F0_V5(["s1_14_partial_register_caller / V5 SSA output<br/>u_a51100:8<br/>def O3"])
F0_O3["s1_14_partial_register_caller / O3 COPY<br/>ram:0xa51002<br/>writes u_a51100:8<br/>inputs RAX"]
F1_V4 -->|value / def-use / must| F1_O2
F1_V4 -.->|call effect / return state / may| F0_V1
F1_V5 -->|value / def-use / must| F1_V4
F1_O2 -->|value / def-use / must| F1_V2
F0_V1 -->|value / def-use / must| F0_O3
F0_O3 -->|value / def-use / must| F0_V5
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: s1_14_partial_register_caller / V1 / RAX / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **7**; transitions: **6**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N3(["s1_14_partial_register_caller / V1 call effect<br/>RAX<br/>def O2<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_N8(["s1_14_partial_register_caller / V10 constant<br/>0x1122334455667788:8<br/>0x1122334455667788<br/>selected bits [8,64&#41;"])
VF0_B_N7(["s1_14_partial_register_caller / V4 SSA output<br/>RAX<br/>def O1<br/>selected bits [8,64&#41;"])
VF0_B_N1(["s1_14_al_preserving_callee / V1 SSA output<br/>register:0x0:1<br/>def O1<br/>selected bits [0,8&#41;"])
VF0_B_N2(["s1_14_al_preserving_callee / V3 constant<br/>0xaa:1<br/>0xaa<br/>selected bits [0,8&#41;"])
VF0_B_N4(["s1_14_al_preserving_callee / V4 register composition<br/>RAX<br/>def O1<br/>selected bits [0,64&#41;"])
VF0_B_N0(["s1_14_al_preserving_callee / V4 register composition<br/>RAX<br/>def O1<br/>selected bits [0,8&#41;"])
VF0_B_N5(["s1_14_al_preserving_callee / V4 register composition<br/>RAX<br/>def O1<br/>selected bits [8,64&#41;"])
VF0_B_N6(["s1_14_al_preserving_callee / V5 local entry<br/>RAX<br/>selected bits [8,64&#41;"])
VF0_B_N0 -.->|extract/compose / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / role payload / Narrow write supplies only its declared destination slice / may / guard target&#40;s1_14_al_preserving_callee@ram:10817792&#41; / calls s1_14_partial_register_caller@ram:10817536/g:4/call:10817537:0| VF0_B_N1
VF0_B_N1 -.->|exact identity / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / COPY / role payload / COPY / may / guard target&#40;s1_14_al_preserving_callee@ram:10817792&#41; / calls s1_14_partial_register_caller@ram:10817536/g:4/call:10817537:0 / witnessed by s1_14_al_preserving_callee / O1 COPY<br/>ram:0xa51100<br/>writes register:0x0:1<br/>inputs 0xaa:1| VF0_B_N2
VF0_B_N3 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard target&#40;s1_14_al_preserving_callee@ram:10817792&#41; / calls s1_14_partial_register_caller@ram:10817536/g:4/call:10817537:0 / witnessed by s1_14_partial_register_caller / O2 CALL<br/>ram:0xa51001<br/>inputs 0xa51100:8| VF0_B_N4
VF0_B_N5 -.->|exact identity / source bits &#91;8,64&#41; to destination bits &#91;8,64&#41; / role payload / Unwritten register bits remain from the previous value / may / guard target&#40;s1_14_al_preserving_callee@ram:10817792&#41; / calls s1_14_partial_register_caller@ram:10817536/g:4/call:10817537:0| VF0_B_N6
VF0_B_N6 -.->|exact identity / source bits &#91;8,64&#41; to destination bits &#91;8,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard target&#40;s1_14_al_preserving_callee@ram:10817792&#41; / calls s1_14_partial_register_caller@ram:10817536/g:4/call:10817537:0 / witnessed by s1_14_partial_register_caller / O2 CALL<br/>ram:0xa51001<br/>inputs 0xa51100:8| VF0_B_N7
VF0_B_N7 -.->|exact identity / source bits &#91;8,64&#41; to destination bits &#91;8,64&#41; / COPY / role payload / COPY / may / guard target&#40;s1_14_al_preserving_callee@ram:10817792&#41; / calls s1_14_partial_register_caller@ram:10817536/g:4/call:10817537:0 / witnessed by s1_14_partial_register_caller / O1 COPY<br/>ram:0xa51000<br/>writes RAX<br/>inputs 0x1122334455667788:8| VF0_B_N8
class VF0_B_N2 constantValue;
class VF0_B_N3 valueFlowOrigin;
class VF0_B_N6 entryPoint;
class VF0_B_N8 constantValue;
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **2**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N1(["s1_14_partial_register_caller / V1 call effect<br/>RAX<br/>def O2<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_N0(["s1_14_partial_register_caller / V5 SSA output<br/>u_a51100:8<br/>def O3<br/>selected bits [0,64&#41;"])
VF0_F_N1 -->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / witnessed by s1_14_partial_register_caller / O3 COPY<br/>ram:0xa51002<br/>writes u_a51100:8<br/>inputs RAX| VF0_F_N0
class VF0_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 2: s1_14_partial_register_caller / V2 / RAX / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **4**; transitions: **3**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N3(["s1_14_partial_register_caller / V2 call effect<br/>RAX<br/>def O5<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_N1(["s1_14_eax_zero_extend_callee / V1 SSA output<br/>register:0x0:4<br/>def O1<br/>selected bits [0,32&#41;"])
VF1_B_N2(["s1_14_eax_zero_extend_callee / V3 constant<br/>0xa1b2c3d4:4<br/>0xa1b2c3d4<br/>selected bits [0,32&#41;"])
VF1_B_N0(["s1_14_eax_zero_extend_callee / V4 register composition<br/>RAX<br/>def O1<br/>selected bits [0,32&#41;"])
VF1_B_N4(["s1_14_eax_zero_extend_callee / V4 register composition<br/>RAX<br/>def O1<br/>selected bits [0,64&#41;"])
VF1_B_N0 -.->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / role payload / Narrow write supplies only its declared destination slice / may / guard target&#40;s1_14_eax_zero_extend_callee@ram:10818048&#41; / calls s1_14_partial_register_caller@ram:10817536/g:4/call:10817540:0| VF1_B_N1
VF1_B_N1 -.->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / COPY / role payload / COPY / may / guard target&#40;s1_14_eax_zero_extend_callee@ram:10818048&#41; / calls s1_14_partial_register_caller@ram:10817536/g:4/call:10817540:0 / witnessed by s1_14_eax_zero_extend_callee / O1 COPY<br/>ram:0xa51200<br/>writes register:0x0:4<br/>inputs 0xa1b2c3d4:4| VF1_B_N2
VF1_B_N3 -.->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / role payload / Resolved interprocedural path carries selected value bits unchanged / may / guard target&#40;s1_14_eax_zero_extend_callee@ram:10818048&#41; / calls s1_14_partial_register_caller@ram:10817536/g:4/call:10817540:0 / witnessed by s1_14_partial_register_caller / O5 CALL<br/>ram:0xa51004<br/>inputs 0xa51200:8| VF1_B_N4
class VF1_B_N2 constantValue;
class VF1_B_N3 valueFlowOrigin;
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **2**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N1(["s1_14_partial_register_caller / V2 call effect<br/>RAX<br/>def O5<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_F_N0(["s1_14_partial_register_caller / V7 SSA output<br/>u_a51108:8<br/>def O6<br/>selected bits [0,64&#41;"])
VF1_F_N1 -->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / witnessed by s1_14_partial_register_caller / O6 COPY<br/>ram:0xa51005<br/>writes u_a51108:8<br/>inputs RAX| VF1_F_N0
class VF1_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 3: s1_14_partial_register_caller / V3 / RAX / selected bits [0,64)

#### Backward value-flow traversal

Completeness: **partial**; reason: `incomplete_function_exit`; visited states: **1**; transitions: **0**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_B_N1(["s1_14_partial_register_caller / V3 call effect<br/>RAX<br/>def O8<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_B_STOP0(["Traversal frontier<br/>reason: incomplete_function_exit<br/>scope: traversal result; exact stop node unavailable<br/>selected bits: [0,64&#41;<br/>guard: unknown<br/>certainty: unknown"])
class VF2_B_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF2_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **2**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF2_F_N1(["s1_14_partial_register_caller / V3 call effect<br/>RAX<br/>def O8<br/>selected bits [0,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF2_F_N0(["s1_14_partial_register_caller / V9 SSA output<br/>u_a51110:8<br/>def O9<br/>selected bits [0,64&#41;"])
VF2_F_N1 -->|exact identity / source bits &#91;0,64&#41; to destination bits &#91;0,64&#41; / COPY / role payload / COPY / witnessed by s1_14_partial_register_caller / O9 COPY<br/>ram:0xa51008<br/>writes u_a51110:8<br/>inputs RAX| VF2_F_N0
class VF2_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 4: s1_14_truncated_pointer_reader / V3 / u_a51510:4 / selected bits [0,32)

#### Backward value-flow traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; visited states: **2**; transitions: **2**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF3_B_N0(["s1_14_truncated_pointer_reader / V3 SSA output<br/>u_a51510:4<br/>def O3<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF3_B_N1(["s1_14_truncated_pointer_reader / V7 local entry<br/>RCX<br/>selected bits [0,32&#41;"])
VF3_B_FRONTIER1(["External or unresolved source frontier"])
VF3_B_STOP0(["Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: s1_14_truncated_pointer_reader / V7 local entry<br/>RCX<br/>selected bits: [0,32&#41;<br/>certainty: unknown"])
VF3_B_N0 -->|extract/compose / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x0 / witnessed by s1_14_truncated_pointer_reader / O3 SUBPIECE<br/>ram:0xa51400<br/>writes u_a51510:4<br/>inputs RCX, 0x0:4| VF3_B_N1
VF3_B_N1 -.->|unresolved dependency / source bits none to destination bits &#91;0,32&#41; / role payload / Function-entry value has no matched caller binding in the installed graph set / mapping unresolved / unknown| VF3_B_FRONTIER1
VF3_B_N1 -.->|incomplete frontier / no_caller_for_implicit_entry / unknown| VF3_B_STOP0
class VF3_B_N0 valueFlowOrigin;
class VF3_B_N1 entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF3_B_FRONTIER1 flowFrontier;
class VF3_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **3**; transitions: **2**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF3_F_N1(["s1_14_truncated_pointer_reader / V3 SSA output<br/>u_a51510:4<br/>def O3<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF3_F_N0(["s1_14_truncated_pointer_reader / V4 SSA output<br/>u_a51518:8<br/>def O4<br/>selected bits [0,32&#41;"])
VF3_F_N2(["s1_14_truncated_pointer_reader / V5 SSA output<br/>u_a51520:8<br/>def O5<br/>selected bits [0,64&#41;"])
VF3_F_N1 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / INT_ZEXT / role payload / INT_ZEXT preserves low bits / witnessed by s1_14_truncated_pointer_reader / O4 INT_ZEXT<br/>ram:0xa51400<br/>writes u_a51518:8<br/>inputs u_a51510:4| VF3_F_N0
VF3_F_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,32&#41; to destination bits &#91;0,64&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by s1_14_truncated_pointer_reader / O5 INT_ADD<br/>ram:0xa51400<br/>writes u_a51520:8<br/>inputs u_a51518:8, 0x10:8| VF3_F_N2
class VF3_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

