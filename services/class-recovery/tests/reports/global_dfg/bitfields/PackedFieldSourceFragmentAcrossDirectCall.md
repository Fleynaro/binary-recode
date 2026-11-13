# Global DFG Integration Report: PackedFieldSourceFragmentAcrossDirectCall

The callee writes a qword at object+0x10. The caller reads the upper dword at object+0x14, then extracts bits [3,8). The memory fact must map source bits [32,64) to the dword container [0,32), while the selected field remains only [3,8) of that container.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["packed_interprocedural_memory_reader<br/>ram:0x826000"])
CALL_F1(["packed_interprocedural_memory_writer<br/>ram:0x826800"])
CALL_F0 -->|O2 at ram:0x826001 / listed candidate| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use an immutable analysis-owned view (epoch 1) pinned to Global DFG target revision 3. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| packed_interprocedural_memory_reader | test.msvc_x64.rdi_preserved.v1 | yes | none |
| packed_interprocedural_memory_writer | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| packed_interprocedural_memory_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| packed_interprocedural_memory_writer | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| packed_interprocedural_memory_reader | ram:0x826000 | 2 | 9 | 16 | 1 | 1 | yes |
| packed_interprocedural_memory_writer | ram:0x826800 | 1 | 3 | 6 | 0 | 1 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| packed_interprocedural_memory_reader@ram:8544256/g:2/call:8544257:0 | packed_interprocedural_memory_writer | `RCX` | No direct callee LOAD supplied | packed_interprocedural_memory_reader SSA output V2 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function packed_interprocedural_memory_reader

