# Global DFG Integration Report: PoolPointerVptrLifetimeEpochs

A runtime pool index selects one 0x20-byte slot. The machine code installs a Vehicle vptr and dispatches, then crosses an unresolved possible lifetime boundary before installing a Ped vptr at the same indexed storage. The semantic model keeps affine slot membership, exact dispatch provenance, and distinct occupant views without turning address reuse into SameObject or SameType evidence.

## Call graph

Each function appears once. Solid edges identify direct targets or externally listed candidates; dotted edges retain residual unknown alternatives. Targets outside this report are shown as address nodes.

```mermaid
flowchart TD
CALL_F0(["pool_slot_lifetime_dispatcher<br/>ram:0xd67000"])
CALL_F1(["vehicle_pool_slot_reader<br/>ram:0xd67100"])
CALL_F2(["ped_pool_slot_reader<br/>ram:0xd67200"])
CALL_F0 -->|O7 at ram:0xd67006 / listed candidate| CALL_F1
CALL_UNKNOWN_F0_C0{{"Residual target/effect unknown"}}
CALL_F0 -.->|O7 at ram:0xd67006 / residual unknown| CALL_UNKNOWN_F0_C0
CALL_OUTSIDE_F0_C1["Direct target outside this report<br/>0xf16700"]
CALL_F0 -->|O10 at ram:0xd67009 / direct| CALL_OUTSIDE_F0_C1
CALL_F0 -->|O16 at ram:0xd6700f / listed candidate| CALL_F2
CALL_UNKNOWN_F0_C2{{"Residual target/effect unknown"}}
CALL_F0 -.->|O16 at ram:0xd6700f / residual unknown| CALL_UNKNOWN_F0_C2
classDef reportFunction fill:#e8f3ff,stroke:#247ba0,stroke-width:2px,color:#17212b;
classDef externalTarget fill:#f4f4f4,stroke:#777,stroke-dasharray:3 3,color:#333;
classDef unresolvedTarget fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class CALL_F0 reportFunction;
class CALL_F1 reportFunction;
class CALL_F2 reportFunction;
class CALL_UNKNOWN_F0_C0 unresolvedTarget;
class CALL_OUTSIDE_F0_C1 externalTarget;
class CALL_UNKNOWN_F0_C2 unresolvedTarget;
```

## Analysis-owned target view

Interprocedural queries use immutable view `psm-model-sha256-v20-cd0328eb684dcc7eac08f3f8e1eaa5b7f0afac738abddea1d6d7913a722ea483` (epoch 1) pinned to Global DFG target revision 3. This view supplies the call graph and traversal queries without publishing derived rows into the shared target registry.

## Analysis boundary

Input is hand-authored canonical Low P-code plus decoded instruction flow. The commented C sketches are explanatory fixture context only; they do not participate in graph construction. No decompiler High P-code, source type, or recovered prototype participates in the graph. Function-local graphs are rendered separately; call relations remain query-time links.

## Machine and ABI assumptions

Register aliases below are fixture labels for exact byte ranges; calling-convention assumptions come from the fixture's explicit machine profile and assertions, not from source sketches. Branch targets come from explicit fixture FlowInfo. Partial-register semantics are applied only when the input supplies an exact write-slice rule; labels do not imply source types or write behavior.

| Function | Effect profile | Convention established | Partial-register rules |
|---|---|---|---|
| pool_slot_lifetime_dispatcher | none | no | none |
| vehicle_pool_slot_reader | none | no | none |
| ped_pool_slot_reader | none | no | none |

### Resolved function calling conventions

The service applies an explicit profile when one is configured. Register rows show the profile's physical argument alternatives; stack offsets are relative to callee entry RSP and therefore include the return-address slot. A service default is copied into each built graph, while an input-level profile overrides it.

| Function | Profile source | Profile | Argument register alternatives | Return registers | Shadow space | First stack argument | Preserved registers |
|---|---|---|---|---|---:|---|---|
| pool_slot_lifetime_dispatcher | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| vehicle_pool_slot_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |
| ped_pool_slot_reader | function override | `microsoft-x64.windows.v1` | #0 integer/pointer: RCX (register offset 0x8, 8 bytes)<br/>#0 scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>#1 integer/pointer: RDX (register offset 0x10, 8 bytes)<br/>#1 scalar float: XMM1_Qa (register offset 0x108, 8 bytes)<br/>#2 integer/pointer: R8 (register offset 0x40, 8 bytes)<br/>#2 scalar float: XMM2_Qa (register offset 0x110, 8 bytes)<br/>#3 integer/pointer: R9 (register offset 0x48, 8 bytes)<br/>#3 scalar float: XMM3_Qa (register offset 0x118, 8 bytes) | integer/pointer: RAX (register offset 0x0, 8 bytes)<br/>scalar float: XMM0_Qa (register offset 0x100, 8 bytes)<br/>vector: XMM0_vector (register offset 0x100, 16 bytes) | 32 bytes | entry RSP + `0x28`, alignment 8 bytes | RBX (register offset 0x18, 8 bytes), RSP (register offset 0x20, 8 bytes), RBP (register offset 0x28, 8 bytes), RSI (register offset 0x30, 8 bytes), RDI (register offset 0x38, 8 bytes), R12 (register offset 0x60, 8 bytes), R13 (register offset 0x68, 8 bytes), R14 (register offset 0x70, 8 bytes), R15 (register offset 0x78, 8 bytes), XMM6 (register offset 0x130, 16 bytes), XMM7 (register offset 0x138, 16 bytes), XMM8 (register offset 0x140, 16 bytes), XMM9 (register offset 0x148, 16 bytes), XMM10 (register offset 0x150, 16 bytes), XMM11 (register offset 0x158, 16 bytes), XMM12 (register offset 0x160, 16 bytes), XMM13 (register offset 0x168, 16 bytes), XMM14 (register offset 0x170, 16 bytes), XMM15 (register offset 0x178, 16 bytes) |

## Function inventory

| Function | Entry | Blocks | Operations | Values | Calls | Memory | CFG complete |
|---|---|---:|---:|---:|---:|---:|---|
| pool_slot_lifetime_dispatcher | ram:0xd67000 | 4 | 21 | 26 | 3 | 8 | yes |
| vehicle_pool_slot_reader | ram:0xd67100 | 1 | 4 | 7 | 0 | 1 | yes |
| ped_pool_slot_reader | ram:0xd67200 | 1 | 4 | 7 | 0 | 1 | yes |

## Query observations

- The raw graph connects the ABI index and pool base through PTRADD, then shows each vptr STORE-to-LOAD route, vtable relocation, CALLIND, and field access in chronological order.
- The unresolved external call is the only lifetime boundary between the two phase-specific table stores.

### Interprocedural call input resolution

These rows show demand-driven `resolve_call_input` results for ABI-selected register arguments and stack slots consumed by real callee `LOAD` operations. Stack/global bytes remain memory reads in the local graph rather than fabricated entry registers; the query shows the caller-side source and the exact callee `LOAD` when that route is available. Potential locations are not eagerly materialized as persistent entry nodes.

| Call site | Callee function | Requested callee location | Callee LOAD | Resolved value / guard | Caller STORE evidence | Result |
|---|---|---|---|---|---|---|
| pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053382:0 | vehicle_pool_slot_reader | `RCX` | No direct callee LOAD supplied | pool_slot_lifetime_dispatcher SSA output V5 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |
| pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053391:0 | ped_pool_slot_reader | `RCX` | No direct callee LOAD supplied | pool_slot_lifetime_dispatcher SSA output V11 (`RCX`): local SSA value | No exact caller STORE in query provenance | complete |

## Function pool_slot_lifetime_dispatcher

Entry: ram:0xd67000; local graph revision: 1; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
struct VehicleSlot { void **vptr; unsigned char reserved[0x10]; unsigned int vehicle_value; };
struct PedSlot { void **vptr; unsigned char reserved[0x14]; unsigned int ped_value; };
unsigned int inspect_pool(void *pool, unsigned int index) {
    unsigned char *slot = (unsigned char *)pool + index * 0x20;
    *(void ***)slot = Vehicle_vtable;
    ((VehicleSlot *)slot)->vptr[1](slot);
    unsigned vehicle_value = ((VehicleSlot *)slot)->vehicle_value;
    opaque_release(slot); // May end this occupant's lifetime.
    *(void ***)slot = Ped_vtable; // Same indexed storage, later lifetime.
    ((PedSlot *)slot)->vptr[1](slot);
    unsigned ped_value = ((PedSlot *)slot)->ped_value;
    return vehicle_value + ped_value;
}
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd67000 | 0 | PTRADD | u_d67100:8 | RCX, register:0x10:4, 0x20:8 |
| ram:0xd67001 | 0 | STORE | — | 0x1:8, u_d67100:8, 0x8e0000:8 |
| ram:0xd67002 | 0 | LOAD | u_d67108:8 | 0x1:8, u_d67100:8 |
| ram:0xd67003 | 0 | INT_ADD | u_d67110:8 | u_d67108:8, 0x8:8 |
| ram:0xd67004 | 0 | LOAD | u_d67118:8 | 0x1:8, u_d67110:8 |
| ram:0xd67005 | 0 | COPY | RCX | u_d67100:8 |
| ram:0xd67006 | 0 | CALLIND | — | u_d67118:8 |
| ram:0xd67007 | 0 | INT_ADD | u_d67120:8 | u_d67100:8, 0x18:8 |
| ram:0xd67008 | 0 | LOAD | u_d67128:4 | 0x1:8, u_d67120:8 |
| ram:0xd67009 | 0 | CALL | — | 0xf16700:8, u_d67100:8 |
| ram:0xd6700a | 0 | STORE | — | 0x1:8, u_d67100:8, 0x8e0100:8 |
| ram:0xd6700b | 0 | LOAD | u_d67130:8 | 0x1:8, u_d67100:8 |
| ram:0xd6700c | 0 | INT_ADD | u_d67138:8 | u_d67130:8, 0x8:8 |
| ram:0xd6700d | 0 | LOAD | u_d67140:8 | 0x1:8, u_d67138:8 |
| ram:0xd6700e | 0 | COPY | RCX | u_d67100:8 |
| ram:0xd6700f | 0 | CALLIND | — | u_d67140:8 |
| ram:0xd67010 | 0 | INT_ADD | u_d67148:8 | u_d67100:8, 0x1c:8 |
| ram:0xd67011 | 0 | LOAD | u_d67150:4 | 0x1:8, u_d67148:8 |
| ram:0xd67012 | 0 | INT_ADD | u_d67158:4 | u_d67128:4, u_d67150:4 |
| ram:0xd67013 | 0 | COPY | register:0x0:4 | u_d67158:4 |
| ram:0xd67014 | 0 | RETURN | — | 0x0:8 |

