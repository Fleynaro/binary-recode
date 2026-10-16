# Global DFG Integration Report: FastcallReturnsPedIntoCallerStackBuffer

ped_value_caller evaluates `Ped ped = create_ped()` under the standard Windows x64 fastcall ABI. Ped is a 12-byte value object allocated at caller RSP+0x20, after the 32-byte shadow area. The hidden result-buffer pointer is passed in RCX; create_ped writes three fields through it and returns that same address in RAX.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["ped_value_caller<br/>ram:0x1c800"])
CALL_F1(["create_ped<br/>ram:0x1c900"])
CALL_F0 -->|O4 at ram:0x1c803 / direct| CALL_F1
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
| ped_value_caller | microsoft-x64-sret-stack-frame-fixture | yes | none |
| create_ped | microsoft-x64-sret-stack-frame-fixture | yes | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| ped_value_caller | service default | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| create_ped | service default | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| ped_value_caller | ram:0x1c800 | 2 | 15 | 22 | 1 | 3 | yes |
| create_ped | ram:0x1c900 | 1 | 8 | 12 | 0 | 3 | yes |

## Query observations

- create_ped's RCX input resolves to the caller's RSP-derived stack address at local offset +0x20.
- The returned RAX value is the exact hidden result-buffer address and does not turn the source signature into a pointer return.
- The caller's three four-byte LOADs address the same Ped stack object at offsets +0, +4, and +8. Their local memory facts remain separate from the query-time callee effect results; the report does not claim a direct LOAD-to-STORE SSA edge.
- The sret memory effect resolves Ped+0 to 2 from create_ped's STORE.
- The sret memory effect resolves Ped+4 to 100 from create_ped's STORE.
- The sret memory effect resolves Ped+8 to 21 from create_ped's STORE.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| ped_value_caller@ram:116736/g:2/call:116739:0 | create_ped | `RCX` | No direct callee LOAD supplied | ped_value_caller SSA output V4 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function ped_value_caller

Entry: ram:0x1c800; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
#include <stdint.h>

typedef struct Ped { uint32_t type; uint32_t health; uint32_t flags; } Ped;

Ped create_ped(void);

