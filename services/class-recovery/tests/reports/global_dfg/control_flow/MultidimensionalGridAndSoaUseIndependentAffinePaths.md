# Global DFG Integration Report: MultidimensionalGridAndSoaUseIndependentAffinePaths

A bounded 16-byte AoS record uses an exact zero-extended shift; a wrapping 32-bit shift remains opaque; and a separate 20-byte record uses an exact strength-reduced shift/add/multiply chain. A two-dimensional grid retains independent row and column strides, while three bounded SOA lanes remain separate owners.

## Call graph

Each function appears once. Solid edges identify direct targets; dotted edges mark indirect, ambiguous, or otherwise unresolved targets. A direct target outside this report is shown as an address node.

```mermaid
flowchart TD
CALL_F0(["particle_batch_reader<br/>ram:0x932f00"])
CALL_F1(["wrapped_shift_reader<br/>ram:0x932f40"])
CALL_F2(["strength_reduced_stride_reader<br/>ram:0x932f80"])
CALL_F3(["two_dimensional_grid_reader<br/>ram:0x933000"])
CALL_F4(["struct_of_arrays_reader<br/>ram:0x933100"])
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_F3 reportFunction;
class CALL_F4 reportFunction;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v24-a0e788a7de7ca15c2f7e4942a5a0bd4e848eaa4b5bfa36290be11a28c8f7933d` (epoch 1) pinned to Global DFG target revision 5. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| particle_batch_reader | none | no | none |
| wrapped_shift_reader | none | no | none |
| strength_reduced_stride_reader | none | no | none |
| two_dimensional_grid_reader | none | no | none |
| struct_of_arrays_reader | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| particle_batch_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| wrapped_shift_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| strength_reduced_stride_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| two_dimensional_grid_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| struct_of_arrays_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| particle_batch_reader | ram:0x932f00 | 5 | 19 | 25 | 0 | 4 | yes |
| wrapped_shift_reader | ram:0x932f40 | 1 | 7 | 13 | 0 | 1 | yes |
| strength_reduced_stride_reader | ram:0x932f80 | 3 | 14 | 20 | 0 | 2 | yes |
| two_dimensional_grid_reader | ram:0x933000 | 5 | 13 | 20 | 0 | 1 | yes |
| struct_of_arrays_reader | ram:0x933100 | 3 | 19 | 25 | 0 | 7 | yes |

## Query observations

- Backward and forward traversals compare the exact AoS shift, the opaque wrapped shift, and the normalized 20-byte chain; the grid-address route keeps both dimension terms; and the SOA scale fans out to three lanes.

## Function particle_batch_reader

