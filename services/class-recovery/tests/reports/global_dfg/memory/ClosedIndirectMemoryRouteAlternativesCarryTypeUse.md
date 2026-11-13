# Global DFG Integration Report: ClosedIndirectMemoryRouteAlternativesCarryTypeUse

An unresolved CALLIND expression has two exhaustively supplied writer targets. Both write the same receiver-relative +0x10 field, and the caller reads it as f32. Each STORE alternative should receive the reader's type-use evidence with its own route, support, and MAY certainty.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["indirect_memory_type_reader<br/>ram:0x832000"])
CALL_F1(["indirect_memory_type_writer<br/>ram:0x832800"])
CALL_F2(["indirect_memory_type_writer_b<br/>ram:0x833000"])
CALL_F0 -->|O2 at ram:0x832001 / listed candidate| CALL_F1
CALL_F0 -->|O2 at ram:0x832001 / listed candidate| CALL_F2
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use an immutable analysis-owned view (epoch 1) pinned to Global DFG target revision 4. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| indirect_memory_type_reader | test.msvc_x64.rdi_preserved.v1 | yes | none |
| indirect_memory_type_writer | none | no | none |
| indirect_memory_type_writer_b | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| indirect_memory_type_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| indirect_memory_type_writer | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| indirect_memory_type_writer_b | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| indirect_memory_type_reader | ram:0x832000 | 2 | 7 | 12 | 1 | 1 | yes |
| indirect_memory_type_writer | ram:0x832800 | 1 | 3 | 6 | 0 | 1 | yes |
| indirect_memory_type_writer_b | ram:0x833000 | 1 | 3 | 6 | 0 | 1 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| indirect_memory_type_reader@ram:8593408/g:3/call:8593409:0 | indirect_memory_type_writer | `RCX` | No direct callee LOAD supplied | indirect_memory_type_reader SSA output V2 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| indirect_memory_type_reader@ram:8593408/g:3/call:8593409:0 | indirect_memory_type_writer | `XMM0` | No direct callee LOAD supplied | local entry (`register:0x100:4`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |
| indirect_memory_type_reader@ram:8593408/g:3/call:8593409:0 | indirect_memory_type_writer_b | `RCX` | No direct callee LOAD supplied | indirect_memory_type_reader SSA output V2 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| indirect_memory_type_reader@ram:8593408/g:3/call:8593409:0 | indirect_memory_type_writer_b | `XMM0` | No direct callee LOAD supplied | local entry (`register:0x100:4`): ImplicitEntryRef; no persistent local node | No exact caller STORE in query provenance | complete |

## Function indirect_memory_type_reader

Entry: ram:0x832000; local graph revision: 3; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Sample { float field_0x10; };
float read_after_dispatch(Sample *p, float value) {
    dispatch_writer_a_or_b(p, value);
    return p->field_0x10 * 2.0f;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x832000 | 0 | COPY | RCX | RDI |
| ram:0x832001 | 0 | CALLIND | — | register:0x50:8 |
| ram:0x832002 | 0 | INT_ADD | u_832108:8 | RDI, 0x10:8 |
| ram:0x832002 | 1 | LOAD | u_832110:4 | 0x1:8, u_832108:8 |
| ram:0x832002 | 2 | FLOAT_MULT | u_832118:4 | u_832110:4, 0x40000000:4 |
| ram:0x832002 | 3 | COPY | register:0x0:4 | u_832118:4 |
| ram:0x832002 | 4 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x832000 … ram:0x832001\nops=2"]
F0_B2["B2\nram:0x832002 … ram:0x832002\nops=5"]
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
F0_V6["V6 SSA output\nregister:0x0:4"]
F0_V7["V7 local entry\nRDI"]
class F0_V7 entryPoint;
F0_V8["V8 local entry\nregister:0x50:8"]
class F0_V8 entryPoint;
F0_V9["V9 constant\n0x10:8\n0x10"]
class F0_V9 constantValue;
F0_V10["V10 constant\n0x1:8\n0x1"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x40000000:4\n0x40000000"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x0:8\n0x0"]
class F0_V12 constantValue;
F0_O1["O1 COPY\nB1"]
F0_O2["O2 CALLIND\nB1"]
F0_O3["O3 INT_ADD\nB2"]
F0_O4["O4 LOAD\nB2"]
class F0_O4 loadStoreOperation;
F0_O5["O5 FLOAT_MULT\nB2"]
F0_O6["O6 COPY\nB2"]
F0_O7["O7 RETURN\nB2"]
F0_V7 -->|input 0| F0_O1
F0_O1 -->|writes RCX| F0_V2
F0_V8 -->|input 0| F0_O2
F0_V1 -->|input 0| F0_O3
F0_V9 -->|input 1| F0_O3
F0_V10 -->|input 0| F0_O4
F0_O3 -->|writes u_832108:8 / input 1| F0_O4
F0_O4 -->|writes u_832110:4 / input 0| F0_O5
F0_V11 -->|input 1| F0_O5
F0_O5 -->|writes u_832118:4 / input 0| F0_O6
F0_O6 -->|writes register:0x0:4| F0_V6
F0_V12 -->|input 0| F0_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x832000 + 0 | COPY | V7 | V2 | true | exact under CFG |
| O2 | B1 | ram:0x832001 + 0 | CALLIND | V8 | — | true | exact under CFG |
| O3 | B2 | ram:0x832002 + 0 | INT_ADD | V1, V9 | V3 | true | exact under CFG |
| O4 | B2 | ram:0x832002 + 1 | LOAD | V10, V3 | V4 | true | exact under CFG |
| O5 | B2 | ram:0x832002 + 2 | FLOAT_MULT | V4, V11 | V5 | true | exact under CFG |
| O6 | B2 | ram:0x832002 + 3 | COPY | V5 | V6 | true | exact under CFG |
| O7 | B2 | ram:0x832002 + 4 | RETURN | V12 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | call effect | RDI | O2 | — |  | yes |
| V2 | SSA output | RCX | O1 | — |  | yes |
| V3 | SSA output | u_832108:8 | O3 | — |  | yes |
| V4 | SSA output | u_832110:4 | O4 | — |  | yes |
| V5 | SSA output | u_832118:4 | O5 | — |  | yes |
| V6 | SSA output | register:0x0:4 | O6 | — |  | yes |
| V7 | local entry | RDI | — | — |  | yes |
| V8 | local entry | register:0x50:8 | — | — |  | yes |
| V9 | constant | 0x10:8 | — | 0x10 |  | yes |
| V10 | constant | 0x1:8 | — | 0x1 |  | yes |
| V11 | constant | 0x40000000:4 | — | 0x40000000 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDI (register offset 0x38, 8 bytes) | O1 COPY input[0] | V7 | RDI (register offset 0x38, 8 bytes) |
| unnamed register slice (register offset 0x50, 8 bytes) | O2 CALLIND input[0] | V8 | unnamed register slice (register offset 0x50, 8 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| RDI (register offset 0x38, 8 bytes) | must read | Exact range and 8 byte facts agree |
| unnamed register slice (register offset 0x50, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| indirect_memory_type_reader@ram:8593408/g:3/call:8593409:0 | 1 | O2 | V8 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O4 | LOAD | V3 | V4 | 4 | none observed | yes |

## Function indirect_memory_type_writer

Entry: ram:0x832800; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Sample { float field_0x10; };
void indirect_memory_type_writer(Sample *p, float value) { p->field_0x10 = value; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x832800 | 0 | INT_ADD | u_832900:8 | RCX, 0x10:8 |
| ram:0x832800 | 1 | STORE | — | 0x1:8, u_832900:8, XMM0 |
| ram:0x832800 | 2 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x832800 … ram:0x832800\nops=3"]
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
F1_V5["V5 local entry\nXMM0"]
class F1_V5 entryPoint;
F1_V6["V6 constant\n0x0:8\n0x0"]
class F1_V6 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 STORE\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 RETURN\nB1"]
F1_V2 -->|input 0| F1_O1
F1_V3 -->|input 1| F1_O1
F1_V4 -->|input 0| F1_O2
F1_O1 -->|writes u_832900:8 / input 1| F1_O2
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
| O1 | B1 | ram:0x832800 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x832800 + 1 | STORE | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0x832800 + 2 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_832900:8 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x10:8 | — | 0x10 |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | local entry | XMM0 | — | — |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_832900:8 |
| XMM0 (register offset 0x100, 4 bytes) | O2 STORE input[2] | V5 | XMM0 (register offset 0x100, 4 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| XMM0 (register offset 0x100, 4 bytes) | must read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V5 | 4 | none observed | no |

## Function indirect_memory_type_writer_b

Entry: ram:0x833000; local graph revision: 2; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Sample { float field_0x10; };
void indirect_memory_type_writer_b(Sample *p, float value) { p->field_0x10 = value; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x833000 | 0 | INT_ADD | u_833100:8 | RCX, 0x10:8 |
| ram:0x833000 | 1 | STORE | — | 0x1:8, u_833100:8, XMM0 |
| ram:0x833000 | 2 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x833000 … ram:0x833000\nops=3"]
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
F2_V2["V2 local entry\nRCX"]
class F2_V2 entryPoint;
F2_V3["V3 constant\n0x10:8\n0x10"]
class F2_V3 constantValue;
F2_V4["V4 constant\n0x1:8\n0x1"]
class F2_V4 constantValue;
F2_V5["V5 local entry\nXMM0"]
class F2_V5 entryPoint;
F2_V6["V6 constant\n0x0:8\n0x0"]
class F2_V6 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 STORE\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 RETURN\nB1"]
F2_V2 -->|input 0| F2_O1
F2_V3 -->|input 1| F2_O1
F2_V4 -->|input 0| F2_O2
F2_O1 -->|writes u_833100:8 / input 1| F2_O2
F2_V5 -->|input 2| F2_O2
F2_V6 -->|input 0| F2_O3
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x833000 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x833000 + 1 | STORE | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0x833000 + 2 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_833100:8 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x10:8 | — | 0x10 |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | local entry | XMM0 | — | — |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_833100:8 |
| XMM0 (register offset 0x100, 4 bytes) | O2 STORE input[2] | V5 | XMM0 (register offset 0x100, 4 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| XMM0 (register offset 0x100, 4 bytes) | must read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V5 | 4 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: indirect_memory_type_reader / V4 SSA output / u_832110:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **14**; nodes: **10**; edges: **9**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["indirect_memory_type_reader / V1 call effect<br/>RDI<br/>def O2"])
F0_V3(["indirect_memory_type_reader / V3 SSA output<br/>u_832108:8<br/>def O3"])
F0_V4(("indirect_memory_type_reader / V4 SSA output<br/>u_832110:4<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V7(["indirect_memory_type_reader / V7 local entry<br/>RDI"])
class F0_V7 entryPoint;
F0_V8(["indirect_memory_type_reader / V8 local entry<br/>register:0x50:8"])
class F0_V8 entryPoint;
F0_V9(["indirect_memory_type_reader / V9 constant<br/>0x10:8<br/>0x10"])
class F0_V9 constantValue;
F0_V10(["indirect_memory_type_reader / V10 constant<br/>0x1:8<br/>0x1"])
class F0_V10 constantValue;
F0_O2["indirect_memory_type_reader / O2 CALLIND<br/>ram:0x832001<br/>inputs register:0x50:8"]
F0_O3["indirect_memory_type_reader / O3 INT_ADD<br/>ram:0x832002<br/>writes u_832108:8<br/>inputs RDI, 0x10:8"]
F0_O4["indirect_memory_type_reader / O4 LOAD<br/>ram:0x832002<br/>writes u_832110:4<br/>inputs 0x1:8, u_832108:8"]
class F0_O4 loadStoreOperation;
F0_O3 -->|value / def-use / must| F0_V1
F0_O4 -->|address / must| F0_V3
F0_V1 -.->|call effect / return state / may| F0_V7
F0_O2 -->|value / def-use / must| F0_V8
F0_O3 -->|value / def-use / must| F0_V9
F0_O4 -->|value / def-use / must| F0_V10
F0_O4 -->|memory contents / must| F0_O2
F0_V3 -->|value / def-use / must| F0_O3
F0_V4 -->|value / def-use / must| F0_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(("indirect_memory_type_reader / V4 SSA output<br/>u_832110:4<br/>def O4<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V5(["indirect_memory_type_reader / V5 SSA output<br/>u_832118:4<br/>def O5"])
F0_V6(["indirect_memory_type_reader / V6 SSA output<br/>register:0x0:4<br/>def O6"])
F0_O5["indirect_memory_type_reader / O5 FLOAT_MULT<br/>ram:0x832002<br/>writes u_832118:4<br/>inputs u_832110:4, 0x40000000:4"]
F0_O6["indirect_memory_type_reader / O6 COPY<br/>ram:0x832002<br/>writes register:0x0:4<br/>inputs u_832118:4"]
F0_V4 -->|value / def-use / must| F0_O5
F0_V5 -->|value / def-use / must| F0_O6
F0_O5 -->|value / def-use / must| F0_V5
F0_O6 -->|value / def-use / must| F0_V6
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