uint32_t ped_value_caller(void) {
    // The compiler reserves shadow space and a 12-byte local Ped in its aligned stack frame.
    Ped ped = create_ped();
    return ped.type + ped.health + ped.flags;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1c800 | 0 | INT_SUB | RSP | RSP, 0x38:8 |
| ram:0x1c801 | 0 | INT_ADD | u_20:8 | RSP, 0x20:8 |
| ram:0x1c802 | 0 | COPY | RCX | u_20:8 |
| ram:0x1c803 | 0 | CALL | — | 0x1c900:8 |
| ram:0x1c804 | 0 | INT_ADD | u_28:8 | RSP, 0x20:8 |
| ram:0x1c805 | 0 | LOAD | u_40:4 | 0x1:8, u_28:8 |
| ram:0x1c806 | 0 | INT_ADD | u_30:8 | RSP, 0x24:8 |
| ram:0x1c807 | 0 | LOAD | u_48:4 | 0x1:8, u_30:8 |
| ram:0x1c808 | 0 | INT_ADD | u_38:8 | RSP, 0x28:8 |
| ram:0x1c809 | 0 | LOAD | u_50:4 | 0x1:8, u_38:8 |
| ram:0x1c80a | 0 | INT_ADD | u_58:4 | u_40:4, u_48:4 |
| ram:0x1c80b | 0 | INT_ADD | u_60:4 | u_58:4, u_50:4 |
| ram:0x1c80c | 0 | COPY | RAX | u_60:4 |
| ram:0x1c80d | 0 | INT_ADD | RSP | RSP, 0x38:8 |
| ram:0x1c80e | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x1c800 … ram:0x1c803\nops=4"]
F0_B2["B2\nram:0x1c804 … ram:0x1c80e\nops=11"]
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
F0_V1["V1 call effect\nRSP"]
F0_V4["V4 SSA output\nRCX"]
F0_V13["V13 SSA output\nRAX"]
F0_V14["V14 SSA output\nRSP"]
F0_V15["V15 local entry\nRSP"]
class F0_V15 entryPoint;
F0_V16["V16 constant\n0x38:8\n0x38"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0x20:8\n0x20"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x1c900:8\n0x1c900"]
class F0_V18 constantValue;
F0_V19["V19 constant\n0x1:8\n0x1"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0x24:8\n0x24"]
class F0_V20 constantValue;
F0_V21["V21 constant\n0x28:8\n0x28"]
class F0_V21 constantValue;
F0_V22["V22 constant\n0x0:8\n0x0"]
class F0_V22 constantValue;
F0_O1["O1 INT_SUB\nB1"]
F0_O2["O2 INT_ADD\nB1"]
F0_O3["O3 COPY\nB1"]
F0_O4["O4 CALL\nB1"]
F0_O5["O5 INT_ADD\nB2"]
F0_O6["O6 LOAD\nB2"]
class F0_O6 loadStoreOperation;
F0_O7["O7 INT_ADD\nB2"]
F0_O8["O8 LOAD\nB2"]
class F0_O8 loadStoreOperation;
F0_O9["O9 INT_ADD\nB2"]
F0_O10["O10 LOAD\nB2"]
class F0_O10 loadStoreOperation;
F0_O11["O11 INT_ADD\nB2"]
F0_O12["O12 INT_ADD\nB2"]
F0_O13["O13 COPY\nB2"]
F0_O14["O14 INT_ADD\nB2"]
F0_O15["O15 RETURN\nB2"]
F0_V15 -->|input 0| F0_O1
F0_V16 -->|input 1| F0_O1
F0_O1 -->|writes RSP / input 0| F0_O2
F0_V17 -->|input 1| F0_O2
F0_O2 -->|writes u_20:8 / input 0| F0_O3
F0_O3 -->|writes RCX| F0_V4
F0_V18 -->|input 0| F0_O4
F0_V1 -->|input 0| F0_O5
F0_V17 -->|input 1| F0_O5
F0_V19 -->|input 0| F0_O6
F0_O5 -->|writes u_28:8 / input 1| F0_O6
F0_V1 -->|input 0| F0_O7
F0_V20 -->|input 1| F0_O7
F0_V19 -->|input 0| F0_O8
F0_O7 -->|writes u_30:8 / input 1| F0_O8
F0_V1 -->|input 0| F0_O9
F0_V21 -->|input 1| F0_O9
F0_V19 -->|input 0| F0_O10
F0_O9 -->|writes u_38:8 / input 1| F0_O10
F0_O6 -->|writes u_40:4 / input 0| F0_O11
F0_O8 -->|writes u_48:4 / input 1| F0_O11
F0_O11 -->|writes u_58:4 / input 0| F0_O12
F0_O10 -->|writes u_50:4 / input 1| F0_O12
F0_O12 -->|writes u_60:4 / input 0| F0_O13
F0_O13 -->|writes RAX| F0_V13
F0_V1 -->|input 0| F0_O14
F0_V16 -->|input 1| F0_O14
F0_O14 -->|writes RSP| F0_V14
F0_V22 -->|input 0| F0_O15
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1c800 + 0 | INT_SUB | V15, V16 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x1c801 + 0 | INT_ADD | V2, V17 | V3 | true | exact under CFG |
| O3 | B1 | ram:0x1c802 + 0 | COPY | V3 | V4 | true | exact under CFG |
| O4 | B1 | ram:0x1c803 + 0 | CALL | V18 | — | true | exact under CFG |
| O5 | B2 | ram:0x1c804 + 0 | INT_ADD | V1, V17 | V5 | true | exact under CFG |
| O6 | B2 | ram:0x1c805 + 0 | LOAD | V19, V5 | V6 | true | exact under CFG |
| O7 | B2 | ram:0x1c806 + 0 | INT_ADD | V1, V20 | V7 | true | exact under CFG |
| O8 | B2 | ram:0x1c807 + 0 | LOAD | V19, V7 | V8 | true | exact under CFG |
| O9 | B2 | ram:0x1c808 + 0 | INT_ADD | V1, V21 | V9 | true | exact under CFG |
| O10 | B2 | ram:0x1c809 + 0 | LOAD | V19, V9 | V10 | true | exact under CFG |
| O11 | B2 | ram:0x1c80a + 0 | INT_ADD | V6, V8 | V11 | true | exact under CFG |
| O12 | B2 | ram:0x1c80b + 0 | INT_ADD | V11, V10 | V12 | true | exact under CFG |
| O13 | B2 | ram:0x1c80c + 0 | COPY | V12 | V13 | true | exact under CFG |
| O14 | B2 | ram:0x1c80d + 0 | INT_ADD | V1, V16 | V14 | true | exact under CFG |
| O15 | B2 | ram:0x1c80e + 0 | RETURN | V22 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RSP | O4 | — |  | yes |
| V2 | SSA output | RSP | O1 | — |  | yes |
| V3 | SSA output | u_20:8 | O2 | — |  | yes |
| V4 | SSA output | RCX | O3 | — |  | yes |
| V5 | SSA output | u_28:8 | O5 | — |  | yes |
| V6 | SSA output | u_40:4 | O6 | — |  | yes |
| V7 | SSA output | u_30:8 | O7 | — |  | yes |
| V8 | SSA output | u_48:4 | O8 | — |  | yes |
| V9 | SSA output | u_38:8 | O9 | — |  | yes |
| V10 | SSA output | u_50:4 | O10 | — |  | yes |
| V11 | SSA output | u_58:4 | O11 | — |  | yes |
| V12 | SSA output | u_60:4 | O12 | — |  | yes |
| V13 | SSA output | RAX | O13 | — |  | yes |
| V14 | SSA output | RSP | O14 | — |  | yes |
| V15 | local entry | RSP | — | — |  | yes |
| V16 | constant | 0x38:8 | — | 0x38 |  | yes |
| V17 | constant | 0x20:8 | — | 0x20 |  | yes |
| V18 | constant | 0x1c900:8 | — | 0x1c900 |  | yes |
| V19 | constant | 0x1:8 | — | 0x1 |  | yes |
| V20 | constant | 0x24:8 | — | 0x24 |  | yes |
| V21 | constant | 0x28:8 | — | 0x28 |  | yes |
| V22 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RSP (register offset 0x20, 8 bytes) | O1 INT_SUB input[0] | V15 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O2 INT_ADD input[0] | V2 | RSP (register offset 0x20, 8 bytes) |
| RSP (register offset 0x20, 8 bytes) | O3 COPY input[0] | V3 | u_20:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RSP (register offset 0x20, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| ped_value_caller@ram:116736/g:2/call:116739:0 | 0 | O4 | V18 | 0x1c900 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O6 | LOAD | V5 | V6 | 4 | none observed | yes |
| M2 | O8 | LOAD | V7 | V8 | 4 | M1 | yes |
| M3 | O10 | LOAD | V9 | V10 | 4 | M2 | yes |

## Function create_ped

Entry: ram:0x1c900; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
#include <stdint.h>

typedef struct Ped { uint32_t type; uint32_t health; uint32_t flags; } Ped;

Ped create_ped(void) {
    // RCX is the ABI-hidden destination, not an explicit source-level pointer parameter.
    extern uintptr_t RCX;
    Ped *hidden_result = (Ped *)RCX;
    hidden_result->type = 2;
    hidden_result->health = 100;
    hidden_result->flags = 0x15;
    return *hidden_result;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x1c900 | 0 | INT_ADD | u_28:8 | RCX, 0x0:8 |
| ram:0x1c901 | 0 | STORE | — | 0x1:8, u_28:8, 0x2:4 |
| ram:0x1c902 | 0 | INT_ADD | u_30:8 | RCX, 0x4:8 |
| ram:0x1c903 | 0 | STORE | — | 0x1:8, u_30:8, 0x64:4 |
| ram:0x1c904 | 0 | INT_ADD | u_38:8 | RCX, 0x8:8 |
| ram:0x1c905 | 0 | STORE | — | 0x1:8, u_38:8, 0x15:4 |
| ram:0x1c906 | 0 | COPY | RAX | RCX |
| ram:0x1c907 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x1c900 … ram:0x1c907\nops=8"]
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
F1_V4["V4 SSA output\nRAX"]
F1_V5["V5 local entry\nRCX"]
class F1_V5 entryPoint;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x1:8\n0x1"]
class F1_V7 constantValue;
F1_V8["V8 constant\n0x2:4\n0x2"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x4:8\n0x4"]
class F1_V9 constantValue;
F1_V10["V10 constant\n0x64:4\n0x64"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0x8:8\n0x8"]
class F1_V11 constantValue;
F1_V12["V12 constant\n0x15:4\n0x15"]
class F1_V12 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 STORE\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 INT_ADD\nB1"]
F1_O4["O4 STORE\nB1"]
class F1_O4 loadStoreOperation;
F1_O5["O5 INT_ADD\nB1"]
F1_O6["O6 STORE\nB1"]
class F1_O6 loadStoreOperation;
F1_O7["O7 COPY\nB1"]
F1_O8["O8 RETURN\nB1"]
F1_V5 -->|input 0| F1_O1
F1_V6 -->|input 1| F1_O1
F1_V7 -->|input 0| F1_O2
F1_O1 -->|writes u_28:8 / input 1| F1_O2
F1_V8 -->|input 2| F1_O2
F1_V5 -->|input 0| F1_O3
F1_V9 -->|input 1| F1_O3
F1_V7 -->|input 0| F1_O4
F1_O3 -->|writes u_30:8 / input 1| F1_O4
F1_V10 -->|input 2| F1_O4
F1_V5 -->|input 0| F1_O5
F1_V11 -->|input 1| F1_O5
F1_V7 -->|input 0| F1_O6
F1_O5 -->|writes u_38:8 / input 1| F1_O6
F1_V12 -->|input 2| F1_O6
F1_V5 -->|input 0| F1_O7
F1_O7 -->|writes RAX| F1_V4
F1_V6 -->|input 0| F1_O8
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x1c900 + 0 | INT_ADD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x1c901 + 0 | STORE | V7, V1, V8 | — | true | exact under CFG |
| O3 | B1 | ram:0x1c902 + 0 | INT_ADD | V5, V9 | V2 | true | exact under CFG |
| O4 | B1 | ram:0x1c903 + 0 | STORE | V7, V2, V10 | — | true | exact under CFG |
| O5 | B1 | ram:0x1c904 + 0 | INT_ADD | V5, V11 | V3 | true | exact under CFG |
| O6 | B1 | ram:0x1c905 + 0 | STORE | V7, V3, V12 | — | true | exact under CFG |
| O7 | B1 | ram:0x1c906 + 0 | COPY | V5 | V4 | true | exact under CFG |
| O8 | B1 | ram:0x1c907 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_28:8 | O1 | — |  | yes |
| V2 | SSA output | u_30:8 | O3 | — |  | yes |
| V3 | SSA output | u_38:8 | O5 | — |  | yes |
| V4 | SSA output | RAX | O7 | — |  | yes |
| V5 | local entry | RCX | — | — |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
| V8 | constant | 0x2:4 | — | 0x2 |  | yes |
| V9 | constant | 0x4:8 | — | 0x4 |  | yes |
| V10 | constant | 0x64:4 | — | 0x64 |  | yes |
| V11 | constant | 0x8:8 | — | 0x8 |  | yes |
| V12 | constant | 0x15:4 | — | 0x15 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_28:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 STORE input[1] | V2 | u_30:8 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_ADD input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O6 STORE input[1] | V3 | u_38:8 |
| RCX (register offset 0x8, 8 bytes) | O7 COPY input[0] | V5 | RCX (register offset 0x8, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V8 | 4 | none observed | no |
| M2 | O4 | STORE | V2 | V10 | 4 | M1 | no |
| M3 | O6 | STORE | V3 | V12 | 4 | M2 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: ped_value_caller / V3 SSA output / u_20:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["ped_value_caller / V2 SSA output<br/>RSP<br/>def O1"])
F0_V3(("ped_value_caller / V3 SSA output<br/>u_20:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V15(["ped_value_caller / V15 local entry<br/>RSP"])
class F0_V15 entryPoint;
F0_V16(["ped_value_caller / V16 constant<br/>0x38:8<br/>0x38"])
class F0_V16 constantValue;
F0_V17(["ped_value_caller / V17 constant<br/>0x20:8<br/>0x20"])
class F0_V17 constantValue;
F0_O1["ped_value_caller / O1 INT_SUB<br/>ram:0x1c800<br/>writes RSP<br/>inputs RSP, 0x38:8"]
F0_O2["ped_value_caller / O2 INT_ADD<br/>ram:0x1c801<br/>writes u_20:8<br/>inputs RSP, 0x20:8"]
F0_O2 -->|value / def-use / must| F0_V2
F0_O1 -->|value / def-use / must| F0_V15
F0_O1 -->|value / def-use / must| F0_V16
F0_O2 -->|value / def-use / must| F0_V17
F0_V2 -->|value / def-use / must| F0_O1
F0_V3 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: ped_value_caller / V15 local entry<br/>RSP<br/>guard: unknown<br/>certainty: unknown"}}
F0_V15 -.->|incomplete frontier| F0_V3_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **17**; nodes: **15**; edges: **14**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["create_ped / V1 SSA output<br/>u_28:8<br/>def O1"])
F1_V2(["create_ped / V2 SSA output<br/>u_30:8<br/>def O3"])
F1_V3(["create_ped / V3 SSA output<br/>u_38:8<br/>def O5"])
F1_V4(["create_ped / V4 SSA output<br/>RAX<br/>def O7"])
F1_V5(["create_ped / V5 local entry<br/>RCX"])
class F1_V5 entryPoint;
F1_O1["create_ped / O1 INT_ADD<br/>ram:0x1c900<br/>writes u_28:8<br/>inputs RCX, 0x0:8"]
F1_O2["create_ped / O2 STORE<br/>ram:0x1c901<br/>inputs 0x1:8, u_28:8, 0x2:4"]
class F1_O2 loadStoreOperation;
F1_O3["create_ped / O3 INT_ADD<br/>ram:0x1c902<br/>writes u_30:8<br/>inputs RCX, 0x4:8"]
F1_O4["create_ped / O4 STORE<br/>ram:0x1c903<br/>inputs 0x1:8, u_30:8, 0x64:4"]
class F1_O4 loadStoreOperation;
F1_O5["create_ped / O5 INT_ADD<br/>ram:0x1c904<br/>writes u_38:8<br/>inputs RCX, 0x8:8"]
F1_O6["create_ped / O6 STORE<br/>ram:0x1c905<br/>inputs 0x1:8, u_38:8, 0x15:4"]
class F1_O6 loadStoreOperation;
F1_O7["create_ped / O7 COPY<br/>ram:0x1c906<br/>writes RAX<br/>inputs RCX"]
F0_V3(("ped_value_caller / V3 SSA output<br/>u_20:8<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 traversalOrigin;
F0_V4(["ped_value_caller / V4 SSA output<br/>RCX<br/>def O3"])
F0_O3["ped_value_caller / O3 COPY<br/>ram:0x1c802<br/>writes RCX<br/>inputs u_20:8"]
F1_V1 -->|address / must / call chain ped_value_caller@ram:116736/g:2/call:116739:0| F1_O2
F1_V2 -->|address / must / call chain ped_value_caller@ram:116736/g:2/call:116739:0| F1_O4
F1_V3 -->|address / must / call chain ped_value_caller@ram:116736/g:2/call:116739:0| F1_O6
F1_V5 -->|value / def-use / must / call chain ped_value_caller@ram:116736/g:2/call:116739:0| F1_O1
F1_V5 -->|value / def-use / must / call chain ped_value_caller@ram:116736/g:2/call:116739:0| F1_O3
F1_V5 -->|value / def-use / must / call chain ped_value_caller@ram:116736/g:2/call:116739:0| F1_O5
F1_V5 -->|value / def-use / must / call chain ped_value_caller@ram:116736/g:2/call:116739:0| F1_O7
F1_O1 -->|value / def-use / must / call chain ped_value_caller@ram:116736/g:2/call:116739:0| F1_V1
F1_O3 -->|value / def-use / must / call chain ped_value_caller@ram:116736/g:2/call:116739:0| F1_V2
F1_O5 -->|value / def-use / must / call chain ped_value_caller@ram:116736/g:2/call:116739:0| F1_V3
F1_O7 -->|value / def-use / must / call chain ped_value_caller@ram:116736/g:2/call:116739:0| F1_V4
F0_V3 -->|value / def-use / must| F0_O3
F0_V4 -.->|call input / may / call chain ped_value_caller@ram:116736/g:2/call:116739:0| F1_V5
F0_O3 -->|value / def-use / must| F0_V4
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: create_ped / V5 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **12**; nodes: **10**; edges: **9**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V5(("create_ped / V5 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V5 entryPointOrigin;
F0_V2(["ped_value_caller / V2 SSA output<br/>RSP<br/>def O1"])
F0_V3(["ped_value_caller / V3 SSA output<br/>u_20:8<br/>def O2"])
F0_V4(["ped_value_caller / V4 SSA output<br/>RCX<br/>def O3"])
F0_V15(["ped_value_caller / V15 local entry<br/>RSP"])
class F0_V15 entryPoint;
F0_V16(["ped_value_caller / V16 constant<br/>0x38:8<br/>0x38"])
class F0_V16 constantValue;
F0_V17(["ped_value_caller / V17 constant<br/>0x20:8<br/>0x20"])
class F0_V17 constantValue;
F0_O1["ped_value_caller / O1 INT_SUB<br/>ram:0x1c800<br/>writes RSP<br/>inputs RSP, 0x38:8"]
F0_O2["ped_value_caller / O2 INT_ADD<br/>ram:0x1c801<br/>writes u_20:8<br/>inputs RSP, 0x20:8"]
F0_O3["ped_value_caller / O3 COPY<br/>ram:0x1c802<br/>writes RCX<br/>inputs u_20:8"]
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F1_V5 -.->|call input / may| F0_V4
F0_O1 -->|value / def-use / must| F0_V15
F0_O1 -->|value / def-use / must| F0_V16
F0_O2 -->|value / def-use / must| F0_V17
F0_V2 -->|value / def-use / must| F0_O1
F0_V3 -->|value / def-use / must| F0_O2
F0_V4 -->|value / def-use / must| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V5_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: ped_value_caller / V15 local entry<br/>RSP<br/>guard: unknown<br/>certainty: unknown"}}
F0_V15 -.->|incomplete frontier| F1_V5_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V5_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **13**; nodes: **12**; edges: **11**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["create_ped / V1 SSA output<br/>u_28:8<br/>def O1"])
F1_V2(["create_ped / V2 SSA output<br/>u_30:8<br/>def O3"])
F1_V3(["create_ped / V3 SSA output<br/>u_38:8<br/>def O5"])
F1_V4(["create_ped / V4 SSA output<br/>RAX<br/>def O7"])
F1_V5(("create_ped / V5 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V5 entryPointOrigin;
F1_O1["create_ped / O1 INT_ADD<br/>ram:0x1c900<br/>writes u_28:8<br/>inputs RCX, 0x0:8"]
F1_O2["create_ped / O2 STORE<br/>ram:0x1c901<br/>inputs 0x1:8, u_28:8, 0x2:4"]
class F1_O2 loadStoreOperation;
F1_O3["create_ped / O3 INT_ADD<br/>ram:0x1c902<br/>writes u_30:8<br/>inputs RCX, 0x4:8"]
F1_O4["create_ped / O4 STORE<br/>ram:0x1c903<br/>inputs 0x1:8, u_30:8, 0x64:4"]
class F1_O4 loadStoreOperation;
F1_O5["create_ped / O5 INT_ADD<br/>ram:0x1c904<br/>writes u_38:8<br/>inputs RCX, 0x8:8"]
F1_O6["create_ped / O6 STORE<br/>ram:0x1c905<br/>inputs 0x1:8, u_38:8, 0x15:4"]
class F1_O6 loadStoreOperation;
F1_O7["create_ped / O7 COPY<br/>ram:0x1c906<br/>writes RAX<br/>inputs RCX"]
F1_V1 -->|address / must| F1_O2
F1_V2 -->|address / must| F1_O4
F1_V3 -->|address / must| F1_O6
F1_V5 -->|value / def-use / must| F1_O1
F1_V5 -->|value / def-use / must| F1_O3
F1_V5 -->|value / def-use / must| F1_O5
F1_V5 -->|value / def-use / must| F1_O7
F1_O1 -->|value / def-use / must| F1_V1
F1_O3 -->|value / def-use / must| F1_V2
F1_O5 -->|value / def-use / must| F1_V3
F1_O7 -->|value / def-use / must| F1_V4
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

