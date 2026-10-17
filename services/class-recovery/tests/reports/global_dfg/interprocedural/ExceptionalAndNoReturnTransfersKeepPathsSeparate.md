# Global DFG Integration Report: ExceptionalAndNoReturnTransfersKeepPathsSeparate

A returning call has both its normal continuation and a provider-supplied exceptional handler edge. The normal continuation then calls a function whose installed snapshot declares no_return, although decoded machine flow permits fallthrough; the service derives a terminal no-return edge and the later memory code is unreachable. The exception route remains possible but its throw condition and type are unknown.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["exception_noreturn_caller<br/>ram:0x936000"])
CALL_F1(["exception_noreturn_returning_callee<br/>ram:0x936100"])
CALL_F2(["exception_noreturn_terminal_callee<br/>ram:0x936200"])
CALL_F0 -->|O1 at ram:0x936000 / direct| CALL_F1
CALL_F0 -->|O2 at ram:0x936001 / direct| CALL_F2
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-c5593128c75b0aa1a75657ead9ad401e55b4d3031d6c21046bfca397d297c3dc` (epoch 1) pinned to Global DFG target revision 1. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| exception_noreturn_caller | none | no | none |
| exception_noreturn_returning_callee | none | no | none |
| exception_noreturn_terminal_callee | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| exception_noreturn_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| exception_noreturn_returning_callee | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| exception_noreturn_terminal_callee | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| exception_noreturn_caller | ram:0x936000 | 4 | 8 | 12 | 2 | 2 | yes |
| exception_noreturn_returning_callee | ram:0x936100 | 1 | 1 | 1 | 0 | 0 | yes |
| exception_noreturn_terminal_callee | ram:0x936200 | 1 | 1 | 1 | 0 | 0 | yes |

## Query observations

No interprocedural query was required for this report.


## Function exception_noreturn_caller

Entry: ram:0x936000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct GuardedRecord { unsigned int normal_value; unsigned int exceptional_value; };
extern void may_throw(GuardedRecord *p);
[[noreturn]] extern void stop_without_return(GuardedRecord *p);
void caller(GuardedRecord *p) {
    try { may_throw(p); stop_without_return(p); read(p->normal_value); }
    catch (...) { read(p->exceptional_value); }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x936000 | 0 | CALL | — | 0x936100:8 |
| ram:0x936001 | 0 | CALL | — | 0x936200:8 |
| ram:0x936002 | 0 | INT_ADD | u_936120:8 | RCX, 0x8:8 |
| ram:0x936002 | 1 | LOAD | u_936128:4 | 0x1:8, u_936120:8 |
| ram:0x936003 | 0 | RETURN | — | 0x0:8 |
| ram:0x936006 | 0 | INT_ADD | u_936140:8 | RCX, 0x10:8 |
| ram:0x936006 | 1 | LOAD | u_936148:4 | 0x1:8, u_936140:8 |
| ram:0x936007 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x936000 … ram:0x936000\nops=1"]
F0_B2["B2\nram:0x936001 … ram:0x936001\nops=1"]
F0_B3["B3\nram:0x936002 … ram:0x936003\nops=3"]
F0_B4["B4\nram:0x936006 … ram:0x936007\nops=3"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unknown / exceptional / in-slot 0| F0_B4
F0_B1 -->|e3 unconditional / in-slot 0| F0_B2
F0_EXT4["external ram:0x936200"]
F0_B2 -->|e4 unconditional / no return| F0_EXT4
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B4 | 0 | unknown / exceptional | unknown(exceptional_handler) | no |
| e3 | B1 | 1 | B2 | 0 | unconditional | call_normal_return | no |
| e4 | B2 | 0 | ram:0x936200 | — | unconditional / no return | known_no_return_call | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V1["V1 call effect\nRCX"]
F0_V3["V3 SSA output\nu_936128:4"]
F0_V5["V5 SSA output\nu_936148:4"]
F0_V6["V6 constant\n0x936100:8\n0x936100"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x936200:8\n0x936200"]
class F0_V7 constantValue;
F0_V8["V8 local entry\nRCX"]
class F0_V8 entryPoint;
F0_V9["V9 constant\n0x8:8\n0x8"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x1:8\n0x1"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x0:8\n0x0"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x10:8\n0x10"]
class F0_V12 constantValue;
F0_O1["O1 CALL\nB1"]
F0_O2["O2 CALL\nB2"]
F0_O3["O3 INT_ADD\nB3"]
F0_O4["O4 LOAD\nB3"]
class F0_O4 loadStoreOperation;
F0_O5["O5 RETURN\nB3"]
F0_O6["O6 INT_ADD\nB4"]
F0_O7["O7 LOAD\nB4"]
class F0_O7 loadStoreOperation;
F0_O8["O8 RETURN\nB4"]
F0_V6 -->|input 0| F0_O1
F0_V7 -->|input 0| F0_O2
F0_V8 -->|input 0| F0_O3
F0_V9 -->|input 1| F0_O3
F0_V10 -->|input 0| F0_O4
F0_O3 -->|writes u_936120:8 / input 1| F0_O4
F0_O4 -->|writes u_936128:4| F0_V3
F0_V11 -->|input 0| F0_O5
F0_V1 -->|input 0| F0_O6
F0_V12 -->|input 1| F0_O6
F0_V10 -->|input 0| F0_O7
F0_O6 -->|writes u_936140:8 / input 1| F0_O7
F0_O7 -->|writes u_936148:4| F0_V5
F0_V11 -->|input 0| F0_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x936000 + 0 | CALL | V6 | — | true | exact under CFG |
| O2 | B2 | ram:0x936001 + 0 | CALL | V7 | — | (true && call_normal_return) | exact under CFG |
| O3 | B3 | ram:0x936002 + 0 | INT_ADD | V8, V9 | V2 | unreachable | exact under CFG |
| O4 | B3 | ram:0x936002 + 1 | LOAD | V10, V2 | V3 | unreachable | exact under CFG |
| O5 | B3 | ram:0x936003 + 0 | RETURN | V11 | — | unreachable | exact under CFG |
| O6 | B4 | ram:0x936006 + 0 | INT_ADD | V1, V12 | V4 | unknown(cfg_path) | incomplete |
| O7 | B4 | ram:0x936006 + 1 | LOAD | V10, V4 | V5 | unknown(cfg_path) | incomplete |
| O8 | B4 | ram:0x936007 + 0 | RETURN | V11 | — | unknown(cfg_path) | incomplete |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RCX | O1 | — |  | yes |
| V2 | SSA output | u_936120:8 | O3 | — |  | yes |
| V3 | SSA output | u_936128:4 | O4 | — |  | yes |
| V4 | SSA output | u_936140:8 | O6 | — |  | yes |
| V5 | SSA output | u_936148:4 | O7 | — |  | yes |
| V6 | constant | 0x936100:8 | — | 0x936100 |  | yes |
| V7 | constant | 0x936200:8 | — | 0x936200 |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x8:8 | — | 0x8 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x0:8 | — | 0x0 |  | yes |
| V12 | constant | 0x10:8 | — | 0x10 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 LOAD input[1] | V2 | u_936120:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | unknown | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| exception_noreturn_caller@ram:9658368/g:1/call:9658368:0 | 0 | O1 | V6 | 0x936100 | virtual target/effect relation resolved at query time |
| exception_noreturn_caller@ram:9658368/g:1/call:9658369:0 | 0 | O2 | V7 | 0x936200 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O4 | LOAD | V2 | V3 | 4 | none observed | yes |
| M2 | O7 | LOAD | V4 | V5 | 4 | M1 | yes |

## Function exception_noreturn_returning_callee

Entry: ram:0x936100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void may_throw(GuardedRecord *p) { return; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x936100 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x936100 … ram:0x936100\nops=1"]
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
F1_V1["V1 constant\n0x0:8\n0x0"]
class F1_V1 constantValue;
F1_O1["O1 RETURN\nB1"]
F1_V1 -->|input 0| F1_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x936100 + 0 | RETURN | V1 | — | true | exact under CFG |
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

## Function exception_noreturn_terminal_callee

Entry: ram:0x936200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
[[noreturn]] void stop_without_return(GuardedRecord *p) { for (;;) {} }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x936200 | 0 | BRANCH | — | 0x936200:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x936200 … ram:0x936200\nops=1\nloop header"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 unconditional / in-slot 1| F2_B1
class F2_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B1 | 1 | unconditional | true | yes |
</details>

### Local DFG

```mermaid
flowchart LR
F2_V1["V1 constant\n0x936200:8\n0x936200"]
class F2_V1 constantValue;
F2_O1["O1 BRANCH\nB1"]
F2_V1 -->|input 0| F2_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x936200 + 0 | BRANCH | V1 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | constant | 0x936200:8 | — | 0x936200 |  | yes |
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


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: exception_noreturn_caller / V2 SSA output / u_936120:8

