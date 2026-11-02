# Global DFG Integration Report: GuardedCallsiteFieldSlotConstraintsRemainPolymorphic

Two guarded callers write differently interpreted values to the same owner-relative slot and invoke one shared field reader. Exact caller guards, field views, and call-argument substitutions must create two separate MAY assignability constraints without merging caller objects or inventing value identity.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["shared_guard_projection_callee<br/>ram:0x9e7000"])
CALL_F1(["guarded_float_field_writer<br/>ram:0x9e8000"])
CALL_F2(["guarded_integer_field_writer<br/>ram:0x9e9000"])
CALL_F1 -->|O11 at ram:0x9e800a / listed candidate| CALL_F0
CALL_F2 -->|O11 at ram:0x9e900a / listed candidate| CALL_F0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-0fcd0561a8364d214d4f455004a93387c95b6e6191e9122b1b441392e705b990` (epoch 1) pinned to Global DFG target revision 5. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| shared_guard_projection_callee | none | no | none |
| guarded_float_field_writer | none | no | none |
| guarded_integer_field_writer | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| shared_guard_projection_callee | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| guarded_float_field_writer | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| guarded_integer_field_writer | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| shared_guard_projection_callee | ram:0x9e7000 | 1 | 3 | 5 | 0 | 1 | yes |
| guarded_float_field_writer | ram:0x9e8000 | 4 | 12 | 17 | 1 | 3 | yes |
| guarded_integer_field_writer | ram:0x9e9000 | 4 | 12 | 17 | 1 | 3 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| guarded_float_field_writer@ram:10387456/g:2/call:10387466:0 | shared_guard_projection_callee | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node when `value:v2[unique:10387720:4] == const:1:4` | No exact caller STORE in query provenance | complete |
| guarded_integer_field_writer@ram:10391552/g:3/call:10391562:0 | shared_guard_projection_callee | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node when `value:v2[unique:10391816:4] == const:2:4` | No exact caller STORE in query provenance | complete |

## Function shared_guard_projection_callee

Entry: ram:0x9e7000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int shared_guard_projection_callee(Record *p) {
    return p->field_0x10;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e7000 | 0 | INT_ADD | u_9e7100:8 | RCX, 0x10:8 |
| ram:0x9e7001 | 0 | LOAD | u_9e7108:4 | 0x1:8, u_9e7100:8 |
| ram:0x9e7002 | 0 | RETURN | — | u_9e7108:4 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x9e7000 … ram:0x9e7002\nops=3"]
F0_ENTRY -->|entry e1| F0_B1
class F0_ENTRY entryPoint;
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
F0_V3["V3 local entry\nRCX"]
class F0_V3 entryPoint;
F0_V4["V4 constant\n0x10:8\n0x10"]
class F0_V4 constantValue;
F0_V5["V5 constant\n0x1:8\n0x1"]
class F0_V5 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 RETURN\nB1"]
F0_V3 -->|input 0| F0_O1
F0_V4 -->|input 1| F0_O1
F0_V5 -->|input 0| F0_O2
F0_O1 -->|writes u_9e7100:8 / input 1| F0_O2
F0_O2 -->|writes u_9e7108:4 / input 0| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x9e7000 + 0 | INT_ADD | V3, V4 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x9e7001 + 0 | LOAD | V5, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x9e7002 + 0 | RETURN | V2 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_9e7100:8 | O1 | — |  | yes |
| V2 | SSA output | u_9e7108:4 | O2 | — |  | yes |
| V3 | local entry | RCX | — | — |  | yes |
| V4 | constant | 0x10:8 | — | 0x10 |  | yes |
| V5 | constant | 0x1:8 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V3 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_9e7100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 RETURN input[0] | V2 | u_9e7108:4 |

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

## Function guarded_float_field_writer

Entry: ram:0x9e8000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void guarded_float_field_writer(Record *p) {
    if (p->type == 1) { p->field_0x10 = p->source_0x18 * 2.0f; shared_guard_projection_callee(p); }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e8000 | 0 | INT_ADD | u_9e8100:8 | RCX, 0x8:8 |
| ram:0x9e8001 | 0 | LOAD | u_9e8108:4 | 0x1:8, u_9e8100:8 |
| ram:0x9e8002 | 0 | INT_EQUAL | u_9e8110:1 | u_9e8108:4, 0x1:4 |
| ram:0x9e8003 | 0 | CBRANCH | — | 0x9e8005:8, u_9e8110:1 |
| ram:0x9e8004 | 0 | RETURN | — | 0x0:8 |
| ram:0x9e8005 | 0 | INT_ADD | u_9e8118:8 | RCX, 0x18:8 |
| ram:0x9e8006 | 0 | LOAD | u_9e8120:4 | 0x1:8, u_9e8118:8 |
| ram:0x9e8007 | 0 | FLOAT_MULT | u_9e8128:4 | u_9e8120:4, 0x40000000:4 |
| ram:0x9e8008 | 0 | INT_ADD | u_9e8130:8 | RCX, 0x10:8 |
| ram:0x9e8009 | 0 | STORE | — | 0x1:8, u_9e8130:8, u_9e8128:4 |
| ram:0x9e800a | 0 | CALL | — | 0x9e7000:8 |
| ram:0x9e800b | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x9e8000 … ram:0x9e8003\nops=4"]
F1_B2["B2\nram:0x9e8004 … ram:0x9e8004\nops=1"]
F1_B3["B3\nram:0x9e8005 … ram:0x9e800a\nops=6"]
F1_B4["B4\nram:0x9e800b … ram:0x9e800b\nops=1"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 taken / in-slot 0| F1_B3
F1_B1 -->|e3 fallthrough / in-slot 0| F1_B2
F1_B3 -->|e4 unconditional / in-slot 0| F1_B4
class F1_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_9e8108:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_9e8108:4] != 0x1:4 | no |
| e4 | B3 | 0 | B4 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V8["V8 local entry\nRCX"]
class F1_V8 entryPoint;
F1_V9["V9 constant\n0x8:8\n0x8"]
class F1_V9 constantValue;
F1_V10["V10 constant\n0x1:8\n0x1"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0x1:4\n0x1"]
class F1_V11 constantValue;
F1_V12["V12 constant\n0x9e8005:8\n0x9e8005"]
class F1_V12 constantValue;
F1_V13["V13 constant\n0x0:8\n0x0"]
class F1_V13 constantValue;
F1_V14["V14 constant\n0x18:8\n0x18"]
class F1_V14 constantValue;
F1_V15["V15 constant\n0x40000000:4\n0x40000000"]
class F1_V15 constantValue;
F1_V16["V16 constant\n0x10:8\n0x10"]
class F1_V16 constantValue;
F1_V17["V17 constant\n0x9e7000:8\n0x9e7000"]
class F1_V17 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 INT_EQUAL\nB1"]
F1_O4["O4 CBRANCH\nB1"]
F1_O5["O5 RETURN\nB2"]
F1_O6["O6 INT_ADD\nB3"]
F1_O7["O7 LOAD\nB3"]
class F1_O7 loadStoreOperation;
F1_O8["O8 FLOAT_MULT\nB3"]
F1_O9["O9 INT_ADD\nB3"]
F1_O10["O10 STORE\nB3"]
class F1_O10 loadStoreOperation;
F1_O11["O11 CALL\nB3"]
F1_O12["O12 RETURN\nB4"]
F1_V8 -->|input 0| F1_O1
F1_V9 -->|input 1| F1_O1
F1_V10 -->|input 0| F1_O2
F1_O1 -->|writes u_9e8100:8 / input 1| F1_O2
F1_O2 -->|writes u_9e8108:4 / input 0| F1_O3
F1_V11 -->|input 1| F1_O3
F1_V12 -->|input 0| F1_O4
F1_O3 -->|writes u_9e8110:1 / input 1| F1_O4
F1_V13 -->|input 0| F1_O5
F1_V8 -->|input 0| F1_O6
F1_V14 -->|input 1| F1_O6
F1_V10 -->|input 0| F1_O7
F1_O6 -->|writes u_9e8118:8 / input 1| F1_O7
F1_O7 -->|writes u_9e8120:4 / input 0| F1_O8
F1_V15 -->|input 1| F1_O8
F1_V8 -->|input 0| F1_O9
F1_V16 -->|input 1| F1_O9
F1_V10 -->|input 0| F1_O10
F1_O9 -->|writes u_9e8130:8 / input 1| F1_O10
F1_O8 -->|writes u_9e8128:4 / input 2| F1_O10
F1_V17 -->|input 0| F1_O11
F1_V13 -->|input 0| F1_O12
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x9e8000 + 0 | INT_ADD | V8, V9 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x9e8001 + 0 | LOAD | V10, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x9e8002 + 0 | INT_EQUAL | V2, V11 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x9e8003 + 0 | CBRANCH | V12, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x9e8004 + 0 | RETURN | V13 | — | (true && value:v2[u_9e8108:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0x9e8005 + 0 | INT_ADD | V8, V14 | V4 | (true && value:v2[u_9e8108:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0x9e8006 + 0 | LOAD | V10, V4 | V5 | (true && value:v2[u_9e8108:4] == 0x1:4) | exact under CFG |
| O8 | B3 | ram:0x9e8007 + 0 | FLOAT_MULT | V5, V15 | V6 | (true && value:v2[u_9e8108:4] == 0x1:4) | exact under CFG |
| O9 | B3 | ram:0x9e8008 + 0 | INT_ADD | V8, V16 | V7 | (true && value:v2[u_9e8108:4] == 0x1:4) | exact under CFG |
| O10 | B3 | ram:0x9e8009 + 0 | STORE | V10, V7, V6 | — | (true && value:v2[u_9e8108:4] == 0x1:4) | exact under CFG |
| O11 | B3 | ram:0x9e800a + 0 | CALL | V17 | — | (true && value:v2[u_9e8108:4] == 0x1:4) | exact under CFG |
| O12 | B4 | ram:0x9e800b + 0 | RETURN | V13 | — | (true && value:v2[u_9e8108:4] == 0x1:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_9e8100:8 | O1 | — |  | yes |
| V2 | SSA output | u_9e8108:4 | O2 | — |  | yes |
| V3 | SSA output | u_9e8110:1 | O3 | — |  | yes |
| V4 | SSA output | u_9e8118:8 | O6 | — |  | yes |
| V5 | SSA output | u_9e8120:4 | O7 | — |  | yes |
| V6 | SSA output | u_9e8128:4 | O8 | — |  | yes |
| V7 | SSA output | u_9e8130:8 | O9 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x8:8 | — | 0x8 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x1:4 | — | 0x1 |  | yes |
| V12 | constant | 0x9e8005:8 | — | 0x9e8005 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
| V14 | constant | 0x18:8 | — | 0x18 |  | yes |
| V15 | constant | 0x40000000:4 | — | 0x40000000 |  | yes |
| V16 | constant | 0x10:8 | — | 0x10 |  | yes |
| V17 | constant | 0x9e7000:8 | — | 0x9e7000 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_9e8100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_9e8108:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_9e8110:1 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O7 LOAD input[1] | V4 | u_9e8118:8 |
| RCX (register offset 0x8, 8 bytes) | O8 FLOAT_MULT input[0] | V5 | u_9e8120:4 |
| RCX (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 STORE input[1] | V7 | u_9e8130:8 |
| RCX (register offset 0x8, 8 bytes) | O10 STORE input[2] | V6 | u_9e8128:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| guarded_float_field_writer@ram:10387456/g:2/call:10387466:0 | 0 | O11 | V17 | 0x9e7000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O7 | LOAD | V4 | V5 | 4 | M1 | no |
| M3 | O10 | STORE | V7 | V6 | 4 | M2 | no |

## Function guarded_integer_field_writer

Entry: ram:0x9e9000; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void guarded_integer_field_writer(Record *p) {
    if (p->type == 2) { p->field_0x10 = p->source_0x18 + 1; shared_guard_projection_callee(p); }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x9e9000 | 0 | INT_ADD | u_9e9100:8 | RCX, 0x8:8 |
| ram:0x9e9001 | 0 | LOAD | u_9e9108:4 | 0x1:8, u_9e9100:8 |
| ram:0x9e9002 | 0 | INT_EQUAL | u_9e9110:1 | u_9e9108:4, 0x2:4 |
| ram:0x9e9003 | 0 | CBRANCH | — | 0x9e9005:8, u_9e9110:1 |
| ram:0x9e9004 | 0 | RETURN | — | 0x0:8 |
| ram:0x9e9005 | 0 | INT_ADD | u_9e9118:8 | RCX, 0x18:8 |
| ram:0x9e9006 | 0 | LOAD | u_9e9120:4 | 0x1:8, u_9e9118:8 |
| ram:0x9e9007 | 0 | INT_ADD | u_9e9128:4 | u_9e9120:4, 0x1:4 |
| ram:0x9e9008 | 0 | INT_ADD | u_9e9130:8 | RCX, 0x10:8 |
| ram:0x9e9009 | 0 | STORE | — | 0x1:8, u_9e9130:8, u_9e9128:4 |
| ram:0x9e900a | 0 | CALL | — | 0x9e7000:8 |
| ram:0x9e900b | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x9e9000 … ram:0x9e9003\nops=4"]
F2_B2["B2\nram:0x9e9004 … ram:0x9e9004\nops=1"]
F2_B3["B3\nram:0x9e9005 … ram:0x9e900a\nops=6"]
F2_B4["B4\nram:0x9e900b … ram:0x9e900b\nops=1"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 taken / in-slot 0| F2_B3
F2_B1 -->|e3 fallthrough / in-slot 0| F2_B2
F2_B3 -->|e4 unconditional / in-slot 0| F2_B4
class F2_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_9e9108:4] == 0x2:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_9e9108:4] != 0x2:4 | no |
| e4 | B3 | 0 | B4 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F2_V8["V8 local entry\nRCX"]
class F2_V8 entryPoint;
F2_V9["V9 constant\n0x8:8\n0x8"]
class F2_V9 constantValue;
F2_V10["V10 constant\n0x1:8\n0x1"]
class F2_V10 constantValue;
F2_V11["V11 constant\n0x2:4\n0x2"]
class F2_V11 constantValue;
F2_V12["V12 constant\n0x9e9005:8\n0x9e9005"]
class F2_V12 constantValue;
F2_V13["V13 constant\n0x0:8\n0x0"]
class F2_V13 constantValue;
F2_V14["V14 constant\n0x18:8\n0x18"]
class F2_V14 constantValue;
F2_V15["V15 constant\n0x1:4\n0x1"]
class F2_V15 constantValue;
F2_V16["V16 constant\n0x10:8\n0x10"]
class F2_V16 constantValue;
F2_V17["V17 constant\n0x9e7000:8\n0x9e7000"]
class F2_V17 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 INT_EQUAL\nB1"]
F2_O4["O4 CBRANCH\nB1"]
F2_O5["O5 RETURN\nB2"]
F2_O6["O6 INT_ADD\nB3"]
F2_O7["O7 LOAD\nB3"]
class F2_O7 loadStoreOperation;
F2_O8["O8 INT_ADD\nB3"]
F2_O9["O9 INT_ADD\nB3"]
F2_O10["O10 STORE\nB3"]
class F2_O10 loadStoreOperation;
F2_O11["O11 CALL\nB3"]
F2_O12["O12 RETURN\nB4"]
F2_V8 -->|input 0| F2_O1
F2_V9 -->|input 1| F2_O1
F2_V10 -->|input 0| F2_O2
F2_O1 -->|writes u_9e9100:8 / input 1| F2_O2
F2_O2 -->|writes u_9e9108:4 / input 0| F2_O3
F2_V11 -->|input 1| F2_O3
F2_V12 -->|input 0| F2_O4
F2_O3 -->|writes u_9e9110:1 / input 1| F2_O4
F2_V13 -->|input 0| F2_O5
F2_V8 -->|input 0| F2_O6
F2_V14 -->|input 1| F2_O6
F2_V10 -->|input 0| F2_O7
F2_O6 -->|writes u_9e9118:8 / input 1| F2_O7
F2_O7 -->|writes u_9e9120:4 / input 0| F2_O8
F2_V15 -->|input 1| F2_O8
F2_V8 -->|input 0| F2_O9
F2_V16 -->|input 1| F2_O9
F2_V10 -->|input 0| F2_O10
F2_O9 -->|writes u_9e9130:8 / input 1| F2_O10
F2_O8 -->|writes u_9e9128:4 / input 2| F2_O10
F2_V17 -->|input 0| F2_O11
F2_V13 -->|input 0| F2_O12
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x9e9000 + 0 | INT_ADD | V8, V9 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x9e9001 + 0 | LOAD | V10, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x9e9002 + 0 | INT_EQUAL | V2, V11 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x9e9003 + 0 | CBRANCH | V12, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x9e9004 + 0 | RETURN | V13 | — | (true && value:v2[u_9e9108:4] != 0x2:4) | exact under CFG |
| O6 | B3 | ram:0x9e9005 + 0 | INT_ADD | V8, V14 | V4 | (true && value:v2[u_9e9108:4] == 0x2:4) | exact under CFG |
| O7 | B3 | ram:0x9e9006 + 0 | LOAD | V10, V4 | V5 | (true && value:v2[u_9e9108:4] == 0x2:4) | exact under CFG |
| O8 | B3 | ram:0x9e9007 + 0 | INT_ADD | V5, V15 | V6 | (true && value:v2[u_9e9108:4] == 0x2:4) | exact under CFG |
| O9 | B3 | ram:0x9e9008 + 0 | INT_ADD | V8, V16 | V7 | (true && value:v2[u_9e9108:4] == 0x2:4) | exact under CFG |
| O10 | B3 | ram:0x9e9009 + 0 | STORE | V10, V7, V6 | — | (true && value:v2[u_9e9108:4] == 0x2:4) | exact under CFG |
| O11 | B3 | ram:0x9e900a + 0 | CALL | V17 | — | (true && value:v2[u_9e9108:4] == 0x2:4) | exact under CFG |
| O12 | B4 | ram:0x9e900b + 0 | RETURN | V13 | — | (true && value:v2[u_9e9108:4] == 0x2:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_9e9100:8 | O1 | — |  | yes |
| V2 | SSA output | u_9e9108:4 | O2 | — |  | yes |
| V3 | SSA output | u_9e9110:1 | O3 | — |  | yes |
| V4 | SSA output | u_9e9118:8 | O6 | — |  | yes |
| V5 | SSA output | u_9e9120:4 | O7 | — |  | yes |
| V6 | SSA output | u_9e9128:4 | O8 | — |  | yes |
| V7 | SSA output | u_9e9130:8 | O9 | — |  | yes |
| V8 | local entry | RCX | — | — |  | yes |
| V9 | constant | 0x8:8 | — | 0x8 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x2:4 | — | 0x2 |  | yes |
| V12 | constant | 0x9e9005:8 | — | 0x9e9005 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
| V14 | constant | 0x18:8 | — | 0x18 |  | yes |
| V15 | constant | 0x1:4 | — | 0x1 |  | yes |
| V16 | constant | 0x10:8 | — | 0x10 |  | yes |
| V17 | constant | 0x9e7000:8 | — | 0x9e7000 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_9e9100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_9e9108:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_9e9110:1 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O7 LOAD input[1] | V4 | u_9e9118:8 |
| RCX (register offset 0x8, 8 bytes) | O8 INT_ADD input[0] | V5 | u_9e9120:4 |
| RCX (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V8 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O10 STORE input[1] | V7 | u_9e9130:8 |
| RCX (register offset 0x8, 8 bytes) | O10 STORE input[2] | V6 | u_9e9128:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| guarded_integer_field_writer@ram:10391552/g:3/call:10391562:0 | 0 | O11 | V17 | 0x9e7000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O7 | LOAD | V4 | V5 | 4 | M1 | no |
| M3 | O10 | STORE | V7 | V6 | 4 | M2 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: shared_guard_projection_callee / V3 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **4**; nodes: **3**; edges: **2**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V8(["guarded_float_field_writer / V8 local entry<br/>RCX"])
class F1_V8 entryPoint;
F2_V8(["guarded_integer_field_writer / V8 local entry<br/>RCX"])
class F2_V8 entryPoint;
F0_V3(("shared_guard_projection_callee / V3 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 entryPointOrigin;
F0_V3 -.->|call input / may / value:v2&#91;u_9e8108:4&#93; == 0x1:4| F1_V8
F0_V3 -.->|call input / may / value:v2&#91;u_9e9108:4&#93; == 0x2:4| F2_V8
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V3_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V3_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **6**; nodes: **6**; edges: **5**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["shared_guard_projection_callee / V1 SSA output<br/>u_9e7100:8<br/>def O1"])
F0_V2(["shared_guard_projection_callee / V2 SSA output<br/>u_9e7108:4<br/>def O2"])
F0_V3(("shared_guard_projection_callee / V3 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F0_V3 entryPointOrigin;
F0_O1["shared_guard_projection_callee / O1 INT_ADD<br/>ram:0x9e7000<br/>writes u_9e7100:8<br/>inputs RCX, 0x10:8"]
F0_O2["shared_guard_projection_callee / O2 LOAD<br/>ram:0x9e7001<br/>writes u_9e7108:4<br/>inputs 0x1:8, u_9e7100:8"]
class F0_O2 loadStoreOperation;
F0_O3["shared_guard_projection_callee / O3 RETURN<br/>ram:0x9e7002<br/>inputs u_9e7108:4"]
F0_V1 -->|address / must| F0_O2
F0_V2 -->|value / def-use / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O1
F0_O1 -->|value / def-use / must| F0_V1
F0_O2 -->|value / def-use / must| F0_V2
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
