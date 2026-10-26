# Global DFG Integration Report: SharedCrossFunctionFieldSlotCarriesTypeUse

Two separate helpers access the same exact unguarded field through one caller-owned object view. The slot constraint carries the reader's floating-point use to the writer value while preserving separate machine values and operation provenance.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["read_shared_float_field<br/>ram:0x846800"])
CALL_F1(["write_shared_float_field<br/>ram:0x846900"])
CALL_F2(["use_shared_float_field<br/>ram:0x846700"])
CALL_F2 -->|O3 at ram:0x846702 / direct| CALL_F0
CALL_F2 -->|O6 at ram:0x846705 / direct| CALL_F1
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-fd11d817095febd212f5f8e9e373c90504f22de9e958630a1e9396c9e4c0a2b5` (epoch 1) pinned to Global DFG target revision 3. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| read_shared_float_field | none | no | none |
| write_shared_float_field | none | no | none |
| use_shared_float_field | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| read_shared_float_field | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| write_shared_float_field | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| use_shared_float_field | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| read_shared_float_field | ram:0x846800 | 1 | 5 | 9 | 0 | 1 | yes |
| write_shared_float_field | ram:0x846900 | 1 | 3 | 6 | 0 | 1 | yes |
| use_shared_float_field | ram:0x846700 | 3 | 7 | 9 | 2 | 0 | yes |

## Query observations


### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| use_shared_float_field@ram:8677120/g:3/call:8677122:0 | read_shared_float_field | `RCX` | No direct callee LOAD supplied | use_shared_float_field SSA output V2 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| use_shared_float_field@ram:8677120/g:3/call:8677125:0 | write_shared_float_field | `RCX` | No direct callee LOAD supplied | use_shared_float_field SSA output V3 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| use_shared_float_field@ram:8677120/g:3/call:8677125:0 | write_shared_float_field | `XMM1` | No direct callee LOAD supplied | use_shared_float_field SSA output V4 (`XMM1`): local SSA value | No exact caller STORE in query provenance | complete |

## Function read_shared_float_field

Entry: ram:0x846800; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
float read_shared_float_field(const Record *p) {
    return p->field_0x10 * 2.0f;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x846800 | 0 | INT_ADD | u_846900:8 | RCX, 0x10:8 |
| ram:0x846801 | 0 | LOAD | u_846908:4 | 0x1:8, u_846900:8 |
| ram:0x846802 | 0 | FLOAT_MULT | u_846910:4 | u_846908:4, 0x40000000:4 |
| ram:0x846803 | 0 | COPY | XMM0 | u_846910:4 |
| ram:0x846804 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x846800 … ram:0x846804\nops=5"]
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
F0_V4["V4 SSA output\nXMM0"]
F0_V5["V5 local entry\nRCX"]
class F0_V5 entryPoint;
F0_V6["V6 constant\n0x10:8\n0x10"]
class F0_V6 constantValue;
F0_V7["V7 constant\n0x1:8\n0x1"]
class F0_V7 constantValue;
F0_V8["V8 constant\n0x40000000:4\n0x40000000"]
class F0_V8 constantValue;
F0_V9["V9 constant\n0x0:8\n0x0"]
class F0_V9 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 FLOAT_MULT\nB1"]
F0_O4["O4 COPY\nB1"]
F0_O5["O5 RETURN\nB1"]
F0_V5 -->|input 0| F0_O1
F0_V6 -->|input 1| F0_O1
F0_V7 -->|input 0| F0_O2
F0_O1 -->|writes u_846900:8 / input 1| F0_O2
F0_O2 -->|writes u_846908:4 / input 0| F0_O3
F0_V8 -->|input 1| F0_O3
F0_O3 -->|writes u_846910:4 / input 0| F0_O4
F0_O4 -->|writes XMM0| F0_V4
F0_V9 -->|input 0| F0_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x846800 + 0 | INT_ADD | V5, V6 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x846801 + 0 | LOAD | V7, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x846802 + 0 | FLOAT_MULT | V2, V8 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x846803 + 0 | COPY | V3 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x846804 + 0 | RETURN | V9 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_846900:8 | O1 | — |  | yes |
| V2 | SSA output | u_846908:4 | O2 | — |  | yes |
| V3 | SSA output | u_846910:4 | O3 | — |  | yes |
| V4 | SSA output | XMM0 | O4 | — |  | yes |
| V5 | local entry | RCX | — | — |  | yes |
| V6 | constant | 0x10:8 | — | 0x10 |  | yes |
| V7 | constant | 0x1:8 | — | 0x1 |  | yes |
| V8 | constant | 0x40000000:4 | — | 0x40000000 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V5 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_846900:8 |
| RCX (register offset 0x8, 8 bytes) | O3 FLOAT_MULT input[0] | V2 | u_846908:4 |
| RCX (register offset 0x8, 8 bytes) | O4 COPY input[0] | V3 | u_846910:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| XMM0 (register offset 0x100, 4 bytes) | proven no | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |

## Function write_shared_float_field

Entry: ram:0x846900; local graph revision: 2; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void write_shared_float_field(Record *p, float value) {
    p->field_0x10 = value;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x846900 | 0 | INT_ADD | u_846a00:8 | RCX, 0x10:8 |
| ram:0x846901 | 0 | STORE | — | 0x1:8, u_846a00:8, XMM1 |
| ram:0x846902 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x846900 … ram:0x846902\nops=3"]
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
F1_V5["V5 local entry\nXMM1"]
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
F1_O1 -->|writes u_846a00:8 / input 1| F1_O2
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
| O1 | B1 | ram:0x846900 + 0 | INT_ADD | V2, V3 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x846901 + 0 | STORE | V4, V1, V5 | — | true | exact under CFG |
| O3 | B1 | ram:0x846902 + 0 | RETURN | V6 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_846a00:8 | O1 | — |  | yes |
| V2 | local entry | RCX | — | — |  | yes |
| V3 | constant | 0x10:8 | — | 0x10 |  | yes |
| V4 | constant | 0x1:8 | — | 0x1 |  | yes |
| V5 | local entry | XMM1 | — | — |  | yes |
| V6 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V2 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_846a00:8 |
| XMM1 (register offset 0x108, 4 bytes) | O2 STORE input[2] | V5 | XMM1 (register offset 0x108, 4 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| XMM1 (register offset 0x108, 4 bytes) | must read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V5 | 4 | none observed | no |

## Function use_shared_float_field

Entry: ram:0x846700; local graph revision: 3; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void use_shared_float_field(Record *p) {
    (void)read_shared_float_field(p);
    write_shared_float_field(p, 1.0f);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x846700 | 0 | COPY | u_846800:8 | 0x920000:8 |
| ram:0x846701 | 0 | COPY | RCX | u_846800:8 |
| ram:0x846702 | 0 | CALL | — | 0x846800:8 |
| ram:0x846703 | 0 | COPY | RCX | u_846800:8 |
| ram:0x846704 | 0 | COPY | XMM1 | 0x3f800000:4 |
| ram:0x846705 | 0 | CALL | — | 0x846900:8 |
| ram:0x846706 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x846700 … ram:0x846702\nops=3"]
F2_B2["B2\nram:0x846703 … ram:0x846705\nops=3"]
F2_B3["B3\nram:0x846706 … ram:0x846706\nops=1"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 unconditional / in-slot 0| F2_B2
F2_B2 -->|e3 unconditional / in-slot 0| F2_B3
class F2_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
| e3 | B2 | 0 | B3 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F2_V2["V2 SSA output\nRCX"]
F2_V3["V3 SSA output\nRCX"]
F2_V4["V4 SSA output\nXMM1"]
F2_V5["V5 constant\n0x920000:8\n0x920000"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x846800:8\n0x846800"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0x3f800000:4\n0x3f800000"]
class F2_V7 constantValue;
F2_V8["V8 constant\n0x846900:8\n0x846900"]
class F2_V8 constantValue;
F2_V9["V9 constant\n0x0:8\n0x0"]
class F2_V9 constantValue;
F2_O1["O1 COPY\nB1"]
F2_O2["O2 COPY\nB1"]
F2_O3["O3 CALL\nB1"]
F2_O4["O4 COPY\nB2"]
F2_O5["O5 COPY\nB2"]
F2_O6["O6 CALL\nB2"]
F2_O7["O7 RETURN\nB3"]
F2_V5 -->|input 0| F2_O1
F2_O1 -->|writes u_846800:8 / input 0| F2_O2
F2_O2 -->|writes RCX| F2_V2
F2_V6 -->|input 0| F2_O3
F2_O1 -->|writes u_846800:8 / input 0| F2_O4
F2_O4 -->|writes RCX| F2_V3
F2_V7 -->|input 0| F2_O5
F2_O5 -->|writes XMM1| F2_V4
F2_V8 -->|input 0| F2_O6
F2_V9 -->|input 0| F2_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x846700 + 0 | COPY | V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x846701 + 0 | COPY | V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x846702 + 0 | CALL | V6 | — | true | exact under CFG |
| O4 | B2 | ram:0x846703 + 0 | COPY | V1 | V3 | true | exact under CFG |
| O5 | B2 | ram:0x846704 + 0 | COPY | V7 | V4 | true | exact under CFG |
| O6 | B2 | ram:0x846705 + 0 | CALL | V8 | — | true | exact under CFG |
| O7 | B3 | ram:0x846706 + 0 | RETURN | V9 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_846800:8 | O1 | — |  | yes |
| V2 | SSA output | RCX | O2 | — |  | yes |
| V3 | SSA output | RCX | O4 | — |  | yes |
| V4 | SSA output | XMM1 | O5 | — |  | yes |
| V5 | constant | 0x920000:8 | — | 0x920000 |  | yes |
| V6 | constant | 0x846800:8 | — | 0x846800 |  | yes |
| V7 | constant | 0x3f800000:4 | — | 0x3f800000 |  | yes |
| V8 | constant | 0x846900:8 | — | 0x846900 |  | yes |
| V9 | constant | 0x0:8 | — | 0x0 |  | yes |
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
| RCX (register offset 0x8, 8 bytes) | proven no | Exact range and 8 byte facts agree |
| XMM1 (register offset 0x108, 4 bytes) | proven no | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| use_shared_float_field@ram:8677120/g:3/call:8677122:0 | 0 | O3 | V6 | 0x846800 | virtual target/effect relation resolved at query time |
| use_shared_float_field@ram:8677120/g:3/call:8677125:0 | 0 | O6 | V8 | 0x846900 | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: read_shared_float_field / V5 local entry / RCX

#### Backward traversal

Completeness: **complete**; reason: `none`; traversed states: **7**; nodes: **6**; edges: **5**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V5(("read_shared_float_field / V5 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F0_V5 entryPointOrigin;
F2_V1(["use_shared_float_field / V1 SSA output<br/>u_846800:8<br/>def O1"])
F2_V2(["use_shared_float_field / V2 SSA output<br/>RCX<br/>def O2"])
F2_V5(["use_shared_float_field / V5 constant<br/>0x920000:8<br/>0x920000"])
class F2_V5 constantValue;
F2_O1["use_shared_float_field / O1 COPY<br/>ram:0x846700<br/>writes u_846800:8<br/>inputs 0x920000:8"]
F2_O2["use_shared_float_field / O2 COPY<br/>ram:0x846701<br/>writes RCX<br/>inputs u_846800:8"]
F2_O2 -->|value / def-use / must| F2_V1
F0_V5 -.->|call input / may| F2_V2
F2_O1 -->|value / def-use / must| F2_V5
F2_V1 -->|value / def-use / must| F2_O1
F2_V2 -->|value / def-use / must| F2_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **17**; nodes: **9**; edges: **8**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["read_shared_float_field / V1 SSA output<br/>u_846900:8<br/>def O1"])
F0_V2(["read_shared_float_field / V2 SSA output<br/>u_846908:4<br/>def O2"])
F0_V3(["read_shared_float_field / V3 SSA output<br/>u_846910:4<br/>def O3"])
F0_V4(["read_shared_float_field / V4 SSA output<br/>XMM0<br/>def O4"])
F0_V5(("read_shared_float_field / V5 local entry<br/>RCX<br/>[TRAVERSAL ORIGIN]"))
class F0_V5 entryPointOrigin;
F0_O1["read_shared_float_field / O1 INT_ADD<br/>ram:0x846800<br/>writes u_846900:8<br/>inputs RCX, 0x10:8"]
F0_O2["read_shared_float_field / O2 LOAD<br/>ram:0x846801<br/>writes u_846908:4<br/>inputs 0x1:8, u_846900:8"]
class F0_O2 loadStoreOperation;
F0_O3["read_shared_float_field / O3 FLOAT_MULT<br/>ram:0x846802<br/>writes u_846910:4<br/>inputs u_846908:4, 0x40000000:4"]
F0_O4["read_shared_float_field / O4 COPY<br/>ram:0x846803<br/>writes XMM0<br/>inputs u_846910:4"]
F0_V1 -->|address / must| F0_O2
F0_V2 -->|value / def-use / must| F0_O3
F0_V3 -->|value / def-use / must| F0_O4
F0_V5 -->|value / def-use / must| F0_O1
F0_O1 -->|value / def-use / must| F0_V1
F0_O2 -->|value / def-use / must| F0_V2
F0_O3 -->|value / def-use / must| F0_V3
F0_O4 -->|value / def-use / must| F0_V4
classDef entryPointOrigin fill:#f4cccc,stroke:#d98200,stroke-width:3px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

