# Global DFG Integration Report: InterproceduralCallerAndCalleeGuardsComposeByNamespace

A caller passes an object only under kind == 1; the callee reads payload only under its local enabled != 0 branch. The projected field context must require both conditions while preserving each guard's function-local SSA and CFG identity.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["guard_composition_caller<br/>ram:0xd85000"])
CALL_F1(["guard_composition_callee<br/>ram:0xd86000"])
CALL_F0 -->|O6 at ram:0xd85002 / direct| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use an immutable analysis-owned view (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| guard_composition_caller | none | no | none |
| guard_composition_callee | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| guard_composition_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| guard_composition_callee | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| guard_composition_caller | ram:0xd85000 | 3 | 7 | 10 | 1 | 1 | yes |
| guard_composition_callee | ram:0xd86000 | 3 | 9 | 13 | 0 | 2 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| guard_composition_caller@ram:14176256/g:1/call:14176258:0 | guard_composition_callee | `RCX` | No direct callee LOAD supplied | local entry (`register:0x8:8`): ImplicitEntryRef; no persistent local node when `value:v2[unique:14176520:4] == const:1:4` | No exact caller STORE in query provenance | complete |

## Function guard_composition_caller

Entry: ram:0xd85000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void guard_composition_caller(Object *p) {
    if (p->kind == 1) guard_composition_callee(p);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd85000 | 0 | INT_ADD | u_d85100:8 | RCX, 0x8:8 |
| ram:0xd85000 | 1 | LOAD | u_d85108:4 | 0x1:8, u_d85100:8 |
| ram:0xd85000 | 2 | INT_EQUAL | u_d85110:1 | u_d85108:4, 0x1:4 |
| ram:0xd85000 | 3 | CBRANCH | — | 0xd85002:8, u_d85110:1 |
| ram:0xd85001 | 0 | RETURN | — | 0x0:8 |
| ram:0xd85002 | 0 | CALL | — | 0xd86000:8 |
| ram:0xd85002 | 1 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd85000 … ram:0xd85000\nops=4"]
F0_B2["B2\nram:0xd85001 … ram:0xd85001\nops=1"]
F0_B3["B3\nram:0xd85002 … ram:0xd85002\nops=2"]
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
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_d85108:4] == 0x1:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_d85108:4] != 0x1:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V4["V4 local entry\nRCX"]
class F0_V4 entryPoint;
F0_V5["V5 constant\n0x8:8\n0x8"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x1:8\n0x1"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x1:4\n0x1"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0xd85002:8\n0xd85002"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x0:8\n0x0"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0xd86000:8\n0xd86000"]
class F0_V10 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_EQUAL\nB1"]
F0_O4["O4 CBRANCH\nB1"]
F0_O5["O5 RETURN\nB2"]
F0_O6["O6 CALL\nB3"]
F0_O7["O7 RETURN\nB3"]
F0_V4 -->|input 0| F0_O1
F0_V5 -->|input 1| F0_O1
F0_V6 -->|input 0| F0_O2
F0_O1 -->|writes u_d85100:8 / input 1| F0_O2
F0_O2 -->|writes u_d85108:4 / input 0| F0_O3
F0_V7 -->|input 1| F0_O3
F0_V8 -->|input 0| F0_O4
F0_O3 -->|writes u_d85110:1 / input 1| F0_O4
F0_V9 -->|input 0| F0_O5
F0_V10 -->|input 0| F0_O6
F0_V9 -->|input 0| F0_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd85000 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd85000 + 1 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd85000 + 2 | INT_EQUAL | V2, V7 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd85000 + 3 | CBRANCH | V8, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0xd85001 + 0 | RETURN | V9 | — | (true && value:v2[u_d85108:4] != 0x1:4) | exact under CFG |
| O6 | B3 | ram:0xd85002 + 0 | CALL | V10 | — | (true && value:v2[u_d85108:4] == 0x1:4) | exact under CFG |
| O7 | B3 | ram:0xd85002 + 1 | RETURN | V9 | — | (true && value:v2[u_d85108:4] == 0x1:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d85100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d85108:4 | O2 | — |  | yes |
| V3 | SSA output | u_d85110:1 | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x8:8 | — | 0x8 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x1:4 | — | 0x1 |  | yes |
| V8 | constant | 0xd85002:8 | — | 0xd85002 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
| V10 | constant | 0xd86000:8 | — | 0xd86000 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d85100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_EQUAL input[0] | V2 | u_d85108:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_d85110:1 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| guard_composition_caller@ram:14176256/g:1/call:14176258:0 | 0 | O6 | V10 | 0xd86000 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function guard_composition_callee

Entry: ram:0xd86000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int guard_composition_callee(Object *p) {
    if (p->enabled != 0) return p->payload;
    return 0;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd86000 | 0 | INT_ADD | u_d86100:8 | RCX, 0xc:8 |
| ram:0xd86000 | 1 | LOAD | u_d86108:4 | 0x1:8, u_d86100:8 |
| ram:0xd86000 | 2 | INT_NOTEQUAL | u_d86110:1 | u_d86108:4, 0x0:4 |
| ram:0xd86000 | 3 | CBRANCH | — | 0xd86002:8, u_d86110:1 |
| ram:0xd86001 | 0 | RETURN | — | 0x0:8 |
| ram:0xd86002 | 0 | INT_ADD | u_d86118:8 | RCX, 0x10:8 |
| ram:0xd86002 | 1 | LOAD | u_d86120:4 | 0x1:8, u_d86118:8 |
| ram:0xd86002 | 2 | COPY | register:0x0:4 | u_d86120:4 |
| ram:0xd86002 | 3 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xd86000 … ram:0xd86000\nops=4"]
F1_B2["B2\nram:0xd86001 … ram:0xd86001\nops=1"]
F1_B3["B3\nram:0xd86002 … ram:0xd86002\nops=4"]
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
| e2 | B1 | 0 | B3 | 0 | taken | value:v2[u_d86108:4] != 0x0:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | value:v2[u_d86108:4] == 0x0:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F1_V6["V6 SSA output\nregister:0x0:4"]
F1_V7["V7 local entry\nRCX"]
class F1_V7 entryPoint;
F1_V8["V8 constant\n0xc:8\n0xc"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x1:8\n0x1"]
class F1_V9 constantValue;
F1_V10["V10 constant\n0x0:4\n0x0"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0xd86002:8\n0xd86002"]
class F1_V11 constantValue;
F1_V12["V12 constant\n0x0:8\n0x0"]
class F1_V12 constantValue;
F1_V13["V13 constant\n0x10:8\n0x10"]
class F1_V13 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 INT_NOTEQUAL\nB1"]
F1_O4["O4 CBRANCH\nB1"]
F1_O5["O5 RETURN\nB2"]
F1_O6["O6 INT_ADD\nB3"]
F1_O7["O7 LOAD\nB3"]
class F1_O7 loadStoreOperation;
F1_O8["O8 COPY\nB3"]
F1_O9["O9 RETURN\nB3"]
F1_V7 -->|input 0| F1_O1
F1_V8 -->|input 1| F1_O1
F1_V9 -->|input 0| F1_O2
F1_O1 -->|writes u_d86100:8 / input 1| F1_O2
F1_O2 -->|writes u_d86108:4 / input 0| F1_O3
F1_V10 -->|input 1| F1_O3
F1_V11 -->|input 0| F1_O4
F1_O3 -->|writes u_d86110:1 / input 1| F1_O4
F1_V12 -->|input 0| F1_O5
F1_V7 -->|input 0| F1_O6
F1_V13 -->|input 1| F1_O6
F1_V9 -->|input 0| F1_O7
F1_O6 -->|writes u_d86118:8 / input 1| F1_O7
F1_O7 -->|writes u_d86120:4 / input 0| F1_O8
F1_O8 -->|writes register:0x0:4| F1_V6
F1_V12 -->|input 0| F1_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd86000 + 0 | INT_ADD | V7, V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd86000 + 1 | LOAD | V9, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd86000 + 2 | INT_NOTEQUAL | V2, V10 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd86000 + 3 | CBRANCH | V11, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0xd86001 + 0 | RETURN | V12 | — | (true && value:v2[u_d86108:4] == 0x0:4) | exact under CFG |
| O6 | B3 | ram:0xd86002 + 0 | INT_ADD | V7, V13 | V4 | (true && value:v2[u_d86108:4] != 0x0:4) | exact under CFG |
| O7 | B3 | ram:0xd86002 + 1 | LOAD | V9, V4 | V5 | (true && value:v2[u_d86108:4] != 0x0:4) | exact under CFG |
| O8 | B3 | ram:0xd86002 + 2 | COPY | V5 | V6 | (true && value:v2[u_d86108:4] != 0x0:4) | exact under CFG |
| O9 | B3 | ram:0xd86002 + 3 | RETURN | V12 | — | (true && value:v2[u_d86108:4] != 0x0:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d86100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d86108:4 | O2 | — |  | yes |
| V3 | SSA output | u_d86110:1 | O3 | — |  | yes |
| V4 | SSA output | u_d86118:8 | O6 | — |  | yes |
| V5 | SSA output | u_d86120:4 | O7 | — |  | yes |
| V6 | SSA output | register:0x0:4 | O8 | — |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | constant | 0xc:8 | — | 0xc |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0x0:4 | — | 0x0 |  | yes |
| V11 | constant | 0xd86002:8 | — | 0xd86002 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
| V13 | constant | 0x10:8 | — | 0x10 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d86100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_NOTEQUAL input[0] | V2 | u_d86108:4 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_d86110:1 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O7 LOAD input[1] | V4 | u_d86118:8 |
| RCX (register offset 0x8, 8 bytes) | O8 COPY input[0] | V5 | u_d86120:4 |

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


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: guard_composition_callee / V7 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **3**; nodes: **2**; edges: **1**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V7(("guard_composition_callee / V7 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V7 entryPointOrigin;
F0_V4(["guard_composition_caller / V4 local entry<br/>RCX"])
class F0_V4 entryPoint;
F1_V7 -.->|call input / may / value:v2&#91;u_d85108:4&#93; == 0x1:4| F0_V4
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V7_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V7_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **24**; nodes: **14**; edges: **13**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["guard_composition_callee / V1 SSA output<br/>u_d86100:8<br/>def O1"])
F1_V2(["guard_composition_callee / V2 SSA output<br/>u_d86108:4<br/>def O2"])
F1_V3(["guard_composition_callee / V3 SSA output<br/>u_d86110:1<br/>def O3"])
F1_V4(["guard_composition_callee / V4 SSA output<br/>u_d86118:8<br/>def O6"])
F1_V5(["guard_composition_callee / V5 SSA output<br/>u_d86120:4<br/>def O7"])
F1_V6(["guard_composition_callee / V6 SSA output<br/>register:0x0:4<br/>def O8"])
F1_V7(("guard_composition_callee / V7 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V7 entryPointOrigin;
F1_O1["guard_composition_callee / O1 INT_ADD<br/>ram:0xd86000<br/>writes u_d86100:8<br/>inputs RCX, 0xc:8"]
F1_O2["guard_composition_callee / O2 LOAD<br/>ram:0xd86000<br/>writes u_d86108:4<br/>inputs 0x1:8, u_d86100:8"]
class F1_O2 loadStoreOperation;
F1_O3["guard_composition_callee / O3 INT_NOTEQUAL<br/>ram:0xd86000<br/>writes u_d86110:1<br/>inputs u_d86108:4, 0x0:4"]
F1_O4["guard_composition_callee / O4 CBRANCH<br/>ram:0xd86000<br/>inputs 0xd86002:8, u_d86110:1"]
F1_O6["guard_composition_callee / O6 INT_ADD<br/>ram:0xd86002<br/>writes u_d86118:8<br/>inputs RCX, 0x10:8"]
F1_O7["guard_composition_callee / O7 LOAD<br/>ram:0xd86002<br/>writes u_d86120:4<br/>inputs 0x1:8, u_d86118:8"]
class F1_O7 loadStoreOperation;
F1_O8["guard_composition_callee / O8 COPY<br/>ram:0xd86002<br/>writes register:0x0:4<br/>inputs u_d86120:4"]
F1_V1 -->|address / must| F1_O2
F1_V2 -->|value / def-use / must| F1_O3
F1_V3 -->|control / must| F1_O4
F1_V4 -->|address / must| F1_O7
F1_V5 -->|value / def-use / must| F1_O8
F1_V7 -->|value / def-use / must| F1_O1
F1_V7 -->|value / def-use / must| F1_O6
F1_O1 -->|value / def-use / must| F1_V1
F1_O2 -->|value / def-use / must| F1_V2
F1_O3 -->|value / def-use / must| F1_V3
F1_O6 -->|value / def-use / must| F1_V4
F1_O7 -->|value / def-use / must| F1_V5
F1_O8 -->|value / def-use / must| F1_V6
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