#### Backward traversal

Completeness: **partial**; reason: `unmodeled_local_control_flow`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("exception_noreturn_caller / V2 SSA output<br/>u_936120:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V8(["exception_noreturn_caller / V8 local entry<br/>RCX"])
class F0_V8 entryPoint;
F0_V9(["exception_noreturn_caller / V9 constant<br/>0x8:8<br/>0x8"])
class F0_V9 constantValue;
F0_O3["exception_noreturn_caller / O3 INT_ADD<br/>ram:0x936002<br/>writes u_936120:8<br/>inputs RCX, 0x8:8"]
F0_O3 -->|value / def-use / must| F0_V8
F0_O3 -->|value / def-use / must| F0_V9
F0_V2 -->|value / def-use / must| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_local_control_flow<br/>node: exception_noreturn_caller / V8 local entry<br/>RCX<br/>guard: unknown<br/>certainty: unknown"}}
F0_V8 -.->|incomplete frontier| F0_V2_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_local_control_flow`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("exception_noreturn_caller / V2 SSA output<br/>u_936120:8<br/>def O3<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V3(["exception_noreturn_caller / V3 SSA output<br/>u_936128:4<br/>def O4"])
F0_O4["exception_noreturn_caller / O4 LOAD<br/>ram:0x936002<br/>writes u_936128:4<br/>inputs 0x1:8, u_936120:8"]
class F0_O4 loadStoreOperation;
F0_V2 -->|address / must| F0_O4
F0_O4 -->|value / def-use / must| F0_V3
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_local_control_flow<br/>node: exception_noreturn_caller / V3 SSA output<br/>u_936128:4<br/>def O4<br/>guard: unknown<br/>certainty: unknown"}}
F0_V3 -.->|incomplete frontier| F0_V2_FORWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_FORWARD_FRONTIER_0 traversalFrontier;
```