Entry: ram:0x932f00; local graph revision: 1; incomplete CFG: no; data byte order: little endian.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct Particle {
    float x;
    float y;
    float z;
    unsigned int flags;
};
struct ParticleBatch {
    unsigned int count;
    unsigned int reserved_04;
    unsigned char reserved_08[8];
    Particle elements[];
};
void update_particle(ParticleBatch *batch, unsigned int i) {
    if (i < batch->count && i < 32) {
        (void)batch->elements[i].z;
        batch->elements[i].flags |= 1;
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x932f00 | 0 | INT_ADD | u_933000:8 | RCX, 0x0:8 |
| ram:0x932f00 | 1 | LOAD | u_933008:4 | 0x1:8, u_933000:8 |
| ram:0x932f00 | 2 | INT_LESS | u_933010:1 | register:0x10:4, u_933008:4 |
| ram:0x932f00 | 3 | CBRANCH | — | 0x932f02:8, u_933010:1 |
| ram:0x932f01 | 0 | RETURN | — | 0x0:8 |
| ram:0x932f02 | 0 | INT_LESS | u_933018:1 | register:0x10:4, 0x20:4 |
| ram:0x932f02 | 1 | CBRANCH | — | 0x932f04:8, u_933018:1 |
| ram:0x932f03 | 0 | RETURN | — | 0x0:8 |
| ram:0x932f04 | 0 | INT_ZEXT | u_933100:8 | register:0x10:4 |
| ram:0x932f04 | 1 | INT_LEFT | u_933108:8 | u_933100:8, 0x4:8 |
| ram:0x932f04 | 2 | INT_ADD | u_933110:8 | RCX, 0x10:8 |
| ram:0x932f04 | 3 | INT_ADD | u_933118:8 | u_933110:8, u_933108:8 |
| ram:0x932f04 | 4 | INT_ADD | u_933120:8 | u_933118:8, 0x8:8 |
| ram:0x932f04 | 5 | LOAD | u_933128:4 | 0x1:8, u_933120:8 |
| ram:0x932f04 | 6 | INT_ADD | u_933130:8 | u_933118:8, 0xc:8 |
| ram:0x932f04 | 7 | LOAD | u_933138:4 | 0x1:8, u_933130:8 |
| ram:0x932f04 | 8 | INT_OR | u_933140:4 | u_933138:4, 0x1:4 |
| ram:0x932f04 | 9 | STORE | — | 0x1:8, u_933130:8, u_933140:4 |
| ram:0x932f04 | 10 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0x932f00 … ram:0x932f00\nops=4"]
F0_B2["B2\nram:0x932f01 … ram:0x932f01\nops=1"]
F0_B3["B3\nram:0x932f02 … ram:0x932f02\nops=2"]
F0_B4["B4\nram:0x932f03 … ram:0x932f03\nops=1"]
F0_B5["B5\nram:0x932f04 … ram:0x932f04\nops=11"]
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
| e2 | B1 | 0 | B3 | 0 | taken | register:16:4 <u value:v2[u_933008:4] | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | register:16:4 >=u value:v2[u_933008:4] | no |
| e4 | B3 | 0 | B5 | 0 | taken | register:16:4 <u 0x20:4 | no |
| e5 | B3 | 1 | B4 | 0 | fallthrough | register:16:4 >=u 0x20:4 | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V10["V10 SSA output\nu_933128:4"]
F0_V14["V14 local entry\nRCX"]
class F0_V14 entryPoint;
F0_V15["V15 constant\n0x0:8\n0x0"]
class F0_V15 constantValue;
F0_V16["V16 constant\n0x1:8\n0x1"]
class F0_V16 constantValue;
F0_V17["V17 local entry\nregister:0x10:4"]
class F0_V17 entryPoint;
F0_V18["V18 constant\n0x932f02:8\n0x932f02"]
class F0_V18 constantValue;
F0_V19["V19 constant\n0x20:4\n0x20"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0x932f04:8\n0x932f04"]
class F0_V20 constantValue;
F0_V21["V21 constant\n0x4:8\n0x4"]
class F0_V21 constantValue;
F0_V22["V22 constant\n0x10:8\n0x10"]
class F0_V22 constantValue;
F0_V23["V23 constant\n0x8:8\n0x8"]
class F0_V23 constantValue;
F0_V24["V24 constant\n0xc:8\n0xc"]
class F0_V24 constantValue;
F0_V25["V25 constant\n0x1:4\n0x1"]
class F0_V25 constantValue;
F0_O1["O1 INT_ADD\nB1"]
F0_O2["O2 LOAD\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 INT_LESS\nB1"]
F0_O4["O4 CBRANCH\nB1"]
F0_O5["O5 RETURN\nB2"]
F0_O6["O6 INT_LESS\nB3"]
F0_O7["O7 CBRANCH\nB3"]
F0_O8["O8 RETURN\nB4"]
F0_O9["O9 INT_ZEXT\nB5"]
F0_O10["O10 INT_LEFT\nB5"]
F0_O11["O11 INT_ADD\nB5"]
F0_O12["O12 INT_ADD\nB5"]
F0_O13["O13 INT_ADD\nB5"]
F0_O14["O14 LOAD\nB5"]
class F0_O14 loadStoreOperation;
F0_O15["O15 INT_ADD\nB5"]
F0_O16["O16 LOAD\nB5"]
class F0_O16 loadStoreOperation;
F0_O17["O17 INT_OR\nB5"]
F0_O18["O18 STORE\nB5"]
class F0_O18 loadStoreOperation;
F0_O19["O19 RETURN\nB5"]
F0_V14 -->|input 0| F0_O1
F0_V15 -->|input 1| F0_O1
F0_V16 -->|input 0| F0_O2
F0_O1 -->|writes u_933000:8 / input 1| F0_O2
F0_V17 -->|input 0| F0_O3
F0_O2 -->|writes u_933008:4 / input 1| F0_O3
F0_V18 -->|input 0| F0_O4
F0_O3 -->|writes u_933010:1 / input 1| F0_O4
F0_V15 -->|input 0| F0_O5
F0_V17 -->|input 0| F0_O6
F0_V19 -->|input 1| F0_O6
F0_V20 -->|input 0| F0_O7
F0_O6 -->|writes u_933018:1 / input 1| F0_O7
F0_V15 -->|input 0| F0_O8
F0_V17 -->|input 0| F0_O9
F0_O9 -->|writes u_933100:8 / input 0| F0_O10
F0_V21 -->|input 1| F0_O10
F0_V14 -->|input 0| F0_O11
F0_V22 -->|input 1| F0_O11
F0_O11 -->|writes u_933110:8 / input 0| F0_O12
F0_O10 -->|writes u_933108:8 / input 1| F0_O12
F0_O12 -->|writes u_933118:8 / input 0| F0_O13
F0_V23 -->|input 1| F0_O13
F0_V16 -->|input 0| F0_O14
F0_O13 -->|writes u_933120:8 / input 1| F0_O14
F0_O14 -->|writes u_933128:4| F0_V10
F0_O12 -->|writes u_933118:8 / input 0| F0_O15
F0_V24 -->|input 1| F0_O15
F0_V16 -->|input 0| F0_O16
F0_O15 -->|writes u_933130:8 / input 1| F0_O16
F0_O16 -->|writes u_933138:4 / input 0| F0_O17
F0_V25 -->|input 1| F0_O17
F0_V16 -->|input 0| F0_O18
F0_O15 -->|writes u_933130:8 / input 1| F0_O18
F0_O17 -->|writes u_933140:4 / input 2| F0_O18
F0_V15 -->|input 0| F0_O19
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x932f00 + 0 | INT_ADD | V14, V15 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x932f00 + 1 | LOAD | V16, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x932f00 + 2 | INT_LESS | V17, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x932f00 + 3 | CBRANCH | V18, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x932f01 + 0 | RETURN | V15 | — | (true && register:16:4 >=u value:v2[u_933008:4]) | exact under CFG |
| O6 | B3 | ram:0x932f02 + 0 | INT_LESS | V17, V19 | V4 | (true && register:16:4 <u value:v2[u_933008:4]) | exact under CFG |
| O7 | B3 | ram:0x932f02 + 1 | CBRANCH | V20, V4 | — | (true && register:16:4 <u value:v2[u_933008:4]) | exact under CFG |
| O8 | B4 | ram:0x932f03 + 0 | RETURN | V15 | — | ((true && register:16:4 <u value:v2[u_933008:4]) && register:16:4 >=u 0x20:4) | exact under CFG |
| O9 | B5 | ram:0x932f04 + 0 | INT_ZEXT | V17 | V5 | ((true && register:16:4 <u value:v2[u_933008:4]) && register:16:4 <u 0x20:4) | exact under CFG |
| O10 | B5 | ram:0x932f04 + 1 | INT_LEFT | V5, V21 | V6 | ((true && register:16:4 <u value:v2[u_933008:4]) && register:16:4 <u 0x20:4) | exact under CFG |
| O11 | B5 | ram:0x932f04 + 2 | INT_ADD | V14, V22 | V7 | ((true && register:16:4 <u value:v2[u_933008:4]) && register:16:4 <u 0x20:4) | exact under CFG |
| O12 | B5 | ram:0x932f04 + 3 | INT_ADD | V7, V6 | V8 | ((true && register:16:4 <u value:v2[u_933008:4]) && register:16:4 <u 0x20:4) | exact under CFG |
| O13 | B5 | ram:0x932f04 + 4 | INT_ADD | V8, V23 | V9 | ((true && register:16:4 <u value:v2[u_933008:4]) && register:16:4 <u 0x20:4) | exact under CFG |
| O14 | B5 | ram:0x932f04 + 5 | LOAD | V16, V9 | V10 | ((true && register:16:4 <u value:v2[u_933008:4]) && register:16:4 <u 0x20:4) | exact under CFG |
| O15 | B5 | ram:0x932f04 + 6 | INT_ADD | V8, V24 | V11 | ((true && register:16:4 <u value:v2[u_933008:4]) && register:16:4 <u 0x20:4) | exact under CFG |
| O16 | B5 | ram:0x932f04 + 7 | LOAD | V16, V11 | V12 | ((true && register:16:4 <u value:v2[u_933008:4]) && register:16:4 <u 0x20:4) | exact under CFG |
| O17 | B5 | ram:0x932f04 + 8 | INT_OR | V12, V25 | V13 | ((true && register:16:4 <u value:v2[u_933008:4]) && register:16:4 <u 0x20:4) | exact under CFG |
| O18 | B5 | ram:0x932f04 + 9 | STORE | V16, V11, V13 | — | ((true && register:16:4 <u value:v2[u_933008:4]) && register:16:4 <u 0x20:4) | exact under CFG |
| O19 | B5 | ram:0x932f04 + 10 | RETURN | V15 | — | ((true && register:16:4 <u value:v2[u_933008:4]) && register:16:4 <u 0x20:4) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_933000:8 | O1 | — |  | yes |
| V2 | SSA output | u_933008:4 | O2 | — |  | yes |
| V3 | SSA output | u_933010:1 | O3 | — |  | yes |
| V4 | SSA output | u_933018:1 | O6 | — |  | yes |
| V5 | SSA output | u_933100:8 | O9 | — |  | yes |
| V6 | SSA output | u_933108:8 | O10 | — |  | yes |
| V7 | SSA output | u_933110:8 | O11 | — |  | yes |
| V8 | SSA output | u_933118:8 | O12 | — |  | yes |
| V9 | SSA output | u_933120:8 | O13 | — |  | yes |
| V10 | SSA output | u_933128:4 | O14 | — |  | yes |
| V11 | SSA output | u_933130:8 | O15 | — |  | yes |
| V12 | SSA output | u_933138:4 | O16 | — |  | yes |
| V13 | SSA output | u_933140:4 | O17 | — |  | yes |
| V14 | local entry | RCX | — | — |  | yes |
| V15 | constant | 0x0:8 | — | 0x0 |  | yes |
| V16 | constant | 0x1:8 | — | 0x1 |  | yes |
| V17 | local entry | register:0x10:4 | — | — |  | yes |
| V18 | constant | 0x932f02:8 | — | 0x932f02 |  | yes |
| V19 | constant | 0x20:4 | — | 0x20 |  | yes |
| V20 | constant | 0x932f04:8 | — | 0x932f04 |  | yes |
| V21 | constant | 0x4:8 | — | 0x4 |  | yes |
| V22 | constant | 0x10:8 | — | 0x10 |  | yes |
| V23 | constant | 0x8:8 | — | 0x8 |  | yes |
| V24 | constant | 0xc:8 | — | 0xc |  | yes |
| V25 | constant | 0x1:4 | — | 0x1 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V14 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_933000:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O3 INT_LESS input[0] | V17 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O3 INT_LESS input[1] | V2 | u_933008:4 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O4 CBRANCH input[1] | V3 | u_933010:1 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_933010:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 INT_LESS input[0] | V17 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 CBRANCH input[1] | V4 | u_933018:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O9 INT_ZEXT input[0] | V17 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O10 INT_LEFT input[0] | V5 | u_933100:8 |
| RCX (register offset 0x8, 8 bytes) | O11 INT_ADD input[0] | V14 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O12 INT_ADD input[0] | V7 | u_933110:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O12 INT_ADD input[1] | V6 | u_933108:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O13 INT_ADD input[0] | V8 | u_933118:8 |
| RCX (register offset 0x8, 8 bytes) | O13 INT_ADD input[0] | V8 | u_933118:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O14 LOAD input[1] | V9 | u_933120:8 |
| RCX (register offset 0x8, 8 bytes) | O14 LOAD input[1] | V9 | u_933120:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O15 INT_ADD input[0] | V8 | u_933118:8 |
| RCX (register offset 0x8, 8 bytes) | O15 INT_ADD input[0] | V8 | u_933118:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O16 LOAD input[1] | V11 | u_933130:8 |
| RCX (register offset 0x8, 8 bytes) | O16 LOAD input[1] | V11 | u_933130:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O17 INT_OR input[0] | V12 | u_933138:4 |
| RCX (register offset 0x8, 8 bytes) | O17 INT_OR input[0] | V12 | u_933138:4 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O18 STORE input[1] | V11 | u_933130:8 |
| RCX (register offset 0x8, 8 bytes) | O18 STORE input[1] | V11 | u_933130:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O18 STORE input[2] | V13 | u_933140:4 |
| RCX (register offset 0x8, 8 bytes) | O18 STORE input[2] | V13 | u_933140:4 |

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
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O14 | LOAD | V9 | V10 | 4 | M1 | no |
| M3 | O16 | LOAD | V11 | V12 | 4 | M2 | no |
| M4 | O18 | STORE | V11 | V13 | 4 | M3 | no |

## Function wrapped_shift_reader

Entry: ram:0x932f40; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
void read_after_wrapping_shift(unsigned char *base, unsigned int i) {
    unsigned int wrapped = i << 4;
    (void)*(unsigned int *)(base + 0x10 + (unsigned long long)wrapped + 8);
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x932f40 | 0 | INT_LEFT | u_933040:4 | register:0x10:4, 0x4:4 |
| ram:0x932f40 | 1 | INT_ZEXT | u_933048:8 | u_933040:4 |
| ram:0x932f40 | 2 | INT_ADD | u_933050:8 | RCX, 0x10:8 |
| ram:0x932f40 | 3 | INT_ADD | u_933058:8 | u_933050:8, u_933048:8 |
| ram:0x932f40 | 4 | INT_ADD | u_933060:8 | u_933058:8, 0x8:8 |
| ram:0x932f40 | 5 | LOAD | u_933068:4 | 0x1:8, u_933060:8 |
| ram:0x932f40 | 6 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0x932f40 … ram:0x932f40\nops=7"]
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
F1_V6["V6 SSA output\nu_933068:4"]
F1_V7["V7 local entry\nregister:0x10:4"]
class F1_V7 entryPoint;
F1_V8["V8 constant\n0x4:4\n0x4"]
class F1_V8 constantValue;
F1_V9["V9 local entry\nRCX"]
class F1_V9 entryPoint;
F1_V10["V10 constant\n0x10:8\n0x10"]
class F1_V10 constantValue;
F1_V11["V11 constant\n0x8:8\n0x8"]
class F1_V11 constantValue;
F1_V12["V12 constant\n0x1:8\n0x1"]
class F1_V12 constantValue;
F1_V13["V13 constant\n0x0:8\n0x0"]
class F1_V13 constantValue;
F1_O1["O1 INT_LEFT\nB1"]
F1_O2["O2 INT_ZEXT\nB1"]
F1_O3["O3 INT_ADD\nB1"]
F1_O4["O4 INT_ADD\nB1"]
F1_O5["O5 INT_ADD\nB1"]
F1_O6["O6 LOAD\nB1"]
class F1_O6 loadStoreOperation;
F1_O7["O7 RETURN\nB1"]
F1_V7 -->|input 0| F1_O1
F1_V8 -->|input 1| F1_O1
F1_O1 -->|writes u_933040:4 / input 0| F1_O2
F1_V9 -->|input 0| F1_O3
F1_V10 -->|input 1| F1_O3
F1_O3 -->|writes u_933050:8 / input 0| F1_O4
F1_O2 -->|writes u_933048:8 / input 1| F1_O4
F1_O4 -->|writes u_933058:8 / input 0| F1_O5
F1_V11 -->|input 1| F1_O5
F1_V12 -->|input 0| F1_O6
F1_O5 -->|writes u_933060:8 / input 1| F1_O6
F1_O6 -->|writes u_933068:4| F1_V6
F1_V13 -->|input 0| F1_O7
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x932f40 + 0 | INT_LEFT | V7, V8 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x932f40 + 1 | INT_ZEXT | V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x932f40 + 2 | INT_ADD | V9, V10 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x932f40 + 3 | INT_ADD | V3, V2 | V4 | true | exact under CFG |
| O5 | B1 | ram:0x932f40 + 4 | INT_ADD | V4, V11 | V5 | true | exact under CFG |
| O6 | B1 | ram:0x932f40 + 5 | LOAD | V12, V5 | V6 | true | exact under CFG |
| O7 | B1 | ram:0x932f40 + 6 | RETURN | V13 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_933040:4 | O1 | — |  | yes |
| V2 | SSA output | u_933048:8 | O2 | — |  | yes |
| V3 | SSA output | u_933050:8 | O3 | — |  | yes |
| V4 | SSA output | u_933058:8 | O4 | — |  | yes |
| V5 | SSA output | u_933060:8 | O5 | — |  | yes |
| V6 | SSA output | u_933068:4 | O6 | — |  | yes |
| V7 | local entry | register:0x10:4 | — | — |  | yes |
| V8 | constant | 0x4:4 | — | 0x4 |  | yes |
| V9 | local entry | RCX | — | — |  | yes |
| V10 | constant | 0x10:8 | — | 0x10 |  | yes |
| V11 | constant | 0x8:8 | — | 0x8 |  | yes |
| V12 | constant | 0x1:8 | — | 0x1 |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O1 INT_LEFT input[0] | V7 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O2 INT_ZEXT input[0] | V1 | u_933040:4 |
| RCX (register offset 0x8, 8 bytes) | O3 INT_ADD input[0] | V9 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V3 | u_933050:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O4 INT_ADD input[1] | V2 | u_933048:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O5 INT_ADD input[0] | V4 | u_933058:8 |
| RCX (register offset 0x8, 8 bytes) | O5 INT_ADD input[0] | V4 | u_933058:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 LOAD input[1] | V5 | u_933060:8 |
| RCX (register offset 0x8, 8 bytes) | O6 LOAD input[1] | V5 | u_933060:8 |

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
| M1 | O6 | LOAD | V5 | V6 | 4 | none observed | no |

## Function strength_reduced_stride_reader

Entry: ram:0x932f80; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct StrideTwentyRecord {
    unsigned char prefix[8];
    unsigned int value;
    unsigned char tail[8];
};
struct StrideTwentyBatch {
    unsigned int count;
    unsigned char padding[12];
    StrideTwentyRecord records[];
};
void read_stride_twenty(StrideTwentyBatch *batch, unsigned int i) {
    if (i < batch->count) (void)batch->records[i].value;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x932f80 | 0 | INT_ADD | u_933080:8 | RCX, 0x0:8 |
| ram:0x932f80 | 1 | LOAD | u_933088:4 | 0x1:8, u_933080:8 |
| ram:0x932f80 | 2 | INT_LESS | u_933090:1 | register:0x10:4, u_933088:4 |
| ram:0x932f80 | 3 | CBRANCH | — | 0x932f82:8, u_933090:1 |
| ram:0x932f81 | 0 | RETURN | — | 0x0:8 |
| ram:0x932f82 | 0 | INT_ZEXT | u_933180:8 | register:0x10:4 |
| ram:0x932f82 | 1 | INT_LEFT | u_933188:8 | u_933180:8, 0x2:8 |
| ram:0x932f82 | 2 | INT_ADD | u_933190:8 | u_933188:8, u_933180:8 |
| ram:0x932f82 | 3 | INT_MULT | u_933198:8 | u_933190:8, 0x4:8 |
| ram:0x932f82 | 4 | INT_ADD | u_9331a0:8 | RCX, 0x10:8 |
| ram:0x932f82 | 5 | INT_ADD | u_9331a8:8 | u_9331a0:8, u_933198:8 |
| ram:0x932f82 | 6 | INT_ADD | u_9331b0:8 | u_9331a8:8, 0x8:8 |
| ram:0x932f82 | 7 | LOAD | u_9331b8:4 | 0x1:8, u_9331b0:8 |
| ram:0x932f82 | 8 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0x932f80 … ram:0x932f80\nops=4"]
F2_B2["B2\nram:0x932f81 … ram:0x932f81\nops=1"]
F2_B3["B3\nram:0x932f82 … ram:0x932f82\nops=9"]
F2_ENTRY -->|entry e1| F2_B1
F2_B1 -->|e2 taken / in-slot 0| F2_B3
F2_B1 -->|e3 fallthrough / in-slot 0| F2_B2
class F2_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | register:16:4 <u value:v2[u_933088:4] | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | register:16:4 >=u value:v2[u_933088:4] | no |
</details>

### Local DFG

```mermaid
flowchart LR
F2_V11["V11 SSA output\nu_9331b8:4"]
F2_V12["V12 local entry\nRCX"]
class F2_V12 entryPoint;
F2_V13["V13 constant\n0x0:8\n0x0"]
class F2_V13 constantValue;
F2_V14["V14 constant\n0x1:8\n0x1"]
class F2_V14 constantValue;
F2_V15["V15 local entry\nregister:0x10:4"]
class F2_V15 entryPoint;
F2_V16["V16 constant\n0x932f82:8\n0x932f82"]
class F2_V16 constantValue;
F2_V17["V17 constant\n0x2:8\n0x2"]
class F2_V17 constantValue;
F2_V18["V18 constant\n0x4:8\n0x4"]
class F2_V18 constantValue;
F2_V19["V19 constant\n0x10:8\n0x10"]
class F2_V19 constantValue;
F2_V20["V20 constant\n0x8:8\n0x8"]
class F2_V20 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 INT_LESS\nB1"]
F2_O4["O4 CBRANCH\nB1"]
F2_O5["O5 RETURN\nB2"]
F2_O6["O6 INT_ZEXT\nB3"]
F2_O7["O7 INT_LEFT\nB3"]
F2_O8["O8 INT_ADD\nB3"]
F2_O9["O9 INT_MULT\nB3"]
F2_O10["O10 INT_ADD\nB3"]
F2_O11["O11 INT_ADD\nB3"]
F2_O12["O12 INT_ADD\nB3"]
F2_O13["O13 LOAD\nB3"]
class F2_O13 loadStoreOperation;
F2_O14["O14 RETURN\nB3"]
F2_V12 -->|input 0| F2_O1
F2_V13 -->|input 1| F2_O1
F2_V14 -->|input 0| F2_O2
F2_O1 -->|writes u_933080:8 / input 1| F2_O2
F2_V15 -->|input 0| F2_O3
F2_O2 -->|writes u_933088:4 / input 1| F2_O3
F2_V16 -->|input 0| F2_O4
F2_O3 -->|writes u_933090:1 / input 1| F2_O4
F2_V13 -->|input 0| F2_O5
F2_V15 -->|input 0| F2_O6
F2_O6 -->|writes u_933180:8 / input 0| F2_O7
F2_V17 -->|input 1| F2_O7
F2_O7 -->|writes u_933188:8 / input 0| F2_O8
F2_O6 -->|writes u_933180:8 / input 1| F2_O8
F2_O8 -->|writes u_933190:8 / input 0| F2_O9
F2_V18 -->|input 1| F2_O9
F2_V12 -->|input 0| F2_O10
F2_V19 -->|input 1| F2_O10
F2_O10 -->|writes u_9331a0:8 / input 0| F2_O11
F2_O9 -->|writes u_933198:8 / input 1| F2_O11
F2_O11 -->|writes u_9331a8:8 / input 0| F2_O12
F2_V20 -->|input 1| F2_O12
F2_V14 -->|input 0| F2_O13
F2_O12 -->|writes u_9331b0:8 / input 1| F2_O13
F2_O13 -->|writes u_9331b8:4| F2_V11
F2_V13 -->|input 0| F2_O14
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x932f80 + 0 | INT_ADD | V12, V13 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x932f80 + 1 | LOAD | V14, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x932f80 + 2 | INT_LESS | V15, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x932f80 + 3 | CBRANCH | V16, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x932f81 + 0 | RETURN | V13 | — | (true && register:16:4 >=u value:v2[u_933088:4]) | exact under CFG |
| O6 | B3 | ram:0x932f82 + 0 | INT_ZEXT | V15 | V4 | (true && register:16:4 <u value:v2[u_933088:4]) | exact under CFG |
| O7 | B3 | ram:0x932f82 + 1 | INT_LEFT | V4, V17 | V5 | (true && register:16:4 <u value:v2[u_933088:4]) | exact under CFG |
| O8 | B3 | ram:0x932f82 + 2 | INT_ADD | V5, V4 | V6 | (true && register:16:4 <u value:v2[u_933088:4]) | exact under CFG |
| O9 | B3 | ram:0x932f82 + 3 | INT_MULT | V6, V18 | V7 | (true && register:16:4 <u value:v2[u_933088:4]) | exact under CFG |
| O10 | B3 | ram:0x932f82 + 4 | INT_ADD | V12, V19 | V8 | (true && register:16:4 <u value:v2[u_933088:4]) | exact under CFG |
| O11 | B3 | ram:0x932f82 + 5 | INT_ADD | V8, V7 | V9 | (true && register:16:4 <u value:v2[u_933088:4]) | exact under CFG |
| O12 | B3 | ram:0x932f82 + 6 | INT_ADD | V9, V20 | V10 | (true && register:16:4 <u value:v2[u_933088:4]) | exact under CFG |
| O13 | B3 | ram:0x932f82 + 7 | LOAD | V14, V10 | V11 | (true && register:16:4 <u value:v2[u_933088:4]) | exact under CFG |
| O14 | B3 | ram:0x932f82 + 8 | RETURN | V13 | — | (true && register:16:4 <u value:v2[u_933088:4]) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_933080:8 | O1 | — |  | yes |
| V2 | SSA output | u_933088:4 | O2 | — |  | yes |
| V3 | SSA output | u_933090:1 | O3 | — |  | yes |
| V4 | SSA output | u_933180:8 | O6 | — |  | yes |
| V5 | SSA output | u_933188:8 | O7 | — |  | yes |
| V6 | SSA output | u_933190:8 | O8 | — |  | yes |
| V7 | SSA output | u_933198:8 | O9 | — |  | yes |
| V8 | SSA output | u_9331a0:8 | O10 | — |  | yes |
| V9 | SSA output | u_9331a8:8 | O11 | — |  | yes |
| V10 | SSA output | u_9331b0:8 | O12 | — |  | yes |
| V11 | SSA output | u_9331b8:4 | O13 | — |  | yes |
| V12 | local entry | RCX | — | — |  | yes |
| V13 | constant | 0x0:8 | — | 0x0 |  | yes |
| V14 | constant | 0x1:8 | — | 0x1 |  | yes |
| V15 | local entry | register:0x10:4 | — | — |  | yes |
| V16 | constant | 0x932f82:8 | — | 0x932f82 |  | yes |
| V17 | constant | 0x2:8 | — | 0x2 |  | yes |
| V18 | constant | 0x4:8 | — | 0x4 |  | yes |
| V19 | constant | 0x10:8 | — | 0x10 |  | yes |
| V20 | constant | 0x8:8 | — | 0x8 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V12 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_933080:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O3 INT_LESS input[0] | V15 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O3 INT_LESS input[1] | V2 | u_933088:4 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O4 CBRANCH input[1] | V3 | u_933090:1 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_933090:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 INT_ZEXT input[0] | V15 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 INT_LEFT input[0] | V4 | u_933180:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O8 INT_ADD input[0] | V5 | u_933188:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O8 INT_ADD input[1] | V4 | u_933180:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O9 INT_MULT input[0] | V6 | u_933190:8 |
| RCX (register offset 0x8, 8 bytes) | O10 INT_ADD input[0] | V12 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O11 INT_ADD input[0] | V8 | u_9331a0:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O11 INT_ADD input[1] | V7 | u_933198:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O12 INT_ADD input[0] | V9 | u_9331a8:8 |
| RCX (register offset 0x8, 8 bytes) | O12 INT_ADD input[0] | V9 | u_9331a8:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O13 LOAD input[1] | V10 | u_9331b0:8 |
| RCX (register offset 0x8, 8 bytes) | O13 LOAD input[1] | V10 | u_9331b0:8 |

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
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O13 | LOAD | V10 | V11 | 4 | M1 | no |

## Function two_dimensional_grid_reader

Entry: ram:0x933000; local graph revision: 4; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct GridParticle { float x; float y; float z; unsigned int flags; };
struct Grid { GridParticle cells[4][8]; };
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
F3_ENTRY([function entry])
F3_B1["B1\nram:0x933000 … ram:0x933000\nops=2"]
F3_B2["B2\nram:0x933001 … ram:0x933001\nops=1"]
F3_B3["B3\nram:0x933003 … ram:0x933003\nops=2"]
F3_B4["B4\nram:0x933005 … ram:0x933005\nops=1"]
F3_B5["B5\nram:0x933007 … ram:0x933007\nops=7"]
F3_ENTRY -->|entry e1| F3_B1
F3_B1 -->|e2 taken / in-slot 0| F3_B3
F3_B1 -->|e3 fallthrough / in-slot 0| F3_B2
F3_B3 -->|e4 taken / in-slot 0| F3_B5
F3_B3 -->|e5 fallthrough / in-slot 0| F3_B4
class F3_ENTRY entryPoint;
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
F3_V8["V8 SSA output\nu_933128:4"]
F3_V9["V9 local entry\nregister:0x10:4"]
class F3_V9 entryPoint;
F3_V10["V10 constant\n0x4:4\n0x4"]
class F3_V10 constantValue;
F3_V11["V11 constant\n0x933003:8\n0x933003"]
class F3_V11 constantValue;
F3_V12["V12 constant\n0x0:8\n0x0"]
class F3_V12 constantValue;
F3_V13["V13 local entry\nregister:0x40:4"]
class F3_V13 entryPoint;
F3_V14["V14 constant\n0x8:4\n0x8"]
class F3_V14 constantValue;
F3_V15["V15 constant\n0x933007:8\n0x933007"]
class F3_V15 constantValue;
F3_V16["V16 constant\n0x80:8\n0x80"]
class F3_V16 constantValue;
F3_V17["V17 constant\n0x10:8\n0x10"]
class F3_V17 constantValue;
F3_V18["V18 local entry\nRCX"]
class F3_V18 entryPoint;
F3_V19["V19 constant\n0x4:8\n0x4"]
class F3_V19 constantValue;
F3_V20["V20 constant\n0x1:8\n0x1"]
class F3_V20 constantValue;
F3_O1["O1 INT_LESS\nB1"]
F3_O2["O2 CBRANCH\nB1"]
F3_O3["O3 RETURN\nB2"]
F3_O4["O4 INT_LESS\nB3"]
F3_O5["O5 CBRANCH\nB3"]
F3_O6["O6 RETURN\nB4"]
F3_O7["O7 INT_MULT\nB5"]
F3_O8["O8 INT_MULT\nB5"]
F3_O9["O9 INT_ADD\nB5"]
F3_O10["O10 INT_ADD\nB5"]
F3_O11["O11 INT_ADD\nB5"]
F3_O12["O12 LOAD\nB5"]
class F3_O12 loadStoreOperation;
F3_O13["O13 RETURN\nB5"]
F3_V9 -->|input 0| F3_O1
F3_V10 -->|input 1| F3_O1
F3_V11 -->|input 0| F3_O2
F3_O1 -->|writes u_933130:1 / input 1| F3_O2
F3_V12 -->|input 0| F3_O3
F3_V13 -->|input 0| F3_O4
F3_V14 -->|input 1| F3_O4
F3_V15 -->|input 0| F3_O5
F3_O4 -->|writes u_933138:1 / input 1| F3_O5
F3_V12 -->|input 0| F3_O6
F3_V9 -->|input 0| F3_O7
F3_V16 -->|input 1| F3_O7
F3_V13 -->|input 0| F3_O8
F3_V17 -->|input 1| F3_O8
F3_V18 -->|input 0| F3_O9
F3_O7 -->|writes u_933100:8 / input 1| F3_O9
F3_O9 -->|writes u_933110:8 / input 0| F3_O10
F3_O8 -->|writes u_933108:8 / input 1| F3_O10
F3_O10 -->|writes u_933118:8 / input 0| F3_O11
F3_V19 -->|input 1| F3_O11
F3_V20 -->|input 0| F3_O12
F3_O11 -->|writes u_933120:8 / input 1| F3_O12
F3_O12 -->|writes u_933128:4| F3_V8
F3_V12 -->|input 0| F3_O13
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

Entry: ram:0x933100; local graph revision: 5; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct ParticleSoA {
    unsigned int count;
    unsigned int reserved_04;
    float *xs;
    float *ys;
    float *zs;
};
void read_soa_lanes(ParticleSoA *p, unsigned int i) {
    if (i < p->count) {
        (void)p->xs[i]; (void)p->ys[i]; (void)p->zs[i];
    }
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0x933100 | 0 | INT_ADD | u_933208:8 | RCX, 0x0:8 |
| ram:0x933100 | 1 | LOAD | u_933210:4 | 0x1:8, u_933208:8 |
| ram:0x933100 | 2 | INT_LESS | u_933218:1 | register:0x10:4, u_933210:4 |
| ram:0x933100 | 3 | CBRANCH | — | 0x933102:8, u_933218:1 |
| ram:0x933101 | 0 | RETURN | — | 0x0:8 |
| ram:0x933102 | 0 | INT_MULT | u_933200:8 | register:0x10:4, 0x4:8 |
| ram:0x933102 | 1 | INT_ADD | u_933220:8 | RCX, 0x8:8 |
| ram:0x933102 | 2 | LOAD | u_933228:8 | 0x1:8, u_933220:8 |
| ram:0x933102 | 3 | INT_ADD | u_933230:8 | u_933228:8, u_933200:8 |
| ram:0x933102 | 4 | LOAD | u_933238:4 | 0x1:8, u_933230:8 |
| ram:0x933102 | 5 | INT_ADD | u_933250:8 | RCX, 0x10:8 |
| ram:0x933102 | 6 | LOAD | u_933258:8 | 0x1:8, u_933250:8 |
| ram:0x933102 | 7 | INT_ADD | u_933260:8 | u_933258:8, u_933200:8 |
| ram:0x933102 | 8 | LOAD | u_933268:4 | 0x1:8, u_933260:8 |
| ram:0x933102 | 9 | INT_ADD | u_933280:8 | RCX, 0x18:8 |
| ram:0x933102 | 10 | LOAD | u_933288:8 | 0x1:8, u_933280:8 |
| ram:0x933102 | 11 | INT_ADD | u_933290:8 | u_933288:8, u_933200:8 |
| ram:0x933102 | 12 | LOAD | u_933298:4 | 0x1:8, u_933290:8 |
| ram:0x933102 | 13 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F4_ENTRY([function entry])
F4_B1["B1\nram:0x933100 … ram:0x933100\nops=4"]
F4_B2["B2\nram:0x933101 … ram:0x933101\nops=1"]
F4_B3["B3\nram:0x933102 … ram:0x933102\nops=14"]
F4_ENTRY -->|entry e1| F4_B1
F4_B1 -->|e2 taken / in-slot 0| F4_B3
F4_B1 -->|e3 fallthrough / in-slot 0| F4_B2
class F4_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B3 | 0 | taken | register:16:4 <u value:v2[u_933210:4] | no |
| e3 | B1 | 1 | B2 | 0 | fallthrough | register:16:4 >=u value:v2[u_933210:4] | no |
</details>

### Local DFG

```mermaid
flowchart LR
F4_V8["V8 SSA output\nu_933238:4"]
F4_V12["V12 SSA output\nu_933268:4"]
F4_V16["V16 SSA output\nu_933298:4"]
F4_V17["V17 local entry\nRCX"]
class F4_V17 entryPoint;
F4_V18["V18 constant\n0x0:8\n0x0"]
class F4_V18 constantValue;
F4_V19["V19 constant\n0x1:8\n0x1"]
class F4_V19 constantValue;
F4_V20["V20 local entry\nregister:0x10:4"]
class F4_V20 entryPoint;
F4_V21["V21 constant\n0x933102:8\n0x933102"]
class F4_V21 constantValue;
F4_V22["V22 constant\n0x4:8\n0x4"]
class F4_V22 constantValue;
F4_V23["V23 constant\n0x8:8\n0x8"]
class F4_V23 constantValue;
F4_V24["V24 constant\n0x10:8\n0x10"]
class F4_V24 constantValue;
F4_V25["V25 constant\n0x18:8\n0x18"]
class F4_V25 constantValue;
F4_O1["O1 INT_ADD\nB1"]
F4_O2["O2 LOAD\nB1"]
class F4_O2 loadStoreOperation;
F4_O3["O3 INT_LESS\nB1"]
F4_O4["O4 CBRANCH\nB1"]
F4_O5["O5 RETURN\nB2"]
F4_O6["O6 INT_MULT\nB3"]
F4_O7["O7 INT_ADD\nB3"]
F4_O8["O8 LOAD\nB3"]
class F4_O8 loadStoreOperation;
F4_O9["O9 INT_ADD\nB3"]
F4_O10["O10 LOAD\nB3"]
class F4_O10 loadStoreOperation;
F4_O11["O11 INT_ADD\nB3"]
F4_O12["O12 LOAD\nB3"]
class F4_O12 loadStoreOperation;
F4_O13["O13 INT_ADD\nB3"]
F4_O14["O14 LOAD\nB3"]
class F4_O14 loadStoreOperation;
F4_O15["O15 INT_ADD\nB3"]
F4_O16["O16 LOAD\nB3"]
class F4_O16 loadStoreOperation;
F4_O17["O17 INT_ADD\nB3"]
F4_O18["O18 LOAD\nB3"]
class F4_O18 loadStoreOperation;
F4_O19["O19 RETURN\nB3"]
F4_V17 -->|input 0| F4_O1
F4_V18 -->|input 1| F4_O1
F4_V19 -->|input 0| F4_O2
F4_O1 -->|writes u_933208:8 / input 1| F4_O2
F4_V20 -->|input 0| F4_O3
F4_O2 -->|writes u_933210:4 / input 1| F4_O3
F4_V21 -->|input 0| F4_O4
F4_O3 -->|writes u_933218:1 / input 1| F4_O4
F4_V18 -->|input 0| F4_O5
F4_V20 -->|input 0| F4_O6
F4_V22 -->|input 1| F4_O6
F4_V17 -->|input 0| F4_O7
F4_V23 -->|input 1| F4_O7
F4_V19 -->|input 0| F4_O8
F4_O7 -->|writes u_933220:8 / input 1| F4_O8
F4_O8 -->|writes u_933228:8 / input 0| F4_O9
F4_O6 -->|writes u_933200:8 / input 1| F4_O9
F4_V19 -->|input 0| F4_O10
F4_O9 -->|writes u_933230:8 / input 1| F4_O10
F4_O10 -->|writes u_933238:4| F4_V8
F4_V17 -->|input 0| F4_O11
F4_V24 -->|input 1| F4_O11
F4_V19 -->|input 0| F4_O12
F4_O11 -->|writes u_933250:8 / input 1| F4_O12
F4_O12 -->|writes u_933258:8 / input 0| F4_O13
F4_O6 -->|writes u_933200:8 / input 1| F4_O13
F4_V19 -->|input 0| F4_O14
F4_O13 -->|writes u_933260:8 / input 1| F4_O14
F4_O14 -->|writes u_933268:4| F4_V12
F4_V17 -->|input 0| F4_O15
F4_V25 -->|input 1| F4_O15
F4_V19 -->|input 0| F4_O16
F4_O15 -->|writes u_933280:8 / input 1| F4_O16
F4_O16 -->|writes u_933288:8 / input 0| F4_O17
F4_O6 -->|writes u_933200:8 / input 1| F4_O17
F4_V19 -->|input 0| F4_O18
F4_O17 -->|writes u_933290:8 / input 1| F4_O18
F4_O18 -->|writes u_933298:4| F4_V16
F4_V18 -->|input 0| F4_O19
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0x933100 + 0 | INT_ADD | V17, V18 | V1 | true | exact under CFG |
| O2 | B1 | ram:0x933100 + 1 | LOAD | V19, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0x933100 + 2 | INT_LESS | V20, V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0x933100 + 3 | CBRANCH | V21, V3 | — | true | exact under CFG |
| O5 | B2 | ram:0x933101 + 0 | RETURN | V18 | — | (true && register:16:4 >=u value:v2[u_933210:4]) | exact under CFG |
| O6 | B3 | ram:0x933102 + 0 | INT_MULT | V20, V22 | V4 | (true && register:16:4 <u value:v2[u_933210:4]) | exact under CFG |
| O7 | B3 | ram:0x933102 + 1 | INT_ADD | V17, V23 | V5 | (true && register:16:4 <u value:v2[u_933210:4]) | exact under CFG |
| O8 | B3 | ram:0x933102 + 2 | LOAD | V19, V5 | V6 | (true && register:16:4 <u value:v2[u_933210:4]) | exact under CFG |
| O9 | B3 | ram:0x933102 + 3 | INT_ADD | V6, V4 | V7 | (true && register:16:4 <u value:v2[u_933210:4]) | exact under CFG |
| O10 | B3 | ram:0x933102 + 4 | LOAD | V19, V7 | V8 | (true && register:16:4 <u value:v2[u_933210:4]) | exact under CFG |
| O11 | B3 | ram:0x933102 + 5 | INT_ADD | V17, V24 | V9 | (true && register:16:4 <u value:v2[u_933210:4]) | exact under CFG |
| O12 | B3 | ram:0x933102 + 6 | LOAD | V19, V9 | V10 | (true && register:16:4 <u value:v2[u_933210:4]) | exact under CFG |
| O13 | B3 | ram:0x933102 + 7 | INT_ADD | V10, V4 | V11 | (true && register:16:4 <u value:v2[u_933210:4]) | exact under CFG |
| O14 | B3 | ram:0x933102 + 8 | LOAD | V19, V11 | V12 | (true && register:16:4 <u value:v2[u_933210:4]) | exact under CFG |
| O15 | B3 | ram:0x933102 + 9 | INT_ADD | V17, V25 | V13 | (true && register:16:4 <u value:v2[u_933210:4]) | exact under CFG |
| O16 | B3 | ram:0x933102 + 10 | LOAD | V19, V13 | V14 | (true && register:16:4 <u value:v2[u_933210:4]) | exact under CFG |
| O17 | B3 | ram:0x933102 + 11 | INT_ADD | V14, V4 | V15 | (true && register:16:4 <u value:v2[u_933210:4]) | exact under CFG |
| O18 | B3 | ram:0x933102 + 12 | LOAD | V19, V15 | V16 | (true && register:16:4 <u value:v2[u_933210:4]) | exact under CFG |
| O19 | B3 | ram:0x933102 + 13 | RETURN | V18 | — | (true && register:16:4 <u value:v2[u_933210:4]) | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_933208:8 | O1 | — |  | yes |
| V2 | SSA output | u_933210:4 | O2 | — |  | yes |
| V3 | SSA output | u_933218:1 | O3 | — |  | yes |
| V4 | SSA output | u_933200:8 | O6 | — |  | yes |
| V5 | SSA output | u_933220:8 | O7 | — |  | yes |
| V6 | SSA output | u_933228:8 | O8 | — |  | yes |
| V7 | SSA output | u_933230:8 | O9 | — |  | yes |
| V8 | SSA output | u_933238:4 | O10 | — |  | yes |
| V9 | SSA output | u_933250:8 | O11 | — |  | yes |
| V10 | SSA output | u_933258:8 | O12 | — |  | yes |
| V11 | SSA output | u_933260:8 | O13 | — |  | yes |
| V12 | SSA output | u_933268:4 | O14 | — |  | yes |
| V13 | SSA output | u_933280:8 | O15 | — |  | yes |
| V14 | SSA output | u_933288:8 | O16 | — |  | yes |
| V15 | SSA output | u_933290:8 | O17 | — |  | yes |
| V16 | SSA output | u_933298:4 | O18 | — |  | yes |
| V17 | local entry | RCX | — | — |  | yes |
| V18 | constant | 0x0:8 | — | 0x0 |  | yes |
| V19 | constant | 0x1:8 | — | 0x1 |  | yes |
| V20 | local entry | register:0x10:4 | — | — |  | yes |
| V21 | constant | 0x933102:8 | — | 0x933102 |  | yes |
| V22 | constant | 0x4:8 | — | 0x4 |  | yes |
| V23 | constant | 0x8:8 | — | 0x8 |  | yes |
| V24 | constant | 0x10:8 | — | 0x10 |  | yes |
| V25 | constant | 0x18:8 | — | 0x18 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V17 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_933208:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O3 INT_LESS input[0] | V20 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O3 INT_LESS input[1] | V2 | u_933210:4 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O4 CBRANCH input[1] | V3 | u_933218:1 |
| RCX (register offset 0x8, 8 bytes) | O4 CBRANCH input[1] | V3 | u_933218:1 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 INT_MULT input[0] | V20 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RCX (register offset 0x8, 8 bytes) | O7 INT_ADD input[0] | V17 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O8 LOAD input[1] | V5 | u_933220:8 |
| RCX (register offset 0x8, 8 bytes) | O9 INT_ADD input[0] | V6 | u_933228:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O9 INT_ADD input[1] | V4 | u_933200:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O10 LOAD input[1] | V7 | u_933230:8 |
| RCX (register offset 0x8, 8 bytes) | O10 LOAD input[1] | V7 | u_933230:8 |
| RCX (register offset 0x8, 8 bytes) | O11 INT_ADD input[0] | V17 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O12 LOAD input[1] | V9 | u_933250:8 |
| RCX (register offset 0x8, 8 bytes) | O13 INT_ADD input[0] | V10 | u_933258:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O13 INT_ADD input[1] | V4 | u_933200:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O14 LOAD input[1] | V11 | u_933260:8 |
| RCX (register offset 0x8, 8 bytes) | O14 LOAD input[1] | V11 | u_933260:8 |
| RCX (register offset 0x8, 8 bytes) | O15 INT_ADD input[0] | V17 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O16 LOAD input[1] | V13 | u_933280:8 |
| RCX (register offset 0x8, 8 bytes) | O17 INT_ADD input[0] | V14 | u_933288:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O17 INT_ADD input[1] | V4 | u_933200:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O18 LOAD input[1] | V15 | u_933290:8 |
| RCX (register offset 0x8, 8 bytes) | O18 LOAD input[1] | V15 | u_933290:8 |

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
| M1 | O2 | LOAD | V1 | V2 | 4 | none observed | no |
| M2 | O8 | LOAD | V5 | V6 | 8 | M1 | no |
| M3 | O10 | LOAD | V7 | V8 | 4 | M2 | no |
| M4 | O12 | LOAD | V9 | V10 | 8 | M3 | no |
| M5 | O14 | LOAD | V11 | V12 | 4 | M4 | no |
| M6 | O16 | LOAD | V13 | V14 | 8 | M5 | no |
| M7 | O18 | LOAD | V15 | V16 | 4 | M6 | no |


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: particle_batch_reader / V6 SSA output / u_933108:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **7**; nodes: **6**; edges: **5**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V5(["particle_batch_reader / V5 SSA output<br/>u_933100:8<br/>def O9"])
F0_V6(("particle_batch_reader / V6 SSA output<br/>u_933108:8<br/>def O10<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_V17(["particle_batch_reader / V17 local entry<br/>register:0x10:4"])
class F0_V17 entryPoint;
F0_V21(["particle_batch_reader / V21 constant<br/>0x4:8<br/>0x4"])
class F0_V21 constantValue;
F0_O9["particle_batch_reader / O9 INT_ZEXT<br/>ram:0x932f04<br/>writes u_933100:8<br/>inputs register:0x10:4"]
F0_O10["particle_batch_reader / O10 INT_LEFT<br/>ram:0x932f04<br/>writes u_933108:8<br/>inputs u_933100:8, 0x4:8"]
F0_O10 -->|value / def-use / must| F0_V5
F0_O9 -->|value / def-use / must| F0_V17
F0_O10 -->|value / def-use / must| F0_V21
F0_V5 -->|value / def-use / must| F0_O9
F0_V6 -->|value / def-use / must| F0_O10
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V6_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V6_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **14**; nodes: **14**; edges: **14**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V6(("particle_batch_reader / V6 SSA output<br/>u_933108:8<br/>def O10<br/>[TRAVERSAL ORIGIN]"))
class F0_V6 traversalOrigin;
F0_V8(["particle_batch_reader / V8 SSA output<br/>u_933118:8<br/>def O12"])
F0_V9(["particle_batch_reader / V9 SSA output<br/>u_933120:8<br/>def O13"])
F0_V10(["particle_batch_reader / V10 SSA output<br/>u_933128:4<br/>def O14"])
F0_V11(["particle_batch_reader / V11 SSA output<br/>u_933130:8<br/>def O15"])
F0_V12(["particle_batch_reader / V12 SSA output<br/>u_933138:4<br/>def O16"])
F0_V13(["particle_batch_reader / V13 SSA output<br/>u_933140:4<br/>def O17"])
F0_O12["particle_batch_reader / O12 INT_ADD<br/>ram:0x932f04<br/>writes u_933118:8<br/>inputs u_933110:8, u_933108:8"]
F0_O13["particle_batch_reader / O13 INT_ADD<br/>ram:0x932f04<br/>writes u_933120:8<br/>inputs u_933118:8, 0x8:8"]
F0_O14["particle_batch_reader / O14 LOAD<br/>ram:0x932f04<br/>writes u_933128:4<br/>inputs 0x1:8, u_933120:8"]
class F0_O14 loadStoreOperation;
F0_O15["particle_batch_reader / O15 INT_ADD<br/>ram:0x932f04<br/>writes u_933130:8<br/>inputs u_933118:8, 0xc:8"]
F0_O16["particle_batch_reader / O16 LOAD<br/>ram:0x932f04<br/>writes u_933138:4<br/>inputs 0x1:8, u_933130:8"]
class F0_O16 loadStoreOperation;
F0_O17["particle_batch_reader / O17 INT_OR<br/>ram:0x932f04<br/>writes u_933140:4<br/>inputs u_933138:4, 0x1:4"]
F0_O18["particle_batch_reader / O18 STORE<br/>ram:0x932f04<br/>inputs 0x1:8, u_933130:8, u_933140:4"]
class F0_O18 loadStoreOperation;
F0_V6 -->|value / def-use / must| F0_O12
F0_V8 -->|value / def-use / must| F0_O13
F0_V8 -->|value / def-use / must| F0_O15
F0_V9 -->|address / must| F0_O14
F0_V11 -->|address / must| F0_O16
F0_V11 -->|address / must| F0_O18
F0_V12 -->|value / def-use / must| F0_O17
F0_V13 -->|value / def-use / must| F0_O18
F0_O12 -->|value / def-use / must| F0_V8
F0_O13 -->|value / def-use / must| F0_V9
F0_O14 -->|value / def-use / must| F0_V10
F0_O15 -->|value / def-use / must| F0_V11
F0_O16 -->|value / def-use / must| F0_V12
F0_O17 -->|value / def-use / must| F0_V13
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V6_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V6_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: wrapped_shift_reader / V1 SSA output / u_933040:4

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(("wrapped_shift_reader / V1 SSA output<br/>u_933040:4<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_V7(["wrapped_shift_reader / V7 local entry<br/>register:0x10:4"])
class F1_V7 entryPoint;
F1_V8(["wrapped_shift_reader / V8 constant<br/>0x4:4<br/>0x4"])
class F1_V8 constantValue;
F1_O1["wrapped_shift_reader / O1 INT_LEFT<br/>ram:0x932f40<br/>writes u_933040:4<br/>inputs register:0x10:4, 0x4:4"]
F1_O1 -->|value / def-use / must| F1_V7
F1_O1 -->|value / def-use / must| F1_V8
F1_V1 -->|value / def-use / must| F1_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F1_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F1_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **9**; nodes: **9**; edges: **8**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F1_V1(("wrapped_shift_reader / V1 SSA output<br/>u_933040:4<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F1_V1 traversalOrigin;
F1_V2(["wrapped_shift_reader / V2 SSA output<br/>u_933048:8<br/>def O2"])
F1_V4(["wrapped_shift_reader / V4 SSA output<br/>u_933058:8<br/>def O4"])
F1_V5(["wrapped_shift_reader / V5 SSA output<br/>u_933060:8<br/>def O5"])
F1_V6(["wrapped_shift_reader / V6 SSA output<br/>u_933068:4<br/>def O6"])
F1_O2["wrapped_shift_reader / O2 INT_ZEXT<br/>ram:0x932f40<br/>writes u_933048:8<br/>inputs u_933040:4"]
F1_O4["wrapped_shift_reader / O4 INT_ADD<br/>ram:0x932f40<br/>writes u_933058:8<br/>inputs u_933050:8, u_933048:8"]
F1_O5["wrapped_shift_reader / O5 INT_ADD<br/>ram:0x932f40<br/>writes u_933060:8<br/>inputs u_933058:8, 0x8:8"]
F1_O6["wrapped_shift_reader / O6 LOAD<br/>ram:0x932f40<br/>writes u_933068:4<br/>inputs 0x1:8, u_933060:8"]
class F1_O6 loadStoreOperation;
F1_V1 -->|value / def-use / must| F1_O2
F1_V2 -->|value / def-use / must| F1_O4
F1_V4 -->|value / def-use / must| F1_O5
F1_V5 -->|address / must| F1_O6
F1_O2 -->|value / def-use / must| F1_V2
F1_O4 -->|value / def-use / must| F1_V4
F1_O5 -->|value / def-use / must| F1_V5
F1_O6 -->|value / def-use / must| F1_V6
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 3: strength_reduced_stride_reader / V7 SSA output / u_933198:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **12**; nodes: **11**; edges: **11**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V4(["strength_reduced_stride_reader / V4 SSA output<br/>u_933180:8<br/>def O6"])
F2_V5(["strength_reduced_stride_reader / V5 SSA output<br/>u_933188:8<br/>def O7"])
F2_V6(["strength_reduced_stride_reader / V6 SSA output<br/>u_933190:8<br/>def O8"])
F2_V7(("strength_reduced_stride_reader / V7 SSA output<br/>u_933198:8<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F2_V7 traversalOrigin;
F2_V15(["strength_reduced_stride_reader / V15 local entry<br/>register:0x10:4"])
class F2_V15 entryPoint;
F2_V17(["strength_reduced_stride_reader / V17 constant<br/>0x2:8<br/>0x2"])
class F2_V17 constantValue;
F2_V18(["strength_reduced_stride_reader / V18 constant<br/>0x4:8<br/>0x4"])
class F2_V18 constantValue;
F2_O6["strength_reduced_stride_reader / O6 INT_ZEXT<br/>ram:0x932f82<br/>writes u_933180:8<br/>inputs register:0x10:4"]
F2_O7["strength_reduced_stride_reader / O7 INT_LEFT<br/>ram:0x932f82<br/>writes u_933188:8<br/>inputs u_933180:8, 0x2:8"]
F2_O8["strength_reduced_stride_reader / O8 INT_ADD<br/>ram:0x932f82<br/>writes u_933190:8<br/>inputs u_933188:8, u_933180:8"]
F2_O9["strength_reduced_stride_reader / O9 INT_MULT<br/>ram:0x932f82<br/>writes u_933198:8<br/>inputs u_933190:8, 0x4:8"]
F2_O7 -->|value / def-use / must| F2_V4
F2_O8 -->|value / def-use / must| F2_V4
F2_O8 -->|value / def-use / must| F2_V5
F2_O9 -->|value / def-use / must| F2_V6
F2_O6 -->|value / def-use / must| F2_V15
F2_O7 -->|value / def-use / must| F2_V17
F2_O9 -->|value / def-use / must| F2_V18
F2_V4 -->|value / def-use / must| F2_O6
F2_V5 -->|value / def-use / must| F2_O7
F2_V6 -->|value / def-use / must| F2_O8
F2_V7 -->|value / def-use / must| F2_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F2_V7_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F2_V7_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **7**; nodes: **7**; edges: **6**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V7(("strength_reduced_stride_reader / V7 SSA output<br/>u_933198:8<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F2_V7 traversalOrigin;
F2_V9(["strength_reduced_stride_reader / V9 SSA output<br/>u_9331a8:8<br/>def O11"])
F2_V10(["strength_reduced_stride_reader / V10 SSA output<br/>u_9331b0:8<br/>def O12"])
F2_V11(["strength_reduced_stride_reader / V11 SSA output<br/>u_9331b8:4<br/>def O13"])
F2_O11["strength_reduced_stride_reader / O11 INT_ADD<br/>ram:0x932f82<br/>writes u_9331a8:8<br/>inputs u_9331a0:8, u_933198:8"]
F2_O12["strength_reduced_stride_reader / O12 INT_ADD<br/>ram:0x932f82<br/>writes u_9331b0:8<br/>inputs u_9331a8:8, 0x8:8"]
F2_O13["strength_reduced_stride_reader / O13 LOAD<br/>ram:0x932f82<br/>writes u_9331b8:4<br/>inputs 0x1:8, u_9331b0:8"]
class F2_O13 loadStoreOperation;
F2_V7 -->|value / def-use / must| F2_O11
F2_V9 -->|value / def-use / must| F2_O12
F2_V10 -->|address / must| F2_O13
F2_O11 -->|value / def-use / must| F2_V9
F2_O12 -->|value / def-use / must| F2_V10
F2_O13 -->|value / def-use / must| F2_V11
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 4: two_dimensional_grid_reader / V7 SSA output / u_933120:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **19**; nodes: **16**; edges: **15**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V3(["two_dimensional_grid_reader / V3 SSA output<br/>u_933100:8<br/>def O7"])
F3_V4(["two_dimensional_grid_reader / V4 SSA output<br/>u_933108:8<br/>def O8"])
F3_V5(["two_dimensional_grid_reader / V5 SSA output<br/>u_933110:8<br/>def O9"])
F3_V6(["two_dimensional_grid_reader / V6 SSA output<br/>u_933118:8<br/>def O10"])
F3_V7(("two_dimensional_grid_reader / V7 SSA output<br/>u_933120:8<br/>def O11<br/>[TRAVERSAL ORIGIN]"))
class F3_V7 traversalOrigin;
F3_V9(["two_dimensional_grid_reader / V9 local entry<br/>register:0x10:4"])
class F3_V9 entryPoint;
F3_V13(["two_dimensional_grid_reader / V13 local entry<br/>register:0x40:4"])
class F3_V13 entryPoint;
F3_V16(["two_dimensional_grid_reader / V16 constant<br/>0x80:8<br/>0x80"])
class F3_V16 constantValue;
F3_V17(["two_dimensional_grid_reader / V17 constant<br/>0x10:8<br/>0x10"])
class F3_V17 constantValue;
F3_V18(["two_dimensional_grid_reader / V18 local entry<br/>RCX"])
class F3_V18 entryPoint;
F3_V19(["two_dimensional_grid_reader / V19 constant<br/>0x4:8<br/>0x4"])
class F3_V19 constantValue;
F3_O7["two_dimensional_grid_reader / O7 INT_MULT<br/>ram:0x933007<br/>writes u_933100:8<br/>inputs register:0x10:4, 0x80:8"]
F3_O8["two_dimensional_grid_reader / O8 INT_MULT<br/>ram:0x933007<br/>writes u_933108:8<br/>inputs register:0x40:4, 0x10:8"]
F3_O9["two_dimensional_grid_reader / O9 INT_ADD<br/>ram:0x933007<br/>writes u_933110:8<br/>inputs RCX, u_933100:8"]
F3_O10["two_dimensional_grid_reader / O10 INT_ADD<br/>ram:0x933007<br/>writes u_933118:8<br/>inputs u_933110:8, u_933108:8"]
F3_O11["two_dimensional_grid_reader / O11 INT_ADD<br/>ram:0x933007<br/>writes u_933120:8<br/>inputs u_933118:8, 0x4:8"]
F3_O9 -->|value / def-use / must| F3_V3
F3_O10 -->|value / def-use / must| F3_V4
F3_O10 -->|value / def-use / must| F3_V5
F3_O11 -->|value / def-use / must| F3_V6
F3_O7 -->|value / def-use / must| F3_V9
F3_O8 -->|value / def-use / must| F3_V13
F3_O7 -->|value / def-use / must| F3_V16
F3_O8 -->|value / def-use / must| F3_V17
F3_O9 -->|value / def-use / must| F3_V18
F3_O11 -->|value / def-use / must| F3_V19
F3_V3 -->|value / def-use / must| F3_O7
F3_V4 -->|value / def-use / must| F3_O8
F3_V5 -->|value / def-use / must| F3_O9
F3_V6 -->|value / def-use / must| F3_O10
F3_V7 -->|value / def-use / must| F3_O11
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F3_V7_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F3_V7_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **3**; nodes: **3**; edges: **2**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F3_V7(("two_dimensional_grid_reader / V7 SSA output<br/>u_933120:8<br/>def O11<br/>[TRAVERSAL ORIGIN]"))
class F3_V7 traversalOrigin;
F3_V8(["two_dimensional_grid_reader / V8 SSA output<br/>u_933128:4<br/>def O12"])
F3_O12["two_dimensional_grid_reader / O12 LOAD<br/>ram:0x933007<br/>writes u_933128:4<br/>inputs 0x1:8, u_933120:8"]
class F3_O12 loadStoreOperation;
F3_V7 -->|address / must| F3_O12
F3_O12 -->|value / def-use / must| F3_V8
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

### Traversal 5: struct_of_arrays_reader / V4 SSA output / u_933200:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **5**; nodes: **4**; edges: **3**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F4_V4(("struct_of_arrays_reader / V4 SSA output<br/>u_933200:8<br/>def O6<br/>[TRAVERSAL ORIGIN]"))
class F4_V4 traversalOrigin;
F4_V20(["struct_of_arrays_reader / V20 local entry<br/>register:0x10:4"])
class F4_V20 entryPoint;
F4_V22(["struct_of_arrays_reader / V22 constant<br/>0x4:8<br/>0x4"])
class F4_V22 constantValue;
F4_O6["struct_of_arrays_reader / O6 INT_MULT<br/>ram:0x933102<br/>writes u_933200:8<br/>inputs register:0x10:4, 0x4:8"]
F4_O6 -->|value / def-use / must| F4_V20
F4_O6 -->|value / def-use / must| F4_V22
F4_V4 -->|value / def-use / must| F4_O6
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F4_V4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F4_V4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **13**; nodes: **13**; edges: **12**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F4_V4(("struct_of_arrays_reader / V4 SSA output<br/>u_933200:8<br/>def O6<br/>[TRAVERSAL ORIGIN]"))
class F4_V4 traversalOrigin;
F4_V7(["struct_of_arrays_reader / V7 SSA output<br/>u_933230:8<br/>def O9"])
F4_V8(["struct_of_arrays_reader / V8 SSA output<br/>u_933238:4<br/>def O10"])
F4_V11(["struct_of_arrays_reader / V11 SSA output<br/>u_933260:8<br/>def O13"])
F4_V12(["struct_of_arrays_reader / V12 SSA output<br/>u_933268:4<br/>def O14"])
F4_V15(["struct_of_arrays_reader / V15 SSA output<br/>u_933290:8<br/>def O17"])
F4_V16(["struct_of_arrays_reader / V16 SSA output<br/>u_933298:4<br/>def O18"])
F4_O9["struct_of_arrays_reader / O9 INT_ADD<br/>ram:0x933102<br/>writes u_933230:8<br/>inputs u_933228:8, u_933200:8"]
F4_O10["struct_of_arrays_reader / O10 LOAD<br/>ram:0x933102<br/>writes u_933238:4<br/>inputs 0x1:8, u_933230:8"]
class F4_O10 loadStoreOperation;
F4_O13["struct_of_arrays_reader / O13 INT_ADD<br/>ram:0x933102<br/>writes u_933260:8<br/>inputs u_933258:8, u_933200:8"]
F4_O14["struct_of_arrays_reader / O14 LOAD<br/>ram:0x933102<br/>writes u_933268:4<br/>inputs 0x1:8, u_933260:8"]
class F4_O14 loadStoreOperation;
F4_O17["struct_of_arrays_reader / O17 INT_ADD<br/>ram:0x933102<br/>writes u_933290:8<br/>inputs u_933288:8, u_933200:8"]
F4_O18["struct_of_arrays_reader / O18 LOAD<br/>ram:0x933102<br/>writes u_933298:4<br/>inputs 0x1:8, u_933290:8"]
class F4_O18 loadStoreOperation;
F4_V4 -->|value / def-use / must| F4_O9
F4_V4 -->|value / def-use / must| F4_O13
F4_V4 -->|value / def-use / must| F4_O17
F4_V7 -->|address / must| F4_O10
F4_V11 -->|address / must| F4_O14
F4_V15 -->|address / must| F4_O18
F4_O9 -->|value / def-use / must| F4_V7
F4_O10 -->|value / def-use / must| F4_V8
F4_O13 -->|value / def-use / must| F4_V11
F4_O14 -->|value / def-use / must| F4_V12
F4_O17 -->|value / def-use / must| F4_V15
F4_O18 -->|value / def-use / must| F4_V16
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

