# Global DFG Integration Report: InterproceduralUnknownPointerStoreKeepsMayAliasMemoryState

A direct writer stores 42 through its RCX pointer at +0x20. Its caller initializes p+0x20 to 10, passes a different unresolved pointer q, and reads p+0x20 after the call. Global DFG and Class Recovery must retain the historical 10 only as a MAY route beside an explicit unknown-store frontier.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["interprocedural_may_alias_writer<br/>ram:0xa20d00"])
CALL_F1(["interprocedural_unknown_alias_caller<br/>ram:0xa20e00"])
CALL_F1 -->|O5 at ram:0xa20e04 / listed candidate| CALL_F0
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-9efba882047a10c84803b2e0e5c79519ce843c8a475da25e1c7c6aecdc646eb0` (epoch 1) pinned to Global DFG target revision 3. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| interprocedural_may_alias_writer | none | no | none |
| interprocedural_unknown_alias_caller | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| interprocedural_may_alias_writer | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| interprocedural_unknown_alias_caller | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| interprocedural_may_alias_writer | ram:0xa20d00 | 1 | 3 | 6 | 0 | 1 | yes |
| interprocedural_unknown_alias_caller | ram:0xa20e00 | 2 | 9 | 13 | 1 | 2 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| interprocedural_unknown_alias_caller@ram:10620416/g:2/call:10620420:0 | interprocedural_may_alias_writer | `RCX` | No direct callee LOAD supplied | interprocedural_unknown_alias_caller SSA output V3 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function interprocedural_may_alias_writer

Entry: ram:0xa20d00; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void interprocedural_may_alias_writer(uint32_t *object) {
    *(uint32_t *)((char *)object + 0x20) = 42;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20d00 | 0 | INT_ADD | u_a20e00:8 | RCX, 0x20:8 |
| ram:0xa20d01 | 0 | STORE | — | 0x1:8, u_a20e00:8, 0x2a:4 |
| ram:0xa20d02 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xa20d00 … ram:0xa20d02\nops=3"]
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
F0_V2["V2 local entry\nRCX"]
class F0_V2 entryPoint;
F0_V3["V3 constant\n0x20:8\n0x20"]
class F0_V3 constantValue;
F0_V4["V4 constant\n0x1:8\n0x1"]
class F0_V4 constantValue;
F0_V5["V5 constant\n0x2a:4\n0x2a"]
class F0_V5 constantValue;
F0_V6["V6 constant\n0x0:8\n0x0"]
class F0_V6 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 STORE\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 RETURN\nB1"]
F0_V2 -->|input 0| F0_O1
F0_V3 -->|input 1| F0_O1
F0_V4 -->|input 0| F0_O2
F0_O1 -->|writes u_a20e00:8 / input 1| F0_O2
F0_V5 -->|input 2| F0_O2
F0_V6 -->|input 0| F0_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa20d00 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa20d01 + 0 | STORE | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0xa20d02 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a20e00:8 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x20:8 | — | 0x20 |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0x2a:4 | — | 0x2a |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_a20e00:8 |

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
| M1 | O2 | STORE | V1 | V5 | 4 | none observed | no |

## Function interprocedural_unknown_alias_caller

Entry: ram:0xa20e00; local graph revision: 2; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
uint32_t interprocedural_unknown_alias_caller(uint32_t *p, uint32_t *q) {
    p[8] = 10;
    interprocedural_may_alias_writer(q);
    return p[8];
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xa20e00 | 0 | COPY | u_a20f00:8 | RCX |
| ram:0xa20e01 | 0 | INT_ADD | u_a20f08:8 | u_a20f00:8, 0x20:8 |
| ram:0xa20e02 | 0 | STORE | — | 0x1:8, u_a20f08:8, 0xa:4 |
| ram:0xa20e03 | 0 | COPY | RCX | RDX |
| ram:0xa20e04 | 0 | CALL | — | 0xa20d00:8 |
| ram:0xa20e05 | 0 | INT_ADD | u_a20f10:8 | u_a20f00:8, 0x20:8 |
| ram:0xa20e06 | 0 | LOAD | u_a20f18:4 | 0x1:8, u_a20f10:8 |
| ram:0xa20e07 | 0 | COPY | RAX | u_a20f18:4 |
| ram:0xa20e08 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xa20e00 … ram:0xa20e04\nops=5"]
F1_B2["B2\nram:0xa20e05 … ram:0xa20e08\nops=4"]
F1_ENTRY -->|entry e1| F1_B1
F1_B1 -->|e2 unconditional / in-slot 0| F1_B2
class F1_ENTRY entryPoint;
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
F1_V3["V3 SSA output\nRCX"]
F1_V6["V6 SSA output\nRAX"]
F1_V7["V7 local entry\nRCX"]
class F1_V7 entryPoint;
F1_V8["V8 constant\n0x20:8\n0x20"]
class F1_V8 constantValue;
F1_V9["V9 constant\n0x1:8\n0x1"]
class F1_V9 constantValue;
F1_V10["V10 constant\n0xa:4\n0xa"]
class F1_V10 constantValue;
F1_V11["V11 local entry\nRDX"]
class F1_V11 entryPoint;
F1_V12["V12 constant\n0xa20d00:8\n0xa20d00"]
class F1_V12 constantValue;
F1_V13["V13 constant\n0x0:8\n0x0"]
class F1_V13 constantValue;
F1_O1["O1 COPY\nB1"]
F1_O2["O2 INT_ADD\nB1"]
F1_O3["O3 STORE\nB1"]
class F1_O3 loadStoreOperation;
F1_O4["O4 COPY\nB1"]
F1_O5["O5 CALL\nB1"]
F1_O6["O6 INT_ADD\nB2"]
F1_O7["O7 LOAD\nB2"]
class F1_O7 loadStoreOperation;
F1_O8["O8 COPY\nB2"]
F1_O9["O9 RETURN\nB2"]
F1_V7 -->|input 0| F1_O1
F1_O1 -->|writes u_a20f00:8 / input 0| F1_O2
F1_V8 -->|input 1| F1_O2
F1_V9 -->|input 0| F1_O3
F1_O2 -->|writes u_a20f08:8 / input 1| F1_O3
F1_V10 -->|input 2| F1_O3
F1_V11 -->|input 0| F1_O4
F1_O4 -->|writes RCX| F1_V3
F1_V12 -->|input 0| F1_O5
F1_O1 -->|writes u_a20f00:8 / input 0| F1_O6
F1_V8 -->|input 1| F1_O6
F1_V9 -->|input 0| F1_O7
F1_O6 -->|writes u_a20f10:8 / input 1| F1_O7
F1_O7 -->|writes u_a20f18:4 / input 0| F1_O8
F1_O8 -->|writes RAX| F1_V6
F1_V13 -->|input 0| F1_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xa20e00 + 0 | COPY | V7 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xa20e01 + 0 | INT_ADD | V1, V8 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xa20e02 + 0 | STORE | V9, V2, V10 | — | true | exact under CFG |
| O4 | B1 | ram:0xa20e03 + 0 | COPY | V11 | V3 | true | exact under CFG |
| O5 | B1 | ram:0xa20e04 + 0 | CALL | V12 | — | true | exact under CFG |
| O6 | B2 | ram:0xa20e05 + 0 | INT_ADD | V1, V8 | V4 | true | exact under CFG |
| O7 | B2 | ram:0xa20e06 + 0 | LOAD | V9, V4 | V5 | true | exact under CFG |
| O8 | B2 | ram:0xa20e07 + 0 | COPY | V5 | V6 | true | exact under CFG |
| O9 | B2 | ram:0xa20e08 + 0 | RETURN | V13 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_a20f00:8 | O1 | — |  | yes |
| V2 | SSA output | u_a20f08:8 | O2 | — |  | yes |
| V3 | SSA output | RCX | O4 | — |  | yes |
| V4 | SSA output | u_a20f10:8 | O6 | — |  | yes |
| V5 | SSA output | u_a20f18:4 | O7 | — |  | yes |
| V6 | SSA output | RAX | O8 | — |  | yes |
| V7 | local entry | RCX | — | — |  | yes |
| V8 | constant | 0x20:8 | — | 0x20 |  | yes |
| V9 | constant | 0x1:8 | — | 0x1 |  | yes |
| V10 | constant | 0xa:4 | — | 0xa |  | yes |
| V11 | local entry | RDX | — | — |  | yes |
| V12 | constant | 0xa20d00:8 | — | 0xa20d00 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 COPY input[0] | V7 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 INT_ADD input[0] | V1 | u_a20f00:8 |
| RCX (register offset 0x8, 8 bytes) | O3 STORE input[1] | V2 | u_a20f08:8 |
| RDX (register offset 0x10, 8 bytes) | O4 COPY input[0] | V11 | RDX (register offset 0x10, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V1 | u_a20f00:8 |
| RCX (register offset 0x8, 8 bytes) | O7 LOAD input[1] | V4 | u_a20f10:8 |
| RCX (register offset 0x8, 8 bytes) | O8 COPY input[0] | V5 | u_a20f18:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX (register offset 0x0, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX (register offset 0x10, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| interprocedural_unknown_alias_caller@ram:10620416/g:2/call:10620420:0 | 0 | O5 | V12 | 0xa20d00 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | STORE | V2 | V10 | 4 | none observed | no |
| M2 | O7 | LOAD | V4 | V5 | 4 | M1 | yes |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: interprocedural_may_alias_writer / V2 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **6**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("interprocedural_may_alias_writer / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 entryPointOrigin;
F1_V3(["interprocedural_unknown_alias_caller / V3 SSA output<br/>RCX<br/>def O4"])
F1_V11(["interprocedural_unknown_alias_caller / V11 local entry<br/>RDX"])
class F1_V11 entryPoint;
F1_O4["interprocedural_unknown_alias_caller / O4 COPY<br/>ram:0xa20e03<br/>writes RCX<br/>inputs RDX"]
F0_V2 -.->|call input / may| F1_V3
F1_O4 -->|value / def-use / must| F1_V11
F1_V3 -->|value / def-use / must| F1_O4
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["interprocedural_may_alias_writer / V1 SSA output<br/>u_a20e00:8<br/>def O1"])
F0_V2(("interprocedural_may_alias_writer / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 entryPointOrigin;
F0_O1["interprocedural_may_alias_writer / O1 INT_ADD<br/>ram:0xa20d00<br/>writes u_a20e00:8<br/>inputs RCX, 0x20:8"]
F0_O2["interprocedural_may_alias_writer / O2 STORE<br/>ram:0xa20d01<br/>inputs 0x1:8, u_a20e00:8, 0x2a:4"]
class F0_O2 loadStoreOperation;
F0_V1 -->|address / must| F0_O2
F0_V2 -->|value / def-use / must| F0_O1
F0_O1 -->|value / def-use / must| F0_V1
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

