# Global DFG Integration Report: MultidimensionalGridAndSoaUseIndependentAffinePaths

A two-dimensional array access carries independent row and column strides before a scalar field offset; two unsigned comparisons guard the access. Three SOA pointer fields each lead to a separately rooted indexed read, and equal element strides are not treated as common object identity.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["two_dimensional_grid_reader<br/>ram:0x933000"])
CALL_F1(["struct_of_arrays_reader<br/>ram:0x933100"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v12-ef455f695a10e3bdec8a9d4c6cd5ac0bba1337c91a83a3de73c2672f5d444f24` (epoch 1) pinned to Global DFG target revision 2. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| two_dimensional_grid_reader | none | no | none |
| struct_of_arrays_reader | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| two_dimensional_grid_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| struct_of_arrays_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| two_dimensional_grid_reader | ram:0x933000 | 5 | 13 | 20 | 0 | 1 | yes |
| struct_of_arrays_reader | ram:0x933100 | 1 | 14 | 21 | 0 | 6 | yes |

## Query observations

No interprocedural query was required for this report.


## Function two_dimensional_grid_reader

Entry: ram:0x933000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Particle { float x; float y; float z; unsigned int flags; };
struct Grid { Particle cells[4][8]; };
void read_grid_y(Grid *g, unsigned int row, unsigned int column) { if (row < 4 && column < 8) (void)g->cells[row][column].y; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x933000 | 0 | INT_LESS | u_933130:1 | register:0x10:4, 0x4:4 |
| ram:0x933000 | 1 | CBRANCH | — | 0x933003:8, u_933130:1 |
| ram:0x933001 | 0 | RETURN | — | 0x0:8 |
| ram:0x933003 | 0 | INT_LESS | u_933138:1 | register:0x40:4, 0x8:4 |
| ram:0x933003 | 1 | CBRANCH | — | 0x933007:8, u_933138:1 |
| ram:0x933005 | 0 | RETURN | — | 0x0:8 |
| ram:0x933007 | 0 | INT_MULT | u_933100:8 | register:0x10:4, 0x80:8 |
| ram:0x933007 | 1 | INT_MULT | u_933108:8 | register:0x40:4, 0x10:8 |
| ram:0x933007 | 2 | INT_ADD | u_933110:8 | RCX, u_933100:8 |
| ram:0x933007 | 3 | INT_ADD | u_933118:8 | u_933110:8, u_933108:8 |
| ram:0x933007 | 4 | INT_ADD | u_933120:8 | u_933118:8, 0x4:8 |
| ram:0x933007 | 5 | LOAD | u_933128:4 | 0x1:8, u_933120:8 |
| ram:0x933007 | 6 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x933000 … ram:0x933000\nops=2"]
F0_B2["B2\nram:0x933001 … ram:0x933001\nops=1"]
F0_B3["B3\nram:0x933003 … ram:0x933003\nops=2"]
F0_B4["B4\nram:0x933005 … ram:0x933005\nops=1"]
F0_B5["B5\nram:0x933007 … ram:0x933007\nops=7"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 taken / in-slot 0| F0_B3
F0_B1 -->|e3 fallthrough / in-slot 0| F0_B2
F0_B3 -->|e4 taken / in-slot 0| F0_B5
F0_B3 -->|e5 fallthrough / in-slot 0| F0_B4
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | register:16:4 <u 0x4:4 | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | register:16:4 >=u 0x4:4 | no |
| e4 | B3 | 0 | B5 | 0 | taken | register:64:4 <u 0x8:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | register:64:4 >=u 0x8:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V8["V8 SSA output\nu_933128:4"]
F0_V9["V9 local entry\nregister:0x10:4"]
class F0_V9 entryPoint;
F0_V10["V10 constant\n0x4:4\n0x4"]
class F0_V10 constantValue;
F0_V11["V11 constant\n0x933003:8\n0x933003"]
class F0_V11 constantValue;
F0_V12["V12 constant\n0x0:8\n0x0"]
class F0_V12 constantValue;
F0_V13["V13 local entry\nregister:0x40:4"]
class F0_V13 entryPoint;
F0_V14["V14 constant\n0x8:4\n0x8"]
class F0_V14 constantValue;
F0_V15["V15 constant\n0x933007:8\n0x933007"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x80:8\n0x80"]
class F0_V16 constantValue;
F0_V17["V17 constant\n0x10:8\n0x10"]
class F0_V17 constantValue;
F0_V18["V18 local entry\nRCX"]
class F0_V18 entryPoint;
F0_V19["V19 constant\n0x4:8\n0x4"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0x1:8\n0x1"]
class F0_V20 constantValue;
F0_O1["O1 INT_LESS\nB1"]
F0_O2["O2 CBRANCH\nB1"]
F0_O3["O3 RETURN\nB2"]
F0_O4["O4 INT_LESS\nB3"]
F0_O5["O5 CBRANCH\nB3"]
F0_O6["O6 RETURN\nB4"]
F0_O7["O7 INT_MULT\nB5"]
F0_O8["O8 INT_MULT\nB5"]
F0_O9["O9 INT_ADD\nB5"]
F0_O10["O10 INT_ADD\nB5"]
F0_O11["O11 INT_ADD\nB5"]
F0_O12["O12 LOAD\nB5"]
class F0_O12 loadStoreOperation;
F0_O13["O13 RETURN\nB5"]
F0_V9 -->|input 0| F0_O1
F0_V10 -->|input 1| F0_O1
F0_V11 -->|input 0| F0_O2
F0_O1 -->|writes u_933130:1 / input 1| F0_O2
F0_V12 -->|input 0| F0_O3
F0_V13 -->|input 0| F0_O4
F0_V14 -->|input 1| F0_O4
F0_V15 -->|input 0| F0_O5
F0_O4 -->|writes u_933138:1 / input 1| F0_O5
F0_V12 -->|input 0| F0_O6
F0_V9 -->|input 0| F0_O7
F0_V16 -->|input 1| F0_O7
F0_V13 -->|input 0| F0_O8
F0_V17 -->|input 1| F0_O8
F0_V18 -->|input 0| F0_O9
F0_O7 -->|writes u_933100:8 / input 1| F0_O9
F0_O9 -->|writes u_933110:8 / input 0| F0_O10
F0_O8 -->|writes u_933108:8 / input 1| F0_O10
F0_O10 -->|writes u_933118:8 / input 0| F0_O11
F0_V19 -->|input 1| F0_O11
F0_V20 -->|input 0| F0_O12
F0_O11 -->|writes u_933120:8 / input 1| F0_O12
F0_O12 -->|writes u_933128:4| F0_V8
F0_V12 -->|input 0| F0_O13
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x933000 + 0 | INT_LESS | V9, V10 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x933000 + 1 | CBRANCH | V11, V1 | — | true | exact under CFG |
| O3 | B2 | ram:0x933001 + 0 | RETURN | V12 | — | (true && register:16:4 >=u 0x4:4) | exact under CFG |
| O4 | B3 | ram:0x933003 + 0 | INT_LESS | V13, V14 | V2 | (true && register:16:4 <u 0x4:4) | exact under CFG |
| O5 | B3 | ram:0x933003 + 1 | CBRANCH | V15, V2 | — | (true && register:16:4 <u 0x4:4) | exact under CFG |
| O6 | B4 | ram:0x933005 + 0 | RETURN | V12 | — | ((true && register:16:4 <u 0x4:4) && register:64:4 >=u 0x8:4) | exact under CFG |
| O7 | B5 | ram:0x933007 + 0 | INT_MULT | V9, V16 | V3 | ((true && register:16:4 <u 0x4:4) && register:64:4 <u 0x8:4) | exact under CFG |
| O8 | B5 | ram:0x933007 + 1 | INT_MULT | V13, V17 | V4 | ((true && register:16:4 <u 0x4:4) && register:64:4 <u 0x8:4) | exact under CFG |
| O9 | B5 | ram:0x933007 + 2 | INT_ADD | V18, V3 | V5 | ((true && register:16:4 <u 0x4:4) && register:64:4 <u 0x8:4) | exact under CFG |
| O10 | B5 | ram:0x933007 + 3 | INT_ADD | V5, V4 | V6 | ((true && register:16:4 <u 0x4:4) && register:64:4 <u 0x8:4) | exact under CFG |
| O11 | B5 | ram:0x933007 + 4 | INT_ADD | V6, V19 | V7 | ((true && register:16:4 <u 0x4:4) && register:64:4 <u 0x8:4) | exact under CFG |
| O12 | B5 | ram:0x933007 + 5 | LOAD | V20, V7 | V8 | ((true && register:16:4 <u 0x4:4) && register:64:4 <u 0x8:4) | exact under CFG |
| O13 | B5 | ram:0x933007 + 6 | RETURN | V12 | — | ((true && register:16:4 <u 0x4:4) && register:64:4 <u 0x8:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_933130:1 | O1 | — |  | yes |
| V2 | SSA output | u_933138:1 | O4 | — |  | yes |
| V3 | SSA output | u_933100:8 | O7 | — |  | yes |
| V4 | SSA output | u_933108:8 | O8 | — |  | yes |
| V5 | SSA output | u_933110:8 | O9 | — |  | yes |
| V6 | SSA output | u_933118:8 | O10 | — |  | yes |
| V7 | SSA output | u_933120:8 | O11 | — |  | yes |
| V8 | SSA output | u_933128:4 | O12 | — |  | yes |
| V9 | local entry | register:0x10:4 | — | — |  | yes |
| V10 | constant | 0x4:4 | — | 0x4 |  | yes |
| V11 | constant | 0x933003:8 | — | 0x933003 |  | yes |
| V12 | constant | 0x0:8 | — | 0x0 |  | yes |
| V13 | local entry | register:0x40:4 | — | — |  | yes |
| V14 | constant | 0x8:4 | — | 0x8 |  | yes |
| V15 | constant | 0x933007:8 | — | 0x933007 |  | yes |
| V16 | constant | 0x80:8 | — | 0x80 |  | yes |
| V17 | constant | 0x10:8 | — | 0x10 |  | yes |
| V18 | local entry | RCX | — | — |  | yes |
| V19 | constant | 0x4:8 | — | 0x4 |  | yes |
| V20 | constant | 0x1:8 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O1 INT_LESS input[0] | V9 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O2 CBRANCH input[1] | V1 | u_933130:1 |
| R8 slice at byte +0 (register offset 0x40, 4 bytes) | O4 INT_LESS input[0] | V13 | R8 slice at byte +0 (register offset 0x40, 4 bytes) |
| R8 slice at byte +0 (register offset 0x40, 4 bytes) | O5 CBRANCH input[1] | V2 | u_933138:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 INT_MULT input[0] | V9 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| R8 slice at byte +0 (register offset 0x40, 4 bytes) | O8 INT_MULT input[0] | V13 | R8 slice at byte +0 (register offset 0x40, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V18 | RCX (register offset 0x8, 8 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O9 INT_ADD input[1] | V3 | u_933100:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O10 INT_ADD input[0] | V5 | u_933110:8 |
| RCX (register offset 0x8, 8 bytes) | O10 INT_ADD input[0] | V5 | u_933110:8 |
| R8 slice at byte +0 (register offset 0x40, 4 bytes) | O10 INT_ADD input[1] | V4 | u_933108:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O11 INT_ADD input[0] | V6 | u_933118:8 |
| R8 slice at byte +0 (register offset 0x40, 4 bytes) | O11 INT_ADD input[0] | V6 | u_933118:8 |
| RCX (register offset 0x8, 8 bytes) | O11 INT_ADD input[0] | V6 | u_933118:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O12 LOAD input[1] | V7 | u_933120:8 |
| R8 slice at byte +0 (register offset 0x40, 4 bytes) | O12 LOAD input[1] | V7 | u_933120:8 |
| RCX (register offset 0x8, 8 bytes) | O12 LOAD input[1] | V7 | u_933120:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | may read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | must read | Exact range and 4 byte facts agree |
| R8 slice at byte +0 (register offset 0x40, 4 bytes) | may read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O12 | LOAD | V7 | V8 | 4 | none observed | no |

## Function struct_of_arrays_reader

Entry: ram:0x933100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct ParticleSoA { unsigned int count; float *xs; float *ys; float *zs; };
void read_soa_lanes(ParticleSoA *p, unsigned int i) { (void)p->xs[i]; (void)p->ys[i]; (void)p->zs[i]; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x933100 | 0 | INT_MULT | u_933200:8 | register:0x10:4, 0x4:8 |
| ram:0x933100 | 1 | INT_ADD | u_933220:8 | RCX, 0x8:8 |
| ram:0x933100 | 2 | LOAD | u_933228:8 | 0x1:8, u_933220:8 |
| ram:0x933100 | 3 | INT_ADD | u_933230:8 | u_933228:8, u_933200:8 |
| ram:0x933100 | 4 | LOAD | u_933238:4 | 0x1:8, u_933230:8 |
| ram:0x933100 | 5 | INT_ADD | u_933250:8 | RCX, 0x10:8 |
| ram:0x933100 | 6 | LOAD | u_933258:8 | 0x1:8, u_933250:8 |
| ram:0x933100 | 7 | INT_ADD | u_933260:8 | u_933258:8, u_933200:8 |
| ram:0x933100 | 8 | LOAD | u_933268:4 | 0x1:8, u_933260:8 |
| ram:0x933100 | 9 | INT_ADD | u_933280:8 | RCX, 0x18:8 |
| ram:0x933100 | 10 | LOAD | u_933288:8 | 0x1:8, u_933280:8 |
| ram:0x933100 | 11 | INT_ADD | u_933290:8 | u_933288:8, u_933200:8 |
| ram:0x933100 | 12 | LOAD | u_933298:4 | 0x1:8, u_933290:8 |
| ram:0x933100 | 13 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x933100 … ram:0x933100\nops=14"]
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
F1_V5["V5 SSA output\nu_933238:4"]
F1_V9["V9 SSA output\nu_933268:4"]
F1_V13["V13 SSA output\nu_933298:4"]
F1_V14["V14 local entry\nregister:0x10:4"]
class F1_V14 entryPoint;
F1_V15["V15 constant\n0x4:8\n0x4"]
class F1_V15 constantValue;
F1_V16["V16 local entry\nRCX"]
class F1_V16 entryPoint;
F1_V17["V17 constant\n0x8:8\n0x8"]
class F1_V17 constantValue;
F1_V18["V18 constant\n0x1:8\n0x1"]
class F1_V18 constantValue;
F1_V19["V19 constant\n0x10:8\n0x10"]
class F1_V19 constantValue;
F1_V20["V20 constant\n0x18:8\n0x18"]
class F1_V20 constantValue;
F1_V21["V21 constant\n0x0:8\n0x0"]
class F1_V21 constantValue;
F1_O1["O1 INT_MULT\nB1"]
F1_O2["O2 INT_ADD\nB1"]
F1_O3["O3 LOAD\nB1"]
class F1_O3 loadStoreOperation;
F1_O4["O4 INT_ADD\nB1"]
F1_O5["O5 LOAD\nB1"]
class F1_O5 loadStoreOperation;
F1_O6["O6 INT_ADD\nB1"]
F1_O7["O7 LOAD\nB1"]
class F1_O7 loadStoreOperation;
F1_O8["O8 INT_ADD\nB1"]
F1_O9["O9 LOAD\nB1"]
class F1_O9 loadStoreOperation;
F1_O10["O10 INT_ADD\nB1"]
F1_O11["O11 LOAD\nB1"]
class F1_O11 loadStoreOperation;
F1_O12["O12 INT_ADD\nB1"]
F1_O13["O13 LOAD\nB1"]
class F1_O13 loadStoreOperation;
F1_O14["O14 RETURN\nB1"]
F1_V14 -->|input 0| F1_O1
F1_V15 -->|input 1| F1_O1
F1_V16 -->|input 0| F1_O2
F1_V17 -->|input 1| F1_O2
F1_V18 -->|input 0| F1_O3
F1_O2 -->|writes u_933220:8 / input 1| F1_O3
F1_O3 -->|writes u_933228:8 / input 0| F1_O4
F1_O1 -->|writes u_933200:8 / input 1| F1_O4
F1_V18 -->|input 0| F1_O5
F1_O4 -->|writes u_933230:8 / input 1| F1_O5
F1_O5 -->|writes u_933238:4| F1_V5
F1_V16 -->|input 0| F1_O6
F1_V19 -->|input 1| F1_O6
F1_V18 -->|input 0| F1_O7
F1_O6 -->|writes u_933250:8 / input 1| F1_O7
F1_O7 -->|writes u_933258:8 / input 0| F1_O8
F1_O1 -->|writes u_933200:8 / input 1| F1_O8
F1_V18 -->|input 0| F1_O9
F1_O8 -->|writes u_933260:8 / input 1| F1_O9
F1_O9 -->|writes u_933268:4| F1_V9
F1_V16 -->|input 0| F1_O10
F1_V20 -->|input 1| F1_O10
F1_V18 -->|input 0| F1_O11
F1_O10 -->|writes u_933280:8 / input 1| F1_O11
F1_O11 -->|writes u_933288:8 / input 0| F1_O12
F1_O1 -->|writes u_933200:8 / input 1| F1_O12
F1_V18 -->|input 0| F1_O13
F1_O12 -->|writes u_933290:8 / input 1| F1_O13
F1_O13 -->|writes u_933298:4| F1_V13
F1_V21 -->|input 0| F1_O14
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x933100 + 0 | INT_MULT | V14, V15 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x933100 + 1 | INT_ADD | V16, V17 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x933100 + 2 | LOAD | V18, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x933100 + 3 | INT_ADD | V3, V1 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x933100 + 4 | LOAD | V18, V4 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x933100 + 5 | INT_ADD | V16, V19 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x933100 + 6 | LOAD | V18, V6 | V7 | true | exact under CFG |
| O8 | B1 | ram:0x933100 + 7 | INT_ADD | V7, V1 | V8 | true | exact under CFG |
| O9 | B1 | ram:0x933100 + 8 | LOAD | V18, V8 | V9 | true | exact under CFG |
| O10 | B1 | ram:0x933100 + 9 | INT_ADD | V16, V20 | V10 | true | exact under CFG |
| O11 | B1 | ram:0x933100 + 10 | LOAD | V18, V10 | V11 | true | exact under CFG |
| O12 | B1 | ram:0x933100 + 11 | INT_ADD | V11, V1 | V12 | true | exact under CFG |
| O13 | B1 | ram:0x933100 + 12 | LOAD | V18, V12 | V13 | true | exact under CFG |
| O14 | B1 | ram:0x933100 + 13 | RETURN | V21 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_933200:8 | O1 | — |  | yes |
| V2 | SSA output | u_933220:8 | O2 | — |  | yes |
| V3 | SSA output | u_933228:8 | O3 | — |  | yes |
| V4 | SSA output | u_933230:8 | O4 | — |  | yes |
| V5 | SSA output | u_933238:4 | O5 | — |  | yes |
| V6 | SSA output | u_933250:8 | O6 | — |  | yes |
| V7 | SSA output | u_933258:8 | O7 | — |  | yes |
| V8 | SSA output | u_933260:8 | O8 | — |  | yes |
| V9 | SSA output | u_933268:4 | O9 | — |  | yes |
| V10 | SSA output | u_933280:8 | O10 | — |  | yes |
| V11 | SSA output | u_933288:8 | O11 | — |  | yes |
| V12 | SSA output | u_933290:8 | O12 | — |  | yes |
| V13 | SSA output | u_933298:4 | O13 | — |  | yes |
| V14 | local entry | register:0x10:4 | — | — |  | yes |
| V15 | constant | 0x4:8 | — | 0x4 |  | yes |
| V16 | local entry | RCX | — | — |  | yes |
| V17 | constant | 0x8:8 | — | 0x8 |  | yes |
| V18 | constant | 0x1:8 | — | 0x1 |  | yes |
| V19 | constant | 0x10:8 | — | 0x10 |  | yes |
| V20 | constant | 0x18:8 | — | 0x18 |  | yes |
| V21 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O1 INT_MULT input[0] | V14 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 INT_ADD input[0] | V16 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O3 LOAD input[1] | V2 | u_933220:8 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V3 | u_933228:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O4 INT_ADD input[1] | V1 | u_933200:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O5 LOAD input[1] | V4 | u_933230:8 |
| RCX (register offset 0x8, 8 bytes) | O5 LOAD input[1] | V4 | u_933230:8 |
| RCX (register offset 0x8, 8 bytes) | O6 INT_ADD input[0] | V16 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O7 LOAD input[1] | V6 | u_933250:8 |
| RCX (register offset 0x8, 8 bytes) | O8 INT_ADD input[0] | V7 | u_933258:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O8 INT_ADD input[1] | V1 | u_933200:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O9 LOAD input[1] | V8 | u_933260:8 |
| RCX (register offset 0x8, 8 bytes) | O9 LOAD input[1] | V8 | u_933260:8 |
| RCX (register offset 0x8, 8 bytes) | O10 INT_ADD input[0] | V16 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O11 LOAD input[1] | V10 | u_933280:8 |
| RCX (register offset 0x8, 8 bytes) | O12 INT_ADD input[0] | V11 | u_933288:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O12 INT_ADD input[1] | V1 | u_933200:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O13 LOAD input[1] | V12 | u_933290:8 |
| RCX (register offset 0x8, 8 bytes) | O13 LOAD input[1] | V12 | u_933290:8 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | must read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O3 | LOAD | V2 | V3 | 8 | none observed | no |
| M2 | O5 | LOAD | V4 | V5 | 4 | M1 | no |
| M3 | O7 | LOAD | V6 | V7 | 8 | M2 | no |
| M4 | O9 | LOAD | V8 | V9 | 4 | M3 | no |
| M5 | O11 | LOAD | V10 | V11 | 8 | M4 | no |
| M6 | O13 | LOAD | V12 | V13 | 4 | M5 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: struct_of_arrays_reader / V1 SSA output / u_933200:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(("struct_of_arrays_reader / V1 SSA output<br/>u_933200:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_V14(["struct_of_arrays_reader / V14 local entry<br/>register:0x10:4"])
class F1_V14 entryPoint;
F1_V15(["struct_of_arrays_reader / V15 constant<br/>0x4:8<br/>0x4"])
class F1_V15 constantValue;
F1_O1["struct_of_arrays_reader / O1 INT_MULT<br/>ram:0x933100<br/>writes u_933200:8<br/>inputs register:0x10:4, 0x4:8"]
F1_O1 -->|value / def-use / must| F1_V14
F1_O1 -->|value / def-use / must| F1_V15
F1_V1 -->|value / def-use / must| F1_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>node: struct_of_arrays_reader / V14 local entry<br/>register:0x10:4<br/>guard: unknown<br/>certainty: unknown"}}
F1_V14 -.->|incomplete frontier| F1_V1_BACKWARD_FRONTIER_0
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **13**; nodes: **13**; edges: **12**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(("struct_of_arrays_reader / V1 SSA output<br/>u_933200:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_V4(["struct_of_arrays_reader / V4 SSA output<br/>u_933230:8<br/>def O4"])
F1_V5(["struct_of_arrays_reader / V5 SSA output<br/>u_933238:4<br/>def O5"])
F1_V8(["struct_of_arrays_reader / V8 SSA output<br/>u_933260:8<br/>def O8"])
F1_V9(["struct_of_arrays_reader / V9 SSA output<br/>u_933268:4<br/>def O9"])
F1_V12(["struct_of_arrays_reader / V12 SSA output<br/>u_933290:8<br/>def O12"])
F1_V13(["struct_of_arrays_reader / V13 SSA output<br/>u_933298:4<br/>def O13"])
F1_O4["struct_of_arrays_reader / O4 INT_ADD<br/>ram:0x933100<br/>writes u_933230:8<br/>inputs u_933228:8, u_933200:8"]
F1_O5["struct_of_arrays_reader / O5 LOAD<br/>ram:0x933100<br/>writes u_933238:4<br/>inputs 0x1:8, u_933230:8"]
class F1_O5 loadStoreOperation;
F1_O8["struct_of_arrays_reader / O8 INT_ADD<br/>ram:0x933100<br/>writes u_933260:8<br/>inputs u_933258:8, u_933200:8"]
F1_O9["struct_of_arrays_reader / O9 LOAD<br/>ram:0x933100<br/>writes u_933268:4<br/>inputs 0x1:8, u_933260:8"]
class F1_O9 loadStoreOperation;
F1_O12["struct_of_arrays_reader / O12 INT_ADD<br/>ram:0x933100<br/>writes u_933290:8<br/>inputs u_933288:8, u_933200:8"]
F1_O13["struct_of_arrays_reader / O13 LOAD<br/>ram:0x933100<br/>writes u_933298:4<br/>inputs 0x1:8, u_933290:8"]
class F1_O13 loadStoreOperation;
F1_V1 -->|value / def-use / must| F1_O4
F1_V1 -->|value / def-use / must| F1_O8
F1_V1 -->|value / def-use / must| F1_O12
F1_V4 -->|address / must| F1_O5
F1_V8 -->|address / must| F1_O9
F1_V12 -->|address / must| F1_O13
F1_O4 -->|value / def-use / must| F1_V4
F1_O5 -->|value / def-use / must| F1_V5
F1_O8 -->|value / def-use / must| F1_V8
F1_O9 -->|value / def-use / must| F1_V9
F1_O12 -->|value / def-use / must| F1_V12
F1_O13 -->|value / def-use / must| F1_V13
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