### Installed machine-image inputs

These exact bytes and relocation formulas were installed in the shared Global DFG image snapshot. They are machine evidence consumed by bounded LOAD evaluation; the source sketch does not supply their values.

| Start | Size | Bytes | Permissions | Byte order |
|---|---:|---|---|---|
| `ram:0x8e0000` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |
| `ram:0x8e0100` | 16 | `00000000000000000000000000000000` | read-only, non-executable | little-endian |

| Relocation place | Width | Formula | Target | Addend |
|---|---:|---|---|---:|
| `ram:0x8e0008` | 8 bytes | absolute | `ram:0xd67100` | 0 |
| `ram:0x8e0108` | 8 bytes | absolute | `ram:0xd67200` | 0 |


### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F0_ENTRY([function entry])
F0_B1["B1\nram:0xd67000 … ram:0xd67006\nops=7"]
F0_B2["B2\nram:0xd67007 … ram:0xd67009\nops=3"]
F0_B3["B3\nram:0xd6700a … ram:0xd6700f\nops=6"]
F0_B4["B4\nram:0xd67010 … ram:0xd67014\nops=5"]
F0_ENTRY -->|entry e1| F0_B1
F0_B1 -->|e2 unconditional / in-slot 0| F0_B2
F0_B2 -->|e3 unconditional / in-slot 0| F0_B3
F0_B3 -->|e4 unconditional / in-slot 0| F0_B4
class F0_ENTRY entryPoint;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
```

<details>
<summary>CFG edge table</summary>

| Edge | Source | Out slot | Destination | In slot | Predicate | Guard | Back edge |
|---:|---:|---:|---:|---:|---|---|---|
| e1 | entry | 0 | B1 | 0 | unconditional | true | no |
| e2 | B1 | 0 | B2 | 0 | unconditional | true | no |
| e3 | B2 | 0 | B3 | 0 | unconditional | true | no |
| e4 | B3 | 0 | B4 | 0 | unconditional | true | no |
</details>

### Local DFG

```mermaid
flowchart LR
F0_V5["V5 SSA output\nRCX"]
F0_V11["V11 SSA output\nRCX"]
F0_V15["V15 SSA output\nregister:0x0:4"]
F0_V16["V16 local entry\nRCX"]
class F0_V16 entryPoint;
F0_V17["V17 local entry\nregister:0x10:4"]
class F0_V17 entryPoint;
F0_V18["V18 constant\n0x20:8\n0x20"]
class F0_V18 constantValue;
F0_V19["V19 constant\n0x1:8\n0x1"]
class F0_V19 constantValue;
F0_V20["V20 constant\n0x8e0000:8\n0x8e0000"]
class F0_V20 constantValue;
F0_V21["V21 constant\n0x8:8\n0x8"]
class F0_V21 constantValue;
F0_V22["V22 constant\n0x18:8\n0x18"]
class F0_V22 constantValue;
F0_V23["V23 constant\n0xf16700:8\n0xf16700"]
class F0_V23 constantValue;
F0_V24["V24 constant\n0x8e0100:8\n0x8e0100"]
class F0_V24 constantValue;
F0_V25["V25 constant\n0x1c:8\n0x1c"]
class F0_V25 constantValue;
F0_V26["V26 constant\n0x0:8\n0x0"]
class F0_V26 constantValue;
F0_O1["O1 PTRADD\nB1"]
F0_O2["O2 STORE\nB1"]
class F0_O2 loadStoreOperation;
F0_O3["O3 LOAD\nB1"]
class F0_O3 loadStoreOperation;
F0_O4["O4 INT_ADD\nB1"]
F0_O5["O5 LOAD\nB1"]
class F0_O5 loadStoreOperation;
F0_O6["O6 COPY\nB1"]
F0_O7["O7 CALLIND\nB1"]
F0_O8["O8 INT_ADD\nB2"]
F0_O9["O9 LOAD\nB2"]
class F0_O9 loadStoreOperation;
F0_O10["O10 CALL\nB2"]
F0_O11["O11 STORE\nB3"]
class F0_O11 loadStoreOperation;
F0_O12["O12 LOAD\nB3"]
class F0_O12 loadStoreOperation;
F0_O13["O13 INT_ADD\nB3"]
F0_O14["O14 LOAD\nB3"]
class F0_O14 loadStoreOperation;
F0_O15["O15 COPY\nB3"]
F0_O16["O16 CALLIND\nB3"]
F0_O17["O17 INT_ADD\nB4"]
F0_O18["O18 LOAD\nB4"]
class F0_O18 loadStoreOperation;
F0_O19["O19 INT_ADD\nB4"]
F0_O20["O20 COPY\nB4"]
F0_O21["O21 RETURN\nB4"]
F0_V16 -->|input 0| F0_O1
F0_V17 -->|input 1| F0_O1
F0_V18 -->|input 2| F0_O1
F0_V19 -->|input 0| F0_O2
F0_O1 -->|writes u_d67100:8 / input 1| F0_O2
F0_V20 -->|input 2| F0_O2
F0_V19 -->|input 0| F0_O3
F0_O1 -->|writes u_d67100:8 / input 1| F0_O3
F0_O3 -->|writes u_d67108:8 / input 0| F0_O4
F0_V21 -->|input 1| F0_O4
F0_V19 -->|input 0| F0_O5
F0_O4 -->|writes u_d67110:8 / input 1| F0_O5
F0_O1 -->|writes u_d67100:8 / input 0| F0_O6
F0_O6 -->|writes RCX| F0_V5
F0_O5 -->|writes u_d67118:8 / input 0| F0_O7
F0_O1 -->|writes u_d67100:8 / input 0| F0_O8
F0_V22 -->|input 1| F0_O8
F0_V19 -->|input 0| F0_O9
F0_O8 -->|writes u_d67120:8 / input 1| F0_O9
F0_V23 -->|input 0| F0_O10
F0_O1 -->|writes u_d67100:8 / input 1| F0_O10
F0_V19 -->|input 0| F0_O11
F0_O1 -->|writes u_d67100:8 / input 1| F0_O11
F0_V24 -->|input 2| F0_O11
F0_V19 -->|input 0| F0_O12
F0_O1 -->|writes u_d67100:8 / input 1| F0_O12
F0_O12 -->|writes u_d67130:8 / input 0| F0_O13
F0_V21 -->|input 1| F0_O13
F0_V19 -->|input 0| F0_O14
F0_O13 -->|writes u_d67138:8 / input 1| F0_O14
F0_O1 -->|writes u_d67100:8 / input 0| F0_O15
F0_O15 -->|writes RCX| F0_V11
F0_O14 -->|writes u_d67140:8 / input 0| F0_O16
F0_O1 -->|writes u_d67100:8 / input 0| F0_O17
F0_V25 -->|input 1| F0_O17
F0_V19 -->|input 0| F0_O18
F0_O17 -->|writes u_d67148:8 / input 1| F0_O18
F0_O9 -->|writes u_d67128:4 / input 0| F0_O19
F0_O18 -->|writes u_d67150:4 / input 1| F0_O19
F0_O19 -->|writes u_d67158:4 / input 0| F0_O20
F0_O20 -->|writes register:0x0:4| F0_V15
F0_V26 -->|input 0| F0_O21
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd67000 + 0 | PTRADD | V16, V17, V18 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd67001 + 0 | STORE | V19, V1, V20 | — | true | exact under CFG |
| O3 | B1 | ram:0xd67002 + 0 | LOAD | V19, V1 | V2 | true | exact under CFG |
| O4 | B1 | ram:0xd67003 + 0 | INT_ADD | V2, V21 | V3 | true | exact under CFG |
| O5 | B1 | ram:0xd67004 + 0 | LOAD | V19, V3 | V4 | true | exact under CFG |
| O6 | B1 | ram:0xd67005 + 0 | COPY | V1 | V5 | true | exact under CFG |
| O7 | B1 | ram:0xd67006 + 0 | CALLIND | V4 | — | true | exact under CFG |
| O8 | B2 | ram:0xd67007 + 0 | INT_ADD | V1, V22 | V6 | true | exact under CFG |
| O9 | B2 | ram:0xd67008 + 0 | LOAD | V19, V6 | V7 | true | exact under CFG |
| O10 | B2 | ram:0xd67009 + 0 | CALL | V23, V1 | — | true | exact under CFG |
| O11 | B3 | ram:0xd6700a + 0 | STORE | V19, V1, V24 | — | true | exact under CFG |
| O12 | B3 | ram:0xd6700b + 0 | LOAD | V19, V1 | V8 | true | exact under CFG |
| O13 | B3 | ram:0xd6700c + 0 | INT_ADD | V8, V21 | V9 | true | exact under CFG |
| O14 | B3 | ram:0xd6700d + 0 | LOAD | V19, V9 | V10 | true | exact under CFG |
| O15 | B3 | ram:0xd6700e + 0 | COPY | V1 | V11 | true | exact under CFG |
| O16 | B3 | ram:0xd6700f + 0 | CALLIND | V10 | — | true | exact under CFG |
| O17 | B4 | ram:0xd67010 + 0 | INT_ADD | V1, V25 | V12 | true | exact under CFG |
| O18 | B4 | ram:0xd67011 + 0 | LOAD | V19, V12 | V13 | true | exact under CFG |
| O19 | B4 | ram:0xd67012 + 0 | INT_ADD | V7, V13 | V14 | true | exact under CFG |
| O20 | B4 | ram:0xd67013 + 0 | COPY | V14 | V15 | true | exact under CFG |
| O21 | B4 | ram:0xd67014 + 0 | RETURN | V26 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d67100:8 | O1 | — |  | yes |
| V2 | SSA output | u_d67108:8 | O3 | — |  | yes |
| V3 | SSA output | u_d67110:8 | O4 | — |  | yes |
| V4 | SSA output | u_d67118:8 | O5 | — |  | yes |
| V5 | SSA output | RCX | O6 | — |  | yes |
| V6 | SSA output | u_d67120:8 | O8 | — |  | yes |
| V7 | SSA output | u_d67128:4 | O9 | — |  | yes |
| V8 | SSA output | u_d67130:8 | O12 | — |  | yes |
| V9 | SSA output | u_d67138:8 | O13 | — |  | yes |
| V10 | SSA output | u_d67140:8 | O14 | — |  | yes |
| V11 | SSA output | RCX | O15 | — |  | yes |
| V12 | SSA output | u_d67148:8 | O17 | — |  | yes |
| V13 | SSA output | u_d67150:4 | O18 | — |  | yes |
| V14 | SSA output | u_d67158:4 | O19 | — |  | yes |
| V15 | SSA output | register:0x0:4 | O20 | — |  | yes |
| V16 | local entry | RCX | — | — |  | yes |
| V17 | local entry | register:0x10:4 | — | — |  | yes |
| V18 | constant | 0x20:8 | — | 0x20 |  | yes |
| V19 | constant | 0x1:8 | — | 0x1 |  | yes |
| V20 | constant | 0x8e0000:8 | — | 0x8e0000 |  | yes |
| V21 | constant | 0x8:8 | — | 0x8 |  | yes |
| V22 | constant | 0x18:8 | — | 0x18 |  | yes |
| V23 | constant | 0xf16700:8 | — | 0xf16700 |  | yes |
| V24 | constant | 0x8e0100:8 | — | 0x8e0100 |  | yes |
| V25 | constant | 0x1c:8 | — | 0x1c |  | yes |
| V26 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 PTRADD input[0] | V16 | RCX (register offset 0x8, 8 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O1 PTRADD input[1] | V17 | RDX slice at byte +0 (register offset 0x10, 4 bytes) |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O2 STORE input[1] | V1 | u_d67100:8 |
| RCX (register offset 0x8, 8 bytes) | O2 STORE input[1] | V1 | u_d67100:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O3 LOAD input[1] | V1 | u_d67100:8 |
| RCX (register offset 0x8, 8 bytes) | O3 LOAD input[1] | V1 | u_d67100:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O4 INT_ADD input[0] | V2 | u_d67108:8 |
| RCX (register offset 0x8, 8 bytes) | O4 INT_ADD input[0] | V2 | u_d67108:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O5 LOAD input[1] | V3 | u_d67110:8 |
| RCX (register offset 0x8, 8 bytes) | O5 LOAD input[1] | V3 | u_d67110:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O6 COPY input[0] | V1 | u_d67100:8 |
| RCX (register offset 0x8, 8 bytes) | O6 COPY input[0] | V1 | u_d67100:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O7 CALLIND input[0] | V4 | u_d67118:8 |
| RCX (register offset 0x8, 8 bytes) | O7 CALLIND input[0] | V4 | u_d67118:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O8 INT_ADD input[0] | V1 | u_d67100:8 |
| RCX (register offset 0x8, 8 bytes) | O8 INT_ADD input[0] | V1 | u_d67100:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O9 LOAD input[1] | V6 | u_d67120:8 |
| RCX (register offset 0x8, 8 bytes) | O9 LOAD input[1] | V6 | u_d67120:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O10 CALL input[1] | V1 | u_d67100:8 |
| RCX (register offset 0x8, 8 bytes) | O10 CALL input[1] | V1 | u_d67100:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O11 STORE input[1] | V1 | u_d67100:8 |
| RCX (register offset 0x8, 8 bytes) | O11 STORE input[1] | V1 | u_d67100:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O12 LOAD input[1] | V1 | u_d67100:8 |
| RCX (register offset 0x8, 8 bytes) | O12 LOAD input[1] | V1 | u_d67100:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O13 INT_ADD input[0] | V8 | u_d67130:8 |
| RCX (register offset 0x8, 8 bytes) | O13 INT_ADD input[0] | V8 | u_d67130:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O14 LOAD input[1] | V9 | u_d67138:8 |
| RCX (register offset 0x8, 8 bytes) | O14 LOAD input[1] | V9 | u_d67138:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O15 COPY input[0] | V1 | u_d67100:8 |
| RCX (register offset 0x8, 8 bytes) | O15 COPY input[0] | V1 | u_d67100:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O16 CALLIND input[0] | V10 | u_d67140:8 |
| RCX (register offset 0x8, 8 bytes) | O16 CALLIND input[0] | V10 | u_d67140:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O17 INT_ADD input[0] | V1 | u_d67100:8 |
| RCX (register offset 0x8, 8 bytes) | O17 INT_ADD input[0] | V1 | u_d67100:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O18 LOAD input[1] | V12 | u_d67148:8 |
| RCX (register offset 0x8, 8 bytes) | O18 LOAD input[1] | V12 | u_d67148:8 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O19 INT_ADD input[0] | V7 | u_d67128:4 |
| RCX (register offset 0x8, 8 bytes) | O19 INT_ADD input[0] | V7 | u_d67128:4 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O19 INT_ADD input[1] | V13 | u_d67150:4 |
| RCX (register offset 0x8, 8 bytes) | O19 INT_ADD input[1] | V13 | u_d67150:4 |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | O20 COPY input[0] | V14 | u_d67158:4 |
| RCX (register offset 0x8, 8 bytes) | O20 COPY input[0] | V14 | u_d67158:4 |

Local entry-read certainty asks whether the original value in each tracked function-entry storage range is consumed within this function before it is overwritten. `must read` means modeled exits require consumption and no modeled unread loop prevents that proof; `may read` means a reachable use exists but some modeled path can avoid it; `proven no` means complete modeled paths do not consume it; `unknown` means missing CFG or call-effect facts prevent a sound answer. These are local facts and do not describe a later callee's use. Byte-level facts are grouped only when adjacent bytes have identical certainty; an exact wider-range result remains separate when its certainty differs from the constituent bytes.

### Local entry-read certainty by storage range

| Entry storage range | Local entry-read certainty | Evidence granularity |
|---|---|---|
| RAX slice at byte +0 (register offset 0x0, 4 bytes) | proven no | Exact range and 4 byte facts agree |
| RCX (register offset 0x8, 8 bytes) | must read | Exact range and 8 byte facts agree |
| RDX slice at byte +0 (register offset 0x10, 4 bytes) | must read | Exact range and 4 byte facts agree |

### Call boundaries

| Call site | Kind | Operation | Target value | Direct target | Effect contract |
|---|---|---:|---:|---|---|
| pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053382:0 | 1 | O7 | V4 | unresolved | virtual target/effect relation resolved at query time |
| pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053385:0 | 0 | O10 | V23 | 0xf16700 | virtual target/effect relation resolved at query time |
| pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053391:0 | 1 | O16 | V10 | unresolved | virtual target/effect relation resolved at query time |

### Memory accesses

| Access | Operation | Kind | Address value | Content value | Width | May reach | Unknown effect |
|---:|---:|---|---:|---:|---:|---|---|
| M1 | O2 | STORE | V1 | V20 | 8 | none observed | no |
| M2 | O3 | LOAD | V1 | V2 | 8 | M1 | no |
| M3 | O5 | LOAD | V3 | V4 | 8 | M2 | no |
| M4 | O9 | LOAD | V6 | V7 | 4 | M3 | yes |
| M5 | O11 | STORE | V1 | V24 | 8 | M4 | yes |
| M6 | O12 | LOAD | V1 | V8 | 8 | M5 | yes |
| M7 | O14 | LOAD | V9 | V10 | 8 | M6 | yes |
| M8 | O18 | LOAD | V12 | V13 | 4 | M7 | yes |

## Function vehicle_pool_slot_reader

Entry: ram:0xd67100; local graph revision: 2; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned vehicle_query(VehicleSlot *self) { return self->vehicle_value; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd67100 | 0 | INT_ADD | u_d67200:8 | RCX, 0x18:8 |
| ram:0xd67101 | 0 | LOAD | u_d67208:4 | 0x1:8, u_d67200:8 |
| ram:0xd67102 | 0 | COPY | register:0x0:4 | u_d67208:4 |
| ram:0xd67103 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F1_ENTRY([function entry])
F1_B1["B1\nram:0xd67100 … ram:0xd67103\nops=4"]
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
F1_V3["V3 SSA output\nregister:0x0:4"]
F1_V4["V4 local entry\nRCX"]
class F1_V4 entryPoint;
F1_V5["V5 constant\n0x18:8\n0x18"]
class F1_V5 constantValue;
F1_V6["V6 constant\n0x1:8\n0x1"]
class F1_V6 constantValue;
F1_V7["V7 constant\n0x0:8\n0x0"]
class F1_V7 constantValue;
F1_O1["O1 INT_ADD\nB1"]
F1_O2["O2 LOAD\nB1"]
class F1_O2 loadStoreOperation;
F1_O3["O3 COPY\nB1"]
F1_O4["O4 RETURN\nB1"]
F1_V4 -->|input 0| F1_O1
F1_V5 -->|input 1| F1_O1
F1_V6 -->|input 0| F1_O2
F1_O1 -->|writes u_d67200:8 / input 1| F1_O2
F1_O2 -->|writes u_d67208:4 / input 0| F1_O3
F1_O3 -->|writes register:0x0:4| F1_V3
F1_V7 -->|input 0| F1_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd67100 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd67101 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd67102 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd67103 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d67200:8 | O1 | — |  | yes |
| V2 | SSA output | u_d67208:4 | O2 | — |  | yes |
| V3 | SSA output | register:0x0:4 | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x18:8 | — | 0x18 |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d67200:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_d67208:4 |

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

## Function ped_pool_slot_reader

Entry: ram:0xd67200; local graph revision: 3; incomplete CFG: no.

### C source sketch (fixture explanation)

This commented C sketch explains the fixture's intended behavior; the graph is built only from the Low P-code shown below.

```c
unsigned ped_query(PedSlot *self) { return self->ped_value; }
```

### Input Low P-code

| Address | Ordinal | Operation | Output | Inputs |
|---|---:|---|---|---|
| ram:0xd67200 | 0 | INT_ADD | u_d67300:8 | RCX, 0x1c:8 |
| ram:0xd67201 | 0 | LOAD | u_d67308:4 | 0x1:8, u_d67300:8 |
| ram:0xd67202 | 0 | COPY | register:0x0:4 | u_d67308:4 |
| ram:0xd67203 | 0 | RETURN | — | 0x0:8 |

### CFG and exact incoming-edge slots

```mermaid
flowchart TD
F2_ENTRY([function entry])
F2_B1["B1\nram:0xd67200 … ram:0xd67203\nops=4"]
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
F2_V3["V3 SSA output\nregister:0x0:4"]
F2_V4["V4 local entry\nRCX"]
class F2_V4 entryPoint;
F2_V5["V5 constant\n0x1c:8\n0x1c"]
class F2_V5 constantValue;
F2_V6["V6 constant\n0x1:8\n0x1"]
class F2_V6 constantValue;
F2_V7["V7 constant\n0x0:8\n0x0"]
class F2_V7 constantValue;
F2_O1["O1 INT_ADD\nB1"]
F2_O2["O2 LOAD\nB1"]
class F2_O2 loadStoreOperation;
F2_O3["O3 COPY\nB1"]
F2_O4["O4 RETURN\nB1"]
F2_V4 -->|input 0| F2_O1
F2_V5 -->|input 1| F2_O1
F2_V6 -->|input 0| F2_O2
F2_O1 -->|writes u_d67300:8 / input 1| F2_O2
F2_O2 -->|writes u_d67308:4 / input 0| F2_O3
F2_O3 -->|writes register:0x0:4| F2_V3
F2_V7 -->|input 0| F2_O4
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
```

<details>
<summary>Local DFG operation table</summary>

| Op | Block | Address + ordinal | Low P-code | SSA inputs | SSA output | Local guard | Guard precision |
|---:|---:|---|---|---|---|---|---|
| O1 | B1 | ram:0xd67200 + 0 | INT_ADD | V4, V5 | V1 | true | exact under CFG |
| O2 | B1 | ram:0xd67201 + 0 | LOAD | V6, V1 | V2 | true | exact under CFG |
| O3 | B1 | ram:0xd67202 + 0 | COPY | V2 | V3 | true | exact under CFG |
| O4 | B1 | ram:0xd67203 + 0 | RETURN | V7 | — | true | exact under CFG |
</details>

### SSA values and sparse entries

<details>
<summary>SSA values and sparse entries table</summary>

| Value | Kind | Storage | Definition | Constant | Ordered inputs / PHI edges | Persistent |
|---:|---|---|---:|---:|---|---|
| V1 | SSA output | u_d67300:8 | O1 | — |  | yes |
| V2 | SSA output | u_d67308:4 | O2 | — |  | yes |
| V3 | SSA output | register:0x0:4 | O3 | — |  | yes |
| V4 | local entry | RCX | — | — |  | yes |
| V5 | constant | 0x1c:8 | — | 0x1c |  | yes |
| V6 | constant | 0x1:8 | — | 0x1 |  | yes |
| V7 | constant | 0x0:8 | — | 0x0 |  | yes |
</details>

### Actual local input reads

Register coordinates are provider-relative byte offsets. The compact identity `register:0x20:8` means register space, byte offset `0x20`, and an 8-byte slice; the tables below spell out those parts. Names come only from aliases declared by this integration fixture. An `unnamed register slice` therefore has a real storage offset and width, but the fixture supplies no portable register name for it. A one-byte row describes one byte of storage, not necessarily a one-byte physical register.

Each row traces original function-entry bytes to a real Low P-code operand use after following local SSA definitions and PHIs. The consumer's input ordinal is zero-based. The SSA value and raw operand columns show the value passed at that use and the varnode named directly by Low P-code; after a COPY or PHI, that varnode can differ from the entry-origin slice.

| Entry-origin storage read | Consumer operation / input ordinal | SSA operand value | Raw Low P-code operand |
|---|---|---:|---|
| RCX (register offset 0x8, 8 bytes) | O1 INT_ADD input[0] | V4 | RCX (register offset 0x8, 8 bytes) |
| RCX (register offset 0x8, 8 bytes) | O2 LOAD input[1] | V1 | u_d67300:8 |
| RCX (register offset 0x8, 8 bytes) | O3 COPY input[0] | V2 | u_d67308:4 |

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


## DFG traversal

Each diagram starts at a selected register, unique-space, or constant-space value and follows every dependency edge returned by the bounded service query. Backward arrows point toward inputs; forward arrows point toward consumers and call effects. A partial marker identifies any budget or modeling limit; the diagrams show every edge the service returned, with no separate node inventory.

### Traversal 1: pool_slot_lifetime_dispatcher / V1 SSA output / u_d67100:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **7**; nodes: **5**; edges: **4**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(("pool_slot_lifetime_dispatcher / V1 SSA output<br/>u_d67100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V16(["pool_slot_lifetime_dispatcher / V16 local entry<br/>RCX"])
class F0_V16 entryPoint;
F0_V17(["pool_slot_lifetime_dispatcher / V17 local entry<br/>register:0x10:4"])
class F0_V17 entryPoint;
F0_V18(["pool_slot_lifetime_dispatcher / V18 constant<br/>0x20:8<br/>0x20"])
class F0_V18 constantValue;
F0_O1["pool_slot_lifetime_dispatcher / O1 PTRADD<br/>ram:0xd67000<br/>writes u_d67100:8<br/>inputs RCX, register:0x10:4, 0x20:8"]
F0_O1 -->|value / def-use / must| F0_V16
F0_O1 -->|value / def-use / must| F0_V17
F0_O1 -->|value / def-use / must| F0_V18
F0_V1 -->|value / def-use / must| F0_O1
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unknown_store_aliases`; traversed states: **50**; nodes: **48**; edges: **54**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["ped_pool_slot_reader / V1 SSA output<br/>u_d67300:8<br/>def O1"])
F2_V2(["ped_pool_slot_reader / V2 SSA output<br/>u_d67308:4<br/>def O2"])
F2_V3(["ped_pool_slot_reader / V3 SSA output<br/>register:0x0:4<br/>def O3"])
F2_V4(["ped_pool_slot_reader / V4 local entry<br/>RCX"])
class F2_V4 entryPoint;
F2_O1["ped_pool_slot_reader / O1 INT_ADD<br/>ram:0xd67200<br/>writes u_d67300:8<br/>inputs RCX, 0x1c:8"]
F2_O2["ped_pool_slot_reader / O2 LOAD<br/>ram:0xd67201<br/>writes u_d67308:4<br/>inputs 0x1:8, u_d67300:8"]
class F2_O2 loadStoreOperation;
F2_O3["ped_pool_slot_reader / O3 COPY<br/>ram:0xd67202<br/>writes register:0x0:4<br/>inputs u_d67308:4"]
F0_V1(("pool_slot_lifetime_dispatcher / V1 SSA output<br/>u_d67100:8<br/>def O1<br/>[TRAVERSAL ORIGIN]"))
class F0_V1 traversalOrigin;
F0_V2(["pool_slot_lifetime_dispatcher / V2 SSA output<br/>u_d67108:8<br/>def O3"])
F0_V3(["pool_slot_lifetime_dispatcher / V3 SSA output<br/>u_d67110:8<br/>def O4"])
F0_V4(["pool_slot_lifetime_dispatcher / V4 SSA output<br/>u_d67118:8<br/>def O5"])
F0_V5(["pool_slot_lifetime_dispatcher / V5 SSA output<br/>RCX<br/>def O6"])
F0_V6(["pool_slot_lifetime_dispatcher / V6 SSA output<br/>u_d67120:8<br/>def O8"])
F0_V7(["pool_slot_lifetime_dispatcher / V7 SSA output<br/>u_d67128:4<br/>def O9"])
F0_V8(["pool_slot_lifetime_dispatcher / V8 SSA output<br/>u_d67130:8<br/>def O12"])
F0_V9(["pool_slot_lifetime_dispatcher / V9 SSA output<br/>u_d67138:8<br/>def O13"])
F0_V10(["pool_slot_lifetime_dispatcher / V10 SSA output<br/>u_d67140:8<br/>def O14"])
F0_V11(["pool_slot_lifetime_dispatcher / V11 SSA output<br/>RCX<br/>def O15"])
F0_V12(["pool_slot_lifetime_dispatcher / V12 SSA output<br/>u_d67148:8<br/>def O17"])
F0_V13(["pool_slot_lifetime_dispatcher / V13 SSA output<br/>u_d67150:4<br/>def O18"])
F0_V14(["pool_slot_lifetime_dispatcher / V14 SSA output<br/>u_d67158:4<br/>def O19"])
F0_V15(["pool_slot_lifetime_dispatcher / V15 SSA output<br/>register:0x0:4<br/>def O20"])
F0_O2["pool_slot_lifetime_dispatcher / O2 STORE<br/>ram:0xd67001<br/>inputs 0x1:8, u_d67100:8, 0x8e0000:8"]
class F0_O2 loadStoreOperation;
F0_O3["pool_slot_lifetime_dispatcher / O3 LOAD<br/>ram:0xd67002<br/>writes u_d67108:8<br/>inputs 0x1:8, u_d67100:8"]
class F0_O3 loadStoreOperation;
F0_O4["pool_slot_lifetime_dispatcher / O4 INT_ADD<br/>ram:0xd67003<br/>writes u_d67110:8<br/>inputs u_d67108:8, 0x8:8"]
F0_O5["pool_slot_lifetime_dispatcher / O5 LOAD<br/>ram:0xd67004<br/>writes u_d67118:8<br/>inputs 0x1:8, u_d67110:8"]
class F0_O5 loadStoreOperation;
F0_O6["pool_slot_lifetime_dispatcher / O6 COPY<br/>ram:0xd67005<br/>writes RCX<br/>inputs u_d67100:8"]
F0_O7["pool_slot_lifetime_dispatcher / O7 CALLIND<br/>ram:0xd67006<br/>inputs u_d67118:8"]
F0_O8["pool_slot_lifetime_dispatcher / O8 INT_ADD<br/>ram:0xd67007<br/>writes u_d67120:8<br/>inputs u_d67100:8, 0x18:8"]
F0_O9["pool_slot_lifetime_dispatcher / O9 LOAD<br/>ram:0xd67008<br/>writes u_d67128:4<br/>inputs 0x1:8, u_d67120:8"]
class F0_O9 loadStoreOperation;
F0_O10["pool_slot_lifetime_dispatcher / O10 CALL<br/>ram:0xd67009<br/>inputs 0xf16700:8, u_d67100:8"]
F0_O11["pool_slot_lifetime_dispatcher / O11 STORE<br/>ram:0xd6700a<br/>inputs 0x1:8, u_d67100:8, 0x8e0100:8"]
class F0_O11 loadStoreOperation;
F0_O12["pool_slot_lifetime_dispatcher / O12 LOAD<br/>ram:0xd6700b<br/>writes u_d67130:8<br/>inputs 0x1:8, u_d67100:8"]
class F0_O12 loadStoreOperation;
F0_O13["pool_slot_lifetime_dispatcher / O13 INT_ADD<br/>ram:0xd6700c<br/>writes u_d67138:8<br/>inputs u_d67130:8, 0x8:8"]
F0_O14["pool_slot_lifetime_dispatcher / O14 LOAD<br/>ram:0xd6700d<br/>writes u_d67140:8<br/>inputs 0x1:8, u_d67138:8"]
class F0_O14 loadStoreOperation;
F0_O15["pool_slot_lifetime_dispatcher / O15 COPY<br/>ram:0xd6700e<br/>writes RCX<br/>inputs u_d67100:8"]
F0_O16["pool_slot_lifetime_dispatcher / O16 CALLIND<br/>ram:0xd6700f<br/>inputs u_d67140:8"]
F0_O17["pool_slot_lifetime_dispatcher / O17 INT_ADD<br/>ram:0xd67010<br/>writes u_d67148:8<br/>inputs u_d67100:8, 0x1c:8"]
F0_O18["pool_slot_lifetime_dispatcher / O18 LOAD<br/>ram:0xd67011<br/>writes u_d67150:4<br/>inputs 0x1:8, u_d67148:8"]
class F0_O18 loadStoreOperation;
F0_O19["pool_slot_lifetime_dispatcher / O19 INT_ADD<br/>ram:0xd67012<br/>writes u_d67158:4<br/>inputs u_d67128:4, u_d67150:4"]
F0_O20["pool_slot_lifetime_dispatcher / O20 COPY<br/>ram:0xd67013<br/>writes register:0x0:4<br/>inputs u_d67158:4"]
F1_V1(["vehicle_pool_slot_reader / V1 SSA output<br/>u_d67200:8<br/>def O1"])
F1_V2(["vehicle_pool_slot_reader / V2 SSA output<br/>u_d67208:4<br/>def O2"])
F1_V3(["vehicle_pool_slot_reader / V3 SSA output<br/>register:0x0:4<br/>def O3"])
F1_V4(["vehicle_pool_slot_reader / V4 local entry<br/>RCX"])
class F1_V4 entryPoint;
F1_O1["vehicle_pool_slot_reader / O1 INT_ADD<br/>ram:0xd67100<br/>writes u_d67200:8<br/>inputs RCX, 0x18:8"]
F1_O2["vehicle_pool_slot_reader / O2 LOAD<br/>ram:0xd67101<br/>writes u_d67208:4<br/>inputs 0x1:8, u_d67200:8"]
class F1_O2 loadStoreOperation;
F1_O3["vehicle_pool_slot_reader / O3 COPY<br/>ram:0xd67102<br/>writes register:0x0:4<br/>inputs u_d67208:4"]
F2_V1 -->|address / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053391:0| F2_O2
F2_V2 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053391:0| F2_O3
F2_V4 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053391:0| F2_O1
F2_O1 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053391:0| F2_V1
F2_O2 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053391:0| F2_V2
F2_O3 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053391:0| F2_V3
F0_V1 -->|address / must| F0_O2
F0_V1 -->|address / must| F0_O3
F0_V1 -->|value / def-use / must| F0_O6
F0_V1 -->|value / def-use / must| F0_O8
F0_V1 -->|value / def-use / must| F0_O10
F0_V1 -->|address / must| F0_O11
F0_V1 -->|address / must| F0_O12
F0_V1 -->|value / def-use / must| F0_O15
F0_V1 -->|value / def-use / must| F0_O17
F0_V2 -->|value / def-use / must| F0_O4
F0_V3 -->|address / must| F0_O5
F0_V4 -->|value / def-use / must| F0_O7
F0_V5 -.->|call input / may / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053382:0| F1_V4
F0_V6 -->|address / must| F0_O9
F0_V7 -->|value / def-use / must| F0_O19
F0_V8 -->|value / def-use / must| F0_O13
F0_V9 -->|address / must| F0_O14
F0_V10 -->|value / def-use / must| F0_O16
F0_V11 -.->|call input / may / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053391:0| F2_V4
F0_V12 -->|address / must| F0_O18
F0_V13 -->|value / def-use / must| F0_O19
F0_V14 -->|value / def-use / must| F0_O20
F0_O2 -.->|memory contents / may| F0_O3
F0_O2 -.->|memory contents / may| F0_O5
F0_O3 -->|value / def-use / must| F0_V2
F0_O4 -->|value / def-use / must| F0_V3
F0_O5 -->|value / def-use / must| F0_V4
F0_O6 -->|value / def-use / must| F0_V5
F0_O7 -.->|call input / may / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053382:0| F1_V4
F0_O8 -->|value / def-use / must| F0_V6
F0_O9 -->|value / def-use / must| F0_V7
F0_O11 -.->|memory contents / may| F0_O12
F0_O11 -.->|memory contents / may| F0_O14
F0_O12 -->|value / def-use / must| F0_V8
F0_O13 -->|value / def-use / must| F0_V9
F0_O14 -->|value / def-use / must| F0_V10
F0_O15 -->|value / def-use / must| F0_V11
F0_O16 -.->|call input / may / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053391:0| F2_V4
F0_O17 -->|value / def-use / must| F0_V12
F0_O18 -->|value / def-use / must| F0_V13
F0_O19 -->|value / def-use / must| F0_V14
F0_O20 -->|value / def-use / must| F0_V15
F1_V1 -->|address / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053382:0| F1_O2
F1_V2 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053382:0| F1_O3
F1_V4 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053382:0| F1_O1
F1_O1 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053382:0| F1_V1
F1_O2 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053382:0| F1_V2
F1_O3 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053382:0| F1_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V1_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_store_aliases<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V1_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 2: pool_slot_lifetime_dispatcher / V4 SSA output / u_d67118:8

#### Backward traversal

Completeness: **partial**; reason: `no_caller_for_implicit_entry`; traversed states: **17**; nodes: **15**; edges: **20**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["pool_slot_lifetime_dispatcher / V1 SSA output<br/>u_d67100:8<br/>def O1"])
F0_V2(["pool_slot_lifetime_dispatcher / V2 SSA output<br/>u_d67108:8<br/>def O3"])
F0_V3(["pool_slot_lifetime_dispatcher / V3 SSA output<br/>u_d67110:8<br/>def O4"])
F0_V4(("pool_slot_lifetime_dispatcher / V4 SSA output<br/>u_d67118:8<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_V16(["pool_slot_lifetime_dispatcher / V16 local entry<br/>RCX"])
class F0_V16 entryPoint;
F0_V17(["pool_slot_lifetime_dispatcher / V17 local entry<br/>register:0x10:4"])
class F0_V17 entryPoint;
F0_V18(["pool_slot_lifetime_dispatcher / V18 constant<br/>0x20:8<br/>0x20"])
class F0_V18 constantValue;
F0_V19(["pool_slot_lifetime_dispatcher / V19 constant<br/>0x1:8<br/>0x1"])
class F0_V19 constantValue;
F0_V20(["pool_slot_lifetime_dispatcher / V20 constant<br/>0x8e0000:8<br/>0x8e0000"])
class F0_V20 constantValue;
F0_V21(["pool_slot_lifetime_dispatcher / V21 constant<br/>0x8:8<br/>0x8"])
class F0_V21 constantValue;
F0_O1["pool_slot_lifetime_dispatcher / O1 PTRADD<br/>ram:0xd67000<br/>writes u_d67100:8<br/>inputs RCX, register:0x10:4, 0x20:8"]
F0_O2["pool_slot_lifetime_dispatcher / O2 STORE<br/>ram:0xd67001<br/>inputs 0x1:8, u_d67100:8, 0x8e0000:8"]
class F0_O2 loadStoreOperation;
F0_O3["pool_slot_lifetime_dispatcher / O3 LOAD<br/>ram:0xd67002<br/>writes u_d67108:8<br/>inputs 0x1:8, u_d67100:8"]
class F0_O3 loadStoreOperation;
F0_O4["pool_slot_lifetime_dispatcher / O4 INT_ADD<br/>ram:0xd67003<br/>writes u_d67110:8<br/>inputs u_d67108:8, 0x8:8"]
F0_O5["pool_slot_lifetime_dispatcher / O5 LOAD<br/>ram:0xd67004<br/>writes u_d67118:8<br/>inputs 0x1:8, u_d67110:8"]
class F0_O5 loadStoreOperation;
F0_O2 -->|address / must| F0_V1
F0_O3 -->|address / must| F0_V1
F0_O4 -->|value / def-use / must| F0_V2
F0_O5 -->|address / must| F0_V3
F0_O1 -->|value / def-use / must| F0_V16
F0_O1 -->|value / def-use / must| F0_V17
F0_O1 -->|value / def-use / must| F0_V18
F0_O2 -->|value / def-use / must| F0_V19
F0_O3 -->|value / def-use / must| F0_V19
F0_O5 -->|value / def-use / must| F0_V19
F0_O2 -->|value / def-use / must| F0_V20
F0_O4 -->|value / def-use / must| F0_V21
F0_V1 -->|value / def-use / must| F0_O1
F0_O3 -->|memory contents / must| F0_O2
F0_O5 -.->|memory contents / may| F0_O2
F0_V2 -->|value / def-use / must| F0_O3
F0_O5 -.->|memory contents / may| F0_O3
F0_O5 -.->|memory contents / unknown| F0_O3
F0_V3 -->|value / def-use / must| F0_O4
F0_V4 -->|value / def-use / must| F0_O5
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: no_caller_for_implicit_entry<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **8**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V4(("pool_slot_lifetime_dispatcher / V4 SSA output<br/>u_d67118:8<br/>def O5<br/>[TRAVERSAL ORIGIN]"))
class F0_V4 traversalOrigin;
F0_O7["pool_slot_lifetime_dispatcher / O7 CALLIND<br/>ram:0xd67006<br/>inputs u_d67118:8"]
F1_V1(["vehicle_pool_slot_reader / V1 SSA output<br/>u_d67200:8<br/>def O1"])
F1_V2(["vehicle_pool_slot_reader / V2 SSA output<br/>u_d67208:4<br/>def O2"])
F1_V3(["vehicle_pool_slot_reader / V3 SSA output<br/>register:0x0:4<br/>def O3"])
F1_V4(["vehicle_pool_slot_reader / V4 local entry<br/>RCX"])
class F1_V4 entryPoint;
F1_O1["vehicle_pool_slot_reader / O1 INT_ADD<br/>ram:0xd67100<br/>writes u_d67200:8<br/>inputs RCX, 0x18:8"]
F1_O2["vehicle_pool_slot_reader / O2 LOAD<br/>ram:0xd67101<br/>writes u_d67208:4<br/>inputs 0x1:8, u_d67200:8"]
class F1_O2 loadStoreOperation;
F1_O3["vehicle_pool_slot_reader / O3 COPY<br/>ram:0xd67102<br/>writes register:0x0:4<br/>inputs u_d67208:4"]
F0_V4 -->|value / def-use / must| F0_O7
F0_O7 -.->|call input / may / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053382:0| F1_V4
F1_V1 -->|address / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053382:0| F1_O2
F1_V2 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053382:0| F1_O3
F1_V4 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053382:0| F1_O1
F1_O1 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053382:0| F1_V1
F1_O2 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053382:0| F1_V2
F1_O3 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053382:0| F1_V3
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V4_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V4_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 3: pool_slot_lifetime_dispatcher / V7 SSA output / u_d67128:4

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **23**; nodes: **21**; edges: **28**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["pool_slot_lifetime_dispatcher / V1 SSA output<br/>u_d67100:8<br/>def O1"])
F0_V2(["pool_slot_lifetime_dispatcher / V2 SSA output<br/>u_d67108:8<br/>def O3"])
F0_V3(["pool_slot_lifetime_dispatcher / V3 SSA output<br/>u_d67110:8<br/>def O4"])
F0_V4(["pool_slot_lifetime_dispatcher / V4 SSA output<br/>u_d67118:8<br/>def O5"])
F0_V6(["pool_slot_lifetime_dispatcher / V6 SSA output<br/>u_d67120:8<br/>def O8"])
F0_V7(("pool_slot_lifetime_dispatcher / V7 SSA output<br/>u_d67128:4<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F0_V7 traversalOrigin;
F0_V16(["pool_slot_lifetime_dispatcher / V16 local entry<br/>RCX"])
class F0_V16 entryPoint;
F0_V17(["pool_slot_lifetime_dispatcher / V17 local entry<br/>register:0x10:4"])
class F0_V17 entryPoint;
F0_V18(["pool_slot_lifetime_dispatcher / V18 constant<br/>0x20:8<br/>0x20"])
class F0_V18 constantValue;
F0_V19(["pool_slot_lifetime_dispatcher / V19 constant<br/>0x1:8<br/>0x1"])
class F0_V19 constantValue;
F0_V20(["pool_slot_lifetime_dispatcher / V20 constant<br/>0x8e0000:8<br/>0x8e0000"])
class F0_V20 constantValue;
F0_V21(["pool_slot_lifetime_dispatcher / V21 constant<br/>0x8:8<br/>0x8"])
class F0_V21 constantValue;
F0_V22(["pool_slot_lifetime_dispatcher / V22 constant<br/>0x18:8<br/>0x18"])
class F0_V22 constantValue;
F0_O1["pool_slot_lifetime_dispatcher / O1 PTRADD<br/>ram:0xd67000<br/>writes u_d67100:8<br/>inputs RCX, register:0x10:4, 0x20:8"]
F0_O2["pool_slot_lifetime_dispatcher / O2 STORE<br/>ram:0xd67001<br/>inputs 0x1:8, u_d67100:8, 0x8e0000:8"]
class F0_O2 loadStoreOperation;
F0_O3["pool_slot_lifetime_dispatcher / O3 LOAD<br/>ram:0xd67002<br/>writes u_d67108:8<br/>inputs 0x1:8, u_d67100:8"]
class F0_O3 loadStoreOperation;
F0_O4["pool_slot_lifetime_dispatcher / O4 INT_ADD<br/>ram:0xd67003<br/>writes u_d67110:8<br/>inputs u_d67108:8, 0x8:8"]
F0_O5["pool_slot_lifetime_dispatcher / O5 LOAD<br/>ram:0xd67004<br/>writes u_d67118:8<br/>inputs 0x1:8, u_d67110:8"]
class F0_O5 loadStoreOperation;
F0_O7["pool_slot_lifetime_dispatcher / O7 CALLIND<br/>ram:0xd67006<br/>inputs u_d67118:8"]
F0_O8["pool_slot_lifetime_dispatcher / O8 INT_ADD<br/>ram:0xd67007<br/>writes u_d67120:8<br/>inputs u_d67100:8, 0x18:8"]
F0_O9["pool_slot_lifetime_dispatcher / O9 LOAD<br/>ram:0xd67008<br/>writes u_d67128:4<br/>inputs 0x1:8, u_d67120:8"]
class F0_O9 loadStoreOperation;
F0_O2 -->|address / must| F0_V1
F0_O3 -->|address / must| F0_V1
F0_O8 -->|value / def-use / must| F0_V1
F0_O4 -->|value / def-use / must| F0_V2
F0_O5 -->|address / must| F0_V3
F0_O7 -->|value / def-use / must| F0_V4
F0_O9 -->|address / must| F0_V6
F0_O1 -->|value / def-use / must| F0_V16
F0_O1 -->|value / def-use / must| F0_V17
F0_O1 -->|value / def-use / must| F0_V18
F0_O2 -->|value / def-use / must| F0_V19
F0_O3 -->|value / def-use / must| F0_V19
F0_O5 -->|value / def-use / must| F0_V19
F0_O9 -->|value / def-use / must| F0_V19
F0_O2 -->|value / def-use / must| F0_V20
F0_O4 -->|value / def-use / must| F0_V21
F0_O8 -->|value / def-use / must| F0_V22
F0_V1 -->|value / def-use / must| F0_O1
F0_O3 -->|memory contents / must| F0_O2
F0_O5 -.->|memory contents / may| F0_O2
F0_V2 -->|value / def-use / must| F0_O3
F0_O5 -.->|memory contents / may| F0_O3
F0_O5 -.->|memory contents / unknown| F0_O3
F0_V3 -->|value / def-use / must| F0_O4
F0_V4 -->|value / def-use / must| F0_O5
F0_O9 -.->|memory contents / unknown| F0_O7
F0_V6 -->|value / def-use / must| F0_O8
F0_V7 -->|value / def-use / must| F0_O9
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V7_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V7_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V7(("pool_slot_lifetime_dispatcher / V7 SSA output<br/>u_d67128:4<br/>def O9<br/>[TRAVERSAL ORIGIN]"))
class F0_V7 traversalOrigin;
F0_V14(["pool_slot_lifetime_dispatcher / V14 SSA output<br/>u_d67158:4<br/>def O19"])
F0_V15(["pool_slot_lifetime_dispatcher / V15 SSA output<br/>register:0x0:4<br/>def O20"])
F0_O19["pool_slot_lifetime_dispatcher / O19 INT_ADD<br/>ram:0xd67012<br/>writes u_d67158:4<br/>inputs u_d67128:4, u_d67150:4"]
F0_O20["pool_slot_lifetime_dispatcher / O20 COPY<br/>ram:0xd67013<br/>writes register:0x0:4<br/>inputs u_d67158:4"]
F0_V7 -->|value / def-use / must| F0_O19
F0_V14 -->|value / def-use / must| F0_O20
F0_O19 -->|value / def-use / must| F0_V14
F0_O20 -->|value / def-use / must| F0_V15
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V7_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V7_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 4: pool_slot_lifetime_dispatcher / V10 SSA output / u_d67140:8

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **19**; nodes: **17**; edges: **23**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["pool_slot_lifetime_dispatcher / V1 SSA output<br/>u_d67100:8<br/>def O1"])
F0_V8(["pool_slot_lifetime_dispatcher / V8 SSA output<br/>u_d67130:8<br/>def O12"])
F0_V9(["pool_slot_lifetime_dispatcher / V9 SSA output<br/>u_d67138:8<br/>def O13"])
F0_V10(("pool_slot_lifetime_dispatcher / V10 SSA output<br/>u_d67140:8<br/>def O14<br/>[TRAVERSAL ORIGIN]"))
class F0_V10 traversalOrigin;
F0_V16(["pool_slot_lifetime_dispatcher / V16 local entry<br/>RCX"])
class F0_V16 entryPoint;
F0_V17(["pool_slot_lifetime_dispatcher / V17 local entry<br/>register:0x10:4"])
class F0_V17 entryPoint;
F0_V18(["pool_slot_lifetime_dispatcher / V18 constant<br/>0x20:8<br/>0x20"])
class F0_V18 constantValue;
F0_V19(["pool_slot_lifetime_dispatcher / V19 constant<br/>0x1:8<br/>0x1"])
class F0_V19 constantValue;
F0_V21(["pool_slot_lifetime_dispatcher / V21 constant<br/>0x8:8<br/>0x8"])
class F0_V21 constantValue;
F0_V23(["pool_slot_lifetime_dispatcher / V23 constant<br/>0xf16700:8<br/>0xf16700"])
class F0_V23 constantValue;
F0_V24(["pool_slot_lifetime_dispatcher / V24 constant<br/>0x8e0100:8<br/>0x8e0100"])
class F0_V24 constantValue;
F0_O1["pool_slot_lifetime_dispatcher / O1 PTRADD<br/>ram:0xd67000<br/>writes u_d67100:8<br/>inputs RCX, register:0x10:4, 0x20:8"]
F0_O10["pool_slot_lifetime_dispatcher / O10 CALL<br/>ram:0xd67009<br/>inputs 0xf16700:8, u_d67100:8"]
F0_O11["pool_slot_lifetime_dispatcher / O11 STORE<br/>ram:0xd6700a<br/>inputs 0x1:8, u_d67100:8, 0x8e0100:8"]
class F0_O11 loadStoreOperation;
F0_O12["pool_slot_lifetime_dispatcher / O12 LOAD<br/>ram:0xd6700b<br/>writes u_d67130:8<br/>inputs 0x1:8, u_d67100:8"]
class F0_O12 loadStoreOperation;
F0_O13["pool_slot_lifetime_dispatcher / O13 INT_ADD<br/>ram:0xd6700c<br/>writes u_d67138:8<br/>inputs u_d67130:8, 0x8:8"]
F0_O14["pool_slot_lifetime_dispatcher / O14 LOAD<br/>ram:0xd6700d<br/>writes u_d67140:8<br/>inputs 0x1:8, u_d67138:8"]
class F0_O14 loadStoreOperation;
F0_O10 -->|value / def-use / must| F0_V1
F0_O11 -->|address / must| F0_V1
F0_O12 -->|address / must| F0_V1
F0_O13 -->|value / def-use / must| F0_V8
F0_O14 -->|address / must| F0_V9
F0_O1 -->|value / def-use / must| F0_V16
F0_O1 -->|value / def-use / must| F0_V17
F0_O1 -->|value / def-use / must| F0_V18
F0_O11 -->|value / def-use / must| F0_V19
F0_O12 -->|value / def-use / must| F0_V19
F0_O14 -->|value / def-use / must| F0_V19
F0_O13 -->|value / def-use / must| F0_V21
F0_O10 -->|value / def-use / must| F0_V23
F0_O11 -->|value / def-use / must| F0_V24
F0_V1 -->|value / def-use / must| F0_O1
F0_O14 -.->|memory contents / unknown| F0_O10
F0_O12 -->|memory contents / must| F0_O11
F0_O14 -.->|memory contents / may| F0_O11
F0_V8 -->|value / def-use / must| F0_O12
F0_O14 -.->|memory contents / may| F0_O12
F0_O14 -.->|memory contents / unknown| F0_O12
F0_V9 -->|value / def-use / must| F0_O13
F0_V10 -->|value / def-use / must| F0_O14
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V10_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V10_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **partial**; reason: `unmodeled_dependency_relation`; traversed states: **9**; nodes: **9**; edges: **8**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F2_V1(["ped_pool_slot_reader / V1 SSA output<br/>u_d67300:8<br/>def O1"])
F2_V2(["ped_pool_slot_reader / V2 SSA output<br/>u_d67308:4<br/>def O2"])
F2_V3(["ped_pool_slot_reader / V3 SSA output<br/>register:0x0:4<br/>def O3"])
F2_V4(["ped_pool_slot_reader / V4 local entry<br/>RCX"])
class F2_V4 entryPoint;
F2_O1["ped_pool_slot_reader / O1 INT_ADD<br/>ram:0xd67200<br/>writes u_d67300:8<br/>inputs RCX, 0x1c:8"]
F2_O2["ped_pool_slot_reader / O2 LOAD<br/>ram:0xd67201<br/>writes u_d67308:4<br/>inputs 0x1:8, u_d67300:8"]
class F2_O2 loadStoreOperation;
F2_O3["ped_pool_slot_reader / O3 COPY<br/>ram:0xd67202<br/>writes register:0x0:4<br/>inputs u_d67308:4"]
F0_V10(("pool_slot_lifetime_dispatcher / V10 SSA output<br/>u_d67140:8<br/>def O14<br/>[TRAVERSAL ORIGIN]"))
class F0_V10 traversalOrigin;
F0_O16["pool_slot_lifetime_dispatcher / O16 CALLIND<br/>ram:0xd6700f<br/>inputs u_d67140:8"]
F2_V1 -->|address / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053391:0| F2_O2
F2_V2 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053391:0| F2_O3
F2_V4 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053391:0| F2_O1
F2_O1 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053391:0| F2_V1
F2_O2 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053391:0| F2_V2
F2_O3 -->|value / def-use / must / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053391:0| F2_V3
F0_V10 -->|value / def-use / must| F0_O16
F0_O16 -.->|call input / may / call chain pool_slot_lifetime_dispatcher@ram:14053376/g:1/call:14053391:0| F2_V4
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V10_FORWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unmodeled_dependency_relation<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V10_FORWARD_FRONTIER_0 traversalFrontier;
```

### Traversal 5: pool_slot_lifetime_dispatcher / V13 SSA output / u_d67150:4

#### Backward traversal

Completeness: **partial**; reason: `unknown_memory_effect`; traversed states: **25**; nodes: **23**; edges: **32**; frontiers: **1**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V1(["pool_slot_lifetime_dispatcher / V1 SSA output<br/>u_d67100:8<br/>def O1"])
F0_V8(["pool_slot_lifetime_dispatcher / V8 SSA output<br/>u_d67130:8<br/>def O12"])
F0_V9(["pool_slot_lifetime_dispatcher / V9 SSA output<br/>u_d67138:8<br/>def O13"])
F0_V10(["pool_slot_lifetime_dispatcher / V10 SSA output<br/>u_d67140:8<br/>def O14"])
F0_V12(["pool_slot_lifetime_dispatcher / V12 SSA output<br/>u_d67148:8<br/>def O17"])
F0_V13(("pool_slot_lifetime_dispatcher / V13 SSA output<br/>u_d67150:4<br/>def O18<br/>[TRAVERSAL ORIGIN]"))
class F0_V13 traversalOrigin;
F0_V16(["pool_slot_lifetime_dispatcher / V16 local entry<br/>RCX"])
class F0_V16 entryPoint;
F0_V17(["pool_slot_lifetime_dispatcher / V17 local entry<br/>register:0x10:4"])
class F0_V17 entryPoint;
F0_V18(["pool_slot_lifetime_dispatcher / V18 constant<br/>0x20:8<br/>0x20"])
class F0_V18 constantValue;
F0_V19(["pool_slot_lifetime_dispatcher / V19 constant<br/>0x1:8<br/>0x1"])
class F0_V19 constantValue;
F0_V21(["pool_slot_lifetime_dispatcher / V21 constant<br/>0x8:8<br/>0x8"])
class F0_V21 constantValue;
F0_V23(["pool_slot_lifetime_dispatcher / V23 constant<br/>0xf16700:8<br/>0xf16700"])
class F0_V23 constantValue;
F0_V24(["pool_slot_lifetime_dispatcher / V24 constant<br/>0x8e0100:8<br/>0x8e0100"])
class F0_V24 constantValue;
F0_V25(["pool_slot_lifetime_dispatcher / V25 constant<br/>0x1c:8<br/>0x1c"])
class F0_V25 constantValue;
F0_O1["pool_slot_lifetime_dispatcher / O1 PTRADD<br/>ram:0xd67000<br/>writes u_d67100:8<br/>inputs RCX, register:0x10:4, 0x20:8"]
F0_O10["pool_slot_lifetime_dispatcher / O10 CALL<br/>ram:0xd67009<br/>inputs 0xf16700:8, u_d67100:8"]
F0_O11["pool_slot_lifetime_dispatcher / O11 STORE<br/>ram:0xd6700a<br/>inputs 0x1:8, u_d67100:8, 0x8e0100:8"]
class F0_O11 loadStoreOperation;
F0_O12["pool_slot_lifetime_dispatcher / O12 LOAD<br/>ram:0xd6700b<br/>writes u_d67130:8<br/>inputs 0x1:8, u_d67100:8"]
class F0_O12 loadStoreOperation;
F0_O13["pool_slot_lifetime_dispatcher / O13 INT_ADD<br/>ram:0xd6700c<br/>writes u_d67138:8<br/>inputs u_d67130:8, 0x8:8"]
F0_O14["pool_slot_lifetime_dispatcher / O14 LOAD<br/>ram:0xd6700d<br/>writes u_d67140:8<br/>inputs 0x1:8, u_d67138:8"]
class F0_O14 loadStoreOperation;
F0_O16["pool_slot_lifetime_dispatcher / O16 CALLIND<br/>ram:0xd6700f<br/>inputs u_d67140:8"]
F0_O17["pool_slot_lifetime_dispatcher / O17 INT_ADD<br/>ram:0xd67010<br/>writes u_d67148:8<br/>inputs u_d67100:8, 0x1c:8"]
F0_O18["pool_slot_lifetime_dispatcher / O18 LOAD<br/>ram:0xd67011<br/>writes u_d67150:4<br/>inputs 0x1:8, u_d67148:8"]
class F0_O18 loadStoreOperation;
F0_O10 -->|value / def-use / must| F0_V1
F0_O11 -->|address / must| F0_V1
F0_O12 -->|address / must| F0_V1
F0_O17 -->|value / def-use / must| F0_V1
F0_O13 -->|value / def-use / must| F0_V8
F0_O14 -->|address / must| F0_V9
F0_O16 -->|value / def-use / must| F0_V10
F0_O18 -->|address / must| F0_V12
F0_O1 -->|value / def-use / must| F0_V16
F0_O1 -->|value / def-use / must| F0_V17
F0_O1 -->|value / def-use / must| F0_V18
F0_O11 -->|value / def-use / must| F0_V19
F0_O12 -->|value / def-use / must| F0_V19
F0_O14 -->|value / def-use / must| F0_V19
F0_O18 -->|value / def-use / must| F0_V19
F0_O13 -->|value / def-use / must| F0_V21
F0_O10 -->|value / def-use / must| F0_V23
F0_O11 -->|value / def-use / must| F0_V24
F0_O17 -->|value / def-use / must| F0_V25
F0_V1 -->|value / def-use / must| F0_O1
F0_O14 -.->|memory contents / unknown| F0_O10
F0_O18 -.->|memory contents / unknown| F0_O10
F0_O12 -->|memory contents / must| F0_O11
F0_O14 -.->|memory contents / may| F0_O11
F0_V8 -->|value / def-use / must| F0_O12
F0_O14 -.->|memory contents / may| F0_O12
F0_O14 -.->|memory contents / unknown| F0_O12
F0_V9 -->|value / def-use / must| F0_O13
F0_V10 -->|value / def-use / must| F0_O14
F0_O18 -.->|memory contents / unknown| F0_O16
F0_V12 -->|value / def-use / must| F0_O17
F0_V13 -->|value / def-use / must| F0_O18
classDef constantValue fill:#fff2cc,stroke:#d6b656,stroke-width:2px,color:#222;
classDef entryPoint fill:#f4cccc,stroke:#cc0000,stroke-width:2px,color:#222;
classDef loadStoreOperation fill:#d9ead3,stroke:#38761d,stroke-width:2px,color:#222;
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
F0_V13_BACKWARD_FRONTIER_0{{"Traversal frontier<br/>reason: unknown_memory_effect<br/>scope: traversal result; exact stop node unavailable<br/>guard: unknown<br/>certainty: unknown"}}
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
class F0_V13_BACKWARD_FRONTIER_0 traversalFrontier;
```

#### Forward traversal

Completeness: **complete**; reason: `none`; traversed states: **5**; nodes: **5**; edges: **4**; frontiers: **0**. Arrows show this traversal's direction; dotted edges are may/unknown alternatives.

```mermaid
graph LR
F0_V13(("pool_slot_lifetime_dispatcher / V13 SSA output<br/>u_d67150:4<br/>def O18<br/>[TRAVERSAL ORIGIN]"))
class F0_V13 traversalOrigin;
F0_V14(["pool_slot_lifetime_dispatcher / V14 SSA output<br/>u_d67158:4<br/>def O19"])
F0_V15(["pool_slot_lifetime_dispatcher / V15 SSA output<br/>register:0x0:4<br/>def O20"])
F0_O19["pool_slot_lifetime_dispatcher / O19 INT_ADD<br/>ram:0xd67012<br/>writes u_d67158:4<br/>inputs u_d67128:4, u_d67150:4"]
F0_O20["pool_slot_lifetime_dispatcher / O20 COPY<br/>ram:0xd67013<br/>writes register:0x0:4<br/>inputs u_d67158:4"]
F0_V13 -->|value / def-use / must| F0_O19
F0_V14 -->|value / def-use / must| F0_O20
F0_O19 -->|value / def-use / must| F0_V14
F0_O20 -->|value / def-use / must| F0_V15
classDef traversalOrigin fill:#fff2cc,stroke:#d98200,stroke-width:3px,color:#222;
classDef traversalFrontier fill:#fff4e5,stroke:#c77900,stroke-dasharray:5 5,color:#332211;
```

