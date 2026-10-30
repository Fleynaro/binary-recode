# Global DFG Integration Report: PackedBigEndianAndUnknownEndianProjection

The same two-byte packed reader is analyzed once with explicit big-endian metadata and once with unknown byte order. Reports retain physical access width and raw value flow while distinguishing justified field coordinates from withheld mappings.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["big_endian_packed_reader<br/>ram:0x822000"])
CALL_F1(["unknown_endian_packed_reader<br/>ram:0x823000"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-e943a3a512353911402772cf51d06acaca3d84fa6b1d16c0c0299c34cb3be95b` (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| big_endian_packed_reader | none | no | none |
| unknown_endian_packed_reader | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| big_endian_packed_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| unknown_endian_packed_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| big_endian_packed_reader | ram:0x822000 | 1 | 11 | 18 | 0 | 1 | yes |
| unknown_endian_packed_reader | ram:0x823000 | 1 | 11 | 18 | 0 | 1 | yes |

## Query observations

No interprocedural query was required for this report.


## Function big_endian_packed_reader

Entry: ram:0x822000; local graph revision: 1; incomplete CFG: no; data byte order: big endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct BigEndianPacked16 { unsigned short bits; };
unsigned short read_big_endian(BigEndianPacked16 *p) {
    unsigned short raw = *(unsigned short *)((char *)p + 0x10);
    unsigned char low_value_byte = (unsigned char)raw;
    unsigned short packed = (raw >> 1) & 7;
    return (unsigned short)(low_value_byte + packed);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x822000 | 0 | INT_ADD | u_822100:8 | RCX, 0x10:8 |
| ram:0x822000 | 1 | LOAD | u_822108:2 | 0x1:8, u_822100:8 |
| ram:0x822000 | 2 | SUBPIECE | u_822110:1 | u_822108:2, 0x0:4 |
| ram:0x822000 | 3 | SUBPIECE | u_822118:1 | u_822108:2, 0x1:4 |
| ram:0x822000 | 4 | INT_RIGHT | u_822120:2 | u_822108:2, 0x1:2 |
| ram:0x822000 | 5 | INT_AND | u_822128:2 | u_822120:2, 0x7:2 |
| ram:0x822000 | 6 | INT_ADD | u_822130:1 | u_822110:1, 0x1:1 |
| ram:0x822000 | 7 | INT_ADD | u_822138:1 | u_822118:1, 0x1:1 |
| ram:0x822000 | 8 | INT_ADD | u_822140:2 | u_822128:2, 0x1:2 |
| ram:0x822000 | 9 | COPY | register:0x0:2 | u_822140:2 |
| ram:0x822000 | 10 | RETURN | — | register:0x0:2 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x822000 … ram:0x822000\nops=11"]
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
F0_V7["V7 SSA output\nu_822130:1"]
F0_V8["V8 SSA output\nu_822138:1"]
F0_V11["V11 local entry\nRCX"]
class F0_V11 entryPoint;
F0_V12["V12 constant\n0x10:8\n0x10"]
class F0_V12 constantValue;
F0_V13["V13 constant\n0x1:8\n0x1"]
class F0_V13 constantValue;
F0_V14["V14 constant\n0x0:4\n0x0"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x1:4\n0x1"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x1:2\n0x1"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0x7:2\n0x7"]
class F0_V17 constantValue;
F0_V18["V18 constant\n0x1:1\n0x1"]
class F0_V18 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 SUBPIECE\nB1"]
F0_O4["O4 SUBPIECE\nB1"]
F0_O5["O5 INT_RIGHT\nB1"]
F0_O6["O6 INT_AND\nB1"]
F0_O7["O7 INT_ADD\nB1"]
F0_O8["O8 INT_ADD\nB1"]
F0_O9["O9 INT_ADD\nB1"]
F0_O10["O10 COPY\nB1"]
F0_O11["O11 RETURN\nB1"]
F0_V11 -->|input 0| F0_O1
F0_V12 -->|input 1| F0_O1
F0_V13 -->|input 0| F0_O2
F0_O1 -->|writes u_822100:8 / input 1| F0_O2
F0_O2 -->|writes u_822108:2 / input 0| F0_O3
F0_V14 -->|input 1| F0_O3
F0_O2 -->|writes u_822108:2 / input 0| F0_O4
F0_V15 -->|input 1| F0_O4
F0_O2 -->|writes u_822108:2 / input 0| F0_O5
F0_V16 -->|input 1| F0_O5
F0_O5 -->|writes u_822120:2 / input 0| F0_O6
F0_V17 -->|input 1| F0_O6
F0_O3 -->|writes u_822110:1 / input 0| F0_O7
F0_V18 -->|input 1| F0_O7
F0_O7 -->|writes u_822130:1| F0_V7
F0_O4 -->|writes u_822118:1 / input 0| F0_O8
F0_V18 -->|input 1| F0_O8
F0_O8 -->|writes u_822138:1| F0_V8
F0_O6 -->|writes u_822128:2 / input 0| F0_O9
F0_V16 -->|input 1| F0_O9
F0_O9 -->|writes u_822140:2 / input 0| F0_O10
F0_O10 -->|writes register:0x0:2 / input 0| F0_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x822000 + 0 | INT_ADD | V11, V12 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x822000 + 1 | LOAD | V13, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x822000 + 2 | SUBPIECE | V2, V14 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x822000 + 3 | SUBPIECE | V2, V15 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x822000 + 4 | INT_RIGHT | V2, V16 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x822000 + 5 | INT_AND | V5, V17 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x822000 + 6 | INT_ADD | V3, V18 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x822000 + 7 | INT_ADD | V4, V18 | V8 | true | exact under CFG |
| O9 | B1 | ram:0x822000 + 8 | INT_ADD | V6, V16 | V9 | true | exact under CFG |
| O10 | B1 | ram:0x822000 + 9 | COPY | V9 | V10 | true | exact under CFG |
| O11 | B1 | ram:0x822000 + 10 | RETURN | V10 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_822100:8 | O1 | — |  | yes |
| V2 | SSA output | u_822108:2 | O2 | — |  | yes |
| V3 | SSA output | u_822110:1 | O3 | — |  | yes |
| V4 | SSA output | u_822118:1 | O4 | — |  | yes |
| V5 | SSA output | u_822120:2 | O5 | — |  | yes |
| V6 | SSA output | u_822128:2 | O6 | — |  | yes |
| V7 | SSA output | u_822130:1 | O7 | — |  | yes |
| V8 | SSA output | u_822138:1 | O8 | — |  | yes |
| V9 | SSA output | u_822140:2 | O9 | — |  | yes |
| V10 | SSA output | register:0x0:2 | O10 | — |  | yes |
| V11 | local entry | RCX | — | — |  | yes |
| V12 | constant | 0x10:8 | — | 0x10 |  | yes |
| V13 | constant | 0x1:8 | — | 0x1 |  | yes |
| V14 | constant | 0x0:4 | — | 0x0 |  | yes |
| V15 | constant | 0x1:4 | — | 0x1 |  | yes |
| V16 | constant | 0x1:2 | — | 0x1 |  | yes |
| V17 | constant | 0x7:2 | — | 0x7 |  | yes |
| V18 | constant | 0x1:1 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V11 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_822100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 SUBPIECE input[0] | V2 | u_822108:2 |
| RCX (register offset 0x8, 8 bytes) | O4 SUBPIECE input[0] | V2 | u_822108:2 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_RIGHT input[0] | V2 | u_822108:2 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_AND input[0] | V5 | u_822120:2 |
| RCX (register offset 0x8, 8 bytes) | O7 INT_ADD input[0] | V3 | u_822110:1 |
| RCX (register offset 0x8, 8 bytes) | O8 INT_ADD input[0] | V4 | u_822118:1 |
| RCX (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V6 | u_822128:2 |
| RCX (register offset 0x8, 8 bytes) | O10 COPY input[0] | V9 | u_822140:2 |
| RCX (register offset 0x8, 8 bytes) | O11 RETURN input[0] | V10 | RAX slice at byte +0 (register offset 0x0, 2 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 2 bytes) | proven no | Exact range and 2 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 2 | none observed | no |

## Function unknown_endian_packed_reader

Entry: ram:0x823000; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct UnknownEndianPacked16 { unsigned short bits; };
unsigned short read_unknown_endian(UnknownEndianPacked16 *p) {
    unsigned short raw = *(unsigned short *)((char *)p + 0x10);
    unsigned short packed = (raw >> 1) & 7;
    return packed;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x823000 | 0 | INT_ADD | u_823100:8 | RCX, 0x10:8 |
| ram:0x823000 | 1 | LOAD | u_823108:2 | 0x1:8, u_823100:8 |
| ram:0x823000 | 2 | SUBPIECE | u_823110:1 | u_823108:2, 0x0:4 |
| ram:0x823000 | 3 | SUBPIECE | u_823118:1 | u_823108:2, 0x1:4 |
| ram:0x823000 | 4 | INT_RIGHT | u_823120:2 | u_823108:2, 0x1:2 |
| ram:0x823000 | 5 | INT_AND | u_823128:2 | u_823120:2, 0x7:2 |
| ram:0x823000 | 6 | INT_ADD | u_823130:1 | u_823110:1, 0x1:1 |
| ram:0x823000 | 7 | INT_ADD | u_823138:1 | u_823118:1, 0x1:1 |
| ram:0x823000 | 8 | INT_ADD | u_823140:2 | u_823128:2, 0x1:2 |
| ram:0x823000 | 9 | COPY | register:0x0:2 | u_823140:2 |
| ram:0x823000 | 10 | RETURN | — | register:0x0:2 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x823000 … ram:0x823000\nops=11"]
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
F1_V7["V7 SSA output\nu_823130:1"]
F1_V8["V8 SSA output\nu_823138:1"]
F1_V11["V11 local entry\nRCX"]
class F1_V11 entryPoint;
F1_V12["V12 constant\n0x10:8\n0x10"]
class F1_V12 constantValue;
F1_V13["V13 constant\n0x1:8\n0x1"]
class F1_V13 constantValue;
F1_V14["V14 constant\n0x0:4\n0x0"]
class F1_V14 constantValue;
F1_V15["V15 constant\n0x1:4\n0x1"]
class F1_V15 constantValue;
F1_V16["V16 constant\n0x1:2\n0x1"]
class F1_V16 constantValue;
F1_V17["V17 constant\n0x7:2\n0x7"]
class F1_V17 constantValue;
F1_V18["V18 constant\n0x1:1\n0x1"]
class F1_V18 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 SUBPIECE\nB1"]
F1_O4["O4 SUBPIECE\nB1"]
F1_O5["O5 INT_RIGHT\nB1"]
F1_O6["O6 INT_AND\nB1"]
F1_O7["O7 INT_ADD\nB1"]
F1_O8["O8 INT_ADD\nB1"]
F1_O9["O9 INT_ADD\nB1"]
F1_O10["O10 COPY\nB1"]
F1_O11["O11 RETURN\nB1"]
F1_V11 -->|input 0| F1_O1
F1_V12 -->|input 1| F1_O1
F1_V13 -->|input 0| F1_O2
F1_O1 -->|writes u_823100:8 / input 1| F1_O2
F1_O2 -->|writes u_823108:2 / input 0| F1_O3
F1_V14 -->|input 1| F1_O3
F1_O2 -->|writes u_823108:2 / input 0| F1_O4
F1_V15 -->|input 1| F1_O4
F1_O2 -->|writes u_823108:2 / input 0| F1_O5
F1_V16 -->|input 1| F1_O5
F1_O5 -->|writes u_823120:2 / input 0| F1_O6
F1_V17 -->|input 1| F1_O6
F1_O3 -->|writes u_823110:1 / input 0| F1_O7
F1_V18 -->|input 1| F1_O7
F1_O7 -->|writes u_823130:1| F1_V7
F1_O4 -->|writes u_823118:1 / input 0| F1_O8
F1_V18 -->|input 1| F1_O8
F1_O8 -->|writes u_823138:1| F1_V8
F1_O6 -->|writes u_823128:2 / input 0| F1_O9
F1_V16 -->|input 1| F1_O9
F1_O9 -->|writes u_823140:2 / input 0| F1_O10
F1_O10 -->|writes register:0x0:2 / input 0| F1_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x823000 + 0 | INT_ADD | V11, V12 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x823000 + 1 | LOAD | V13, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x823000 + 2 | SUBPIECE | V2, V14 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x823000 + 3 | SUBPIECE | V2, V15 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x823000 + 4 | INT_RIGHT | V2, V16 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x823000 + 5 | INT_AND | V5, V17 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x823000 + 6 | INT_ADD | V3, V18 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x823000 + 7 | INT_ADD | V4, V18 | V8 | true | exact under CFG |
| O9 | B1 | ram:0x823000 + 8 | INT_ADD | V6, V16 | V9 | true | exact under CFG |
| O10 | B1 | ram:0x823000 + 9 | COPY | V9 | V10 | true | exact under CFG |
| O11 | B1 | ram:0x823000 + 10 | RETURN | V10 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_823100:8 | O1 | — |  | yes |
| V2 | SSA output | u_823108:2 | O2 | — |  | yes |
| V3 | SSA output | u_823110:1 | O3 | — |  | yes |
| V4 | SSA output | u_823118:1 | O4 | — |  | yes |
| V5 | SSA output | u_823120:2 | O5 | — |  | yes |
| V6 | SSA output | u_823128:2 | O6 | — |  | yes |
| V7 | SSA output | u_823130:1 | O7 | — |  | yes |
| V8 | SSA output | u_823138:1 | O8 | — |  | yes |
| V9 | SSA output | u_823140:2 | O9 | — |  | yes |
| V10 | SSA output | register:0x0:2 | O10 | — |  | yes |
| V11 | local entry | RCX | — | — |  | yes |
| V12 | constant | 0x10:8 | — | 0x10 |  | yes |
| V13 | constant | 0x1:8 | — | 0x1 |  | yes |
| V14 | constant | 0x0:4 | — | 0x0 |  | yes |
| V15 | constant | 0x1:4 | — | 0x1 |  | yes |
| V16 | constant | 0x1:2 | — | 0x1 |  | yes |
| V17 | constant | 0x7:2 | — | 0x7 |  | yes |
| V18 | constant | 0x1:1 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V11 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_823100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 SUBPIECE input[0] | V2 | u_823108:2 |
| RCX (register offset 0x8, 8 bytes) | O4 SUBPIECE input[0] | V2 | u_823108:2 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_RIGHT input[0] | V2 | u_823108:2 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_AND input[0] | V5 | u_823120:2 |
| RCX (register offset 0x8, 8 bytes) | O7 INT_ADD input[0] | V3 | u_823110:1 |
| RCX (register offset 0x8, 8 bytes) | O8 INT_ADD input[0] | V4 | u_823118:1 |
| RCX (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V6 | u_823128:2 |
| RCX (register offset 0x8, 8 bytes) | O10 COPY input[0] | V9 | u_823140:2 |
| RCX (register offset 0x8, 8 bytes) | O11 RETURN input[0] | V10 | RAX slice at byte +0 (register offset 0x0, 2 bytes) |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 2 bytes) | proven no | Exact range and 2 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | LOAD | V1 | V2 | 2 | none observed | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: big_endian_packed_reader / V2 SSA output / u_822108:2

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["big_endian_packed_reader / V1 SSA output<br/>u_822100:8<br/>def O1"])
F0_V2(("big_endian_packed_reader / V2 SSA output<br/>u_822108:2<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V11(["big_endian_packed_reader / V11 local entry<br/>RCX"])
class F0_V11 entryPoint;
F0_V12(["big_endian_packed_reader / V12 constant<br/>0x10:8<br/>0x10"])
class F0_V12 constantValue;
F0_V13(["big_endian_packed_reader / V13 constant<br/>0x1:8<br/>0x1"])
class F0_V13 constantValue;
F0_O1["big_endian_packed_reader / O1 INT_ADD<br/>ram:0x822000<br/>writes u_822100:8<br/>inputs RCX, 0x10:8"]
F0_O2["big_endian_packed_reader / O2 LOAD<br/>ram:0x822000<br/>writes u_822108:2<br/>inputs 0x1:8, u_822100:8"]
class F0_O2 loadStoreOperation;
F0_O2 -->|address / must| F0_V1
F0_O1 -->|value / def-use / must| F0_V11
F0_O1 -->|value / def-use / must| F0_V12
F0_O2 -->|value / def-use / must| F0_V13
F0_V1 -->|value / def-use / must| F0_O1
F0_V2 -->|value / def-use / must| F0_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **18**; nodes: **18**; edges: **17**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V2(("big_endian_packed_reader / V2 SSA output<br/>u_822108:2<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F0_V2 traversalOrigin;
F0_V3(["big_endian_packed_reader / V3 SSA output<br/>u_822110:1<br/>def O3"])
F0_V4(["big_endian_packed_reader / V4 SSA output<br/>u_822118:1<br/>def O4"])
F0_V5(["big_endian_packed_reader / V5 SSA output<br/>u_822120:2<br/>def O5"])
F0_V6(["big_endian_packed_reader / V6 SSA output<br/>u_822128:2<br/>def O6"])
F0_V7(["big_endian_packed_reader / V7 SSA output<br/>u_822130:1<br/>def O7"])
F0_V8(["big_endian_packed_reader / V8 SSA output<br/>u_822138:1<br/>def O8"])
F0_V9(["big_endian_packed_reader / V9 SSA output<br/>u_822140:2<br/>def O9"])
F0_V10(["big_endian_packed_reader / V10 SSA output<br/>register:0x0:2<br/>def O10"])
F0_O3["big_endian_packed_reader / O3 SUBPIECE<br/>ram:0x822000<br/>writes u_822110:1<br/>inputs u_822108:2, 0x0:4"]
F0_O4["big_endian_packed_reader / O4 SUBPIECE<br/>ram:0x822000<br/>writes u_822118:1<br/>inputs u_822108:2, 0x1:4"]
F0_O5["big_endian_packed_reader / O5 INT_RIGHT<br/>ram:0x822000<br/>writes u_822120:2<br/>inputs u_822108:2, 0x1:2"]
F0_O6["big_endian_packed_reader / O6 INT_AND<br/>ram:0x822000<br/>writes u_822128:2<br/>inputs u_822120:2, 0x7:2"]
F0_O7["big_endian_packed_reader / O7 INT_ADD<br/>ram:0x822000<br/>writes u_822130:1<br/>inputs u_822110:1, 0x1:1"]
F0_O8["big_endian_packed_reader / O8 INT_ADD<br/>ram:0x822000<br/>writes u_822138:1<br/>inputs u_822118:1, 0x1:1"]
F0_O9["big_endian_packed_reader / O9 INT_ADD<br/>ram:0x822000<br/>writes u_822140:2<br/>inputs u_822128:2, 0x1:2"]
F0_O10["big_endian_packed_reader / O10 COPY<br/>ram:0x822000<br/>writes register:0x0:2<br/>inputs u_822140:2"]
F0_O11["big_endian_packed_reader / O11 RETURN<br/>ram:0x822000<br/>inputs register:0x0:2"]
F0_V2 -->|value / def-use / must| F0_O3
F0_V2 -->|value / def-use / must| F0_O4
F0_V2 -->|value / def-use / must| F0_O5
F0_V3 -->|value / def-use / must| F0_O7
F0_V4 -->|value / def-use / must| F0_O8
F0_V5 -->|value / def-use / must| F0_O6
F0_V6 -->|value / def-use / must| F0_O9
F0_V9 -->|value / def-use / must| F0_O10
F0_V10 -->|value / def-use / must| F0_O11
F0_O3 -->|value / def-use / must| F0_V3
F0_O4 -->|value / def-use / must| F0_V4
F0_O5 -->|value / def-use / must| F0_V5
F0_O6 -->|value / def-use / must| F0_V6
F0_O7 -->|value / def-use / must| F0_V7
F0_O8 -->|value / def-use / must| F0_V8
F0_O9 -->|value / def-use / must| F0_V9
F0_O10 -->|value / def-use / must| F0_V10
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 2: unknown_endian_packed_reader / V2 SSA output / u_823108:2

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **8**; nodes: **7**; edges: **6**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(["unknown_endian_packed_reader / V1 SSA output<br/>u_823100:8<br/>def O1"])
F1_V2(("unknown_endian_packed_reader / V2 SSA output<br/>u_823108:2<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 traversalOrigin;
F1_V11(["unknown_endian_packed_reader / V11 local entry<br/>RCX"])
class F1_V11 entryPoint;
F1_V12(["unknown_endian_packed_reader / V12 constant<br/>0x10:8<br/>0x10"])
class F1_V12 constantValue;
F1_V13(["unknown_endian_packed_reader / V13 constant<br/>0x1:8<br/>0x1"])
class F1_V13 constantValue;
F1_O1["unknown_endian_packed_reader / O1 INT_ADD<br/>ram:0x823000<br/>writes u_823100:8<br/>inputs RCX, 0x10:8"]
F1_O2["unknown_endian_packed_reader / O2 LOAD<br/>ram:0x823000<br/>writes u_823108:2<br/>inputs 0x1:8, u_823100:8"]
class F1_O2 loadStoreOperation;
F1_O2 -->|address / must| F1_V1
F1_O1 -->|value / def-use / must| F1_V11
F1_O1 -->|value / def-use / must| F1_V12
F1_O2 -->|value / def-use / must| F1_V13
F1_V1 -->|value / def-use / must| F1_O1
F1_V2 -->|value / def-use / must| F1_O2
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V2_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V2_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **18**; nodes: **18**; edges: **17**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V2(("unknown_endian_packed_reader / V2 SSA output<br/>u_823108:2<br/>def O2<br/>[TRAVERSAL ORIGIN]"))
class F1_V2 traversalOrigin;
F1_V3(["unknown_endian_packed_reader / V3 SSA output<br/>u_823110:1<br/>def O3"])
F1_V4(["unknown_endian_packed_reader / V4 SSA output<br/>u_823118:1<br/>def O4"])
F1_V5(["unknown_endian_packed_reader / V5 SSA output<br/>u_823120:2<br/>def O5"])
F1_V6(["unknown_endian_packed_reader / V6 SSA output<br/>u_823128:2<br/>def O6"])
F1_V7(["unknown_endian_packed_reader / V7 SSA output<br/>u_823130:1<br/>def O7"])
F1_V8(["unknown_endian_packed_reader / V8 SSA output<br/>u_823138:1<br/>def O8"])
F1_V9(["unknown_endian_packed_reader / V9 SSA output<br/>u_823140:2<br/>def O9"])
F1_V10(["unknown_endian_packed_reader / V10 SSA output<br/>register:0x0:2<br/>def O10"])
F1_O3["unknown_endian_packed_reader / O3 SUBPIECE<br/>ram:0x823000<br/>writes u_823110:1<br/>inputs u_823108:2, 0x0:4"]
F1_O4["unknown_endian_packed_reader / O4 SUBPIECE<br/>ram:0x823000<br/>writes u_823118:1<br/>inputs u_823108:2, 0x1:4"]
F1_O5["unknown_endian_packed_reader / O5 INT_RIGHT<br/>ram:0x823000<br/>writes u_823120:2<br/>inputs u_823108:2, 0x1:2"]
F1_O6["unknown_endian_packed_reader / O6 INT_AND<br/>ram:0x823000<br/>writes u_823128:2<br/>inputs u_823120:2, 0x7:2"]
F1_O7["unknown_endian_packed_reader / O7 INT_ADD<br/>ram:0x823000<br/>writes u_823130:1<br/>inputs u_823110:1, 0x1:1"]
F1_O8["unknown_endian_packed_reader / O8 INT_ADD<br/>ram:0x823000<br/>writes u_823138:1<br/>inputs u_823118:1, 0x1:1"]
F1_O9["unknown_endian_packed_reader / O9 INT_ADD<br/>ram:0x823000<br/>writes u_823140:2<br/>inputs u_823128:2, 0x1:2"]
F1_O10["unknown_endian_packed_reader / O10 COPY<br/>ram:0x823000<br/>writes register:0x0:2<br/>inputs u_823140:2"]
F1_O11["unknown_endian_packed_reader / O11 RETURN<br/>ram:0x823000<br/>inputs register:0x0:2"]
F1_V2 -->|value / def-use / must| F1_O3
F1_V2 -->|value / def-use / must| F1_O4
F1_V2 -->|value / def-use / must| F1_O5
F1_V3 -->|value / def-use / must| F1_O7
F1_V4 -->|value / def-use / must| F1_O8
F1_V5 -->|value / def-use / must| F1_O6
F1_V6 -->|value / def-use / must| F1_O9
F1_V9 -->|value / def-use / must| F1_O10
F1_V10 -->|value / def-use / must| F1_O11
F1_O3 -->|value / def-use / must| F1_V3
F1_O4 -->|value / def-use / must| F1_V4
F1_O5 -->|value / def-use / must| F1_V5
F1_O6 -->|value / def-use / must| F1_V6
F1_O7 -->|value / def-use / must| F1_V7
F1_O8 -->|value / def-use / must| F1_V8
F1_O9 -->|value / def-use / must| F1_V9
F1_O10 -->|value / def-use / must| F1_V10
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Transparent bit-range value flow

The service keeps every P-code operation in the canonical graph, then returns these compact routes with operation witnesses, guards, and dependency roles. Bit ranges are half-open and numbered from bit zero at the least significant end, so `[3,10)` selects bits 3 through 9. Edge labels keep canonical source-to-destination ranges even when backward arrows run toward the source. Constant fill edges state whether the selected destination bits are zero or one. When an operation splits the selected interval, each connected origin subrange is highlighted separately. `computed dependency` means the bits can influence a result; it never means that the source and destination bits are equal.

#### Value-flow selection 1: big_endian_packed_reader / V2 / u_822108:2 / selected bits [0,16)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_B_N0(["big_endian_packed_reader / V2 SSA output<br/>u_822108:2<br/>def O2<br/>selected bits [0,16&#41;<br/>[TRAVERSAL ORIGIN]"])
VF0_B_FRONTIER0(["External or unresolved source frontier"])
VF0_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: big_endian_packed_reader / V2 SSA output<br/>u_822108:2<br/>def O2<br/>selected bits: [0,16&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF0_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,16&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by big_endian_packed_reader / O2 LOAD<br/>ram:0x822000<br/>writes u_822108:2<br/>inputs 0x1:8, u_822100:8| VF0_B_FRONTIER0
VF0_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF0_B_STOP0
class VF0_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF0_B_FRONTIER0 flowFrontier;
class VF0_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **9**; transitions: **8**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF0_F_N11(["big_endian_packed_reader / V10 SSA output<br/>register:0x0:2<br/>def O10<br/>selected bits [0,16&#41;"])
VF0_F_N1(["big_endian_packed_reader / V2 SSA output<br/>u_822108:2<br/>def O2<br/>selected bits [0,8&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_F_N5(["big_endian_packed_reader / V2 SSA output<br/>u_822108:2<br/>def O2<br/>selected bits [1,16&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_F_N3(["big_endian_packed_reader / V2 SSA output<br/>u_822108:2<br/>def O2<br/>selected bits [8,16&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF0_F_N0(["big_endian_packed_reader / V3 SSA output<br/>u_822110:1<br/>def O3<br/>selected bits [0,8&#41;"])
VF0_F_N2(["big_endian_packed_reader / V4 SSA output<br/>u_822118:1<br/>def O4<br/>selected bits [0,8&#41;"])
VF0_F_N4(["big_endian_packed_reader / V5 SSA output<br/>u_822120:2<br/>def O5<br/>selected bits [0,15&#41;"])
VF0_F_N9(["big_endian_packed_reader / V5 SSA output<br/>u_822120:2<br/>def O5<br/>selected bits [0,3&#41;"])
VF0_F_N8(["big_endian_packed_reader / V6 SSA output<br/>u_822128:2<br/>def O6<br/>selected bits [0,3&#41;"])
VF0_F_N6(["big_endian_packed_reader / V7 SSA output<br/>u_822130:1<br/>def O7<br/>selected bits [0,8&#41;"])
VF0_F_N7(["big_endian_packed_reader / V8 SSA output<br/>u_822138:1<br/>def O8<br/>selected bits [0,8&#41;"])
VF0_F_N10(["big_endian_packed_reader / V9 SSA output<br/>u_822140:2<br/>def O9<br/>selected bits [0,16&#41;"])
VF0_F_N1 -->|extract/compose / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x0 / witnessed by big_endian_packed_reader / O3 SUBPIECE<br/>ram:0x822000<br/>writes u_822110:1<br/>inputs u_822108:2, 0x0:4| VF0_F_N0
VF0_F_N3 -->|extract/compose / source bits &#91;8,16&#41; to destination bits &#91;0,8&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x1 / witnessed by big_endian_packed_reader / O4 SUBPIECE<br/>ram:0x822000<br/>writes u_822118:1<br/>inputs u_822108:2, 0x1:4| VF0_F_N2
VF0_F_N5 -->|extract/compose / source bits &#91;1,16&#41; to destination bits &#91;0,15&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by big_endian_packed_reader / O5 INT_RIGHT<br/>ram:0x822000<br/>writes u_822120:2<br/>inputs u_822108:2, 0x1:2| VF0_F_N4
VF0_F_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by big_endian_packed_reader / O7 INT_ADD<br/>ram:0x822000<br/>writes u_822130:1<br/>inputs u_822110:1, 0x1:1| VF0_F_N6
VF0_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by big_endian_packed_reader / O8 INT_ADD<br/>ram:0x822000<br/>writes u_822138:1<br/>inputs u_822118:1, 0x1:1| VF0_F_N7
VF0_F_N9 -->|exact identity / source bits &#91;0,3&#41; to destination bits &#91;0,3&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by big_endian_packed_reader / O6 INT_AND<br/>ram:0x822000<br/>writes u_822128:2<br/>inputs u_822120:2, 0x7:2| VF0_F_N8
VF0_F_N8 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,3&#41; to destination bits &#91;0,16&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by big_endian_packed_reader / O9 INT_ADD<br/>ram:0x822000<br/>writes u_822140:2<br/>inputs u_822128:2, 0x1:2| VF0_F_N10
VF0_F_N10 -->|exact identity / source bits &#91;0,16&#41; to destination bits &#91;0,16&#41; / COPY / role payload / COPY / witnessed by big_endian_packed_reader / O10 COPY<br/>ram:0x822000<br/>writes register:0x0:2<br/>inputs u_822140:2| VF0_F_N11
class VF0_F_N1 valueFlowOrigin;
class VF0_F_N3 valueFlowOrigin;
class VF0_F_N5 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

#### Value-flow selection 2: unknown_endian_packed_reader / V2 / u_823108:2 / selected bits [0,16)

#### Backward value-flow traversal

Completeness: **partial**; reason: `unresolved_memory_content_range`; visited states: **1**; transitions: **1**; structured frontiers: **1**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_B_N0(["unknown_endian_packed_reader / V2 SSA output<br/>u_823108:2<br/>def O2<br/>selected bits [0,16&#41;<br/>[TRAVERSAL ORIGIN]"])
VF1_B_FRONTIER0(["External or unresolved source frontier"])
VF1_B_STOP0(["Traversal frontier<br/>reason: unresolved_memory_content_range<br/>node: unknown_endian_packed_reader / V2 SSA output<br/>u_823108:2<br/>def O2<br/>selected bits: [0,16&#41;<br/>guard: unknown<br/>certainty: unknown"])
VF1_B_N0 -.->|unresolved dependency / source bits none to destination bits &#91;0,16&#41; / LOAD / role payload / LOAD is a memory-content frontier until a range-aware predecessor is proven / mapping unresolved / unknown / witnessed by unknown_endian_packed_reader / O2 LOAD<br/>ram:0x823000<br/>writes u_823108:2<br/>inputs 0x1:8, u_823100:8| VF1_B_FRONTIER0
VF1_B_N0 -.->|incomplete frontier / unresolved_memory_content_range / unknown| VF1_B_STOP0
class VF1_B_N0 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class VF1_B_FRONTIER0 flowFrontier;
class VF1_B_STOP0 flowFrontier;
```

#### Forward value-flow traversal

Completeness: **complete**; reason: `none`; visited states: **9**; transitions: **8**; structured frontiers: **0**. Arrows follow the requested traversal direction. Edge labels keep canonical source-to-destination bit coordinates and identify the dependency role. Solid edges are exact and must; dotted edges are computed, conservative, may, or unresolved relations.

```mermaid
graph LR
VF1_F_N11(["unknown_endian_packed_reader / V10 SSA output<br/>register:0x0:2<br/>def O10<br/>selected bits [0,16&#41;"])
VF1_F_N1(["unknown_endian_packed_reader / V2 SSA output<br/>u_823108:2<br/>def O2<br/>selected bits [0,8&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF1_F_N5(["unknown_endian_packed_reader / V2 SSA output<br/>u_823108:2<br/>def O2<br/>selected bits [1,16&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF1_F_N3(["unknown_endian_packed_reader / V2 SSA output<br/>u_823108:2<br/>def O2<br/>selected bits [8,16&#41;<br/>[TRAVERSAL ORIGIN RANGE]"])
VF1_F_N0(["unknown_endian_packed_reader / V3 SSA output<br/>u_823110:1<br/>def O3<br/>selected bits [0,8&#41;"])
VF1_F_N2(["unknown_endian_packed_reader / V4 SSA output<br/>u_823118:1<br/>def O4<br/>selected bits [0,8&#41;"])
VF1_F_N4(["unknown_endian_packed_reader / V5 SSA output<br/>u_823120:2<br/>def O5<br/>selected bits [0,15&#41;"])
VF1_F_N9(["unknown_endian_packed_reader / V5 SSA output<br/>u_823120:2<br/>def O5<br/>selected bits [0,3&#41;"])
VF1_F_N8(["unknown_endian_packed_reader / V6 SSA output<br/>u_823128:2<br/>def O6<br/>selected bits [0,3&#41;"])
VF1_F_N6(["unknown_endian_packed_reader / V7 SSA output<br/>u_823130:1<br/>def O7<br/>selected bits [0,8&#41;"])
VF1_F_N7(["unknown_endian_packed_reader / V8 SSA output<br/>u_823138:1<br/>def O8<br/>selected bits [0,8&#41;"])
VF1_F_N10(["unknown_endian_packed_reader / V9 SSA output<br/>u_823140:2<br/>def O9<br/>selected bits [0,16&#41;"])
VF1_F_N1 -->|extract/compose / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x0 / witnessed by unknown_endian_packed_reader / O3 SUBPIECE<br/>ram:0x823000<br/>writes u_823110:1<br/>inputs u_823108:2, 0x0:4| VF1_F_N0
VF1_F_N3 -->|extract/compose / source bits &#91;8,16&#41; to destination bits &#91;0,8&#41; / SUBPIECE / role payload / SUBPIECE selects byte offset 0x1 / witnessed by unknown_endian_packed_reader / O4 SUBPIECE<br/>ram:0x823000<br/>writes u_823118:1<br/>inputs u_823108:2, 0x1:4| VF1_F_N2
VF1_F_N5 -->|extract/compose / source bits &#91;1,16&#41; to destination bits &#91;0,15&#41; / INT_RIGHT / role payload / INT_RIGHT selects the source bit positions / witnessed by unknown_endian_packed_reader / O5 INT_RIGHT<br/>ram:0x823000<br/>writes u_823120:2<br/>inputs u_823108:2, 0x1:2| VF1_F_N4
VF1_F_N0 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by unknown_endian_packed_reader / O7 INT_ADD<br/>ram:0x823000<br/>writes u_823130:1<br/>inputs u_823110:1, 0x1:1| VF1_F_N6
VF1_F_N2 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,8&#41; to destination bits &#91;0,8&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by unknown_endian_packed_reader / O8 INT_ADD<br/>ram:0x823000<br/>writes u_823138:1<br/>inputs u_823118:1, 0x1:1| VF1_F_N7
VF1_F_N9 -->|exact identity / source bits &#91;0,3&#41; to destination bits &#91;0,3&#41; / INT_AND / role payload / INT_AND constant-bit mapping / witnessed by unknown_endian_packed_reader / O6 INT_AND<br/>ram:0x823000<br/>writes u_823128:2<br/>inputs u_823120:2, 0x7:2| VF1_F_N8
VF1_F_N8 -.->|computed dependency &#40;bits are not equal&#41; / source bits &#91;0,3&#41; to destination bits &#91;0,16&#41; / INT_ADD / role payload / INT_ADD carry/borrow support; destination bits are computed / conservative support / witnessed by unknown_endian_packed_reader / O9 INT_ADD<br/>ram:0x823000<br/>writes u_823140:2<br/>inputs u_823128:2, 0x1:2| VF1_F_N10
VF1_F_N10 -->|exact identity / source bits &#91;0,16&#41; to destination bits &#91;0,16&#41; / COPY / role payload / COPY / witnessed by unknown_endian_packed_reader / O10 COPY<br/>ram:0x823000<br/>writes register:0x0:2<br/>inputs u_823140:2| VF1_F_N11
class VF1_F_N1 valueFlowOrigin;
class VF1_F_N3 valueFlowOrigin;
class VF1_F_N5 valueFlowOrigin;
classDef valueFlowOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef flowFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```