Entry: ram:0x826000; local graph revision: 2; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned int read_flag(Record *p) {
    write_wide_word(p);
    unsigned int upper = *(unsigned int *)((unsigned char *)p + 0x14);
    return (upper >> 3) & 0x1f;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x826000 | 0 | COPY | RCX | RDI |
| ram:0x826001 | 0 | CALL | — | 0x826800:8 |
| ram:0x826002 | 0 | INT_ADD | u_826100:8 | RDI, 0x14:8 |
| ram:0x826002 | 1 | LOAD | u_826108:4 | 0x1:8, u_826100:8 |
| ram:0x826002 | 2 | INT_RIGHT | u_826110:4 | u_826108:4, 0x3:4 |
| ram:0x826002 | 3 | INT_AND | u_826118:4 | u_826110:4, 0x1f:4 |
| ram:0x826002 | 4 | INT_ADD | u_826120:4 | u_826118:4, 0x1:4 |
| ram:0x826002 | 5 | COPY | register:0x0:4 | u_826120:4 |
| ram:0x826002 | 6 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x826000 … ram:0x826001\nops=2"]
F0_B2["B2\nram:0x826002 … ram:0x826002\nops=7"]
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
F0_V1["V1 call effect\nRDI"]
F0_V2["V2 SSA output\nRCX"]
F0_V8["V8 SSA output\nregister:0x0:4"]
F0_V9["V9 local entry\nRDI"]
class F0_V9 entryPoint;
F0_V10["V10 constant\n0x826800:8\n0x826800"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x14:8\n0x14"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x1:8\n0x1"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x3:4\n0x3"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x1f:4\n0x1f"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x1:4\n0x1"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x0:8\n0x0"]
class F0_V16 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 CALL\nB1"]
F0_O3["O3 INT_ADD\nB2"]
F0_O4["O4 LOAD\nB2"]
class F0_O4 loadStoreOperation;
F0_O5["O5 INT_RIGHT\nB2"]
F0_O6["O6 INT_AND\nB2"]
F0_O7["O7 INT_ADD\nB2"]
F0_O8["O8 COPY\nB2"]
F0_O9["O9 RETURN\nB2"]
F0_V9 -->|input 0| F0_O1
F0_O1 -->|writes RCX| F0_V2
F0_V10 -->|input 0| F0_O2
F0_V1 -->|input 0| F0_O3
F0_V11 -->|input 1| F0_O3
F0_V12 -->|input 0| F0_O4
F0_O3 -->|writes u_826100:8 / input 1| F0_O4
F0_O4 -->|writes u_826108:4 / input 0| F0_O5
F0_V13 -->|input 1| F0_O5
F0_O5 -->|writes u_826110:4 / input 0| F0_O6
F0_V14 -->|input 1| F0_O6
F0_O6 -->|writes u_826118:4 / input 0| F0_O7
F0_V15 -->|input 1| F0_O7
F0_O7 -->|writes u_826120:4 / input 0| F0_O8
F0_O8 -->|writes register:0x0:4| F0_V8
F0_V16 -->|input 0| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x826000 + 0 | COPY | V9 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x826001 + 0 | CALL | V10 | — | true | exact under CFG |
| O3 | B2 | ram:0x826002 + 0 | INT_ADD | V1, V11 | V3 | true | exact under CFG |
| O4 | B2 | ram:0x826002 + 1 | LOAD | V12, V3 | V4 | true | exact under CFG |
| O5 | B2 | ram:0x826002 + 2 | INT_RIGHT | V4, V13 | V5 | true | exact under CFG |
| O6 | B2 | ram:0x826002 + 3 | INT_AND | V5, V14 | V6 | true | exact under CFG |
| O7 | B2 | ram:0x826002 + 4 | INT_ADD | V6, V15 | V7 | true | exact under CFG |
| O8 | B2 | ram:0x826002 + 5 | COPY | V7 | V8 | true | exact under CFG |
| O9 | B2 | ram:0x826002 + 6 | RETURN | V16 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RDI | O2 | — |  | yes |
| V2 | SSA output | RCX | O1 | — |  | yes |
| V3 | SSA output | u_826100:8 | O3 | — |  | yes |
| V4 | SSA output | u_826108:4 | O4 | — |  | yes |
| V5 | SSA output | u_826110:4 | O5 | — |  | yes |
| V6 | SSA output | u_826118:4 | O6 | — |  | yes |
| V7 | SSA output | u_826120:4 | O7 | — |  | yes |
| V8 | SSA output | register:0x0:4 | O8 | — |  | yes |
| V9 | local entry | RDI | — | — |  | yes |
| V10 | constant | 0x826800:8 | — | 0x826800 |  | yes |
| V11 | constant | 0x14:8 | — | 0x14 |  | yes |
| V12 | constant | 0x1:8 | — | 0x1 |  | yes |
| V13 | constant | 0x3:4 | — | 0x3 |  | yes |
| V14 | constant | 0x1f:4 | — | 0x1f |  | yes |
| V15 | constant | 0x1:4 | — | 0x1 |  | yes |
| V16 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDI (register offset 0x38, 8 bytes) | O1 COPY input[0] | V9 | RDI (register offset 0x38, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RDI (register offset 0x38, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| packed_interprocedural_memory_reader@ram:8544256/g:2/call:8544257:0 | 0 | O2 | V10 | 0x826800 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O4 | LOAD | V3 | V4 | 4 | none observed | yes |

## Function packed_interprocedural_memory_writer

Entry: ram:0x826800; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void write_wide_word(Record *p) {
    *(unsigned long long *)((unsigned char *)p + 0x10) = 0x1122334455667788;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x826800 | 0 | INT_ADD | u_826900:8 | RCX, 0x10:8 |
| ram:0x826800 | 1 | STORE | — | 0x1:8, u_826900:8, 0x1122334455667788:8 |
| ram:0x826800 | 2 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x826800 … ram:0x826800\nops=3"]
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
F1_V2["V2 local entry\nRCX"]
class F1_V2 entryPoint;
F1_V3["V3 constant\n0x10:8\n0x10"]
class F1_V3 constantValue;
F1_V4["V4 constant\n0x1:8\n0x1"]
class F1_V4 constantValue;
F1_V5["V5 constant\n0x1122334455667788:8\n0x1122334455667788"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 STORE\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 RETURN\nB1"]
F1_V2 -->|input 0| F1_O1
F1_V3 -->|input 1| F1_O1
F1_V4 -->|input 0| F1_O2
F1_O1 -->|writes u_826900:8 / input 1| F1_O2
F1_V5 -->|input 2| F1_O2
F1_V6 -->|input 0| F1_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x826800 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x826800 + 1 | STORE | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0x826800 + 2 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_826900:8 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x10:8 | — | 0x10 |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | constant | 0x1122334455667788:8 | — | 0x1122334455667788 |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_826900:8 |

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
| M1 | O2 | STORE | V1 | V5 | 8 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: packed_interprocedural_memory_writer / V2 local entry / RCX

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **6**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(["packed_interprocedural_memory_reader / V2 SSA output<br/>RCX<br/>def O1"])
F0_V9(["packed_interprocedural_memory_reader / V9 local entry<br/>RDI"])
class F0_V9 entryPoint;
F0_O1["packed_interprocedural_memory_reader / O1 COPY<br/>ram:0x826000<br/>writes RCX<br/>inputs RDI"]
F1_V2(("packed_interprocedural_memory_writer / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 entryPointOrigin;
F1_V2 -.->|call input / may| F0_V2
F0_O1 -->|value / def-use / must| F0_V9
F0_V2 -->|value / def-use / must| F0_O1
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **4**; nodes: **4**; edges: **3**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["packed_interprocedural_memory_writer / V1 SSA output<br/>u_826900:8<br/>def O1"])
F1_V2(("packed_interprocedural_memory_writer / V2 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 entryPointOrigin;
F1_O1["packed_interprocedural_memory_writer / O1 INT_ADD<br/>ram:0x826800<br/>writes u_826900:8<br/>inputs RCX, 0x10:8"]
F1_O2["packed_interprocedural_memory_writer / O2 STORE<br/>ram:0x826800<br/>inputs 0x1:8, u_826900:8, 0x1122334455667788:8"]
class F1_O2 loadStoreOperation;
F1_V1 -->|address / must| F1_O2
F1_V2 -->|value / def-use / must| F1_O1
F1_O1 -->|value / def-use / must| F1_V1
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: packed_interprocedural_memory_writer / V5 / 0x1122334455667788:8 / selected bits [32,64)

#### Backward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **1**; transitions: **0**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["packed_interprocedural_memory_writer / V5 constant<br/>0x1122334455667788:8<br/>0x1122334455667788<br/>selected bits [32,64&#41;<br/>[TRAVERSAL ORIGIN]"])
class VF0_B_N0 constantValueOrigin;
classDef constantValueOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **6**; transitions: **6**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N6(["packed_interprocedural_memory_reader / V4 SSA output<br/>u_826108:4<br/>def O4<br/>selected bits [0,32&#41;"])
VF0_F_N1(["packed_interprocedural_memory_reader / V4 SSA output<br/>u_826108:4<br/>def O4<br/>selected bits [3,32&#41;"])
VF0_F_N0(["packed_interprocedural_memory_reader / V5 SSA output<br/>u_826110:4<br/>def O5<br/>selected bits [0,29&#41;"])
VF0_F_N3(["packed_interprocedural_memory_reader / V5 SSA output<br/>u_826110:4<br/>def O5<br/>selected bits [0,5&#41;"])
VF0_F_N2(["packed_interprocedural_memory_reader / V6 SSA output<br/>u_826118:4<br/>def O6<br/>selected bits [0,5&#41;"])
VF0_F_N4(["packed_interprocedural_memory_reader / V7 SSA output<br/>u_826120:4<br/>def O7<br/>selected bits [0,32&#41;"])
VF0_F_N5(["packed_interprocedural_memory_reader / V8 SSA output<br/>register:0x0:4<br/>def O8<br/>selected bits [0,32&#41;"])
VF0_F_N8(["packed_interprocedural_memory_writer / O2 STORE<br/>ram:0x826800<br/>inputs 0x1:8, u_826900:8, 0x1122334455667788:8<br/>selected bits [32,64&#41;"])
VF0_F_N7(["packed_interprocedural_memory_writer / V5 constant<br/>0x1122334455667788:8<br/>0x1122334455667788<br/>selected bits [32,64&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_F_N1 -->|extract/compose / source bits &#91;3,32&#41; to destination bits &#91;0,29&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / guard target&#40;packed_interprocedural_memory_writer@ram:8546304&#41; &amp;&amp; true / calls packed_interprocedural_memory_reader@ram:8544256/g:2/call:8544257:0 / witnessed by packed_interprocedural_memory_reader / O5 INT_RIGHT<br/>ram:0x826002<br/>writes u_826110:4<br/>inputs u_826108:4, 0x3:4| VF0_F_N0
VF0_F_N3 -->|exact identity / source bits &#91;0,5&#41; to destination bits &#91;0,5&#41; / INT_AND / role payload / INT_AND constant-bit mapping / guard target&#40;packed_interprocedural_memory_writer@ram:8546304&#41; &amp;&amp; true / calls packed_interprocedural_memory_reader@ram:8544256/g:2/call:8544257:0 / witnessed by packed_interprocedural_memory_reader / O6 INT_AND<br/>ram:0x826002<br/>writes u_826118:4<br/>inputs u_826110:4, 0x1f:4| VF0_F_N2
VF0_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,5&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / guard target&#40;packed_interprocedural_memory_writer@ram:8546304&#41; &amp;&amp; true / calls packed_interprocedural_memory_reader@ram:8544256/g:2/call:8544257:0 / witnessed by packed_interprocedural_memory_reader / O7 INT_ADD<br/>ram:0x826002<br/>writes u_826120:4<br/>inputs u_826118:4, 0x1:4| VF0_F_N4
VF0_F_N4 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / COPY / role payload / COPY / guard target&#40;packed_interprocedural_memory_writer@ram:8546304&#41; &amp;&amp; true / calls packed_interprocedural_memory_reader@ram:8544256/g:2/call:8544257:0 / witnessed by packed_interprocedural_memory_reader / O8 COPY<br/>ram:0x826002<br/>writes register:0x0:4<br/>inputs u_826120:4| VF0_F_N5
VF0_F_N7 -->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / LOAD / role payload / Memory fragment projected through explicit byte order / guard target&#40;packed_interprocedural_memory_writer@ram:8546304&#41; &amp;&amp; true / calls packed_interprocedural_memory_reader@ram:8544256/g:2/call:8544257:0 / witnessed by packed_interprocedural_memory_reader / O4 LOAD<br/>ram:0x826002<br/>writes u_826108:4<br/>inputs 0x1:8, u_826100:8, packed_interprocedural_memory_writer / O2 STORE<br/>ram:0x826800<br/>inputs 0x1:8, u_826900:8, 0x1122334455667788:8, packed_interprocedural_memory_reader / O2 CALL<br/>ram:0x826001<br/>inputs 0x826800:8| VF0_F_N6
VF0_F_N7 -->|exact identity / source bits &#91;32,64&#41; to destination bits &#91;32,64&#41; / STORE / role payload / STORE consumes these payload bits; the address is a separate role / witnessed by packed_interprocedural_memory_writer / O2 STORE<br/>ram:0x826800<br/>inputs 0x1:8, u_826900:8, 0x1122334455667788:8| VF0_F_N8
class VF0_F_N7 constantValueOrigin;
class VF0_F_N8 loadStoreOperation;
classDef constantValueOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 2: packed_interprocedural_memory_reader / V4 / u_826108:4 / selected bits [0,32)

#### Backward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **2**; transitions: **1**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N0(["packed_interprocedural_memory_reader / V4 SSA output<br/>u_826108:4<br/>def O4<br/>selected bits [0,32&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_N1(["packed_interprocedural_memory_writer / V5 constant<br/>0x1122334455667788:8<br/>0x1122334455667788<br/>selected bits [32,64&#41;"])
VF1_B_N0 -->|extract/compose / source bits &#91;32,64&#41; to destination bits &#91;0,32&#41; / LOAD / role payload / Memory fragment projected through explicit byte order / guard target&#40;packed_interprocedural_memory_writer@ram:8546304&#41; &amp;&amp; true / calls packed_interprocedural_memory_reader@ram:8544256/g:2/call:8544257:0 / witnessed by packed_interprocedural_memory_reader / O4 LOAD<br/>ram:0x826002<br/>writes u_826108:4<br/>inputs 0x1:8, u_826100:8, packed_interprocedural_memory_writer / O2 STORE<br/>ram:0x826800<br/>inputs 0x1:8, u_826900:8, 0x1122334455667788:8, packed_interprocedural_memory_reader / O2 CALL<br/>ram:0x826001<br/>inputs 0x826800:8| VF1_B_N1
class VF1_B_N0 valueFlowOrigin;
class VF1_B_N1 constantValue;
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **5**; transitions: **4**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N1(["packed_interprocedural_memory_reader / V4 SSA output<br/>u_826108:4<br/>def O4<br/>selected bits [3,32&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF1_F_N0(["packed_interprocedural_memory_reader / V5 SSA output<br/>u_826110:4<br/>def O5<br/>selected bits [0,29&#41;"])
VF1_F_N3(["packed_interprocedural_memory_reader / V5 SSA output<br/>u_826110:4<br/>def O5<br/>selected bits [0,5&#41;"])
VF1_F_N2(["packed_interprocedural_memory_reader / V6 SSA output<br/>u_826118:4<br/>def O6<br/>selected bits [0,5&#41;"])
VF1_F_N4(["packed_interprocedural_memory_reader / V7 SSA output<br/>u_826120:4<br/>def O7<br/>selected bits [0,32&#41;"])
VF1_F_N5(["packed_interprocedural_memory_reader / V8 SSA output<br/>register:0x0:4<br/>def O8<br/>selected bits [0,32&#41;"])
VF1_F_N1 -->|extract/compose / source bits &#91;3,32&#41; to destination bits &#91;0,29&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by packed_interprocedural_memory_reader / O5 INT_RIGHT<br/>ram:0x826002<br/>writes u_826110:4<br/>inputs u_826108:4, 0x3:4| VF1_F_N0
VF1_F_N3 -->|exact identity / source bits &#91;0,5&#41; to destination bits &#91;0,5&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by packed_interprocedural_memory_reader / O6 INT_AND<br/>ram:0x826002<br/>writes u_826118:4<br/>inputs u_826110:4, 0x1f:4| VF1_F_N2
VF1_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,5&#41; to destination bits &#91;0,32&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by packed_interprocedural_memory_reader / O7 INT_ADD<br/>ram:0x826002<br/>writes u_826120:4<br/>inputs u_826118:4, 0x1:4| VF1_F_N4
VF1_F_N4 -->|exact identity / source bits &#91;0,32&#41; to destination bits &#91;0,32&#41; / COPY / role payload / COPY / witnessed by packed_interprocedural_memory_reader / O8 COPY<br/>ram:0x826002<br/>writes register:0x0:4<br/>inputs u_826120:4| VF1_F_N5
class VF1_F_N1 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
